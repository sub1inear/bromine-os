/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <errno.h>

#include "pros/error.h"
#include "pros/misc.h"
#include "system/dev/usd.h"
#include "v5_api.h"

#define USD_DRIVE 0

int32_t usd_is_installed(void) { return vexFileDriveStatus(USD_DRIVE); }

int32_t usd_list_files(const char *path, char *buffer, int32_t len)
{
    FRESULT result = vexFileDirectoryGet(path, buffer, (uint32_t)len);
    if (result != FR_OK)
    {
        errno = usd_errno(result);
        return PROS_ERR;
    }
    return PROS_SUCCESS;
}
