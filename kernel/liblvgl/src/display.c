/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <stdalign.h>
#include <stdint.h>

#include "display.h"
#include "liblvgl/lvgl.h"
#include "pros/rtos.h"
#include "pros/screen.h"

#define DISPLAY_TASK_NAME "Display Daemon (PROS)"
#define DISPLAY_TASK_PRIORITY (TASK_PRIORITY_MIN + 2)
#define DISPLAY_TASK_STACK_DEPTH TASK_STACK_DEPTH_DEFAULT
#define DISPLAY_PERIOD_MS 2
#define DISPLAY_BUFFER_LINES 10
#define DISPLAY_BUFFER_SIZE                                                    \
    (LV_HOR_RES_MAX * DISPLAY_BUFFER_LINES *                                   \
     LV_COLOR_FORMAT_GET_SIZE(LV_COLOR_FORMAT_NATIVE))

static alignas(LV_DRAW_BUF_ALIGN) uint8_t draw_buffers[2][DISPLAY_BUFFER_SIZE];
static mutex_t lvgl_mutex;

void liblvgl_lock(void) { mutex_recursive_take(lvgl_mutex, TIMEOUT_MAX); }

void liblvgl_unlock(void) { mutex_recursive_give(lvgl_mutex); }

static void flush(lv_display_t *display, const lv_area_t *area, uint8_t *pixels)
{
    screen_copy_area(area->x1, area->y1, area->x2, area->y2, (uint32_t *)pixels,
                     lv_area_get_width(area));
    lv_display_flush_ready(display);
}

static void read_touch(lv_indev_t *indev, lv_indev_data_t *data)
{
    (void)indev;
    screen_touch_status_s_t status = screen_touch_status();
    if (status.touch_status == E_TOUCH_ERROR)
    {
        return;
    }
    data->state = status.touch_status == E_TOUCH_RELEASED
                      ? LV_INDEV_STATE_RELEASED
                      : LV_INDEV_STATE_PRESSED;
    data->point.x = status.x;
    data->point.y = status.y;
}

static void display_task(void *parameter)
{
    (void)parameter;
    uint32_t wake_time = millis();
    for (;;)
    {
        liblvgl_lock();
        lv_timer_handler();
        liblvgl_unlock();
        task_delay_until(&wake_time, DISPLAY_PERIOD_MS);
    }
}

void display_initialize(void)
{
    lvgl_mutex = mutex_recursive_create();
    lv_init();
    lv_tick_set_cb(millis);

    lv_display_t *display = lv_display_create(LV_HOR_RES_MAX, LV_VER_RES_MAX);
    lv_display_set_buffers(display, draw_buffers[0], draw_buffers[1],
                           DISPLAY_BUFFER_SIZE, LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_flush_cb(display, flush);

    lv_indev_t *touch = lv_indev_create();
    lv_indev_set_type(touch, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(touch, read_touch);

    task_create(display_task, NULL, DISPLAY_TASK_PRIORITY,
                DISPLAY_TASK_STACK_DEPTH, DISPLAY_TASK_NAME);
}
