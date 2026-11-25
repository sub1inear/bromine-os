/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#define _GNU_SOURCE

#include <errno.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "devices/screen.h"
#include "kapi.h"
#include "pros/screen.h"
#include "rtos/scheduler.h"
#include "v5_api.h"

#define TOUCH_TASK_NAME "PROS Graphics Touch Handler"
#define TOUCH_TASK_PRIORITY (TASK_PRIORITY_MIN + 2)
#define TOUCH_TASK_STACK_DEPTH TASK_STACK_DEPTH_DEFAULT
#define TOUCH_POLL_DELAY_MS 10
#define TOUCH_EVENT_COUNT E_TOUCH_ERROR
#define TEXT_FORMAT_COUNT (E_TEXT_LARGE_CENTER + 1)

typedef void (*line_writer_t)(int32_t line, const char *format, ...);
typedef void (*point_writer_t)(int32_t x, int32_t y, const char *format, ...);

struct touch_callback
{
    touch_event_cb_fn_t function;
    struct touch_callback *next;
};

static const line_writer_t line_writers[TEXT_FORMAT_COUNT] = {
    [E_TEXT_SMALL] = vexDisplayString,
    [E_TEXT_MEDIUM] = vexDisplayString,
    [E_TEXT_LARGE] = vexDisplayBigString,
    [E_TEXT_MEDIUM_CENTER] = vexDisplayCenteredString,
    [E_TEXT_LARGE_CENTER] = vexDisplayBigCenteredString,
};

static const point_writer_t point_writers[TEXT_FORMAT_COUNT] = {
    [E_TEXT_SMALL] = vexDisplaySmallStringAt,
    [E_TEXT_MEDIUM] = vexDisplayStringAt,
    [E_TEXT_LARGE] = vexDisplayBigStringAt,
    [E_TEXT_MEDIUM_CENTER] = vexDisplayStringAt,
    [E_TEXT_LARGE_CENTER] = vexDisplayBigStringAt,
};

static const screen_touch_status_s_t touch_error = {
    .touch_status = E_TOUCH_ERROR,
    .x = -1,
    .y = -1,
    .press_count = -1,
    .release_count = -1,
};

static static_sem_s_t screen_mutex_buffer;
static mutex_t screen_mutex;

static struct touch_callback *touch_callbacks[TOUCH_EVENT_COUNT];

static task_stack_t touch_task_stack[TOUCH_TASK_STACK_DEPTH];
static static_task_s_t touch_task_buffer;

static bool screen_lock(void)
{
    if (scheduler_is_running() && !mutex_take(screen_mutex, TIMEOUT_MAX))
    {
        errno = EACCES;
        return false;
    }
    return true;
}

static uint32_t screen_unlock(void)
{
    if (scheduler_is_running())
    {
        mutex_give(screen_mutex);
    }
    return PROS_SUCCESS;
}

uint32_t screen_set_pen(uint32_t color)
{
    if (!screen_lock())
    {
        return PROS_ERR;
    }
    vexDisplayForegroundColor(color);
    return screen_unlock();
}

uint32_t screen_set_eraser(uint32_t color)
{
    if (!screen_lock())
    {
        return PROS_ERR;
    }
    vexDisplayBackgroundColor(color);
    return screen_unlock();
}

uint32_t screen_get_pen(void)
{
    if (!screen_lock())
    {
        return PROS_ERR;
    }
    uint32_t color = vexDisplayForegroundColorGet();
    screen_unlock();
    return color;
}

uint32_t screen_get_eraser(void)
{
    if (!screen_lock())
    {
        return PROS_ERR;
    }
    uint32_t color = vexDisplayBackgroundColorGet();
    screen_unlock();
    return color;
}

uint32_t screen_erase(void)
{
    if (!screen_lock())
    {
        return PROS_ERR;
    }
    vexDisplayErase();
    return screen_unlock();
}

uint32_t screen_scroll(int16_t start_line, int16_t lines)
{
    if (!screen_lock())
    {
        return PROS_ERR;
    }
    vexDisplayScroll(start_line, lines);
    return screen_unlock();
}

uint32_t screen_scroll_area(int16_t x0, int16_t y0, int16_t x1, int16_t y1,
                            int16_t lines)
{
    if (!screen_lock())
    {
        return PROS_ERR;
    }
    vexDisplayScrollRect(x0, y0, x1, y1, lines);
    return screen_unlock();
}

uint32_t screen_copy_area(int16_t x0, int16_t y0, int16_t x1, int16_t y1,
                          uint32_t *buf, int32_t stride)
{
    if (!screen_lock())
    {
        return PROS_ERR;
    }
    vexDisplayCopyRect(x0, y0, x1, y1, buf, stride);
    return screen_unlock();
}

uint32_t screen_draw_pixel(int16_t x, int16_t y)
{
    if (!screen_lock())
    {
        return PROS_ERR;
    }
    vexDisplayPixelSet(x, y);
    return screen_unlock();
}

uint32_t screen_erase_pixel(int16_t x, int16_t y)
{
    if (!screen_lock())
    {
        return PROS_ERR;
    }
    vexDisplayPixelClear(x, y);
    return screen_unlock();
}

uint32_t screen_draw_line(int16_t x0, int16_t y0, int16_t x1, int16_t y1)
{
    if (!screen_lock())
    {
        return PROS_ERR;
    }
    vexDisplayLineDraw(x0, y0, x1, y1);
    return screen_unlock();
}

uint32_t screen_erase_line(int16_t x0, int16_t y0, int16_t x1, int16_t y1)
{
    if (!screen_lock())
    {
        return PROS_ERR;
    }
    vexDisplayLineClear(x0, y0, x1, y1);
    return screen_unlock();
}

uint32_t screen_draw_rect(int16_t x0, int16_t y0, int16_t x1, int16_t y1)
{
    if (!screen_lock())
    {
        return PROS_ERR;
    }
    vexDisplayRectDraw(x0, y0, x1, y1);
    return screen_unlock();
}

uint32_t screen_erase_rect(int16_t x0, int16_t y0, int16_t x1, int16_t y1)
{
    if (!screen_lock())
    {
        return PROS_ERR;
    }
    vexDisplayRectClear(x0, y0, x1, y1);
    return screen_unlock();
}

uint32_t screen_fill_rect(int16_t x0, int16_t y0, int16_t x1, int16_t y1)
{
    if (!screen_lock())
    {
        return PROS_ERR;
    }
    vexDisplayRectFill(x0, y0, x1, y1);
    return screen_unlock();
}

uint32_t screen_draw_circle(int16_t x, int16_t y, int16_t radius)
{
    if (!screen_lock())
    {
        return PROS_ERR;
    }
    vexDisplayCircleDraw(x, y, radius);
    return screen_unlock();
}

uint32_t screen_erase_circle(int16_t x, int16_t y, int16_t radius)
{
    if (!screen_lock())
    {
        return PROS_ERR;
    }
    vexDisplayCircleClear(x, y, radius);
    return screen_unlock();
}

uint32_t screen_fill_circle(int16_t x, int16_t y, int16_t radius)
{
    if (!screen_lock())
    {
        return PROS_ERR;
    }
    vexDisplayCircleFill(x, y, radius);
    return screen_unlock();
}

static line_writer_t select_line_writer(text_format_e_t format)
{
    return (unsigned)format < TEXT_FORMAT_COUNT ? line_writers[format]
                                                : vexDisplayString;
}

static point_writer_t select_point_writer(text_format_e_t format)
{
    return (unsigned)format < TEXT_FORMAT_COUNT ? point_writers[format]
                                                : vexDisplayStringAt;
}

uint32_t screen_print(text_format_e_t txt_fmt, const int16_t line,
                      const char *text, ...)
{
    va_list args;
    va_start(args, text);
    uint32_t result = screen_vprintf(txt_fmt, line, text, args);
    va_end(args);
    return result;
}

uint32_t screen_print_at(text_format_e_t txt_fmt, const int16_t x,
                         const int16_t y, const char *text, ...)
{
    va_list args;
    va_start(args, text);
    uint32_t result = screen_vprintf_at(txt_fmt, x, y, text, args);
    va_end(args);
    return result;
}

uint32_t screen_vprintf(text_format_e_t txt_fmt, const int16_t line,
                        const char *text, va_list args)
{
    char *formatted;
    if (vasprintf(&formatted, text, args) < 0)
    {
        return PROS_ERR;
    }
    uint32_t result = PROS_ERR;
    if (screen_lock())
    {
        select_line_writer(txt_fmt)(line, "%s", formatted);
        result = screen_unlock();
    }
    free(formatted);
    return result;
}

uint32_t screen_vprintf_at(text_format_e_t txt_fmt, const int16_t x,
                           const int16_t y, const char *text, va_list args)
{
    char *formatted;
    if (vasprintf(&formatted, text, args) < 0)
    {
        return PROS_ERR;
    }
    uint32_t result = PROS_ERR;
    if (screen_lock())
    {
        select_point_writer(txt_fmt)(x, y, "%s", formatted);
        result = screen_unlock();
    }
    free(formatted);
    return result;
}

static bool touch_read(V5_TouchStatus *status)
{
    if (!screen_lock())
    {
        return false;
    }
    vexTouchDataGet(status);
    screen_unlock();
    return true;
}

screen_touch_status_s_t screen_touch_status(void)
{
    V5_TouchStatus status;
    if (!touch_read(&status))
    {
        return touch_error;
    }
    return (screen_touch_status_s_t){
        .touch_status = (last_touch_e_t)status.lastEvent,
        .x = status.lastXpos,
        .y = status.lastYpos,
        .press_count = status.pressCount,
        .release_count = status.releaseCount,
    };
}

uint32_t screen_touch_callback(touch_event_cb_fn_t cb,
                               last_touch_e_t event_type)
{
    if (cb == NULL || (unsigned)event_type >= TOUCH_EVENT_COUNT)
    {
        errno = EINVAL;
        return PROS_ERR;
    }
    struct touch_callback *callback = malloc(sizeof(*callback));
    if (callback == NULL)
    {
        errno = ENOMEM;
        return PROS_ERR;
    }
    callback->function = cb;
    if (!screen_lock())
    {
        free(callback);
        return PROS_ERR;
    }
    callback->next = touch_callbacks[event_type];
    __atomic_store_n(&touch_callbacks[event_type], callback, __ATOMIC_RELEASE);
    return screen_unlock();
}

static void touch_callbacks_run(V5_TouchEvent event)
{
    if ((unsigned)event >= TOUCH_EVENT_COUNT)
    {
        return;
    }
    for (struct touch_callback *callback =
             __atomic_load_n(&touch_callbacks[event], __ATOMIC_ACQUIRE);
         callback != NULL; callback = callback->next)
    {
        callback->function();
    }
}

static bool touch_changed(const V5_TouchStatus *current,
                          const V5_TouchStatus *last)
{
    return current->lastEvent != last->lastEvent ||
           current->lastXpos != last->lastXpos ||
           current->lastYpos != last->lastYpos;
}

static void touch_task(void *parameter)
{
    (void)parameter;
    V5_TouchStatus last = {0};
    for (;;)
    {
        V5_TouchStatus current;
        if (touch_read(&current) && touch_changed(&current, &last))
        {
            touch_callbacks_run(current.lastEvent);
            last = current;
        }
        task_delay(TOUCH_POLL_DELAY_MS);
    }
}

__attribute__((weak)) void display_initialize(void) {}

void screen_initialize(void)
{
    screen_mutex = mutex_create_static(&screen_mutex_buffer);
    task_create_static(touch_task, NULL, TOUCH_TASK_PRIORITY,
                       TOUCH_TASK_STACK_DEPTH, TOUCH_TASK_NAME,
                       touch_task_stack, &touch_task_buffer);
}
