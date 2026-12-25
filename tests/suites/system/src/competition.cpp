/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <atomic>

#include "main.h"
#include "report.hpp"
#include "system.hpp"

#define STATUS_COUNT 8
#define SETTLE_MS 12
#define LATENCY_LIMIT_MS 5
#define DISABLED_BIT 1u
#define AUTONOMOUS_BIT 2u
#define CONNECTED_BIT 4u

static std::atomic<bool> functions_return{false};
static std::atomic<int> starts[MODE_COUNT];
static std::atomic<std::uint32_t> beats[MODE_COUNT];
static std::atomic<std::uint32_t> started_at{0};

static const char *const mode_names[MODE_COUNT] = {
    "opcontrol", "autonomous", "disabled", "competition_initialize"};

void competition_entered(int mode)
{
    starts[mode]++;
    started_at = pros::millis();
    while (!functions_return)
    {
        beats[mode]++;
        pros::delay(1);
    }
}

static int expected_mode(std::uint32_t from, std::uint32_t to)
{
    if (from == to || (from & to & DISABLED_BIT))
    {
        return MODE_NONE;
    }
    if (((from ^ to) & CONNECTED_BIT) && (to & DISABLED_BIT) &&
        (to & CONNECTED_BIT))
    {
        return MODE_COMPETITION_INITIALIZE;
    }
    if (to & DISABLED_BIT)
    {
        return MODE_DISABLED;
    }
    return to & AUTONOMOUS_BIT ? MODE_AUTONOMOUS : MODE_OPCONTROL;
}

static bool transition(std::uint32_t from, std::uint32_t to, bool returning)
{
    emulator()->competition(from ^ DISABLED_BIT);
    pros::delay(SETTLE_MS);
    emulator()->competition(from);
    pros::delay(SETTLE_MS);

    int before[MODE_COUNT];
    for (int mode = 0; mode < MODE_COUNT; mode++)
    {
        before[mode] = starts[mode];
    }
    std::uint32_t changed_at = pros::millis();
    emulator()->competition(to);
    pros::delay(SETTLE_MS);

    int expected = expected_mode(from, to);
    bool ok = true;
    for (int mode = 0; mode < MODE_COUNT; mode++)
    {
        int count = starts[mode] - before[mode];
        if (count != (mode == expected))
        {
            report::data("wrong_start", "%lu to %lu: %s started %d times",
                         (unsigned long)from, (unsigned long)to,
                         mode_names[mode], count);
            ok = false;
        }
    }
    if (expected != MODE_NONE && started_at - changed_at > LATENCY_LIMIT_MS)
    {
        report::data("late_start", "%lu to %lu: %lu ms", (unsigned long)from,
                     (unsigned long)to,
                     (unsigned long)(started_at - changed_at));
        ok = false;
    }

    std::uint32_t beat[MODE_COUNT];
    for (int mode = 0; mode < MODE_COUNT; mode++)
    {
        beat[mode] = beats[mode];
    }
    pros::delay(SETTLE_MS);
    int running = 0;
    for (int mode = 0; mode < MODE_COUNT; mode++)
    {
        running += beats[mode] != beat[mode];
    }
    if (running != (returning ? 0 : 1))
    {
        report::data("wrong_running", "%lu to %lu: %d functions running",
                     (unsigned long)from, (unsigned long)to, running);
        ok = false;
    }
    return ok;
}

void test_competition()
{
    pros::delay(SETTLE_MS);
    report::check(starts[MODE_OPCONTROL] == 1,
                  "system.opcontrol_after_initialize");
    std::uint32_t tasks = pros::c::task_get_count();
    for (bool returning : {false, true})
    {
        functions_return = returning;
        bool ok = true;
        for (std::uint32_t from = 0; from < STATUS_COUNT; from++)
        {
            for (std::uint32_t to = 0; to < STATUS_COUNT; to++)
            {
                ok = transition(from, to, returning) && ok;
            }
        }
        report::check(ok, returning ? "system.modes_after_functions_return"
                                    : "system.modes_while_functions_run");
    }
    emulator()->competition(0);
    functions_return = false;
    pros::delay(SETTLE_MS);
    report::check(pros::c::task_get_count() <= tasks,
                  "system.mode_changes_leak_no_tasks", "(%lu, was %lu)",
                  (unsigned long)pros::c::task_get_count(),
                  (unsigned long)tasks);
}
