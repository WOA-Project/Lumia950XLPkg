/** @file
  Whitelisted CPU feature reads and guest-visible emulation capabilities.
**/

#ifndef SOC899X_HYP_PROCESSOR_UPGRADE_FEATURES_H
#define SOC899X_HYP_PROCESSOR_UPGRADE_FEATURES_H

#include "Arch.h"

/* ID registers use S3_0_C0_CRm_Op2; CRm selects a feature-register group. */
#define ID_KEY(Crm, Op2) SYSREG_KEY(3U, 0U, 0U, Crm, Op2)
#define ID_CRM_LEGACY_FEATURES 1U
#define ID_CRM_LEGACY_INSTRUCTIONS 2U
#define ID_CRM_MEDIA 3U
#define ID_CRM_AA64_PROCESSOR 4U
#define ID_CRM_AA64_DEBUG 5U
#define ID_CRM_AA64_INSTRUCTIONS 6U
#define ID_CRM_AA64_MEMORY 7U

#define ID_AA64ISAR0 ID_KEY(ID_CRM_AA64_INSTRUCTIONS, 0U)
#define ID_AA64ISAR1 ID_KEY(ID_CRM_AA64_INSTRUCTIONS, 1U)
#define ID_AA64MMFR2 ID_KEY(ID_CRM_AA64_MEMORY, 2U)
#define ID_AA64ZFR0 ID_KEY(ID_CRM_AA64_PROCESSOR, 4U)

/* Trapped LSE/RCpc is far slower than Armv8.0 code, so hide both by default and
   let feature-detecting software use its fallbacks. Emulation is unaffected. */
#ifndef HYP_ADVERTISE_EMULATED
#define HYP_ADVERTISE_EMULATED 0
#endif

/* Each advertised feature occupies a four-bit architectural version field. */
#define ID_FEATURE_MASK 0xFULL
#define ISAR0_CRC32_SHIFT 16
#define ISAR0_ATOMIC_SHIFT 20
#define ISAR1_LRCPC_SHIFT 20
#define ISAR0_CRC32_MASK (ID_FEATURE_MASK << ISAR0_CRC32_SHIFT)
#define ISAR0_ATOMIC_MASK (ID_FEATURE_MASK << ISAR0_ATOMIC_SHIFT)
#define ISAR0_CRC32_SUPPORTED (1ULL << ISAR0_CRC32_SHIFT)
#define ISAR0_ATOMIC_LSE (2ULL << ISAR0_ATOMIC_SHIFT)
#define ISAR1_LRCPC_MASK (ID_FEATURE_MASK << ISAR1_LRCPC_SHIFT)
#define ISAR1_LRCPC_SUPPORTED (1ULL << ISAR1_LRCPC_SHIFT)

/* Expand a native ID-register read into a switch case with explicit output. */
#define HYP_READ_ID_CASE(Crm, Op2, Name, Output)                               \
  case ID_KEY(Crm, Op2):                                                       \
    *(Output) = READ_SYS(Name);                                                \
    break

/**
  Read an ID register, hiding emulated LSE/RCpc unless HYP_ADVERTISE_EMULATED.

  @param[in]  Encoding  Packed Op0/Op1/CRn/CRm/Op2 key from SYSREG_KEY.
  @param[out] Value     Guest-visible feature value, valid only on success.

  @return HypOk or HypUnknown for a register delegated to stock HYP.
**/
int HypReadId(HYP_U32 Encoding, HYP_U64 *Value);

#endif
