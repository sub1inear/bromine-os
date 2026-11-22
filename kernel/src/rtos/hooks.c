/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <string.h>

#include "FreeRTOS.h"
#include "task.h"

#include "system/dev/ser.h"
#include "system/messages.h"
#include "v5_api.h"

static void serial_write(const char *text, size_t length)
{
    vexSerialWriteBuffer(SER_USB_CHANNEL, (uint8_t *)text, (int32_t)length);
}

static void serial_print(const char *text) { serial_write(text, strlen(text)); }

static __attribute__((noreturn)) void halt(void)
{
    taskDISABLE_INTERRUPTS();
    for (;;)
    {
        vexBackgroundProcessing();
    }
}

void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
    (void)xTask;

    serial_print(MESSAGE_FATAL "stack overflow in task ");
    serial_write(pcTaskName, strnlen(pcTaskName, configMAX_TASK_NAME_LEN));
    serial_print("\n");
    halt();
}

void vApplicationMallocFailedHook(void)
{
    serial_print(MESSAGE_FATAL "kernel heap exhausted\n");
    halt();
}

void vAssertCalled(const char *pcFile, unsigned long ulLine)
{
    (void)pcFile;
    (void)ulLine;

    serial_print(MESSAGE_FATAL "kernel assertion failed\n");
    halt();
}
