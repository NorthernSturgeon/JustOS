/*
	Copyright (c) 2026 NorthernSturgeon
	SPDX-License-Identifier: MPL-2.0

	This Source Code Form is subject to the terms of the Mozilla Public 
	License, v. 2.0. If a copy of the MPL was not distributed with this
	file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#ifndef __TYPES_H__
#define __TYPES_H__

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#define asm __asm__

typedef uint8_t* voidptr; ///< do not use

#define __export __attribute__((visibility("default")))
#define __always_inline __attribute__((always_inline))
#define __noinline __attribute__((noinline))
#define __packed __attribute__((__packed__))
#define __naked __attribute__((naked))
#define __pure_fn  __attribute__((pure))
#define __purest_fn  __attribute__((const))

#ifndef __clang__
#define __novector __attribute__((optimize("no-tree-vectorize")))
#else
#define __novector __attribute__((target("no-sse,no-sse2")))
#endif

#define PAGE_SIZE 4096

#define OPT_BARRIER() asm volatile ("" ::: "memory")

#define UNSAFE_MIN(__a, __b) ((__a) < (__b) ? (__a) : (__b))
#define UNSAFE_MAX(__a, __b) ((__a) > (__b) ? (__a) : (__b))

#endif