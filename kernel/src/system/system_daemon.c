/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <stdbool.h>
#include <stdint.h>

#include "devices/port.h"
#include "devices/registry.h"
#include "kapi.h"
#include "system/dev/ser.h"
#include "system/system_daemon.h"
#include "system/user_functions.h"
#include "v5_api.h"

#define DAEMON_NAME "PROS System Daemon"
#define DAEMON_PRIORITY (TASK_PRIORITY_MAX - 2)
#define DAEMON_PERIOD_MS 2
#define STARTUP_DELAY_MS 2
#define INITIALIZE_NAME "User Initialization (PROS)"
#define STATUS_UNKNOWN (1u << 8)

enum competition_mode
{
    MODE_OPCONTROL,
    MODE_AUTONOMOUS,
    MODE_DISABLED,
    MODE_COMPETITION_INITIALIZE,
};

struct competition_task
{
    const char *name;
    void (*function)(void);
};

static const struct competition_task competition_tasks[] = {
    [MODE_OPCONTROL] = {"User Operator Control (PROS)", user_opcontrol},
    [MODE_AUTONOMOUS] = {"User Autonomous (PROS)", user_autonomous},
    [MODE_DISABLED] = {"User Disabled (PROS)", user_disabled},
    [MODE_COMPETITION_INITIALIZE] = {"User Comp. Init. (PROS)",
                                     user_competition_initialize},
};

static task_stack_t daemon_stack[TASK_STACK_DEPTH_DEFAULT];
static static_task_s_t daemon_buffer;
static task_t daemon_task;

static task_stack_t competition_stack[TASK_STACK_DEPTH_DEFAULT];
static static_task_s_t competition_buffer;
static task_t competition_task;

static void run_user_function(void *function)
{
    ((void (*)(void))(uintptr_t)function)();
    task_notify(daemon_task);
}

static void start_competition_task(const char *name, void (*function)(void))
{
    competition_task = task_create_static(
        run_user_function, (void *)(uintptr_t)function, TASK_PRIORITY_DEFAULT,
        TASK_STACK_DEPTH_DEFAULT, name, competition_stack, &competition_buffer);
}

static void stop_competition_task(void)
{
    switch (task_get_state(competition_task))
    {
    case E_TASK_STATE_READY:
    case E_TASK_STATE_BLOCKED:
    case E_TASK_STATE_SUSPENDED:
        task_delete(competition_task);
        break;
    default:
        break;
    }
}

static void run_background_operations(void)
{
    port_lock_all();
    ser_output_flush();
    rtos_suspend_all();
    vexBackgroundProcessing();
    rtos_resume_all();
    registry_update();
    port_unlock_all();
}

static bool select_mode(uint32_t previous, uint32_t status,
                        enum competition_mode *mode)
{
    const uint32_t disabled_and_connected =
        COMPETITION_DISABLED | COMPETITION_CONNECTED;

    if ((status & COMPETITION_DISABLED) && (previous & COMPETITION_DISABLED))
    {
        return false;
    }

    if (((status ^ previous) & COMPETITION_CONNECTED) &&
        (status & disabled_and_connected) == disabled_and_connected)
    {
        *mode = MODE_COMPETITION_INITIALIZE;
    }
    else if (status & COMPETITION_DISABLED)
    {
        *mode = MODE_DISABLED;
    }
    else if (status & COMPETITION_AUTONOMOUS)
    {
        *mode = MODE_AUTONOMOUS;
    }
    else
    {
        *mode = MODE_OPCONTROL;
    }
    return true;
}

static void run_initialize(void)
{
    port_lock_all();
    task_delay(STARTUP_DELAY_MS);
    port_unlock_all();

    start_competition_task(INITIALIZE_NAME, user_initialize);
    while (!task_notify_take(true, DAEMON_PERIOD_MS))
    {
        run_background_operations();
    }
}

static void system_daemon(void *unused)
{
    (void)unused;

    run_initialize();

    uint32_t status = STATUS_UNKNOWN;
    uint32_t wake_time = millis();
    for (;;)
    {
        run_background_operations();

        uint32_t previous = status;
        status = competition_get_status();
        enum competition_mode mode;
        if (status != previous && select_mode(previous, status, &mode))
        {
            stop_competition_task();
            start_competition_task(competition_tasks[mode].name,
                                   competition_tasks[mode].function);
        }

        task_delay_until(&wake_time, DAEMON_PERIOD_MS);
    }
}

void system_daemon_initialize(void)
{
    daemon_task = task_create_static(system_daemon, NULL, DAEMON_PRIORITY,
                                     TASK_STACK_DEPTH_DEFAULT, DAEMON_NAME,
                                     daemon_stack, &daemon_buffer);
}
