/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include "frame.hpp"

#define COPY_WIDTH 16
#define COPY_HEIGHT 12
#define TOUCH_WAIT_MS 50
#define PASS "screen"
#define SHAPE(name, ...)                                                       \
    probe(PASS, #name, [] { return pros::c::__VA_ARGS__; });                   \
    frame(#name)

unsigned char scratch[SCRATCH_BYTES];

static std::uint32_t pixels[COPY_WIDTH * COPY_HEIGHT];
static char order[SCRATCH_SHOWN];

static void note(char event)
{
    std::size_t length = std::strlen(order);
    if (length + 1 < sizeof order)
    {
        order[length] = event;
    }
}

static void shapes()
{
    using namespace pros;
    SHAPE(get_pen, screen_get_pen());
    SHAPE(get_eraser, screen_get_eraser());
    SHAPE(set_pen, screen_set_pen(0x12AB34));
    SHAPE(set_eraser, screen_set_eraser(0x200040));
    SHAPE(erase, screen_erase());
    SHAPE(pixel, screen_draw_pixel(10, 20));
    SHAPE(pixel_origin, screen_draw_pixel(0, 0));
    SHAPE(pixel_corner, screen_draw_pixel(479, 239));
    SHAPE(pixel_negative, screen_draw_pixel(-1, -1));
    SHAPE(pixel_outside, screen_draw_pixel(480, 240));
    SHAPE(line, screen_draw_line(5, 5, 200, 90));
    SHAPE(line_backwards, screen_draw_line(300, 200, 40, 10));
    SHAPE(line_outside, screen_draw_line(-50, 30, 600, 300));
    SHAPE(rect, screen_draw_rect(20, 30, 120, 80));
    SHAPE(rect_swapped, screen_draw_rect(220, 130, 150, 60));
    SHAPE(fill_rect, screen_fill_rect(240, 40, 300, 90));
    SHAPE(fill_rect_outside, screen_fill_rect(440, 200, 600, 400));
    SHAPE(circle, screen_draw_circle(100, 150, 30));
    SHAPE(circle_edge, screen_draw_circle(0, 0, 25));
    SHAPE(fill_circle, screen_fill_circle(360, 120, 40));
    SHAPE(circle_negative, screen_draw_circle(50, 50, -5));
    SHAPE(erase_pixel, screen_erase_pixel(250, 50));
    SHAPE(erase_line, screen_erase_line(240, 60, 300, 60));
    SHAPE(erase_rect, screen_erase_rect(30, 40, 60, 60));
    SHAPE(erase_circle, screen_erase_circle(360, 120, 10));
    for (std::size_t i = 0; i < COPY_WIDTH * COPY_HEIGHT; i++)
    {
        pixels[i] = i * 0x010305;
    }
    SHAPE(copy_area,
          screen_copy_area(400, 20, 400 + COPY_WIDTH - 1, 20 + COPY_HEIGHT - 1,
                           pixels, COPY_WIDTH));
    SHAPE(copy_area_stride,
          screen_copy_area(430, 20, 437, 25, pixels, COPY_WIDTH));
    SHAPE(scroll, screen_scroll(20, 15));
    SHAPE(scroll_back, screen_scroll(0, -10));
    SHAPE(scroll_none, screen_scroll(10, 0));
    SHAPE(scroll_area, screen_scroll_area(50, 40, 300, 150, 25));
    SHAPE(scroll_area_back, screen_scroll_area(50, 40, 300, 150, -25));
    SHAPE(set_pen_alpha, screen_set_pen(0xFFABCDEF));
    SHAPE(get_pen_alpha, screen_get_pen());
}

static void text()
{
    using namespace pros;
    pros::c::screen_erase();
    for (int format : {0, 1, 2, 3, 4, 5, 99, -1})
    {
        static text_format_e_t chosen;
        chosen = static_cast<text_format_e_t>(format);
        char name[NAME_MAX_LENGTH];
        std::snprintf(name, sizeof name, "print_%d", format);
        probe(PASS, name,
              [] { return c::screen_print(chosen, 3, "line %d", 42); });
        frame(name);
        std::snprintf(name, sizeof name, "print_at_%d", format);
        probe(PASS, name,
              [] { return c::screen_print_at(chosen, 60, 150, "at %s", "x"); });
        frame(name);
    }
    SHAPE(print_line_0, screen_print(E_TEXT_MEDIUM, 0, "top"));
    SHAPE(print_line_11, screen_print(E_TEXT_MEDIUM, 11, "bottom"));
    SHAPE(print_line_negative, screen_print(E_TEXT_MEDIUM, -1, "above"));
    SHAPE(print_line_outside, screen_print(E_TEXT_MEDIUM, 40, "below"));
    SHAPE(print_empty, screen_print(E_TEXT_MEDIUM, 5, "%s", ""));
    SHAPE(print_long,
          screen_print(E_TEXT_MEDIUM, 6, "%s",
                       "a long line of text that runs past the right edge of "
                       "the screen and keeps going for a while"));
    SHAPE(print_float, screen_print(E_TEXT_MEDIUM, 8, "%.3f", 3.14159));
    SHAPE(print_at_negative, screen_print_at(E_TEXT_SMALL, -20, -5, "edge"));
}

static void percent()
{
    if (!report::supported("screen.percent_is_text"))
    {
        return;
    }
    pros::c::screen_erase();
    pros::c::screen_print(pros::E_TEXT_MEDIUM, 7, "100%% %%d %%s");
    std::uint32_t want = frame("percent_escaped");
    pros::c::screen_erase();
    pros::c::screen_print(pros::E_TEXT_MEDIUM, 7, "%s", "100% %d %s");
    report::check(frame("percent_argument") == want, "screen.percent_is_text");
}

static void classes()
{
    using namespace pros;
    probe(PASS, "class_set_pen_color",
          [] { return screen::set_pen(Color::red); });
    probe(PASS, "class_get_pen", [] { return screen::get_pen(); });
    probe(PASS, "class_set_eraser_color",
          [] { return screen::set_eraser(Color::dark_blue); });
    probe(PASS, "class_get_eraser", [] { return screen::get_eraser(); });
    probe(PASS, "class_erase", [] { return screen::erase(); });
    probe(PASS, "class_line", [] { return screen::draw_line(1, 2, 30, 40); });
    probe(PASS, "class_erase_line",
          [] { return screen::erase_line(1, 2, 10, 13); });
    probe(PASS, "class_rect", [] { return screen::draw_rect(50, 5, 90, 25); });
    probe(PASS, "class_fill_rect",
          [] { return screen::fill_rect(100, 5, 140, 25); });
    probe(PASS, "class_erase_rect",
          [] { return screen::erase_rect(110, 10, 120, 20); });
    probe(PASS, "class_circle", [] { return screen::draw_circle(60, 90, 20); });
    probe(PASS, "class_fill_circle",
          [] { return screen::fill_circle(160, 90, 20); });
    probe(PASS, "class_erase_circle",
          [] { return screen::erase_circle(160, 90, 5); });
    probe(PASS, "class_pixel", [] { return screen::draw_pixel(200, 90); });
    probe(PASS, "class_erase_pixel", [] { return screen::erase_pixel(55, 5); });
    probe(PASS, "class_scroll", [] { return screen::scroll(5, 5); });
    probe(PASS, "class_scroll_area",
          [] { return screen::scroll_area(0, 0, 100, 100, 5); });
    probe(PASS, "class_copy_area",
          []
          {
              return screen::copy_area(300, 20, 300 + COPY_WIDTH - 1,
                                       20 + COPY_HEIGHT - 1, pixels,
                                       COPY_WIDTH);
          });
    probe(PASS, "class_print",
          [] { screen::print(E_TEXT_MEDIUM, 6, "%s", std::string("text")); });
    probe(PASS, "class_print_at",
          [] { screen::print(E_TEXT_LARGE, 20, 180, "%d", 7); });
    frame("classes");
}

static void show_touch(const char *name)
{
    pros::delay(TOUCH_WAIT_MS);
    pros::screen_touch_status_s_t status = pros::c::screen_touch_status();
    report::data(name,
                 "status %d at %d,%d, pressed %ld, released %ld, order %s",
                 status.touch_status, status.x, status.y,
                 (long)status.press_count, (long)status.release_count, order);
    std::memset(order, 0, sizeof order);
}

static void touch()
{
    using namespace pros;
    show_touch("touch.idle");
    probe(PASS, "callback_first",
          []
          {
              return c::screen_touch_callback([] { note('1'); },
                                              E_TOUCH_PRESSED);
          });
    probe(
        PASS, "callback_second", []
        { return screen::touch_callback([] { note('2'); }, E_TOUCH_PRESSED); });
    probe(PASS, "callback_released",
          []
          {
              return c::screen_touch_callback([] { note('r'); },
                                              E_TOUCH_RELEASED);
          });
    probe(
        PASS, "callback_held", []
        { return c::screen_touch_callback([] { note('h'); }, E_TOUCH_HELD); });
    show_touch("touch.registered");
    emulator()->touch(true, 100, 60);
    show_touch("touch.pressed");
    emulator()->touch(true, 140, 90);
    show_touch("touch.moved");
    emulator()->touch(false, 140, 90);
    show_touch("touch.released");
    show_touch("touch.quiet");
    emulator()->touch(true, 0, 0);
    show_touch("touch.corner");
    emulator()->touch(false, 0, 0);
    show_touch("touch.done");
}

void initialize()
{
    shapes();
    text();
    classes();
    touch();
    probe(PASS, "callback_null",
          []
          {
              return pros::c::screen_touch_callback(nullptr,
                                                    pros::E_TOUCH_HELD);
          });
    percent();
    report::finish();
}

void disabled() {}

void competition_initialize() {}

void autonomous() {}

void opcontrol() {}
