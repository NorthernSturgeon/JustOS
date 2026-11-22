#ifndef __BL_KASLR_H__
#define __BL_KASLR_H__

#include "bootloader.h"

typedef struct {
	size_t entries;
	size_t capacity;
	uint64_t *edges_list;
} KASLREdges;

typedef struct {
	uint64_t key;
	uint64_t value;
} KASLREntry;

extern void kaslr_init();
extern void kaslr_add(uint64_t address);
extern UINT64 kaslr_finalize(boot_info_t *btinfo, KASLREntry *stack, UINT64 max_address);

#endif