/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <string.h>

#include "FreeRTOS.h"
#include "task.h"

#include "system/dev/ser.h"
#include "v5_api.h"

static void serial_write(const char *text, size_t length)
{
    vexSerialWriteBuffer(SER_USB_CHANNEL, (uint8_t *)text, (int32_t)length);
}

void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
    (void)xTask;

    static const char prefix[] = "FATAL ERROR!! Task ";
    static const char suffix[] = " overflowed its stack!\n";
    serial_write(prefix, sizeof(prefix) - 1);
    serial_write(pcTaskName, strnlen(pcTaskName, configMAX_TASK_NAME_LEN));
    serial_write(suffix, sizeof(suffix) - 1);

    taskDISABLE_INTERRUPTS();
    for (;;)
    {
        vexBackgroundProcessing();
    }
}

void vApplicationMallocFailedHook(void)
{
    taskDISABLE_INTERRUPTS();
    for (;;)
    {
    }
}

void vAssertCalled(const char *pcFile, unsigned long ulLine)
{
    (void)pcFile;
    (void)ulLine;

    taskDISABLE_INTERRUPTS();
    for (;;)
    {
    }
}
