/** @file
  Decode missing AArch64 instructions and dispatch their dedicated handlers.
**/

#include "Arch.h"
#include "ProcessorUpgrade.h"

/**
  Read an integer operand, treating register 31 as the zero register.
**/
HYP_U64 HypReadRegister(const HYP_FRAME *Frame, HYP_U32 Register)
{
  return Register >= REGISTER_SP_OR_ZR ? 0 : Frame->X[Register];
}

/**
  Write an integer result, discarding writes to the zero register.
**/
void HypWriteRegister(HYP_FRAME *Frame, HYP_U32 Register, HYP_U64 Value)
{
  if (Register < REGISTER_SP_OR_ZR)
    Frame->X[Register] = Value;
}

/**
  Decode CASP's lane width and reject odd-numbered register pairs.
**/
static int DecodeCasp(HYP_U32 Word, HYP_INSTRUCTION *Instruction)
{
  HYP_U32 Size = (Word >> INSTRUCTION_SIZE_SHIFT) & 1;

  if ((Instruction->Rs | Instruction->Rt) & 1)
    return HypUnknown;

  Instruction->Op    = HypCasp;
  Instruction->Bytes = CASP_WORD_BYTES << Size;

  return HypOk;
}

/**
  Decode CRC32/CRC32C's width and polynomial, checking the 64-bit size flag.
**/
static int DecodeCrc(HYP_U32 Word, HYP_INSTRUCTION *Instruction)
{
  HYP_U32 Size = (Word >> CRC_SIZE_SHIFT) & CRC_SIZE_MASK;

  if ((Word >> INSTRUCTION_SF_SHIFT) != (Size == CRC_SIZE_64BIT))
    return HypUnknown;

  Instruction->Op    = HypCrc;
  Instruction->Bytes = 1U << Size;
  Instruction->Polynomial =
      (Word & CRC_CASTAGNOLI) ? CRC32C_POLYNOMIAL : CRC32_POLYNOMIAL;

  return HypOk;
}

/**
  Decode one supported instruction without accessing guest memory.

  @param[in]  Word         AArch64 instruction word.
  @param[out] Instruction  Decoded operands, valid only on success.

  @retval HypOk       The instruction is supported.
  @retval HypUnknown  The encoding is unsupported or reserved.
**/
int HypDecode(HYP_U32 Word, HYP_INSTRUCTION *Instruction)
{
  HYP_U32 Size = Word >> INSTRUCTION_SIZE_SHIFT;

  Instruction->Rs         = (Word >> INSTRUCTION_RS_SHIFT) & REGISTER_MASK;
  Instruction->Rn         = (Word >> INSTRUCTION_RN_SHIFT) & REGISTER_MASK;
  Instruction->Rt         = Word & REGISTER_MASK;
  Instruction->Bytes      = 1U << Size;
  Instruction->Polynomial = 0;

  if ((Word & LDAPR_MASK) == LDAPR_ENCODING) {
    Instruction->Op = HypLdapr;
  }
  else if ((Word & CAS_MASK) == CAS_ENCODING) {
    Instruction->Op = HypCas;
  }
  else if ((Word & CASP_MASK) == CASP_ENCODING) {
    return DecodeCasp(Word, Instruction);
  }
  else if ((Word & ATOMIC_RMW_MASK) == ATOMIC_RMW_ENCODING) {
    Instruction->Op = (Word >> ATOMIC_RMW_OP_SHIFT) & ATOMIC_RMW_OP_MASK;
    if (Instruction->Op > HypSwp)
      return HypUnknown;
  }
  else if ((Word & CRC_MASK) == CRC_ENCODING) {
    return DecodeCrc(Word, Instruction);
  }
  else {
    return HypUnknown;
  }

  return HypOk;
}

/**
  Resolve a memory base, treating register 31 as the active guest SP bank.
**/
static HYP_U64 MemoryAddress(
    const HYP_INSTRUCTION *Instruction, const HYP_FRAME *Frame, HYP_U64 Pstate)
{
  if (Instruction->Rn == REGISTER_SP_OR_ZR) {
    if ((Pstate & PSTATE_MODE_MASK) == PSTATE_EL1H)
      return Frame->Sp1;

    return Frame->Sp0;
  }

  return HypReadRegister(Frame, Instruction->Rn);
}

/**
  Mask one decoded memory lane without shifting by the full 64-bit width.
**/
static HYP_U64 MemoryMask(const HYP_INSTRUCTION *Instruction)
{
  if (Instruction->Bytes == sizeof(HYP_U64))
    return ~0ULL;

  return (1ULL << (Instruction->Bytes * BITS_PER_BYTE)) - 1;
}

/**
  Emulate CAS and its ordering variants, returning the old lane in Rs.
**/
static int
EmulateCas(const HYP_INSTRUCTION *Instruction, HYP_FRAME *Frame, HYP_U64 Pstate)
{
  HYP_U64 Address    = MemoryAddress(Instruction, Frame, Pstate);
  HYP_U64 Mask       = MemoryMask(Instruction);
  HYP_U64 Compare[2] = {HypReadRegister(Frame, Instruction->Rs) & Mask, 0};
  HYP_U64 Value[2]   = {HypReadRegister(Frame, Instruction->Rt) & Mask, 0};
  HYP_U64 Old[2];
  int     Status;

  Status = HypMemoryAccess(Instruction, Address, Compare, Value, Old);
  if (Status != HypOk)
    return Status;

  HypWriteRegister(Frame, Instruction->Rs, Old[0] & Mask);

  return HypOk;
}

/**
  Emulate CASP, reading both input pairs before committing either result lane.
**/
static int EmulateCasp(
    const HYP_INSTRUCTION *Instruction, HYP_FRAME *Frame, HYP_U64 Pstate)
{
  HYP_U64 Address    = MemoryAddress(Instruction, Frame, Pstate);
  HYP_U64 Mask       = MemoryMask(Instruction);
  HYP_U64 Compare[2] = {
      HypReadRegister(Frame, Instruction->Rs) & Mask,
      HypReadRegister(Frame, Instruction->Rs + 1) & Mask};
  HYP_U64 Value[2] = {
      HypReadRegister(Frame, Instruction->Rt) & Mask,
      HypReadRegister(Frame, Instruction->Rt + 1) & Mask};
  HYP_U64 Old[2];
  int     Status;

  Status = HypMemoryAccess(Instruction, Address, Compare, Value, Old);
  if (Status != HypOk)
    return Status;

  HypWriteRegister(Frame, Instruction->Rs, Old[0] & Mask);
  HypWriteRegister(Frame, Instruction->Rs + 1, Old[1] & Mask);

  return HypOk;
}

/**
  Emulate LDAPR/B/H using the backend's stronger LDAR ordering.
**/
static int EmulateLdapr(
    const HYP_INSTRUCTION *Instruction, HYP_FRAME *Frame, HYP_U64 Pstate)
{
  HYP_U64 Address    = MemoryAddress(Instruction, Frame, Pstate);
  HYP_U64 Compare[2] = {0, 0};
  HYP_U64 Value[2]   = {0, 0};
  HYP_U64 Old[2];
  int     Status;

  Status = HypMemoryAccess(Instruction, Address, Compare, Value, Old);
  if (Status != HypOk)
    return Status;

  HypWriteRegister(Frame, Instruction->Rt, Old[0] & MemoryMask(Instruction));

  return HypOk;
}

/**
  Emulate LSE arithmetic/logical operations and SWP through the shared backend.

  All use the same Rs input and Rt result convention, including store aliases.
  Atomic.S selects the individual operation inside its exclusive-store loop.
**/
static int
EmulateRmw(const HYP_INSTRUCTION *Instruction, HYP_FRAME *Frame, HYP_U64 Pstate)
{
  HYP_U64 Address    = MemoryAddress(Instruction, Frame, Pstate);
  HYP_U64 Mask       = MemoryMask(Instruction);
  HYP_U64 Compare[2] = {HypReadRegister(Frame, Instruction->Rs) & Mask, 0};
  HYP_U64 Value[2]   = {Compare[0], 0};
  HYP_U64 Old[2];
  int     Status;

  Status = HypMemoryAccess(Instruction, Address, Compare, Value, Old);
  if (Status != HypOk)
    return Status;

  HypWriteRegister(Frame, Instruction->Rt, Old[0] & Mask);

  return HypOk;
}

/**
  Emulate CRC32/CRC32C without accessing guest memory or changing NZCV.
**/
static int EmulateCrc(const HYP_INSTRUCTION *Instruction, HYP_FRAME *Frame)
{
  HYP_U32 Crc   = (HYP_U32)HypReadRegister(Frame, Instruction->Rn);
  HYP_U64 Value = HypReadRegister(Frame, Instruction->Rs);
  HYP_U32 Bit;
  HYP_U32 Byte;

  for (Byte = 0; Byte < Instruction->Bytes; Byte++) {
    Crc ^= (HYP_U8)(Value >> (Byte * BITS_PER_BYTE));

    for (Bit = 0; Bit < BITS_PER_BYTE; Bit++)
      Crc = (Crc >> 1) ^ ((0U - (Crc & 1)) & Instruction->Polynomial);
  }

  HypWriteRegister(Frame, Instruction->Rt, Crc);

  return HypOk;
}

/**
  Decode an instruction and select its handler without modifying guest NZCV.

  Memory handlers commit register results only after HypMemoryAccess succeeds.

  @param[in]     Word    Faulting AArch64 instruction word.
  @param[in,out] Frame   Saved integer registers and banked stack pointers.
  @param[in]     Pstate  PSTATE of the context that executed the instruction.

  @return HypOk on success; otherwise a decode, state or memory-access status.
**/
int HypEmulate(HYP_U32 Word, HYP_FRAME *Frame, HYP_U64 Pstate)
{
  HYP_INSTRUCTION Instruction;
  int             Status;

  if (Pstate & PSTATE_AARCH32)
    return HypAarch32;

  Status = HypDecode(Word, &Instruction);
  if (Status != HypOk)
    return Status;

  switch (Instruction.Op) {
  case HypCas:
    return EmulateCas(&Instruction, Frame, Pstate);
  case HypCasp:
    return EmulateCasp(&Instruction, Frame, Pstate);
  case HypLdapr:
    return EmulateLdapr(&Instruction, Frame, Pstate);
  case HypCrc:
    return EmulateCrc(&Instruction, Frame);
  case HypAdd:
  case HypClr:
  case HypEor:
  case HypSet:
  case HypSmax:
  case HypSmin:
  case HypUmax:
  case HypUmin:
  case HypSwp:
    return EmulateRmw(&Instruction, Frame, Pstate);
  default:
    return HypUnknown;
  }
}
