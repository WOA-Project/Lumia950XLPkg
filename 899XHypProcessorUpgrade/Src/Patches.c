/** @file
  Lifetime patch records, writable-code restoration and EL1 vector hooks.
**/

#include "Patches.h"
#include "Arch.h"
#include "Memory.h"

static HYP_PATCH Patches[HYP_PATCH_COUNT];
static HYP_U32   PatchCount;
static struct {
  HYP_U64 Pa;
  HYP_U32 Valid;
} VectorBases[HYP_CPU_COUNT];

/**
  Restore a page's original instructions before permitting guest writes.
**/
void HypMakeWritable(HYP_U64 Page)
{
  HYP_U32    Index;
  HYP_PATCH *Patch;

  HypSetPageAccess(Page, S2_READ | XN);

  for (Index = 0; Index < PatchCount; Index++) {
    Patch = &Patches[Index];

    if (Patch->Active && (Patch->Pa & ~PAGE_OFFSET_MASK) == Page) {
      *(volatile HYP_U32 *)Patch->Pa = Patch->Word;
      Patch->Active                  = 0;
    }
  }

  HypSyncCode(Page, HYP_PAGE_SIZE);
  HypSetPageAccess(Page, S2_READ | S2_WRITE | XN);
}

/**
  Replace an instruction with an HVC carrying a lifetime-unique patch index.

  The caller must prevent guest execution while modifying the page and publish
  the new instruction bytes before restoring execute permission.

  @param[in] Pa    Physical address of the instruction.
  @param[in] Kind  VBAR write or synchronous vector-entry patch.
  @param[in] Slot  Vector slot index for a vector patch.

  @return HypOk, HypVectorInstruction or HypPatchExhausted.
**/
static int AddPatch(HYP_U64 Pa, HYP_PATCH_KIND Kind, HYP_U32 Slot)
{
  HYP_U32    Word = *(volatile HYP_U32 *)Pa;
  HYP_U32    Index;
  HYP_PATCH *Patch;

  if ((Word & HVC_ENCODING_MASK) == HVC_ENCODING) {
    Index = (Word >> HVC_IMMEDIATE_SHIFT) & HVC_IMMEDIATE_MASK;

    if (Index >= HYP_PATCH_HVC && Index - HYP_PATCH_HVC < PatchCount) {
      Patch = &Patches[Index - HYP_PATCH_HVC];

      if (Patch->Active && Patch->Pa == Pa && Patch->Kind == Kind)
        return HypOk;

      Word = Patch->Word;
    }
  }

  if (Kind == HypPatchVectorEntry && HypDisplace(Word, 0, 0) != HypOk)
    return HypVectorInstruction;

  if (PatchCount == HYP_PATCH_COUNT)
    return HypPatchExhausted;

  Patch         = &Patches[PatchCount];
  Patch->Pa     = Pa;
  Patch->Word   = Word;
  Patch->Kind   = Kind;
  Patch->Slot   = Slot;
  Patch->Active = 1;

  *(volatile HYP_U32 *)Pa =
      HVC_ENCODING | ((HYP_PATCH_HVC + PatchCount) << HVC_IMMEDIATE_SHIFT);
  PatchCount++;

  return HypOk;
}

/**
  Instrument VBAR writes and rebind copied hooks on an execution-disabled page.
**/
int HypScanPage(HYP_U64 Page)
{
  HYP_U32          Offset;
  HYP_U32          Status;
  HYP_U32          Word;
  const HYP_PATCH *Patch;

  for (Offset = 0; Offset < HYP_PAGE_SIZE; Offset += INSTRUCTION_SIZE) {
    Word = *(volatile HYP_U32 *)(Page + Offset);

    Patch = 0;
    if ((Word & HVC_ENCODING_MASK) == HVC_ENCODING)
      Patch = HypFindPatch((Word >> HVC_IMMEDIATE_SHIFT) & HVC_IMMEDIATE_MASK);

    if (Patch) {
      Status = AddPatch(Page + Offset, Patch->Kind, Patch->Slot);
      if (Status != HypOk)
        return Status;
    }
    else if ((Word & SYSTEM_REGISTER_MASK) == MSR_VBAR_EL1_ENCODING) {
      Status = AddPatch(Page + Offset, HypPatchVbarWrite, 0);
      if (Status != HypOk)
        return Status;
    }
  }

  return HypOk;
}

/**
  Scan code and restore every active vector table sharing this physical page.
**/
static int PrepareExecute(HYP_U64 Page)
{
  HYP_U32 Cpu;
  HYP_U32 Slot;
  HYP_U32 Status;

  HypSetPageAccess(Page, S2_READ | XN);

  Status = HypScanPage(Page);
  if (Status != HypOk)
    return Status;

  for (Cpu = 0; Cpu < HYP_CPU_COUNT; Cpu++) {
    if (!VectorBases[Cpu].Valid ||
        (VectorBases[Cpu].Pa & ~PAGE_OFFSET_MASK) != Page)
      continue;

    for (Slot = 0; Slot < VECTOR_SYNC_COUNT; Slot++) {
      Status = AddPatch(
          VectorBases[Cpu].Pa + Slot * VECTOR_SLOT_SIZE, HypPatchVectorEntry,
          Slot);
      if (Status != HypOk)
        return Status;
    }
  }

  HypSyncCode(Page, HYP_PAGE_SIZE);
  HypSetPageAccess(Page, S2_READ);

  return HypOk;
}

/**
  Retry a stale fetch without revoking another CPU's completed publication.
**/
int HypPrepareExecute(HYP_U64 Page)
{
  HYP_U64 Pte  = HypStage2Descriptor(Page);
  HYP_U64 Mask = DESC_TABLE_OR_PAGE | S2_READ | S2_WRITE | XN;

  if ((Pte & Mask) == (DESC_TABLE_OR_PAGE | S2_READ))
    return HypOk;

  return PrepareExecute(Page);
}

void HypForgetVectors(HYP_U32 Cpu) { VectorBases[Cpu].Valid = 0; }

/**
  Register a CPU's translated vector table and publish all hooks on its page.
**/
int HypHookVectors(HYP_U32 Cpu, HYP_U64 Va)
{
  HYP_U64 Pa;
  int     Status;

  if (Cpu >= HYP_CPU_COUNT)
    return HypBadCpu;
  if (Va & (VECTOR_ALIGNMENT - 1))
    return HypBadState;

  Status = HypTranslate(Va, HypAccessKernel, &Pa);
  if (Status != HypOk)
    return Status;

  if (VectorBases[Cpu].Valid && VectorBases[Cpu].Pa == Pa)
    return HypPrepareExecute(Pa & ~PAGE_OFFSET_MASK);

  VectorBases[Cpu].Pa    = Pa;
  VectorBases[Cpu].Valid = 1;
  return PrepareExecute(Pa & ~PAGE_OFFSET_MASK);
}

/**
  Resolve an HVC immediate without discarding restored, in-flight patches.
**/
const HYP_PATCH *HypFindPatch(HYP_U32 Immediate)
{
  HYP_U32 Index = Immediate - HYP_PATCH_HVC;

  if (Immediate < HYP_PATCH_HVC || Index >= PatchCount)
    return 0;

  return &Patches[Index];
}
