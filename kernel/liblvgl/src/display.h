/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#ifndef DISPLAY_H
#define DISPLAY_H

#pragma GCC visibility push(hidden)
void liblvgl_lock(void);
void liblvgl_unlock(void);
#pragma GCC visibility pop

void display_initialize(void);

#endif
