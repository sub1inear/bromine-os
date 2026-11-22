/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <errno.h>
#include <stddef.h>
#include <string.h>

#include "FreeRTOS.h"
#include "task.h"

#include "pros/apix.h"
#include "system/vfs.h"

struct vfs_entry
{
    const struct vfs_driver *driver;
    void *arg;
};

struct vfs_mount
{
    const char *prefix;
    vfs_open_fn open;
};

static struct vfs_entry file_table[VFS_MAX_FILES];
static struct vfs_mount mounts[VFS_MAX_MOUNTS];

static const struct vfs_entry *get_entry(int file)
{
    if (file < 0 || file >= VFS_MAX_FILES || file_table[file].driver == NULL)
    {
        errno = EBADF;
        return NULL;
    }
    return &file_table[file];
}

int vfs_mount(const char *prefix, vfs_open_fn open)
{
    int result = -1;
    vTaskSuspendAll();
    for (size_t i = 0; i < VFS_MAX_MOUNTS; i++)
    {
        if (mounts[i].open == NULL)
        {
            mounts[i] = (struct vfs_mount){prefix, open};
            result = 0;
            break;
        }
    }
    xTaskResumeAll();
    if (result != 0)
    {
        errno = ENOMEM;
    }
    return result;
}

int vfs_add_entry(const struct vfs_driver *driver, void *arg)
{
    int result = -1;
    vTaskSuspendAll();
    for (int file = VFS_RESERVED_FILES; file < VFS_MAX_FILES; file++)
    {
        if (file_table[file].driver == NULL)
        {
            file_table[file] = (struct vfs_entry){driver, arg};
            result = file;
            break;
        }
    }
    xTaskResumeAll();
    if (result < 0)
    {
        errno = ENFILE;
    }
    return result;
}

int vfs_set_entry(int file, const struct vfs_driver *driver, void *arg)
{
    if (file < 0 || file >= VFS_MAX_FILES)
    {
        errno = EBADF;
        return -1;
    }
    vTaskSuspendAll();
    file_table[file] = (struct vfs_entry){driver, arg};
    xTaskResumeAll();
    return 0;
}

int vfs_open(const char *path, int flags, int mode)
{
    if (strnlen(path, VFS_MAX_PATH) == VFS_MAX_PATH)
    {
        errno = ENAMETOOLONG;
        return -1;
    }

    vfs_open_fn fallback = NULL;
    for (size_t i = 0; i < VFS_MAX_MOUNTS && mounts[i].open != NULL; i++)
    {
        size_t prefix_length = strlen(mounts[i].prefix);
        if (prefix_length == 0)
        {
            fallback = mounts[i].open;
        }
        else if (strncmp(path, mounts[i].prefix, prefix_length) == 0)
        {
            return mounts[i].open(path + prefix_length, flags, mode);
        }
    }

    if (fallback == NULL)
    {
        errno = ENOENT;
        return -1;
    }
    return fallback(path, flags, mode);
}

ssize_t vfs_read(int file, void *buffer, size_t length)
{
    const struct vfs_entry *entry = get_entry(file);
    if (entry == NULL)
    {
        return -1;
    }
    return entry->driver->read(entry->arg, buffer, length);
}

ssize_t vfs_write(int file, const void *buffer, size_t length)
{
    const struct vfs_entry *entry = get_entry(file);
    if (entry == NULL)
    {
        return -1;
    }
    return entry->driver->write(entry->arg, buffer, length);
}

int vfs_close(int file)
{
    if (file >= 0 && file < VFS_RESERVED_FILES)
    {
        return 0;
    }
    const struct vfs_entry *entry = get_entry(file);
    if (entry == NULL)
    {
        return -1;
    }
    int result = entry->driver->close(entry->arg);
    if (result == 0)
    {
        vTaskSuspendAll();
        file_table[file] = (struct vfs_entry){NULL, NULL};
        xTaskResumeAll();
    }
    return result;
}

int vfs_fstat(int file, struct stat *stat)
{
    const struct vfs_entry *entry = get_entry(file);
    if (entry == NULL)
    {
        return -1;
    }
    return entry->driver->fstat(entry->arg, stat);
}

off_t vfs_lseek(int file, off_t offset, int whence)
{
    const struct vfs_entry *entry = get_entry(file);
    if (entry == NULL)
    {
        return -1;
    }
    return entry->driver->lseek(entry->arg, offset, whence);
}

int vfs_isatty(int file)
{
    const struct vfs_entry *entry = get_entry(file);
    if (entry == NULL)
    {
        return -1;
    }
    return entry->driver->isatty(entry->arg);
}

int32_t fdctl(int file, const uint32_t action, void *const extra_arg)
{
    const struct vfs_entry *entry = get_entry(file);
    if (entry == NULL)
    {
        return -1;
    }
    return entry->driver->ctl(entry->arg, action, extra_arg);
}
