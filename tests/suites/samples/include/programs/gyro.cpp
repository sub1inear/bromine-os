/**
 * \file tests/gyro.cpp
 *
 * Test code for the gyroscope driver
 *
 * NOTE: There should also be a call to the constructor for the gyroscope object
 * in initialize() for calibration to occur before the opcontrol code.
 *
 * \copyright Copyright (c) 2017-2026, Purdue University ACM SIGBots.
 * All rights reserved.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/.
 */
#include "main.h"
void opcontrol() {
	pros::Motor left_mtr(1);
	pros::ADIGyro gyro('c', 1 / 1.8);
	uint32_t now = pros::millis();
	while (true) {
		pros::lcd::print(1, "%f", gyro.get_value());

		if (pros::millis() - now > 5000) {
			gyro.reset();
			now = pros::millis();
		}
		pros::delay(20);
	}
}
