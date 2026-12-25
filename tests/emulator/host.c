/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <stdio.h>
#include <string.h>

#include "internal.h"

#define SYS_OPEN 0x01
#define SYS_WRITE 0x05
#define SYS_READ 0x06
#define SYS_EXIT_EXTENDED 0x20
#define EXIT_APPLICATION 0x20026
#define OPEN_READ_BINARY 1
#define OPEN_WRITE_BINARY 5
#define OPEN_APPEND 8
#define LOG_LINE_MAX 512

static int log_file = -1;

static int semihost(int operation, const void *block)
{
    register int r0 __asm__("r0") = operation;
    register const void *r1 __asm__("r1") = block;
    __asm__ volatile("svc 0x123456" : "+r"(r0) : "r"(r1) : "memory", "lr");
    return r0;
}

static int semihost_open(const char *name, uint32_t mode)
{
    const uint32_t block[] = {(uint32_t)name, mode, strlen(name)};
    return semihost(SYS_OPEN, block);
}

int host_open(const char *name, bool write)
{
    return semihost_open(name, write ? OPEN_WRITE_BINARY : OPEN_READ_BINARY);
}

void host_write(int file, const void *data, size_t size)
{
    const uint32_t block[] = {(uint32_t)file, (uint32_t)data, size};
    semihost(SYS_WRITE, block);
}

int emulator_format(char *out, size_t size, const char *format, va_list args)
{
    uint32_t state = interrupts_lock();
    int length = vsnprintf(out, size, format, args);
    interrupts_unlock(state);
    return length;
}

void host_log(const char *format, ...)
{
    char line[LOG_LINE_MAX];
    va_list args;
    va_start(args, format);
    int length = emulator_format(line, sizeof line, format, args);
    va_end(args);
    if (length >= (int)sizeof line)
    {
        length = sizeof line - 1;
    }
    if (log_file < 0)
    {
        log_file = semihost_open(":tt", OPEN_APPEND);
    }
    host_write(log_file, line, (size_t)length);
}

void host_exit(int code)
{
    serial_flush();
    trace_flush();
    sdk_report();
    const uint32_t block[] = {EXIT_APPLICATION, (uint32_t)code};
    for (;;)
    {
        semihost(SYS_EXIT_EXTENDED, block);
    }
}

size_t host_read(int file, void *data, size_t size)
{
    const uint32_t block[] = {(uint32_t)file, (uint32_t)data, size};
    return size - (size_t)semihost(SYS_READ, block);
}

void *_sbrk(ptrdiff_t increment)
{
    extern char end[], __heap_limit[];
    static char *current = end;
    char *previous = current;
    if (current + increment > __heap_limit)
    {
        return (void *)-1;
    }
    current += increment;
    return previous;
}
