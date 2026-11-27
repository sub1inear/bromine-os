/*
 * Copyright (c) 2025 vexide
 * SPDX-License-Identifier: MIT
 */

#ifndef SDK_JUMP_H
#define SDK_JUMP_H

#include "v5_api.h"

#define JUMP(offset, fn)                                                       \
    (*__extension__({                                                          \
        typedef __typeof__(fn) jump_fn __attribute__((pcs("aapcs")));          \
        (jump_fn **)(V5_JUMP_TABLE_START + (offset));                          \
    }))

#endif
