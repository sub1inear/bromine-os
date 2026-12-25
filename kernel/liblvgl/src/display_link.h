/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#ifndef DISPLAY_LINK_H
#define DISPLAY_LINK_H

#include "display.h"

static void (*const display_link)(void) __attribute__((used)) = liblvgl_lock;

#endif
