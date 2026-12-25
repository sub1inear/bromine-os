/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#pragma once

#include "probe.hpp"

#define FRAME_WIDTH 480
#define FRAME_HEIGHT 240
#define HASH_START 2166136261u
#define HASH_PRIME 16777619u

inline std::uint32_t frame(const char *name, std::uint32_t margin = 0)
{
    std::uint32_t hash = HASH_START;
    std::uint32_t lit = 0;
    std::uint32_t corner = emulator()->pixel(0, 0);
    for (std::uint32_t y = margin; y < FRAME_HEIGHT - margin; y++)
    {
        for (std::uint32_t x = margin; x < FRAME_WIDTH - margin; x++)
        {
            std::uint32_t color = emulator()->pixel(x, y);
            hash = (hash ^ color) * HASH_PRIME;
            lit += color != corner;
        }
    }
    char full[FULL_NAME_LENGTH];
    std::snprintf(full, sizeof full, "frame.%s", name);
    report::data(full, "hash %08lx, %lu pixels differ from the corner %06lx",
                 (unsigned long)hash, (unsigned long)lit,
                 (unsigned long)corner);
    std::snprintf(full, sizeof full, "%s.ppm", name);
    emulator()->screenshot(full);
    return hash;
}
