/*
	Copyright (c) 2026 NorthernSturgeon
	SPDX-License-Identifier: MPL-2.0

	This Source Code Form is subject to the terms of the Mozilla Public 
	License, v. 2.0. If a copy of the MPL was not distributed with this
	file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include "kernel/physmem.h"
#include "jklib/arena.h"
#include "jklib/console.h"
#include "jklib/crc32.h"
#include "jklib/string.h"
#include "jklib/log.h"

static size_t to_pages(size_t bytes){
	return (bytes>>12) + (bytes&0xfff ? 1 : 0);
}

uint64_t round_to(uint64_t n, uint64_t k){
	return n + (n%k ? k - (n%k) : 0);
}

uint64_t *size_table = NULL;
#define ST_IDX(addr) ((uint64_t)virt_to_phys(addr)>>12)

__export void init_malloc(void* max_address){
	if (size_table) return;

	size_t st_size = to_pages((size_t)max_address >> 9);
	size_table = phys_to_virt(allocate_pages(st_size));

	printf("klib: size table %p, %u pages, %u kB\n", size_table, st_size, st_size << 2);

	//NULLPTR!
	if (!size_table){
		printf("FATAL: not enough memory for size table\n");
		for(;;);
	}

	memset(size_table, 0, st_size*PAGE_SIZE);
	size_table[ST_IDX(size_table)] = st_size;

	if (init_crc32) init_crc32();
}

__export void free(void* ptr){
	if (!ptr) return;

	size_t size = size_table[ST_IDX(ptr)];
	if (!size || ((uintptr_t)ptr % ((intptr_t)size > 0 ? PAGE_SIZE : ARENA_RESOLUTION) != 0)) goto bad_pointer;

	if ((intptr_t)size > 0){
		free_pages(virt_to_phys(ptr), size); //size
		size_table[ST_IDX(ptr)] = 0;
	} else {
		arena_free((AllocatorArena*)size, ptr); //virtual address
	}
	return;
bad_pointer:
	log_error("free: bad pointer\n");
}

__export void* malloc(size_t size){
	if (!size) return NULL;
	if (size < ARENA_THRESHOLD) return arena_allocate(size);

	size = to_pages(size);
	void* ptr = allocate_pages(size);

	if (ptr) {
		size_table[ST_IDX(ptr)] = size;
		ptr = phys_to_virt(ptr);
	}
	return ptr;
}

__export void* calloc(size_t num, size_t size){
	size *= num; // to bytes
	void* ptr = malloc(size);
	if (ptr) memset(ptr, 0, size);
	return ptr;
}

__export void* realloc(void* ptr, size_t size){
	if (!ptr) return malloc(size);

	// zero size (cringe)
	if (!size) {
		free(ptr);
		return NULL;
	}

	size_t old_size = size_table[ST_IDX(ptr)];
	if (!old_size || ((uintptr_t)ptr % ((intptr_t)old_size > 0 ? PAGE_SIZE : ARENA_RESOLUTION) != 0)) goto bad_pointer;

	void* new_ptr;
	if ((intptr_t)old_size > 0){ 
		//old allocation is page allocation
		size_t size_pages = to_pages(size);
		if (size_pages <= old_size){
			if (size_pages < old_size){
				free_pages(virt_to_phys((uint8_t*)ptr + (old_size - size_pages)*4096), old_size - size_pages);
				size_table[ST_IDX(ptr)] = size_pages;
			}
			return ptr;
		}
	} else { 
		//old allocation is arena allocation
		new_ptr = arena_try_reallocate((AllocatorArena*)old_size, ptr, size);
		if (new_ptr) return new_ptr;
		old_size = (arena_sizeofblock(ptr)-1)*ARENA_RESOLUTION;
	}
	// size > old_size
	new_ptr = malloc(size);
	if (new_ptr) {
		memcpy(new_ptr, ptr, UNSAFE_MIN(size, old_size));
		free(ptr);
	}

	return new_ptr;
bad_pointer:
	log_error("realloc: bad pointer\n");
}

/*
	requires alignment_p > 0
	requires size_p > 0
*/
static void* aligned_pages(size_t alignment_p, size_t size_p){
	void* ptr = allocate_pages(size_p + alignment_p - 1);
	if (ptr){
		if (alignment_p == 1) return phys_to_virt(ptr);
		size_t left = 0;
		size_t alignment = alignment_p*PAGE_SIZE; //pages -> bytes
		if ((uintptr_t)ptr % alignment != 0){
			left = (alignment - ((uintptr_t)ptr % alignment))/PAGE_SIZE;
			alignment_p -= left + 1;
			free_pages(ptr, left);
			ptr = (uint8_t*)ptr + left*PAGE_SIZE;
		}
		size_table[ST_IDX(ptr)] = size_p;
		if (alignment_p){
			free_pages((uint8_t*)ptr + size_p*PAGE_SIZE, alignment_p);
		}
		ptr = phys_to_virt(ptr);
	}
	return ptr;
}

__export void* aligned_alloc(size_t alignment, size_t size){
	// size must not be zero
	// alignment must be power of two
	if (!size || !(alignment && !(alignment & (alignment - 1)))) return NULL;
	// fundamental alignment
	if (alignment <= ARENA_RESOLUTION) return malloc(size);

	void* ptr = arena_aligned_allocate(alignment, size);
	if (!ptr) {
		if (alignment < PAGE_SIZE) alignment = PAGE_SIZE;
		return aligned_pages(alignment/PAGE_SIZE, to_pages(size));
	}

	return ptr;
}

__export void* aligned_realloc(void* ptr, size_t alignment, size_t size){
	if (!ptr) return aligned_alloc(alignment, size);

	// zero size (cringe)
	if (!size) {
		free(ptr);
		return NULL;
	}

	// alignment must be power of two
	if (!(alignment && !(alignment & (alignment - 1)))) return NULL;

	size_t old_size = size_table[ST_IDX(ptr)];
	if (!old_size || ((uintptr_t)ptr % ((intptr_t)old_size > 0 ? PAGE_SIZE : ARENA_RESOLUTION) != 0)) goto bad_pointer;

	void* new_ptr;
	if ((uintptr_t)ptr % alignment == 0){
		if ((intptr_t)old_size > 0){ 
			//old allocation is page allocation
			size_t size_pages = to_pages(size);
			if (size_pages <= old_size){
				if (size_pages < old_size){
					free_pages(virt_to_phys((uint8_t*)ptr + (old_size - size_pages)*4096), old_size - size_pages);
					size_table[ST_IDX(ptr)] = size_pages;
				}
				return ptr;
			}
		} else { 
			//old allocation is arena allocation
			new_ptr = arena_try_reallocate((AllocatorArena*)old_size, ptr, size);
			if (new_ptr) return new_ptr;
			old_size = (arena_sizeofblock(ptr)-1)*ARENA_RESOLUTION;
		}
	}
	// size > old_size || wrong alignment
	new_ptr = aligned_alloc(alignment, size);
	if (new_ptr) {
		memcpy(new_ptr, ptr, UNSAFE_MIN(size, old_size));
		free(ptr);
	}

	return new_ptr;
bad_pointer:
	log_error("free: bad pointer\n");
}