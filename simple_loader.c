
// SPDX-License-Identifier: MIT
#include <simple_loader_common.h>
#include <kernel.h>
#include <ps2sdkapi.h>
#include <stdint.h>
#include <string.h>
#include <tamtypes.h>
#include <iopcontrol.h>
#include <iopcontrol_special.h>
#include <sifrpc.h>
#include <loadfile.h>

static void simple_loader_ldr_entrypoint_stack();

static char args_storage[1024];
static simple_loader_loaderinfo_t sg_loaderinfo;

// Modified crt0
// bss zero is skipped, and argument handling removed
static void simple_loader_ldr_entrypoint(void)
{
	// clang-format off
    __asm__ __volatile__(
        // SetupThread
        // Arg0: gp value (NULL since not using small data)
        "move $4, $0" "\n"
        // Arg1: Stack address (at EE scratchpad)
        "move $5, $0" "\n"
        "lui $5, 0x7000" "\n"
        // Arg2: Stack size (16 KB)
        "move $6, $0" "\n"
        "ori $6, $6, 0x4000" "\n"
        // Arg3: args buffer (needs to not be NULL since kernel unconditionally writes argc to it)
        "la     $7, %0          \n"
        // Arg4: root function
        "la     $8, ExitThread  \n"
        "move   $gp, $4         \n"
        "addiu  $3, $0, 60      \n"
        "syscall                \n"
        "move   $sp, $2         \n"
        // Jump to entrypoint that can use stack
        "j      %1           \n"
        : // No output registers
        : "R"(args_storage), "Csy"(simple_loader_ldr_entrypoint_stack));
	// clang-format on
}

extern unsigned int size_ldrsrc;
extern unsigned char ldrsrc[] __attribute__((aligned(16)));

typedef void *(*ldr_getinternalinfo_callback)(void);
#define LDR_ENTRYPOINT_ADDR 0x00084000

static void simple_loader_ldr_entrypoint_stack()
{
	ldr_getinternalinfo_callback cb;

	// Use VU1 data memory as heap
	SetupHeap((void *)0x1100C000, 0x4000);

	FlushCache(0);

	memcpy((void *)LDR_ENTRYPOINT_ADDR, ldrsrc, size_ldrsrc);
	// Use VU0 data memory as storage for loader information
	memcpy((void *)0x11004000, &sg_loaderinfo, sizeof(simple_loader_loaderinfo_t));

	FlushCache(0);
	FlushCache(2);

	cb = (void *)LDR_ENTRYPOINT_ADDR;
	cb();
	// Should be unreachable here
	__builtin_trap();
}

int simple_loader_exec_elf(simple_loader_execinfo_t *execinfo)
{
	simple_loader_arginfo_t *low_arginfo;
	int i;

	if ( execinfo->arginfo.argc == 0 )
		return -1;
	memcpy(&sg_loaderinfo, &(execinfo->loaderinfo), sizeof(simple_loader_loaderinfo_t));
	// Copy argument info to low EE memory (because EE wipes VU0, VU1, or SPR memory before reading it)
	low_arginfo = (void *)0x00088000;
	memcpy((void *)low_arginfo, &(execinfo->arginfo), sizeof(simple_loader_execinfo_t));
	// Relocate the arguments to the new address
	for ( i = 0; i < low_arginfo->argc; i += 1 )
	{
		low_arginfo->argv[i] = (char *)((uiptr)(low_arginfo->argv[i]) + (uiptr)(low_arginfo->payload));
	}
	ExecPS2(&simple_loader_ldr_entrypoint, NULL, 0, NULL);
	return -1;
}

typedef struct osdsys_resource_info_
{
	void *m_name;
	void *m_data;
	u32 m_size;
	u32 m_flags;
} osdsys_resource_info_t;

static const char *g_argv0_name = "rom0:OSDSYS";

extern unsigned int size_region_0x01A00000;
extern unsigned char region_0x01A00000[] __attribute__((aligned(16)));
extern unsigned int size_region_0x00200000;
extern unsigned char region_0x00200000[] __attribute__((aligned(16)));
extern unsigned int size_osdrp_bin;
extern unsigned char osdrp_bin[] __attribute__((aligned(16)));
extern unsigned int size_xdev9_irx;
extern unsigned char xdev9_irx[] __attribute__((aligned(16)));
extern unsigned int size_xdev9serv_irx;
extern unsigned char xdev9serv_irx[] __attribute__((aligned(16)));
extern unsigned int size_resource_sizes;
extern unsigned int resource_sizes[];

int main(int ac, char **av)
{
	char *ptr;
	int i;
	void *last_end_addr;
	simple_loader_execinfo_t execinfo;
	osdsys_resource_info_t *resinfo;

	// Start rebooting the IOP
	while (!SifIopRebootBuffer(&osdrp_bin[0], size_osdrp_bin));
    // NOP out code relating to rebooting the IOP
    // The sceSifSyncIop loop in OSDSYS will be kept
    memset(&region_0x00200000[0xA148], 0, 216);
	// NOP out code relating loading MC update (always SkipMc)
	memset(&region_0x00200000[0xA338], 0, 12);
	// NOP out code relating loading HDD/XFROM update (always SkipHdd)
	memset(&region_0x00200000[0xA364], 0, 8);
	// NOP out code relating to loading resources
	memset(&region_0x00200000[0xA480], 0, 8);
	// NOP out rom0:XDEV9 presence check
	memset(&region_0x00200000[0x9CEC], 0, 8);
	// NOP out rom0:XDEV9 loading code
	memset(&region_0x00200000[0x9C4C], 0, 24);
	// NOP out rom0:XDEV9SERV loading code
	memset(&region_0x00200000[0x9C64], 0, 24);
	// Set failure status
	((u32 *)(&region_0x00200000[0x9CEC]))[0] = 0x00421026; // xor $v0, $v0, $v0
	((u32 *)(&region_0x00200000[0x9C4C]))[0] = 0x00001027; // nor $v0, $zero, $zero
	((u32 *)(&region_0x00200000[0x9C64]))[0] = 0x00001027; // nor $v0, $zero, $zero
	// Set resource information correctly
	resinfo = (void *)&region_0x00200000[0x7D500];
	last_end_addr = NULL;
	for ( i = 0; i < size_resource_sizes; i += 1 )
	{
		resinfo[i].m_size = resource_sizes[i];
		if ( last_end_addr != NULL )
		{
			resinfo[i].m_data = (void *)(((((uiptr)last_end_addr - 1) >> 4) + 1) << 4);
		}
		last_end_addr = (void *)(((u8 *)resinfo[i].m_data) + resinfo[i].m_size);
	}
	// Prepare memory movement and execution
	memset(&execinfo, 0, sizeof(execinfo));
	ptr = execinfo.arginfo.payload;
	execinfo.arginfo.argc = (ac > (sizeof(execinfo.arginfo.argv) / sizeof(execinfo.arginfo.argv[0]))) ? (sizeof(execinfo.arginfo.argv) / sizeof(execinfo.arginfo.argv[0])) : ac;
	for ( i = 0; i < execinfo.arginfo.argc; i += 1 )
	{
		int len;

		// Make pointer relative to payload, so that it can be relocated later
		execinfo.arginfo.argv[i] = (char *)((uiptr)ptr - (uiptr)(execinfo.arginfo.payload));
		len = strlen((i == 0) ? g_argv0_name : av[i]) + 1;
		if ( ((ptr - execinfo.arginfo.payload) + len) > sizeof(execinfo.arginfo.payload) )
		{
			memset(&(execinfo.arginfo), 0, sizeof(execinfo.arginfo));
			ptr = execinfo.arginfo.payload;
			execinfo.arginfo.argc = 1;
			execinfo.arginfo.argv[0] = (char *)((uiptr)ptr - (uiptr)(execinfo.arginfo.payload));
			strcpy(execinfo.arginfo.payload, g_argv0_name);
			break;
		}
		memcpy(ptr, (i == 0) ? g_argv0_name : av[i], len);
		ptr += len;
	}
	execinfo.loaderinfo.items[0].dest_addr = (void *)0x01A00000;
	execinfo.loaderinfo.items[0].src_addr = region_0x01A00000;
	execinfo.loaderinfo.items[0].size = size_region_0x01A00000;
	execinfo.loaderinfo.items[1].dest_addr = (void *)0x00200000;
	execinfo.loaderinfo.items[1].src_addr = region_0x00200000;
	execinfo.loaderinfo.items[1].size = size_region_0x00200000;
	execinfo.loaderinfo.items[2].dest_addr = (void *)0x00200000;
	execinfo.loaderinfo.items[2].src_addr = (void *)NULL;
	execinfo.loaderinfo.items[2].size = 0;
	{
		int ret, id;
		while (!SifIopSync());
		SifInitRpc(0);
		id = SifExecModuleBuffer(xdev9_irx, size_xdev9_irx, 0, NULL, &ret);
		if (id >= 0)
		{
			id = SifExecModuleBuffer(xdev9serv_irx, size_xdev9serv_irx, 0, NULL, &ret);
			if (id >= 0)
			{
				// Set success status
				((u32 *)(&region_0x00200000[0x9CEC]))[0] = 0x00001027; // nor $v0, $zero, $zero
				((u32 *)(&region_0x00200000[0x9C4C]))[0] = 0x00421026; // xor $v0, $v0, $v0
				((u32 *)(&region_0x00200000[0x9C64]))[0] = 0x00421026; // xor $v0, $v0, $v0
			}
		}
		SifExitRpc();
	}
	simple_loader_exec_elf(&execinfo);
	return 0;
}
