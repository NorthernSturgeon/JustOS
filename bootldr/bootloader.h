#ifndef __BL_MAIN_H__
#define __BL_MAIN_H__

/**
 * \file bootloader.h
 */

#include <efi/efi.h>
#include <efi/efilib.h>

#include "e820.h"
#include "dynlink.h"

/** \brief virtual address structure at address translation on x86-64 */
typedef union{
	UINT64 addr;
	struct{
		UINT64 offset:12;
		UINT64 pt:9;
		UINT64 pd:9;
		UINT64 pdt:9;
		UINT64 pml4:9;
		UINT64 rsv:16;
	} f;
} virt_addr_t;

/** \brief structure of entry in page tables (according to the Intel SDM) */
typedef union{
	UINT64 value;
	struct{
		UINT64 p:1;
		UINT64 rw:1;
		UINT64 us:1;
		UINT64 pwt:1;
		UINT64 pcd:1;
		UINT64 a:1;
		UINT64 d:1;
		UINT64 pat:1;
		UINT64 g:1;
		UINT64 ign:2;
		UINT64 r:1;
		UINT64 addr:36;
		UINT64 rsv:15;
		UINT64 xd:1;
	} f;
} page_entry_t;

/** \brief boot information structure for the JustOS kernel */
typedef struct __attribute__((__packed__)){
	VOID *rtsvcs; ///< pointer to the EfiRuntimeServices
	VOID *acpi_rdsp; ///< pointer to the RSDP
	VOID *stack; ///< pointer to the top of the stack
	UINT64 stack_size; ///< size of the kernel stack (bytes)
	UINT64 kernel_size; ///< size of the kernel image (bytes)
	page_entry_t *ptzone; ///< pointer to page tables=CR3 at kernel start
	UINT64 ptzone_size; ///< total size of page tables
	e820_entry_t *mmap; ///< pointer to E820 memory map
	UINT64 mmap_len; ///< count of entries in the memory map
	loaded_file *files; ///< pointer to an array of `loaded_file` descriptors
	size_t files_cnt; ///< count of the descriptors
	void* splash; ///< pointer to a splash image
	size_t splash_size; ///< size of the splash image (bytes)
	VOID *vram; ///< pointer to a framebuffer
	UINT64 vram_size; ///< size of the framebuffer (bytes)
	UINT16 width;
	UINT16 height;
	UINT16 format; ///< EFI_GRAPHICS_PIXEL_FORMAT
	UINT16 ppl; ///< scanline of the framebuffer
	void *kaslr_v2p;
	void *kaslr_p2v;
	UINT64 kaslr_len;
} boot_info_t;

//#define ErrorCheck(actual, expected, msg) if(actual != expected) {Print(msg);return actual;}

//#define CONV_PTR(p) ((VOID*)(((UINT64)(p))|(0xffff8ull<<44)))
//                                          6456484032241608
extern VOID* virt_to_phys(UINT64 p);
extern VOID* phys_to_virt(UINT64 p);
#define CONV_PTR(p) phys_to_virt((UINT64)(p))

#define STOP() for(;;)

/**
 Setup EfiRuntimeServices support
 If commented, boot_info->rtsvcs will be set to zero
*/
//#define SETVAMAP

/**
 Enables the workaround for a bug in the UEFI firmware
 that causes a system crash when an attempt is made
 to assign a memory type from a range
 reserved for use by OS developers.
*/
#define ovmf_r11337

/** GOP video mode overriding */
//#define CUSTOM_VIDEOMODE 12

/**
 JustOS makes an assumption that the system has less than 2^48
 bytes of RAM; otherwise, address translation will be wrong.
*/
#define MAX_PHY_ADDR 0x00007fffffffffffull

#ifdef ovmf_r11337
#define KERNEL_MEMORY_TYPE EfiLoaderData
#else
#define KERNEL_MEMORY_TYPE 0x80000000
#endif

/** Memory allocated via these macroses will be preserved in the kernel */
#define ALLOC_KPOOL(ptr, size) uefi_call_wrapper(BS->AllocatePool, 3, KERNEL_MEMORY_TYPE, size, ptr)
#define FREE_KPOOL(ptr) uefi_call_wrapper(BS->FreePool, 1, ptr)
#define ALLOC_KPAGES(ptr, size) uefi_call_wrapper(BS->AllocatePages, 4, AllocateAnyPages, KERNEL_MEMORY_TYPE, size, ptr)
#define FREE_KPAGES(ptr, size) uefi_call_wrapper(BS->FreePages, 2, ptr, size)

static inline size_t div_up(size_t a, size_t b) { return (a+b-1)/b; }
#define TO_PAGES(ptr) div_up(ptr, 4096)

/** Macro for indexing into the EfiMemoryMap, which is pointed to by `mmap` variable */
#define MMAP(i) ((EFI_MEMORY_DESCRIPTOR*)((UINT8*)mmap+descsize*i))

#define VALID_DESC(desc) ((desc->Type<EfiMaxMemoryType || desc->Type==KERNEL_MEMORY_TYPE) && desc->NumberOfPages && !(desc->PhysicalStart&4095))
#define PTZONEMEM(desc) ((desc->Type==EfiBootServicesData)||(desc->Type==EfiBootServicesCode)||(desc->Type==EfiConventionalMemory))

//                     6448403224160800
#define PTENTRY_MASK 0x00007ffffffff000ull

#define DFLT_PTE_ATTR 3 // WRITE | PRESENT
#define GET_PTE(addr) ((page_entry_t*)(((UINT64)(addr))&PTENTRY_MASK))
#define SET_PTE(addr, attr) ((((UINT64)(addr))&PTENTRY_MASK)|(attr))

extern __attribute__((noreturn)) VOID Fatality(UINT32 code, UINT32 subcode);
extern UINTN ReadFile(EFI_FILE_HANDLE fileDir, CHAR16 *filename, VOID** buffer, UINTN addend);
extern VOID FileDestructor(VOID* file, UINTN filesz);

#endif