/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include "pros/misc.hpp"

namespace pros::battery
{

double get_capacity(void) { return pros::c::battery_get_capacity(); }

std::int32_t get_current(void) { return pros::c::battery_get_current(); }

double get_temperature(void) { return pros::c::battery_get_temperature(); }

std::int32_t get_voltage(void) { return pros::c::battery_get_voltage(); }

} // namespace pros::battery
