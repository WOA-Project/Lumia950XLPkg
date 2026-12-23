/** @file
  899X HYP-Based Processor Upgrade: shared resident and firmware-consumer ABI.

  Fixed-width types keep the resident code independent of EDK2 headers.

  HYP_FRAME must retain the layout consumed by Entry.S.
**/

#ifndef SOC899X_HYP_PROCESSOR_UPGRADE_H
#define SOC899X_HYP_PROCESSOR_UPGRADE_H

#include "Atomic.h"
#include "DeviceMemoryMap.h"
#include "Frame.h"
#include "Topology.h"
#include "Types.h"

#define HYP_PROCESSOR_UPGRADE_NAME "899X HYP-Based Processor Upgrade"

#define HYP_BASE SOC899X_UPGRADE_BASE
#define HYP_LIMIT SOC899X_UPGRADE_LIMIT
#define HYP_SHIM (SOC899X_STOCK_HYP_BASE + 0x8820)
#define HYP_RETURN_SHIM (SOC899X_STOCK_HYP_BASE + 0x88A0)
#define HYP_PAGE_SIZE 4096
#define HYP_CPU_COUNT SOC899X_CPU_COUNT
#define HYP_PATCH_COUNT 16384
#define HYP_START_HVC 0x4C53
#define HYP_PATCH_HVC 0x8000

#define DISPLAY_RESERVED_BASE SOC899X_FRAMEBUFFER_BASE
#define DISPLAY_RESERVED_LIMIT                                                 \
  (SOC899X_FRAMEBUFFER_BASE + SOC899X_FRAMEBUFFER_SIZE)
#define DISPLAY_BYTES_PER_PIXEL 4
#define DISPLAY_MIN_WIDTH 640
#define DISPLAY_MIN_HEIGHT 768

typedef struct {
  HYP_U64 Base;
  HYP_U32 Width;
  HYP_U32 Height;
} HYP_DISPLAY_CONFIG;

/* Status values are part of the debugger and firmware-consumer ABI. */
enum {
  HypOk,
  HypUnknown,
  HypAlignment,
  HypTranslation,
  HypNotRam,
  HypPatchExhausted,
  HypVectorInstruction,
  HypUnexpectedAbort,
  HypExistingStage2,
  HypBadPatch,
  HypBadCpu,
  HypAarch32,
  HypBadState,
  HypRepeatedFault,
  HypEl2Exception,
  HypLockTimeout,
  /* Internal: retry under the global lock; never recorded or reported. */
  HypLockRequired
};

typedef struct {
  HYP_U32 Op;
  HYP_U32 Bytes;
  HYP_U32 Rs;
  HYP_U32 Rt;
  HYP_U32 Rn;
  HYP_U32 Polynomial;
} HYP_INSTRUCTION;

/* Per-CPU diagnostic layout consumed by the debugger and fatal panel. Slots are
   cache-line aligned (256-byte stride): every trap updates its own counters. */
typedef struct __attribute__((aligned(64))) {
  HYP_U64 Entries;
  HYP_U64 Executions;
  HYP_U64 Writes;
  HYP_U64 Vectors;
  HYP_U64 Emulated;
  HYP_U64 Declined;
  HYP_U64 IdReads;
  HYP_U64 Status;
  HYP_U64 Pc;
  HYP_U64 Instruction;
  HYP_U64 Esr;
  HYP_U64 Far;
  HYP_U64 GuestPc;
  HYP_U64 GuestPstate;
  HYP_U64 Isar0;
  HYP_U64 Isar1;
  HYP_U64 LastFaultPc;
  HYP_U64 LastFaultPage;
  HYP_U64 LastFaultClass;
  HYP_U64 RepeatedFaults;
  HYP_U64 FaultPa;
  HYP_U64 FaultPar;
  HYP_U64 FaultPte;
  HYP_U64 FaultHpfar;
  HYP_U64 ActivePc;
  HYP_U64 ActiveEsr;
  /* Fatal patch and lock reports share the final three panel rows. */
  union {
    struct {
      HYP_U64 LockOwner;
      HYP_U64 LockOwnerPc;
      HYP_U64 LockOwnerEsr;
    };
    struct {
      HYP_U64 PatchSourcePa;
      HYP_U64 PatchMemoryWord;
      HYP_U64 PatchCheck;
    };
  };
} HYP_CPU_LOG;

/**
  Decode a supported instruction without accessing memory.

  Instruction is valid only when HypOk is returned.
**/
int HypDecode(HYP_U32 Word, HYP_INSTRUCTION *Instruction);

/**
  Emulate one instruction using the faulting context's PSTATE and saved frame.

  Guest results are committed only after successful operand validation.
**/
int HypEmulate(HYP_U32 Word, HYP_FRAME *Frame, HYP_U64 Pstate);

/**
  Complete a supported native store under the runtime lock.

  Validate every destination page before modifying memory or the saved frame.
  Unsupported forms return a status for the runtime's fatal diagnostics.
**/
int HypStoreInstruction(HYP_FRAME *Frame, HYP_U64 FaultPa, HYP_U32 Word);

/**
  Execute a displaced vector prologue, or validate it when Frame is NULL.

  Pc is the original guest instruction address, not the bridge's return PC.
**/
int HypDisplace(HYP_U32 Word, HYP_FRAME *Frame, HYP_U64 Pc);

/**
  Read the register selected by a supported displaced MRS instruction.

  Runtime and host tests provide their own implementations of this callback.
**/
int HypVectorRead(HYP_U32 Word, HYP_U64 *Value);

/**
  Store a vector's register pair through checked guest write translations.
**/
int HypVectorStore(HYP_U64 Address, HYP_U64 First, HYP_U64 Second);

/**
  Read a saved integer register, treating register 31 as ZR rather than SP.
**/
HYP_U64 HypReadRegister(const HYP_FRAME *Frame, HYP_U32 Register);

/**
  Write a saved integer register, discarding writes to ZR.
**/
void HypWriteRegister(HYP_FRAME *Frame, HYP_U32 Register, HYP_U64 Value);

/**
  Validate a guest operand and invoke the Armv8.0 atomic/load backend.

  Runtime supplies permission checks and recoverable fault context, returning
  HypLockRequired before any side effect if the dispatch lock is needed. Host tests
  instead restrict accesses to their mapped data page. Old is valid on HypOk.
**/
int HypMemoryAccess(
    const HYP_INSTRUCTION *Instruction, HYP_U64 Address,
    const HYP_U64 Compare[2], const HYP_U64 Value[2], HYP_U64 Old[2]);

/**
  Perform an atomic operation using only Armv8.0 loads and exclusive stores.

  Called with a validated, naturally aligned EL2 operand address. Atomic
  read-modify-write operations require Normal WB RAM; HypLdapr may instead
  use a temporary read-only Normal NC or Device alias.
  Acquire/release ordering is used even for weaker guest instruction variants.

  @param[in]  Address   Validated identity mapping or temporary read alias.
  @param[in]  Bytes     Width of each lane: 1, 2, 4 or 8 bytes.
  @param[in]  Op        Decoded atomic operation or HypLdapr.
  @param[in]  Compare0  First expected lane for CAS/CASP.
  @param[in]  Compare1  Second expected lane for CASP.
  @param[in]  Value0    First replacement lane or arithmetic/bitwise operand.
  @param[in]  Value1    Second replacement lane for CASP.
  @param[out] Old       Original lanes, with an unused second lane set to zero.
**/
void HypAtomic(
    HYP_U64 Address, HYP_U32 Bytes, HYP_U32 Op, HYP_U64 Compare0,
    HYP_U64 Compare1, HYP_U64 Value0, HYP_U64 Value1, HYP_U64 Old[2]);

/**
  Initialize the zeroed payload before enabling interception on any CPU.
**/
void HypInitialize(void);

/**
  Dispatch a saved EL2 frame, taking the global runtime lock only for operations
  that change patches, stage-2 permissions or shared EL2 aliases.

  Return one to resume the updated frame, or zero to chain to stock HYP.
**/
HYP_U64 HypDispatch(HYP_FRAME *Frame);

#endif
