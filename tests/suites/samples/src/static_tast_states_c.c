/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include "main.h"
#include "pros/apix.h"

#include <stdio.h>

#define STATIC_TASK_WORDS 128

typedef uint32_t task_stack_t;
typedef struct
{
    uint64_t words[STATIC_TASK_WORDS];
} static_task_s_t;
task_t task_create_static(task_fn_t function, void *parameters,
                          uint32_t priority, size_t stack_depth,
                          const char *name, task_stack_t *stack,
                          static_task_s_t *task);

#define opcontrol static_tast_states_c
#include "programs/static_tast_states.c"
