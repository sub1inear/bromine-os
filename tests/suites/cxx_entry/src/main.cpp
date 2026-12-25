/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <atomic>

#include "pros/rtos.hpp"
#include "report.hpp"

#define DISABLED 5u
#define AUTONOMOUS 6u
#define SETTLE_MS 30

static std::atomic<int> initialized{0};
static std::atomic<int> disabled_runs{0};
static std::atomic<int> competition_runs{0};
static std::atomic<int> autonomous_runs{0};
static std::atomic<int> opcontrol_runs{0};

void initialize()
{
    initialized++;
    pros::Task(
        []
        {
            pros::delay(SETTLE_MS);
            report::check(opcontrol_runs == 1, "entry.opcontrol");
            emulator()->competition(DISABLED);
            pros::delay(SETTLE_MS);
            report::check(competition_runs == 1,
                          "entry.competition_initialize");
            emulator()->competition(AUTONOMOUS);
            pros::delay(SETTLE_MS);
            report::check(autonomous_runs == 1, "entry.autonomous");
            emulator()->competition(DISABLED);
            pros::delay(SETTLE_MS);
            report::check(disabled_runs == 1, "entry.disabled");
            report::check(initialized == 1, "entry.initialize");
            report::finish();
        });
}

void disabled() { disabled_runs++; }

void competition_initialize() { competition_runs++; }

void autonomous() { autonomous_runs++; }

void opcontrol() { opcontrol_runs++; }
