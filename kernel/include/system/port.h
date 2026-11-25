/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#ifndef SYSTEM_PORT_H
#define SYSTEM_PORT_H

#ifdef __cplusplus
extern "C"
{
#endif

#pragma GCC visibility push(hidden)
void rtos_initialize(void);
void hot_initialize(void);
#pragma GCC visibility pop

void time_set_timestamp_source(int (*get_timestamp)(void));
void unwind_register_hot_exidx(const void *start, const void *end);

#ifdef __cplusplus
}
#endif

#endif
