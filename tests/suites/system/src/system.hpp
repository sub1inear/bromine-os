/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#pragma once

void test_competition();
void test_serial();
void test_card();
void competition_entered(int mode);

#define MODE_OPCONTROL 0
#define MODE_AUTONOMOUS 1
#define MODE_DISABLED 2
#define MODE_COMPETITION_INITIALIZE 3
#define MODE_COUNT 4
#define MODE_NONE -1
