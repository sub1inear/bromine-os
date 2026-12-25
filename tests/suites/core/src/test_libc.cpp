/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include "suite.hpp"

#include "pros/apix.h"

#include <atomic>
#include <cerrno>
#include <cmath>
#include <csetjmp>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <malloc.h>
#include <random>
#include <unistd.h>

#define HEAP_BLOCK_BYTES (1024 * 1024)
#define HUGE_ALLOCATION ((std::size_t)512 * 1024 * 1024)
#define PROBE_STEP (64 * 1024)
#define SORT_COUNT 2000
#define ENTROPY_BYTES 32
#define PRINTF_TASKS 3
#define PRINTF_ROUNDS 50

namespace suite
{

static std::atomic<int> errno_seen{0};

static void errno_worker(void *)
{
    errno = 2;
    pros::delay(20);
    errno_seen = errno;
}

static int compare_ints(const void *a, const void *b)
{
    int x = *(const int *)a;
    int y = *(const int *)b;
    return (x > y) - (x < y);
}

static std::atomic<int> printf_ok{0};

static void printf_worker(void *param)
{
    int id = (int)(intptr_t)param;
    bool ok = true;
    for (int i = 0; i < PRINTF_ROUNDS; i++)
    {
        char text[64];
        snprintf(text, sizeof text, "%d:%.3f:%s", id, id + i / 8.0, "x");
        char expected[64];
        int whole = id + i / 8;
        int frac = (i % 8) * 125;
        snprintf(expected, sizeof expected, "%d:%d.%03d:x", id, whole, frac);
        ok = ok && strcmp(text, expected) == 0;
        if ((i & 3) == 0)
        {
            pros::delay(0);
        }
    }
    if (ok)
    {
        printf_ok++;
    }
}

static bool printf_tasks_done() { return printf_ok.load() == PRINTF_TASKS; }

static std::jmp_buf jump;

[[gnu::noinline]] static void jump_back() { std::longjmp(jump, 7); }

void test_libc()
{
    begin("libc");

    errno = 1;
    errno_seen = 0;
    pros::c::task_create(errno_worker, nullptr, TASK_PRIORITY_DEFAULT,
                         TASK_STACK_DEPTH_DEFAULT, "errno");
    pros::delay(10);
    errno = 1;
    pros::delay(20);
    check(errno == 1 && errno_seen.load() == 2, "errno_per_task",
          "(mine %d, theirs %d)", errno, errno_seen.load());

    char buf[160];
    snprintf(buf, sizeof buf, "%d|%5.2f|%e|%g|%lld|%llu|%zu|%x|%s|%c|%%", -42,
             3.14159, 12345.678, 0.0001, -9007199254740993LL,
             18446744073709551615ULL, (std::size_t)7, 0xbeef, "str", 'c');
    check(strcmp(buf, "-42| "
                      "3.14|1.234568e+04|0.0001|-9007199254740993|"
                      "18446744073709551615|7|beef|str|c|%") == 0,
          "snprintf_formats", "(\"%s\")", buf);
    snprintf(buf, sizeof buf, "%.4f %.4f %.0f", std::sin(0.5), std::exp(1.0),
             1e15);
    check(strcmp(buf, "0.4794 2.7183 1000000000000000") == 0, "snprintf_double",
          "(\"%s\")", buf);
    int n = snprintf(buf, 4, "%s", "truncated");
    check(n == 9 && strcmp(buf, "tru") == 0, "snprintf_truncation",
          "(returned %d, \"%s\")", n, buf);
    snprintf(buf, sizeof buf, "%p", (void *)0x1234);
    info("snprintf_pointer", "(\"%s\")", buf);

    int i_value = 0;
    double d_value = 0;
    char word[16] = "";
    int matched = sscanf("12 3.5 abc", "%d %lf %15s", &i_value, &d_value, word);
    check(matched == 3 && i_value == 12 && d_value == 3.5 &&
              strcmp(word, "abc") == 0,
          "sscanf");
    check(std::strtod("1e-3", nullptr) == 1e-3, "strtod");
    check(std::strtol("0x1f", nullptr, 0) == 31 &&
              std::strtol("-077", nullptr, 0) == -63,
          "strtol_base_0");
    check(std::strtoull("18446744073709551615", nullptr, 10) ==
              18446744073709551615ULL,
          "strtoull");
    errno = 0;
    std::strtol("99999999999999999999", nullptr, 10);
    check(errno == ERANGE, "strtol_overflow_erange");
    check(std::atoi("123abc") == 123, "atoi");

    int values[SORT_COUNT];
    std::srand(1234);
    for (int &v : values)
    {
        v = std::rand();
    }
    std::qsort(values, SORT_COUNT, sizeof(int), compare_ints);
    bool sorted = true;
    for (int k = 1; k < SORT_COUNT; k++)
    {
        sorted = sorted && values[k - 1] <= values[k];
    }
    check(sorted, "qsort");
    int key = values[SORT_COUNT / 2];
    check(std::bsearch(&key, values, SORT_COUNT, sizeof(int), compare_ints) !=
              nullptr,
          "bsearch");
    std::srand(99);
    int r1 = std::rand();
    std::srand(99);
    check(std::rand() == r1, "srand_repeatable");

    char text[] = "a,b;;c";
    char *save = nullptr;
    const char *parts[4] = {};
    int count = 0;
    for (char *tok = strtok_r(text, ",;", &save); tok && count < 4;
         tok = strtok_r(nullptr, ",;", &save))
    {
        parts[count++] = tok;
    }
    check(count == 3 && strcmp(parts[2], "c") == 0, "strtok_r");
    char overlap[] = "abcdef";
    memmove(overlap + 2, overlap, 4);
    check(strcmp(overlap, "ababcd") == 0, "memmove_overlap", "(\"%s\")",
          overlap);
    char *dup = strdup("duplicate");
    check(dup && strcmp(dup, "duplicate") == 0, "strdup");
    free(dup);
    check(strcmp(strerror(ENODEV), "No such device") == 0, "strerror",
          "(\"%s\")", strerror(ENODEV));

    void *block = malloc(HEAP_BLOCK_BYTES);
    if (block)
    {
        memset(block, 0xa5, HEAP_BLOCK_BYTES);
    }
    check(block != nullptr, "malloc_1mib");
    block = realloc(block, HEAP_BLOCK_BYTES * 2);
    check(block != nullptr &&
              ((unsigned char *)block)[HEAP_BLOCK_BYTES - 1] == 0xa5,
          "realloc_preserves");
    free(block);
    unsigned char *zeroed = (unsigned char *)calloc(4096, 1);
    bool all_zero = zeroed != nullptr;
    for (int k = 0; zeroed && k < 4096; k++)
    {
        all_zero = all_zero && zeroed[k] == 0;
    }
    check(all_zero, "calloc_zeroed");
    free(zeroed);
    void *none = malloc(0);
    check(true, "malloc_zero", "(%s)", none ? "pointer" : "null");
    free(none);
    errno = 0;
    void *huge = malloc(HUGE_ALLOCATION);
    check(huge == nullptr && errno == ENOMEM, "malloc_huge_returns_null",
          "(errno %d)", errno);
    free(huge);
    void *aligned = aligned_alloc(64, 256);
    check(aligned && ((uintptr_t)aligned % 64) == 0, "aligned_alloc_64");
    free(aligned);
    void *memaligned = memalign(128, 100);
    check(memaligned && ((uintptr_t)memaligned % 128) == 0, "memalign_128");
    free(memaligned);

    std::size_t largest = 0;
    for (std::size_t size = PROBE_STEP;; size += PROBE_STEP)
    {
        void *probe = malloc(size);
        if (!probe)
        {
            break;
        }
        free(probe);
        largest = size;
    }
    struct mallinfo mi = mallinfo();
    info("heap_largest_block", "(%u KiB; arena %d KiB, in use %d KiB)",
         (unsigned)(largest / 1024), mi.arena / 1024, mi.uordblks / 1024);
    check(largest >= 32 * 1024 * 1024, "heap_at_least_32mib", "(%u KiB)",
          (unsigned)(largest / 1024));

    unsigned char entropy[ENTROPY_BYTES] = {};
    errno = 0;
#ifdef BROMINE_VERSION
    int er = getentropy(entropy, sizeof entropy);
    check(er == 0 || (er == -1 && errno == ENOSYS),
          "getentropy_links_and_returns", "(return %d, errno %d)", er, errno);
    try
    {
        std::random_device device;
        unsigned a = device();
        unsigned b = device();
        check(a != b, "random_device", "(%u, %u, entropy %g)", a, b,
              device.entropy());
    }
    catch (const std::exception &e)
    {
        note("random_device", "(throws: %s)", e.what());
    }
#endif

    check(std::fabs(std::sin(M_PI / 6) - 0.5) < 1e-15, "sin");
    check(std::fabs(std::atan2(1.0, 1.0) - M_PI / 4) < 1e-15, "atan2");
    check(std::fabs(std::pow(2.0, 0.5) - std::sqrt(2.0)) < 1e-15, "pow");
    check(std::fabs(std::log(std::exp(2.5)) - 2.5) < 1e-14, "exp_log");
    check(std::fmod(10.5, 3.0) == 1.5, "fmod");
    check(std::round(2.5) == 3.0 && std::floor(-1.5) == -2.0 &&
              std::ceil(-1.5) == -1.0,
          "round_floor_ceil");
    check(std::fabs(std::hypot(3.0, 4.0) - 5.0) < 1e-15 &&
              std::fabs(std::cbrt(27.0) - 3.0) < 1e-15,
          "hypot_cbrt");
    check(std::fabs(sinf(0.5f) - 0.47942554f) < 1e-6f, "sinf");
    check(std::isnan(std::sqrt(-1.0)), "sqrt_negative_nan");
    check(std::lround(-2.5) == -3, "lround");

    printf_ok = 0;
    for (int k = 0; k < PRINTF_TASKS; k++)
    {
        pros::c::task_create(printf_worker, (void *)(intptr_t)k,
                             TASK_PRIORITY_DEFAULT, TASK_STACK_DEPTH_DEFAULT,
                             "printf");
    }
    wait_for(printf_tasks_done, 5000);
    check(printf_ok.load() == PRINTF_TASKS, "float_snprintf_concurrent",
          "(%d of %d tasks)", printf_ok.load(), PRINTF_TASKS);

    int jumped = setjmp(jump);
    if (jumped == 0)
    {
        jump_back();
    }
    check(jumped == 7, "setjmp_longjmp");

    char mem[64] = "";
    FILE *memfile = fmemopen(mem, sizeof mem, "w");
    if (memfile)
    {
        fprintf(memfile, "mem %d", 5);
        fclose(memfile);
    }
    check(memfile && strcmp(mem, "mem 5") == 0, "fmemopen", "(\"%s\")", mem);

    char *stream_buf = nullptr;
    std::size_t stream_len = 0;
    FILE *stream = open_memstream(&stream_buf, &stream_len);
    if (stream)
    {
        fprintf(stream, "%s-%d", "grow", 99);
        fclose(stream);
    }
    check(stream && stream_buf && strcmp(stream_buf, "grow-99") == 0 &&
              stream_len == 7,
          "open_memstream");
    free(stream_buf);

    check(getpid() >= 0, "getpid", "(%d)", (int)getpid());
}

} // namespace suite
