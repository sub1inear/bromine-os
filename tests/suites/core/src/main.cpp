/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include "main.h"
#include "report.hpp"
#include "suite.hpp"

extern std::uint32_t suite_initialize_millis;

void initialize()
{
    suite_initialize_millis = pros::millis();
    emulator()->card(true);
    suite::run_all();
    report::finish();
}

void disabled() {}

void competition_initialize() {}

void autonomous() {}

void opcontrol() {}
