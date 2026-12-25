/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include "suite.hpp"

#include "pros/apix.h"

#include <cerrno>
#include <cmath>
#include <cstring>

#define SCREEN_W 480
#define SCREEN_H 240
#define PROBE_X0 300
#define PROBE_Y0 120
#define PROBE_SIZE 20
#define RGB_MASK 0x00ffffff
#define BLIT_W 64
#define BLIT_H 32
#define JUMP_TABLE_START 0x037FC000u
#define JUMP_BATTERY_TEMPERATURE 0xa08
#define JUMP_BATTERY_CAPACITY 0xa0c

using namespace pros;
using namespace pros::c;

namespace suite
{

void test_system()
{
    begin("system");

    std::int32_t mv = battery_get_voltage();
    std::int32_t ma = battery_get_current();
    double capacity = battery_get_capacity();
    double temperature = battery_get_temperature();
    info("battery", "(%ld mV, %ld mA, %.4g%%, %.4g C)", (long)mv, (long)ma,
         capacity, temperature);
    check(mv > 9000 && mv < 15000, "battery_voltage_plausible", "(%ld mV)",
          (long)mv);
    check(capacity >= 0 && capacity <= 100, "battery_capacity_range", "(%.4g)",
          capacity);
    check(temperature > 0 && temperature < 80, "battery_temperature_plausible",
          "(%.4g C)", temperature);

    typedef double (*soft_double_fn)(void) __attribute__((pcs("aapcs")));
    typedef double (*hard_double_fn)(void) __attribute__((pcs("aapcs-vfp")));
    using int_fn = std::int32_t (*)(void);
    std::uintptr_t table = JUMP_TABLE_START;
    double hard_capacity =
        (*(hard_double_fn *)(table + JUMP_BATTERY_CAPACITY))();
    double soft_capacity =
        (*(soft_double_fn *)(table + JUMP_BATTERY_CAPACITY))();
    double hard_temperature =
        (*(hard_double_fn *)(table + JUMP_BATTERY_TEMPERATURE))();
    double soft_temperature =
        (*(soft_double_fn *)(table + JUMP_BATTERY_TEMPERATURE))();
    std::int32_t int_capacity = (*(int_fn *)(table + JUMP_BATTERY_CAPACITY))();
    info("battery_double_abi",
         "(capacity: hard-float %.4g, soft-float %.4g, as int %ld; "
         "temperature: hard-float %.4g, soft-float %.4g)",
         hard_capacity, soft_capacity, (long)int_capacity, hard_temperature,
         soft_temperature);
    check(std::fabs(battery_get_capacity() - soft_capacity) < 1 &&
              std::fabs(battery_get_temperature() - soft_temperature) < 1,
          "sdk_doubles_use_base_pcs",
          "(kernel %.4g%% %.4g C, soft-float call %.4g%% %.4g C)",
          battery_get_capacity(), battery_get_temperature(), soft_capacity,
          soft_temperature);
    check(pros::battery::get_voltage() == mv ||
              std::labs(pros::battery::get_voltage() - mv) < 200,
          "battery_cpp_matches");

    std::uint8_t status = competition_get_status();
    info("competition",
         "(status 0x%02x: disabled %d, autonomous %d, connected %d, field %d, "
         "switch %d)",
         status, competition_is_disabled(), competition_is_autonomous(),
         competition_is_connected(), competition_is_field(),
         competition_is_switch());
    check(competition_is_connected() == ((status & COMPETITION_CONNECTED) != 0),
          "competition_connected_bit");
    check(competition_is_disabled() == ((status & COMPETITION_DISABLED) != 0),
          "competition_disabled_bit");
    check(!(competition_is_field() && competition_is_switch()),
          "field_and_switch_exclusive");
    check(pros::competition::get_status() == status, "competition_cpp_matches");

    std::int32_t master = controller_is_connected(E_CONTROLLER_MASTER);
    std::int32_t partner = controller_is_connected(E_CONTROLLER_PARTNER);
    info("controllers", "(master %ld, partner %ld)", (long)master,
         (long)partner);
    check(master == 0 || master == 1, "controller_is_connected_boolean");
    errno = 0;
    check_error(controller_is_connected((controller_id_e_t)2), EINVAL,
                "controller_id_2_einval");
    errno = 0;
    check_error(controller_get_digital_new_press(E_CONTROLLER_MASTER,
                                                 (controller_digital_e_t)1),
                EINVAL, "new_press_invalid_button");
    if (master == 0)
    {
        check(controller_get_analog(E_CONTROLLER_MASTER,
                                    E_CONTROLLER_ANALOG_LEFT_X) == 0,
              "analog_zero_unconnected");
        check(controller_get_digital(E_CONTROLLER_MASTER,
                                     E_CONTROLLER_DIGITAL_A) == 0,
              "digital_zero_unconnected");
        check(controller_get_digital_new_press(E_CONTROLLER_MASTER,
                                               E_CONTROLLER_DIGITAL_A) == 0,
              "new_press_zero_unconnected");
        errno = 0;
        std::int32_t text =
            controller_set_text(E_CONTROLLER_MASTER, 0, 0, "bromine");
        info("set_text_unconnected", "(return %ld, errno %d %s)", (long)text,
             errno, strerror(errno));
        errno = 0;
        std::int32_t rumble = controller_rumble(E_CONTROLLER_MASTER, ".-");
        info("rumble_unconnected", "(return %ld, errno %d)", (long)rumble,
             errno);
        std::int32_t battery =
            controller_get_battery_level(E_CONTROLLER_MASTER);
        info("controller_battery_unconnected", "(%ld)", (long)battery);
        pros::Controller cpp(pros::E_CONTROLLER_MASTER);
        check(cpp.is_connected() == 0, "controller_cpp_unconnected");
    }
    else
    {
        info("controller_connected",
             "(run the 'controller' notes in the checklist)");
        pros::Controller cpp(pros::E_CONTROLLER_MASTER);
        check(cpp.clear() == 1 || errno == EAGAIN, "controller_clear");
        pros::delay(60);
        check(cpp.print(0, 0, "Bromine %d", 1) == 1 || errno == EAGAIN,
              "controller_print");
        pros::delay(60);
        check(cpp.rumble(".") == 1 || errno == EAGAIN, "controller_rumble");
        check(cpp.get_battery_level() >= 0, "controller_battery_level", "(%ld)",
              (long)cpp.get_battery_level());
    }
}

void test_screen()
{
    begin("screen");

    check(screen_set_pen(0x123456) == 1 && screen_get_pen() == 0x123456,
          "pen_roundtrip");
    check(screen_set_eraser(0x654321) == 1 && screen_get_eraser() == 0x654321,
          "eraser_roundtrip");
    pros::screen::set_pen(pros::Color::orange);
    check((screen_get_pen() & RGB_MASK) == (std::uint32_t)pros::Color::orange,
          "pen_cpp_color_enum");

    screen_set_eraser(0x000000);
    screen_set_pen(0xff0000);
    check(screen_fill_rect(PROBE_X0, PROBE_Y0, PROBE_X0 + PROBE_SIZE,
                           PROBE_Y0 + PROBE_SIZE) == 1,
          "fill_rect");
    check(screen_erase_rect(PROBE_X0, PROBE_Y0, PROBE_X0 + PROBE_SIZE / 2,
                            PROBE_Y0 + PROBE_SIZE) == 1,
          "erase_rect");
    screen_set_pen(0x00ff00);
    check(screen_draw_pixel(PROBE_X0 + 40, PROBE_Y0) == 1, "draw_pixel");
    check(screen_erase_pixel(PROBE_X0 + 40, PROBE_Y0) == 1, "erase_pixel");
    screen_set_pen(0x0000ff);
    check(screen_draw_line(PROBE_X0 + 50, PROBE_Y0, PROBE_X0 + 70, PROBE_Y0) ==
              1,
          "draw_line");
    check(screen_erase_line(PROBE_X0 + 50, PROBE_Y0 + 4, PROBE_X0 + 70,
                            PROBE_Y0 + 4) == 1,
          "erase_line");
    screen_set_pen(0xffff00);
    check(screen_fill_circle(PROBE_X0 + 100, PROBE_Y0 + 10, 8) == 1,
          "fill_circle");
    screen_set_pen(0xff00ff);
    check(screen_draw_circle(PROBE_X0 + 140, PROBE_Y0 + 10, 8) == 1,
          "draw_circle");
    check(screen_erase_circle(PROBE_X0 + 170, PROBE_Y0 + 10, 8) == 1,
          "erase_circle");
    check(screen_draw_rect(PROBE_X0, PROBE_Y0 + 40, PROBE_X0 + 20,
                           PROBE_Y0 + 60) == 1,
          "draw_rect");

    static std::uint32_t gradient[BLIT_W * BLIT_H];
    for (int y = 0; y < BLIT_H; y++)
    {
        for (int x = 0; x < BLIT_W; x++)
        {
            gradient[y * BLIT_W + x] = ((std::uint32_t)(x * 4) << 16) |
                                       ((std::uint32_t)(y * 8) << 8) | 0x80;
        }
    }
    check(screen_copy_area(PROBE_X0 + 40, PROBE_Y0 + 40,
                           PROBE_X0 + 40 + BLIT_W - 1,
                           PROBE_Y0 + 40 + BLIT_H - 1, gradient, BLIT_W) == 1,
          "copy_area_gradient");

    screen_set_pen(0xffffff);
    check(screen_print(pros::E_TEXT_SMALL, 6, "small %d", 1) == 1,
          "print_small");
    check(screen_print(pros::E_TEXT_MEDIUM, 7, "medium %s", "text") == 1,
          "print_medium");
    check(screen_print_at(pros::E_TEXT_LARGE, 10, 170, "Large") == 1,
          "print_at_large");
    check(screen_print_at(pros::E_TEXT_MEDIUM_CENTER, 240, 140, "centre") == 1,
          "print_at_medium_center");
    check(screen_print_at(pros::E_TEXT_LARGE_CENTER, 240, 100, "C") == 1,
          "print_at_large_center");
    pros::screen::print(pros::E_TEXT_SMALL, 8, "cpp print %d %.1f", 3, 4.5);

    pros::screen_touch_status_s_t touch = screen_touch_status();
    check(touch.touch_status == pros::E_TOUCH_RELEASED ||
              touch.touch_status == pros::E_TOUCH_HELD ||
              touch.touch_status == pros::E_TOUCH_PRESSED,
          "touch_status_valid",
          "(status %d at %d,%d, presses %ld, releases %ld)",
          (int)touch.touch_status, touch.x, touch.y, (long)touch.press_count,
          (long)touch.release_count);

    screen_set_pen(0x00ffff);
    screen_fill_rect(PROBE_X0 + 150, 40, PROBE_X0 + 160, 50);
    check(screen_scroll_area(PROBE_X0 + 150, 0, PROBE_X0 + 160, 60, 10) == 1,
          "scroll_area");

    note("screen_visual",
         "(type 'run screen' and look before anything else draws, or use "
         "Capture Brain Screen: right half shows a "
         "red half-square, a blue line, a yellow disc, a magenta ring, a "
         "magenta square outline, a red-to-green "
         "gradient block, a cyan square scrolled up; text in three sizes and a "
         "centred word)");
}

} // namespace suite
