/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "internal.h"

#define TRACE_STACK_SIZE 8192
#define TRACE_MARK_EXTRA 3
#define SLOT_SIZE 4
#define REGISTER_ARGUMENTS 4
#define SAVED_WORDS 6
#define SECTION_COUNT 4096
#define SECTION_SIZE 0x100000u
#define SECTION_RAM 0x15C0Eu
#define SECTION_DEVICE 0x00C06u
#define RAM_END 0x10000000u
#define USER_END 0x08000000u
#define IO_START 0xE0000000u
#define USER_ENTRY 0x03800020u
#define USER_SIGNATURE 0x03800000u
#define COLD_LINK_ADDRESS 0x03800000u
#define SYSTEM_VERSION 0x01010413u
#define TRACE_BUFFER_SIZE 0x100000
#define TRACE_LINE_MAX 640
#define TRACE_STRING_MAX 80
#define ARGUMENT_TEXT_MAX 256
#define OPTIONS_SIZE 0x4000
#define OPTIONS_FILE "options.txt"
#define CONTROL_ENABLE 0x1805u
#define CONTROL_ALIGNMENT 0x2u
#define CONTROL_FLAG_ACCESS 0x30000000u

struct sdk_response
{
    uint64_t value;
    bool set;
};

struct sdk_output
{
    const void *data;
    uint32_t argument;
    uint32_t size;
};

struct sdk_state
{
    uint32_t count;
    struct emulator_call last;
    struct sdk_output output;
    struct sdk_response responses[DEVICE_COUNT + 1];
};

extern void sdk_thunks(void);

struct device devices[DEVICE_COUNT];
static struct sdk_state states[SLOT_COUNT];
static uint32_t translation_table[SECTION_COUNT]
    __attribute__((aligned(16384)));
static char trace_buffer[TRACE_BUFFER_SIZE];
static size_t trace_length;
static int trace_file = -1;
static bool tracing;
static uint32_t call_sequence;
static uint64_t time_limit;
static char options[OPTIONS_SIZE];

int32_t device_index(uint32_t handle)
{
    uint32_t offset = handle - (uint32_t)devices;
    return offset < sizeof devices ? (int32_t)(offset / sizeof *devices) : -1;
}

int sdk_find(const char *name)
{
    for (int slot = 0; slot < SLOT_COUNT; slot++)
    {
        if (sdk_table[slot].name != NULL &&
            strcmp(sdk_table[slot].name, name) == 0)
        {
            return slot;
        }
    }
    host_log("emulator: no SDK function named %s\n", name);
    host_exit(EXIT_USAGE);
}

void sdk_store(const char *name, int32_t port, uint64_t value)
{
    states[sdk_find(name)].responses[port + 1] =
        (struct sdk_response){.value = value, .set = true};
}

void trace_flush(void)
{
    if (trace_length > 0)
    {
        if (trace_file < 0)
        {
            trace_file = host_open("trace.txt", true);
        }
        host_write(trace_file, trace_buffer, trace_length);
        trace_length = 0;
    }
}

void sdk_report(void)
{
    for (int slot = 0; slot < SLOT_COUNT; slot++)
    {
        if (states[slot].count > 0)
        {
            host_log("USED  %s\n", sdk_table[slot].name);
        }
    }
}

static bool readable(uint32_t address)
{
    return address >= SECTION_SIZE && address < USER_END;
}

static uint32_t argument_word(const uint32_t *saved, uint32_t index)
{
    return index < REGISTER_ARGUMENTS
               ? saved[index]
               : saved[SAVED_WORDS + index - REGISTER_ARGUMENTS];
}

static size_t describe_string(char *out, size_t size, uint32_t address)
{
    size_t length = 0;
    out[length++] = '"';
    for (size_t i = 0; i < TRACE_STRING_MAX && readable(address + i); i++)
    {
        char character = *(const char *)(address + i);
        if (character == '\0' || length + 6 > size)
        {
            break;
        }
        length += (size_t)snprintf(out + length, size - length,
                                   character >= ' ' && character <= '~' &&
                                           character != '"'
                                       ? "%c"
                                       : "\\x%02x",
                                   character);
    }
    out[length++] = '"';
    out[length] = '\0';
    return length;
}

static void trace_call(const struct sdk_entry *entry, const uint32_t *saved)
{
    char line[TRACE_LINE_MAX];
    size_t length =
        (size_t)snprintf(line, sizeof line, "%lu %s",
                         (unsigned long)hardware_micros(), entry->name);
    uint32_t word = 0;
    for (const char *kind = entry->arguments;
         *kind != '\0' && length + ARGUMENT_TEXT_MAX < sizeof line; kind++)
    {
        if (*kind == 'd' || *kind == 'q')
        {
            word += word & 1;
        }
        uint32_t value = argument_word(saved, word);
        char *out = line + length;
        size_t size = sizeof line - length;
        out[0] = ' ';
        length++;
        out++;
        size--;
        switch (*kind)
        {
        case 'D':
            length += (size_t)snprintf(out, size, "port%ld",
                                       (long)device_index(value) + 1);
            break;
        case 's':
            length += describe_string(out, size, value);
            break;
        case 'p':
        case 'v':
            length += (size_t)snprintf(out, size, value ? "ptr" : "null");
            break;
        case 'd':
        {
            union
            {
                uint32_t words[2];
                double number;
            } bits = {.words = {value, argument_word(saved, word + 1)}};
            length += (size_t)snprintf(out, size, "%.9g", bits.number);
            word++;
            break;
        }
        case 'q':
            word++;
            length += (size_t)snprintf(out, size, "%lu", (unsigned long)value);
            break;
        case 'b':
            length += (size_t)snprintf(out, size, "%lu",
                                       (unsigned long)(value & 0xFF));
            break;
        default:
            length += (size_t)snprintf(out, size, "%ld", (long)value);
            break;
        }
        word++;
    }
    line[length++] = '\n';
    if (trace_length + length > sizeof trace_buffer)
    {
        trace_flush();
    }
    memcpy(trace_buffer + trace_length, line, length);
    trace_length += length;
}

static void trace_on_own_stack(const struct sdk_entry *entry,
                               const uint32_t *saved)
{
    static uint64_t stack[TRACE_STACK_SIZE / sizeof(uint64_t)];
    register const struct sdk_entry *first __asm__("r0") = entry;
    register const uint32_t *second __asm__("r1") = saved;
    __asm__ volatile(
        "mov r4, sp\n"
        "mov sp, %2\n"
        "blx %3\n"
        "mov sp, r4"
        : "+r"(first), "+r"(second)
        : "r"(stack + sizeof stack / sizeof *stack), "r"(trace_call)
        : "r2", "r3", "r4", "r12", "lr", "cc", "memory", "d0", "d1", "d2", "d3",
          "d4", "d5", "d6", "d7", "d16", "d17", "d18", "d19", "d20", "d21",
          "d22", "d23", "d24", "d25", "d26", "d27", "d28", "d29", "d30", "d31");
}

static const struct sdk_response *find_response(const struct sdk_state *state,
                                                int32_t port)
{
    if (port >= 0 && state->responses[port + 1].set)
    {
        return &state->responses[port + 1];
    }
    return state->responses[0].set ? &state->responses[0] : NULL;
}

__attribute__((used)) void *sdk_dispatch(uint32_t slot, uint32_t *saved)
{
    const struct sdk_entry *entry = &sdk_table[slot];
    if (entry->name == NULL)
    {
        host_log("emulator: unlisted SDK call at slot offset 0x%03lx from "
                 "0x%08lx\n",
                 (unsigned long)slot * SLOT_SIZE,
                 (unsigned long)saved[SAVED_WORDS - 1]);
        host_exit(EXIT_UNKNOWN_CALL);
    }

    uint32_t lock = interrupts_lock();
    struct sdk_state *state = &states[slot];
    int32_t port = entry->arguments[0] == 'D' ? device_index(saved[0]) : -1;
    state->count++;
    state->last.sequence = ++call_sequence;
    state->last.port = port;
    for (uint32_t i = 0; i < EMULATOR_ARGUMENT_WORDS; i++)
    {
        state->last.words[i] = argument_word(saved, i);
    }
    if (tracing)
    {
        trace_on_own_stack(entry, saved);
    }
    if (time_limit != 0 && hardware_micros() > time_limit)
    {
        host_log("emulator: time limit reached\n");
        host_exit(EXIT_REQUESTED + 1);
    }

    void *target = entry->implementation;
    const struct sdk_response *response = find_response(state, port);
    if (state->output.size > 0)
    {
        void *out = (void *)argument_word(saved, state->output.argument);
        if (out != NULL)
        {
            memcpy(out, state->output.data, state->output.size);
        }
        target = NULL;
    }
    if (response != NULL || target == NULL)
    {
        uint64_t value = response != NULL ? response->value : 0;
        saved[0] = (uint32_t)value;
        saved[1] = (uint32_t)(value >> 32);
        target = NULL;
    }
    interrupts_unlock(lock);
    return target;
}

static EMULATOR_CALL void control_exit(int code) { host_exit(code); }

static EMULATOR_CALL void control_log(const char *text)
{
    host_log("%s", text);
}

static EMULATOR_CALL void control_reset(void)
{
    uint32_t lock = interrupts_lock();
    memset(states, 0, sizeof states);
    devices_reset();
    display_reset();
    interrupts_unlock(lock);
}

static EMULATOR_CALL void control_plug(uint32_t port, uint32_t type)
{
    if (port < DEVICE_COUNT)
    {
        devices[port].type = (V5_DeviceType)type;
    }
}

static EMULATOR_CALL void control_respond(const char *name, int32_t port,
                                          uint64_t value)
{
    sdk_store(name, port, value);
}

static EMULATOR_CALL void control_respond_data(const char *name,
                                               uint32_t argument,
                                               const void *data, uint32_t size)
{
    states[sdk_find(name)].output = (struct sdk_output){
        .data = data,
        .argument = argument,
        .size = size,
    };
}

static EMULATOR_CALL uint32_t control_count(const char *name)
{
    return states[sdk_find(name)].count;
}

static EMULATOR_CALL bool control_last(const char *name,
                                       struct emulator_call *call)
{
    const struct sdk_state *state = &states[sdk_find(name)];
    *call = state->last;
    return state->count > 0;
}

static EMULATOR_CALL void control_trace(bool enabled) { tracing = enabled; }

static EMULATOR_CALL void control_mark(const char *text)
{
    uint32_t lock = interrupts_lock();
    size_t length = strlen(text);
    if (length > sizeof trace_buffer - TRACE_MARK_EXTRA)
    {
        length = sizeof trace_buffer - TRACE_MARK_EXTRA;
    }
    if (trace_length + length + TRACE_MARK_EXTRA > sizeof trace_buffer)
    {
        trace_flush();
    }
    trace_buffer[trace_length++] = '#';
    trace_buffer[trace_length++] = ' ';
    memcpy(trace_buffer + trace_length, text, length);
    trace_length += length;
    trace_buffer[trace_length++] = '\n';
    interrupts_unlock(lock);
}

static EMULATOR_CALL const char *control_options(void) { return options; }

static const struct emulator_control control = {
    .magic = EMULATOR_MAGIC,
    .exit = control_exit,
    .log = control_log,
    .reset = control_reset,
    .plug = control_plug,
    .respond = control_respond,
    .respond_data = control_respond_data,
    .count = control_count,
    .last = control_last,
    .trace = control_trace,
    .serial_input = serial_input,
    .serial_attached = serial_attached,
    .competition = devices_competition,
    .touch = devices_touch,
    .controller = devices_controller,
    .controller_value = devices_controller_value,
    .card = files_card,
    .card_error = files_error,
    .pixel = display_pixel,
    .screenshot = display_screenshot,
    .interrupt = hardware_interrupt,
    .raise = hardware_raise,
    .options = control_options,
    .mark = control_mark,
};

static void enable_mmu(void)
{
    for (uint32_t section = 0; section < SECTION_COUNT; section++)
    {
        uint32_t base = section * SECTION_SIZE;
        uint32_t entry = 0;
        if (section > 0 && base < USER_END)
        {
            entry = base | SECTION_RAM;
        }
        else if (base >= IO_START)
        {
            entry = base | SECTION_DEVICE;
        }
        translation_table[section] = entry;
    }
    uint32_t value = (uint32_t)translation_table;
    __asm__ volatile("mcr p15, 0, %0, c2, c0, 0" : : "r"(value));
    value = 0;
    __asm__ volatile("mcr p15, 0, %0, c2, c0, 2" : : "r"(value));
    value = 1;
    __asm__ volatile("mcr p15, 0, %0, c3, c0, 0" : : "r"(value));
    __asm__ volatile("mcr p15, 0, %0, c8, c7, 0" : : "r"(value));
    __asm__ volatile("dsb\n isb\n mrc p15, 0, %0, c1, c0, 0" : "=r"(value));
    value |= CONTROL_ENABLE;
    value &= ~(CONTROL_ALIGNMENT | CONTROL_FLAG_ACCESS);
    __asm__ volatile("mcr p15, 0, %0, c1, c0, 0\n isb" : : "r"(value));
}

static void install_table(void)
{
    volatile uint32_t *table = (volatile uint32_t *)V5_JUMP_TABLE_START;
    for (uint32_t slot = 0; slot < SLOT_COUNT; slot++)
    {
        table[slot] = (uint32_t)sdk_thunks + slot * 8;
    }
    table[SLOT_COUNT] = SYSTEM_VERSION;
    table[SLOT_COUNT + 1] = 0;
    *(volatile uint32_t *)EMULATOR_ADDRESS = (uint32_t)&control;
}

static void parse_options(void)
{
    int file = host_open(OPTIONS_FILE, false);
    if (file >= 0)
    {
        host_read(file, options, sizeof options - 1);
    }
    system_configure(strstr(options, "layout=hot") != NULL ? COLD_LINK_ADDRESS
                                                           : 0);
    tracing = strstr(options, "trace=on") != NULL;
    const char *limit = strstr(options, "limit=");
    if (limit != NULL)
    {
        time_limit =
            (uint64_t)strtoul(limit + strlen("limit="), NULL, 10) * 1000;
    }
}

__attribute__((used, noreturn)) void emulator_fault(uint32_t kind,
                                                    uint32_t address)
{
    static const char *const names[] = {"undefined instruction",
                                        "supervisor call",
                                        "prefetch abort",
                                        "data abort",
                                        "interrupt",
                                        "fast interrupt"};
    uint32_t fault_address;
    __asm__ volatile("mrc p15, 0, %0, c6, c0, 0" : "=r"(fault_address));
    host_log("emulator: unhandled %s at 0x%08lx, fault address 0x%08lx\n",
             names[kind], (unsigned long)address, (unsigned long)fault_address);
    host_exit(EXIT_FAULT);
}

__attribute__((used, noreturn)) void emulator_main(void)
{
    enable_mmu();
    hardware_initialize();
    install_table();
    parse_options();
    serial_initialize();
    devices_reset();
    display_reset();
    bool crossed = strstr(options, "loopback=crossed") != NULL;
    wire_reset(crossed || strstr(options, "loopback=on") != NULL, crossed);
    if (strstr(options, "robot=on") != NULL)
    {
        drivetrain_connect();
    }

    if (*(const uint32_t *)USER_SIGNATURE != V5_SIG_MAGIC)
    {
        host_log("emulator: no program signature at 0x%08x\n", USER_SIGNATURE);
        host_exit(EXIT_USAGE);
    }
    __asm__ volatile("cpsie if");
    ((void (*)(void))USER_ENTRY)();
    host_log("emulator: the program returned\n");
    host_exit(EXIT_FAULT);
}
