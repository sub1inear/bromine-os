/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include "pros/ai_vision.hpp"
#include "devices/device_list.hpp"

namespace pros
{
inline namespace v5
{
using namespace pros::c;

AivisionModeType operator|(AivisionModeType lhs, AivisionModeType rhs)
{
    return static_cast<AivisionModeType>(static_cast<std::uint8_t>(lhs) |
                                         static_cast<std::uint8_t>(rhs));
}

AIVision::AIVision(const std::uint8_t port) : Device(port, DeviceType::aivision)
{
}

std::vector<AIVision> AIVision::get_all_devices()
{
    return devices::all_of_type<AIVision>(DeviceType::aivision);
}

bool AIVision::is_type(const Object &object, AivisionDetectType type)
{
    return static_cast<std::uint8_t>(type) == object.type;
}

int32_t AIVision::reset() { return aivision_reset(_port); }

int32_t AIVision::get_enabled_detection_types()
{
    return aivision_get_enabled_detection_types(_port);
}

int32_t AIVision::enable_detection_types(AivisionModeType types_mask)
{
    return aivision_enable_detection_types(
        _port, static_cast<std::uint8_t>(types_mask));
}

int32_t AIVision::disable_detection_types(AivisionModeType types_mask)
{
    return aivision_disable_detection_types(
        _port, static_cast<std::uint8_t>(types_mask));
}

int32_t AIVision::set_tag_family(AivisionTagFamily family, bool override)
{
    aivision_tag_family_e_t tag_family =
        static_cast<aivision_tag_family_e_t>(family);
    if (override)
    {
        return aivision_set_tag_family_override(_port, tag_family);
    }
    return aivision_set_tag_family(_port, tag_family);
}

int32_t AIVision::set_color(const Color &color)
{
    return aivision_set_color(_port, &color);
}

AIVision::Color AIVision::get_color(uint32_t id)
{
    return aivision_get_color(_port, id);
}

int32_t AIVision::get_object_count()
{
    return aivision_get_object_count(_port);
}

AIVision::Object AIVision::get_object(uint32_t object_index)
{
    return aivision_get_object(_port, object_index);
}

int32_t AIVision::get_class_name(int32_t id, char *class_name)
{
    return aivision_get_class_name(
        _port, id, reinterpret_cast<std::uint8_t *>(class_name));
}

std::optional<std::string> AIVision::get_class_name(int32_t id)
{
    char class_name[AIVISION_MAX_CLASSNAME_COUNT + 1] = {};
    if (get_class_name(id, class_name) != PROS_SUCCESS)
    {
        return std::nullopt;
    }
    return std::string(class_name);
}

int32_t AIVision::start_awb() { return aivision_start_awb(_port); }

AIVision::Code AIVision::get_code(uint32_t id)
{
    return aivision_get_code(_port, id);
}

uint32_t AIVision::set_code(const Code &code)
{
    return aivision_set_code(_port, &code);
}

std::vector<AIVision::Object> AIVision::get_all_objects()
{
    int32_t count = get_object_count();
    if (count < 0 || count == PROS_ERR)
    {
        return {};
    }
    std::vector<Object> objects;
    objects.reserve(count);
    for (int32_t index = 0; index < count; index++)
    {
        objects.push_back(get_object(index));
    }
    return objects;
}

} // namespace v5
} // namespace pros
