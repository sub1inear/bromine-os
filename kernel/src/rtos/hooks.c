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
#define ASSERT_DETAIL "kernel assertion failed at "
#define ASSERT_LOCATION_MAX 32
#define ASSERT_DETAIL_MAX (sizeof(ASSERT_DETAIL) + ASSERT_LOCATION_MAX)

void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
    (void)xTask;

    char detail[STACK_OVERFLOW_DETAIL_MAX];
    snprintf(detail, sizeof(detail), STACK_OVERFLOW_DETAIL "%.*s",
             (int)configMAX_TASK_NAME_LEN, pcTaskName);
    fault_stop(detail);
}

void vApplicationMallocFailedHook(void) { fault_stop("kernel heap exhausted"); }

static const char *file_name(const char *path)
{
    const char *name = path;
    for (const char *c = path; *c != '\0'; c++)
    {
        if (*c == '/' || *c == '\\')
        {
            name = c + 1;
        }
    }
    return name;
}

void vAssertCalled(const char *pcFile, unsigned long ulLine)
{
    char detail[ASSERT_DETAIL_MAX];
    snprintf(detail, sizeof(detail), ASSERT_DETAIL "%s:%lu", file_name(pcFile),
             ulLine);
    fault_stop(detail);
}
