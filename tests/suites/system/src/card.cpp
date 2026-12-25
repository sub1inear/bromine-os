/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <cerrno>
#include <cstdio>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

#include "main.h"
#include "pros/apix.h"
#include "report.hpp"
#include "system.hpp"

#define NAME_LENGTH 48
#define LIST_LENGTH 256
#define PATH_LENGTH 200

struct card_result
{
    const char *name;
    int want;
};

static const card_result results[] = {
    {"disk_err", EIO},
    {"int_err", EINVAL},
    {"not_ready", EBUSY},
    {"no_file", ENOENT},
    {"no_path", ENOENT},
    {"invalid_name", EINVAL},
    {"denied", EACCES},
    {"exist", EEXIST},
    {"invalid_object", EINVAL},
    {"write_protected", EROFS},
    {"invalid_drive", ENXIO},
    {"not_enabled", ENOBUFS},
    {"no_filesystem", ENXIO},
    {"mkfs_aborted", EIO},
    {"timeout", ETIMEDOUT},
    {"locked", EACCES},
    {"not_enough_core", ENOBUFS},
    {"too_many_open_files", ENFILE},
    {"invalid_parameter", EINVAL},
};

static void test_mount_errors()
{
    std::uint32_t code = 1;
    for (const card_result &result : results)
    {
        char name[NAME_LENGTH];
        emulator()->card_error(code++);
        errno = 0;
        int file = open("/usd/error.txt", O_RDONLY);
        std::snprintf(name, sizeof name, "system.mount_%s", result.name);
        report::check(file == -1 && errno == result.want, name,
                      "(errno %d, want %d)", errno, result.want);
        char list[LIST_LENGTH];
        errno = 0;
        std::int32_t listed = pros::c::usd_list_files("/", list, sizeof list);
        std::snprintf(name, sizeof name, "system.list_%s", result.name);
        report::check(listed == PROS_ERR && errno == result.want, name,
                      "(return %ld, errno %d, want %d)", (long)listed, errno,
                      result.want);
    }
    emulator()->card_error(0);
}

static void test_failing_card()
{
    int file = open("/usd/fail.txt", O_WRONLY);
    report::check(write(file, "abc", 3) == 3, "system.card_write");
    emulator()->card_error(1);
    errno = 0;
    ssize_t written = write(file, "def", 3);
    report::check(written <= 0, "system.card_write_failure", "(%d, errno %d)",
                  (int)written, errno);
    emulator()->card_error(0);
    close(file);

    FILE *stream = std::fopen("/usd/fail.txt", "w");
    emulator()->card_error(1);
    std::fputs("buffered", stream);
    report::check(std::fflush(stream) == EOF && std::ferror(stream),
                  "system.card_fflush_failure");
    emulator()->card_error(0);
    std::fclose(stream);
}

static void test_open_modes()
{
    errno = 0;
    report::check(open("/usd/a.txt", O_RDWR) == -1 && errno == EINVAL,
                  "system.card_rejects_read_write", "(errno %d)", errno);
    errno = 0;
    report::check(open("/usd/missing.txt", O_RDONLY) == -1,
                  "system.card_missing_file", "(errno %d)", errno);
    char path[PATH_LENGTH];
    std::memset(path, 'a', sizeof path);
    std::memcpy(path, "/usd/", 5);
    path[sizeof path - 1] = '\0';
    errno = 0;
    int file = open(path, O_RDONLY);
    report::check(file == -1, "system.path_too_long", "(errno %d)", errno);

    file = open("/usd/seek.txt", O_WRONLY);
    write(file, "0123456789", 10);
    close(file);
    errno = 0;
    report::check(close(file) == -1 && errno == EBADF, "system.close_twice",
                  "(errno %d)", errno);
    file = open("/usd/seek.txt", O_RDONLY);
    report::check(isatty(file) == 0, "card.isatty");
    errno = 0;
    std::int32_t action = pros::c::fdctl(file, DEVCTL_FIONREAD, nullptr);
    report::data("card.fdctl", "%ld, errno %d", static_cast<long>(action),
                 errno);
    report::check(lseek(file, 4, SEEK_SET) == 4 &&
                      lseek(file, 2, SEEK_CUR) == 6 &&
                      lseek(file, -1, SEEK_END) == 9,
                  "system.card_seek");
    errno = 0;
    report::check(lseek(file, 1, 9) == -1 && errno == EINVAL,
                  "system.card_seek_bad_whence", "(errno %d)", errno);
    char byte = 0;
    lseek(file, 0, SEEK_END);
    report::check(read(file, &byte, 1) == 0, "system.card_read_at_end");
    close(file);
}

static void test_removed_card()
{
    int file = open("/usd/removed.txt", O_WRONLY);
    emulator()->card(false);
    report::check(pros::c::usd_is_installed() == 0, "system.card_removed");
    errno = 0;
    report::check(open("/usd/removed.txt", O_RDONLY) == -1 && errno == EBUSY,
                  "system.open_without_card", "(errno %d)", errno);
    report::check(close(file) == 0, "system.close_after_removal");
    emulator()->card(true);
}

void test_card()
{
    emulator()->card(true);
    test_mount_errors();
    test_failing_card();
    test_open_modes();
    test_removed_card();
}
