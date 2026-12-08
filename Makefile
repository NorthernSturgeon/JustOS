#
#	Copyright (c) 2026 NorthernSturgeon
#	SPDX-License-Identifier: MPL-2.0
#
#	This Source Code Form is subject to the terms of the Mozilla Public 
#	License, v. 2.0. If a copy of the MPL was not distributed with this
#	file, You can obtain one at https://mozilla.org/MPL/2.0/.
#

include local.env

# --- Common settings ---

OUT_DIR := build
CC := clang
CFLAGS := -c -I include -nostdlib -ffreestanding -fPIC \
	-fomit-frame-pointer -fno-stack-protector \
	-Wall -Wextra -Werror -fno-plt -ftree-vectorize \
	-fno-asynchronous-unwind-tables -include jklib/types.h \
	-march=x86-64 -std=c23 -fno-strict-aliasing -mstackrealign \
	-O2 -mcmodel=medium -mno-red-zone -fno-semantic-interposition \
	-ftls-model=local-dynamic

OC_FLAGS := --remove-section=.hash --remove-section=.gnu.hash

# --- JKlib inputs ---

JKLIB_DIR := jklib
JKLIB_CFLAGS := $(CFLAGS) -Wno-address-of-packed-member
JKLIB_LDFLAGS := -nostdlib -z relro -z now -h '\JUSTOS\jklib.so' -shared -T $(JKLIB_DIR)/jklib.lds

JKLIB_SOURCES := string.c mem.S atomic.S memory.c \
				console.c font.c arena.c \
				crc32.c 
JKLIB_SOURCES := $(addprefix $(JKLIB_DIR)/,$(JKLIB_SOURCES))

JKLIB_OBJS := $(addprefix $(OUT_DIR)/$(JKLIB_DIR).,$(notdir $(JKLIB_SOURCES)))
JKLIB_OBJS := $(JKLIB_OBJS:.c=.c.o)
JKLIB_OBJS := $(JKLIB_OBJS:.S=.S.o)

# --- Kernel inputs ---

KERNEL_DIR := kernel
KERNEL_CFLAGS := $(CFLAGS) -fvisibility=hidden
KERNEL_LDFLAGS := -nostdlib -z relro -z now --warn-unresolved-symbols -h '\JUSTOS\kernel.elf' -shared --export-dynamic -T $(KERNEL_DIR)/script.lds

KERNEL_SOURCES := header.S kernel.c isr.S video.c \
				physmem.c isr_id.S interrupts.c
KERNEL_SOURCES := $(addprefix $(KERNEL_DIR)/,$(KERNEL_SOURCES))

KERNEL_OBJS := $(addprefix $(OUT_DIR)/$(KERNEL_DIR).,$(notdir $(KERNEL_SOURCES)))
KERNEL_OBJS := $(KERNEL_OBJS:.c=.c.o)
KERNEL_OBJS := $(KERNEL_OBJS:.S=.S.o)

# --- RULES ---

$(OUT_DIR)/jklib.%.c.o: jklib/%.c
	@$(CC) $< $(JKLIB_CFLAGS) -o $@

$(OUT_DIR)/jklib.%.S.o: jklib/%.S
	@as $< -64 -o $@

$(OUT_DIR)/kernel.%.c.o: kernel/%.c
	@$(CC) $< $(KERNEL_CFLAGS) -o $@

$(OUT_DIR)/kernel.%.S.o: kernel/%.S
	@as $< -64 -o $@

.PHONY: all rebuild clear vhdinstall

all: kernel

rebuild: clear all

clear:
	rm -Rf $(OUT_DIR)
	mkdir $(OUT_DIR)
	touch ./$(OUT_DIR)/.gitkeep

jklib: $(JKLIB_OBJS)
	@ld $(JKLIB_OBJS) $(JKLIB_LDFLAGS) -o $(OUT_DIR)/jklib.so
	@objcopy $(OC_FLAGS) $(OUT_DIR)/jklib.so
	@echo jklib.so compiled successfully!

kernel: jklib $(KERNEL_OBJS)
	@ld $(KERNEL_OBJS) $(KERNEL_LDFLAGS) -o $(OUT_DIR)/kernel.elf $(OUT_DIR)/jklib.so
	@objcopy $(OC_FLAGS) $(OUT_DIR)/kernel.elf
	@echo kernel.elf compiled successfully!

vhdinstall:
	losetup --partscan /dev/loop0 ${VHDINSTALLPATH}
	mount /dev/loop0p1 /mnt
	cp $(OUT_DIR)/kernel.elf /mnt/JUSTOS
	cp $(OUT_DIR)/jklib.so /mnt/JUSTOS
	umount /dev/loop0p1
	losetup -d /dev/loop0