/** @file
  Checked HYP entry/return trampolines and private EL2 exception vectors.
**/

.arch armv8-a

#include "Entry.h"

.section .shim.entry, "ax"
.global HypSync64, HypSync32, HypWake

/**
  Preserve scratch registers and identify a lower-AArch64 synchronous entry.
**/
HypSync64:
  stp x0, x1, [sp, #-16]!
  mov x1, #EVENT_SYNC64
  b .Lentry

/**
  Preserve scratch registers and identify a lower-AArch32 synchronous entry.
**/
HypSync32:
  stp x0, x1, [sp, #-16]!
  mov x1, #EVENT_SYNC32
  b .Lentry

/**
  Enter the payload before continuing the original powergate-wake sequence.
**/
HypWake:
  stp x0, x1, [sp, #-16]!
  mov x1, #EVENT_WAKE

.Lentry:
  mrs x0, sctlr_el2
  stp x0, x1, [sp, #-16]!
  mov x0, sp
  dc cvac, x0
  add x0, x0, #24
  dc cvac, x0
  mrs x0, sctlr_el2
  bic x0, x0, #SCTLR_M
  dsb sy
  msr sctlr_el2, x0
  isb
  b HypEntry

.section .shim.return, "ax"

/**
  Restore the original EL2 control state and return to the handled guest context.

  x0 holds the original SCTLR_EL2; the stack holds the restored guest x0/x1.
**/
HypReturnHandled:
  msr sctlr_el2, x0
  isb
  ldp x0, x1, [sp], #16
  eret

/**
  Recreate the stock AArch64 vector prologue before chaining an unclaimed trap.
**/
HypReturn64:
  msr sctlr_el2, x0
  isb
  ldp x0, x1, [sp], #16
  stp x30, x0, [sp, #-16]!
  b HypStock64

/**
  Recreate the stock AArch32 vector prologue before chaining an unclaimed trap.
**/
HypReturn32:
  msr sctlr_el2, x0
  isb
  ldp x0, x1, [sp], #16
  stp x30, x0, [sp, #-16]!
  b HypStock32

/**
  Restore the original EL2 mapping and continue after the replaced wake patch.
**/
HypReturnWake:
  msr sctlr_el2, x0
  isb
  ldp x0, x1, [sp], #16
  b HypStockWake

.section .text.entry, "ax"
.global HypEntry

/**
  Save the complete integer/mapping frame and dispatch on a private EL2 stack.

  The mapped shim has disabled translation. The old HYP stack is identity
  addressed during the transition. Discard its private cached aliases before
  reading the new frame, and clean/invalidate after the final private read
  before restoring the original mappings through the small return shim.
**/
HypEntry:
  sub x0, sp, #FRAME_SIZE
  add x1, sp, #(ENTRY_SIZE - FRAME_SIZE)
1:
  dc civac, x0
  add x0, x0, #16
  cmp x0, x1
  b.lo 1b
  dsb sy

  sub sp, sp, #FRAME_SIZE
  save_pair x2, x3, 16
  save_pair x4, x5, 32
  save_pair x6, x7, 48
  save_pair x8, x9, 64
  save_pair x10, x11, 80
  save_pair x12, x13, 96
  save_pair x14, x15, 112
  save_pair x16, x17, 128
  save_pair x18, x19, 144
  save_pair x20, x21, 160
  save_pair x22, x23, 176
  save_pair x24, x25, 192
  save_pair x26, x27, 208
  save_pair x28, x29, 224
  str x30, [sp, #FRAME_X30]

  ldr x0, [sp, #ENTRY_EVENT]
  str x0, [sp, #FRAME_EVENT]
  ldp x0, x1, [sp, #ENTRY_X0]
  stp x0, x1, [sp]

  mrs x0, sp_el0
  mrs x1, sp_el1
  stp x0, x1, [sp, #FRAME_SP0]
  mrs x0, elr_el2
  mrs x1, spsr_el2
  stp x0, x1, [sp, #FRAME_ELR]
  mrs x0, esr_el2
  mrs x1, far_el2
  stp x0, x1, [sp, #FRAME_ESR]
  mrs x0, hpfar_el2
  ldr x1, [sp, #ENTRY_SCTLR]
  stp x0, x1, [sp, #FRAME_HPFAR]

  mrs x0, ttbr0_el2
  mrs x1, tcr_el2
  stp x0, x1, [sp, #FRAME_TTBR]
  mrs x0, mair_el2
  mrs x1, vbar_el2
  stp x0, x1, [sp, #FRAME_MAIR]
  mrs x0, par_el1
  str x0, [sp, #FRAME_PAR]
  mov x19, sp

  /* The small mapped shim disabled translation before branching here. */
  ldr x0, =HypStage1
  msr ttbr0_el2, x0
  ldr x0, =EL2_IDENTITY_TCR
  msr tcr_el2, x0
  ldr x0, =EL2_PRIVATE_MAIR
  msr mair_el2, x0
  tlbi alle2
  dsb sy
  isb
  mrs x0, sctlr_el2
  orr x0, x0, #SCTLR_M
  orr x0, x0, #SCTLR_C
  orr x0, x0, #SCTLR_I
  msr sctlr_el2, x0
  isb
  ldr x0, =HypVectors
  msr vbar_el2, x0
  isb

  /* Discard private cache aliases of the frame just written with MMU off. */
  mov x0, x19
  add x1, x19, #ENTRY_SIZE
1:
  dc ivac, x0
  add x0, x0, #16
  cmp x0, x1
  b.lo 1b
  dsb sy

  mrs x0, mpidr_el1
  ubfx x1, x0, #8, #8
  and x0, x0, #255
  add x0, x0, x1, lsl #2
  cmp x0, #CPU_COUNT
  b.hs HypFatal
  ldr x1, =HypStacks
  add x1, x1, x0, lsl #CPU_STACK_SHIFT
  add sp, x1, #CPU_STACK_PAGES, lsl #12

  mov x0, x19
  bl HypDispatch
  str x0, [x19, #FRAME_HANDLED]
  mov sp, x19

  ldp x0, x1, [sp]
  stp x0, x1, [sp, #ENTRY_X0]

  ldp x0, x1, [sp, #FRAME_SP0]
  msr sp_el0, x0
  msr sp_el1, x1
  ldp x0, x1, [sp, #FRAME_ELR]
  msr elr_el2, x0
  msr spsr_el2, x1
  ldr x0, [sp, #FRAME_PAR]
  msr par_el1, x0
  ldr x2, [sp, #FRAME_VBAR]

  /* Finish private-frame reads before publishing and discarding its aliases. */
  mov x0, sp
  add x1, sp, #ENTRY_SIZE
1:
  dc civac, x0
  add x0, x0, #16
  cmp x0, x1
  b.lo 1b
  dsb sy

  msr vbar_el2, x2
  mrs x0, sctlr_el2
  bic x0, x0, #SCTLR_M
  dsb sy
  msr sctlr_el2, x0
  isb
  ldp x0, x1, [sp, #FRAME_TTBR]
  msr ttbr0_el2, x0
  msr tcr_el2, x1
  ldr x0, [sp, #FRAME_MAIR]
  msr mair_el2, x0
  tlbi alle2
  dsb sy
  isb

  ldr x0, [sp, #FRAME_EVENT]
  cmp x0, #EVENT_WAKE
  b.eq .Lwake_return
  ldr x1, [sp, #FRAME_HANDLED]
  cbnz x1, .Lhandled
  cbnz x0, .Lchain32
  ldr x0, [sp, #FRAME_SCTLR]
  restore_registers
  b HypReturn64

.Lchain32:
  ldr x0, [sp, #FRAME_SCTLR]
  restore_registers
  b HypReturn32

.Lhandled:
  ldr x0, [sp, #FRAME_SCTLR]
  restore_registers
  b HypReturnHandled

.Lwake_return:
  ldr x0, [sp, #FRAME_SCTLR]
  restore_registers
  b HypReturnWake

.ltorg

.section .text.vectors, "ax"
.balign 2048
.global HypVectors
HypVectors:
.rept 16
  b HypFatal
  .space 124
.endr

.text
.global HypFatal

/**
  Capture an unexpected EL2 exception in HypFatalRecord and stop the CPU.

  The record contains ESR_EL2, ELR_EL2, FAR_EL2 and SPSR_EL2, in that order.
**/
HypFatal:
  ldr x0, =HypFatalRecord
  mrs x1, esr_el2
  mrs x2, elr_el2
  stp x1, x2, [x0]
  mrs x1, far_el2
  mrs x2, spsr_el2
  stp x1, x2, [x0, #16]
  dsb sy

  /* Discard the failed call chain; reporting never returns to the guest. */
  mrs x0, mpidr_el1
  ubfx x1, x0, #8, #8
  and x0, x0, #255
  add x0, x0, x1, lsl #2
  cmp x0, #CPU_COUNT
  b.hs 1f
  ldr x1, =HypStacks
  add x1, x1, x0, lsl #CPU_STACK_SHIFT
  add sp, x1, #CPU_STACK_PAGES, lsl #12
  bl HypReportFatal
1:
  wfe
  b 1b
