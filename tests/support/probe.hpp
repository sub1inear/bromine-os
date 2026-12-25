/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#pragma once

#include <cerrno>
#include <cmath>
#include <cstdint>
#include <optional>
#include <string>
#include <tuple>
#include <type_traits>
#include <vector>

#include "main.h"
#include "pros/apix.h"
#include "report.hpp"
#include "v5_apitypes.h"

#define NAME_MAX_LENGTH 96
#define FULL_NAME_LENGTH 128
#define TEXT_PERIOD_MS 60
#define VALUE_MAX_LENGTH 200
#define SCRATCH_BYTES 2048
#define SCRATCH_SHOWN 24
#define SCRATCH_FILL 7

struct sweep
{
    const char *name;
    void (*run)(const char *pass);
};

extern const sweep sweeps[];
extern const std::size_t sweep_count;
extern unsigned char scratch[SCRATCH_BYTES];

void answer(bool zero, bool busy);
void plug_devices();

template <typename T>
T filled()
{
    T value;
    std::memset(&value, SCRATCH_FILL, sizeof value);
    return value;
}

inline void respond(const char *name, double value)
{
    std::uint64_t bits;
    std::memcpy(&bits, &value, sizeof bits);
    emulator()->respond(name, EMULATOR_ANY_PORT, bits);
}

inline void respond(const char *name, int value)
{
    emulator()->respond(name, EMULATOR_ANY_PORT,
                        static_cast<std::uint32_t>(value));
}

inline std::size_t show_bytes(char *out, const void *data, std::size_t size)
{
    std::size_t length = 0;
    for (std::size_t i = 0; i < size && length + 3 < VALUE_MAX_LENGTH; i++)
    {
        length += std::sprintf(out + length, "%02x",
                               static_cast<const unsigned char *>(data)[i]);
    }
    return length;
}

template <typename T>
struct is_vector : std::false_type
{
};

template <typename T>
struct is_vector<std::vector<T>> : std::true_type
{
};

template <typename T>
void show(char *out, const T &value)
{
    if constexpr (is_vector<T>::value)
    {
        std::string text = "[";
        for (const auto &item : value)
        {
            char shown[VALUE_MAX_LENGTH];
            show(shown, item);
            text += shown;
            text += ' ';
        }
        std::snprintf(out, VALUE_MAX_LENGTH, "%s]", text.c_str());
    }
    else if constexpr (std::is_base_of_v<pros::Device, T>)
    {
        std::snprintf(out, VALUE_MAX_LENGTH, "port %d", value.get_port());
    }
    else if constexpr (std::is_same_v<T, std::optional<std::string>>)
    {
        std::snprintf(out, VALUE_MAX_LENGTH, "%s",
                      value ? value->c_str() : "nothing");
    }
    else if constexpr (std::is_same_v<T, std::string>)
    {
        std::snprintf(out, VALUE_MAX_LENGTH, "%s", value.c_str());
    }
    else if constexpr (std::is_same_v<T, pros::adi::ext_adi_port_tuple_t>)
    {
        std::snprintf(out, VALUE_MAX_LENGTH, "%d %d %d", std::get<0>(value),
                      std::get<1>(value), std::get<2>(value));
    }
    else if constexpr (std::is_floating_point_v<T>)
    {
        std::snprintf(out, VALUE_MAX_LENGTH, "%.9g", value);
    }
    else if constexpr (std::is_integral_v<T> || std::is_enum_v<T>)
    {
        std::snprintf(out, VALUE_MAX_LENGTH, "%ld", static_cast<long>(value));
    }
    else if constexpr (std::is_same_v<T, pros::vision_signature_s_t>)
    {
        value.id == VISION_OBJECT_ERR_SIG
            ? std::snprintf(out, VALUE_MAX_LENGTH, "error")
            : show_bytes(out, &value, sizeof value);
    }
    else if constexpr (std::is_same_v<T, pros::vision_object_s_t>)
    {
        value.signature == VISION_OBJECT_ERR_SIG
            ? std::snprintf(out, VALUE_MAX_LENGTH, "error")
            : show_bytes(out, &value, sizeof value);
    }
    else
    {
        show_bytes(out, &value, sizeof value);
    }
}

template <typename F>
bool probe(const char *pass, const char *name, F function)
{
    char full[FULL_NAME_LENGTH];
    std::snprintf(full, sizeof full, "%s.%s", name, pass);
    if (!report::supported(full))
    {
        return false;
    }
    std::memset(scratch, SCRATCH_FILL, sizeof scratch);
    emulator()->mark(full);
    emulator()->trace(true);
    errno = 0;
    char value[VALUE_MAX_LENGTH] = "void";
    int error;
    if constexpr (std::is_void_v<decltype(function())>)
    {
        function();
        error = errno;
        emulator()->trace(false);
    }
    else
    {
        auto result = function();
        error = errno;
        emulator()->trace(false);
        show(value, result);
    }
    char bytes[SCRATCH_SHOWN * 2 + 1];
    show_bytes(bytes, scratch, SCRATCH_SHOWN);
    report::data(full, "= %s, errno %d, buffer %s", value, error, bytes);
    return true;
}
