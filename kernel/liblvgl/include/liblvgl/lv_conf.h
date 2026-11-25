/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#ifndef LV_CONF_H
#define LV_CONF_H

#define LV_HOR_RES_MAX (480)
#define LV_VER_RES_MAX (240)

#define LV_COLOR_DEPTH 32
#define LV_MEM_SIZE (10U * 1024U * 1024U)

#define LV_USE_LOG 1
#define LV_LOG_PRINTF 1

#define LV_FONT_MONTSERRAT_10 1
#define LV_FONT_MONTSERRAT_12 1
#define LV_FONT_MONTSERRAT_16 1
#define LV_FONT_MONTSERRAT_18 1
#define LV_FONT_MONTSERRAT_20 1
#define LV_FONT_MONTSERRAT_24 1
#define LV_FONT_MONTSERRAT_30 1
#define LV_FONT_MONTSERRAT_36 1
#define LV_FONT_MONTSERRAT_40 1
#define LV_FONT_MONTSERRAT_42 1
#define LV_FONT_MONTSERRAT_48 1
#define LV_FONT_UNSCII_8 1
#define LV_FONT_UNSCII_16 1
#define LV_USE_FONT_COMPRESSED 1

#define USE_PROS_FONT_DEJAVU_MONO_10 1
#define USE_PROS_FONT_DEJAVU_MONO_18 1
#define USE_PROS_FONT_DEJAVU_MONO_30 0
#define USE_PROS_FONT_DEJAVU_MONO_40 0

#if USE_PROS_FONT_DEJAVU_MONO_10
#define PROS_FONT_DECLARE_DEJAVU_MONO_10                                       \
    LV_FONT_DECLARE(pros_font_dejavu_mono_10)
#else
#define PROS_FONT_DECLARE_DEJAVU_MONO_10
#endif
#if USE_PROS_FONT_DEJAVU_MONO_18
#define PROS_FONT_DECLARE_DEJAVU_MONO_18                                       \
    LV_FONT_DECLARE(pros_font_dejavu_mono_18)
#else
#define PROS_FONT_DECLARE_DEJAVU_MONO_18
#endif
#if USE_PROS_FONT_DEJAVU_MONO_30
#define PROS_FONT_DECLARE_DEJAVU_MONO_30                                       \
    LV_FONT_DECLARE(pros_font_dejavu_mono_30)
#else
#define PROS_FONT_DECLARE_DEJAVU_MONO_30
#endif
#if USE_PROS_FONT_DEJAVU_MONO_40
#define PROS_FONT_DECLARE_DEJAVU_MONO_40                                       \
    LV_FONT_DECLARE(pros_font_dejavu_mono_40)
#else
#define PROS_FONT_DECLARE_DEJAVU_MONO_40
#endif

#define LV_FONT_CUSTOM_DECLARE                                                 \
    PROS_FONT_DECLARE_DEJAVU_MONO_10                                           \
    PROS_FONT_DECLARE_DEJAVU_MONO_18                                           \
    PROS_FONT_DECLARE_DEJAVU_MONO_30                                           \
    PROS_FONT_DECLARE_DEJAVU_MONO_40

#define LV_TXT_BREAK_CHARS " ,.;:-_"
#define LV_LABEL_LONG_TXT_HINT 0
#define LV_LED_BRIGHT_MIN 120

#define LV_USE_FS_STDIO 1
#define LV_FS_STDIO_LETTER 'S'
#define LV_FS_STDIO_PATH "/usd/"

#define LV_USE_LODEPNG 1
#define LV_USE_TJPGD 1
#define LV_USE_GIF 1

#define LV_THEME_DEFAULT_DARK 1

#define LV_USE_PRIVATE_API 1

#endif
