/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include <reent.h>
#include <stdint.h>
#include <stdlib.h>

#include "sections.h"
#include "v5_api.h"

struct code_signature
{
    vcodesig signature;
    uint32_t reserved[4];
};

__attribute__((section(".boot_data"), used, visibility("hidden")))
const struct code_signature boot_code_signature = {
    .signature =
        {
            .magic = V5_SIG_MAGIC,
            .type = V5_SIG_TYPE_USER,
            .owner = V5_SIG_OWNER_PARTNER,
            .options = V5_SIG_OPTIONS_NONE,
        },
};

extern void __sinit(struct _reent *reent);
extern void __libc_init_array(void);
extern int main(void);

static void initialize_stdio(void)
{
    if (_REENT_CLEANUP(_GLOBAL_REENT) == NULL)
    {
        __sinit(_GLOBAL_REENT);
    }
}

__attribute__((noreturn, visibility("hidden"))) void boot_main(void)
{
    sections_clear_bss();
    initialize_stdio();
    __libc_init_array();
    exit(main());
}
