/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <stddef.h>

#include "main.h"
#include "system/cpp_support.h"
#include "system/hot.h"
#include "system/user_functions.h"

static void run(void (*hot_function)(void), void (*cold_function)(void))
{
    if (hot_function != NULL)
    {
        hot_function();
    }
    else
    {
        cold_function();
    }
}

__attribute__((weak)) void initialize(void) { user_cpp_initialize(); }

__attribute__((weak)) void competition_initialize(void)
{
    user_cpp_competition_initialize();
}

__attribute__((weak)) void autonomous(void) { user_cpp_autonomous(); }

__attribute__((weak)) void opcontrol(void) { user_cpp_opcontrol(); }

__attribute__((weak)) void disabled(void) { user_cpp_disabled(); }

void user_initialize(void)
{
    run(system_hot_table.functions.initialize, initialize);
}

void user_competition_initialize(void)
{
    run(system_hot_table.functions.competition_initialize,
        competition_initialize);
}

void user_autonomous(void)
{
    run(system_hot_table.functions.autonomous, autonomous);
}

void user_opcontrol(void)
{
    run(system_hot_table.functions.opcontrol, opcontrol);
}

void user_disabled(void) { run(system_hot_table.functions.disabled, disabled); }

void user_cpp_initialize(void)
{
    run(system_hot_table.functions.cpp_initialize, cpp_initialize);
}

void user_cpp_competition_initialize(void)
{
    run(system_hot_table.functions.cpp_competition_initialize,
        cpp_competition_initialize);
}

void user_cpp_autonomous(void)
{
    run(system_hot_table.functions.cpp_autonomous, cpp_autonomous);
}

void user_cpp_opcontrol(void)
{
    run(system_hot_table.functions.cpp_opcontrol, cpp_opcontrol);
}

void user_cpp_disabled(void)
{
    run(system_hot_table.functions.cpp_disabled, cpp_disabled);
}
