/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#ifndef SYSTEM_FAULT_H
#define SYSTEM_FAULT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#pragma GCC visibility push(hidden)

#ifdef __cplusplus
extern "C"
{
#endif

#define FAULT_REGISTER_COUNT 16
#define FAULT_REGISTER_SP 13
#define FAULT_REGISTER_LR 14
#define FAULT_REGISTER_PC 15
#define FAULT_TRACE_MAX 32

struct fault_report
{
    const char *name;
    uint32_t registers[FAULT_REGISTER_COUNT];
    uint32_t trace[FAULT_TRACE_MAX];
    size_t trace_size;
    bool trace_truncated;
    size_t heap_used;
};

void fault_report_print(const struct fault_report *report);
__attribute__((noreturn)) void fault_halt(void);
__attribute__((noreturn)) void fault_stop(const char *detail);

#ifdef __cplusplus
}
#endif

#pragma GCC visibility pop

#endif
