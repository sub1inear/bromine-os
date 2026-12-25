/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include "stress.hpp"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

using namespace pros::c;

namespace stress
{

namespace
{

constexpr uint32_t CODE_D_FIRST = 100;
constexpr uint32_t CODE_D_LAST = 131;
constexpr uint32_t CODE_FPSCR = 200;
constexpr uint32_t BURST_MIN_US = 500;
constexpr uint32_t BURST_MAX_US = 3000;
constexpr uint32_t REGS_REST_MIN_MS = 8;
constexpr uint32_t REGS_REST_MAX_MS = 25;
constexpr uint32_t CALIBRATE_ITERATIONS = 2000;
constexpr int REGS_WORKERS = 3;

Workload *regs_load;

void describe(uint32_t code, char *buffer, size_t length)
{
    if (code >= CODE_D_FIRST && code <= CODE_D_LAST)
    {
        snprintf(buffer, length, "d%lu", (unsigned long)(code - CODE_D_FIRST));
    }
    else if (code == CODE_FPSCR)
    {
        snprintf(buffer, length, "FPSCR rounding mode");
    }
    else if (code == 14)
    {
        snprintf(buffer, length, "lr");
    }
    else
    {
        snprintf(buffer, length, "r%lu", (unsigned long)code);
    }
}

void regs_worker(Worker &self)
{
    uint32_t id = (uint32_t)(intptr_t)self.arg;
    Rng rng;
    uint64_t start = micros();
    register_check(id, CALIBRATE_ITERATIONS);
    uint32_t per_ms =
        (uint32_t)(CALIBRATE_ITERATIONS * 1000ull / (micros() - start + 1));
    per_ms = per_ms ? per_ms : 1;
    uint32_t iteration = 0;
    while (true)
    {
        checkpoint(self);
        uint32_t seed = ((id + 1) * 0x9e3779b9u) ^ (iteration++ * 0x01000193u);
        uint32_t iterations =
            per_ms * rng.range(BURST_MIN_US, BURST_MAX_US) / 1000 + 1;
        uint32_t code = register_check(seed, iterations);
        if (code)
        {
            char name[24];
            describe(code, name, sizeof name);
            fail(*regs_load, "%s: %s changed across a context switch",
                 self.name, name);
        }
        self.load->ops.fetch_add(1);
        delay(rng.range(REGS_REST_MIN_MS, REGS_REST_MAX_MS));
    }
}

constexpr int FPU_WORKERS = 2;
constexpr size_t FPU_CASES = 6;
constexpr uint32_t FPU_TERMS = 150;
constexpr size_t FLOAT_LANES = 128;
constexpr uint32_t FPU_REST_MAX_MS = 8;

Workload *fpu_load;

double series(uint32_t terms, double x)
{
    volatile double acc = 0.0;
    for (uint32_t k = 0; k < terms; k++)
    {
        double t = x * k;
        acc = acc +
              std::sin(t) * std::sqrt(k + 1.0) / (1.0 + std::exp(-t * 0.001)) +
              std::fma(t, x, 0.5);
    }
    return acc;
}

float lanes(float seed)
{
    float data[FLOAT_LANES];
    for (size_t k = 0; k < FLOAT_LANES; k++)
    {
        data[k] = seed * (float)k + 0.25f;
    }
    float acc = 0.0f;
    for (size_t k = 0; k < FLOAT_LANES; k++)
    {
        acc += data[k] * data[(k * 7) % FLOAT_LANES] / (1.0f + data[k]);
    }
    return acc;
}

void fpu_worker(Worker &self)
{
    uint32_t id = (uint32_t)(intptr_t)self.arg;
    Rng rng;
    double inputs[FPU_CASES];
    double expected[FPU_CASES];
    float float_inputs[FPU_CASES];
    float float_expected[FPU_CASES];
    for (size_t k = 0; k < FPU_CASES; k++)
    {
        inputs[k] = 0.001 * (double)(k + 1) * (double)(id + 1) + 0.37;
        float_inputs[k] = 0.01f * (float)(k + 1) + 0.1f * (float)id;
        expected[k] = series(FPU_TERMS, inputs[k]);
        float_expected[k] = lanes(float_inputs[k]);
    }
    while (true)
    {
        checkpoint(self);
        size_t k = rng.below(FPU_CASES);
        double got = series(FPU_TERMS, inputs[k]);
        float got_float = lanes(float_inputs[k]);
        if (std::memcmp(&got, &expected[k], sizeof got) != 0)
        {
            fail(*fpu_load, "%s: double case %u gave a different result",
                 self.name, (unsigned)k);
        }
        if (std::memcmp(&got_float, &float_expected[k], sizeof got_float) != 0)
        {
            fail(*fpu_load, "%s: float case %u gave a different result",
                 self.name, (unsigned)k);
        }
        self.load->ops.fetch_add(1);
        delay(rng.range(1, FPU_REST_MAX_MS));
    }
}

constexpr int MALLOC_WORKERS = 3;
constexpr uint32_t MALLOC_BLOCKS = 8;
constexpr uint32_t MALLOC_SMALL_MAX = 2048;
constexpr uint32_t MALLOC_LARGE_MIN = 16 * 1024;
constexpr uint32_t MALLOC_LARGE_MAX = 64 * 1024;
constexpr uint32_t KERNEL_BLOCK_MAX = 4096;
constexpr uint32_t VECTOR_MAX = 4096;

Workload *malloc_load;

enum block_source : uint8_t
{
    SOURCE_MALLOC,
    SOURCE_NEW,
    SOURCE_KERNEL,
};

uint32_t pattern(uint32_t tag, size_t offset)
{
    return (tag * 0x01000193u) ^ (uint32_t)(offset * 0x9e3779b9u);
}

void fill(uint8_t *block, size_t from, size_t to, uint32_t tag)
{
    for (size_t k = from; k < to; k++)
    {
        block[k] = (uint8_t)pattern(tag, k);
    }
}

bool verify(const uint8_t *block, size_t to, uint32_t tag)
{
    for (size_t k = 0; k < to; k++)
    {
        if (block[k] != (uint8_t)pattern(tag, k))
        {
            return false;
        }
    }
    return true;
}

void malloc_worker(Worker &self)
{
    uint32_t id = (uint32_t)(intptr_t)self.arg;
    Rng rng;
    uint32_t seq = 0;
    while (true)
    {
        checkpoint(self);
        uint8_t *blocks[MALLOC_BLOCKS] = {};
        size_t sizes[MALLOC_BLOCKS] = {};
        block_source sources[MALLOC_BLOCKS] = {};
        uint32_t tags[MALLOC_BLOCKS] = {};
        uint32_t count = rng.range(1, MALLOC_BLOCKS);
        bool kernel_used = false;
        for (uint32_t k = 0; k < count; k++)
        {
            tags[k] = (id << 24) ^ (seq++ << 4) ^ k;
            uint32_t roll = rng.below(10);
            if (roll == 0 && !kernel_used)
            {
                kernel_used = true;
                sources[k] = SOURCE_KERNEL;
                sizes[k] = rng.range(1, KERNEL_BLOCK_MAX);
                blocks[k] = static_cast<uint8_t *>(kernel_allocate(sizes[k]));
            }
            else if (roll < 4)
            {
                sources[k] = SOURCE_NEW;
                sizes[k] = rng.range(1, MALLOC_SMALL_MAX);
                blocks[k] = new uint8_t[sizes[k]];
            }
            else
            {
                sources[k] = SOURCE_MALLOC;
                sizes[k] = rng.chance(5)
                               ? rng.range(MALLOC_LARGE_MIN, MALLOC_LARGE_MAX)
                               : rng.range(1, MALLOC_SMALL_MAX);
                blocks[k] = static_cast<uint8_t *>(std::malloc(sizes[k]));
            }
            if (!blocks[k])
            {
                fail(*malloc_load, "%s: allocation of %u bytes failed",
                     self.name, (unsigned)sizes[k]);
                sizes[k] = 0;
                continue;
            }
            fill(blocks[k], 0, sizes[k], tags[k]);
        }
        if (rng.chance(50))
        {
            delay(rng.below(3));
        }
        for (uint32_t k = 0; k < count; k++)
        {
            if (sources[k] != SOURCE_MALLOC || !blocks[k] || !rng.chance(30))
            {
                continue;
            }
            size_t resized = rng.range(1, MALLOC_SMALL_MAX * 2);
            uint8_t *moved =
                static_cast<uint8_t *>(std::realloc(blocks[k], resized));
            if (!moved)
            {
                fail(*malloc_load, "%s: realloc to %u bytes failed", self.name,
                     (unsigned)resized);
                continue;
            }
            size_t kept = resized < sizes[k] ? resized : sizes[k];
            if (!verify(moved, kept, tags[k]))
            {
                fail(*malloc_load, "%s: realloc lost the block contents",
                     self.name);
            }
            fill(moved, kept, resized, tags[k]);
            blocks[k] = moved;
            sizes[k] = resized;
        }
        std::vector<uint32_t> grown;
        uint32_t elements = rng.below(VECTOR_MAX);
        for (uint32_t k = 0; k < elements; k++)
        {
            grown.push_back(pattern(id, k));
            if (k % 512 == 0 && rng.chance(20))
            {
                delay(0);
            }
        }
        for (uint32_t k = 0; k < elements; k++)
        {
            if (grown[k] != pattern(id, k))
            {
                fail(*malloc_load, "%s: vector element %lu corrupted",
                     self.name, (unsigned long)k);
                break;
            }
        }
        for (uint32_t k = 0; k < count; k++)
        {
            if (!blocks[k])
            {
                continue;
            }
            if (!verify(blocks[k], sizes[k], tags[k]))
            {
                fail(*malloc_load, "%s: %u-byte block from source %u corrupted",
                     self.name, (unsigned)sizes[k], sources[k]);
            }
            switch (sources[k])
            {
            case SOURCE_KERNEL:
                kernel_free(blocks[k]);
                break;
            case SOURCE_NEW:
                delete[] blocks[k];
                break;
            default:
                std::free(blocks[k]);
                break;
            }
        }
        self.load->ops.fetch_add(1);
        delay(rng.below(3));
    }
}

} // namespace

void start_cpu()
{
    char name[24];
    static const uint32_t regs_priorities[REGS_WORKERS] = {3, 3, 6};

    regs_load = &workload("regs");
    for (int k = 0; k < REGS_WORKERS; k++)
    {
        snprintf(name, sizeof name, "regs %d", k);
        spawn(*regs_load, name, regs_worker, (void *)(intptr_t)k,
              regs_priorities[k], STACK_WORKER, CHAOS_ALL);
    }

    fpu_load = &workload("fpu");
    for (int k = 0; k < FPU_WORKERS; k++)
    {
        snprintf(name, sizeof name, "fpu %d", k);
        spawn(*fpu_load, name, fpu_worker, (void *)(intptr_t)k, 2 + 3 * k,
              STACK_WORKER, CHAOS_ALL);
    }

    malloc_load = &workload("malloc");
    for (int k = 0; k < MALLOC_WORKERS; k++)
    {
        snprintf(name, sizeof name, "malloc %d", k);
        spawn(*malloc_load, name, malloc_worker, (void *)(intptr_t)k, 2 + 2 * k,
              STACK_WORKER, CHAOS_ALL);
    }
}

} // namespace stress
