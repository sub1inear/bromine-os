/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <math.h>
#include <string.h>

#include "devices/smart_port.h"
#include "pros/ai_vision.h"
#include "pros/error.h"
#include "v5_aivision.h"
#include "v5_api.h"

static_assert(sizeof(aivision_object_s_t) == sizeof(V5_DeviceAiVisionObject));

static const aivision_color_s_t color_error = {
    .id = PROS_ERR_BYTE,
    .red = PROS_ERR_BYTE,
    .green = PROS_ERR_BYTE,
    .blue = PROS_ERR_BYTE,
    .hue_range = PROS_ERR_F,
    .saturation_range = PROS_ERR_F,
};

static const aivision_code_s_t code_error = {
    .id = PROS_ERR_BYTE,
    .length = PROS_ERR_BYTE,
    .c1 = PROS_ERR_2_BYTE,
    .c2 = PROS_ERR_2_BYTE,
    .c3 = PROS_ERR_2_BYTE,
    .c4 = PROS_ERR_2_BYTE,
    .c5 = PROS_ERR_2_BYTE,
};

static const aivision_object_s_t object_error = {
    .id = PROS_ERR_BYTE,
    .type = PROS_ERR_BYTE,
};

static V5_DeviceT aivision_claim(uint8_t port)
{
    return smart_port_claim(port - 1, E_DEVICE_AIVISION);
}

static void aivision_release(uint8_t port) { smart_port_release(port - 1); }

static uint32_t aivision_current_mode(V5_DeviceT device)
{
    return vexDeviceAiVisionStatusGet(device) << AIVISION_MODE_STATUS_SHIFT;
}

static uint32_t aivision_tag_family_mode(aivision_tag_family_e_t family)
{
    return ((uint32_t)family << AIVISION_MODE_PARAMETER_SHIFT) |
           AIVISION_MODE_TAG_SET_BIT;
}

static int32_t aivision_set_mode(uint8_t port, uint32_t mode)
{
    V5_DeviceT device = aivision_claim(port);
    if (device == NULL)
    {
        return PROS_ERR;
    }
    vexDeviceAiVisionModeSet(device, mode);
    aivision_release(port);
    return PROS_SUCCESS;
}

static int32_t aivision_update_enabled(uint8_t port, uint8_t bits,
                                       uint8_t bitmask)
{
    V5_DeviceT device = aivision_claim(port);
    if (device == NULL)
    {
        return PROS_ERR;
    }
    vexDeviceAiVisionEnableSet(device, bits, bitmask);
    aivision_release(port);
    return PROS_SUCCESS;
}

int32_t aivision_reset(uint8_t port)
{
    V5_DeviceT device = aivision_claim(port);
    if (device == NULL)
    {
        return PROS_ERR;
    }
    vexDeviceAiVisionReset(device);
    aivision_release(port);
    return PROS_SUCCESS;
}

int32_t aivision_set_enabled_detection_types(uint8_t port, uint8_t bits,
                                             uint8_t bitmask)
{
    return aivision_update_enabled(port, bits, bitmask);
}

int32_t aivision_get_enabled_detection_types(uint8_t port)
{
    V5_DeviceT device = aivision_claim(port);
    if (device == NULL)
    {
        return PROS_ERR;
    }
    int32_t enabled = vexDeviceAiVisionEnableGet(device);
    aivision_release(port);
    return enabled;
}

int32_t aivision_enable_detection_types(uint8_t port, uint8_t types_mask)
{
    return aivision_update_enabled(port, types_mask, types_mask);
}

int32_t aivision_disable_detection_types(uint8_t port, uint8_t types_mask)
{
    return aivision_update_enabled(port, 0, types_mask);
}

int32_t aivision_get_class_name(uint8_t port, int32_t id, uint8_t *class_name)
{
    V5_DeviceT device = aivision_claim(port);
    if (device == NULL)
    {
        return PROS_ERR;
    }
    vexDeviceAiVisionClassNameGet(device, id, class_name);
    aivision_release(port);
    return PROS_SUCCESS;
}

int32_t aivision_set_color(uint8_t port, const aivision_color_s_t *color)
{
    V5_DeviceT device = aivision_claim(port);
    if (device == NULL)
    {
        return PROS_ERR;
    }
    V5_DeviceAiVisionColor descriptor = {
        .id = color->id,
        .red = color->red,
        .grn = color->green,
        .blu = color->blue,
        .hangle = color->hue_range,
        .hdsat = color->saturation_range,
    };
    vexDeviceAiVisionColorSet(device, &descriptor);
    aivision_release(port);
    return PROS_SUCCESS;
}

aivision_color_s_t aivision_get_color(uint8_t port, uint32_t id)
{
    V5_DeviceT device = aivision_claim(port);
    if (device == NULL)
    {
        return color_error;
    }
    V5_DeviceAiVisionColor descriptor = {0};
    vexDeviceAiVisionColorGet(device, id, &descriptor);
    aivision_release(port);
    return (aivision_color_s_t){
        .id = descriptor.id,
        .red = descriptor.red,
        .green = descriptor.grn,
        .blue = descriptor.blu,
        .hue_range = descriptor.hangle,
        .saturation_range = descriptor.hdsat,
    };
}

int32_t aivision_get_object_count(uint8_t port)
{
    V5_DeviceT device = aivision_claim(port);
    if (device == NULL)
    {
        return PROS_ERR;
    }
    int32_t count = vexDeviceAiVisionObjectCountGet(device);
    aivision_release(port);
    return count;
}

double aivision_get_temperature(uint8_t port)
{
    V5_DeviceT device = aivision_claim(port);
    if (device == NULL)
    {
        return PROS_ERR_F;
    }
    double temperature = vexDeviceAiVisionTemperatureGet(device);
    aivision_release(port);
    return temperature;
}

int32_t aivision_set_tag_family(uint8_t port, aivision_tag_family_e_t family)
{
    V5_DeviceT device = aivision_claim(port);
    if (device == NULL)
    {
        return PROS_ERR;
    }
    uint32_t mode =
        aivision_current_mode(device) & ~AIVISION_MODE_PARAMETER_MASK;
    vexDeviceAiVisionModeSet(device, mode | aivision_tag_family_mode(family));
    aivision_release(port);
    return PROS_SUCCESS;
}

int32_t aivision_set_tag_family_override(uint8_t port,
                                         aivision_tag_family_e_t family)
{
    return aivision_set_mode(port, aivision_tag_family_mode(family));
}

int32_t aivision_set_usb_bounding_box_overlay(uint8_t port, bool enabled)
{
    V5_DeviceT device = aivision_claim(port);
    if (device == NULL)
    {
        return PROS_ERR;
    }
    uint32_t flags =
        vexDeviceAiVisionStatusGet(device) & AIVISION_STATUS_FLAGS_MASK;
    if (enabled)
    {
        flags &= ~AIVISION_FLAG_USB_OVERLAY_DISABLED;
    }
    else
    {
        flags |= AIVISION_FLAG_USB_OVERLAY_DISABLED;
    }
    vexDeviceAiVisionModeSet(device, (flags << AIVISION_MODE_FLAGS_SHIFT) |
                                         AIVISION_MODE_FLAGS_SET);
    aivision_release(port);
    return PROS_SUCCESS;
}

int32_t aivision_start_awb(uint8_t port)
{
    return aivision_set_mode(
        port, (AIVISION_AWB_START_PARAMETER << AIVISION_MODE_PARAMETER_SHIFT) |
                  AIVISION_MODE_AWB_START);
}

aivision_object_s_t aivision_get_object(uint8_t port, uint32_t object_index)
{
    V5_DeviceT device = aivision_claim(port);
    if (device == NULL)
    {
        return object_error;
    }
    V5_DeviceAiVisionObject detected = {
        .id = PROS_ERR_BYTE,
        .type = PROS_ERR_BYTE,
    };
    vexDeviceAiVisionObjectGet(device, object_index, &detected);
    aivision_release(port);
    aivision_object_s_t object;
    memcpy(&object, &detected, sizeof(object));
    return object;
}

aivision_code_s_t aivision_get_code(uint8_t port, uint32_t id)
{
    V5_DeviceT device = aivision_claim(port);
    if (device == NULL)
    {
        return code_error;
    }
    V5_DeviceAiVisionCode descriptor = {0};
    vexDeviceAiVisionCodeGet(device, id, &descriptor);
    aivision_release(port);
    return (aivision_code_s_t){
        .id = descriptor.id,
        .length = descriptor.len,
        .c1 = descriptor.c1,
        .c2 = descriptor.c2,
        .c3 = descriptor.c3,
        .c4 = descriptor.c4,
        .c5 = descriptor.c5,
    };
}

int32_t aivision_set_code(uint8_t port, const aivision_code_s_t *code)
{
    V5_DeviceT device = aivision_claim(port);
    if (device == NULL)
    {
        return PROS_ERR;
    }
    V5_DeviceAiVisionCode descriptor = {
        .id = code->id,
        .len = code->length,
        .c1 = code->c1,
        .c2 = code->c2,
        .c3 = code->c3,
        .c4 = code->c4,
        .c5 = code->c5,
    };
    vexDeviceAiVisionCodeSet(device, &descriptor);
    aivision_release(port);
    return PROS_SUCCESS;
}
