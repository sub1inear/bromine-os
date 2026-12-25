/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#pragma once

#include <cstdint>
#include <cstring>
#include <tuple>
#include <type_traits>

#include "main.h"
#include "report.hpp"
#include "v5_api.h"

#define WORD_BYTES 4
#define POINTER_STEP 0x1000u
#define FRACTION 0.5

extern int forwarded;

struct expected_words
{
    std::uint32_t words[EMULATOR_ARGUMENT_WORDS + 1] = {};
    std::size_t count = 0;
    std::uint32_t ignored = 0;

    template <typename T>
    void add(T value)
    {
        if (count >= EMULATOR_ARGUMENT_WORDS)
        {
            return;
        }
        if constexpr (sizeof(T) > WORD_BYTES)
        {
            ignored |= (count % 2) << count;
            count += count % 2;
        }
        std::memcpy(words + count, &value, sizeof value);
        count += (sizeof value + WORD_BYTES - 1) / WORD_BYTES;
    }
};

template <typename T>
T sample(std::uint32_t position)
{
    if constexpr (std::is_same_v<T, bool>)
    {
        return true;
    }
    else if constexpr (std::is_floating_point_v<T>)
    {
        return static_cast<T>(position + FRACTION);
    }
    else if constexpr (std::is_integral_v<T> || std::is_enum_v<T>)
    {
        return static_cast<T>(position);
    }
    else
    {
        static_assert(sizeof(T) == WORD_BYTES);
        std::uint32_t bits = position * POINTER_STEP;
        T value;
        std::memcpy(&value, &bits, sizeof value);
        return value;
    }
}

template <typename R, typename... A>
void forward(const char *name, R (*function)(A...))
{
    constexpr bool by_address =
        std::is_class_v<R> &&
        sizeof(std::conditional_t<std::is_void_v<R>, int, R>) > WORD_BYTES;
    constexpr bool scalar = !std::is_void_v<R> && !std::is_class_v<R>;
    std::uint32_t position = 0;
    std::tuple<A...> arguments{sample<A>(++position)...};
    expected_words expected;
    std::apply([&](auto... value) { (expected.add(value), ...); }, arguments);

    std::uint64_t bits = 0;
    if constexpr (scalar)
    {
        R wanted = sample<R>(1);
        std::memcpy(&bits, &wanted, sizeof wanted);
    }
    std::uint32_t state;
    __asm__ volatile("mrs %0, cpsr\n cpsid i" : "=r"(state) : : "memory");
    emulator()->respond(name, EMULATOR_ANY_PORT, bits);
    std::uint32_t before = emulator()->count(name);
    bool returned = true;
    if constexpr (scalar)
    {
        R result = std::apply(function, arguments);
        returned = std::memcmp(&result, &bits, sizeof result) == 0;
    }
    else
    {
        std::apply(function, arguments);
    }
    emulator_call call = {};
    emulator()->last(name, &call);
    bool called = emulator()->count(name) == before + 1;
    emulator()->reset();
    __asm__ volatile("msr cpsr_c, %0" : : "r"(state) : "memory");

    std::size_t skipped = by_address ? 1 : 0;
    bool passed = true;
    for (std::size_t i = 0;
         i + skipped < EMULATOR_ARGUMENT_WORDS && i < expected.count; i++)
    {
        passed &= (expected.ignored >> i & 1) ||
                  call.words[i + skipped] == expected.words[i];
    }
    forwarded++;
    if (!called || !returned || !passed)
    {
        report::check(false, name, "(called %d, result %d, arguments %d)",
                      called, returned, passed);
    }
}
