/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <errno.h>
#include <fcntl.h>
#include <stddef.h>
#include <stdint.h>
#include <sys/stat.h>

#include "FreeRTOS.h"

#include "kapi.h"
#include "system/dev/usd.h"
#include "system/vfs.h"
#include "v5_api.h"

#define USD_PREFIX "/usd"
#define FALLBACK_PREFIX ""
#define READ_MODE ""
#define ITEM_SIZE 1

static const int fresult_errno[] = {
    [FR_OK] = 0,
    [FR_DISK_ERR] = EIO,
    [FR_INT_ERR] = EINVAL,
    [FR_NOT_READY] = EBUSY,
    [FR_NO_FILE] = ENOENT,
    [FR_NO_PATH] = ENOENT,
    [FR_INVALID_NAME] = EINVAL,
    [FR_DENIED] = EACCES,
    [FR_EXIST] = EEXIST,
    [FR_INVALID_OBJECT] = EINVAL,
    [FR_WRITE_PROTECTED] = EROFS,
    [FR_INVALID_DRIVE] = ENXIO,
    [FR_NOT_ENABLED] = ENOBUFS,
    [FR_NO_FILESYSTEM] = ENXIO,
    [FR_MKFS_ABORTED] = EIO,
    [FR_TIMEOUT] = ETIMEDOUT,
    [FR_LOCKED] = EACCES,
    [FR_NOT_ENOUGH_CORE] = ENOBUFS,
    [FR_TOO_MANY_OPEN_FILES] = ENFILE,
    [FR_INVALID_PARAMETER] = EINVAL,
};

int usd_errno(FRESULT result)
{
    if ((size_t)result >= sizeof(fresult_errno) / sizeof(*fresult_errno))
    {
        return EIO;
    }
    return fresult_errno[result];
}

static ssize_t usd_read(void *arg, uint8_t *buffer, size_t length)
{
    return vexFileRead((char *)buffer, ITEM_SIZE, length, arg);
}

static ssize_t usd_write(void *arg, const uint8_t *buffer, size_t length)
{
    int32_t written = vexFileWrite((char *)buffer, ITEM_SIZE, length, arg);
    vexFileSync(arg);
    return written;
}

static int usd_close(void *arg)
{
    vexFileClose(arg);
    return 0;
}

static int usd_fstat(void *arg, struct stat *stat)
{
    stat->st_mode = S_IFREG;
    stat->st_size = vexFileSize(arg);
    return 0;
}

static int usd_isatty(void *arg)
{
    (void)arg;
    return 0;
}

static off_t usd_lseek(void *arg, off_t offset, int whence)
{
    FRESULT result = vexFileSeek(arg, (uint32_t)offset, whence);
    if (result != FR_OK)
    {
        errno = usd_errno(result);
        return -1;
    }
    return vexFileTell(arg);
}

static int32_t usd_ctl(void *arg, uint32_t action, void *extra_arg)
{
    (void)arg;
    (void)action;
    (void)extra_arg;
    errno = EINVAL;
    return PROS_ERR;
}

static const struct vfs_driver usd_driver = {
    .read = usd_read,
    .write = usd_write,
    .close = usd_close,
    .fstat = usd_fstat,
    .isatty = usd_isatty,
    .lseek = usd_lseek,
    .ctl = usd_ctl,
};

static int usd_open(const char *path, int flags, int mode)
{
    (void)mode;
    FRESULT result = vexFileMountSD();
    if (result != FR_OK)
    {
        errno = usd_errno(result);
        return -1;
    }
    int access = flags & O_ACCMODE;
    if (access != O_RDONLY && access != O_WRONLY)
    {
        errno = EINVAL;
        return -1;
    }
    FIL *file = access == O_RDONLY ? vexFileOpen(path, READ_MODE)
                : flags & O_APPEND ? vexFileOpenWrite(path)
                                   : vexFileOpenCreate(path);
    if (file == NULL)
    {
        errno = ENFILE;
        return -1;
    }
    int descriptor = vfs_add_entry(&usd_driver, file);
    if (descriptor < 0)
    {
        vexFileClose(file);
    }
    return descriptor;
}

void usd_initialize(void)
{
    vfs_mount(USD_PREFIX, usd_open);
    vfs_mount(FALLBACK_PREFIX, usd_open);
}
