/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "FreeRTOS.h"
#include "stream_buffer.h"

#include "kapi.h"
#include "rtos/ticks.h"
#include "system/dev/banner.h"
#include "system/dev/ser.h"
#include "v5_api.h"

#define DAEMON_NAME "Serial Daemon (PROS)"
#define DAEMON_PRIORITY (TASK_PRIORITY_MIN + 1)
#define DAEMON_STACK_DEPTH TASK_STACK_DEPTH_MIN
#define INPUT_STORAGE_SIZE 0x1000
#define INPUT_TRIGGER_LEVEL 1
#define NO_DATA -1
#define POLL_DELAY_MS 1
#define BANNER_DELAY_MS 20
#define BITS_PER_BYTE 8
#define COMMAND_PREFIX_LENGTH 2
#define COMMAND_HEADER_LENGTH (COMMAND_PREFIX_LENGTH + 1)
#define STREAM_ID_LENGTH 4

struct ser_command
{
    uint8_t code;
    bool takes_stream_id;
    void (*run)(uint32_t stream_id);
};

static const uint8_t command_prefix[COMMAND_PREFIX_LENGTH] = {'p', 'R'};

static StaticStreamBuffer_t input_buffer;
static uint8_t input_storage[INPUT_STORAGE_SIZE];
static StreamBufferHandle_t input;

static task_stack_t daemon_stack[DAEMON_STACK_DEPTH];
static static_task_s_t daemon_buffer;

static void report_alive(uint32_t stream_id)
{
    (void)stream_id;
    fputs("Status: alive\n", stderr);
}

static void print_small_banner(uint32_t stream_id)
{
    (void)stream_id;
    task_delay(BANNER_DELAY_MS);
    banner_print_small();
}

static void print_large_banner(uint32_t stream_id)
{
    (void)stream_id;
    task_delay(BANNER_DELAY_MS);
    banner_print_large();
}

static void activate_stream(uint32_t stream_id)
{
    serctl(SERCTL_ACTIVATE, (void *)(uintptr_t)stream_id);
}

static void deactivate_stream(uint32_t stream_id)
{
    serctl(SERCTL_DEACTIVATE, (void *)(uintptr_t)stream_id);
}

static void enable_cobs(uint32_t stream_id)
{
    (void)stream_id;
    serctl(SERCTL_ENABLE_COBS, NULL);
}

static void disable_cobs(uint32_t stream_id)
{
    (void)stream_id;
    serctl(SERCTL_DISABLE_COBS, NULL);
}

static const struct ser_command commands[] = {
    {'a', false, report_alive},       {'b', false, print_small_banner},
    {'B', false, print_large_banner}, {'e', true, activate_stream},
    {'d', true, deactivate_stream},   {'c', false, enable_cobs},
    {'r', false, disable_cobs},
};

static uint8_t read_byte(void)
{
    int32_t byte;
    while ((byte = vexSerialReadChar(SER_USB_CHANNEL)) == NO_DATA)
    {
        task_delay(POLL_DELAY_MS);
    }
    return (uint8_t)byte;
}

static void forward(const uint8_t *bytes, size_t length)
{
    xStreamBufferSend(input, bytes, length, portMAX_DELAY);
}

static size_t read_header(uint8_t header[COMMAND_HEADER_LENGTH])
{
    for (size_t i = 0; i < COMMAND_PREFIX_LENGTH; i++)
    {
        header[i] = read_byte();
        if (header[i] != command_prefix[i])
        {
            return i + 1;
        }
    }
    header[COMMAND_PREFIX_LENGTH] = read_byte();
    return COMMAND_HEADER_LENGTH;
}

static const struct ser_command *find_command(uint8_t code)
{
    for (size_t i = 0; i < sizeof(commands) / sizeof(*commands); i++)
    {
        if (commands[i].code == code)
        {
            return &commands[i];
        }
    }
    return NULL;
}

static uint32_t read_stream_id(void)
{
    uint32_t stream_id = 0;
    for (size_t i = 0; i < STREAM_ID_LENGTH; i++)
    {
        stream_id |= (uint32_t)read_byte() << (i * BITS_PER_BYTE);
    }
    return stream_id;
}

static void ser_daemon(void *parameter)
{
    (void)parameter;
    banner_print_large();
    for (;;)
    {
        uint8_t header[COMMAND_HEADER_LENGTH];
        size_t length = read_header(header);
        const struct ser_command *command =
            length == COMMAND_HEADER_LENGTH
                ? find_command(header[COMMAND_PREFIX_LENGTH])
                : NULL;
        if (command == NULL)
        {
            forward(header, length);
            continue;
        }
        command->run(command->takes_stream_id ? read_stream_id() : 0);
    }
}

bool ser_input_read(uint8_t *byte, uint32_t timeout)
{
    return xStreamBufferReceive(input, byte, 1, timeout_to_ticks(timeout)) == 1;
}

void ser_daemon_initialize(void)
{
    input = xStreamBufferCreateStatic(INPUT_STORAGE_SIZE, INPUT_TRIGGER_LEVEL,
                                      input_storage, &input_buffer);
    task_create_static(ser_daemon, NULL, DAEMON_PRIORITY, DAEMON_STACK_DEPTH,
                       DAEMON_NAME, daemon_stack, &daemon_buffer);
}
