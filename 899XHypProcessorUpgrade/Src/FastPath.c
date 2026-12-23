/** @file
  Direct emulation of the common atomics and ordered loads.

  This is a shortcut, not a second policy: every fault, unusual memory type,
  protected page or less common encoding is declined before any side effect, and
  the caller repeats the trap through HypDispatch, which owns all error handling.
**/

#include "Arch.h"
#include "Memory.h"

/**
  Translate a guest address to directly accessible Normal WB RAM.

  @param[in] Write  Require stage-1 and stage-2 write permission.

  @return Physical address, or zero to decline (address zero always declines).
**/
static inline __attribute__((always_inline)) HYP_U64
DirectAddress(HYP_U64 Va, int User, int Write)
{
  HYP_U64 Par;
  HYP_U64 Pte;

  if (User) {
    if (Write)
      __asm__ volatile("at s1e0w, %0" ::"r"(Va) : "memory");
    else
      __asm__ volatile("at s1e0r, %0" ::"r"(Va) : "memory");
  }
  else {
    if (Write)
      __asm__ volatile("at s1e1w, %0" ::"r"(Va) : "memory");
    else
      __asm__ volatile("at s1e1r, %0" ::"r"(Va) : "memory");
  }
  __asm__ volatile("isb" ::: "memory");
  Par = READ_SYS(par_el1);

  /* Everything except valid Normal WB takes the general path. */
  if ((Par & PAR_FAULT) || (Par >> PAR_ATTRIBUTE_SHIFT) != PAR_NORMAL_WB)
    return 0;

  Par &= PAR_ADDRESS_MASK;
  if (Par >= IPA_LIMIT)
    return 0;

  Pte = ((volatile HYP_U64 *)HypStage2L3)[Par >> PAGE_SHIFT];
  if (!(Pte & S2_SOFTWARE_RAM) || (Write && !(Pte & S2_WRITE)))
    return 0;

  return Par | (Va & PAGE_OFFSET_MASK);
}

/* Without FEAT_LSE these builtins are LDAXR/STLXR loops with no spills. */
#define DIRECT_ATOMIC(Type)                                                    \
  do {                                                                         \
    Type *Memory = (Type *)Pa;                                                 \
    Type  Source = (Type)Operand;                                              \
    Type  Expected;                                                            \
                                                                               \
    switch (Op) {                                                              \
    case HypLdapr:                                                             \
      Old = __atomic_load_n(Memory, __ATOMIC_ACQUIRE);                         \
      break;                                                                   \
    case HypCas:                                                               \
      Expected = Source;                                                       \
      __atomic_compare_exchange_n(                                             \
          Memory, &Expected, (Type)DIRECT_REGISTER(Frame, Rt), 0,              \
          __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);                                 \
      Old = Expected;                                                          \
      break;                                                                   \
    case HypAdd:                                                               \
      Old = __atomic_fetch_add(Memory, Source, __ATOMIC_SEQ_CST);              \
      break;                                                                   \
    case HypClr:                                                               \
      Old = __atomic_fetch_and(Memory, (Type)~Source, __ATOMIC_SEQ_CST);       \
      break;                                                                   \
    case HypEor:                                                               \
      Old = __atomic_fetch_xor(Memory, Source, __ATOMIC_SEQ_CST);              \
      break;                                                                   \
    case HypSet:                                                               \
      Old = __atomic_fetch_or(Memory, Source, __ATOMIC_SEQ_CST);               \
      break;                                                                   \
    default:                                                                   \
      Old = __atomic_exchange_n(Memory, Source, __ATOMIC_SEQ_CST);             \
      break;                                                                   \
    }                                                                          \
  } while (0)

#define DIRECT_REGISTER(Frame, Register)                                       \
  ((Register) == REGISTER_SP_OR_ZR ? 0 : (Frame)->X[Register])

/**
  Emulate an undefined instruction taken through this CPU's live vector.

  Only the integer registers and PAR in Frame are valid. On success the result
  register is updated and ELR_EL2/SPSR_EL2 resume the original context.

  @return One if completed, zero if nothing was changed except PAR_EL1.
**/
HYP_U64 HypEmulateCurrent(HYP_FRAME *Frame)
{
  HYP_U64 Pstate = READ_SYS(spsr_el1);
  HYP_U64 Pc     = READ_SYS(elr_el1);
  HYP_U64 Pa;
  HYP_U64 Address;
  HYP_U64 Operand;
  HYP_U64 Old;
  HYP_U32 Word;
  HYP_U32 Op;
  HYP_U32 Rs;
  HYP_U32 Rn;
  HYP_U32 Rt;
  HYP_U32 Size;
  HYP_U32 Result;

  if ((Pstate & PSTATE_AARCH32) || (Pc & (INSTRUCTION_SIZE - 1)))
    return 0;

  Pa = DirectAddress(Pc, 0, 0);
  if (!Pa)
    return 0;

  Word   = *(volatile HYP_U32 *)Pa;
  Rs     = (Word >> INSTRUCTION_RS_SHIFT) & REGISTER_MASK;
  Rn     = (Word >> INSTRUCTION_RN_SHIFT) & REGISTER_MASK;
  Rt     = Word & REGISTER_MASK;
  Size   = Word >> INSTRUCTION_SIZE_SHIFT;
  Result = Rt;

  if ((Word & ATOMIC_RMW_MASK) == ATOMIC_RMW_ENCODING) {
    Op = (Word >> ATOMIC_RMW_OP_SHIFT) & ATOMIC_RMW_OP_MASK;
    if (Op > HypSet && Op != HypSwp) {
      /* LDAPR shares this encoding space; min/max take the general path. */
      if ((Word & LDAPR_MASK) != LDAPR_ENCODING)
        return 0;
      Op = HypLdapr;
    }
  }
  else if ((Word & CAS_MASK) == CAS_ENCODING) {
    Op     = HypCas;
    Result = Rs;
  }
  else
    return 0;

  if (Rn != REGISTER_SP_OR_ZR)
    Address = Frame->X[Rn];
  else if ((Pstate & PSTATE_MODE_MASK) == PSTATE_EL1H)
    Address = READ_SYS(sp_el1);
  else
    Address = READ_SYS(sp_el0);

  if (Address & ((1U << Size) - 1))
    return 0;

  Pa = DirectAddress(
      Address, (Pstate & PSTATE_MODE_MASK) == PSTATE_EL0T, Op != HypLdapr);
  if (!Pa)
    return 0;

  Operand = DIRECT_REGISTER(Frame, Rs);
  switch (Size) {
  case 3:
    DIRECT_ATOMIC(HYP_U64);
    break;
  case 2:
    DIRECT_ATOMIC(HYP_U32);
    break;
  case 1:
    DIRECT_ATOMIC(HYP_U16);
    break;
  default:
    DIRECT_ATOMIC(HYP_U8);
    break;
  }

  if (Result != REGISTER_SP_OR_ZR)
    Frame->X[Result] = Old;

  Pc += INSTRUCTION_SIZE;
  WRITE_SYS(elr_el1, Pc);
  WRITE_SYS(elr_el2, Pc);
  WRITE_SYS(spsr_el2, Pstate);

  return 1;
}
