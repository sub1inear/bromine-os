/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include "frame.hpp"
#include "liblvgl/lvgl.h"

#define SETTLE_MS 400
#define BELOW_DISPLAY_PRIORITY 2
#define TOUCH_MS 300
#define REST_MS 2000
#define CANVAS_SIZE 60
#define POINTS 10

extern "C" void rtos_suspend_all();
extern "C" std::int32_t rtos_resume_all();

unsigned char scratch[SCRATCH_BYTES];

static int clicks;
static int changes;
static int value;

static void count(lv_event_t *event)
{
    clicks += lv_event_get_code(event) == LV_EVENT_CLICKED;
    changes += lv_event_get_code(event) == LV_EVENT_VALUE_CHANGED;
}

static void show_counts(const char *name)
{
    char full[FULL_NAME_LENGTH];
    std::snprintf(full, sizeof full, "touch.%s", name);
    report::data(full, "clicks %d, changes %d, value %d", clicks, changes,
                 value);
}

static void touch(const char *name, int x, int y, int to_x, int to_y)
{
    emulator()->touch(true, x, y);
    pros::delay(TOUCH_MS);
    if (x != to_x || y != to_y)
    {
        emulator()->touch(true, (x + to_x) / 2, (y + to_y) / 2);
        pros::delay(TOUCH_MS);
        emulator()->touch(true, to_x, to_y);
        pros::delay(TOUCH_MS);
    }
    char full[FULL_NAME_LENGTH];
    std::snprintf(full, sizeof full, "%s_down", name);
    frame(full);
    emulator()->touch(false, to_x, to_y);
    pros::delay(REST_MS);
    std::snprintf(full, sizeof full, "%s_up", name);
    frame(full);
}

template <typename F>
static void show(const char *name, F build)
{
    clicks = changes = value = 0;
    rtos_suspend_all();
    lv_obj_t *old = lv_screen_active();
    lv_obj_t *screen = lv_obj_create(nullptr);
    lv_screen_load(screen);
    lv_obj_delete(old);
    build(screen);
    rtos_resume_all();
    pros::delay(SETTLE_MS);
    std::uint32_t before = report::failures;
    std::uint32_t corner = emulator()->pixel(0, 0);
    frame(name);
    bool drawn = false;
    for (int y = 0; y < FRAME_HEIGHT && !drawn; y += 2)
    {
        for (int x = 0; x < FRAME_WIDTH && !drawn; x++)
        {
            drawn = emulator()->pixel(x, y) != corner;
        }
    }
    char full[FULL_NAME_LENGTH];
    std::snprintf(full, sizeof full, "lvgl.%s", name);
    report::check(drawn && before == (std::uint32_t)report::failures, full);
}

static void basic()
{
    show("label",
         [](lv_obj_t *screen)
         {
             lv_obj_t *label = lv_label_create(screen);
             lv_label_set_text_fmt(label, "Bearing %d\nsecond line", 90);
             lv_obj_center(label);
         });
    show("button",
         [](lv_obj_t *screen)
         {
             lv_obj_t *button = lv_button_create(screen);
             lv_obj_set_size(button, 160, 60);
             lv_obj_center(button);
             lv_obj_add_event_cb(button, count, LV_EVENT_ALL, nullptr);
             lv_label_set_text(lv_label_create(button), "Press");
         });
    touch("button_press", 240, 120, 240, 120);
    show_counts("button");
    show("arc",
         [](lv_obj_t *screen)
         {
             lv_obj_t *arc = lv_arc_create(screen);
             lv_arc_set_value(arc, 65);
             lv_obj_center(arc);
         });
    show("bar",
         [](lv_obj_t *screen)
         {
             lv_obj_t *bar = lv_bar_create(screen);
             lv_bar_set_value(bar, 40, LV_ANIM_OFF);
             lv_obj_center(bar);
         });
    show("led",
         [](lv_obj_t *screen)
         {
             lv_obj_t *led = lv_led_create(screen);
             lv_led_set_color(led, lv_palette_main(LV_PALETTE_RED));
             lv_led_set_brightness(led, 200);
             lv_obj_center(led);
         });
    show("line",
         [](lv_obj_t *screen)
         {
             static const lv_point_precise_t points[] = {
                 {10, 10}, {120, 90}, {240, 30}, {400, 200}};
             lv_obj_t *line = lv_line_create(screen);
             lv_line_set_points(line, points, 4);
             lv_obj_set_style_line_width(line, 6, 0);
         });
    show("checkbox",
         [](lv_obj_t *screen)
         {
             lv_obj_t *box = lv_checkbox_create(screen);
             lv_checkbox_set_text(box, "Enabled");
             lv_obj_add_state(box, LV_STATE_CHECKED);
             lv_obj_center(box);
         });
    show("styles",
         [](lv_obj_t *screen)
         {
             lv_obj_t *box = lv_obj_create(screen);
             lv_obj_set_size(box, 200, 120);
             lv_obj_center(box);
             lv_obj_set_style_bg_color(box, lv_color_hex(0x102040), 0);
             lv_obj_set_style_bg_grad_color(box, lv_color_hex(0x80C0FF), 0);
             lv_obj_set_style_bg_grad_dir(box, LV_GRAD_DIR_VER, 0);
             lv_obj_set_style_border_width(box, 5, 0);
             lv_obj_set_style_radius(box, 20, 0);
             lv_obj_set_style_shadow_width(box, 25, 0);
             lv_obj_set_style_opa(box, LV_OPA_70, 0);
             lv_obj_set_style_transform_rotation(box, 150, 0);
         });
    show("flex",
         [](lv_obj_t *screen)
         {
             lv_obj_set_flex_flow(screen, LV_FLEX_FLOW_ROW_WRAP);
             for (int i = 0; i < 12; i++)
             {
                 lv_obj_t *item = lv_button_create(screen);
                 lv_obj_set_size(item, 90, 40);
                 lv_label_set_text_fmt(lv_label_create(item), "%d", i);
             }
         });
}

static void inputs()
{
    show("slider",
         [](lv_obj_t *screen)
         {
             lv_obj_t *slider = lv_slider_create(screen);
             lv_obj_set_width(slider, 300);
             lv_obj_center(slider);
             lv_obj_add_event_cb(
                 slider,
                 [](lv_event_t *event)
                 {
                     value = lv_slider_get_value(
                         (lv_obj_t *)lv_event_get_target(event));
                 },
                 LV_EVENT_VALUE_CHANGED, nullptr);
         });
    touch("slider_drag", 92, 120, 300, 120);
    show_counts("slider");
    show("switch",
         [](lv_obj_t *screen)
         {
             lv_obj_t *toggle = lv_switch_create(screen);
             lv_obj_set_size(toggle, 100, 50);
             lv_obj_center(toggle);
             lv_obj_add_event_cb(toggle, count, LV_EVENT_ALL, nullptr);
         });
    touch("switch_press", 240, 120, 240, 120);
    show_counts("switch");
    show("dropdown",
         [](lv_obj_t *screen)
         {
             lv_obj_t *list = lv_dropdown_create(screen);
             lv_dropdown_set_options(list, "Left\nRight\nSkills");
             lv_obj_align(list, LV_ALIGN_TOP_MID, 0, 20);
             lv_obj_add_event_cb(list, count, LV_EVENT_ALL, nullptr);
         });
    touch("dropdown_open", 240, 40, 240, 40);
    touch("dropdown_pick", 240, 110, 240, 110);
    show_counts("dropdown");
    show("roller",
         [](lv_obj_t *screen)
         {
             lv_obj_t *roller = lv_roller_create(screen);
             lv_roller_set_options(roller, "One\nTwo\nThree\nFour\nFive",
                                   LV_ROLLER_MODE_NORMAL);
             lv_roller_set_selected(roller, 2, LV_ANIM_OFF);
             lv_obj_center(roller);
         });
    show("keyboard",
         [](lv_obj_t *screen)
         {
             lv_obj_t *area = lv_textarea_create(screen);
             lv_obj_set_size(area, 460, 90);
             lv_obj_add_event_cb(area, count, LV_EVENT_VALUE_CHANGED, nullptr);
             lv_obj_t *keyboard = lv_keyboard_create(screen);
             lv_keyboard_set_textarea(keyboard, area);
         });
    touch("keyboard_key", 100, 140, 100, 140);
    show_counts("keyboard");
    show("buttonmatrix",
         [](lv_obj_t *screen)
         {
             static const char *map[] = {"1", "2", "\n", "3", "4", ""};
             lv_obj_t *matrix = lv_buttonmatrix_create(screen);
             lv_buttonmatrix_set_map(matrix, map);
             lv_obj_center(matrix);
         });
    show("spinbox",
         [](lv_obj_t *screen)
         {
             lv_obj_t *box = lv_spinbox_create(screen);
             lv_spinbox_set_digit_format(box, 5, 2);
             lv_spinbox_set_value(box, 123);
             lv_spinbox_increment(box);
             lv_obj_center(box);
         });
    show("scroll",
         [](lv_obj_t *screen)
         {
             lv_obj_t *label = lv_label_create(screen);
             lv_label_set_text(label, "1\n2\n3\n4\n5\n6\n7\n8\n9\n10\n11\n12"
                                      "\n13\n14\n15\n16\n17\n18\n19\n20");
         });
    touch("scroll_drag", 240, 200, 240, 60);
}

static void containers()
{
    show("chart",
         [](lv_obj_t *screen)
         {
             lv_obj_t *chart = lv_chart_create(screen);
             lv_obj_set_size(chart, 400, 200);
             lv_obj_center(chart);
             lv_chart_series_t *series =
                 lv_chart_add_series(chart, lv_palette_main(LV_PALETTE_BLUE),
                                     LV_CHART_AXIS_PRIMARY_Y);
             for (int i = 0; i < POINTS; i++)
             {
                 lv_chart_set_next_value(chart, series, i * i);
             }
         });
    show("table",
         [](lv_obj_t *screen)
         {
             lv_obj_t *table = lv_table_create(screen);
             lv_table_set_cell_value(table, 0, 0, "Motor");
             lv_table_set_cell_value(table, 0, 1, "Temp");
             lv_table_set_cell_value_fmt(table, 1, 0, "%d", 11);
             lv_table_set_cell_value(table, 1, 1, "35 C");
         });
    show("tabview",
         [](lv_obj_t *screen)
         {
             lv_obj_t *tabs = lv_tabview_create(screen);
             lv_label_set_text(
                 lv_label_create(lv_tabview_add_tab(tabs, "Auton")), "first");
             lv_label_set_text(
                 lv_label_create(lv_tabview_add_tab(tabs, "Debug")), "second");
         });
    touch("tabview_second", 360, 20, 360, 20);
    show("list",
         [](lv_obj_t *screen)
         {
             lv_obj_t *list = lv_list_create(screen);
             lv_list_add_text(list, "Files");
             lv_list_add_button(list, LV_SYMBOL_FILE, "New");
             lv_list_add_button(list, LV_SYMBOL_SAVE, "Save");
         });
    show("menu",
         [](lv_obj_t *screen)
         {
             lv_obj_t *menu = lv_menu_create(screen);
             lv_obj_set_size(menu, 480, 240);
             lv_obj_t *page = lv_menu_page_create(menu, nullptr);
             lv_label_set_text(lv_label_create(lv_menu_cont_create(page)),
                               "Item");
             lv_menu_set_page(menu, page);
         });
    show("msgbox",
         [](lv_obj_t *screen)
         {
             lv_obj_t *box = lv_msgbox_create(screen);
             lv_msgbox_add_title(box, "Warning");
             lv_msgbox_add_text(box, "Motor is hot");
             lv_msgbox_add_footer_button(box, "OK");
         });
    show("window",
         [](lv_obj_t *screen)
         {
             lv_obj_t *window = lv_win_create(screen);
             lv_win_add_title(window, "Title");
             lv_label_set_text(lv_label_create(lv_win_get_content(window)),
                               "content");
         });
    show("tileview",
         [](lv_obj_t *screen)
         {
             lv_obj_t *view = lv_tileview_create(screen);
             lv_label_set_text(
                 lv_label_create(lv_tileview_add_tile(view, 0, 0, LV_DIR_ALL)),
                 "tile");
         });
    show("calendar",
         [](lv_obj_t *screen)
         {
             lv_obj_t *calendar = lv_calendar_create(screen);
             lv_calendar_set_today_date(calendar, 2026, 4, 21);
             lv_calendar_set_showed_date(calendar, 2026, 4);
             lv_obj_center(calendar);
         });
}

static void drawing()
{
    show("scale",
         [](lv_obj_t *screen)
         {
             lv_obj_t *scale = lv_scale_create(screen);
             lv_obj_set_size(scale, 400, 60);
             lv_scale_set_total_tick_count(scale, 21);
             lv_scale_set_major_tick_every(scale, 5);
             lv_obj_center(scale);
         });
    show("spangroup",
         [](lv_obj_t *screen)
         {
             lv_obj_t *group = lv_spangroup_create(screen);
             lv_obj_set_width(group, 300);
             lv_span_t *first = lv_spangroup_new_span(group);
             lv_span_set_text(first, "plain ");
             lv_span_t *second = lv_spangroup_new_span(group);
             lv_span_set_text(second, "coloured");
             lv_style_set_text_color(lv_span_get_style(second),
                                     lv_palette_main(LV_PALETTE_GREEN));
             lv_spangroup_refr_mode(group);
         });
    show("canvas",
         [](lv_obj_t *screen)
         {
             LV_DRAW_BUF_DEFINE_STATIC(buffer, CANVAS_SIZE, CANVAS_SIZE,
                                       LV_COLOR_FORMAT_RGB565);
             LV_DRAW_BUF_INIT_STATIC(buffer);
             lv_obj_t *canvas = lv_canvas_create(screen);
             lv_canvas_set_draw_buf(canvas, &buffer);
             lv_canvas_fill_bg(canvas, lv_color_hex(0x204060), LV_OPA_COVER);
             for (int i = 0; i < CANVAS_SIZE; i++)
             {
                 lv_canvas_set_px(canvas, i, i, lv_color_hex(0xFFFFFF),
                                  LV_OPA_COVER);
             }
             lv_obj_center(canvas);
         });
    show("symbol",
         [](lv_obj_t *screen)
         {
             lv_obj_t *image = lv_image_create(screen);
             lv_image_set_src(image, LV_SYMBOL_BATTERY_FULL);
             lv_obj_center(image);
         });
    show("animation",
         [](lv_obj_t *screen)
         {
             lv_obj_t *box = lv_obj_create(screen);
             lv_obj_set_size(box, 50, 50);
             lv_anim_t animation;
             lv_anim_init(&animation);
             lv_anim_set_var(&animation, box);
             lv_anim_set_values(&animation, 0, 300);
             lv_anim_set_duration(&animation, SETTLE_MS / 4);
             lv_anim_set_exec_cb(&animation, [](void *object, std::int32_t x)
                                 { lv_obj_set_x((lv_obj_t *)object, x); });
             lv_anim_start(&animation);
         });
}

void initialize()
{
    pros::c::task_set_priority(nullptr, BELOW_DISPLAY_PRIORITY);
    pros::delay(SETTLE_MS);
    basic();
    inputs();
    containers();
    drawing();
    report::finish();
}

void disabled() {}

void competition_initialize() {}

void autonomous() {}

void opcontrol() {}
