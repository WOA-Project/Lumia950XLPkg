/** @file
  PrePi installation of the resident payload and checked HYP trampolines.
**/

#ifndef SOC899X_HYP_PROCESSOR_UPGRADE_INSTALL_H
#define SOC899X_HYP_PROCESSOR_UPGRADE_INSTALL_H

#include <Configuration/DeviceMemoryMap.h>

#include "../899XHypProcessorUpgrade/Include/ProcessorUpgrade.h"

#if SILICON_PLATFORM == 8992
#if MEMORY_4GB == 1
#include "../899XHypProcessorUpgrade/Generated/ProcessorUpgrade8992_4GB.h"
#else
#include "../899XHypProcessorUpgrade/Generated/ProcessorUpgrade8992.h"
#endif
#elif SILICON_PLATFORM == 8994
#if MEMORY_4GB == 1
#include "../899XHypProcessorUpgrade/Generated/ProcessorUpgrade8994_4GB.h"
#else
#include "../899XHypProcessorUpgrade/Generated/ProcessorUpgrade8994.h"
#endif
#else
#error 899X HYP-Based Processor Upgrade supports only production 8992/8994
#endif

#define HYP_STOCK_BASE SOC899X_STOCK_HYP_BASE
#define HYP_STOCK_PATCH_LENGTH 0x9000U
#define HYP_STOCK_SYNC64 0x06C08C00U
#define HYP_STOCK_SYNC32 0x06C08E00U
#define HYP_STOCK_ABORT_BRANCH 0x06C08C14U
#define HYP_STOCK_HCR_WRITE 0x06C000E4U
#define HYP_SHIM_CAPACITY 0x60U
#define HYP_INSTRUCTION_BYTES 4U

/* Original STP x30, x0, [sp, #-16]! and MSR HCR_EL2, x4 fingerprints. */
#define HYP_STOCK_SYNC_PROLOGUE 0xA9BF03FEU
#define HYP_STOCK_HCR_INSTRUCTION 0xD51C1104U

#define HYP_BRANCH_ENCODING 0x14000000U
#define HYP_BRANCH_IMMEDIATE_MASK 0x03FFFFFFU
#define HYP_CONDITIONAL_BRANCH_ENCODING 0x54000000U
#define HYP_CONDITIONAL_BRANCH_IMMEDIATE_MASK 0x7FFFFU
#define HYP_CONDITIONAL_BRANCH_IMMEDIATE_SHIFT 5

#if SILICON_PLATFORM == 8992
#define HYP_STOCK_ABORT_HANDLER 0x06C07074U
#else
#define HYP_STOCK_ABORT_HANDLER 0x06C073F4U
#endif

/**
  Encode an AArch64 B between the fixed, aligned, in-range patch locations.

  @param[in] From  Physical address of the branch instruction.
  @param[in] To    Physical address of its destination.

  @return Encoded unconditional branch instruction.
**/
STATIC UINT32 HypBranch(UINTN From, UINTN To)
{
  INT64 Offset = ((INT64)To - (INT64)From) / HYP_INSTRUCTION_BYTES;

  return HYP_BRANCH_ENCODING | ((UINT32)Offset & HYP_BRANCH_IMMEDIATE_MASK);
}

/**
  Validate live HYP, initialize the reserved payload and enable interception.

  Requires the existing PSCI fixup and the platform-wide payload reservation.
  An incompatible HYP fingerprint is reported and stops installation.
**/
STATIC VOID HypProcessorUpgradeInstall(VOID)
{
  UINTN            Index;
  BOOLEAN          ArenaValid = FALSE;
  volatile UINT32 *Entry64    = (VOID *)HYP_STOCK_SYNC64;
  volatile UINT32 *Entry32    = (VOID *)HYP_STOCK_SYNC32;
  volatile UINT32 *Wake       = (VOID *)WAKE_FROM_POWERGATE_PATCH_ADDR;
  VOID (*Initialize)(VOID)    = (VOID (*)(VOID))(UINTN)HYPINITIALIZE_ADDRESS;
  INT64               AbortOffset;
  UINT32              ExpectedAbortBranch;
#if HYP_DIAGNOSTICS
  HYP_DISPLAY_CONFIG *Display = (VOID *)(UINTN)HYPDISPLAYCONFIG_ADDRESS;
#endif

  for (Index = 0; gDeviceMemoryDescriptorEx[Index].Length != 0; Index++) {
    CONST ARM_MEMORY_REGION_DESCRIPTOR_EX *Region =
        &gDeviceMemoryDescriptorEx[Index];

    if (Region->Address == HYP_BASE && Region->Length > HYP_LIMIT - HYP_BASE &&
        Region->HobOption == AddMem &&
        Region->ResourceType == EFI_RESOURCE_SYSTEM_MEMORY &&
        Region->MemoryType == EfiConventionalMemory &&
        Region->ArmAttributes == ARM_MEMORY_REGION_ATTRIBUTE_WRITE_BACK)
      ArenaValid = TRUE;
  }
  if (!ArenaValid) {
    DEBUG(
        (EFI_D_ERROR, HYP_PROCESSOR_UPGRADE_NAME
         ": generated reservation does not match the UEFI map\n"));
    CpuDeadLoop();
  }

  AbortOffset = ((INT64)HYP_STOCK_ABORT_HANDLER - HYP_STOCK_ABORT_BRANCH) /
                HYP_INSTRUCTION_BYTES;
  ExpectedAbortBranch =
      HYP_CONDITIONAL_BRANCH_ENCODING |
      (((UINT32)AbortOffset & HYP_CONDITIONAL_BRANCH_IMMEDIATE_MASK)
       << HYP_CONDITIONAL_BRANCH_IMMEDIATE_SHIFT);

  if (*Entry64 != HYP_STOCK_SYNC_PROLOGUE ||
      *Entry32 != HYP_STOCK_SYNC_PROLOGUE ||
      *(volatile UINT32 *)HYP_STOCK_ABORT_BRANCH != ExpectedAbortBranch ||
      CompareMem(
          (VOID *)Wake, WakeFromPowerGatePatchHandler,
          sizeof(WakeFromPowerGatePatchHandler)) != 0 ||
      *(volatile UINT32 *)HYP_STOCK_HCR_WRITE != HYP_STOCK_HCR_INSTRUCTION) {
    DEBUG(
        (EFI_D_ERROR,
         HYP_PROCESSOR_UPGRADE_NAME ": incompatible entry/wake fingerprint\n"));
    CpuDeadLoop();
  }

  for (Index = 0; Index < HYP_SHIM_CAPACITY; Index += HYP_INSTRUCTION_BYTES) {
    if (*(volatile UINT32 *)(UINTN)(HYP_SHIM + Index) != 0 ||
        *(volatile UINT32 *)(UINTN)(HYP_RETURN_SHIM + Index) != 0) {
      DEBUG(
          (EFI_D_ERROR,
           HYP_PROCESSOR_UPGRADE_NAME ": vector padding is not empty\n"));
      CpuDeadLoop();
    }
  }

  ZeroMem((VOID *)(UINTN)HYP_BASE, HYP_LIMIT - HYP_BASE);
  CopyMem((VOID *)(UINTN)HYP_BASE, HypPayload, sizeof(HypPayload));
  CopyMem((VOID *)(UINTN)HYP_SHIM, HypShim, sizeof(HypShim));
  CopyMem((VOID *)(UINTN)HYP_RETURN_SHIM, HypReturnShim, sizeof(HypReturnShim));
  WriteBackInvalidateDataCacheRange(
      (VOID *)(UINTN)HYP_BASE, HYP_LIMIT - HYP_BASE);
  InvalidateInstructionCacheRange((VOID *)(UINTN)HYP_BASE, sizeof(HypPayload));

  Initialize();

#if HYP_DIAGNOSTICS
  if (FixedPcdGet32(PcdMipiFrameBufferPixelBpp) !=
          DISPLAY_BYTES_PER_PIXEL * 8 ||
      FixedPcdGet32(PcdMipiFrameBufferAddress) != DISPLAY_RESERVED_BASE ||
      FixedPcdGet32(PcdMipiFrameBufferWidth) < DISPLAY_MIN_WIDTH ||
      FixedPcdGet32(PcdMipiFrameBufferHeight) < DISPLAY_MIN_HEIGHT ||
      (UINT64)FixedPcdGet32(PcdMipiFrameBufferWidth) *
              FixedPcdGet32(PcdMipiFrameBufferHeight) *
              DISPLAY_BYTES_PER_PIXEL >
          DISPLAY_RESERVED_LIMIT - DISPLAY_RESERVED_BASE) {
    DEBUG(
        (EFI_D_ERROR,
         HYP_PROCESSOR_UPGRADE_NAME ": unsupported diagnostic framebuffer\n"));
    CpuDeadLoop();
  }

  Display->Base   = FixedPcdGet32(PcdMipiFrameBufferAddress);
  Display->Width  = FixedPcdGet32(PcdMipiFrameBufferWidth);
  Display->Height = FixedPcdGet32(PcdMipiFrameBufferHeight);
#endif

  WriteBackInvalidateDataCacheRange(
      (VOID *)(UINTN)HYP_BASE, HYP_LIMIT - HYP_BASE);

  *Entry64 = HypBranch((UINTN)Entry64, (UINTN)HYPSYNC64_ADDRESS);
  *Entry32 = HypBranch((UINTN)Entry32, (UINTN)HYPSYNC32_ADDRESS);
  *Wake    = HypBranch((UINTN)Wake, (UINTN)HYPWAKE_ADDRESS);

  WriteBackInvalidateDataCacheRange(
      (VOID *)HYP_STOCK_BASE, HYP_STOCK_PATCH_LENGTH);
  InvalidateInstructionCacheRange(
      (VOID *)HYP_STOCK_BASE, HYP_STOCK_PATCH_LENGTH);
  ArmDataSynchronizationBarrier();
  __asm__ volatile("hvc #0x4c53" ::: "memory");
}

/**
  Claim the payload from the conventional allocation produced by MemoryPeim.
  Keep the platform's authoritative resource map unchanged.
**/
STATIC VOID HypProcessorUpgradeReserveMemory(VOID)
{
  EFI_HOB_MEMORY_ALLOCATION *Hob;

  for (Hob = GetFirstHob(EFI_HOB_TYPE_MEMORY_ALLOCATION); Hob != NULL;
       Hob = GetNextHob(EFI_HOB_TYPE_MEMORY_ALLOCATION, GET_NEXT_HOB(Hob))) {
    if (Hob->AllocDescriptor.MemoryBaseAddress == HYP_BASE &&
        Hob->AllocDescriptor.MemoryLength > HYP_LIMIT - HYP_BASE &&
        Hob->AllocDescriptor.MemoryType == EfiConventionalMemory) {
      Hob->AllocDescriptor.MemoryBaseAddress = HYP_LIMIT;
      Hob->AllocDescriptor.MemoryLength -= HYP_LIMIT - HYP_BASE;
      BuildMemoryAllocationHob(
          HYP_BASE, HYP_LIMIT - HYP_BASE, EfiReservedMemoryType);
      return;
    }
  }

  DEBUG(
      (EFI_D_ERROR, HYP_PROCESSOR_UPGRADE_NAME
       ": missing conventional allocation for the payload reservation\n"));
  CpuDeadLoop();
}

#endif
