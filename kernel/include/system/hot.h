/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#ifndef SYSTEM_HOT_H
#define SYSTEM_HOT_H

#pragma GCC visibility push(hidden)

#ifdef __cplusplus
extern "C"
{
#endif

struct user_function_table
{
    void (*initialize)(void);
    void (*competition_initialize)(void);
    void (*autonomous)(void);
    void (*opcontrol)(void);
    void (*disabled)(void);
    void (*cpp_initialize)(void);
    void (*cpp_competition_initialize)(void);
    void (*cpp_autonomous)(void);
    void (*cpp_opcontrol)(void);
    void (*cpp_disabled)(void);
};

struct hot_table
{
    const char *compile_timestamp;
    const char *compile_directory;
    struct user_function_table functions;
};

extern struct hot_table hot_table;

#ifdef __cplusplus
}
#endif

#pragma GCC visibility pop

#endif
