/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#ifndef COMMON_COBS_H
#define COMMON_COBS_H

#include <stddef.h>
#include <stdint.h>

#pragma GCC visibility push(hidden)

#ifdef __cplusplus
extern "C"
{
#endif

#define COBS_PREFIX_LENGTH 4
#define COBS_MAX_GROUP 254
#define COBS_MAX_ENCODED_LENGTH(length)                                        \
    ((length) + COBS_PREFIX_LENGTH + 1 +                                       \
     ((length) + COBS_PREFIX_LENGTH) / COBS_MAX_GROUP)

size_t cobs_encode(uint8_t *destination, uint32_t prefix, const uint8_t *source,
                   size_t length);

#ifdef __cplusplus
}
#endif

#pragma GCC visibility pop

#endif
