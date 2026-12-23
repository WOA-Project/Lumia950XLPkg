/** @file
  Guest instruction patching and EL1 vector instrumentation.

  Calls that install or restore patches require the global dispatch lock.
  HypFindPatch and HypIsCurrentVector are lock-free. Patch storage remains private
  to Patches.c; returned records are read-only and never reused.
**/

#ifndef SOC899X_HYP_PROCESSOR_UPGRADE_PATCHES_H
#define SOC899X_HYP_PROCESSOR_UPGRADE_PATCHES_H

#include "ProcessorUpgrade.h"

/* Each EL/SP group has four 128-byte entries; synchronous entry is first. */
#define VECTOR_ENTRY_SIZE 128
#define VECTOR_SLOT_SIZE (4 * VECTOR_ENTRY_SIZE)
#define VECTOR_ALIGNMENT (4 * VECTOR_SLOT_SIZE)

/* Current EL with SP0, current EL with SPx, and lower EL in AArch64 state. */
#define VECTOR_SYNC_COUNT 3

typedef enum { HypPatchVbarWrite = 1, HypPatchVectorEntry } HYP_PATCH_KIND;

typedef struct {
  HYP_U64        Pa;
  HYP_U32        Word;
  HYP_PATCH_KIND Kind;
  HYP_U32        Active;
  HYP_U32        Slot;
} HYP_PATCH;

/**
  Restore a RAM page's original instructions before permitting guest writes.

  @param[in] Page  Page-aligned physical RAM address.
**/
void HypMakeWritable(HYP_U64 Page);

/**
  Instrument VBAR writes and rebind copied hooks on an execution-disabled page.

  The caller must publish instruction bytes before restoring execute access.

  @param[in] Page  Page-aligned physical RAM address.

  @return HypOk or the first patch-installation failure.
**/
int HypScanPage(HYP_U64 Page);

/**
  Publish code and every registered CPU's vector hooks before execution.

  Already-published executable pages are unchanged. Register new vector tables
  through HypHookVectors even when their page is already executable.
**/
int HypPrepareExecute(HYP_U64 Page);

/**
  Forget a CPU's previous vector table when its HYP context restarts.
**/
void HypForgetVectors(HYP_U32 Cpu);

/**
  Instrument a 2 KiB-aligned EL1 vector table's three synchronous entries.

  @param[in] Cpu CPU slot owning the current vector table.
  @param[in] Va  Guest virtual address of the vector table.

  @return HypOk or an alignment, translation or patch-installation status.
**/
int HypHookVectors(HYP_U32 Cpu, HYP_U64 Va);

/**
  Test whether a patch instruments this CPU's own registered vector table.

  Only the owning CPU may call this; it never reads guest memory.
**/
int HypIsCurrentVector(HYP_U32 Cpu, const HYP_PATCH *Patch);

/**
  Look up the lifetime record identified by an HVC immediate.

  Restored/inactive patches remain valid for in-flight HVCs.

  @return A read-only record, or NULL for an HVC not owned by the payload.
**/
const HYP_PATCH *HypFindPatch(HYP_U32 Immediate);

#endif
