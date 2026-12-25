/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#pragma once

#include <cstdarg>
#include <cstdio>
#include <cstring>

#include "control.h"

#define REPORT_LINE_MAX 512

namespace report
{

inline int failures = 0;

inline void line(const char *kind, const char *name, const char *format,
                 va_list args)
{
    char text[REPORT_LINE_MAX];
    int length = snprintf(text, sizeof text, "%-5s %s  ", kind, name);
    if (format != nullptr)
    {
        vsnprintf(text + length, sizeof text - length - 1, format, args);
    }
    size_t end = strlen(text);
    text[end] = '\n';
    text[end + 1] = '\0';
    emulator()->log(text);
}

__attribute__((format(printf, 3, 4))) inline bool
check(bool ok, const char *name, const char *format = nullptr, ...)
{
    va_list args;
    va_start(args, format);
    line(ok ? "PASS" : "FAIL", name, format, args);
    va_end(args);
    failures += !ok;
    return ok;
}

__attribute__((format(printf, 2, 3))) inline void data(const char *name,
                                                       const char *format, ...)
{
    va_list args;
    va_start(args, format);
    line("DATA", name, format, args);
    va_end(args);
}

inline bool option_names(const char *key, const char *name)
{
    char option[REPORT_LINE_MAX];
    snprintf(option, sizeof option, "%s=%s ", key, name);
    return strstr(emulator()->options(), option) != nullptr;
}

inline bool selected(const char *section)
{
    return strstr(emulator()->options(), "section=") == nullptr ||
           option_names("section", section);
}

inline bool supported(const char *name)
{
    char text[REPORT_LINE_MAX];
    bool attempted = option_names("try", name);
    if (attempted || option_names("skip", name))
    {
        snprintf(text, sizeof text, "%-5s %s\n", attempted ? "TRY" : "SKIP",
                 name);
        emulator()->log(text);
        return attempted;
    }
    return true;
}

[[noreturn]] inline void finish()
{
    emulator()->log("DONE  all\n");
    for (;;)
    {
        emulator()->exit(failures > 0 ? 1 : 0);
    }
}

} // namespace report
