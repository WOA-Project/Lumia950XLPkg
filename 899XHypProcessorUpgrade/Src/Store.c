/** @file
  Complete native writes to protected code without a guest retry window.
**/

#include "Store.h"
#include "Arch.h"
#include "Memory.h"
#include "Patches.h"

static HYP_U64 SignExtend(HYP_U64 Value, HYP_U32 Bits)
{
  HYP_U64 Sign = 1ULL << (Bits - 1);

  return (Value ^ Sign) - Sign;
}

static HYP_U64 ReadBase(const HYP_FRAME *Frame, HYP_U32 Register)
{
  if (Register != REGISTER_SP_OR_ZR)
    return HypReadRegister(Frame, Register);

  return (Frame->Spsr & PSTATE_MODE_MASK) == PSTATE_EL1H ? Frame->Sp1
                                                         : Frame->Sp0;
}

static int DecodeStore(HYP_U32 Word, const HYP_FRAME *Frame, HYP_STORE *Store)
{
  HYP_U32 Size = Word >> INSTRUCTION_SIZE_SHIFT;
  HYP_U32 Mode;
  HYP_U32 Op;
  HYP_U32 Rm;
  HYP_U32 Index;
  HYP_U64 Offset;
  int     Single = (Word & ST_SINGLE_MASK) == ST_SINGLE_ENCODING;

  Store->Base         = (Word >> INSTRUCTION_RN_SHIFT) & REGISTER_MASK;
  Store->Address      = ReadBase(Frame, Store->Base);
  Store->Bytes        = 1U << Size;
  Store->Count        = 1;
  Store->Registers[0] = Word & REGISTER_MASK;
  Store->Vector       = (Word & STORE_VECTOR) != 0;

  if ((Word & SYSTEM_REGISTER_MASK) == DC_ZVA_ENCODING) {
    Store->Address = HypReadRegister(Frame, Word & REGISTER_MASK);
    Store->Bytes   = 4U << (READ_SYS(dczid_el0) & DCZID_SIZE_MASK);
    Store->Zero    = 1;
    Store->Vector  = 0;
    if (Store->Bytes > STORE_MAX_ZERO_BYTES)
      return HypUnknown;
    Store->Address &= ~((HYP_U64)Store->Bytes - 1);
    return HypOk;
  }

  if ((Word & STLR_MASK) == STLR_ENCODING) {
    Store->Release = 1;
    Store->Vector  = 0;
    return HypOk;
  }

  if ((Word & STORE_PAIR_MASK) == STORE_PAIR_ENCODING) {
    if (Size == 3 || (!Store->Vector && Size == 1))
      return HypUnknown;
    Store->Bytes        = Store->Vector ? 4U << Size : 4U << (Size >> 1);
    Store->Count        = 2;
    Store->Registers[1] = (Word >> INSTRUCTION_RT2_SHIFT) & REGISTER_MASK;
    Mode                = (Word >> STORE_PAIR_MODE_SHIFT) & STORE_MODE_MASK;
    Offset = SignExtend((Word >> STP_IMMEDIATE_SHIFT) & STP_IMMEDIATE_MASK, 7) *
             Store->Bytes;
    Store->UpdateBase = Mode == STORE_POSTINDEX || Mode == STORE_PREINDEX;
    Store->Writeback  = Store->Address + Offset;
    if (Mode != STORE_POSTINDEX)
      Store->Address += Offset;
    return HypOk;
  }

  if (Single || (Word & ST1_MULTIPLE_MASK) == ST1_MULTIPLE_ENCODING) {
    if (Single) {
      Op           = (Word >> ST_SINGLE_OPCODE_SHIFT) & ST_SINGLE_OPCODE_MASK;
      Size         = (Word >> ST1_ELEMENT_SHIFT) & ST1_ELEMENT_MASK;
      Store->Count = 1 + ((Op & 1) << 1) + ((Word >> ST_SINGLE_R_SHIFT) & 1);
      Store->VectorOffset =
          (Word & ST1_Q ? 8 : 0) + (Word & ST_SINGLE_S ? 4 : 0);
      switch (Op >> 1) {
      case 0:
        Store->Bytes = 1;
        Store->VectorOffset += Size;
        break;
      case 1:
        if (Size & 1)
          return HypUnknown;
        Store->Bytes = 2;
        Store->VectorOffset += Size;
        break;
      case 2:
        if ((Size & 2) || (Size && (Word & ST_SINGLE_S)))
          return HypUnknown;
        Store->Bytes = Size ? 8 : 4;
        break;
      default:
        return HypUnknown;
      }
    }
    else {
      Op = (Word >> ST1_OPCODE_SHIFT) & ST1_OPCODE_MASK;
      switch (Op) {
      case 7:
        Store->Count = 1;
        break;
      case 10:
        Store->Count = 2;
        break;
      case 6:
        Store->Count = 3;
        break;
      case 2:
        Store->Count = 4;
        break;
      default:
        return HypUnknown;
      }

      Store->Bytes     = Word & ST1_Q ? STORE_VECTOR_BYTES : sizeof(HYP_U64);
      Store->Alignment = 1U << ((Word >> ST1_ELEMENT_SHIFT) & ST1_ELEMENT_MASK);
    }
    Store->Vector = 1;
    for (Index = 1; Index < Store->Count; Index++)
      Store->Registers[Index] = (Store->Registers[0] + Index) & REGISTER_MASK;

    Rm = (Word >> INSTRUCTION_RS_SHIFT) & REGISTER_MASK;
    if (Word & ST1_POSTINDEX) {
      Store->UpdateBase = 1;
      Store->Writeback  = Store->Address + (Rm == REGISTER_SP_OR_ZR
                                                ? Store->Count * Store->Bytes
                                                : HypReadRegister(Frame, Rm));
    }
    else if (Rm != 0)
      return HypUnknown;
    return HypOk;
  }

  Op = (Word >> STORE_OP_SHIFT) & STORE_OP_MASK;
  if (Store->Vector && Op == STORE_Q_OP && Size == 0)
    Store->Bytes = STORE_VECTOR_BYTES;
  else if (Op != 0)
    return HypUnknown;

  if ((Word & STORE_UNSIGNED_MASK) == STORE_UNSIGNED_ENCODING) {
    Store->Address +=
        ((Word >> STR_IMMEDIATE_SHIFT) & STR_IMMEDIATE_MASK) * Store->Bytes;
    return HypOk;
  }

  if ((Word & STORE_OTHER_MASK) != STORE_OTHER_ENCODING)
    return HypUnknown;

  Mode = (Word >> STORE_MODE_SHIFT) & STORE_MODE_MASK;
  if (Word & STORE_REGISTER_OFFSET) {
    if (Mode != STORE_UNPRIVILEGED)
      return HypUnknown;
    Rm     = (Word >> INSTRUCTION_RS_SHIFT) & REGISTER_MASK;
    Offset = HypReadRegister(Frame, Rm);
    Op     = (Word >> STORE_EXTEND_SHIFT) & STORE_EXTEND_MASK;
    if (Op == STORE_UXTW)
      Offset &= 0xFFFFFFFFULL;
    else if (Op == STORE_SXTW)
      Offset = SignExtend(Offset & 0xFFFFFFFFULL, 32);
    else if (Op != STORE_LSL && Op != STORE_SXTX)
      return HypUnknown;
    if (Word & STORE_SCALED)
      Offset *= Store->Bytes;
    Store->Address += Offset;
    return HypOk;
  }

  if (Mode == STORE_UNPRIVILEGED) {
    if (Store->Vector)
      return HypUnknown;
    Store->User = 1;
  }
  Offset = SignExtend((Word >> STORE_UNSCALED_SHIFT) & STORE_UNSCALED_MASK, 9);
  Store->UpdateBase = Mode == STORE_POSTINDEX || Mode == STORE_PREINDEX;
  Store->Writeback  = Store->Address + Offset;
  if (Mode != STORE_POSTINDEX)
    Store->Address += Offset;
  return HypOk;
}

static void WriteValue(HYP_U64 Address, HYP_U64 Value, HYP_U32 Bytes)
{
  HYP_U32 Index;

  if (!(Address & (Bytes - 1))) {
    switch (Bytes) {
    case 1:
      *(volatile HYP_U8 *)Address = (HYP_U8)Value;
      return;
    case 2:
      *(volatile HYP_U16 *)Address = (HYP_U16)Value;
      return;
    case 4:
      *(volatile HYP_U32 *)Address = (HYP_U32)Value;
      return;
    case 8:
      *(volatile HYP_U64 *)Address = Value;
      return;
    }
  }

  for (Index = 0; Index < Bytes; Index++)
    *(volatile HYP_U8 *)(Address + Index) =
        (HYP_U8)(Value >> (Index * BITS_PER_BYTE));
}

/**
  Validate the entire write before restoring patches or changing guest state.

  All stores complete under the dispatch lock, including writes from a
  different code page. The destination remains XN until the next refetch.
**/
int HypStoreInstruction(HYP_FRAME *Frame, HYP_U64 FaultPa, HYP_U32 Word)
{
  HYP_STORE Store                           = {0};
  HYP_U64   Values[STORE_REGISTER_COUNT][2] = {{0}};
  HYP_U64   Pa[EL2_STORE_PAGE_COUNT];
  HYP_U64   Destination[EL2_STORE_PAGE_COUNT];
  HYP_U32   NonCacheable[EL2_STORE_PAGE_COUNT];
  HYP_U64   Address;
  HYP_U64   Physical;
  HYP_U64   WriteAddress;
  HYP_U64   FarOffset;
  HYP_U32   Access = HypAccessWrite | HypAccessNormal | HypAccessNonCacheable;
  HYP_U32   Length;
  HYP_U32   Alignment;
  HYP_U32   First;
  HYP_U32   Pages;
  HYP_U32   Index;
  HYP_U32   Lane;
  HYP_U32   Byte;
  HYP_U32   Count;
  HYP_U64   Value;
  int       Status;

  if (Frame->Spsr & PSTATE_AARCH32)
    return HypAarch32;
  Status = DecodeStore(Word, Frame, &Store);
  if (Status != HypOk)
    return Status;

  Alignment = Store.Alignment ? Store.Alignment : Store.Bytes;
  if (Store.Address & (Alignment - 1)) {
    if (Store.Release || (READ_SYS(sctlr_el1) & SCTLR_ALIGNMENT))
      return HypAlignment;
  }
  Length    = Store.Bytes * Store.Count;
  FarOffset = Frame->Far - Store.Address;
  if (FarOffset >= Length)
    return HypUnexpectedAbort;
  if (Store.User || (Frame->Spsr & PSTATE_MODE_MASK) == PSTATE_EL0T)
    Access |= HypAccessUser;

  First = HYP_PAGE_SIZE - (Store.Address & PAGE_OFFSET_MASK);
  if (First > Length)
    First = Length;
  Status = HypTranslate(Store.Address, Access, &Pa[0]);
  if (Status != HypOk)
    return Status;
  NonCacheable[0] = (READ_SYS(par_el1) >> PAR_ATTRIBUTE_SHIFT) == PAR_NORMAL_NC;
  Pa[1]           = Pa[0];
  NonCacheable[1] = NonCacheable[0];
  Pages           = First < Length ? 2 : 1;
  if (First < Length) {
    Status = HypTranslate(Store.Address + First, Access, &Pa[1]);
    if (Status != HypOk)
      return Status;
    NonCacheable[1] =
        (READ_SYS(par_el1) >> PAR_ATTRIBUTE_SHIFT) == PAR_NORMAL_NC;
    if ((Pa[0] & ~PAGE_OFFSET_MASK) == (Pa[1] & ~PAGE_OFFSET_MASK) &&
        NonCacheable[0] != NonCacheable[1])
      return HypNotRam;
  }
  Physical = FarOffset < First ? Pa[0] + FarOffset : Pa[1] + FarOffset - First;
  if (Physical != FaultPa)
    return HypTranslation;

  for (Index = 0; !Store.Zero && Index < Store.Count; Index++) {
    if (Store.Vector) {
      HypReadVector(Store.Registers[Index], Values[Index]);
      if (Store.VectorOffset)
        Values[Index][0] =
            Values[Index][Store.VectorOffset / sizeof(HYP_U64)] >>
            ((Store.VectorOffset % sizeof(HYP_U64)) * BITS_PER_BYTE);
    }
    else
      Values[Index][0] = HypReadRegister(Frame, Store.Registers[Index]);
  }

  HypMakeWritable(Pa[0] & ~PAGE_OFFSET_MASK);
  if (First < Length &&
      (Pa[0] & ~PAGE_OFFSET_MASK) != (Pa[1] & ~PAGE_OFFSET_MASK))
    HypMakeWritable(Pa[1] & ~PAGE_OFFSET_MASK);
  for (Index = 0; Index < Pages; Index++)
    Destination[Index] =
        NonCacheable[Index] ? HypMapNonCacheable(Index, Pa[Index]) : Pa[Index];
  if (Store.Release)
    __asm__ volatile("dmb sy" ::: "memory");

  for (Index = 0; Index < Length; Index += Count) {
    Address = Store.Address + Index;
    WriteAddress =
        Index < First ? Destination[0] + Index : Destination[1] + Index - First;
    Lane  = Index / Store.Bytes;
    Byte  = Index % Store.Bytes;
    Count = Store.Zero ? sizeof(HYP_U64) : Store.Bytes - Byte;
    if (Count > sizeof(HYP_U64) - (Byte % sizeof(HYP_U64)))
      Count = sizeof(HYP_U64) - (Byte % sizeof(HYP_U64));
    if (Count > HYP_PAGE_SIZE - (Address & PAGE_OFFSET_MASK))
      Count = HYP_PAGE_SIZE - (Address & PAGE_OFFSET_MASK);
    Value = Store.Zero ? 0
                       : Values[Lane][Byte / sizeof(HYP_U64)] >>
                             ((Byte % sizeof(HYP_U64)) * BITS_PER_BYTE);
    WriteValue(WriteAddress, Value, Count);
  }

  for (Index = 0; Index < Pages; Index++)
    if (NonCacheable[Index])
      HypUnmapNonCacheable(Index);

  if (Store.UpdateBase) {
    if (Store.Base != REGISTER_SP_OR_ZR)
      HypWriteRegister(Frame, Store.Base, Store.Writeback);
    else if ((Frame->Spsr & PSTATE_MODE_MASK) == PSTATE_EL1H)
      Frame->Sp1 = Store.Writeback;
    else
      Frame->Sp0 = Store.Writeback;
  }
  Frame->Spsr &= ~PSTATE_SINGLE_STEP;
  Frame->Elr += INSTRUCTION_SIZE;
  return HypOk;
}
