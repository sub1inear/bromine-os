/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <cerrno>
#include <cstdarg>
#include <cstdio>
#include <iostream>
#include <stdexcept>
#include <string>

#include "main.h"
#include "pros/apix.h"
#include "report.hpp"
#include "v5_api.h"

#define RUN_MS 955
#define OBSERVER_PRIORITY 15
#define SERIAL_PORTS 2
#define REUSE_STACK 0x800
#define REUSE_TASK_WORDS 128
#define REUSE_ROUNDS 5
#define REUSE_LIFE_MS 20
#define FLUSH_MS 100

namespace adi_program
{
#include "programs/adi.cpp"
}
namespace basic_program
{
#include "programs/basic_test.cpp"
}
namespace exceptions_program
{
#include "programs/exceptions.cpp"
}
namespace ext_adi_program
{
#include "programs/ext_adi.cpp"
}
namespace serial_program
{
#include "programs/generic_serial.cpp"
}
namespace serial_file_program
{
#include "programs/generic_serial_file.cpp"
}
namespace gyro_program
{
#include "programs/gyro.cpp"
}
namespace pneumatics_program
{
#include "programs/pnuematics.cpp"
}
namespace segfault_program
{
#include "programs/segfault.cpp"
}
namespace simple_names_program
{
#include "programs/simple_names.cpp"
}
namespace vision_program
{
#include "programs/vision_test.cpp"
}

extern "C"
{
void basic_test_c();
void gyro_c();
void simple_names_c();
void static_tast_states_c();
void task_notify_when_deleting_c();
void test_errno_reentrancy();
void test_mutex();
void test_all();
pros::task_t task_create_static(pros::task_fn_t function, void *parameters,
                                std::uint32_t priority, std::size_t stack_depth,
                                const char *name, std::uint32_t *stack,
                                void *task);
}

static void reuse_static_task()
{
    static std::uint32_t stack[REUSE_STACK];
    static std::uint64_t task[REUSE_TASK_WORDS];
    static volatile int runs;
    for (int round = 0; round < REUSE_ROUNDS; round++)
    {
        task_create_static([](void *) { runs = runs + 1; }, nullptr,
                           OBSERVER_PRIORITY, REUSE_STACK, "finishes", stack,
                           task);
        task_create_static(
            [](void *)
            {
                pros::delay(REUSE_LIFE_MS);
                runs = runs + 1;
            },
            nullptr, OBSERVER_PRIORITY, REUSE_STACK, "lives", stack, task);
        pros::delay(FLUSH_MS);
    }
    report::check(runs == 2 * REUSE_ROUNDS, "samples.static_task_reused",
                  "(%d runs)", runs);
}

struct program
{
    const char *name;
    void (*run)();
    bool finishes;
};

static const program programs[] = {
    {"adi", adi_program::opcontrol, false},
    {"basic_test_c", basic_test_c, false},
    {"basic_test", basic_program::opcontrol, false},
    {"errno_reentrancy", test_errno_reentrancy, false},
    {"exceptions", exceptions_program::test_exceptions, false},
    {"ext_adi", ext_adi_program::opcontrol, false},
    {"generic_serial", serial_program::opcontrol, true},
    {"generic_serial_file", serial_file_program::opcontrol, true},
    {"gyro_c", gyro_c, false},
    {"gyro", gyro_program::opcontrol, false},
    {"mutexes", test_mutex, false},
    {"pnuematics", pneumatics_program::opcontrol, false},
    {"segfault", segfault_program::initialize, false},
    {"static_tast_states", static_tast_states_c, false},
    {"task_notify_when_deleting", task_notify_when_deleting_c, false},
    {"reuse_static_task", reuse_static_task, false},
    {"vision_test", vision_program::opcontrol, false},
};

extern void (*const compiled_only[])();
void (*const compiled_only[])() = {simple_names_c,
                                   simple_names_program::opcontrol, test_all};

static void observe(void *)
{
    pros::delay(RUN_MS);
    emulator()->trace(false);
    report::finish();
}

void initialize() {}

void opcontrol()
{
    for (const program &entry : programs)
    {
        if (!report::option_names("program", entry.name))
        {
            continue;
        }
        if (entry.finishes)
        {
            for (int port = 0; port < SERIAL_PORTS; port++)
            {
                emulator()->plug(port, kDeviceTypeGenericSerial);
            }
            entry.run();
            pros::delay(FLUSH_MS);
            report::finish();
        }
        pros::c::task_create(observe, nullptr, OBSERVER_PRIORITY,
                             TASK_STACK_DEPTH_DEFAULT, "observer");
        emulator()->mark(entry.name);
        emulator()->trace(true);
        entry.run();
        while (true)
        {
            pros::delay(RUN_MS);
        }
    }
    report::check(false, "samples.unknown_program");
    report::finish();
}
