/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "internal.h"

#define SCREEN_WIDTH 480
#define SCREEN_HEIGHT 272
#define HEADER_HEIGHT 32
#define COLOR_MASK 0xFFFFFFu
#define COLOR_WHITE 0xFFFFFFu
#define TEXT_MAX 256
#define LINE_HEIGHT 20
#define GLYPH_COLUMNS 5
#define GLYPH_ROWS 7
#define FIRST_PRINTABLE ' '
#define SMALL_WIDTH 6
#define SMALL_HEIGHT 13
#define NORMAL_WIDTH 10
#define NORMAL_HEIGHT 20
#define BIG_WIDTH 20
#define BIG_HEIGHT 40
#define PPM_HEADER_MAX 32

struct rectangle
{
    int32_t x1, y1, x2, y2;
};

static uint32_t screen[SCREEN_HEIGHT][SCREEN_WIDTH];
static uint32_t foreground = COLOR_WHITE;
static uint32_t background;
static struct rectangle clip;

static const struct rectangle whole_screen = {0, 0, SCREEN_WIDTH - 1,
                                              SCREEN_HEIGHT - 1};

static void plot(int32_t x, int32_t y, uint32_t color)
{
    if (x >= clip.x1 && x <= clip.x2 && y >= clip.y1 && y <= clip.y2)
    {
        screen[y][x] = color & COLOR_MASK;
    }
}

static void fill(int32_t x1, int32_t y1, int32_t x2, int32_t y2, uint32_t color)
{
    for (int32_t y = y1 < clip.y1 ? clip.y1 : y1; y <= y2 && y <= clip.y2; y++)
    {
        for (int32_t x = x1 < clip.x1 ? clip.x1 : x1; x <= x2 && x <= clip.x2;
             x++)
        {
            plot(x, y, color);
        }
    }
}

static void line(int32_t x1, int32_t y1, int32_t x2, int32_t y2, uint32_t color)
{
    int32_t dx = abs(x2 - x1), dy = -abs(y2 - y1);
    int32_t step_x = x1 < x2 ? 1 : -1, step_y = y1 < y2 ? 1 : -1;
    int32_t error = dx + dy;
    for (;;)
    {
        plot(x1, y1, color);
        if (x1 == x2 && y1 == y2)
        {
            return;
        }
        int32_t doubled = 2 * error;
        if (doubled >= dy)
        {
            error += dy;
            x1 += step_x;
        }
        if (doubled <= dx)
        {
            error += dx;
            y1 += step_y;
        }
    }
}

static void circle(int32_t xc, int32_t yc, int32_t radius, uint32_t color,
                   bool filled)
{
    int32_t outer = radius * radius + radius;
    int32_t inner = radius * radius - radius;
    for (int32_t y = -radius; y <= radius; y++)
    {
        for (int32_t x = -radius; x <= radius; x++)
        {
            int32_t distance = x * x + y * y;
            if (distance <= outer && (filled || distance >= inner))
            {
                plot(xc + x, yc + y, color);
            }
        }
    }
}

static void glyph(int32_t x, int32_t y, char character, int32_t width,
                  int32_t height, bool opaque)
{
    uint32_t bits = (uint32_t)(uint8_t)character * 2654435761u;
    for (int32_t row = 0; row < height; row++)
    {
        for (int32_t column = 0; column < width; column++)
        {
            int32_t cell = row * GLYPH_ROWS / height * GLYPH_COLUMNS +
                           column * GLYPH_COLUMNS / width;
            bool ink = character > FIRST_PRINTABLE && (bits >> (cell % 32) & 1);
            if (ink || opaque)
            {
                plot(x + column, y + row, ink ? foreground : background);
            }
        }
    }
}

static void text(int32_t x, int32_t y, bool opaque, bool centered,
                 int32_t width, int32_t height, const char *format,
                 va_list args)
{
    char buffer[TEXT_MAX];
    emulator_format(buffer, sizeof buffer, format, args);
    if (centered)
    {
        x = (SCREEN_WIDTH - (int32_t)strlen(buffer) * width) / 2;
    }
    for (const char *character = buffer; *character != '\0'; character++)
    {
        glyph(x, y, *character, width, height, opaque);
        x += width;
    }
}

void display_reset(void)
{
    memset(screen, 0, sizeof screen);
    foreground = COLOR_WHITE;
    background = 0;
    clip = whole_screen;
}

EMULATOR_CALL uint32_t display_pixel(uint32_t x, uint32_t y)
{
    y += HEADER_HEIGHT;
    return x < SCREEN_WIDTH && y < SCREEN_HEIGHT ? screen[y][x] : 0;
}

EMULATOR_CALL void display_screenshot(const char *name)
{
    char header[PPM_HEADER_MAX];
    int length = snprintf(header, sizeof header, "P6 %d %d 255\n", SCREEN_WIDTH,
                          SCREEN_HEIGHT);
    int file = host_open(name, true);
    host_write(file, header, (size_t)length);
    for (int y = 0; y < SCREEN_HEIGHT; y++)
    {
        uint8_t row[SCREEN_WIDTH * 3];
        for (int x = 0; x < SCREEN_WIDTH; x++)
        {
            row[x * 3] = (uint8_t)(screen[y][x] >> 16);
            row[x * 3 + 1] = (uint8_t)(screen[y][x] >> 8);
            row[x * 3 + 2] = (uint8_t)screen[y][x];
        }
        host_write(file, row, sizeof row);
    }
}

void vexDisplayForegroundColor(uint32_t color) { foreground = color; }

void vexDisplayBackgroundColor(uint32_t color) { background = color; }

uint32_t vexDisplayForegroundColorGet(void) { return foreground; }

uint32_t vexDisplayBackgroundColorGet(void) { return background; }

void vexDisplayErase(void)
{
    fill(0, HEADER_HEIGHT, SCREEN_WIDTH - 1, SCREEN_HEIGHT - 1, background);
}

void vexDisplayScrollRect(int32_t x1, int32_t y1, int32_t x2, int32_t y2,
                          int32_t lines)
{
    struct rectangle saved = clip;
    x1 = x1 < 0 ? 0 : x1;
    y1 = y1 < 0 ? 0 : y1;
    x2 = x2 >= SCREEN_WIDTH ? SCREEN_WIDTH - 1 : x2;
    y2 = y2 >= SCREEN_HEIGHT ? SCREEN_HEIGHT - 1 : y2;
    int32_t step = lines >= 0 ? 1 : -1;
    int32_t start = lines >= 0 ? y1 : y2;
    for (int32_t y = start; y >= y1 && y <= y2; y += step)
    {
        int32_t source = y + lines;
        for (int32_t x = x1; x <= x2; x++)
        {
            screen[y][x] =
                source >= y1 && source <= y2 ? screen[source][x] : background;
        }
    }
    clip = saved;
}

void vexDisplayScroll(int32_t start_line, int32_t lines)
{
    vexDisplayScrollRect(0, start_line + HEADER_HEIGHT, SCREEN_WIDTH - 1,
                         SCREEN_HEIGHT - 1, lines);
}

void vexDisplayCopyRect(int32_t x1, int32_t y1, int32_t x2, int32_t y2,
                        uint32_t *source, int32_t stride)
{
    for (int32_t y = y1; y <= y2; y++)
    {
        for (int32_t x = x1; x <= x2; x++)
        {
            plot(x, y, source[(y - y1) * stride + x - x1]);
        }
    }
}

void vexDisplayPixelSet(uint32_t x, uint32_t y)
{
    plot((int32_t)x, (int32_t)y, foreground);
}

void vexDisplayPixelClear(uint32_t x, uint32_t y)
{
    plot((int32_t)x, (int32_t)y, background);
}

void vexDisplayLineDraw(int32_t x1, int32_t y1, int32_t x2, int32_t y2)
{
    line(x1, y1, x2, y2, foreground);
}

void vexDisplayLineClear(int32_t x1, int32_t y1, int32_t x2, int32_t y2)
{
    line(x1, y1, x2, y2, background);
}

void vexDisplayRectDraw(int32_t x1, int32_t y1, int32_t x2, int32_t y2)
{
    line(x1, y1, x2, y1, foreground);
    line(x2, y1, x2, y2, foreground);
    line(x2, y2, x1, y2, foreground);
    line(x1, y2, x1, y1, foreground);
}

void vexDisplayRectClear(int32_t x1, int32_t y1, int32_t x2, int32_t y2)
{
    fill(x1, y1, x2, y2, background);
}

void vexDisplayRectFill(int32_t x1, int32_t y1, int32_t x2, int32_t y2)
{
    fill(x1, y1, x2, y2, foreground);
}

void vexDisplayCircleDraw(int32_t xc, int32_t yc, int32_t radius)
{
    circle(xc, yc, radius, foreground, false);
}

void vexDisplayCircleClear(int32_t xc, int32_t yc, int32_t radius)
{
    circle(xc, yc, radius, background, true);
}

void vexDisplayCircleFill(int32_t xc, int32_t yc, int32_t radius)
{
    circle(xc, yc, radius, foreground, true);
}

void vexDisplayVPrintf(int32_t x, int32_t y, int32_t opaque, const char *format,
                       va_list args)
{
    text(x, y, opaque != 0, false, NORMAL_WIDTH, NORMAL_HEIGHT, format, args);
}

void vexDisplayVString(int32_t number, const char *format, va_list args)
{
    text(0, HEADER_HEIGHT + number * LINE_HEIGHT, true, false, NORMAL_WIDTH,
         NORMAL_HEIGHT, format, args);
}

void vexDisplayVStringAt(int32_t x, int32_t y, const char *format, va_list args)
{
    text(x, y, true, false, NORMAL_WIDTH, NORMAL_HEIGHT, format, args);
}

void vexDisplayVBigString(int32_t number, const char *format, va_list args)
{
    text(0, HEADER_HEIGHT + number * LINE_HEIGHT, true, false, BIG_WIDTH,
         BIG_HEIGHT, format, args);
}

void vexDisplayVBigStringAt(int32_t x, int32_t y, const char *format,
                            va_list args)
{
    text(x, y, true, false, BIG_WIDTH, BIG_HEIGHT, format, args);
}

void vexDisplayVSmallStringAt(int32_t x, int32_t y, const char *format,
                              va_list args)
{
    text(x, y, true, false, SMALL_WIDTH, SMALL_HEIGHT, format, args);
}

void vexDisplayVCenteredString(int32_t number, const char *format, va_list args)
{
    text(0, HEADER_HEIGHT + number * LINE_HEIGHT, true, true, NORMAL_WIDTH,
         NORMAL_HEIGHT, format, args);
}

void vexDisplayVBigCenteredString(int32_t number, const char *format,
                                  va_list args)
{
    text(0, HEADER_HEIGHT + number * LINE_HEIGHT, true, true, BIG_WIDTH,
         BIG_HEIGHT, format, args);
}

void vexDisplayClipRegionSet(int32_t x1, int32_t y1, int32_t x2, int32_t y2)
{
    clip.x1 = x1 < 0 ? 0 : x1;
    clip.y1 = y1 < 0 ? 0 : y1;
    clip.x2 = x2 >= SCREEN_WIDTH ? SCREEN_WIDTH - 1 : x2;
    clip.y2 = y2 >= SCREEN_HEIGHT ? SCREEN_HEIGHT - 1 : y2;
}

void vexDisplayClipRegionSetWithIndex(int32_t index, int32_t x1, int32_t y1,
                                      int32_t x2, int32_t y2)
{
    (void)index;
    vexDisplayClipRegionSet(x1, y1, x2, y2);
}
