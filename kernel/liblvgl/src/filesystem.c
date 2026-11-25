/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <stdio.h>

#include "liblvgl/lvgl.h"

#define PATH_BUFFER_SIZE 256

static const char *open_mode(lv_fs_mode_t mode)
{
    switch ((int)mode)
    {
    case LV_FS_MODE_WR:
        return "wb";
    case LV_FS_MODE_RD:
        return "rb";
    case LV_FS_MODE_WR | LV_FS_MODE_RD:
        return "rb+";
    default:
        return "";
    }
}

static void *file_open(lv_fs_drv_t *driver, const char *path, lv_fs_mode_t mode)
{
    (void)driver;
    char full_path[PATH_BUFFER_SIZE];
    lv_snprintf(full_path, sizeof full_path, LV_FS_STDIO_PATH "%s", path);
    return fopen(full_path, open_mode(mode));
}

static lv_fs_res_t file_close(lv_fs_drv_t *driver, void *handle)
{
    (void)driver;
    FILE *file = handle;
    return fclose(file) == 0 ? LV_FS_RES_OK : LV_FS_RES_FS_ERR;
}

static lv_fs_res_t file_read(lv_fs_drv_t *driver, void *handle, void *buffer,
                             uint32_t size, uint32_t *read)
{
    (void)driver;
    FILE *file = handle;
    *read = fread(buffer, 1, size, file);
    return ferror(file) ? LV_FS_RES_FS_ERR : LV_FS_RES_OK;
}

static lv_fs_res_t file_write(lv_fs_drv_t *driver, void *handle,
                              const void *buffer, uint32_t size,
                              uint32_t *written)
{
    (void)driver;
    FILE *file = handle;
    *written = fwrite(buffer, 1, size, file);
    return ferror(file) ? LV_FS_RES_FS_ERR : LV_FS_RES_OK;
}

static lv_fs_res_t file_seek(lv_fs_drv_t *driver, void *handle,
                             uint32_t position, lv_fs_whence_t whence)
{
    (void)driver;
    FILE *file = handle;
    int origin;
    switch (whence)
    {
    case LV_FS_SEEK_SET:
        origin = SEEK_SET;
        break;
    case LV_FS_SEEK_CUR:
        origin = SEEK_CUR;
        break;
    case LV_FS_SEEK_END:
        origin = SEEK_END;
        break;
    default:
        return LV_FS_RES_INV_PARAM;
    }
    return fseek(file, position, origin) == 0 ? LV_FS_RES_OK : LV_FS_RES_FS_ERR;
}

static lv_fs_res_t file_tell(lv_fs_drv_t *driver, void *handle,
                             uint32_t *position)
{
    (void)driver;
    FILE *file = handle;
    long offset = ftell(file);
    if (offset < 0)
    {
        return LV_FS_RES_FS_ERR;
    }
    *position = offset;
    return LV_FS_RES_OK;
}

void lv_fs_stdio_init(void)
{
    lv_fs_drv_t *driver = &LV_GLOBAL_DEFAULT()->stdio_fs_drv;
    lv_fs_drv_init(driver);
    driver->letter = LV_FS_STDIO_LETTER;
    driver->cache_size = LV_FS_STDIO_CACHE_SIZE;
    driver->open_cb = file_open;
    driver->close_cb = file_close;
    driver->read_cb = file_read;
    driver->write_cb = file_write;
    driver->seek_cb = file_seek;
    driver->tell_cb = file_tell;
    lv_fs_drv_register(driver);
}
