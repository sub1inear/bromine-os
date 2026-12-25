/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include "main.h"
#include "pros/apix.h"
#include "pros/link.h"

ENABLE_BANNER(false)

int link_receiver_value(void) { return LINK_RECEIVER; }

int over_current_value(void) { return MOTOR_FAULT_OVER_CURRENT; }
