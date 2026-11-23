/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include "pros/misc.hpp"

namespace pros::competition
{

std::uint8_t get_status(void) { return pros::c::competition_get_status(); }

std::uint8_t is_autonomous(void)
{
    return pros::c::competition_is_autonomous();
}

std::uint8_t is_connected(void) { return pros::c::competition_is_connected(); }

std::uint8_t is_disabled(void) { return pros::c::competition_is_disabled(); }

std::uint8_t is_field_control(void) { return pros::c::competition_is_field(); }

std::uint8_t is_competition_switch(void)
{
    return pros::c::competition_is_switch();
}

} // namespace pros::competition
