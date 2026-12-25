/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include "frame.hpp"
#include "liblvgl/llemu.hpp"
#include "liblvgl/lvgl.h"

#define SETTLE_MS 200
#define BUTTON_Y 212
#define LEFT_X 90
#define CENTER_X 240
#define RIGHT_X 390
#define LINES 8
#define CORNER 10
#define PASS "llemu"
#define STEP(name, ...)                                                        \
    if (probe(PASS, #name, [] { return __VA_ARGS__; }))                        \
    {                                                                          \
        pros::delay(SETTLE_MS);                                                \
        frame(#name, CORNER);                                                  \
    }                                                                          \
    static_assert(true)

unsigned char scratch[SCRATCH_BYTES];

static int clicks[3];

static void buttons(const char *name)
{
    pros::delay(SETTLE_MS);
    report::data(name, "bits %d, clicks %d %d %d", pros::c::lcd_read_buttons(),
                 clicks[0], clicks[1], clicks[2]);
}

static void press(const char *name, int x)
{
    char full[NAME_MAX_LENGTH];
    emulator()->touch(true, x, BUTTON_Y);
    std::snprintf(full, sizeof full, "buttons.%s_down", name);
    buttons(full);
    frame(full, CORNER);
    emulator()->touch(false, x, BUTTON_Y);
    std::snprintf(full, sizeof full, "buttons.%s_up", name);
    buttons(full);
}

#define WIDE 0x10FFFFF

void initialize()
{
    using namespace pros;
    pros::delay(SETTLE_MS);
    probe(PASS, "before.is_initialized",
          [] { return c::lcd_is_initialized(); });
    probe(PASS, "before.print", [] { return c::lcd_print(0, "early"); });
    probe(PASS, "before.clear", [] { return c::lcd_clear(); });
    probe(PASS, "before.shutdown", [] { return c::lcd_shutdown(); });
    STEP(initialize, c::lcd_initialize());
    probe(PASS, "initialize_twice", [] { return c::lcd_initialize(); });
    probe(PASS, "is_initialized", [] { return lcd::is_initialized(); });
    probe(PASS, "class.initialize_twice", [] { return lcd::initialize(); });
    probe(PASS, "class.read_buttons", [] { return lcd::read_buttons(); });
    probe(PASS, "class.clear", [] { return lcd::clear(); });
    probe(PASS, "class.shutdown", [] { return lcd::shutdown(); });
    probe(PASS, "class.initialize", [] { return lcd::initialize(); });
    for (int line = 0; line < LINES; line++)
    {
        lcd::print(line, "line %d %s", line, "text");
    }
    pros::delay(SETTLE_MS);
    frame("lines", CORNER);
    STEP(set_text, c::lcd_set_text(2, "replaced"));
    STEP(set_text_class, lcd::set_text(3, std::string("from a string")));
    STEP(print_long,
         c::lcd_print(4, "%s",
                      "a long line that does not fit in the width of the lcd"));
    STEP(print_empty, c::lcd_print(5, "%s", ""));
    STEP(print_invalid, c::lcd_print(5, "%lc", static_cast<wint_t>(WIDE)));
    STEP(print_outside, c::lcd_print(8, "outside"));
    STEP(print_negative, c::lcd_print(-1, "outside"));
    STEP(clear_line, c::lcd_clear_line(1));
    STEP(clear_line_outside, c::lcd_clear_line(9));
    c::lcd_set_text_align(LCD_TEXT_ALIGN_CENTER);
    STEP(center, c::lcd_print(6, "center"));
    lcd::set_text_align(lcd::Text_Align::RIGHT);
    STEP(right, c::lcd_print(7, "right"));
    c::lcd_set_text_align(LCD_TEXT_ALIGN_LEFT);
    lcd::register_btn0_cb([] { clicks[0]++; });
    lcd::register_btn1_cb([] { clicks[1]++; });
    lcd::register_btn2_cb([] { clicks[2]++; });
    press("left", LEFT_X);
    press("center", CENTER_X);
    press("right", RIGHT_X);
    press("outside", 5);
    probe(PASS, "clear", [] { return c::lcd_clear(); });
    pros::delay(SETTLE_MS);
    frame("clear", CORNER);
    STEP(print_after_clear, c::lcd_print(0, "again"));
    STEP(shutdown, c::lcd_shutdown());
    probe(PASS, "after.is_initialized", [] { return c::lcd_is_initialized(); });
    probe(PASS, "after.shutdown", [] { return c::lcd_shutdown(); });
    STEP(restart, c::lcd_initialize());
    report::finish();
}

void disabled() {}

void competition_initialize() {}

void autonomous() {}

void opcontrol() {}
