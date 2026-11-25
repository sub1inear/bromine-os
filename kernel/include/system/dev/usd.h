/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#ifndef SYSTEM_DEV_USD_H
#define SYSTEM_DEV_USD_H

#include "v5_api.h"

#pragma GCC visibility push(hidden)

#ifdef __cplusplus
extern "C"
{
#endif

void usd_initialize(void);
int usd_errno(FRESULT result);

#ifdef __cplusplus
}
#endif

#pragma GCC visibility pop

#endif
