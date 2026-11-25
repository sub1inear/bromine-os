/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#ifndef SYSTEM_VFS_H
#define SYSTEM_VFS_H

#include <stdint.h>
#include <sys/stat.h>
#include <sys/types.h>

#pragma GCC visibility push(hidden)

#ifdef __cplusplus
extern "C"
{
#endif

#define VFS_RESERVED_FILES 4
#define VFS_MAX_FILES 31
#define VFS_MAX_PATH 128
#define VFS_MAX_MOUNTS 4

struct vfs_driver
{
    ssize_t (*read)(void *arg, uint8_t *buffer, size_t length);
    ssize_t (*write)(void *arg, const uint8_t *buffer, size_t length);
    int (*close)(void *arg);
    int (*fstat)(void *arg, struct stat *stat);
    int (*isatty)(void *arg);
    off_t (*lseek)(void *arg, off_t offset, int whence);
    int32_t (*ctl)(void *arg, uint32_t action, void *extra_arg);
};

typedef int (*vfs_open_fn)(const char *path, int flags, int mode);

int vfs_mount(const char *prefix, vfs_open_fn open);
int vfs_add_entry(const struct vfs_driver *driver, void *arg);
int vfs_set_entry(int file, const struct vfs_driver *driver, void *arg);

int vfs_open(const char *path, int flags, int mode);
ssize_t vfs_read(int file, void *buffer, size_t length);
ssize_t vfs_write(int file, const void *buffer, size_t length);
int vfs_close(int file);
int vfs_fstat(int file, struct stat *stat);
off_t vfs_lseek(int file, off_t offset, int whence);
int vfs_isatty(int file);

#ifdef __cplusplus
}
#endif

#pragma GCC visibility pop

#endif
