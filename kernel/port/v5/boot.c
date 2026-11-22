/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <reent.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "v5_api.h"

struct code_signature
{
    vcodesig signature;
    uint32_t reserved[4];
};

__attribute__((section(".boot_data"), used))
const struct code_signature v5_code_signature = {
    .signature =
        {
            .magic = V5_SIG_MAGIC,
            .type = V5_SIG_TYPE_USER,
            .owner = V5_SIG_OWNER_PARTNER,
            .options = V5_SIG_OPTIONS_NONE,
        },
};

extern uint8_t __sbss_start[], __sbss_end[];
extern uint8_t __bss_start[], __bss_end[];

extern void __sinit(struct _reent *reent);
extern void __libc_init_array(void);
extern int main(void);

__attribute__((visibility("hidden"))) void *__dso_handle = &__dso_handle;

void _init(void) {}

void _fini(void) {}

static void clear_bss(void)
{
    memset(__sbss_start, 0, (size_t)(__sbss_end - __sbss_start));
    memset(__bss_start, 0, (size_t)(__bss_end - __bss_start));
}

static void initialize_stdio(void)
{
    if (_REENT_CLEANUP(_GLOBAL_REENT) == NULL)
    {
        __sinit(_GLOBAL_REENT);
    }
}

__attribute__((noreturn)) void boot_main(void)
{
    clear_bss();
    initialize_stdio();
    __libc_init_array();
    exit(main());
}
