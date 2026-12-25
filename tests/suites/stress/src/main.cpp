/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include "report.hpp"
#include "stress.hpp"

#include <cstdlib>
#include <cstring>

#define DEFAULT_SEED 1
#define DEFAULT_SECONDS 30

#include <cstdio>

using namespace pros::c;

namespace
{

constexpr uint32_t STAGE_SETTLE_MS = 100;
constexpr int16_t STAGE_LINE = 0;

void stage(const char *name)
{
    printf("INFO  startup: %s\n", name);
    fflush(stdout);
    pros::c::screen_print(pros::E_TEXT_MEDIUM, STAGE_LINE,
                          "Scheduler stress startup: %-12s", name);
    delay(STAGE_SETTLE_MS);
}

} // namespace

static void group(const char *name, void (*start)())
{
    if (strstr(emulator()->options(), "only=") == nullptr ||
        report::option_names("only", name))
    {
        stage(name);
        start();
    }
}

static uint32_t option_number(const char *key, uint32_t fallback)
{
    const char *found = strstr(emulator()->options(), key);
    return found == nullptr ? fallback
                            : strtoul(found + strlen(key), nullptr, 0);
}

void initialize()
{
    using namespace stress;
    g_run_seed = option_number("seed=", DEFAULT_SEED);
    g_run_seconds = option_number("seconds=", DEFAULT_SECONDS);
    printf("\n==== Scheduler stress: %lu s run, seed 0x%08lx ====\n",
           (unsigned long)g_run_seconds, (unsigned long)g_run_seed);
    printf("Lines: FAIL = check failed, STALL = worker made no progress for "
           "%lu s, AUDIT = quiescent "
           "consistency check, INFO = values to record\n",
           (unsigned long)(STALL_MS / 1000));
    stage("monitor");
    start_monitor();
    stage("chaos");
    start_chaos();
    group("sync", start_sync);
    group("notify", start_notify);
    group("churn", start_churn);
    group("cpu", start_cpu);
    group("timing", start_timing);
    stage("go");
    g_start_ms = millis();
    g_go.store(true);
    if (strstr(emulator()->options(), "only=") == nullptr ||
        report::option_names("only", "chaos"))
    {
        chaos_start();
    }
}

void competition_initialize() {}

void autonomous()
{
    while (true)
    {
        delay(1000);
    }
}

void disabled() {}

void opcontrol()
{
    while (true)
    {
        delay(1000);
    }
}
