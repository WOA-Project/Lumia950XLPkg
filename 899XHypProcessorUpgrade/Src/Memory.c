/** @file
  Private EL2 translation tables, stage-2 permissions and guest translation.
**/

#include "Memory.h"
#include "Arch.h"

HYP_U64 HypStage1[PAGE_TABLE_ENTRIES] __attribute__((aligned(HYP_PAGE_SIZE)));
static HYP_U64 HypStage1L2[ROOT_ENTRY_COUNT][PAGE_TABLE_ENTRIES]
    __attribute__((aligned(HYP_PAGE_SIZE)));
static HYP_U64 HypStorePages[PAGE_TABLE_ENTRIES]
    __attribute__((aligned(HYP_PAGE_SIZE)));

HYP_U64 HypStage2[PAGE_TABLE_ENTRIES] __attribute__((aligned(HYP_PAGE_SIZE)));
static HYP_U64 HypStage2L2[ROOT_ENTRY_COUNT][PAGE_TABLE_ENTRIES]
    __attribute__((aligned(HYP_PAGE_SIZE)));
static HYP_U64 HypStage2L3[LEAF_TABLE_COUNT][PAGE_TABLE_ENTRIES]
    __attribute__((aligned(HYP_PAGE_SIZE)));

static const HYP_PHYSICAL_REGION PhysicalRegions[] = {
    SOC899X_DEVICE_MEMORY_REGIONS(HYP_MEMORY_REGION)};

/**
  Find the map-derived policy, excluding permanent firmware holes.
**/
static int MemoryPolicy(HYP_U64 Pa)
{
  HYP_U32 First = 0;
  HYP_U32 Limit = sizeof(PhysicalRegions) / sizeof(PhysicalRegions[0]);
  HYP_U32 Index;

  while (First < Limit) {
    Index = First + (Limit - First) / 2;
    if (Pa < PhysicalRegions[Index].Base)
      Limit = Index;
    else if (Pa - PhysicalRegions[Index].Base >= PhysicalRegions[Index].Length)
      First = Index + 1;
    else
      return PhysicalRegions[Index].Policy;
  }

  return MemoryNever;
}

/**
  Build the private EL2 and guest stage-2 tables in the zeroed payload region.
**/
void HypInitializeMemory(void)
{
  HYP_U64 Pa;
  HYP_U64 Attributes;
  HYP_U32 Index;
  HYP_U32 Group;

  for (Group = 0; Group < ROOT_ENTRY_COUNT; Group++) {
    HypStage1[Group] = (HYP_U64)HypStage1L2[Group] | DESC_TABLE_OR_PAGE;
    HypStage2[Group] = (HYP_U64)HypStage2L2[Group] | DESC_TABLE_OR_PAGE;

    for (Index = 0; Index < PAGE_TABLE_ENTRIES; Index++) {
      Pa = ((HYP_U64)Group << LEVEL1_SHIFT) | ((HYP_U64)Index << LEVEL2_SHIFT);
      Attributes = Pa < EL2_DEVICE_BASE ? S1_NORMAL_BLOCK : S1_DEVICE_BLOCK;

      HypStage1L2[Group][Index] = Pa | Attributes;
      HypStage2L2[Group][Index] =
          (HYP_U64)HypStage2L3[Group * PAGE_TABLE_ENTRIES + Index] |
          DESC_TABLE_OR_PAGE;
    }
  }

  for (Index = 0; Index < PAGE_TABLE_ENTRIES; Index++)
    HypStorePages[Index] = 0;
  HypStage1L2[EL2_STORE_BASE >> LEVEL1_SHIFT]
             [(EL2_STORE_BASE >> LEVEL2_SHIFT) & TABLE_INDEX_MASK] =
                 (HYP_U64)HypStorePages | DESC_TABLE_OR_PAGE;

  for (Index = 0; Index < IDENTITY_PAGE_COUNT; Index++) {
    Pa = (HYP_U64)Index << PAGE_SHIFT;

    if (Pa >= HYP_BASE && Pa < HYP_LIMIT)
      Attributes = 0;
    else if (Pa < EL2_DEVICE_BASE)
      /* Preserve guest Normal mappings of reserved DRAM (e.g. framebuffer).
         Stage-1 Device attributes remain Device after stage-2 combination. */
      Attributes = Pa | S2_NORMAL_PAGE | S2_READ | S2_WRITE | XN;
    else
      Attributes = Pa | S2_DEVICE_PAGE;

    HypStage2L3[Index >> PAGE_TABLE_INDEX_BITS][Index & TABLE_INDEX_MASK] =
        Attributes;
  }
}

/**
  Publish stage-2 changes and invalidate guest translations on all CPUs.
**/
void HypInvalidateStage2(void)
{
  __asm__ volatile("dsb ishst\n"
                   "tlbi vmalls12e1is\n"
                   "dsb ish\n"
                   "isb\n" ::
                       : "memory");
}

/**
  Drop this CPU's guest translations after execute permission was only added.
**/
void HypInvalidateStage2Local(void)
{
  __asm__ volatile("dsb ishst\n"
                   "tlbi vmalls12e1\n"
                   "dsb nsh\n"
                   "isb\n" ::
                       : "memory");
}

/**
  Clean code bytes to PoC and invalidate shared instruction caches.
**/
void HypSyncCode(HYP_U64 Pa, HYP_U64 Length)
{
  HYP_U64 MinimumLine =
      (READ_SYS(ctr_el0) >> CTR_DMINLINE_SHIFT) & CTR_DMINLINE_MASK;
  HYP_U64 LineSize = CTR_WORD_BYTES << MinimumLine;
  HYP_U64 Line;

  for (Line = Pa & ~(LineSize - 1); Line < Pa + Length; Line += LineSize)
    __asm__ volatile("dc cvac, %0" ::"r"(Line) : "memory");

  __asm__ volatile("dsb ish\n"
                   "ic ialluis\n"
                   "dsb ish\n"
                   "isb\n" ::
                       : "memory");
}

static void InvalidateDataPage(HYP_U64 Page)
{
  HYP_U64 LineSize = CTR_WORD_BYTES
                     << ((READ_SYS(ctr_el0) >> CTR_DMINLINE_SHIFT) &
                         CTR_DMINLINE_MASK);
  HYP_U64 Line;

  for (Line = Page; Line < Page + HYP_PAGE_SIZE; Line += LineSize)
    __asm__ volatile("dc ivac, %0" ::"r"(Line) : "memory");
  __asm__ volatile("dsb sy" ::: "memory");
}

static void InvalidateStoreSlot(HYP_U32 Slot)
{
  HYP_U64 Va = (EL2_STORE_BASE + Slot * HYP_PAGE_SIZE) >> PAGE_SHIFT;

  __asm__ volatile("dsb ishst\n"
                   "tlbi vae2is, %0\n"
                   "dsb ish\n"
                   "isb\n" ::"r"(Va)
                   : "memory");
}

HYP_U64 HypMapNonCacheable(HYP_U32 Slot, HYP_U64 Pa)
{
  HYP_U64 Page = Pa & ~PAGE_OFFSET_MASK;

  HypStorePages[Slot] = 0;
  InvalidateStoreSlot(Slot);
  InvalidateDataPage(Page);
  HypStorePages[Slot] = Page | S1_NONCACHEABLE_PAGE;
  __asm__ volatile("dsb ishst\nisb" ::: "memory");
  return EL2_STORE_BASE + Slot * HYP_PAGE_SIZE + (Pa & PAGE_OFFSET_MASK);
}

void HypUnmapNonCacheable(HYP_U32 Slot)
{
  HYP_U64 Page = HypStorePages[Slot] & PAR_ADDRESS_MASK;

  __asm__ volatile("dsb sy" ::: "memory");
  /* Do not retain speculative WB refills across the NC writes. */
  InvalidateDataPage(Page);
  HypStorePages[Slot] = 0;
  InvalidateStoreSlot(Slot);
}

HYP_U64 HypMapReadAlias(HYP_U64 Pa, int NonCacheable)
{
  HypStorePages[0] = 0;
  InvalidateStoreSlot(0);
  HypStorePages[0] =
      (Pa & ~PAGE_OFFSET_MASK) |
      (NonCacheable ? S1_NONCACHEABLE_READ_PAGE : S1_DEVICE_READ_PAGE);
  __asm__ volatile("dsb ishst\nisb" ::: "memory");
  return EL2_STORE_BASE + (Pa & PAGE_OFFSET_MASK);
}

void HypUnmapReadAlias(void)
{
  __asm__ volatile("dsb sy" ::: "memory");
  HypStorePages[0] = 0;
  InvalidateStoreSlot(0);
}

/**
  Locate the stage-2 leaf for a validated physical address below 4 GiB.
**/
static HYP_U64 *Stage2Pte(HYP_U64 Pa)
{
  HYP_U64 TableIndex = Pa >> LEVEL2_SHIFT;
  HYP_U64 PageIndex  = (Pa >> PAGE_SHIFT) & TABLE_INDEX_MASK;

  return &HypStage2L3[TableIndex][PageIndex];
}

/**
  Publish new permissions for a physical RAM page and invalidate guest TLBs.
**/
void HypSetPageAccess(HYP_U64 Page, HYP_U64 Permissions)
{
  *Stage2Pte(Page) = Page | S2_NORMAL_PAGE | Permissions;
  HypInvalidateStage2();
}

/**
  Add execute permission without interrupting the other CPUs' translations.
**/
void HypGrantPageAccess(HYP_U64 Page, HYP_U64 Permissions)
{
  *(volatile HYP_U64 *)Stage2Pte(Page) = Page | S2_NORMAL_PAGE | Permissions;
  HypInvalidateStage2Local();
}

/**
  Test stage-2 write permission without exposing the private leaf table.
**/
int HypIsPageWritable(HYP_U64 Pa)
{
  return (*(volatile HYP_U64 *)Stage2Pte(Pa) & S2_WRITE) != 0;
}

HYP_U64 HypStage2Descriptor(HYP_U64 Pa)
{
  return Pa < IPA_LIMIT ? *Stage2Pte(Pa) : 0;
}

/**
  Translate an access using the guest's stage-1 tables, without a RAM check.

  PAR_EL1 retains the AT result for the caller's fault handling.
**/
int HypTranslateAddress(HYP_U64 Va, HYP_U32 Access, HYP_U64 *Pa)
{
  HYP_U64 Par;

  if (Access & HypAccessUser) {
    if (Access & HypAccessWrite)
      __asm__ volatile("at s1e0w, %0" ::"r"(Va) : "memory");
    else
      __asm__ volatile("at s1e0r, %0" ::"r"(Va) : "memory");
  }
  else {
    if (Access & HypAccessWrite)
      __asm__ volatile("at s1e1w, %0" ::"r"(Va) : "memory");
    else
      __asm__ volatile("at s1e1r, %0" ::"r"(Va) : "memory");
  }

  __asm__ volatile("isb" ::: "memory");

  Par = READ_SYS(par_el1);
  if (Par & PAR_FAULT)
    return HypTranslation;

  *Pa = (Par & PAR_ADDRESS_MASK) | (Va & PAGE_OFFSET_MASK);

  return HypOk;
}

/**
  Validate physical eligibility and preserve the guest's memory-type contract.
**/
int HypTranslate(HYP_U64 Va, HYP_U32 Access, HYP_U64 *Pa)
{
  HYP_U64 Par;
  int     Policy;
  int     Status = HypTranslateAddress(Va, Access, Pa);

  if (Status != HypOk)
    return Status;

  Policy = MemoryPolicy(*Pa);
  if (*Pa >= IPA_LIMIT || Policy == MemoryNever)
    return HypNotRam;

  Par = READ_SYS(par_el1);
  if (Policy == MemoryDevice) {
    if ((Access & (HypAccessDeviceRead | HypAccessWrite)) !=
            HypAccessDeviceRead ||
        ((Par >> PAR_ATTRIBUTE_SHIFT) & PAR_DEVICE_MASK))
      return HypNotRam;
    return HypOk;
  }

  /* Reclaimed DDR must be guest-mapped RAM even for instruction/vector reads.
   */
  if (((Access & (HypAccessNormal | HypAccessNonCacheable)) ||
       Policy == MemoryReclaimed) &&
      (Par >> PAR_ATTRIBUTE_SHIFT) != PAR_NORMAL_WB &&
      (!(Access & HypAccessNonCacheable) ||
       (Par >> PAR_ATTRIBUTE_SHIFT) != PAR_NORMAL_NC))
    return HypNotRam;

  return HypOk;
}
