/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#ifndef SYSTEM_DEV_SER_H
#define SYSTEM_DEV_SER_H

#ifdef __cplusplus
extern "C"
{
#endif

#define SER_USB_CHANNEL 1
#define SER_USB_BUFFER_SIZE 2048

void ser_output_flush(void);

#ifdef __cplusplus
}
#endif

#endif
