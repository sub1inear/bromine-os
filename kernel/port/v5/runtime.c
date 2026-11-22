/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

__attribute__((visibility("hidden"))) void *__dso_handle = &__dso_handle;

void _init(void) {}

void _fini(void) {}

void __sync_synchronize(void) { __atomic_thread_fence(__ATOMIC_SEQ_CST); }
