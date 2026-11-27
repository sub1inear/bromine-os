/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#ifndef SYSTEM_CPP_SUPPORT_H
#define SYSTEM_CPP_SUPPORT_H

#ifdef __cplusplus
extern "C"
{
#endif

#pragma GCC visibility push(hidden)
void task_fn_wrapper(void (*function)(void *), void *parameters);
void guard_initialize(void);
#pragma GCC visibility pop

void cpp_initialize(void);
void cpp_competition_initialize(void);
void cpp_autonomous(void);
void cpp_opcontrol(void);
void cpp_disabled(void);

#ifdef __cplusplus
}
#endif

#endif
