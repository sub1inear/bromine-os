/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <cstdio>
#include <exception>

#include "FreeRTOS.h"
#include "task.h"

#include "system/cpp_support.h"
#include "system/messages.h"
#include "v5_api.h"

namespace
{
constexpr int error_screen_line = 5;

[[maybe_unused]] void report_exception(const char *what)
{
    const char *task = pcTaskGetName(nullptr);
    std::fprintf(stderr, MESSAGE_ERROR "unhandled exception in task %s: %s\n",
                 task, what);
    vexDisplayString(error_screen_line,
                     MESSAGE_ERROR "unhandled exception in task %s", task);
    vexDisplayString(error_screen_line + 1, "Details: %s", what);
}
} // namespace

extern "C" void task_fn_wrapper(void (*function)(void *), void *parameters)
{
#ifdef __cpp_exceptions
    try
    {
        function(parameters);
    }
    catch (const std::exception &exception)
    {
        report_exception(exception.what());
    }
    catch (...)
    {
        report_exception("unknown exception type");
    }
#else
    function(parameters);
#endif
}

__attribute__((weak)) void initialize() {}
__attribute__((weak)) void competition_initialize() {}
__attribute__((weak)) void autonomous() {}
__attribute__((weak)) void opcontrol() {}
__attribute__((weak)) void disabled() {}

extern "C" void cpp_initialize() { initialize(); }
extern "C" void cpp_competition_initialize() { competition_initialize(); }
extern "C" void cpp_autonomous() { autonomous(); }
extern "C" void cpp_opcontrol() { opcontrol(); }
extern "C" void cpp_disabled() { disabled(); }
