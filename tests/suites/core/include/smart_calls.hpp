/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#pragma once

#include "main.h"
#include "pros/apix.h"
#include "pros/serial.h"

#include <cstddef>

struct smart_call
{
    const char *name;
    bool returns_double;
    double (*call)(int port);
};

extern const smart_call smart_calls[];
extern const std::size_t smart_call_count;
