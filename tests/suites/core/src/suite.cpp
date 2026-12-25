/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include "suite.hpp"
#include "report.hpp"

#include <cerrno>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <exception>

namespace suite
{

static const char *current_section = "none";

static void emit(const char *kind, const char *name, const char *fmt,
                 va_list args)
{
    char full_name[SUITE_TEXT_MAX];
    snprintf(full_name, sizeof full_name, "%s.%s", current_section, name);
    report::line(kind, full_name, fmt, args);
}

void begin(const char *name) { current_section = name; }

bool check(bool ok, const char *name, const char *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    emit(ok ? "PASS" : "FAIL", name, fmt, args);
    va_end(args);
    report::failures += !ok;
    return ok;
}

void note(const char *name, const char *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    emit("NOTE", name, fmt, args);
    va_end(args);
}

void info(const char *name, const char *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    emit("INFO", name, fmt, args);
    va_end(args);
}

void skip(const char *name, const char *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    emit("SKIP", name, fmt, args);
    va_end(args);
}

bool supported(const char *name)
{
    char full_name[SUITE_TEXT_MAX];
    snprintf(full_name, sizeof full_name, "%s.%s", current_section, name);
    return report::supported(full_name);
}

bool is_bromine()
{
#ifdef BROMINE_VERSION
    return true;
#else
    return false;
#endif
}

bool check_error(std::int32_t result, int expected_errno, const char *name)
{
    int seen = errno;
    return check(result == PROS_ERR && seen == expected_errno, name,
                 "(return %ld, errno %d %s, want %d %s)", (long)result, seen,
                 strerror(seen), expected_errno, strerror(expected_errno));
}

bool check_error_f(double result, int expected_errno, const char *name)
{
    int seen = errno;
    return check(std::isinf(result) && seen == expected_errno, name,
                 "(return %g, errno %d %s, want %d %s)", result, seen,
                 strerror(seen), expected_errno, strerror(expected_errno));
}

bool check_near(double value, double expected, double tolerance,
                const char *name)
{
    return check(std::fabs(value - expected) <= tolerance, name,
                 "(%.6g, want %.6g +/- %.3g)", value, expected, tolerance);
}

bool check_range(double value, double low, double high, const char *name)
{
    return check(value >= low && value <= high, name, "(%.6g, want %.6g..%.6g)",
                 value, low, high);
}

bool wait_for(bool (*condition)(), std::uint32_t timeout_ms)
{
    std::uint32_t start = pros::millis();
    while (!condition())
    {
        if (pros::millis() - start >= timeout_ms)
        {
            return false;
        }
        pros::delay(1);
    }
    return true;
}

std::uint32_t first_empty_port()
{
    for (std::uint8_t port = 1; port <= 21; port++)
    {
        if (pros::c::registry_get_plugged_type(port - 1) ==
                pros::c::E_DEVICE_NONE &&
            pros::c::registry_get_bound_type(port - 1) ==
                pros::c::E_DEVICE_NONE)
        {
            return port;
        }
    }
    return 0;
}

bool second_empty_port(std::uint8_t *first, std::uint8_t *second)
{
    *first = 0;
    *second = 0;
    for (std::uint8_t port = 1; port <= 21; port++)
    {
        if (pros::c::registry_get_plugged_type(port - 1) ==
                pros::c::E_DEVICE_NONE &&
            pros::c::registry_get_bound_type(port - 1) ==
                pros::c::E_DEVICE_NONE)
        {
            if (!*first)
            {
                *first = port;
            }
            else
            {
                *second = port;
                return true;
            }
        }
    }
    return false;
}

static const section table[] = {
    {"boot", test_boot, "startup order, task names, versions"},
    {"time", test_time, "millis, micros, delays, POSIX clocks"},
    {"tasks", test_tasks, "task API, states, priorities, deletion"},
    {"notify", test_notify, "task notifications and delete notifications"},
    {"task_cpp", test_task_cpp, "pros::Task"},
    {"sync", test_sync, "mutexes, semaphores, queues"},
    {"sync_cpp", test_sync_cpp, "pros::Mutex, RecursiveMutex, MutexVar"},
    {"fpu", test_fpu, "floating point across context switches"},
    {"libc", test_libc, "newlib: printf, strings, heap, math"},
    {"cpp", test_cpp, "C++ runtime: exceptions, RTTI, STL"},
    {"c_api", test_c_api, "the C API from a C file"},
    {"vfs", test_vfs, "file table, streams, error codes"},
    {"serial", test_serial, "serial output (check the terminal too)"},
    {"usd", test_usd, "microSD card"},
    {"registry", test_registry, "port registry and binding"},
    {"smart", test_smart_ports, "every device API on empty and invalid ports"},
    {"devices_cpp", test_devices_cpp, "C++ device classes on empty ports"},
    {"adi", test_adi, "built-in ADI ports (nothing plugged in)"},
    {"adi_cpp", test_adi_cpp, "pros::adi classes"},
    {"system", test_system, "battery, competition, controller"},
    {"screen", test_screen, "screen drawing with read-back"},
};

void run_all()
{
    for (const section &entry : table)
    {
        if (!report::selected(entry.name))
        {
            continue;
        }
        try
        {
            entry.run();
        }
        catch (const std::exception &e)
        {
            check(false, "uncaught_exception", "(%s)", e.what());
        }
    }
}

} // namespace suite
