/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#ifndef PORT_SECTIONS_H
#define PORT_SECTIONS_H

#include <stddef.h>
#include <stdint.h>
#include <string.h>

extern uint8_t __sbss_start[], __sbss_end[];
extern uint8_t __bss_start[], __bss_end[];

static inline void sections_clear_bss(void)
{
    memset(__sbss_start, 0, (size_t)(__sbss_end - __sbss_start));
    memset(__bss_start, 0, (size_t)(__bss_end - __bss_start));
}

#endif
