/** @file
  Native ID-register whitelist and conservative guest feature advertisement.
**/

#include "Features.h"

/**
  Read a whitelisted ID register and apply the emulation advertisement policy.
**/
int HypReadId(HYP_U32 Encoding, HYP_U64 *Value)
{
  switch (Encoding) {
    HYP_READ_ID_CASE(ID_CRM_LEGACY_FEATURES, 0, id_pfr0_el1, Value);
    HYP_READ_ID_CASE(ID_CRM_LEGACY_FEATURES, 1, id_pfr1_el1, Value);
    HYP_READ_ID_CASE(ID_CRM_LEGACY_FEATURES, 2, id_dfr0_el1, Value);
    HYP_READ_ID_CASE(ID_CRM_LEGACY_FEATURES, 3, id_afr0_el1, Value);
    HYP_READ_ID_CASE(ID_CRM_LEGACY_FEATURES, 4, id_mmfr0_el1, Value);
    HYP_READ_ID_CASE(ID_CRM_LEGACY_FEATURES, 5, id_mmfr1_el1, Value);
    HYP_READ_ID_CASE(ID_CRM_LEGACY_FEATURES, 6, id_mmfr2_el1, Value);
    HYP_READ_ID_CASE(ID_CRM_LEGACY_FEATURES, 7, id_mmfr3_el1, Value);

    HYP_READ_ID_CASE(ID_CRM_LEGACY_INSTRUCTIONS, 0, id_isar0_el1, Value);
    HYP_READ_ID_CASE(ID_CRM_LEGACY_INSTRUCTIONS, 1, id_isar1_el1, Value);
    HYP_READ_ID_CASE(ID_CRM_LEGACY_INSTRUCTIONS, 2, id_isar2_el1, Value);
    HYP_READ_ID_CASE(ID_CRM_LEGACY_INSTRUCTIONS, 3, id_isar3_el1, Value);
    HYP_READ_ID_CASE(ID_CRM_LEGACY_INSTRUCTIONS, 4, id_isar4_el1, Value);
    HYP_READ_ID_CASE(ID_CRM_LEGACY_INSTRUCTIONS, 5, id_isar5_el1, Value);

    HYP_READ_ID_CASE(ID_CRM_MEDIA, 0, mvfr0_el1, Value);
    HYP_READ_ID_CASE(ID_CRM_MEDIA, 1, mvfr1_el1, Value);
    HYP_READ_ID_CASE(ID_CRM_MEDIA, 2, mvfr2_el1, Value);

    HYP_READ_ID_CASE(ID_CRM_AA64_PROCESSOR, 0, id_aa64pfr0_el1, Value);
    HYP_READ_ID_CASE(ID_CRM_AA64_PROCESSOR, 1, id_aa64pfr1_el1, Value);

    HYP_READ_ID_CASE(ID_CRM_AA64_DEBUG, 0, id_aa64dfr0_el1, Value);
    HYP_READ_ID_CASE(ID_CRM_AA64_DEBUG, 1, id_aa64dfr1_el1, Value);
    HYP_READ_ID_CASE(ID_CRM_AA64_DEBUG, 4, id_aa64afr0_el1, Value);
    HYP_READ_ID_CASE(ID_CRM_AA64_DEBUG, 5, id_aa64afr1_el1, Value);

    HYP_READ_ID_CASE(ID_CRM_AA64_INSTRUCTIONS, 0, id_aa64isar0_el1, Value);
    HYP_READ_ID_CASE(ID_CRM_AA64_INSTRUCTIONS, 1, id_aa64isar1_el1, Value);

    HYP_READ_ID_CASE(ID_CRM_AA64_MEMORY, 0, id_aa64mmfr0_el1, Value);
    HYP_READ_ID_CASE(ID_CRM_AA64_MEMORY, 1, id_aa64mmfr1_el1, Value);

  case ID_AA64ZFR0:
  case ID_AA64MMFR2:
    /* Both ID slots are architecturally RES0 on Cortex-A53/A57. */
    *Value = 0;
    break;

  default:
    return HypUnknown;
  }

  if (Encoding == ID_AA64ISAR0)
    *Value = (*Value & ~(ISAR0_CRC32_MASK | ISAR0_ATOMIC_MASK)) |
             ISAR0_CRC32_SUPPORTED |
             (HYP_ADVERTISE_EMULATED ? ISAR0_ATOMIC_LSE : 0);

  if (Encoding == ID_AA64ISAR1)
    *Value = (*Value & ~ISAR1_LRCPC_MASK) |
             (HYP_ADVERTISE_EMULATED ? ISAR1_LRCPC_SUPPORTED : 0);

  return HypOk;
}
