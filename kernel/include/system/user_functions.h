/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#ifndef SYSTEM_USER_FUNCTIONS_H
#define SYSTEM_USER_FUNCTIONS_H

#pragma GCC visibility push(hidden)

#ifdef __cplusplus
extern "C"
{
#endif

void user_initialize(void);
void user_competition_initialize(void);
void user_autonomous(void);
void user_opcontrol(void);
void user_disabled(void);

void user_cpp_initialize(void);
void user_cpp_competition_initialize(void);
void user_cpp_autonomous(void);
void user_cpp_opcontrol(void);
void user_cpp_disabled(void);

#ifdef __cplusplus
}
#endif

#pragma GCC visibility pop

#endif
