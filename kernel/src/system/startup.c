/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <stdio.h>

#include "FreeRTOS.h"
#include "task.h"

#include "system/port.h"
#include "system/system_daemon.h"
#include "v5_api.h"

__attribute__((constructor(102))) static void kernel_initialize(void)
{
    rtos_initialize();
    system_daemon_initialize();
    hot_table_install();
}

int main(void)
{
    vTaskStartScheduler();

    vexDisplayPrintf(10, 60, 1, "failed to start scheduler\n");
    printf("Failed to start Scheduler\n");
    for (;;)
    {
    }
}
