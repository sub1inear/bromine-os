/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#ifndef SYSTEM_DEV_SER_H
#define SYSTEM_DEV_SER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#pragma GCC visibility push(hidden)

#ifdef __cplusplus
extern "C"
{
#endif

#define SER_USB_CHANNEL 1
#define SER_USB_BUFFER_SIZE 2048

void ser_initialize(void);
void ser_output_flush(void);
void ser_output_drain(void);
void ser_output_wait(void);
void ser_fatal_write(const char *text, size_t length);

void ser_daemon_initialize(void);
bool ser_input_read(uint8_t *byte, uint32_t timeout);

#ifdef __cplusplus
}
#endif

#pragma GCC visibility pop

#endif
