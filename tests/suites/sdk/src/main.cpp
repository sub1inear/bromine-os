/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include "forward.hpp"

#define TEXT_LENGTH 32
#define RESULT 7
#define ROW 40
#define HEADER 32

extern "C"
{
int32_t vex_printf(const char *format, ...);
int32_t vex_sprintf(char *out, const char *format, ...);
int32_t vex_snprintf(char *out, uint32_t max_len, const char *format, ...);
}

int forwarded = 0;

void forward_all();

static bool reached(const char *name, int result)
{
    return result == RESULT && emulator()->count(name) > 0;
}

static void test_printf()
{
    char text[TEXT_LENGTH];
    for (const char *name : {"vex_vprintf", "vex_vsprintf", "vex_vsnprintf"})
    {
        emulator()->respond(name, EMULATOR_ANY_PORT, RESULT);
    }
    report::check(reached("vex_vprintf", vex_printf("%d", 1)), "sdk.printf");
    report::check(reached("vex_vsprintf", vex_sprintf(text, "%d", 1)),
                  "sdk.sprintf");
    report::check(
        reached("vex_vsnprintf", vex_snprintf(text, sizeof text, "%d", 1)),
        "sdk.snprintf");
}

static bool row_moved(const char *name, std::size_t word)
{
    emulator_call call = {};
    return emulator()->last(name, &call) && call.words[word] == ROW + HEADER;
}

static void test_display()
{
    for (const char *name : {"vexDisplayVPrintf", "vexDisplayClipRegionSet",
                             "vexDisplayClipRegionSetWithIndex"})
    {
        emulator()->respond(name, EMULATOR_ANY_PORT, 0);
    }
    vexDisplayPrintf(1, ROW, 1, "%d", 1);
    report::check(row_moved("vexDisplayVPrintf", 1), "sdk.display_printf");
    vexDisplayClipRegionSet(1, ROW, 2, ROW);
    report::check(row_moved("vexDisplayClipRegionSet", 1) &&
                      row_moved("vexDisplayClipRegionSet", 3),
                  "sdk.display_clip");
    vexDisplayClipRegionSetWithIndex(0, 1, ROW, 2, ROW);
    report::check(row_moved("vexDisplayClipRegionSetWithIndex", 2) &&
                      row_moved("vexDisplayClipRegionSetWithIndex", 4),
                  "sdk.display_clip_index");
}

void initialize()
{
    test_printf();
    test_display();
    forward_all();
    report::check(forwarded > 0, "sdk.wrappers", "(%d called)", forwarded);
    report::check(vexStdlibVersion() == 0, "sdk.stdlib_version");
    report::finish();
}

void disabled() {}

void competition_initialize() {}

void autonomous() {}

void opcontrol() {}
