// clang-format Language: Cpp
/** @file
  Private entry-shim layout, EL2 control values and assembly register helpers.
**/

#ifndef SOC899X_HYP_PROCESSOR_UPGRADE_ENTRY_H
#define SOC899X_HYP_PROCESSOR_UPGRADE_ENTRY_H

#include "Frame.h"
#include "Topology.h"

/* The mapped shim spills SCTLR/event and x0/x1 above HYP_FRAME. */
#define ENTRY_SCTLR FRAME_SIZE
#define ENTRY_EVENT (ENTRY_SCTLR + 8)
#define ENTRY_X0 (ENTRY_SCTLR + 16)
#define ENTRY_SIZE (ENTRY_X0 + 16)

/* Stock EL2 state kept above the resident frame, at the top of each stack. */
#define RESIDENT_TTBR 0
#define RESIDENT_MAIR 16
#define RESIDENT_SCTLR 32
#define RESIDENT_SP 40
#define RESIDENT_SIZE 48

/* Above it, one cached vector hook per synchronous slot, indexed by the vector
   PC. They persist while other paths use the stack below them. */
#define HOOK_ELR 0
#define HOOK_ESR 8
#define HOOK_HANDLER 16
#define HOOK_OPERAND 24
#define HOOK_SHIFT 5
#define HOOK_AREA_SIZE (4 << HOOK_SHIFT)

/* HCR_EL2.FMO/IMO/AMO: asynchronous exceptions routed to stock HYP vectors. */
#define HCR_ASYNC_ROUTING 0x38

#define EVENT_SYNC64 0
#define EVENT_SYNC32 1
#define EVENT_WAKE 2
#define CPU_COUNT SOC899X_CPU_COUNT
#define CPU_STACK_SHIFT SOC899X_CPU_STACK_SHIFT
#define CPU_STACK_PAGES (1 << (CPU_STACK_SHIFT - 12))

#define SCTLR_M 0x0001
#define SCTLR_C 0x0004
#define SCTLR_I 0x1000

/* 4 KiB, inner-shareable WBWA tables; 32-bit VA and 40-bit PA, with RES1. */
#define EL2_IDENTITY_TCR 0x80823520
/* MAIR slots: WB, Device-nGnRE, NC, Device-nGnRnE (zero in slot three). */
#define EL2_PRIVATE_MAIR 0x4404FF

#ifdef __ASSEMBLER__

/* clang-format off */
.macro save_pair a, b, offset
  stp \a, \b, [sp, #\offset]
.endm

.macro copy_frame source, destination
  mov x2, \source
  mov x3, \destination
  add x4, x2, #FRAME_SIZE
1:
  ldp x0, x1, [x2], #16
  stp x0, x1, [x3], #16
  cmp x2, x4
  b.lo 1b
.endm

.macro load_registers
  ldp x2, x3, [sp, #16]
  ldp x4, x5, [sp, #32]
  ldp x6, x7, [sp, #48]
  ldp x8, x9, [sp, #64]
  ldp x10, x11, [sp, #80]
  ldp x12, x13, [sp, #96]
  ldp x14, x15, [sp, #112]
  ldp x16, x17, [sp, #128]
  ldp x18, x19, [sp, #144]
  ldp x20, x21, [sp, #160]
  ldp x22, x23, [sp, #176]
  ldp x24, x25, [sp, #192]
  ldp x26, x27, [sp, #208]
  ldp x28, x29, [sp, #224]
  ldr x30, [sp, #FRAME_X30]
.endm

.macro restore_registers
  load_registers
  add sp, sp, #ENTRY_X0
.endm
/* clang-format on */

#endif
#endif
