/*
 * Copyright (c) 2025 vexide
 * SPDX-License-Identifier: MIT
 */

#include <stdarg.h>

#include "jump.h"

#define HEADER_HEIGHT 32

void vexDisplayScrollRect(int32_t x1, int32_t y1, int32_t x2, int32_t y2,
                          int32_t nLines)
{
    JUMP(0x650, vexDisplayScrollRect)(x1, y1 + HEADER_HEIGHT, x2,
                                      y2 + HEADER_HEIGHT, nLines);
}

void vexDisplayCopyRect(int32_t x1, int32_t y1, int32_t x2, int32_t y2,
                        uint32_t *pSrc, int32_t srcStride)
{
    JUMP(0x654, vexDisplayCopyRect)(x1, y1 + HEADER_HEIGHT, x2,
                                    y2 + HEADER_HEIGHT, pSrc, srcStride);
}

void vexDisplayPixelSet(uint32_t x, uint32_t y)
{
    JUMP(0x658, vexDisplayPixelSet)(x, y + HEADER_HEIGHT);
}

void vexDisplayPixelClear(uint32_t x, uint32_t y)
{
    JUMP(0x65c, vexDisplayPixelClear)(x, y + HEADER_HEIGHT);
}

void vexDisplayLineDraw(int32_t x1, int32_t y1, int32_t x2, int32_t y2)
{
    JUMP(0x660, vexDisplayLineDraw)(x1, y1 + HEADER_HEIGHT, x2,
                                    y2 + HEADER_HEIGHT);
}

void vexDisplayLineClear(int32_t x1, int32_t y1, int32_t x2, int32_t y2)
{
    JUMP(0x664, vexDisplayLineClear)(x1, y1 + HEADER_HEIGHT, x2,
                                     y2 + HEADER_HEIGHT);
}

void vexDisplayRectDraw(int32_t x1, int32_t y1, int32_t x2, int32_t y2)
{
    JUMP(0x668, vexDisplayRectDraw)(x1, y1 + HEADER_HEIGHT, x2,
                                    y2 + HEADER_HEIGHT);
}

void vexDisplayRectClear(int32_t x1, int32_t y1, int32_t x2, int32_t y2)
{
    JUMP(0x66c, vexDisplayRectClear)(x1, y1 + HEADER_HEIGHT, x2,
                                     y2 + HEADER_HEIGHT);
}

void vexDisplayRectFill(int32_t x1, int32_t y1, int32_t x2, int32_t y2)
{
    JUMP(0x670, vexDisplayRectFill)(x1, y1 + HEADER_HEIGHT, x2,
                                    y2 + HEADER_HEIGHT);
}

void vexDisplayCircleDraw(int32_t xc, int32_t yc, int32_t radius)
{
    JUMP(0x674, vexDisplayCircleDraw)(xc, yc + HEADER_HEIGHT, radius);
}

void vexDisplayCircleClear(int32_t xc, int32_t yc, int32_t radius)
{
    JUMP(0x678, vexDisplayCircleClear)(xc, yc + HEADER_HEIGHT, radius);
}

void vexDisplayCircleFill(int32_t xc, int32_t yc, int32_t radius)
{
    JUMP(0x67c, vexDisplayCircleFill)(xc, yc + HEADER_HEIGHT, radius);
}

void vexDisplayVPrintf(int32_t xpos, int32_t ypos, int32_t bOpaque,
                       const char *format, va_list args)
{
    JUMP(0x680, vexDisplayVPrintf)(xpos, ypos + HEADER_HEIGHT, bOpaque, format,
                                   args);
}

void vexDisplayVStringAt(int32_t xpos, int32_t ypos, const char *format,
                         va_list args)
{
    JUMP(0x688, vexDisplayVStringAt)(xpos, ypos + HEADER_HEIGHT, format, args);
}

void vexDisplayVBigStringAt(int32_t xpos, int32_t ypos, const char *format,
                            va_list args)
{
    JUMP(0x690, vexDisplayVBigStringAt)(xpos, ypos + HEADER_HEIGHT, format,
                                        args);
}

void vexDisplayVSmallStringAt(int32_t xpos, int32_t ypos, const char *format,
                              va_list args)
{
    JUMP(0x6b0, vexDisplayVSmallStringAt)(xpos, ypos + HEADER_HEIGHT, format,
                                          args);
}

void vexDisplayClipRegionSet(int32_t x1, int32_t y1, int32_t x2, int32_t y2)
{
    JUMP(0x794, vexDisplayClipRegionSet)(x1, y1 + HEADER_HEIGHT, x2,
                                         y2 + HEADER_HEIGHT);
}

void vexDisplayClipRegionSetWithIndex(int32_t index, int32_t x1, int32_t y1,
                                      int32_t x2, int32_t y2)
{
    JUMP(0x7a8, vexDisplayClipRegionSetWithIndex)(index, x1, y1 + HEADER_HEIGHT,
                                                  x2, y2 + HEADER_HEIGHT);
}

void vexDisplayPrintf(int32_t xpos, int32_t ypos, int32_t bOpaque,
                      const char *format, ...)
{
    va_list args;
    va_start(args, format);
    vexDisplayVPrintf(xpos, ypos, bOpaque, format, args);
    va_end(args);
}

void vexDisplayString(int32_t nLineNumber, const char *format, ...)
{
    va_list args;
    va_start(args, format);
    vexDisplayVString(nLineNumber, format, args);
    va_end(args);
}

void vexDisplayStringAt(int32_t xpos, int32_t ypos, const char *format, ...)
{
    va_list args;
    va_start(args, format);
    vexDisplayVStringAt(xpos, ypos, format, args);
    va_end(args);
}

void vexDisplayBigString(int32_t nLineNumber, const char *format, ...)
{
    va_list args;
    va_start(args, format);
    vexDisplayVBigString(nLineNumber, format, args);
    va_end(args);
}

void vexDisplayBigStringAt(int32_t xpos, int32_t ypos, const char *format, ...)
{
    va_list args;
    va_start(args, format);
    vexDisplayVBigStringAt(xpos, ypos, format, args);
    va_end(args);
}

void vexDisplaySmallStringAt(int32_t xpos, int32_t ypos, const char *format,
                             ...)
{
    va_list args;
    va_start(args, format);
    vexDisplayVSmallStringAt(xpos, ypos, format, args);
    va_end(args);
}

void vexDisplayCenteredString(int32_t nLineNumber, const char *format, ...)
{
    va_list args;
    va_start(args, format);
    vexDisplayVCenteredString(nLineNumber, format, args);
    va_end(args);
}

void vexDisplayBigCenteredString(int32_t nLineNumber, const char *format, ...)
{
    va_list args;
    va_start(args, format);
    vexDisplayVBigCenteredString(nLineNumber, format, args);
    va_end(args);
}
