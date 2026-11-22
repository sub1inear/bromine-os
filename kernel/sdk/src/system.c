/*
 * Copyright (c) 2025 vexide
 * SPDX-License-Identifier: MIT
 */

#include <stdarg.h>

#include "jump.h"

int32_t vex_printf(const char *format, ...)
{
    va_list args;
    va_start(args, format);
    int32_t result = vex_vprintf(format, args);
    va_end(args);
    return result;
}

int32_t vex_sprintf(char *out, const char *format, ...)
{
    va_list args;
    va_start(args, format);
    int32_t result = vex_vsprintf(out, format, args);
    va_end(args);
    return result;
}

int32_t vex_snprintf(char *out, uint32_t max_len, const char *format, ...)
{
    va_list args;
    va_start(args, format);
    int32_t result = vex_vsnprintf(out, max_len, format, args);
    va_end(args);
    return result;
}

uint32_t vexSystemVersion(void)
{
    return *(volatile uint32_t *)(V5_JUMP_TABLE_START + 0x1000);
}

uint32_t vexStdlibVersion(void)
{
    return *(volatile uint32_t *)(V5_JUMP_TABLE_START + 0x1004);
}
