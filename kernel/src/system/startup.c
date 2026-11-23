/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <stdio.h>

#include "FreeRTOS.h"
#include "task.h"

#include "devices/port.h"
#include "devices/registry.h"
#include "system/messages.h"
#include "system/port.h"
#include "system/system_daemon.h"
#include "v5_api.h"

#define ERROR_SCREEN_LINE 2

static const char scheduler_error[] =
    MESSAGE_FATAL "failed to start the scheduler";

__attribute__((constructor(102))) static void kernel_initialize(void)
{
    rtos_initialize();
    port_lock_initialize();
    registry_initialize();
    system_daemon_initialize();
    hot_initialize();
}

int main(void)
{
    vTaskStartScheduler();

    vexDisplayString(ERROR_SCREEN_LINE, "%s", scheduler_error);
    fprintf(stderr, "%s\n", scheduler_error);
    for (;;)
    {
    }
}
