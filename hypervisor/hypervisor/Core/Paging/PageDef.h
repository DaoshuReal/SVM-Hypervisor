#pragma once
#include <ntifs.h>

#define PFN_TO_PAGE(pfn) (pfn << PAGE_SHIFT)
#define PAGE_TO_PFN(pfn) (pfn >> PAGE_SHIFT)

#pragma warning(disable : 4201)

#pragma pack(push, 1)

typedef union CR3_
{
    ULONG64 Value;
    struct
    {
        ULONG64 Ignored1 : 3;
        ULONG64 WriteThrough : 1;
        ULONG64 CacheDisable : 1;
        ULONG64 Ignored2 : 7;
        ULONG64 Pml4 : 40;
        ULONG64 Reserved : 12;
    };
} PTE_CR3;

typedef union VIRT_ADDR_
{
    ULONG64 Value;
    void* Pointer;
    struct
    {
        ULONG64 Offset : 12;
        ULONG64 PtIndex : 9;
        ULONG64 PdIndex : 9;
        ULONG64 PdptIndex : 9;
        ULONG64 Pml4Index : 9;
        ULONG64 Reserved : 16;
    };
} VIRTUAL_ADDRESS;

typedef union PML4E_
{
    ULONG64 Value;
    struct
    {
        ULONG64 Present : 1;
        ULONG64 Rw : 1;
        ULONG64 User : 1;
        ULONG64 WriteThrough : 1;
        ULONG64 CacheDisable : 1;
        ULONG64 Accessed : 1;
        ULONG64 Ignored1 : 1;
        ULONG64 Reserved1 : 1;
        ULONG64 Ignored2 : 4;
        ULONG64 Pdpt : 40;
        ULONG64 Ignored3 : 11;
        ULONG64 Xd : 1;
    };
} PML4E;

typedef union PDPTE_
{
    ULONG64 Value;
    struct
    {
        ULONG64 Present : 1;
        ULONG64 Rw : 1;
        ULONG64 User : 1;
        ULONG64 WriteThrough : 1;
        ULONG64 CacheDisable : 1;
        ULONG64 Accessed : 1;
        ULONG64 Dirty : 1;
        ULONG64 PageSize : 1;
        ULONG64 Ignored2 : 4;
        ULONG64 Pd : 40;
        ULONG64 Ignored3 : 11;
        ULONG64 Xd : 1;
    };
} PDPTE;

typedef union PDE_
{
    ULONG64 Value;
    struct
    {
        ULONG64 Present : 1;
        ULONG64 Rw : 1;
        ULONG64 User : 1;
        ULONG64 WriteThrough : 1;
        ULONG64 CacheDisable : 1;
        ULONG64 Accessed : 1;
        ULONG64 Dirty : 1;
        ULONG64 PageSize : 1;
        ULONG64 Ignored2 : 4;
        ULONG64 Pt : 40;
        ULONG64 Ignored3 : 11;
        ULONG64 Xd : 1;
    };
} PDE;

typedef union PTE_
{
    ULONG64 Value;
    VIRTUAL_ADDRESS VirtualAddress;
    struct
    {
        ULONG64 Present : 1;
        ULONG64 Rw : 1;
        ULONG64 User : 1;
        ULONG64 WriteThrough : 1;
        ULONG64 CacheDisable : 1;
        ULONG64 Accessed : 1;
        ULONG64 Dirty : 1;
        ULONG64 Pat : 1;
        ULONG64 Global : 1;
        ULONG64 Ignored1 : 3;
        ULONG64 PageFrame : 40;
        ULONG64 Ignored3 : 11;
        ULONG64 Xd : 1;
    };
} PTE;

typedef struct _PAGE_INFO
{
    PVOID VirtualAddress;
    PTE* PageEntry;
    ULONG64 PreviousPageFrame;
    PVOID CopyBuffer;
} PAGE_INFO;

typedef union _ADDRESS_TRANSLATION_HELPER {
    struct {
        UINT64 Offset : 12;
        UINT64 Pt : 9;
        UINT64 Pd : 9;
        UINT64 Pdpt : 9;
        UINT64 Pml4 : 9;
        UINT64 SignExtension : 16;
    } AsIndex;
    UINT64 AsUInt64;
} ADDRESS_TRANSLATION_HELPER;

#pragma pack(pop)
