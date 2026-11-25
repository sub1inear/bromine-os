/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include "liblvgl/llemu.hpp"

namespace pros::lcd
{

bool is_initialized(void) { return pros::c::lcd_is_initialized(); }

bool initialize(void) { return pros::c::lcd_initialize(); }

bool shutdown(void) { return pros::c::lcd_shutdown(); }

bool set_text(std::int16_t line, std::string text)
{
    return pros::c::lcd_set_text(line, text.c_str());
}

bool clear(void) { return pros::c::lcd_clear(); }

bool clear_line(std::int16_t line) { return pros::c::lcd_clear_line(line); }

void register_btn0_cb(lcd_btn_cb_fn_t cb) { pros::c::lcd_register_btn0_cb(cb); }

void register_btn1_cb(lcd_btn_cb_fn_t cb) { pros::c::lcd_register_btn1_cb(cb); }

void register_btn2_cb(lcd_btn_cb_fn_t cb) { pros::c::lcd_register_btn2_cb(cb); }

void set_text_align(Text_Align alignment)
{
    pros::c::lcd_set_text_align(static_cast<text_align_e_t>(alignment));
}

std::uint8_t read_buttons(void) { return pros::c::lcd_read_buttons(); }

} // namespace pros::lcd
