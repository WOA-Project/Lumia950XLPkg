/** @file
  Fatal HYP reports through the platform's reserved boot framebuffer.
**/

#include "Diagnostics.h"
#include "Arch.h"
#include "Runtime.h"
#include "font5x12.h"

HYP_DISPLAY_CONFIG HypDisplayConfig;
static HYP_U32     DisplayClaimed;

/**
  Draw one scaled character using the same font as the firmware console.
**/
static void PutCharacter(HYP_U32 Row, HYP_U32 Column, char Character)
{
  HYP_U32           X;
  HYP_U32           Y;
  HYP_U32           Dx;
  HYP_U32           Dy;
  HYP_U32           Bits;
  HYP_U32           FontIndex = ((HYP_U32)Character - ' ') * 2;
  volatile HYP_U32 *Pixels    = (volatile HYP_U32 *)HypDisplayConfig.Base;

  for (Y = 0; Y < FONT_HEIGHT; Y++) {
    Bits = font5x12[FontIndex + Y / (FONT_HEIGHT / 2)];
    Bits >>= (Y % (FONT_HEIGHT / 2)) * FONT_WIDTH;

    for (X = 0; X < FONT_WIDTH; X++) {
      if (!(Bits & (1U << X)))
        continue;

      for (Dy = 0; Dy < REPORT_SCALE; Dy++) {
        for (Dx = 0; Dx < REPORT_SCALE; Dx++) {
          HYP_U32 Px =
              REPORT_X + (Column * (FONT_WIDTH + 1) + X) * REPORT_SCALE + Dx;
          HYP_U32 Py = REPORT_Y + (Row * FONT_HEIGHT + Y) * REPORT_SCALE + Dy;

          Pixels[(HYP_U64)Py * HypDisplayConfig.Width + Px] = REPORT_FOREGROUND;
        }
      }
    }
  }
}

/**
  Draw an ASCII label, followed by a fixed-width hexadecimal value.
**/
static void PutValue(HYP_U32 Row, const char *Label, HYP_U64 Value)
{
  static const char Hex[] = "0123456789ABCDEF";
  HYP_U32           Column;

  for (Column = 0; Label[Column]; Column++)
    PutCharacter(Row, Column, Label[Column]);

  for (Column = 0; Column < 16; Column++)
    PutCharacter(Row, 10 + Column, Hex[(Value >> ((15 - Column) * 4)) & 15]);
}

/**
  Render a bounded report and clean its pixels to the display's point of view.

  The installer validates the framebuffer before enabling interception. A zero
  base means installation has not configured the display yet (also host tests).
**/
static int ShowReport(
    HYP_U32 Cpu, HYP_U32 Status, HYP_U64 Pc, HYP_U64 Esr, HYP_U64 Far,
    HYP_U64 Word, int Update)
{
  const char *Title =
      Status == HypEl2Exception ? "899X HYP EL2 FAULT" : "899X HYP STOP";
  HYP_U32 Width  = REPORT_COLUMNS * (FONT_WIDTH + 1) * REPORT_SCALE;
  HYP_U32 Height = REPORT_ROWS * FONT_HEIGHT * REPORT_SCALE;
  HYP_U32 X;
  HYP_U32 Y;
  HYP_U64 Line;
  HYP_U64 Start;
  HYP_U64 Old[2];
  HYP_U64 LineSize = CTR_WORD_BYTES
                     << ((READ_SYS(ctr_el0) >> CTR_DMINLINE_SHIFT) &
                         CTR_DMINLINE_MASK);
  volatile HYP_U32     *Pixels = (volatile HYP_U32 *)HypDisplayConfig.Base;
  volatile HYP_CPU_LOG *Log    = &HypDiagnostics[Cpu];

  if (!HypDisplayConfig.Base)
    return 0;

  if (!Update) {
    HypAtomic(
        (HYP_U64)&DisplayClaimed, sizeof(DisplayClaimed), HypSwp, 0, 0, 1, 0,
        Old);
    if (Old[0])
      return 0;
  }

  for (Y = REPORT_Y; Y < REPORT_Y + Height; Y++)
    for (X = REPORT_X; X < REPORT_X + Width; X++)
      Pixels[(HYP_U64)Y * HypDisplayConfig.Width + X] = REPORT_BACKGROUND;

  for (X = 0; Title[X]; X++)
    PutCharacter(0, X, Title[X]);

  PutValue(1, "STATUS", Status);
  PutValue(2, "CPU", Cpu);
  PutValue(3, "PC", Pc);
  PutValue(4, "ESR", Esr);
  PutValue(
      5, Status == HypBadPatch ? "ENTRY PC" : "FAR",
      Status == HypBadPatch ? Log->ActivePc : Far);
  PutValue(6, "EL1 PC", READ_SYS(elr_el1));
  PutValue(7, "EL1 ESR", READ_SYS(esr_el1));
  PutValue(8, "WORD", Word);
  PutValue(9, "ENTRIES", Log->Entries);
  PutValue(10, "EXEC", Log->Executions);
  PutValue(11, "WRITES", Log->Writes);
  PutValue(12, "REPEATS", Log->RepeatedFaults);
  PutValue(13, "PA", Log->FaultPa);
  PutValue(14, "PAR", Log->FaultPar);
  PutValue(15, "S2 PTE", Log->FaultPte);
  PutValue(16, Status == HypBadPatch ? "HW PC" : "HPFAR", Log->FaultHpfar);
  if (Status == HypBadPatch) {
    PutValue(17, "SOURCE PA", Log->PatchSourcePa);
    PutValue(18, "MEM WORD", Log->PatchMemoryWord);
    PutValue(19, "CHECK", Log->PatchCheck);
  }
  else {
    PutValue(17, "OWNER", Log->LockOwner);
    PutValue(18, "OWNER PC", Log->LockOwnerPc);
    PutValue(19, "OWNER ESR", Log->LockOwnerEsr);
  }

  for (Y = REPORT_Y; Y < REPORT_Y + Height; Y++) {
    Start = HypDisplayConfig.Base +
            ((HYP_U64)Y * HypDisplayConfig.Width + REPORT_X) *
                DISPLAY_BYTES_PER_PIXEL;

    for (Line = Start & ~(LineSize - 1);
         Line < Start + Width * DISPLAY_BYTES_PER_PIXEL; Line += LineSize)
      __asm__ volatile("dc cvac, %0" ::"r"(Line) : "memory");
  }

  __asm__ volatile("dsb sy" ::: "memory");

  return 1;
}

/**
  Persist the per-CPU record without depending on the guest's cache state.
**/
static void CleanLog(HYP_U32 Cpu)
{
  volatile HYP_CPU_LOG *Log = &HypDiagnostics[Cpu];
  HYP_U64               Address;

  for (Address = (HYP_U64)Log; Address < (HYP_U64)(Log + 1);
       Address += sizeof(HYP_U64))
    __asm__ volatile("dc cvac, %0" ::"r"(Address) : "memory");

  __asm__ volatile("dsb sy" ::: "memory");
}

int HypReportPanic(HYP_U32 Cpu)
{
  volatile HYP_CPU_LOG *Log = &HypDiagnostics[Cpu];

  CleanLog(Cpu);

  return ShowReport(
      Cpu, (HYP_U32)Log->Status, Log->Pc, Log->Esr, Log->Far, Log->Instruction,
      0);
}

void HypUpdatePanic(HYP_U32 Cpu)
{
  volatile HYP_CPU_LOG *Log = &HypDiagnostics[Cpu];

  CleanLog(Cpu);

  ShowReport(
      Cpu, (HYP_U32)Log->Status, Log->Pc, Log->Esr, Log->Far, Log->Instruction,
      1);
}

void HypReportFatal(void)
{
  HYP_U64 Mpidr = READ_SYS(mpidr_el1);
  HYP_U32 Cpu = (HYP_U32)(((Mpidr >> MPIDR_AFF1_SHIFT) & MPIDR_AFFINITY_MASK) *
                              CPUS_PER_CLUSTER +
                          (Mpidr & MPIDR_AFFINITY_MASK));
  HYP_U32 Index;

  for (Index = 0; Index < 4; Index++)
    __asm__ volatile("dc cvac, %0" ::"r"(&HypFatalRecord[Index]) : "memory");

  __asm__ volatile("dsb sy" ::: "memory");

  ShowReport(
      Cpu, HypEl2Exception, HypFatalRecord[1], HypFatalRecord[0],
      HypFatalRecord[2], 0, 0);
}
