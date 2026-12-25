/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <cstdlib>
#include <fcntl.h>
#include <unistd.h>

#include "main.h"
#include "pros/apix.h"
#include "report.hpp"
#include "system.hpp"

#define EXIT_STATUS 5
#define COMMAND_WAIT_MS 100
#define KDBG_STREAM 0x6762646b

static void run_tests(void *)
{
    test_competition();
    if (report::selected("serial"))
    {
        test_serial();
    }
    if (report::selected("card"))
    {
        test_card();
    }
    report::finish();
}

void initialize()
{
    if (report::option_names("case", "exit_message"))
    {
        pros::c::serctl(SERCTL_ACTIVATE, (void *)KDBG_STREAM);
        std::exit(EXIT_STATUS);
    }
    if (report::option_names("case", "serial_commands"))
    {
        pros::delay(COMMAND_WAIT_MS);
        std::printf("BEFORE_BANNERS\n");
        emulator()->serial_input("pRb", 3);
        pros::delay(COMMAND_WAIT_MS);
        std::printf("BETWEEN_BANNERS\n");
        emulator()->serial_input("pRB", 3);
        pros::delay(COMMAND_WAIT_MS);
        std::printf("AFTER_BANNERS\n");
        pros::delay(COMMAND_WAIT_MS);
        emulator()->serial_input("pRr", 3);
        pros::delay(COMMAND_WAIT_MS);
        std::printf("PLAIN_LINE\n");
        pros::delay(COMMAND_WAIT_MS);
        emulator()->serial_input("pRc", 3);
        pros::delay(COMMAND_WAIT_MS);
        std::printf("RESYNC\n");
        std::printf("FRAMED_LINE\n");
        pros::delay(COMMAND_WAIT_MS);
        report::finish();
    }
    if (report::option_names("case", "exit_without_host"))
    {
        emulator()->serial_attached(false);
        std::printf("nobody reads this\n");
        std::exit(EXIT_STATUS);
    }
    pros::c::task_create(run_tests, nullptr, TASK_PRIORITY_DEFAULT + 1,
                         TASK_STACK_DEPTH_DEFAULT, "system tests");
}

void disabled() { competition_entered(MODE_DISABLED); }

void competition_initialize()
{
    competition_entered(MODE_COMPETITION_INITIALIZE);
}

void autonomous() { competition_entered(MODE_AUTONOMOUS); }

void opcontrol() { competition_entered(MODE_OPCONTROL); }
