/** @file
  Saved EL2 context and the offsets consumed by the assembly entry paths.
**/

#ifndef SOC899X_HYP_PROCESSOR_UPGRADE_FRAME_H
#define SOC899X_HYP_PROCESSOR_UPGRADE_FRAME_H

#define FRAME_X30 240
#define FRAME_SP0 248
#define FRAME_ELR 264
#define FRAME_ESR 280
#define FRAME_HPFAR 296
#define FRAME_SCTLR 304
#define FRAME_TTBR 312
#define FRAME_MAIR 328
#define FRAME_VBAR 336
#define FRAME_PAR 344
#define FRAME_EVENT 352
#define FRAME_HANDLED 360
#define FRAME_SIZE 368

#ifndef __ASSEMBLER__

#include "Types.h"

typedef struct {
  HYP_U64 X[31];
  HYP_U64 Sp0;
  HYP_U64 Sp1;
  HYP_U64 Elr;
  HYP_U64 Spsr;
  HYP_U64 Esr;
  HYP_U64 Far;
  HYP_U64 Hpfar;
  HYP_U64 Sctlr;
  HYP_U64 Ttbr;
  HYP_U64 Tcr;
  HYP_U64 Mair;
  HYP_U64 Vbar;
  HYP_U64 Par;
  HYP_U64 Event;
  HYP_U64 Handled;
} HYP_FRAME;

_Static_assert(sizeof(HYP_FRAME) == FRAME_SIZE, "HYP frame size changed");
_Static_assert(
    __builtin_offsetof(HYP_FRAME, X[30]) == FRAME_X30,
    "HYP X30 offset changed");
_Static_assert(
    __builtin_offsetof(HYP_FRAME, Sp0) == FRAME_SP0, "HYP SP0 offset changed");
_Static_assert(
    __builtin_offsetof(HYP_FRAME, Elr) == FRAME_ELR, "HYP ELR offset changed");
_Static_assert(
    __builtin_offsetof(HYP_FRAME, Esr) == FRAME_ESR, "HYP ESR offset changed");
_Static_assert(
    __builtin_offsetof(HYP_FRAME, Hpfar) == FRAME_HPFAR,
    "HYP HPFAR offset changed");
_Static_assert(
    __builtin_offsetof(HYP_FRAME, Sctlr) == FRAME_SCTLR,
    "HYP SCTLR offset changed");
_Static_assert(
    __builtin_offsetof(HYP_FRAME, Ttbr) == FRAME_TTBR,
    "HYP TTBR offset changed");
_Static_assert(
    __builtin_offsetof(HYP_FRAME, Mair) == FRAME_MAIR,
    "HYP MAIR offset changed");
_Static_assert(
    __builtin_offsetof(HYP_FRAME, Vbar) == FRAME_VBAR,
    "HYP VBAR offset changed");
_Static_assert(
    __builtin_offsetof(HYP_FRAME, Par) == FRAME_PAR, "HYP PAR offset changed");
_Static_assert(
    __builtin_offsetof(HYP_FRAME, Event) == FRAME_EVENT,
    "HYP event offset changed");
_Static_assert(
    __builtin_offsetof(HYP_FRAME, Handled) == FRAME_HANDLED,
    "HYP handled offset changed");

#endif
#endif
