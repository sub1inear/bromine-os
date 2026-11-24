/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include "common/cobs.h"

#define BITS_PER_BYTE 8
#define FIRST_CODE 1
#define FULL_GROUP_CODE (COBS_MAX_GROUP + 1)

struct cobs_encoder
{
    uint8_t *destination;
    size_t length;
    size_t code_index;
    uint8_t code;
};

static void close_group(struct cobs_encoder *encoder)
{
    encoder->destination[encoder->code_index] = encoder->code;
    encoder->code_index = encoder->length++;
    encoder->code = FIRST_CODE;
}

static void put_byte(struct cobs_encoder *encoder, uint8_t byte)
{
    if (byte == 0)
    {
        close_group(encoder);
        return;
    }
    encoder->destination[encoder->length++] = byte;
    if (++encoder->code == FULL_GROUP_CODE)
    {
        close_group(encoder);
    }
}

size_t cobs_encode(uint8_t *destination, uint32_t prefix, const uint8_t *source,
                   size_t length)
{
    struct cobs_encoder encoder = {
        .destination = destination,
        .length = FIRST_CODE,
        .code_index = 0,
        .code = FIRST_CODE,
    };
    for (size_t i = 0; i < COBS_PREFIX_LENGTH; i++)
    {
        put_byte(&encoder, (uint8_t)(prefix >> (i * BITS_PER_BYTE)));
    }
    for (size_t i = 0; i < length; i++)
    {
        put_byte(&encoder, source[i]);
    }
    encoder.destination[encoder.code_index] = encoder.code;
    return encoder.length;
}
