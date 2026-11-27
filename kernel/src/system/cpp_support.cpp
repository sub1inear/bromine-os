/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <cstdio>
#include <exception>

#include "FreeRTOS.h"
#include "semphr.h"
#include "task.h"

#include "rtos/scheduler.h"
#include "system/cpp_support.h"
#include "system/messages.h"
#include "v5_api.h"

namespace
{
constexpr int error_screen_line = 5;

constexpr unsigned guard_done = 0;
constexpr unsigned guard_pending = 1;
constexpr unsigned guard_locked = 2;

StaticSemaphore_t guard_lock_buffer;
SemaphoreHandle_t guard_lock;

volatile unsigned char *guard_bytes(int *guard)
{
    return reinterpret_cast<volatile unsigned char *>(guard);
}

void guard_unlock(volatile unsigned char *bytes)
{
    if (bytes[guard_locked])
    {
        bytes[guard_locked] = 0;
        xSemaphoreGiveRecursive(guard_lock);
    }
}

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

extern "C" void guard_initialize(void)
{
    guard_lock = xSemaphoreCreateRecursiveMutexStatic(&guard_lock_buffer);
}

extern "C" int __wrap___cxa_guard_acquire(int *guard)
{
    volatile unsigned char *bytes = guard_bytes(guard);
    if (__atomic_load_n(&bytes[guard_done], __ATOMIC_ACQUIRE))
    {
        return 0;
    }
    bool lock = guard_lock != nullptr && scheduler_is_running();
    if (lock)
    {
        xSemaphoreTakeRecursive(guard_lock, portMAX_DELAY);
    }
    if (bytes[guard_done])
    {
        if (lock)
        {
            xSemaphoreGiveRecursive(guard_lock);
        }
        return 0;
    }
    if (bytes[guard_pending])
    {
        std::terminate();
    }
    bytes[guard_pending] = 1;
    bytes[guard_locked] = lock;
    return 1;
}

extern "C" void __wrap___cxa_guard_release(int *guard)
{
    volatile unsigned char *bytes = guard_bytes(guard);
    bytes[guard_pending] = 0;
    __atomic_store_n(&bytes[guard_done], 1, __ATOMIC_RELEASE);
    guard_unlock(bytes);
}

extern "C" void __wrap___cxa_guard_abort(int *guard)
{
    volatile unsigned char *bytes = guard_bytes(guard);
    bytes[guard_pending] = 0;
    guard_unlock(bytes);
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
