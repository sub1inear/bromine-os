/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <malloc.h>
#include <stdint.h>
#include <unwind.h>

#include "FreeRTOS.h"
#include "task.h"

#include "system/fault.h"

#define FRAME_GENERAL_REGISTERS 13
#define CALL_SITE_OFFSET 2

struct exception_frame
{
    uint32_t sp;
    uint32_t lr;
    uint32_t psr;
    uint32_t pc;
    uint32_t r[FRAME_GENERAL_REGISTERS];
};

struct core_registers
{
    _uw r[FAULT_REGISTER_COUNT];
};

struct phase2_vrs
{
    _uw demand_save_flags;
    struct core_registers core;
};

extern _Unwind_Reason_Code __gnu_Unwind_Backtrace(_Unwind_Trace_Fn trace,
                                                  void *trace_argument,
                                                  struct phase2_vrs *entry_vrs);

static void copy_registers(const struct exception_frame *frame,
                           struct fault_report *report)
{
    for (size_t i = 0; i < FRAME_GENERAL_REGISTERS; i++)
    {
        report->registers[i] = frame->r[i];
    }
    report->registers[FAULT_REGISTER_SP] = frame->sp;
    report->registers[FAULT_REGISTER_LR] = frame->lr;
    report->registers[FAULT_REGISTER_PC] = frame->pc;
}

static _Unwind_Reason_Code record_frame(_Unwind_Context *context,
                                        void *argument)
{
    struct fault_report *report = argument;
    if (report->trace_size == FAULT_TRACE_MAX)
    {
        report->trace_truncated = true;
        return _URC_FAILURE;
    }
    report->trace[report->trace_size++] = (uint32_t)_Unwind_GetIP(context);
    return _URC_NO_REASON;
}

static _Unwind_Reason_Code enter_fault_frame(_Unwind_Context *context,
                                             void *argument)
{
    struct fault_report *report = argument;
    if (report->trace_size == 0)
    {
        report->trace[report->trace_size++] =
            report->registers[FAULT_REGISTER_PC];
        _Unwind_SetGR(context, FAULT_REGISTER_LR,
                      report->registers[FAULT_REGISTER_LR]);
        return _URC_NO_REASON;
    }
    return record_frame(context, report);
}

static void unwind_from(struct fault_report *report, uint32_t return_address,
                        _Unwind_Trace_Fn trace)
{
    struct phase2_vrs vrs = {.demand_save_flags = 0};
    for (size_t i = 0; i < FAULT_REGISTER_COUNT; i++)
    {
        vrs.core.r[i] = report->registers[i];
    }
    vrs.core.r[FAULT_REGISTER_LR] = return_address;
    __gnu_Unwind_Backtrace(trace, report, &vrs);
}

static void record_trace(struct fault_report *report)
{
    uint32_t pc = report->registers[FAULT_REGISTER_PC];
    unwind_from(report, pc + CALL_SITE_OFFSET, enter_fault_frame);
    if (report->trace_size == 0)
    {
        report->trace[report->trace_size++] = pc;
        unwind_from(report, report->registers[FAULT_REGISTER_LR], record_frame);
    }
}

__attribute__((noreturn, visibility("hidden"))) void
exception_report(const struct exception_frame *frame, const char *name)
{
    taskDISABLE_INTERRUPTS();
    vTaskSuspendAll();

    struct fault_report report = {.name = name};
    copy_registers(frame, &report);
    record_trace(&report);
    report.heap_used = mallinfo().uordblks;

    fault_report_print(&report);
    fault_halt();
}
