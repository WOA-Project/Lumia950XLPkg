/** @file
  Fatal-only framebuffer reporting, independent of UEFI runtime services.
**/

#ifndef SOC899X_HYP_PROCESSOR_UPGRADE_DIAGNOSTICS_H
#define SOC899X_HYP_PROCESSOR_UPGRADE_DIAGNOSTICS_H

#include "ProcessorUpgrade.h"

/* Opt-in: counters, records, stall detection and the panel cost every trap. */
#ifndef HYP_DIAGNOSTICS
#define HYP_DIAGNOSTICS 0
#endif

/* Type-check a diagnostic statement, but emit it only in diagnostic builds. */
#define HYP_LOG(...)                                                           \
  do {                                                                         \
    if (HYP_DIAGNOSTICS) {                                                     \
      __VA_ARGS__;                                                             \
    }                                                                          \
  } while (0)

#define REPORT_X 24
#define REPORT_Y 24
#define REPORT_SCALE 3
#define REPORT_COLUMNS 32
#define REPORT_ROWS 20
#define REPORT_BACKGROUND 0x00800000U
#define REPORT_FOREGROUND 0x00FFFFFFU

extern HYP_DISPLAY_CONFIG   HypDisplayConfig;
extern volatile HYP_CPU_LOG HypDiagnostics[HYP_CPU_COUNT];
extern volatile HYP_U64     HypFatalRecord[4];

/**
  Show a recorded runtime panic. Return one only to the first reporting CPU.
**/
int HypReportPanic(HYP_U32 Cpu);

/**
  Refresh a successfully claimed panic panel after optional evidence capture.

  Only the caller receiving one from HypReportPanic may call this function.
**/
void HypUpdatePanic(HYP_U32 Cpu);

/**
  Show the unexpected EL2 exception captured by Entry.S on a reset CPU stack.
**/
void HypReportFatal(void);

#endif
