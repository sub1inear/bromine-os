/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <sstream>

#include "main.h"
#include "report.hpp"
#include "v5_apitypes.h"

#define SERIAL_PORT 2
#define MOTOR_PORT 1
#define SETTLE_MS 100

static constexpr int over_current_bit = 0x04;

extern "C" int link_receiver_value(void);
extern "C" int over_current_value(void);
int serial_literal_port();

void initialize()
{
    emulator()->plug(SERIAL_PORT - 1, kDeviceTypeGenericSerial);
    report::check(link_receiver_value() == pros::E_LINK_RX,
                  "headers.link_receiver");
    report::check(serial_literal_port() == SERIAL_PORT,
                  "headers.serial_literal");
    report::check(MOTOR_FAULT_OVER_CURRENT ==
                          pros::E_MOTOR_FAULT_OVER_CURRENT &&
                      over_current_value() == over_current_bit,
                  "headers.motor_fault_over_current");
    report::check(static_cast<int>(pros::AivisionModeType::colors |
                                   pros::AivisionModeType::objects) ==
                      (static_cast<int>(pros::AivisionModeType::colors) |
                       static_cast<int>(pros::AivisionModeType::objects)),
                  "headers.aivision_mode_or");
    std::ostringstream text;
    pros::Motor motor(MOTOR_PORT);
    text << motor;
    report::check(text.str().starts_with("Motor [port: 1, "),
                  "headers.motor_stream");
    std::printf("after startup\n");
    emulator()->serial_input("pRb", 3);
    emulator()->serial_input("pRB", 3);
    pros::delay(SETTLE_MS);
    report::finish();
}

void disabled() {}

void competition_initialize() {}

void autonomous() {}

void opcontrol() {}
