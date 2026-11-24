/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "kapi.h"
#include "pros/version.h"
#include "system/compile_info.h"
#include "system/dev/banner.h"
#include "system/hot.h"
#include "v5_api.h"

#define MS_PER_SECOND 1000
#define BITS_PER_BYTE 8
#define VERSION_BYTE_MASK 0xff
#define VERSION_MAJOR_BYTE 3
#define VERSION_MINOR_BYTE 2
#define VERSION_PATCH_BYTE 1
#define VERSION_BUILD_BYTE 0

#define RED "\x1b[1;31m"
#define BOLD "\x1b[1m"
#define RESET "\x1b[0m"

#define TITLE_0 " ____                      _               ___  ____  "
#define TITLE_1 "| __ ) _ __ ___  _ __ ___ (_)_ __   ___   / _ \\/ ___| "
#define TITLE_2 "|  _ \\| '__/ _ \\| '_ ` _ \\| | '_ \\ / _ \\ | | | \\___ \\ "
#define TITLE_3 "| |_) | | | (_) | | | | | | | | | |  __/ | |_| |___) |"
#define TITLE_4 "|____/|_|  \\___/|_| |_| |_|_|_| |_|\\___|  \\___/|____/ "

#define TILE_EDGE "+-----------------+"
#define TILE_TOP "| 35           OS |"
#define TILE_BLANK "|                 |"
#define TILE_BR_0 "|    ____         |"
#define TILE_BR_1 "|   | __ ) _ __   |"
#define TILE_BR_2 "|   |  _ \\| '__|  |"
#define TILE_BR_3 "|   | |_) | |     |"
#define TILE_BR_4 "|   |____/|_|     |"
#define TILE_NAME "|     Bromine     |"
#define TILE_GAP "     "

#define POWERED_BY "Powered by Bromine OS for VEX V5"
#define COPYRIGHT "Copyright (c) sub1inear"
#define BASED_ON "Based on PROS by Purdue University ACM SIGBots"

static const char small_banner[] =
    "\n\n\n"
    " " RED TITLE_0 RESET "\n"
    " " RED TITLE_1 RESET "\n"
    " " RED TITLE_2 RESET "\n"
    " " RED TITLE_3 RESET "\n"
    " " RED TITLE_4 RESET "\n"
    "\n"
    "          " RED POWERED_BY RESET "\n"
    "    Version:  " BOLD "%29s" RESET "\n"
    "    Uptime:   " BOLD "%23lu.%03lu s" RESET "\n"
    "    Compiled: " BOLD "%29s" RESET "\n"
    "    Directory:" BOLD "%29s" RESET "\n"
    "\n\n";

static const char large_banner[] =
    "\n\n\n"
    " " RED TILE_EDGE RESET "\n"
    " " RED TILE_TOP RESET "\n"
    " " RED TILE_BLANK RESET "\n"
    " " RED TILE_BR_0 RESET TILE_GAP TITLE_0 "\n"
    " " RED TILE_BR_1 RESET TILE_GAP TITLE_1 "\n"
    " " RED TILE_BR_2 RESET TILE_GAP TITLE_2 "\n"
    " " RED TILE_BR_3 RESET TILE_GAP TITLE_3 "\n"
    " " RED TILE_BR_4 RESET TILE_GAP TITLE_4 "\n"
    " " RED TILE_BLANK RESET TILE_GAP RED POWERED_BY RESET "\n"
    " " RED TILE_NAME RESET TILE_GAP COPYRIGHT "\n"
    " " RED TILE_EDGE RESET TILE_GAP BASED_ON "\n"
    "Version:" BOLD "%13s" RESET "     Platform:  " BOLD
    "V%lu.%lu.%lu (b%lu)" RESET "     Uptime:" BOLD "%5lu.%03lu s" RESET "\n"
    "Compiled:   " BOLD "%20s" RESET "     Directory:  " BOLD "%22s" RESET "\n"
    "\n\n";

static bool banner_enabled = true;

void enable_banner(bool enabled) { banner_enabled = enabled; }

static const char *compile_timestamp(void)
{
    return hot_table.compile_timestamp != NULL ? hot_table.compile_timestamp
                                               : _PROS_COMPILE_TIMESTAMP;
}

static const char *compile_directory(void)
{
    return hot_table.compile_directory != NULL ? hot_table.compile_directory
                                               : _PROS_COMPILE_DIRECTORY;
}

static unsigned long version_part(uint32_t version, unsigned int byte)
{
    return (version >> (byte * BITS_PER_BYTE)) & VERSION_BYTE_MASK;
}

void banner_print_small(void)
{
    if (!banner_enabled)
    {
        return;
    }
    uint32_t uptime = millis();
    printf(small_banner, BROMINE_VERSION_STRING,
           (unsigned long)(uptime / MS_PER_SECOND),
           (unsigned long)(uptime % MS_PER_SECOND), compile_timestamp(),
           compile_directory());
}

void banner_print_large(void)
{
    if (!banner_enabled)
    {
        return;
    }
    uint32_t version = vexSystemVersion();
    uint32_t uptime = millis();
    printf(large_banner, BROMINE_VERSION_STRING,
           version_part(version, VERSION_MAJOR_BYTE),
           version_part(version, VERSION_MINOR_BYTE),
           version_part(version, VERSION_PATCH_BYTE),
           version_part(version, VERSION_BUILD_BYTE),
           (unsigned long)(uptime / MS_PER_SECOND),
           (unsigned long)(uptime % MS_PER_SECOND), compile_timestamp(),
           compile_directory());
}
