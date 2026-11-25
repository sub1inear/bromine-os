/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <stdio.h>

#include "FreeRTOS.h"
#include "task.h"

#include "system/fault.h"

#define STACK_OVERFLOW_DETAIL "stack overflow in task "
#define STACK_OVERFLOW_DETAIL_MAX                                              \
    (sizeof(STACK_OVERFLOW_DETAIL) + configMAX_TASK_NAME_LEN)

void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
    (void)xTask;

    char detail[STACK_OVERFLOW_DETAIL_MAX];
    snprintf(detail, sizeof(detail), STACK_OVERFLOW_DETAIL "%.*s",
             (int)configMAX_TASK_NAME_LEN, pcTaskName);
    fault_stop(detail);
}

void vApplicationMallocFailedHook(void) { fault_stop("kernel heap exhausted"); }

void vAssertCalled(const char *pcFile, unsigned long ulLine)
{
    (void)pcFile;
    (void)ulLine;

    fault_stop("kernel assertion failed");
}
