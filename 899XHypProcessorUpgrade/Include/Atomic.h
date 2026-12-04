/** @file
  Shared C/assembly operation IDs for the Armv8.0 atomic backend.
**/

#ifndef SOC899X_HYP_PROCESSOR_UPGRADE_ATOMIC_H
#define SOC899X_HYP_PROCESSOR_UPGRADE_ATOMIC_H

#define ATOMIC_ADD 0
#define ATOMIC_CLR 1
#define ATOMIC_EOR 2
#define ATOMIC_SET 3
#define ATOMIC_SMAX 4
#define ATOMIC_SMIN 5
#define ATOMIC_UMAX 6
#define ATOMIC_UMIN 7
#define ATOMIC_SWP 8
#define ATOMIC_CAS 9
#define ATOMIC_CASP 10
#define ATOMIC_LDAPR 11
#define ATOMIC_CRC 12

#ifdef __ASSEMBLER__

/* clang-format off */
.macro read_vector number
  str q\number, [x1]
  ret
.endm
/* clang-format on */

#else

enum {
  HypAdd   = ATOMIC_ADD,
  HypClr   = ATOMIC_CLR,
  HypEor   = ATOMIC_EOR,
  HypSet   = ATOMIC_SET,
  HypSmax  = ATOMIC_SMAX,
  HypSmin  = ATOMIC_SMIN,
  HypUmax  = ATOMIC_UMAX,
  HypUmin  = ATOMIC_UMIN,
  HypSwp   = ATOMIC_SWP,
  HypCas   = ATOMIC_CAS,
  HypCasp  = ATOMIC_CASP,
  HypLdapr = ATOMIC_LDAPR,
  HypCrc   = ATOMIC_CRC
};

#endif
#endif
