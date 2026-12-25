/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <atomic>
#include <cerrno>
#include <cstdlib>
#include <malloc.h>
#include <reent.h>
#include <stdexcept>

extern "C"
{
#include <envlock.h>
}

#include "main.h"
#include "pros/apix.h"
#include "report.hpp"
#include "v5_apitypes.h"

#define PRIORITY_SHIFT 3
#define OUTER_PRIORITY (28u << PRIORITY_SHIFT)
#define INNER_PRIORITY (20u << PRIORITY_SHIFT)
#define OUTER_ID 1
#define INNER_ID 2
#define BSS_WORDS 4096
#define INITIALIZED_VALUE 0x5AA55AA5u
#define REGISTER_TASKS 3
#define REGISTER_ROUNDS 40
#define REGISTER_ITERATIONS 400
#define TICK_SAMPLE_MS 200
#define TICK_TOLERANCE_US 1100
#define IRQ_ROUNDS 200
#define OVERFLOW_FRAME_BYTES 512
#define UNMAPPED_ADDRESS 0x100u
#define EXIT_STATUS 5
#define DEEP_FRAMES 60
#define MOTOR_PORT 4
#define OUTPUT_LINES 80

using report::check;
using report::option_names;

extern "C" std::uint32_t register_check(std::uint32_t seed,
                                        std::uint32_t iterations);

extern "C" void rtos_suspend_all();
extern "C" void undefined_arm_instruction();

static std::uint32_t bss_words[BSS_WORDS];
static std::uint32_t initialized_word = INITIALIZED_VALUE;
static int constructor_order;
static std::uint32_t dirty_bss_words;

struct constructor_probe
{
    int position;
    constructor_probe() : position(++constructor_order)
    {
        for (std::uint32_t word : bss_words)
        {
            dirty_bss_words += word != 0;
        }
    }
};

static constructor_probe first_probe;
static constructor_probe second_probe;

static std::atomic<std::uint32_t> register_failures{0};
static std::atomic<std::uint32_t> outer_runs{0};
static std::atomic<std::uint32_t> inner_runs{0};
static std::atomic<std::uint32_t> nested_runs{0};
static std::atomic<bool> outer_active{false};

static void inner_interrupt(void *)
{
    inner_runs++;
    nested_runs += outer_active.load();
    __asm__ volatile("vmov.i32 q0, #0\n vmov.i32 q8, #0\n vmov.i32 q15, #0"
                     :
                     :
                     : "q0", "q8", "q15");
}

static void outer_interrupt(void *)
{
    outer_active = true;
    outer_runs++;
    emulator()->raise(INNER_ID);
    outer_active = false;
}

static void register_worker(void *param)
{
    std::uint32_t seed = reinterpret_cast<std::uintptr_t>(param);
    for (std::uint32_t i = 0; i < REGISTER_ROUNDS; i++)
    {
        register_failures += register_check(seed + i, REGISTER_ITERATIONS) != 0;
        pros::c::task_delay(i % 2);
    }
}

static void test_boot()
{
    check(dirty_bss_words == 0, "port.bss_zeroed", "(%lu dirty words)",
          (unsigned long)dirty_bss_words);
    check(initialized_word == INITIALIZED_VALUE, "port.data_initialized");
    check(first_probe.position == 1 && second_probe.position == 2,
          "port.constructors_in_order");
}

static void test_tick()
{
    std::uint32_t tick = pros::millis();
    while (pros::millis() == tick)
    {
    }
    std::uint64_t start = pros::micros();
    std::uint32_t start_tick = pros::millis();
    pros::delay(TICK_SAMPLE_MS);
    std::int64_t elapsed = pros::micros() - start;
    std::uint32_t ticks = pros::millis() - start_tick;
    check(ticks == TICK_SAMPLE_MS &&
              std::llabs(elapsed - TICK_SAMPLE_MS * 1000) < TICK_TOLERANCE_US,
          "port.tick_rate", "(%lu ticks in %ld us)", (unsigned long)ticks,
          (long)elapsed);
}

static void test_interrupts()
{
    emulator()->interrupt(OUTER_ID, OUTER_PRIORITY, outer_interrupt, nullptr);
    emulator()->interrupt(INNER_ID, INNER_PRIORITY, inner_interrupt, nullptr);
    for (int i = 0; i < IRQ_ROUNDS; i++)
    {
        emulator()->raise(OUTER_ID);
    }
    check(outer_runs == IRQ_ROUNDS && inner_runs == IRQ_ROUNDS &&
              nested_runs == IRQ_ROUNDS,
          "port.interrupts_nest", "(%lu outer, %lu inner, %lu nested)",
          (unsigned long)outer_runs.load(), (unsigned long)inner_runs.load(),
          (unsigned long)nested_runs.load());
}

static void test_registers()
{
    pros::task_t tasks[REGISTER_TASKS];
    std::uintptr_t seed = 1;
    for (pros::task_t &task : tasks)
    {
        task = pros::c::task_create(
            register_worker, reinterpret_cast<void *>(seed++ << 8),
            TASK_PRIORITY_DEFAULT, TASK_STACK_DEPTH_DEFAULT, "registers");
    }
    for (int i = 0; i < IRQ_ROUNDS; i++)
    {
        emulator()->raise(OUTER_ID);
        pros::delay(1);
    }
    pros::delay(TICK_SAMPLE_MS);
    check(register_failures == 0, "port.registers_survive_switches",
          "(%lu failures)", (unsigned long)register_failures.load());
}

static std::atomic<bool> preemptor_ran{false};

static void preemptor(void *) { preemptor_ran = true; }

static bool blocks_preemption(void (*lock)(struct _reent *),
                              void (*unlock)(struct _reent *))
{
    preemptor_ran = false;
    lock(_REENT);
    pros::c::task_create(preemptor, nullptr, TASK_PRIORITY_MAX - 1,
                         TASK_STACK_DEPTH_MIN, "preemptor");
    bool held = !preemptor_ran;
    unlock(_REENT);
    return held && preemptor_ran;
}

static void test_newlib_locks()
{
    check(blocks_preemption(__malloc_lock, __malloc_unlock),
          "port.malloc_lock_stops_other_tasks");
    check(blocks_preemption(__env_lock, __env_unlock),
          "port.env_lock_stops_other_tasks");
}

__attribute__((noinline)) static int overflow(int depth)
{
    volatile char frame[OVERFLOW_FRAME_BYTES];
    frame[0] = static_cast<char>(depth);
    pros::delay(1);
    return overflow(depth + 1) + frame[0];
}

static void overflow_worker(void *) { overflow(0); }

__attribute__((noinline)) __attribute__((noinline)) static int
deep_abort(int depth)
{
    if (depth == 0)
    {
        *reinterpret_cast<volatile std::uint32_t *>(UNMAPPED_ADDRESS) = 1;
        return 0;
    }
    volatile int below = deep_abort(depth - 1);
    return below + 1;
}

__attribute__((noinline)) static void run_case()
{
    if (option_names("case", "abort_after_output"))
    {
        for (int i = 0; i < OUTPUT_LINES; i++)
        {
            std::printf("filler line %d\n", i);
        }
        *reinterpret_cast<volatile std::uint32_t *>(UNMAPPED_ADDRESS) = 1;
    }
    if (option_names("case", "data_abort"))
    {
        *reinterpret_cast<volatile std::uint32_t *>(UNMAPPED_ADDRESS) = 1;
    }
    if (option_names("case", "deep_abort"))
    {
        deep_abort(DEEP_FRAMES);
    }
    if (option_names("case", "plain_abort"))
    {
        emulator()->plug(MOTOR_PORT - 1, kDeviceTypeMotorSensor);
        pros::delay(TICK_SAMPLE_MS);
        emulator()->trace(true);
        pros::c::serctl(SERCTL_DISABLE_COBS, nullptr);
        *reinterpret_cast<volatile std::uint32_t *>(UNMAPPED_ADDRESS) = 1;
    }
    if (option_names("case", "prefetch_abort"))
    {
        reinterpret_cast<void (*)()>(UNMAPPED_ADDRESS)();
    }
    if (option_names("case", "undefined_arm"))
    {
        undefined_arm_instruction();
    }
    if (option_names("case", "undefined_thumb"))
    {
        __asm__ volatile(".inst.n 0xde00");
    }
    if (option_names("case", "assert"))
    {
        rtos_suspend_all();
        pros::c::task_delay(1);
    }
    if (option_names("case", "stack_overflow"))
    {
        pros::c::task_create(overflow_worker, nullptr, TASK_PRIORITY_DEFAULT,
                             TASK_STACK_DEPTH_MIN, "overflower");
        pros::delay(TICK_SAMPLE_MS);
    }
    if (option_names("case", "exit"))
    {
        std::printf("last words");
        std::exit(EXIT_STATUS);
    }
    if (option_names("case", "abort"))
    {
        std::abort();
    }
    if (option_names("case", "unknown_exception"))
    {
        throw EXIT_STATUS;
    }
    if (option_names("case", "exception"))
    {
        throw std::runtime_error("thrown by the port suite");
    }
}

void initialize()
{
    if (std::strstr(emulator()->options(), "case=") != nullptr)
    {
        run_case();
        __asm__ volatile("");
        return;
    }
    test_boot();
    test_tick();
    test_interrupts();
    test_registers();
    test_newlib_locks();
    report::finish();
}

void disabled() {}

void competition_initialize() {}

void autonomous() {}

void opcontrol() { report::check(true, "port.opcontrol_reached"); }
