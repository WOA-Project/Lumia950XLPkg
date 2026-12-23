/** @file
  Private EL2 mappings and checked guest-memory translation.

  Calls that change mappings require the global dispatch lock, except for
  initialization before interception is enabled. Translation and permission
  queries are lock-free. Only LDAPR may read declared Device regions.
**/

#ifndef SOC899X_HYP_PROCESSOR_UPGRADE_MEMORY_H
#define SOC899X_HYP_PROCESSOR_UPGRADE_MEMORY_H

#include "ProcessorUpgrade.h"

#define XN (1ULL << 54)
#define S2_READ (1ULL << 6)
#define S2_WRITE (1ULL << 7)
#define PAGE_OFFSET_MASK ((HYP_U64)HYP_PAGE_SIZE - 1)

/* A 4 KiB table contains 512 64-bit descriptors, indexed by nine bits. */
#define PAGE_TABLE_INDEX_BITS 9
#define PAGE_TABLE_ENTRIES (1U << PAGE_TABLE_INDEX_BITS)

/* Four level-1 entries cover 4 GiB; each 4 KiB table has 512 entries. */
#define IPA_BITS 32
#define IPA_LIMIT (1ULL << IPA_BITS)
#define PAGE_SHIFT 12
#define TABLE_INDEX_MASK (PAGE_TABLE_ENTRIES - 1)
#define LEVEL2_SHIFT 21
#define LEVEL1_SHIFT 30
#define ROOT_ENTRY_COUNT (1U << (IPA_BITS - LEVEL1_SHIFT))
#define LEAF_TABLE_COUNT (ROOT_ENTRY_COUNT * PAGE_TABLE_ENTRIES)
#define IDENTITY_PAGE_COUNT (1U << (IPA_BITS - PAGE_SHIFT))

#define DESC_TABLE_OR_PAGE 3ULL
#define DESC_BLOCK 1ULL
#define DESC_ACCESS_FLAG (1ULL << 10)
#define DESC_INNER_SHAREABLE (3ULL << 8)
#define DESC_OUTER_SHAREABLE (2ULL << 8)
#define DESC_READ_ONLY (1ULL << 7)
#define S2_MEMATTR_NORMAL_WB (15ULL << 2)
#define S2_MEMATTR_DEVICE_NGNRNE (0ULL << 2)

/* MAIR_EL2[0] = WB, [1] = Device-nGnRE, [2] = NC, [3] = Device-nGnRnE. */
#define S1_ATTR_NORMAL (0ULL << 2)
#define S1_ATTR_DEVICE (1ULL << 2)
#define S1_NORMAL_BLOCK                                                        \
  (DESC_BLOCK | S1_ATTR_NORMAL | DESC_ACCESS_FLAG | DESC_INNER_SHAREABLE)
#define S1_DEVICE_BLOCK (DESC_BLOCK | S1_ATTR_DEVICE | DESC_ACCESS_FLAG | XN)
#define S1_NONCACHEABLE_PAGE                                                   \
  (DESC_TABLE_OR_PAGE | (2ULL << 2) | DESC_ACCESS_FLAG |                       \
   DESC_INNER_SHAREABLE | XN)
#define S1_NONCACHEABLE_READ_PAGE (S1_NONCACHEABLE_PAGE | DESC_READ_ONLY)
#define S1_DEVICE_READ_PAGE                                                    \
  (DESC_TABLE_OR_PAGE | (3ULL << 2) | DESC_ACCESS_FLAG |                       \
   DESC_OUTER_SHAREABLE | DESC_READ_ONLY | XN)
#define EL2_STORE_BASE SOC899X_DDR_HOLE_BASE
#define EL2_STORE_PAGE_COUNT 2U
#define S2_NORMAL_PAGE                                                         \
  (DESC_TABLE_OR_PAGE | S2_MEMATTR_NORMAL_WB | DESC_INNER_SHAREABLE |          \
   DESC_ACCESS_FLAG)
#define S2_DEVICE_PAGE                                                         \
  (DESC_TABLE_OR_PAGE | S2_MEMATTR_DEVICE_NGNRNE | DESC_ACCESS_FLAG |          \
   S2_READ | S2_WRITE | XN)

#define EL2_DEVICE_BASE SOC899X_DEVICE_BASE

enum {
  HypAccessKernel       = 0,
  HypAccessUser         = 1U << 0,
  HypAccessWrite        = 1U << 1,
  HypAccessNormal       = 1U << 2,
  HypAccessNonCacheable = 1U << 3,
  HypAccessDeviceRead   = 1U << 4
};

enum { MemoryNever, MemoryRam, MemoryReclaimed, MemoryDevice };

typedef struct {
  HYP_U64 Base;
  HYP_U64 Length;
  HYP_U32 Policy;
} HYP_PHYSICAL_REGION;

/* Permanent exclusions remain absent from the sorted eligibility table. */
#define HYP_REGION_Never(Base, Size)
#define HYP_REGION_Ram(Base, Size) {Base, Size, MemoryRam},
#define HYP_REGION_Reclaimed(Base, Size) {Base, Size, MemoryReclaimed},
#define HYP_REGION_Device(Base, Size) {Base, Size, MemoryDevice},
#define HYP_MEMORY_REGION(Name, Base, Size, Policy)                            \
  HYP_REGION_##Policy(Base, Size)

/* Stage-2 bits 58:55 are ignored by hardware: cache each page's policy there so
   eligibility needs no region search. RAM and reclaimed RAM share one flag. */
#define S2_SOFTWARE_SHIFT 55
#define S2_SOFTWARE_MASK (7ULL << S2_SOFTWARE_SHIFT)
#define S2_SOFTWARE_RAM (4ULL << S2_SOFTWARE_SHIFT)
#define S2_SOFTWARE_POLICY(Policy)                                             \
  (((HYP_U64)(Policy) << S2_SOFTWARE_SHIFT) |                                  \
   ((Policy) == MemoryRam || (Policy) == MemoryReclaimed ? S2_SOFTWARE_RAM     \
                                                         : 0))
#define S2_POLICY(Pte) ((int)(((Pte) >> S2_SOFTWARE_SHIFT) & 3))

/* Leaf descriptors are contiguous and indexed directly by page number. */
extern HYP_U64 HypStage2L3[LEAF_TABLE_COUNT][PAGE_TABLE_ENTRIES];

/* Assembly-visible translation-table roots. */
extern HYP_U64 HypStage1[PAGE_TABLE_ENTRIES];
extern HYP_U64 HypStage2[PAGE_TABLE_ENTRIES];

/**
  Build both translation-table sets in the zeroed payload region.
**/
void HypInitializeMemory(void);

/**
  Publish stage-2 changes and invalidate guest translations on all CPUs.
**/
void HypInvalidateStage2(void);

/**
  Clean Length instruction bytes at physical Pa and invalidate shared I-caches.
**/
void HypSyncCode(HYP_U64 Pa, HYP_U64 Length);

/**
  Map a checked native-store operand through a temporary Normal NC alias.

  Requires the dispatch lock, Slot < EL2_STORE_PAGE_COUNT, a validated RAM Pa,
  and HypMakeWritable having published any restored instructions to PoC.
  Returns an EL2 virtual address preserving Pa's page offset.
**/
HYP_U64 HypMapNonCacheable(HYP_U32 Slot, HYP_U64 Pa);

/**
  Complete NC writes, discard WB aliases and remove an active temporary slot.
**/
void HypUnmapNonCacheable(HYP_U32 Slot);

/**
  Map a validated LDAPR operand as read-only and XN in slot zero.

  NonCacheable selects Normal NC; otherwise selects Device-nGnRnE.
  Requires the dispatch lock and successful HypTranslate with the matching
  memory-type flag. Reads bypass the WB identity alias without modifying it.
**/
HYP_U64 HypMapReadAlias(HYP_U64 Pa, int NonCacheable);

/**
  Complete the read and remove its temporary alias on all CPUs.
**/
void HypUnmapReadAlias(void);

/**
  Set S2_READ/S2_WRITE/XN permissions for a page-aligned RAM address.

  Publishes the descriptor and invalidates guest translations.
**/
void HypSetPageAccess(HYP_U64 Page, HYP_U64 Permissions);

/**
  Add execute permission to a page, invalidating only this CPU's guest translations.

  Another CPU can take one more instruction fault from a stale XN TLB entry;
  HypPrepareExecute then calls HypInvalidateStage2Local and retries. Never use
  this to grant write access or to remove a permission.
**/
void HypGrantPageAccess(HYP_U64 Page, HYP_U64 Permissions);

/**
  Discard this CPU's stale guest translations after a spurious fault.
**/
void HypInvalidateStage2Local(void);

/**
  Test stage-2 write permission for a validated physical RAM address.
**/
int HypIsPageWritable(HYP_U64 Pa);

/**
  Read a stage-2 descriptor for diagnostics; zero for addresses beyond 4 GiB.
**/
HYP_U64 HypStage2Descriptor(HYP_U64 Pa);

/**
  Perform stage-1 translation only, without approving a physical RAM access.

  Used to report faulting addresses outside the emulation whitelist. Callers
  must not dereference Pa without separately validating its physical range.
  PAR_EL1 retains the AT result; Pa is valid only on HypOk.
**/
int HypTranslateAddress(HYP_U64 Va, HYP_U32 Access, HYP_U64 *Pa);

/**
  Translate a guest address using HypAccess flags; the default is an EL1 read.

  Subsystem-reserved DDR requires Normal WB even for instruction/vector reads.
  HypAccessNonCacheable additionally permits Normal NC for checked native
  stores and LDAPR; callers preserve that type through HypMapNonCacheable
  or a read-only HypMapReadAlias.
  HypAccessDeviceRead additionally permits read-only Device mappings of MMIO
  regions declared by the UEFI map, accessed only through HypMapReadAlias.

  @param[in]  Va      Guest virtual address.
  @param[in]  Access  Required privilege, write and memory-type flags.
  @param[out] Pa      Validated physical address, valid only on success.

  @return HypOk, HypTranslation or HypNotRam. PAR_EL1 retains the AT result.
**/
int HypTranslate(HYP_U64 Va, HYP_U32 Access, HYP_U64 *Pa);

#endif
