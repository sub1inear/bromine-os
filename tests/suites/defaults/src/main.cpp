/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include "pros/rtos.hpp"
#include "report.hpp"

#define DISABLED 5u
#define AUTONOMOUS 6u
#define SETTLE_MS 30
#define START_MS 200

struct starter
{
    starter()
    {
        pros::c::task_create(
            [](void *)
            {
                pros::delay(START_MS);
                for (std::uint32_t status :
                     {DISABLED, AUTONOMOUS, DISABLED, 0u})
                {
                    emulator()->competition(status);
                    pros::delay(SETTLE_MS);
                }
                report::check(true, "defaults.all_modes_survive");
                report::finish();
            },
            nullptr, TASK_PRIORITY_DEFAULT, TASK_STACK_DEPTH_DEFAULT,
            "defaults");
    }
};

static starter started;
