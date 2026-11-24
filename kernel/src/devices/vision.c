/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <errno.h>
#include <stdio.h>

#include "devices/port.h"
#include "devices/smart_port.h"
#include "pros/colors.h"
#include "pros/error.h"
#include "pros/vision.h"
#include "v5_api.h"

#define VISION_SIGNATURE_MIN 1
#define VISION_SIGNATURE_MAX 7
#define VISION_SIGNATURE_ANY UINT32_MAX
#define VISION_COLOR_CODE_SHIFT 3
#define VISION_COLOR_CODE_SIGNATURES 5
#define VISION_EXPOSURE_SCALE 255
#define VISION_EXPOSURE_ROUNDING 50
#define VISION_BRIGHTNESS_SCALE 100
#define VISION_BRIGHTNESS_ROUNDING 50
#define VISION_RGB_BRIGHTNESS 255

static vision_zero_e_t zero_points[SMART_PORT_COUNT];

static V5_DeviceT vision_claim(uint8_t port)
{
    return smart_port_claim(port - 1, E_DEVICE_VISION);
}

static void vision_release(uint8_t port) { smart_port_release(port - 1); }

static bool is_signature_id(uint32_t id)
{
    return id >= VISION_SIGNATURE_MIN && id <= VISION_SIGNATURE_MAX;
}

static V5_DeviceVisionRgb vision_rgb(int32_t rgb)
{
    return (V5_DeviceVisionRgb){
        .red = COLOR2R(rgb),
        .green = COLOR2G(rgb),
        .blue = COLOR2B(rgb),
        .brightness = VISION_RGB_BRIGHTNESS,
    };
}

static void vision_transform(uint8_t index, vision_object_s_t *object)
{
    if (zero_points[index] == E_VISION_ZERO_CENTER)
    {
        object->left_coord -= VISION_FOV_WIDTH / 2;
        object->top_coord = VISION_FOV_HEIGHT / 2 - object->top_coord;
        object->y_middle_coord = object->top_coord - object->height / 2;
    }
    else
    {
        object->y_middle_coord = object->top_coord + object->height / 2;
    }
    object->x_middle_coord = object->left_coord + object->width / 2;
}

static int32_t vision_collect(uint8_t port, uint32_t size_id,
                              uint32_t signature, uint32_t capacity,
                              vision_object_s_t *objects)
{
    for (uint32_t i = 0; i < capacity; i++)
    {
        objects[i].signature = VISION_OBJECT_ERR_SIG;
    }
    V5_DeviceT device = vision_claim(port);
    if (device == NULL)
    {
        return PROS_ERR;
    }
    int32_t available = vexDeviceVisionObjectCountGet(device);
    uint32_t total = available > 0 ? (uint32_t)available : 0;
    if (total <= size_id)
    {
        vision_release(port);
        errno = EDOM;
        return PROS_ERR;
    }

    uint32_t copied = 0;
    uint32_t skipped = 0;
    bool failed = false;
    for (uint32_t i = 0; i < total && copied < capacity; i++)
    {
        vision_object_s_t object;
        if (!vexDeviceVisionObjectGet(device, i,
                                      (V5_DeviceVisionObject *)&object))
        {
            errno = EAGAIN;
            failed = true;
            break;
        }
        if (signature != VISION_SIGNATURE_ANY && object.signature != signature)
        {
            continue;
        }
        if (skipped < size_id)
        {
            skipped++;
            continue;
        }
        vision_transform(port - 1, &object);
        objects[copied++] = object;
    }
    vision_release(port);

    if (!failed && signature != VISION_SIGNATURE_ANY && copied < capacity)
    {
        errno = EDOM;
    }
    return copied;
}

static vision_object_s_t vision_get(uint8_t port, uint32_t size_id,
                                    uint32_t signature)
{
    vision_object_s_t object = {0};
    vision_collect(port, size_id, signature, 1, &object);
    return object;
}

static vision_signature_s_t
vision_signature_from_sdk(const V5_DeviceVisionSignature *signature)
{
    return (vision_signature_s_t){
        .id = signature->id,
        ._pad = {signature->flags, signature->pad[0], signature->pad[1]},
        .range = signature->range,
        .u_min = signature->uMin,
        .u_max = signature->uMax,
        .u_mean = signature->uMean,
        .v_min = signature->vMin,
        .v_max = signature->vMax,
        .v_mean = signature->vMean,
        .rgb = signature->mRgb,
        .type = signature->mType,
    };
}

static V5_DeviceVisionSignature
vision_signature_to_sdk(const vision_signature_s_t *signature)
{
    return (V5_DeviceVisionSignature){
        .id = signature->id,
        .flags = signature->_pad[0],
        .pad = {signature->_pad[1], signature->_pad[2]},
        .range = signature->range,
        .uMin = signature->u_min,
        .uMax = signature->u_max,
        .uMean = signature->u_mean,
        .vMin = signature->v_min,
        .vMax = signature->v_max,
        .vMean = signature->v_mean,
        .mRgb = signature->rgb,
        .mType = signature->type,
    };
}

int32_t vision_get_object_count(uint8_t port)
{
    V5_DeviceT device = vision_claim(port);
    if (device == NULL)
    {
        return PROS_ERR;
    }
    int32_t count = vexDeviceVisionObjectCountGet(device);
    vision_release(port);
    return count;
}

vision_object_s_t vision_get_by_size(uint8_t port, const uint32_t size_id)
{
    return vision_get(port, size_id, VISION_SIGNATURE_ANY);
}

vision_object_s_t vision_get_by_sig(uint8_t port, const uint32_t size_id,
                                    const uint32_t sig_id)
{
    if (!is_signature_id(sig_id))
    {
        errno = EINVAL;
        return (vision_object_s_t){.signature = VISION_OBJECT_ERR_SIG};
    }
    return vision_get(port, size_id, sig_id);
}

vision_object_s_t vision_get_by_code(uint8_t port, const uint32_t size_id,
                                     const vision_color_code_t color_code)
{
    return vision_get(port, size_id, color_code);
}

int32_t vision_read_by_size(uint8_t port, const uint32_t size_id,
                            const uint32_t object_count,
                            vision_object_s_t *const object_arr)
{
    return vision_collect(port, size_id, VISION_SIGNATURE_ANY, object_count,
                          object_arr);
}

int32_t vision_read_by_sig(uint8_t port, const uint32_t size_id,
                           const uint32_t sig_id, const uint32_t object_count,
                           vision_object_s_t *const object_arr)
{
    if (!is_signature_id(sig_id))
    {
        for (uint32_t i = 0; i < object_count; i++)
        {
            object_arr[i].signature = VISION_OBJECT_ERR_SIG;
        }
        errno = EINVAL;
        return PROS_ERR;
    }
    return vision_collect(port, size_id, sig_id, object_count, object_arr);
}

int32_t vision_read_by_code(uint8_t port, const uint32_t size_id,
                            const vision_color_code_t color_code,
                            const uint32_t object_count,
                            vision_object_s_t *const object_arr)
{
    return vision_collect(port, size_id, color_code, object_count, object_arr);
}

vision_signature_s_t vision_get_signature(uint8_t port,
                                          const uint8_t signature_id)
{
    vision_signature_s_t error = {.id = VISION_OBJECT_ERR_SIG};
    if (!is_signature_id(signature_id))
    {
        errno = EINVAL;
        return error;
    }
    V5_DeviceT device = vision_claim(port);
    if (device == NULL)
    {
        return error;
    }
    V5_DeviceVisionSignature signature = {0};
    bool read = vexDeviceVisionSignatureGet(device, signature_id, &signature);
    vision_release(port);
    if (!read || signature.flags == 0)
    {
        errno = EAGAIN;
        return error;
    }
    return vision_signature_from_sdk(&signature);
}

int32_t vision_set_signature(uint8_t port, const uint8_t signature_id,
                             vision_signature_s_t *const signature_ptr)
{
    if (!is_signature_id(signature_id))
    {
        errno = EINVAL;
        return PROS_ERR;
    }
    signature_ptr->id = signature_id;
    V5_DeviceT device = vision_claim(port);
    if (device == NULL)
    {
        return PROS_ERR;
    }
    V5_DeviceVisionSignature signature = vision_signature_to_sdk(signature_ptr);
    vexDeviceVisionSignatureSet(device, &signature);
    vision_release(port);
    return PROS_SUCCESS;
}

vision_signature_s_t vision_signature_from_utility(
    const int32_t id, const int32_t u_min, const int32_t u_max,
    const int32_t u_mean, const int32_t v_min, const int32_t v_max,
    const int32_t v_mean, const float range, const int32_t type)
{
    return (vision_signature_s_t){
        .id = id,
        .range = range,
        .u_min = u_min,
        .u_max = u_max,
        .u_mean = u_mean,
        .v_min = v_min,
        .v_max = v_max,
        .v_mean = v_mean,
        .type = type,
    };
}

static void vision_mark_color_code(uint8_t port, uint8_t signature_id)
{
    vision_signature_s_t signature = vision_get_signature(port, signature_id);
    if (signature.id == VISION_OBJECT_ERR_SIG ||
        signature.type == E_VISION_OBJECT_COLOR_CODE)
    {
        return;
    }
    signature.type = E_VISION_OBJECT_COLOR_CODE;
    vision_set_signature(port, signature_id, &signature);
}

vision_color_code_t
vision_create_color_code(uint8_t port, const uint32_t sig_id1,
                         const uint32_t sig_id2, const uint32_t sig_id3,
                         const uint32_t sig_id4, const uint32_t sig_id5)
{
    const uint32_t ids[VISION_COLOR_CODE_SIGNATURES] = {
        sig_id1, sig_id2, sig_id3, sig_id4, sig_id5,
    };
    if (!is_signature_id(sig_id1) || !is_signature_id(sig_id2))
    {
        errno = EINVAL;
        return VISION_OBJECT_ERR_SIG;
    }
    for (uint32_t i = 0; i < VISION_COLOR_CODE_SIGNATURES; i++)
    {
        if (ids[i] > VISION_SIGNATURE_MAX)
        {
            errno = EINVAL;
            return VISION_OBJECT_ERR_SIG;
        }
    }

    vision_color_code_t code = 0;
    for (uint32_t i = 0; i < VISION_COLOR_CODE_SIGNATURES && ids[i] != 0; i++)
    {
        code = (code << VISION_COLOR_CODE_SHIFT) | ids[i];
        vision_mark_color_code(port, ids[i]);
    }
    return code;
}

int32_t vision_set_led(uint8_t port, const int32_t rgb)
{
    V5_DeviceT device = vision_claim(port);
    if (device == NULL)
    {
        return PROS_ERR;
    }
    vexDeviceVisionLedModeSet(device, kVisionLedModeManual);
    vexDeviceVisionLedColorSet(device, vision_rgb(rgb));
    vision_release(port);
    return PROS_SUCCESS;
}

int32_t vision_clear_led(uint8_t port)
{
    V5_DeviceT device = vision_claim(port);
    if (device == NULL)
    {
        return PROS_ERR;
    }
    vexDeviceVisionLedModeSet(device, kVisionLedModeAuto);
    vision_release(port);
    return PROS_SUCCESS;
}

int32_t vision_set_exposure(uint8_t port, const uint8_t exposure)
{
    V5_DeviceT device = vision_claim(port);
    if (device == NULL)
    {
        return PROS_ERR;
    }
    vexDeviceVisionBrightnessSet(device, (exposure * VISION_BRIGHTNESS_SCALE +
                                          VISION_EXPOSURE_ROUNDING) /
                                             VISION_EXPOSURE_SCALE);
    vision_release(port);
    return PROS_SUCCESS;
}

int32_t vision_get_exposure(uint8_t port)
{
    V5_DeviceT device = vision_claim(port);
    if (device == NULL)
    {
        return PROS_ERR;
    }
    int32_t brightness = vexDeviceVisionBrightnessGet(device);
    vision_release(port);
    return (brightness * VISION_EXPOSURE_SCALE + VISION_BRIGHTNESS_ROUNDING) /
           VISION_BRIGHTNESS_SCALE;
}

int32_t vision_set_auto_white_balance(uint8_t port, const uint8_t enable)
{
    if (enable > 1)
    {
        errno = EINVAL;
        return PROS_ERR;
    }
    V5_DeviceT device = vision_claim(port);
    if (device == NULL)
    {
        return PROS_ERR;
    }
    vexDeviceVisionWhiteBalanceModeSet(device, enable ? kVisionWBManual
                                                      : kVisionWBStart);
    vision_release(port);
    return PROS_SUCCESS;
}

int32_t vision_set_white_balance(uint8_t port, const int32_t rgb)
{
    V5_DeviceT device = vision_claim(port);
    if (device == NULL)
    {
        return PROS_ERR;
    }
    vexDeviceVisionWhiteBalanceModeSet(device, kVisionWBManual);
    vexDeviceVisionWhiteBalanceSet(device, vision_rgb(rgb));
    vision_release(port);
    return PROS_SUCCESS;
}

int32_t vision_get_white_balance(uint8_t port)
{
    V5_DeviceT device = vision_claim(port);
    if (device == NULL)
    {
        return PROS_ERR;
    }
    V5_DeviceVisionRgb rgb = vexDeviceVisionWhiteBalanceGet(device);
    vision_release(port);
    return RGB2COLOR(rgb.red, rgb.green, rgb.blue);
}

int32_t vision_set_zero_point(uint8_t port, vision_zero_e_t zero_point)
{
    V5_DeviceT device = vision_claim(port);
    if (device == NULL)
    {
        return PROS_ERR;
    }
    zero_points[port - 1] = zero_point;
    vision_release(port);
    return PROS_SUCCESS;
}

int32_t vision_set_wifi_mode(uint8_t port, const uint8_t enable)
{
    V5_DeviceT device = vision_claim(port);
    if (device == NULL)
    {
        return PROS_ERR;
    }
    vexDeviceVisionWifiModeSet(device,
                               enable ? kVisionWifiModeOn : kVisionWifiModeOff);
    vision_release(port);
    return PROS_SUCCESS;
}

int32_t vision_print_signature(const vision_signature_s_t sig)
{
    printf("\n\npros::vision_signature_s_t SIG_%d = {", sig.id);
    printf("%d, {%d, %d, %d}, %f, %ld, %ld, %ld, %ld, %ld, %ld, %ld, %ld};\n\n",
           sig.id, sig._pad[0], sig._pad[1], sig._pad[2], sig.range, sig.u_min,
           sig.u_max, sig.u_mean, sig.v_min, sig.v_max, sig.v_mean, sig.rgb,
           sig.type);
    return PROS_SUCCESS;
}
