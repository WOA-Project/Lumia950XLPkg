/** @file
  Armv8.0 LL/SC backend for guest LSE atomics and ordered loads.
**/

.arch armv8-a

#include "Atomic.h"

.text
.global HypAtomic
.type HypAtomic, %function

/**
  Execute a validated memory operation using the AAPCS64 arguments in x0-x7.

  x0 is the operand address, w1 the lane width and w2 the operation.
  x3/x4 are the comparison lanes, x5/x6 the replacement lanes and x7 the
  two-lane result buffer. The full interface is declared in ProcessorUpgrade.h.
**/
HypAtomic:
  cmp w2, #ATOMIC_LDAPR
  b.eq .Lload
  cmp w2, #ATOMIC_CASP
  b.ne .Lretry
  cmp w1, #8
  b.eq .Lpair

  orr x3, x3, x4, lsl #32
  orr x5, x5, x6, lsl #32
  mov w1, #8
  mov w2, #ATOMIC_CAS
  mov x15, x30
  bl .Lsingle

  ldp x8, x9, [x7]
  lsr x9, x8, #32
  mov w8, w8
  stp x8, x9, [x7]
  ret x15

.Lretry:
  /* No calls or stack spills between the exclusive load and store. */
  mov x15, x30
  bl .Lsingle
  ret x15

.Lsingle:
  cmp w1, #1
  b.eq .Lbyte
  cmp w1, #2
  b.eq .Lhalf
  cmp w1, #4
  b.eq .Lword

  ldaxr x8, [x0]
  b .Lcompute

.Lbyte:
  ldaxrb w8, [x0]
  b .Lcompute

.Lhalf:
  ldaxrh w8, [x0]
  b .Lcompute

.Lword:
  ldaxr w8, [x0]

.Lcompute:
  cmp w2, #ATOMIC_CAS
  b.eq .Lcas
  cmp w2, #ATOMIC_SWP
  b.eq .Lswap
  cmp w2, #ATOMIC_ADD
  b.eq .Ladd
  cmp w2, #ATOMIC_CLR
  b.eq .Lclear
  cmp w2, #ATOMIC_EOR
  b.eq .Leor
  cmp w2, #ATOMIC_SET
  b.eq .Lset
  cmp w2, #ATOMIC_UMAX
  b.hs .Lunsigned

  cmp w1, #1
  b.eq .Lsigned_byte
  cmp w1, #2
  b.eq .Lsigned_half
  cmp w1, #4
  b.eq .Lsigned_word

  mov x11, x8
  mov x12, x5
  b .Lsigned

.Lsigned_byte:
  sxtb x11, w8
  sxtb x12, w5
  b .Lsigned

.Lsigned_half:
  sxth x11, w8
  sxth x12, w5
  b .Lsigned

.Lsigned_word:
  sxtw x11, w8
  sxtw x12, w5

.Lsigned:
  cmp x11, x12
  csel x11, x8, x5, ge
  csel x12, x8, x5, le
  cmp w2, #ATOMIC_SMAX
  csel x11, x11, x12, eq
  b .Lstore

.Lunsigned:
  cmp x8, x5
  csel x11, x8, x5, hs
  csel x12, x8, x5, ls
  cmp w2, #ATOMIC_UMAX
  csel x11, x11, x12, eq
  b .Lstore

.Lcas:
  cmp x8, x3
  b.ne .Lfailed_compare

.Lswap:
  mov x11, x5
  b .Lstore

.Ladd:
  add x11, x8, x5
  b .Lstore

.Lclear:
  bic x11, x8, x5
  b .Lstore

.Leor:
  eor x11, x8, x5
  b .Lstore

.Lset:
  orr x11, x8, x5

.Lstore:
  cmp w1, #1
  b.eq .Lstore_byte
  cmp w1, #2
  b.eq .Lstore_half
  cmp w1, #4
  b.eq .Lstore_word

  stlxr w10, x11, [x0]
  b .Lcheck

.Lstore_byte:
  stlxrb w10, w11, [x0]
  b .Lcheck

.Lstore_half:
  stlxrh w10, w11, [x0]
  b .Lcheck

.Lstore_word:
  stlxr w10, w11, [x0]

.Lcheck:
  cbnz w10, .Lsingle
  b .Ldone

.Lfailed_compare:
  clrex

.Ldone:
  stp x8, xzr, [x7]
  ret

.Lpair:
  ldaxp x8, x9, [x0]
  cmp x8, x3
  ccmp x9, x4, #0, eq
  csel x11, x5, x8, eq
  csel x12, x6, x9, eq

  /* Validate both halves even on mismatch: LDXP alone is not atomic. */
  stlxp w10, x11, x12, [x0]
  cbnz w10, .Lpair

  stp x8, x9, [x7]
  ret

.Lload:
  cmp w1, #1
  b.eq .Lload_byte
  cmp w1, #2
  b.eq .Lload_half
  cmp w1, #4
  b.eq .Lload_word

  ldar x8, [x0]
  b .Ldone

.Lload_byte:
  ldarb w8, [x0]
  b .Ldone

.Lload_half:
  ldarh w8, [x0]
  b .Ldone

.Lload_word:
  ldar w8, [x0]
  b .Ldone

.size HypAtomic, .-HypAtomic

/**
  Snapshot one live guest SIMD register without changing SIMD or FP state.
**/
.global HypReadVector
.type HypReadVector, %function
HypReadVector:
  adr x2, .Lread_vectors
  add x2, x2, x0, lsl #3
  br x2

.Lread_vectors:
  read_vector 0
  read_vector 1
  read_vector 2
  read_vector 3
  read_vector 4
  read_vector 5
  read_vector 6
  read_vector 7
  read_vector 8
  read_vector 9
  read_vector 10
  read_vector 11
  read_vector 12
  read_vector 13
  read_vector 14
  read_vector 15
  read_vector 16
  read_vector 17
  read_vector 18
  read_vector 19
  read_vector 20
  read_vector 21
  read_vector 22
  read_vector 23
  read_vector 24
  read_vector 25
  read_vector 26
  read_vector 27
  read_vector 28
  read_vector 29
  read_vector 30
  read_vector 31
.size HypReadVector, .-HypReadVector
