/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <unwind.h>

#include "system/port.h"

struct exidx_entry
{
    uint32_t function_offset;
    uint32_t content;
};

extern const struct exidx_entry __exidx_start[], __exidx_end[];
extern const uint8_t start_of_hot_mem[], end_of_hot_mem[];

static const struct exidx_entry *hot_exidx_start;
static const struct exidx_entry *hot_exidx_end;

void unwind_register_hot_exidx(const void *start, const void *end)
{
    hot_exidx_start = start;
    hot_exidx_end = end;
}

static bool in_hot_image(_Unwind_Ptr pc)
{
    return pc >= (_Unwind_Ptr)start_of_hot_mem &&
           pc < (_Unwind_Ptr)end_of_hot_mem;
}

_Unwind_Ptr __gnu_Unwind_Find_exidx(_Unwind_Ptr pc, int *count)
{
    if (hot_exidx_start != NULL && in_hot_image(pc))
    {
        *count = (int)(hot_exidx_end - hot_exidx_start);
        return (_Unwind_Ptr)hot_exidx_start;
    }
    *count = (int)(__exidx_end - __exidx_start);
    return (_Unwind_Ptr)__exidx_start;
}
