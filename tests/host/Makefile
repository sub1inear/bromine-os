# This Source Code Form is subject to the terms of the Mozilla Public
# License, v. 2.0. If a copy of the MPL was not distributed with this
# file, You can obtain one at https://mozilla.org/MPL/2.0/.

CC=clang
KERNEL=../../kernel
OUT=../../build/tests/host
CFLAGS=-std=gnu2x -O1 -g -Wall -Wextra -I$(KERNEL)/include -fno-sanitize-recover=all -fsanitize=address,undefined
SEEDS=1 2 3

.PHONY: test
test: $(OUT)/cobs
	for seed in $(SEEDS); do $(OUT)/cobs $$seed || exit 1; done

$(OUT)/cobs: cobs.c $(KERNEL)/src/common/cobs.c $(KERNEL)/include/common/cobs.h
	mkdir -p $(OUT)
	$(CC) $(CFLAGS) -o $@ cobs.c $(KERNEL)/src/common/cobs.c
