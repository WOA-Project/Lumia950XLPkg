/** @file
  Resident EL2 exception dispatch, diagnostics and emulation callbacks.

  Patch, stage-2 and shared-alias updates execute under the global runtime lock.
  ID reads, displaced vector entries and Normal WB emulation use only per-CPU
  state and stay lock-free, so CPUs do not serialize on each other's traps.
**/

#include "Runtime.h"
#include "Arch.h"
#include "Diagnostics.h"
#include "Entry.h"
#include "Features.h"
#include "Memory.h"
#include "Patches.h"

HYP_U8 HypStacks[HYP_CPU_COUNT][CPU_STACK_SIZE]
    __attribute__((aligned(HYP_PAGE_SIZE)));
#if HYP_DIAGNOSTICS
volatile HYP_CPU_LOG HypDiagnostics[HYP_CPU_COUNT];
#endif

/* Entry.S captures ESR_EL2, ELR_EL2, FAR_EL2 and SPSR_EL2, in that order. */
volatile HYP_U64 HypFatalRecord[4];

/* Every trap reads Ready; keep lock traffic off its cache line. */
static HYP_U32 Lock __attribute__((aligned(64)));
static HYP_U64 Ready __attribute__((aligned(64)));

/* Emulation state of each CPU's current trap, on separate cache lines. */
static struct __attribute__((aligned(64))) {
  HYP_U64 Pstate;
  HYP_U32 Locked;
  struct {
    HYP_U64 Address;
    HYP_U32 Fsc;
    HYP_U32 Write;
    HYP_U32 Valid;
  } Fault;
} Contexts[HYP_CPU_COUNT];

_Static_assert(sizeof(HYP_FRAME) == 368, "Entry.S frame layout");
_Static_assert(
    sizeof(HYP_HOOK) == 1 << HOOK_SHIFT &&
        __builtin_offsetof(HYP_HOOK, Handler) == HOOK_HANDLER,
    "Entry.S hook layout");
_Static_assert(
    __builtin_offsetof(HYP_FRAME, Event) == 352, "Entry.S event offset");
_Static_assert(sizeof(HYP_CPU_LOG) == 256, "Diagnostic log layout");

__attribute__((noreturn)) static void
Panic(HYP_FRAME *Frame, HYP_U32 Status, HYP_U32 Word);

/**
  Initialize memory mappings and mark the zeroed payload ready for dispatch.

  Called by the firmware installer before enabling interception on any CPU.
**/
void HypInitialize(void)
{
  HypInitializeMemory();
  Ready = READY_SIGNATURE;
}

/**
  Acquire the lock serializing patch records, mappings and emulated accesses.
**/
static void Acquire(HYP_FRAME *Frame, HYP_U32 Cpu)
{
  HYP_U32 Value;
  HYP_U32 Failed;
  HYP_U32 Owner = Cpu + 1;
  HYP_U64 Start = 0;
  HYP_U64 Now;
  int     Waiting = 0;

  for (;;) {
    __asm__ volatile("ldaxr %w0, [%2]\n"
                     "cbnz %w0, 1f\n"
                     "stxr %w1, %w3, [%2]\n"
                     "b 2f\n"
                     "1: clrex\n"
                     "mov %w1, #1\n"
                     "2:\n"
                     : "=&r"(Value), "=&r"(Failed)
                     : "r"(&Lock), "r"(Owner)
                     : "memory");
    if (!Failed)
      return;
    if (!HYP_DIAGNOSTICS)
      continue;

    Now = READ_SYS(cntpct_el0);
    if (!Waiting) {
      Start   = Now;
      Waiting = 1;
    }
    else if (Now - Start >= READ_SYS(cntfrq_el0) * LOCK_WAIT_SECONDS) {
      volatile HYP_CPU_LOG *Log = &HypDiagnostics[Cpu];

      Log->LockOwner = Value ? Value - 1 : HYP_CPU_COUNT;
      if (Value && Value <= HYP_CPU_COUNT) {
        Log->LockOwnerPc  = HypDiagnostics[Value - 1].ActivePc;
        Log->LockOwnerEsr = HypDiagnostics[Value - 1].ActiveEsr;
      }

      Panic(Frame, HypLockTimeout, 0);
    }
  }
}

/**
  Publish runtime updates and release the global lock.
**/
static void Release(void)
{
  __asm__ volatile("stlr wzr, [%0]" ::"r"(&Lock) : "memory");
}

/**
  Map the A53/A57 cluster and core affinities to a diagnostic/stack index.
**/
static HYP_U32 CpuIndex(void)
{
  HYP_U64 Mpidr   = READ_SYS(mpidr_el1);
  HYP_U64 Cluster = (Mpidr >> MPIDR_AFF1_SHIFT) & MPIDR_AFFINITY_MASK;
  HYP_U64 Core    = Mpidr & MPIDR_AFFINITY_MASK;

  return (HYP_U32)(Cluster * CPUS_PER_CLUSTER + Core);
}

/**
  Record the current CPU's EL2 frame and original EL1 fault context.

  @param[in] Frame   Saved EL2 entry context.
  @param[in] Status  Emulator status to expose to the physical debugger.
  @param[in] Word    Relevant instruction word, or zero when unavailable.
**/
static void Record(HYP_FRAME *Frame, HYP_U32 Status, HYP_U32 Word)
{
  volatile HYP_CPU_LOG *Log;

  if (!HYP_DIAGNOSTICS)
    return;

  Log              = &HypDiagnostics[CpuIndex()];
  Log->Status      = Status;
  Log->Pc          = Frame->Elr;
  Log->Instruction = Word;
  Log->Esr         = Frame->Esr;
  Log->Far         = Frame->Far;

  Log->GuestPc     = READ_SYS(elr_el1);
  Log->GuestPstate = READ_SYS(spsr_el1);
}

/**
  Record an unrecoverable runtime failure and stop without resuming the guest.

  The runtime lock remains held so other CPUs cannot continue mutating state.
**/
__attribute__((noreturn)) static void
Panic(HYP_FRAME *Frame, HYP_U32 Status, HYP_U32 Word)
{
  volatile HYP_CPU_LOG *Log = &HypDiagnostics[CpuIndex()];
  HYP_U64               Pa;
  HYP_U64               Address =
      Status == HypBadPatch ? Frame->Elr - INSTRUCTION_SIZE : Frame->Far;
  int Displayed;

  if (!HYP_DIAGNOSTICS)
    for (;;)
      __asm__ volatile("wfe");

  Log->FaultPa    = IPA_LIMIT;
  Log->FaultPte   = 0;
  Log->FaultHpfar = Status == HypBadPatch ? READ_SYS(elr_el2) : Frame->Hpfar;
  Record(Frame, Status, Word);
  Displayed = HypReportPanic(CpuIndex());

  /* Do not attempt guest walks while another CPU may be modifying mappings. */
  if (Status == HypLockTimeout)
    for (;;)
      __asm__ volatile("wfe");

  if (HypTranslateAddress(Address, HypAccessKernel, &Pa) == HypOk) {
    Log->FaultPa  = Pa;
    Log->FaultPte = HypStage2Descriptor(Pa);
  }
  Log->FaultPar = READ_SYS(par_el1);

  if (!Word && !(Frame->Spsr & PSTATE_AARCH32) &&
      !(Frame->Elr & (INSTRUCTION_SIZE - 1)) &&
      HypTranslate(Frame->Elr, HypAccessKernel, &Pa) == HypOk)
    Word = *(volatile HYP_U32 *)Pa;

  Record(Frame, Status, Word);
  if (Displayed)
    HypUpdatePanic(CpuIndex());

  __asm__ volatile("dsb sy" ::: "memory");

  for (;;)
    __asm__ volatile("wfe");
}

static int GuestTranslationFault(HYP_U32 *Fsc)
{
  HYP_U64 Par = READ_SYS(par_el1);

  *Fsc = (HYP_U32)((Par >> PAR_FAULT_STATUS_SHIFT) & PAR_FAULT_STATUS_MASK);
  return (Par & PAR_FAULT) && !(Par & PAR_STAGE2_FAULT) &&
         *Fsc >= FSC_TRANSLATION_L0 && *Fsc <= FSC_PERMISSION_L3;
}

/**
  Validate a guest memory operand and execute its atomic operation or RCpc load.

  Without the dispatch lock, HypLockRequired is returned before any side effect
  when a protected page must become writable or a temporary alias is needed.
  An unlocked atomic can race another CPU first executing the same page, like a
  native guest store can race that CPU's instruction fetch.

  The saved PSTATE selects the faulting context's access permissions. Recoverable
  stage-1 and alignment faults are saved for conversion to an EL1 Data Abort.

  @param[in]  Instruction  Decoded operation and access width.
  @param[in]  Address      Guest virtual operand address.
  @param[in]  Compare      Expected values for CAS/CASP.
  @param[in]  Value        Replacement values or the read-modify-write operand.
  @param[out] Old          Original memory values, valid only on success.

  @return HypOk or an alignment, translation or memory-type status.
**/
int HypMemoryAccess(
    const HYP_INSTRUCTION *Instruction, HYP_U64 Address,
    const HYP_U64 Compare[2], const HYP_U64 Value[2], HYP_U64 Old[2])
{
  HYP_U64 Pa;
  HYP_U64 Operand;
  HYP_U64 Attributes;
  HYP_U32 Size   = Instruction->Bytes * (Instruction->Op == HypCasp ? 2 : 1);
  HYP_U32 Access = HypAccessNormal;
  int     Status;
  int     Write = Instruction->Op != HypLdapr;
  int     ReadAlias;

  __typeof__(&Contexts[0]) Context = &Contexts[CpuIndex()];

  /* Stage-1 write permission implies read permission at the same EL. */
  if (Write)
    Access |= HypAccessWrite;
  else
    Access |= HypAccessDeviceRead | HypAccessNonCacheable;

  if ((Context->Pstate & PSTATE_MODE_MASK) == PSTATE_EL0T)
    Access |= HypAccessUser;

  Context->Fault.Address = Address;
  Context->Fault.Write   = Write;

  if (Address & (Size - 1)) {
    Context->Fault.Fsc   = FSC_ALIGNMENT;
    Context->Fault.Valid = 1;
    return HypAlignment;
  }

  Status = HypTranslate(Address, Access, &Pa);
  if (Status != HypOk)
    goto Fault;

  Attributes = READ_SYS(par_el1) >> PAR_ATTRIBUTE_SHIFT;
  ReadAlias  = !Write && Attributes != PAR_NORMAL_WB;

  if (Write && !HypIsPageWritable(Pa)) {
    if (!Context->Locked)
      return HypLockRequired;
    HypMakeWritable(Pa & ~PAGE_OFFSET_MASK);
  }
  if (ReadAlias && !Context->Locked)
    return HypLockRequired;

  Operand = ReadAlias ? HypMapReadAlias(Pa, Attributes == PAR_NORMAL_NC) : Pa;
  HypAtomic(
      Operand, Instruction->Bytes, Instruction->Op, Compare[0], Compare[1],
      Value[0], Value[1], Old);
  if (ReadAlias)
    HypUnmapReadAlias();

  return HypOk;

Fault:
  if (Status == HypTranslation && GuestTranslationFault(&Context->Fault.Fsc))
    Context->Fault.Valid = 1;

  return Status;
}

/**
  Read an EL1 system register used by a supported displaced vector prologue.

  @param[in]  Word   Original MRS instruction.
  @param[out] Value  Register value, valid only on success.

  @return HypOk or HypVectorInstruction for an unsupported register.
**/
int HypVectorRead(HYP_U32 Word, HYP_U64 *Value)
{
  switch (Word & SYSTEM_REGISTER_MASK) {
  case MRS_SPSR_EL1_ENCODING:
    *Value = READ_SYS(spsr_el1);
    break;
  case MRS_ELR_EL1_ENCODING:
    *Value = READ_SYS(elr_el1);
    break;
  case MRS_ESR_EL1_ENCODING:
    *Value = READ_SYS(esr_el1);
    break;
  case MRS_FAR_EL1_ENCODING:
    *Value = READ_SYS(far_el1);
    break;
  case MRS_TPIDR_EL1_ENCODING:
    *Value = READ_SYS(tpidr_el1);
    break;
  default:
    return HypVectorInstruction;
  }

  return HypOk;
}

/**
  Execute a displaced vector's STP through checked EL1 write translations.

  @param[in] Address  16-byte-aligned guest virtual RAM address.
  @param[in] First    First 64-bit register value.
  @param[in] Second   Second 64-bit register value.

  @return HypOk or an alignment/translation status. Stores are cleaned to PoC.
**/
int HypVectorStore(HYP_U64 Address, HYP_U64 First, HYP_U64 Second)
{
  HYP_U64 Pa;
  int     Status;

  if (Address & (VECTOR_STORE_ALIGNMENT - 1))
    return HypAlignment;

  Status = HypTranslate(Address, HypAccessWrite, &Pa);
  if (Status != HypOk)
    return Status;

  if (!HypIsPageWritable(Pa))
    HypMakeWritable(Pa & ~PAGE_OFFSET_MASK);

  *(volatile HYP_U64 *)Pa                     = First;
  *(volatile HYP_U64 *)(Pa + sizeof(HYP_U64)) = Second;

  __asm__ volatile("dc cvac, %0" ::"r"(Pa) : "memory");
  __asm__ volatile("dc cvac, %0" ::"r"(Pa + sizeof(HYP_U64)) : "memory");
  __asm__ volatile("dsb ish" ::: "memory");

  return HypOk;
}

/**
  Handle an EL1 vector bridge before the original handler changes guest state.

  Supported undefined instructions resume their original context. Other faults
  execute the displaced prologue and continue in the original EL1 handler.

  @param[in,out] Frame  Saved vector-entry context.
  @param[in]     Patch  Patch identifying the original vector instruction.

  @return One when handled, or zero without guest-visible effects if emulation
          needs the dispatch lock. Unrecoverable assumptions stop the CPU.
**/
static HYP_U64 HandleVector(HYP_FRAME *Frame, const HYP_PATCH *Patch)
{
  HYP_U64               Pc     = READ_SYS(elr_el1);
  HYP_U64               Pstate = READ_SYS(spsr_el1);
  HYP_U64               Pa;
  HYP_U32               Word             = 0;
  HYP_U32               Status           = HypUnknown;
  int                   InstructionFault = 0;
  HYP_U32               Cpu              = CpuIndex();
  volatile HYP_CPU_LOG *Log              = &HypDiagnostics[Cpu];

  __typeof__(&Contexts[0]) Context = &Contexts[Cpu];

  /* Copied or retired hooks are ordinary displaced instructions, not vectors.
   */
  if (Frame->Elr - INSTRUCTION_SIZE !=
      READ_SYS(vbar_el1) + Patch->Slot * VECTOR_SLOT_SIZE)
    goto Displace;

  if ((READ_SYS(esr_el1) >> ESR_CLASS_SHIFT) == HypEcUndefined &&
      !(Pstate & PSTATE_AARCH32)) {
    Context->Fault.Valid = 0;

    /* Use EL1 permission so EL0 execute-only code can also be inspected. */
    Status = HypTranslate(Pc, HypAccessKernel, &Pa);
    if (Status == HypOk) {
      Word            = *(volatile HYP_U32 *)Pa;
      Context->Pstate = Pstate;
      Status          = HypEmulate(Word, Frame, Pstate);
      if (Status == HypLockRequired)
        return 0;
    }
    else if (
        Status == HypTranslation &&
        GuestTranslationFault(&Context->Fault.Fsc)) {
      /* An instruction-side TLB hit can outlive a cleared page-table AF. */
      Context->Fault.Address = Pc;
      Context->Fault.Write   = 0;
      Context->Fault.Valid   = 1;
      InstructionFault       = 1;
    }

    if (Status == HypOk) {
      HYP_LOG(Log->Vectors++);
      HYP_LOG(Log->Emulated++);
      Record(Frame, HypOk, Word);

      Frame->Elr  = Pc + INSTRUCTION_SIZE;
      Frame->Spsr = Pstate;
      WRITE_SYS(elr_el1, Pc + INSTRUCTION_SIZE);

      return 1;
    }

    HYP_LOG(Log->Declined++);
    Record(Frame, Status, Word);

    if (Context->Fault.Valid) {
      /* We are already at the correct EL1 vector with the untouched context. */
      HYP_U64 ExceptionClass =
          InstructionFault ? HypEcInstructionAbortSame : HypEcDataAbortSame;
      HYP_U64 Esr;

      if ((Pstate & PSTATE_MODE_MASK) == PSTATE_EL0T)
        ExceptionClass =
            InstructionFault ? HypEcInstructionAbort : HypEcDataAbortLower;

      Esr = (ExceptionClass << ESR_CLASS_SHIFT) | ESR_INSTRUCTION_32BIT |
            Context->Fault.Fsc;
      if (Context->Fault.Write)
        Esr |= ESR_WRITE;

      WRITE_SYS(esr_el1, Esr);
      WRITE_SYS(far_el1, Context->Fault.Address);
    }
  }
  HYP_LOG(Log->Vectors++);

Displace:
  Status = HypDisplace(Patch->Word, Frame, Frame->Elr - INSTRUCTION_SIZE);
  if (Status != HypOk)
    Panic(Frame, Status, Patch->Word);

  return 1;
}

static HYP_HOOK *CachedHooks(HYP_U32 Cpu)
{
  return (HYP_HOOK *)(HypStacks[Cpu] + CPU_STACK_SIZE - HOOK_AREA_SIZE);
}

/**
  Drop this CPU's cached hooks before its vector table changes.
**/
static void ForgetHooks(HYP_U32 Cpu)
{
  HYP_U32 Slot;

  for (Slot = 0; Slot < VECTOR_SYNC_COUNT; Slot++)
    CachedHooks(Cpu)[Slot].Elr = 0;
}

/**
  Let Entry.S finish later traps from a hook just verified as live.

  The displaced instruction is decoded once. Rebinding a page allocates new HVC
  immediates, so an entry for replaced instruction bytes can no longer match.
**/
static void CacheHook(HYP_FRAME *Frame, HYP_U32 Cpu, const HYP_PATCH *Patch)
{
  HYP_HOOK *Hook    = &CachedHooks(Cpu)[Patch->Slot];
  HYP_U32   Word    = Patch->Word;
  HYP_U64   Operand = 0;
  HYP_FRAME Result;

  if (Hook->Elr == Frame->Elr && Hook->Esr == Frame->Esr)
    return;

  Hook->Handler = (HYP_U64)HypHookOther;
  if (Word == (MRS_SP_EL0_ENCODING | 18))
    Hook->Handler = (HYP_U64)HypHookReadSp0X18;
  else if (Word == NOP_ENCODING)
    Hook->Handler = (HYP_U64)HypHookNop;
  else if (
      (Word & BRANCH_MASK) == BRANCH_ENCODING ||
      (Word & ADD_SUB_SP_MASK) == SUB_SP_ENCODING ||
      (Word & ADD_SUB_SP_MASK) == ADD_SP_ENCODING) {
    /* Reuse the general decoder on a zero context to obtain its offset. */
    Result.Sp1  = 0;
    Result.Spsr = PSTATE_EL1H;
    HypDisplace(Word, &Result, 0);
    if ((Word & BRANCH_MASK) == BRANCH_ENCODING) {
      Hook->Handler = (HYP_U64)HypHookBranch;
      Operand       = Result.Elr - INSTRUCTION_SIZE;
    }
    else {
      Hook->Handler = (HYP_U64)HypHookAddSp;
      Operand       = Result.Sp1;
    }
  }

  Hook->Operand = Operand;
  Hook->Esr     = Frame->Esr;
  Hook->Elr     = Frame->Elr;
}

/**
  Handle a trap from this CPU's own live vector table without the global lock.

  This is the path of every guest syscall, page fault and missing instruction.
  The delivered HVC immediate identifies a record of our registered table, so
  its bytes need no re-reading. Copied/retired hooks and STP prologues, which
  can modify protected pages, are left to the locked path.

  @return One if handled, zero to retry under the lock.
**/
static HYP_U64 HandleCurrentVector(HYP_FRAME *Frame, HYP_U32 Cpu)
{
  const HYP_PATCH *Patch =
      HypFindPatch((HYP_U32)(Frame->Esr & HVC_IMMEDIATE_MASK));

  if (!Patch || !HypIsCurrentVector(Cpu, Patch) ||
      Frame->Elr - INSTRUCTION_SIZE !=
          READ_SYS(vbar_el1) + Patch->Slot * VECTOR_SLOT_SIZE)
    return 0;

  if ((Patch->Word & STP_PREINDEX_SP_MASK) == STP_PREINDEX_SP_ENCODING ||
      (Patch->Word & STP_OFFSET_MASK) == STP_OFFSET_ENCODING)
    return 0;

  CacheHook(Frame, Cpu, Patch);

  return HandleVector(Frame, Patch);
}

/**
  Validate the CPU and enable our stage-2 mapping and feature/SMC traps.
**/
static void EnableInterception(HYP_FRAME *Frame, volatile HYP_CPU_LOG *Log)
{
  HYP_U64 Midr = READ_SYS(midr_el1);
  HYP_U64 VbarPa;
  HYP_U32 Status;
  HYP_U32 Implementer =
      (HYP_U32)((Midr >> MIDR_IMPLEMENTER_SHIFT) & MIDR_IMPLEMENTER_MASK);
  HYP_U32 Part = (HYP_U32)((Midr >> MIDR_PART_SHIFT) & MIDR_PART_MASK);

  if (Implementer != MIDR_IMPLEMENTER_ARM ||
      (Part != MIDR_PART_CORTEX_A53 && Part != MIDR_PART_CORTEX_A57))
    Panic(Frame, HypBadCpu, (HYP_U32)Midr);

  if ((READ_SYS(hcr_el2) & HCR_VM) && READ_SYS(vttbr_el2) != (HYP_U64)HypStage2)
    Panic(Frame, HypExistingStage2, 0);

  HYP_LOG(Log->Isar0 = READ_SYS(id_aa64isar0_el1));
  HYP_LOG(Log->Isar1 = READ_SYS(id_aa64isar1_el1));

  WRITE_SYS(vtcr_el2, VTCR_IDENTITY_4GB);
  WRITE_SYS(vttbr_el2, (HYP_U64)HypStage2);
  __asm__ volatile("isb" ::: "memory");
  HypInvalidateStage2();

  WRITE_SYS(hcr_el2, READ_SYS(hcr_el2) | HCR_VM | HCR_TID3 | HCR_TSC);
  __asm__ volatile("isb" ::: "memory");

  ForgetHooks(CpuIndex());
  HypForgetVectors(CpuIndex());
  if (HypTranslate(READ_SYS(vbar_el1), HypAccessKernel, &VbarPa) == HypOk) {
    Status = HypHookVectors(CpuIndex(), READ_SYS(vbar_el1));
    if (Status != HypOk)
      Panic(Frame, Status, 0);
  }

  Record(Frame, HypOk, 0);
}

/**
  Complete a cache-maintenance permission fault without making code writable.

  Retrying maintenance on its own code page would otherwise alternate between
  write and execute faults forever. The hardware has already translated the
  operand to the stage-2 permission check; Pa is its checked RAM address.
**/
static void HandleCacheMaintenance(HYP_FRAME *Frame, HYP_U64 Pa)
{
  HYP_U64 InstructionPa;
  HYP_U32 Word;
  int     Status;

  if (Frame->Spsr & PSTATE_AARCH32)
    Panic(Frame, HypAarch32, 0);

  Status = HypTranslate(Frame->Elr, HypAccessKernel, &InstructionPa);
  if (Status != HypOk)
    Panic(Frame, Status, 0);

  Word = *(volatile HYP_U32 *)InstructionPa;

  switch (Word & SYSTEM_REGISTER_MASK) {
  case DC_IVAC_ENCODING:
    __asm__ volatile("dc ivac, %0" ::"r"(Pa) : "memory");
    break;
  case DC_CVAC_ENCODING:
    __asm__ volatile("dc cvac, %0" ::"r"(Pa) : "memory");
    break;
  case DC_CIVAC_ENCODING:
    __asm__ volatile("dc civac, %0" ::"r"(Pa) : "memory");
    break;
  default:
    Panic(Frame, HypUnexpectedAbort, Word);
  }

  __asm__ volatile("dsb sy" ::: "memory");
  Frame->Elr += INSTRUCTION_SIZE;
}

/**
  Handle an instruction fetch or guest write denied by our stage-2 permissions.
**/
static void HandleStage2Abort(
    HYP_FRAME *Frame, volatile HYP_CPU_LOG *Log, HYP_U32 ExceptionClass)
{
  HYP_U64 Pa;
  HYP_U64 Page;
  HYP_U64 VbarPa;
  HYP_U64 InstructionPa;
  HYP_U32 Word;
  HYP_U32 Status;

  /* Only our level-3 stage-2 permission faults are recoverable here. */
  if ((Frame->Esr & ESR_FAULT_MASK) != FSC_PERMISSION_L3 ||
      (Frame->Esr & ESR_STAGE1_WALK))
    Panic(Frame, HypUnexpectedAbort, 0);

  /* HPFAR is not reliable for permission faults on these implementations. */
  /* Cache maintenance also sets WnR, but is not a native memory store. */
  Status = HypTranslate(
      Frame->Far,
      ExceptionClass == HypEcDataAbortLower &&
              (Frame->Esr & (ESR_WRITE | ESR_CACHE_MAINTENANCE)) == ESR_WRITE
          ? HypAccessNonCacheable
          : HypAccessKernel,
      &Pa);
  if (Status != HypOk)
    Panic(Frame, Status, 0);

  Page = Pa & ~PAGE_OFFSET_MASK;

  if (Frame->Esr & ESR_CACHE_MAINTENANCE) {
    HYP_LOG(Log->RepeatedFaults = 0);
  }
  else if (HYP_DIAGNOSTICS) {
    if (Log->LastFaultPc == Frame->Elr && Log->LastFaultPage == Page &&
        Log->LastFaultClass != ExceptionClass)
      Log->RepeatedFaults++;
    else
      Log->RepeatedFaults = 1;

    Log->LastFaultPc    = Frame->Elr;
    Log->LastFaultPage  = Page;
    Log->LastFaultClass = ExceptionClass;

    if (Log->RepeatedFaults >= REPEATED_FAULT_LIMIT)
      Panic(Frame, HypRepeatedFault, 0);
  }

  if (ExceptionClass == HypEcInstructionAbort) {
    if (Frame->Spsr & PSTATE_AARCH32)
      Panic(Frame, HypAarch32, 0);

    if (HypTranslate(READ_SYS(vbar_el1), HypAccessKernel, &VbarPa) == HypOk &&
        (VbarPa & ~PAGE_OFFSET_MASK) == Page) {
      Status = HypHookVectors(CpuIndex(), READ_SYS(vbar_el1));
      if (Status != HypOk)
        Panic(Frame, Status, 0);
    }
    else {
      Status = HypPrepareExecute(Page);
      if (Status != HypOk)
        Panic(Frame, Status, 0);
    }
    HYP_LOG(Log->Executions++);
  }
  else {
    if (Frame->Esr & ESR_CACHE_MAINTENANCE) {
      HandleCacheMaintenance(Frame, Pa);
      return;
    }

    if (!(Frame->Esr & ESR_WRITE))
      Panic(Frame, HypUnexpectedAbort, 0);

    Status = HypTranslate(Frame->Elr, HypAccessKernel, &InstructionPa);
    if (Status != HypOk)
      Panic(Frame, Status, 0);

    Word   = *(volatile HYP_U32 *)InstructionPa;
    Status = HypStoreInstruction(Frame, Pa, Word);
    if (Status != HypOk)
      Panic(Frame, Status, Word);
    HYP_LOG(Log->Writes++);
  }
}

/**
  Emulate a trapped ID read, or record an access to delegate to stock HYP.

  @return One if handled, zero if the original HYP must handle the access.
**/
static HYP_U64 HandleSystemRegister(HYP_FRAME *Frame, volatile HYP_CPU_LOG *Log)
{
  HYP_U32 Syndrome = (HYP_U32)Frame->Esr;
  HYP_U32 Op0      = (Syndrome >> ESR_SYSREG_OP0_SHIFT) & ESR_SYSREG_OP0_MASK;
  HYP_U32 Op1      = (Syndrome >> ESR_SYSREG_OP1_SHIFT) & ESR_SYSREG_OP1_MASK;
  HYP_U32 Crn      = (Syndrome >> ESR_SYSREG_CRN_SHIFT) & ESR_SYSREG_CRN_MASK;
  HYP_U32 Crm      = (Syndrome >> ESR_SYSREG_CRM_SHIFT) & ESR_SYSREG_CRM_MASK;
  HYP_U32 Op2      = (Syndrome >> ESR_SYSREG_OP2_SHIFT) & ESR_SYSREG_OP2_MASK;
  HYP_U32 Encoding = SYSREG_KEY(Op0, Op1, Crn, Crm, Op2);
  HYP_U32 Register = (Syndrome >> ESR_SYSREG_RT_SHIFT) & REGISTER_MASK;
  HYP_U32 Status;
  HYP_U64 Value;

  Status = HypUnknown;
  if (Syndrome & ESR_SYSREG_READ)
    Status = HypReadId(Encoding, &Value);

  if (Status != HypOk) {
    Record(Frame, Status, 0);
    return 0;
  }

  HypWriteRegister(Frame, Register, Value);
  Frame->Elr += INSTRUCTION_SIZE;
  HYP_LOG(Log->IdReads++);

  return 1;
}

__attribute__((noreturn)) static void
BadPatch(HYP_FRAME *Frame, const HYP_PATCH *Patch, HYP_U32 Check, HYP_U64 Word)
{
  volatile HYP_CPU_LOG *Log = &HypDiagnostics[CpuIndex()];

  HYP_LOG(Log->PatchSourcePa = Patch->Pa);
  HYP_LOG(Log->PatchMemoryWord = Word);
  HYP_LOG(Log->PatchCheck = Check);
  Panic(Frame, HypBadPatch, Patch->Word);
}

/**
  Validate an instrumented HVC and emulate its original VBAR/vector instruction.

  @return One if handled, zero for an HVC belonging to the original HYP.
**/
static HYP_U64 HandleHvc(HYP_FRAME *Frame)
{
  HYP_U32          Immediate = (HYP_U32)(Frame->Esr & HVC_IMMEDIATE_MASK);
  HYP_U32          Status;
  HYP_U32          Word;
  HYP_U64          Pa;
  HYP_U64          VectorBase;
  const HYP_PATCH *Patch = HypFindPatch(Immediate);
  const HYP_PATCH *Current;

  if (!Patch)
    return 0;

  Status = HypTranslate(Frame->Elr - INSTRUCTION_SIZE, HypAccessKernel, &Pa);
  if (Status != HypOk)
    BadPatch(Frame, Patch, Status, ~0ULL);

  if (Pa != Patch->Pa) {
    Word = *(volatile HYP_U32 *)Pa;
    if (Word != (HVC_ENCODING | (Immediate << HVC_IMMEDIATE_SHIFT)) &&
        Word != Patch->Word) {
      Current = 0;
      if ((Word & HVC_ENCODING_MASK) == HVC_ENCODING)
        Current =
            HypFindPatch((Word >> HVC_IMMEDIATE_SHIFT) & HVC_IMMEDIATE_MASK);

      /* A queued copy may have been rebound while this CPU waited. */
      if (!Current || Current->Word != Patch->Word ||
          Current->Kind != Patch->Kind || Current->Slot != Patch->Slot)
        BadPatch(Frame, Patch, HypBadPatch, Word);
    }
  }

  if (Patch->Kind != HypPatchVbarWrite)
    return HandleVector(Frame, Patch);

  ForgetHooks(CpuIndex());
  VectorBase = HypReadRegister(Frame, Patch->Word & REGISTER_MASK);
  Status     = HypHookVectors(CpuIndex(), VectorBase);
  if (Status != HypOk)
    Panic(Frame, Status, Patch->Word);

  WRITE_SYS(vbar_el1, VectorBase);
  __asm__ volatile("isb" ::: "memory");

  return 1;
}

/**
  Dispatch a lower-EL synchronous exception or original HYP powergate wake.

  @param[in,out] Frame  Integer, exception and mapping state saved by Entry.S.

  @retval 1  Resume the updated frame, or continue the original wake path.
  @retval 0  Chain the unclaimed exception to the original HYP handler.
**/
HYP_U64 HypDispatch(HYP_FRAME *Frame)
{
  HYP_U32 Cpu            = CpuIndex();
  HYP_U32 ExceptionClass = (HYP_U32)(Frame->Esr >> ESR_CLASS_SHIFT);
  HYP_U64 Handled        = 0;
  volatile HYP_CPU_LOG *Log;

  if (Cpu >= HYP_CPU_COUNT)
    for (;;)
      __asm__ volatile("wfe");

  Log = &HypDiagnostics[Cpu];
  HYP_LOG(Log->ActivePc = Frame->Elr);
  HYP_LOG(Log->ActiveEsr = Frame->Esr);
  HYP_LOG(Log->Entries++);
  if (ExceptionClass != HypEcInstructionAbort &&
      ExceptionClass != HypEcDataAbortLower)
    HYP_LOG(Log->RepeatedFaults = 0);

  if (Ready != READY_SIGNATURE)
    Panic(Frame, HypBadState, 0);

  if (Frame->Event != EVENT_POWERGATE_WAKE) {
    switch (ExceptionClass) {
    case HypEcHvc64:
      if (HandleCurrentVector(Frame, Cpu))
        return 1;
      break;
    case HypEcSystemRegister:
      return HandleSystemRegister(Frame, Log);
    case HypEcInstructionAbort:
    case HypEcDataAbortLower:
      break;
    default:
      return 0;
    }
  }

  Acquire(Frame, Cpu);
  Contexts[Cpu].Locked = 1;

  if (Frame->Event == EVENT_POWERGATE_WAKE ||
      (ExceptionClass == HypEcHvc64 &&
       (Frame->Esr & HVC_IMMEDIATE_MASK) == HYP_START_HVC)) {
    HYP_LOG(Log->RepeatedFaults = 0);
    EnableInterception(Frame, Log);
    Handled = 1;
  }
  else {
    switch (ExceptionClass) {
    case HypEcInstructionAbort:
    case HypEcDataAbortLower:
      HandleStage2Abort(Frame, Log, ExceptionClass);
      Handled = 1;
      break;
    default:
      Handled = HandleHvc(Frame);
      break;
    }
  }

  Contexts[Cpu].Locked = 0;
  Release();

  return Handled;
}
