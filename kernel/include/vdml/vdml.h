/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#ifndef VDML_VDML_H
#define VDML_VDML_H

#ifdef __cplusplus
extern "C"
{
#endif

void port_mutex_take_all(void);
void port_mutex_give_all(void);
void vdml_background_processing(void);

#ifdef __cplusplus
}
#endif

#endif
