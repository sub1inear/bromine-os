/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#ifndef V5_AIVISION_H
#define V5_AIVISION_H

#define AIVISION_STATUS_FLAGS_MASK 0xffu
#define AIVISION_MODE_STATUS_SHIFT 8
#define AIVISION_MODE_FLAGS_SHIFT 8
#define AIVISION_MODE_PARAMETER_SHIFT 16
#define AIVISION_MODE_PARAMETER_MASK (0xffu << AIVISION_MODE_PARAMETER_SHIFT)
#define AIVISION_MODE_FLAGS_SET (1u << 25)
#define AIVISION_MODE_AWB_START (1u << 27)
#define AIVISION_MODE_RESET (1u << 30)
#define AIVISION_AWB_START_PARAMETER 4u
#define AIVISION_FLAG_USB_OVERLAY_DISABLED (1u << 7)
#define AIVISION_FLAGS_DETECTION 0x17u
#define AIVISION_FLAGS_DISABLE 0x07u

#endif
