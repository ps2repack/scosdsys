
// SPDX-License-Identifier: MIT
#ifndef __SIMPLE_LOADER_COMMON_H__
#define __SIMPLE_LOADER_COMMON_H__

#include <tamtypes.h>

#define SIMPLE_LOADER_MAX_PROGRAM_HEADERS 32

// dest_addr != 0, src_addr != 0, size != 0: move
// dest_addr != 0, src_addr == 0, size != 0: zero
// dest_addr != 0, size == 0: exec
typedef struct simple_loader_loaderinfo_item_
{
	void *dest_addr;
	void *src_addr;
	u32 size;
} simple_loader_loaderinfo_item_t;

#define SIMPLE_LOADER_MAX_LOADERINFO_ITEMS (SIMPLE_LOADER_MAX_PROGRAM_HEADERS + 3)

typedef struct simple_loader_loaderinfo_
{
	simple_loader_loaderinfo_item_t items[SIMPLE_LOADER_MAX_LOADERINFO_ITEMS];
} simple_loader_loaderinfo_t;

typedef struct simple_loader_arginfo_
{
	int argc;
	char *argv[16];
	char payload[256];
} simple_loader_arginfo_t;

typedef struct simple_loader_execinfo_
{
	simple_loader_arginfo_t arginfo;
	simple_loader_loaderinfo_t loaderinfo;
} simple_loader_execinfo_t;

#endif
