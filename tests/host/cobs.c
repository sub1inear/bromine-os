/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common/cobs.h"

#define LENGTH_MAX 2100
#define ROUNDS 200000
#define KINDS 4
#define BYTE_BITS 8

_Noreturn static void fail(const char *what, unsigned round, size_t length)
{
    printf("FAIL %s, round %u, length %zu\n", what, round, length);
    exit(1);
}

static size_t decode(uint8_t *out, const uint8_t *in, size_t length)
{
    size_t written = 0;
    for (size_t i = 0; i < length;)
    {
        uint8_t code = in[i++];
        for (uint8_t j = 1; j < code; j++)
        {
            out[written++] = in[i++];
        }
        if (code <= COBS_MAX_GROUP && i < length)
        {
            out[written++] = 0;
        }
    }
    return written;
}

static uint8_t next_byte(int kind)
{
    int value = rand();
    switch (kind)
    {
    case 0:
        return (uint8_t)value;
    case 1:
        return (uint8_t)(value % BYTE_BITS == 0 ? 0 : value | 1);
    case 2:
        return 0;
    default:
        return (uint8_t)(value | 1);
    }
}

int main(int argc, char **argv)
{
    unsigned seed = argc > 1 ? (unsigned)strtoul(argv[1], NULL, 0) : 1;
    srand(seed);
    for (unsigned round = 0; round < ROUNDS; round++)
    {
        size_t length =
            round <= LENGTH_MAX ? round : (size_t)rand() % LENGTH_MAX;
        int kind = rand() % KINDS;
        uint8_t *source = malloc(length + 1);
        uint8_t *encoded = malloc(COBS_MAX_ENCODED_LENGTH(length));
        uint8_t *decoded = malloc(2 * LENGTH_MAX);
        if (source == NULL || encoded == NULL || decoded == NULL)
        {
            fail("allocation", round, length);
        }
        for (size_t i = 0; i < length; i++)
        {
            source[i] = next_byte(kind);
        }
        uint32_t prefix = (uint32_t)rand() * (uint32_t)(rand() % 2);
        size_t size = cobs_encode(encoded, prefix, source, length);
        if (size > COBS_MAX_ENCODED_LENGTH(length))
        {
            fail("length", round, length);
        }
        if (memchr(encoded, 0, size) != NULL)
        {
            fail("zero in frame", round, length);
        }
        size_t result = decode(decoded, encoded, size);
        if (result != length + COBS_PREFIX_LENGTH ||
            memcmp(decoded, &prefix, COBS_PREFIX_LENGTH) != 0 ||
            memcmp(decoded + COBS_PREFIX_LENGTH, source, length) != 0)
        {
            fail("round trip", round, length);
        }
        free(source);
        free(encoded);
        free(decoded);
    }
    printf("cobs: %d rounds passed, seed %u\n", ROUNDS, seed);
    return 0;
}
