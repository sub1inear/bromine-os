/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <cerrno>
#include <cstdlib>
#include <fcntl.h>
#include <string>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>

#include "main.h"
#include "pros/apix.h"
#include "report.hpp"

#define ROUNDS 30000
#define FILES 4
#define FILE_BYTES 3000
#define CHUNK_BYTES 300
#define SEEK_KINDS 3
#define DESCRIPTORS_FIRST 4
#define DESCRIPTORS_END 31
#define BAD_DESCRIPTORS 40
#define OPTION_SEED "seed="

struct opened
{
    int descriptor;
    int file;
    bool writable;
    std::size_t position;
};

static std::string contents[FILES];
static bool exists[FILES];
static std::vector<opened> table;
static int failures;

static int pick(int count)
{
    int value = std::rand() % count;
    return value >= 0 && value < count ? value : 0;
}

static std::string path_of(int file)
{
    return "/usd/fuzz" + std::to_string(file) + ".bin";
}

static bool file_is_open(int file)
{
    for (const opened &entry : table)
    {
        if (entry.file == file)
        {
            return true;
        }
    }
    return false;
}

static void expect(bool ok, const char *what, long got, long want)
{
    if (!ok && failures++ < 10)
    {
        report::check(false, "fuzz.model", "(%s: %ld, want %ld, errno %d)",
                      what, got, want, errno);
    }
}

static void open_any()
{
    int file = pick(FILES);
    int kind = pick(3);
    if (kind != 0 && file_is_open(file))
    {
        return;
    }
    int flags = kind == 0   ? O_RDONLY
                : kind == 1 ? O_WRONLY | O_CREAT | O_TRUNC
                            : O_WRONLY | O_CREAT | O_APPEND;
    errno = 0;
    int descriptor = open(path_of(file).c_str(), flags, 0);
    bool full = table.size() == DESCRIPTORS_END - DESCRIPTORS_FIRST;
    if (full || (kind == 0 && !exists[file]))
    {
        expect(descriptor == -1 && errno == ENFILE, "refused open", descriptor,
               -1);
        if (kind == 1 && full)
        {
            contents[file].clear();
        }
        exists[file] = exists[file] || kind != 0;
        return;
    }
    expect(descriptor >= DESCRIPTORS_FIRST && descriptor < DESCRIPTORS_END,
           "open", descriptor, DESCRIPTORS_FIRST);
    for (const opened &entry : table)
    {
        expect(entry.descriptor != descriptor, "descriptor reused", descriptor,
               0);
    }
    exists[file] = true;
    if (kind == 1)
    {
        contents[file].clear();
    }
    table.push_back(
        {descriptor, file, kind != 0, kind == 2 ? contents[file].size() : 0});
}

static void close_one(std::size_t index)
{
    int descriptor = table[index].descriptor;
    expect(close(descriptor) == 0, "close", -1, 0);
    errno = 0;
    char byte;
    expect(read(descriptor, &byte, 1) == -1 && errno == EBADF,
           "read after close", errno, EBADF);
    table.erase(table.begin() + (long)index);
}

static void write_one(opened &entry)
{
    char chunk[CHUNK_BYTES];
    std::string &text = contents[entry.file];
    std::size_t length = (std::size_t)pick(CHUNK_BYTES);
    if (entry.position + length > FILE_BYTES)
    {
        return;
    }
    for (std::size_t i = 0; i < length; i++)
    {
        chunk[i] = (char)std::rand();
    }
    long written = write(entry.descriptor, chunk, length);
    expect(written == (long)length, "write", written, (long)length);
    if (entry.position + length > text.size())
    {
        text.resize(entry.position + length);
    }
    text.replace(entry.position, length, chunk, length);
    entry.position += length;
}

static void read_one(opened &entry)
{
    char chunk[CHUNK_BYTES + 1];
    const std::string &text = contents[entry.file];
    std::size_t length = (std::size_t)pick(CHUNK_BYTES);
    std::size_t left = text.size() - entry.position;
    std::size_t want = length < left ? length : left;
    chunk[length] = 0x55;
    long result = read(entry.descriptor, chunk, length);
    expect(result == (long)want, "read", result, (long)want);
    expect(std::memcmp(chunk, text.data() + entry.position, want) == 0,
           "read contents", 0, 0);
    expect(chunk[length] == 0x55, "read past the buffer", chunk[length], 0x55);
    entry.position += want;
}

static void seek_one(opened &entry)
{
    int whence = pick(SEEK_KINDS);
    long offset = pick(2 * FILE_BYTES) - FILE_BYTES;
    long size = (long)contents[entry.file].size();
    long bases[] = {0, (long)entry.position, size};
    long want = bases[whence] + offset;
    bool ok = want >= 0 && want <= size;
    errno = 0;
    long result = lseek(entry.descriptor, offset, whence);
    expect(result == (ok ? want : -1), "seek", result, ok ? want : -1);
    expect(ok || errno == EINVAL, "seek errno", errno, EINVAL);
    if (ok)
    {
        entry.position = (std::size_t)want;
    }
}

static void bad_descriptor()
{
    int descriptor = pick(BAD_DESCRIPTORS) - 4;
    if (descriptor >= 0 && descriptor < DESCRIPTORS_FIRST)
    {
        return;
    }
    for (const opened &entry : table)
    {
        if (entry.descriptor == descriptor)
        {
            return;
        }
    }
    char byte = 0;
    struct stat status;
    long results[] = {
        read(descriptor, &byte, 1),
        write(descriptor, &byte, 1),
        close(descriptor),
        fstat(descriptor, &status),
        lseek(descriptor, 0, SEEK_SET),
        pros::c::fdctl(descriptor, (std::uint32_t)std::rand(), nullptr)};
    for (long result : results)
    {
        expect(result == -1, "bad descriptor", result, -1);
    }
}

void initialize()
{
    const char *option = std::strstr(emulator()->options(), OPTION_SEED);
    unsigned seed =
        option ? std::strtoul(option + sizeof OPTION_SEED - 1, nullptr, 0) : 1;
    std::srand(seed);
    emulator()->card(true);
    for (int round = 0; round < ROUNDS; round++)
    {
        int action = pick(12);
        if (table.empty() || action < 3)
        {
            open_any();
            continue;
        }
        std::size_t index = (std::size_t)pick((int)table.size());
        opened &entry = table[index];
        if (action == 3 || (action == 4 && table.size() > 20))
        {
            close_one(index);
        }
        else if (action < 8)
        {
            entry.writable ? write_one(entry) : read_one(entry);
        }
        else if (action < 11)
        {
            seek_one(entry);
        }
        else
        {
            bad_descriptor();
        }
    }
    while (!table.empty())
    {
        close_one(0);
    }
    report::check(failures == 0, "fuzz.files", "(%d rounds, seed %u)", ROUNDS,
                  seed);
    report::finish();
}

void disabled() {}

void competition_initialize() {}

void autonomous() {}

void opcontrol() {}
