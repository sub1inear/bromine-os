/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <stdio.h>

#include "FreeRTOS.h"
#include "task.h"

#include "devices/motor.h"
#include "pros/colors.h"
#include "system/dev/ser.h"
#include "system/fault.h"
#include "system/messages.h"
#include "v5_api.h"

#define REGISTERS_PER_LINE 4
#define SCREEN_FIRST_LINE 2
#define SCREEN_TRACE_MAX 20
#define SCREEN_TRACE_PER_LINE 4
#define SCREEN_TEXT_MAX 64
#define SCREEN_CLEAR_TOP 25
#define SCREEN_CLEAR_RIGHT 480
#define SCREEN_CLEAR_BOTTOM 200
#define FATAL_TEXT_MAX 96

static const char register_names[FAULT_REGISTER_COUNT][4] = {
    "r0", "r1", "r2",  "r3",  "r4",  "r5", "r6", "r7",
    "r8", "r9", "r10", "r11", "r12", "sp", "lr", "pc"};

static void print_registers(const struct fault_report *report)
{
    fputs("Registers:\n", stderr);
    for (size_t i = 0; i < FAULT_REGISTER_COUNT; i++)
    {
        fprintf(stderr, "  %3s 0x%08lx", register_names[i],
                (unsigned long)report->registers[i]);
        if (i % REGISTERS_PER_LINE == REGISTERS_PER_LINE - 1)
        {
            fputs("\n", stderr);
        }
    }
}

static void print_trace(const struct fault_report *report)
{
    if (report->trace_truncated)
    {
        fprintf(stderr, "Stack trace (first %d frames):\n", FAULT_TRACE_MAX);
    }
    else
    {
        fputs("Stack trace:\n", stderr);
    }
    for (size_t i = 0; i < report->trace_size; i++)
    {
        fprintf(stderr, "  0x%08lx\n", (unsigned long)report->trace[i]);
    }
}

static void print_stack_remaining(const struct fault_report *report,
                                  TaskHandle_t task)
{
    TaskStatus_t status;
    vTaskGetInfo(task, &status, pdFALSE, eRunning);
    uint32_t stack_pointer = report->registers[FAULT_REGISTER_SP];
    fprintf(stderr, "Stack remaining: %lu bytes\n",
            (unsigned long)(stack_pointer - (uint32_t)status.pxStackBase));
}

static void print_report(const struct fault_report *report, TaskHandle_t task)
{
    fprintf(stderr, "\n" MESSAGE_FATAL "%s\n", report->name);
    if (task != NULL)
    {
        fprintf(stderr, "Task: %s\n", pcTaskGetName(task));
    }
    print_registers(report);
    ser_output_wait();
    print_trace(report);
    ser_output_wait();
    fprintf(stderr, "Heap used: %zu bytes\n", report->heap_used);
    if (task != NULL)
    {
        print_stack_remaining(report, task);
    }
}

static void display_trace(const struct fault_report *report, int line)
{
    size_t shown = report->trace_size < SCREEN_TRACE_MAX ? report->trace_size
                                                         : SCREEN_TRACE_MAX;
    for (size_t i = 0; i < shown; i += SCREEN_TRACE_PER_LINE)
    {
        char text[SCREEN_TEXT_MAX];
        int length = snprintf(text, sizeof(text), "Trace:");
        for (size_t j = i; j < shown && j < i + SCREEN_TRACE_PER_LINE; j++)
        {
            length += snprintf(text + length, sizeof(text) - (size_t)length,
                               " 0x%08lx", (unsigned long)report->trace[j]);
        }
        vexDisplayString(line++, "%s", text);
    }
    if (report->trace_truncated || report->trace_size > SCREEN_TRACE_MAX)
    {
        vexDisplayString(line, "Trace: truncated, full trace on the terminal");
    }
}

static int display_header(const char *detail)
{
    vexDisplayForegroundColor(COLOR_WHITE);
    vexDisplayBackgroundColor(COLOR_RED);
    vexDisplayRectClear(0, SCREEN_CLEAR_TOP, SCREEN_CLEAR_RIGHT,
                        SCREEN_CLEAR_BOTTOM);
    vexDisplayString(SCREEN_FIRST_LINE, MESSAGE_FATAL "%s", detail);
    return SCREEN_FIRST_LINE + 1;
}

static void display_report(const struct fault_report *report, TaskHandle_t task)
{
    int line = display_header(report->name);
    vexDisplayString(line++, "PC: 0x%08lx",
                     (unsigned long)report->registers[FAULT_REGISTER_PC]);
    if (task != NULL)
    {
        vexDisplayString(line++, "Task: %s", pcTaskGetName(task));
    }
    display_trace(report, line);
}

void fault_report_print(const struct fault_report *report)
{
    TaskHandle_t task = xTaskGetCurrentTaskHandle();
    motor_stop_all();
    ser_output_wait();
    print_report(report, task);
    display_report(report, task);
}

void fault_halt(void)
{
    for (;;)
    {
        vexTasksRun();
        ser_output_flush();
    }
}

void fault_stop(const char *detail)
{
    static bool stopping;

    taskDISABLE_INTERRUPTS();
    if (!stopping)
    {
        stopping = true;
        motor_stop_all();
        char text[FATAL_TEXT_MAX];
        int written =
            snprintf(text, sizeof(text), MESSAGE_FATAL "%s\n", detail);
        size_t length = written < 0 ? 0 : (size_t)written;
        if (length >= sizeof(text))
        {
            length = sizeof(text) - 1;
        }
        ser_fatal_write(text, length);
        display_header(detail);
    }
    for (;;)
    {
        vexTasksRun();
    }
}
