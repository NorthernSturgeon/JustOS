/*
	Copyright (c) 2026 NorthernSturgeon
	SPDX-License-Identifier: MPL-2.0

	This Source Code Form is subject to the terms of the Mozilla Public 
	License, v. 2.0. If a copy of the MPL was not distributed with this
	file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#ifndef __PHYSMEM_H__
#define __PHYSMEM_H__

#ifdef __cplusplus
extern "C" {
#endif

//                        BADPOINTERBADPTR
#define BAD_POINTER     0xBAD90187E2BAD972
#define EFI_BAD_POINTER 0xFBFBFBFBFBFBFBFB
#define memmask         0xFFFF800000000000ull

typedef struct {
	uint64_t key;
	uint64_t value;
} KASLREntry;

extern void* phys_to_virt(void* ptr) __pure_fn;
extern void* virt_to_phys(void* ptr) __pure_fn;
 
#ifndef __E820_H__
#define __E820_H__

typedef struct __packed{
	uint64_t base;
	uint64_t lenght;
	uint32_t type;
	uint32_t attr;
} e820_entry_t;

#define E820_TYPE_USABLE 1
#define E820_TYPE_RESERVED 2
#define E820_TYPE_ACPI_RECLAIM 3
#define E820_TYPE_ACPI_NVS 4
#define E820_TYPE_UNUSABLE 5

#define E820_ATTR_ACPI30_NV 0x2

#endif

extern e820_entry_t *e820;
extern size_t e820_len;

//global occupied region list
typedef struct{
	uint64_t *list;
	uint64_t lenght;
	uint64_t rwlock;
} gorl_t;

extern gorl_t gorl;

extern void init_mm();
extern void* allocate_pages(size_t size);
extern void free_pages(void* ptr, size_t size);

#ifdef __cplusplus
}
#endif

#endif