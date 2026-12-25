/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <errno.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "display.h"
#include "liblvgl/llemu.h"

#define LCD_LINE_COUNT 8
#define LCD_LINE_BUFFER_SIZE 40
#define LCD_LINE_LENGTH (LCD_LINE_BUFFER_SIZE - 1)

#define BACKGROUND_COLOR 0x404040
#define FRAME_COLOR 0x808080
#define FRAME_BORDER_WIDTH 4

#define SCREEN_WIDTH 440
#define SCREEN_HEIGHT 160
#define SCREEN_PADDING 2
#define SCREEN_COLOR 0x5abc03
#define SCREEN_BORDER_COLOR 0x606060
#define TEXT_COLOR 0x202020
#define TEXT_FONT pros_font_dejavu_mono_18

#define LINE_X 5
#define LINE_WIDTH 426
#define LINE_HEIGHT 18

#define BUTTON_BAR_WIDTH 440
#define BUTTON_BAR_HEIGHT 30
#define BUTTON_BAR_COLOR 0xa0a0a0
#define BUTTON_WIDTH 80
#define BUTTON_COLOR 0x202020
#define BUTTON_PRESSED_COLOR 0x808080

enum lcd_button
{
    LCD_BUTTON_LEFT,
    LCD_BUTTON_CENTER,
    LCD_BUTTON_RIGHT,
    LCD_BUTTON_COUNT
};

static const uint8_t button_masks[LCD_BUTTON_COUNT] = {
    [LCD_BUTTON_LEFT] = LCD_BTN_LEFT,
    [LCD_BUTTON_CENTER] = LCD_BTN_CENTER,
    [LCD_BUTTON_RIGHT] = LCD_BTN_RIGHT,
};

static lcd_s_t lcd;
static bool initialized;
static text_align_e_t text_align = LCD_TEXT_ALIGN_LEFT;

static void on_button_event(lv_event_t *event)
{
    size_t button = (uintptr_t)lv_event_get_user_data(event);
    switch (lv_event_get_code(event))
    {
    case LV_EVENT_PRESSED:
        lcd.touch_bits |= button_masks[button];
        break;
    case LV_EVENT_RELEASED:
    case LV_EVENT_PRESS_LOST:
        lcd.touch_bits &= ~button_masks[button];
        break;
    case LV_EVENT_CLICKED:
        if (lcd.callbacks[button])
        {
            lcd.callbacks[button]();
        }
        break;
    default:
        break;
    }
}

static void style_background(lv_obj_t *background)
{
    lv_obj_set_style_pad_all(background, 0, LV_PART_MAIN);
    lv_obj_set_scrollbar_mode(background, LV_SCROLLBAR_MODE_OFF);
    lv_obj_remove_flag(background, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(background, lv_color_hex(BACKGROUND_COLOR),
                              LV_PART_MAIN);
}

static lv_obj_t *create_frame(lv_obj_t *parent)
{
    lv_obj_t *frame = lv_obj_create(parent);
    lv_obj_set_size(frame, LV_HOR_RES, LV_VER_RES);
    lv_obj_set_style_radius(frame, 0, LV_PART_MAIN);
    lv_obj_set_style_bg_color(frame, lv_color_hex(FRAME_COLOR), LV_PART_MAIN);
    lv_obj_set_style_border_color(frame, lv_color_hex(FRAME_COLOR),
                                  LV_PART_MAIN);
    lv_obj_set_style_border_width(frame, FRAME_BORDER_WIDTH, LV_PART_MAIN);
    lv_obj_set_flex_flow(frame, LV_FLEX_FLOW_COLUMN);
    lv_obj_remove_flag(frame, LV_OBJ_FLAG_SCROLLABLE);
    return frame;
}

static lv_obj_t *create_screen(lv_obj_t *frame)
{
    lv_obj_t *screen = lv_obj_create(frame);
    lv_obj_set_size(screen, SCREEN_WIDTH, SCREEN_HEIGHT);
    lv_obj_set_style_pad_all(screen, SCREEN_PADDING, LV_PART_MAIN);
    lv_obj_set_style_bg_color(screen, lv_color_hex(SCREEN_COLOR), LV_PART_MAIN);
    lv_obj_set_style_border_color(screen, lv_color_hex(SCREEN_BORDER_COLOR),
                                  LV_PART_MAIN);
    lv_obj_set_style_text_color(screen, lv_color_hex(TEXT_COLOR), LV_PART_MAIN);
    lv_obj_set_style_text_font(screen, &TEXT_FONT, LV_PART_MAIN);
    lv_obj_remove_flag(screen, LV_OBJ_FLAG_SCROLLABLE);
    return screen;
}

static lv_obj_t *create_line(lv_obj_t *screen, int32_t line)
{
    lv_obj_t *label = lv_label_create(screen);
    lv_obj_set_width(label, LINE_WIDTH);
    lv_obj_align(label, LV_ALIGN_TOP_LEFT, LINE_X, LINE_HEIGHT * line);
    lv_label_set_long_mode(label, LV_LABEL_LONG_CLIP);
    lv_label_set_text_static(label, "");
    return label;
}

static lv_obj_t *create_button_bar(lv_obj_t *frame)
{
    lv_obj_t *bar = lv_obj_create(frame);
    lv_obj_set_size(bar, BUTTON_BAR_WIDTH, BUTTON_BAR_HEIGHT);
    lv_obj_set_style_pad_all(bar, 0, LV_PART_MAIN);
    lv_obj_set_style_border_width(bar, 0, LV_PART_MAIN);
    lv_obj_set_style_bg_color(bar, lv_color_hex(BUTTON_BAR_COLOR),
                              LV_PART_MAIN);
    lv_obj_set_flex_flow(bar, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(bar, LV_FLEX_ALIGN_SPACE_EVENLY, LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_SPACE_AROUND);
    lv_obj_remove_flag(bar, LV_OBJ_FLAG_SCROLLABLE);
    return bar;
}

static lv_obj_t *create_button(lv_obj_t *bar, size_t button)
{
    lv_obj_t *object = lv_button_create(bar);
    lv_obj_set_width(object, BUTTON_WIDTH);
    lv_obj_set_style_bg_color(object, lv_color_hex(BUTTON_COLOR),
                              LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(object, lv_color_hex(BUTTON_PRESSED_COLOR),
                              LV_PART_MAIN | LV_STATE_PRESSED);
    lv_obj_add_event_cb(object, on_button_event, LV_EVENT_ALL,
                        (void *)(uintptr_t)button);
    return object;
}

static void create_lcd(void)
{
    lcd = (lcd_s_t){0};
    lv_obj_t *background = lv_screen_active();
    style_background(background);
    lcd.frame = create_frame(background);
    lcd.screen = create_screen(lcd.frame);
    for (int32_t line = 0; line < LCD_LINE_COUNT; line++)
    {
        lcd.lcd_text[line] = create_line(lcd.screen, line);
    }
    lcd.btn_container = create_button_bar(lcd.frame);
    for (size_t button = 0; button < LCD_BUTTON_COUNT; button++)
    {
        lcd.btns[button] = create_button(lcd.btn_container, button);
    }
}

static bool require_initialized(void)
{
    if (!initialized)
    {
        errno = ENXIO;
        return false;
    }
    return true;
}

static bool require_line(int16_t line)
{
    if (line < 0 || line >= LCD_LINE_COUNT)
    {
        errno = EINVAL;
        return false;
    }
    return true;
}

static int alignment_padding(int length)
{
    int padding = 0;
    switch (text_align)
    {
    case LCD_TEXT_ALIGN_CENTER:
        padding = (LCD_LINE_BUFFER_SIZE - length) / 2;
        break;
    case LCD_TEXT_ALIGN_RIGHT:
        padding = LCD_LINE_LENGTH - length;
        break;
    default:
        break;
    }
    return padding > 0 ? padding : 0;
}

static bool format_line(char text[LCD_LINE_BUFFER_SIZE], const char *format,
                        va_list args)
{
    va_list measure;
    va_copy(measure, args);
    int length = vsnprintf(NULL, 0, format, measure);
    va_end(measure);
    if (length < 0)
    {
        return false;
    }
    int padding = alignment_padding(length);
    memset(text, ' ', padding);
    vsnprintf(text + padding, LCD_LINE_BUFFER_SIZE - padding, format, args);
    return true;
}

static bool set_line(int16_t line, const char *text)
{
    liblvgl_lock();
    bool valid = require_initialized() && require_line(line);
    if (valid)
    {
        lv_label_set_text(lcd.lcd_text[line], text);
    }
    liblvgl_unlock();
    return valid;
}

static bool set_callback(size_t button, lcd_btn_cb_fn_t callback)
{
    liblvgl_lock();
    bool valid = require_initialized();
    if (valid)
    {
        lcd.callbacks[button] = callback;
    }
    liblvgl_unlock();
    return valid;
}

bool lcd_is_initialized(void) { return initialized; }

bool lcd_initialize(void)
{
    liblvgl_lock();
    bool created = !initialized;
    if (created)
    {
        create_lcd();
        initialized = true;
    }
    liblvgl_unlock();
    return created;
}

bool lcd_shutdown(void)
{
    liblvgl_lock();
    bool valid = require_initialized();
    if (valid)
    {
        lv_obj_delete_async(lcd.frame);
        initialized = false;
    }
    liblvgl_unlock();
    return valid;
}

static bool lcd_vprint(int16_t line, const char *format, va_list args)
{
    char text[LCD_LINE_BUFFER_SIZE];
    return format_line(text, format, args) && set_line(line, text);
}

bool lcd_print(int16_t line, const char *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    bool printed = lcd_vprint(line, fmt, args);
    va_end(args);
    return printed;
}

bool lcd_set_text(int16_t line, const char *text)
{
    return lcd_print(line, "%s", text);
}

bool lcd_clear(void)
{
    liblvgl_lock();
    bool valid = require_initialized();
    if (valid)
    {
        for (size_t line = 0; line < LCD_LINE_COUNT; line++)
        {
            lv_label_set_text_static(lcd.lcd_text[line], "");
        }
    }
    liblvgl_unlock();
    return valid;
}

bool lcd_clear_line(int16_t line) { return set_line(line, ""); }

bool lcd_register_btn0_cb(lcd_btn_cb_fn_t cb)
{
    return set_callback(LCD_BUTTON_LEFT, cb);
}

bool lcd_register_btn1_cb(lcd_btn_cb_fn_t cb)
{
    return set_callback(LCD_BUTTON_CENTER, cb);
}

bool lcd_register_btn2_cb(lcd_btn_cb_fn_t cb)
{
    return set_callback(LCD_BUTTON_RIGHT, cb);
}

uint8_t lcd_read_buttons(void)
{
    if (!require_initialized())
    {
        return 0;
    }
    return lcd.touch_bits;
}

void lcd_set_text_align(text_align_e_t alignment) { text_align = alignment; }
