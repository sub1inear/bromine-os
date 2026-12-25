/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include "system/cpp_support.h"

__attribute__((weak)) void initialize() {}
__attribute__((weak)) void competition_initialize() {}
__attribute__((weak)) void autonomous() {}
__attribute__((weak)) void opcontrol() {}
__attribute__((weak)) void disabled() {}

extern "C" void cpp_initialize() { initialize(); }
extern "C" void cpp_competition_initialize() { competition_initialize(); }
extern "C" void cpp_autonomous() { autonomous(); }
extern "C" void cpp_opcontrol() { opcontrol(); }
extern "C" void cpp_disabled() { disabled(); }
