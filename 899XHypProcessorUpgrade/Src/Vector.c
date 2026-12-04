/** @file
  Validate and execute instructions displaced from EL1 vector entries.
**/

#include "Arch.h"
#include "ProcessorUpgrade.h"

/**
  Validate or execute the first instruction displaced by a vector HVC.

  @param[in]     Word   Original vector instruction.
  @param[in,out] Frame  Saved vector-entry context, or NULL to validate only.
  @param[in]     Pc     Guest virtual address of the original instruction.

  @return HypOk with the continuation PC in Frame->Elr when Frame is supplied,
          or a status describing an unsupported prologue or failed access.
**/
int HypDisplace(HYP_U32 Word, HYP_FRAME *Frame, HYP_U64 Pc)
{
  HYP_U64 Value;
  HYP_U64 Immediate;
  int     Status;

  if ((Word & BRANCH_MASK) == BRANCH_ENCODING) {
    Immediate = (HYP_U64)(Word & BRANCH_IMMEDIATE_MASK)
                << BRANCH_IMMEDIATE_SHIFT;
    if (Immediate & (1ULL << (BRANCH_OFFSET_BITS - 1)))
      Immediate |= ~((1ULL << BRANCH_OFFSET_BITS) - 1);

    if (Frame)
      Frame->Elr = Pc + Immediate;

    return HypOk;
  }

  if (Word == NOP_ENCODING) {
    if (Frame)
      Frame->Elr = Pc + INSTRUCTION_SIZE;

    return HypOk;
  }

  if ((Word & SYSTEM_REGISTER_MASK) == MRS_SP_EL0_ENCODING) {
    if (Frame) {
      HypWriteRegister(Frame, Word & REGISTER_MASK, Frame->Sp0);
      Frame->Elr = Pc + INSTRUCTION_SIZE;
    }

    return HypOk;
  }

  switch (Word & SYSTEM_REGISTER_MASK) {
  case MRS_SPSR_EL1_ENCODING:
  case MRS_ELR_EL1_ENCODING:
  case MRS_ESR_EL1_ENCODING:
  case MRS_FAR_EL1_ENCODING:
  case MRS_TPIDR_EL1_ENCODING:
    if (Frame) {
      Status = HypVectorRead(Word, &Value);
      if (Status != HypOk)
        return Status;

      HypWriteRegister(Frame, Word & REGISTER_MASK, Value);
      Frame->Elr = Pc + INSTRUCTION_SIZE;
    }

    return HypOk;
  }

  if ((Word & SYSTEM_REGISTER_MASK) == MSR_SPSEL_ENCODING ||
      (Word & MSR_SPSEL_IMMEDIATE_MASK) == MSR_SPSEL_IMMEDIATE_ENCODING) {
    if (Frame) {
      if ((Word & SYSTEM_REGISTER_MASK) == MSR_SPSEL_ENCODING)
        Value = HypReadRegister(Frame, Word & REGISTER_MASK);
      else
        Value = Word >> MSR_SPSEL_IMMEDIATE_SHIFT;

      Frame->Spsr = (Frame->Spsr & ~PSTATE_SP1) | (Value & PSTATE_SP1);
      Frame->Elr  = Pc + INSTRUCTION_SIZE;
    }

    return HypOk;
  }

  if ((Word & STP_PREINDEX_SP_MASK) == STP_PREINDEX_SP_ENCODING ||
      (Word & STP_OFFSET_MASK) == STP_OFFSET_ENCODING) {
    if (Frame) {
      HYP_U32 BaseRegister = (Word >> INSTRUCTION_RN_SHIFT) & REGISTER_MASK;
      HYP_U64 Address;
      int     UseSp1 = (Frame->Spsr & PSTATE_MODE_MASK) == PSTATE_EL1H;

      Immediate = (Word >> STP_IMMEDIATE_SHIFT) & STP_IMMEDIATE_MASK;
      if (Immediate & STP_IMMEDIATE_SIGN)
        Immediate |= ~STP_IMMEDIATE_MASK;

      if (BaseRegister == REGISTER_SP_OR_ZR)
        Address = UseSp1 ? Frame->Sp1 : Frame->Sp0;
      else
        Address = HypReadRegister(Frame, BaseRegister);

      Address += Immediate * sizeof(HYP_U64);

      Status = HypVectorStore(
          Address, HypReadRegister(Frame, Word & REGISTER_MASK),
          HypReadRegister(
              Frame, (Word >> INSTRUCTION_RT2_SHIFT) & REGISTER_MASK));
      if (Status != HypOk)
        return Status;

      if (Word & STP_WRITEBACK) {
        if (UseSp1)
          Frame->Sp1 = Address;
        else
          Frame->Sp0 = Address;
      }

      Frame->Elr = Pc + INSTRUCTION_SIZE;
    }

    return HypOk;
  }

  if ((Word & ADD_SUB_SP_MASK) == SUB_SP_ENCODING ||
      (Word & ADD_SUB_SP_MASK) == ADD_SP_ENCODING) {
    Immediate = (Word >> ADD_SUB_IMMEDIATE_SHIFT) & ADD_SUB_IMMEDIATE_MASK;
    if (Word & ADD_SUB_SHIFT_12)
      Immediate <<= ADD_SUB_IMMEDIATE_SCALE;

    if (Frame) {
      int UseSp1 = (Frame->Spsr & PSTATE_MODE_MASK) == PSTATE_EL1H;

      Value = UseSp1 ? Frame->Sp1 : Frame->Sp0;
      if (Word & ADD_SUB_SUBTRACT)
        Value -= Immediate;
      else
        Value += Immediate;

      if (UseSp1)
        Frame->Sp1 = Value;
      else
        Frame->Sp0 = Value;

      Frame->Elr = Pc + INSTRUCTION_SIZE;
    }

    return HypOk;
  }

  return HypVectorInstruction;
}
