/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <cstdio>
#include <exception>
#include <stdexcept>

#include "system/cpp_support.h"
#include "v5_api.h"

namespace
{
constexpr int message_first_line = 5;

void report_exception(const char *kind, const char *what)
{
    vexDisplayString(message_first_line, "%s", kind);
    vexDisplayString(message_first_line + 1, "%s", what);
    vexDisplayString(message_first_line + 2,
                     "Note: open terminal for error message");
}
} // namespace

extern "C" void task_fn_wrapper(void (*function)(void *), void *parameters)
{
#ifdef __cpp_exceptions
    try
    {
        function(parameters);
    }
    catch (const std::runtime_error &error)
    {
        std::fprintf(stderr, "Runtime error: %s \n", error.what());
        report_exception("A runtime error occurred:", error.what());
    }
    catch (const std::exception &exception)
    {
        std::fprintf(stderr, "Exception occurred: %s \n", exception.what());
        report_exception("An exception occurred:", exception.what());
    }
    catch (...)
    {
        std::fprintf(stderr, "Unknown error occurred. \n");
        vexDisplayString(message_first_line, "An unknown error occurred");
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
