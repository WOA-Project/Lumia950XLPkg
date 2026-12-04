/** @file
  AArch64 register access, instruction encodings and exception syndromes.

  Internal to the resident payload; no firmware services are used here.
**/

#ifndef SOC899X_HYP_PROCESSOR_UPGRADE_ARCH_H
#define SOC899X_HYP_PROCESSOR_UPGRADE_ARCH_H

#include "ProcessorUpgrade.h"

#define READ_SYS(Name)                                                         \
  ({                                                                           \
    HYP_U64 Value;                                                             \
    __asm__ volatile("mrs %0, " #Name : "=r"(Value));                          \
    Value;                                                                     \
  })
#define WRITE_SYS(Name, Value)                                                 \
  __asm__ volatile("msr " #Name ", %0" ::"r"((HYP_U64)(Value)) : "memory")

#define INSTRUCTION_SIZE 4
#define BITS_PER_BYTE 8
#define REGISTER_MASK 31U
#define REGISTER_SP_OR_ZR 31U

#define INSTRUCTION_RS_SHIFT 16
#define INSTRUCTION_RN_SHIFT 5
#define INSTRUCTION_RT2_SHIFT 10
#define INSTRUCTION_SIZE_SHIFT 30
#define INSTRUCTION_SF_SHIFT 31

#define HVC_IMMEDIATE_MASK 0xFFFFU
#define HVC_ENCODING 0xD4000002U
#define HVC_ENCODING_MASK 0xFFE0001FU
#define HVC_IMMEDIATE_SHIFT 5
#define SYSTEM_REGISTER_MASK 0xFFFFFFE0U

/* Opcode masks leave register, size and ordering fields available to decode. */
#define LDAPR_MASK 0x3FFFFC00U
#define LDAPR_ENCODING 0x38BFC000U
#define CAS_MASK 0x3FA07C00U
#define CAS_ENCODING 0x08A07C00U
#define CASP_MASK 0xBFA07C00U
#define CASP_ENCODING 0x08207C00U
#define CASP_WORD_BYTES 4U

#define ATOMIC_RMW_MASK 0x3F200C00U
#define ATOMIC_RMW_ENCODING 0x38200000U
#define ATOMIC_RMW_OP_SHIFT 12
#define ATOMIC_RMW_OP_MASK 0xFU

#define CRC_MASK 0x7FE0E000U
#define CRC_ENCODING 0x1AC04000U
#define CRC_SIZE_SHIFT 10
#define CRC_SIZE_MASK 3U
#define CRC_SIZE_64BIT 3U
#define CRC_CASTAGNOLI (1U << 12)

/* Reflected polynomials for the least-significant-bit-first CRC loop. */
#define CRC32_POLYNOMIAL 0xEDB88320U
#define CRC32C_POLYNOMIAL 0x82F63B78U

/* B uses a signed imm26 in instruction units: a signed 28-bit byte offset. */
#define BRANCH_MASK 0xFC000000U
#define BRANCH_ENCODING 0x14000000U
#define BRANCH_IMMEDIATE_MASK 0x03FFFFFFU
#define BRANCH_IMMEDIATE_SHIFT 2
#define BRANCH_OFFSET_BITS 28
#define NOP_ENCODING 0xD503201FU

/* MRS encodings with Rt cleared, for displaced EL1 vector prologues. */
#define MRS_SP_EL0_ENCODING 0xD5384100U
#define MRS_SPSR_EL1_ENCODING 0xD5384000U
#define MRS_ELR_EL1_ENCODING 0xD5384020U
#define MRS_ESR_EL1_ENCODING 0xD5385200U
#define MRS_FAR_EL1_ENCODING 0xD5386000U
#define MRS_TPIDR_EL1_ENCODING 0xD538D080U

#define MSR_VBAR_EL1_ENCODING 0xD518C000U
#define MSR_SPSEL_ENCODING 0xD5184200U
#define MSR_SPSEL_IMMEDIATE_MASK 0xFFFFFEFFU
#define MSR_SPSEL_IMMEDIATE_ENCODING 0xD50040BFU
#define MSR_SPSEL_IMMEDIATE_SHIFT 8

/* Data-cache maintenance by VA; Rt occupies the low five bits. */
#define DC_IVAC_ENCODING 0xD5087620U
#define DC_CVAC_ENCODING 0xD50B7A20U
#define DC_CIVAC_ENCODING 0xD50B7E20U

#define STR_UNSIGNED_MASK 0x3FC00000U
#define STR_UNSIGNED_ENCODING 0x39000000U
#define STR_IMMEDIATE_SHIFT 10
#define STR_IMMEDIATE_MASK 0xFFFU

#define STORE_VECTOR (1U << 26)
#define STORE_OP_SHIFT 22
#define STORE_OP_MASK 3U
#define STORE_Q_OP 2U
#define STORE_UNSIGNED_MASK 0x3B000000U
#define STORE_UNSIGNED_ENCODING 0x39000000U
#define STORE_OTHER_MASK 0x3B000000U
#define STORE_OTHER_ENCODING 0x38000000U
#define STORE_PAIR_MASK 0x3A400000U
#define STORE_PAIR_ENCODING 0x28000000U
#define STORE_PAIR_MODE_SHIFT 23
#define STORE_MODE_SHIFT 10
#define STORE_MODE_MASK 3U
#define STORE_POSTINDEX 1U
#define STORE_UNPRIVILEGED 2U
#define STORE_PREINDEX 3U
#define STORE_REGISTER_OFFSET (1U << 21)
#define STORE_EXTEND_SHIFT 13
#define STORE_EXTEND_MASK 7U
#define STORE_UXTW 2U
#define STORE_LSL 3U
#define STORE_SXTW 6U
#define STORE_SXTX 7U
#define STORE_SCALED (1U << 12)
#define STORE_UNSCALED_SHIFT 12
#define STORE_UNSCALED_MASK 0x1FFU
#define STLR_MASK 0x3FFFFC00U
#define STLR_ENCODING 0x089FFC00U
#define ST1_MULTIPLE_MASK 0xBF600000U
#define ST1_MULTIPLE_ENCODING 0x0C000000U
#define ST1_OPCODE_SHIFT 12
#define ST1_OPCODE_MASK 15U
#define ST1_ELEMENT_SHIFT 10
#define ST1_ELEMENT_MASK 3U
#define ST1_Q (1U << 30)
#define ST1_POSTINDEX (1U << 23)
#define ST_SINGLE_MASK 0xBF400000U
#define ST_SINGLE_ENCODING 0x0D000000U
#define ST_SINGLE_OPCODE_SHIFT 13
#define ST_SINGLE_OPCODE_MASK 7U
#define ST_SINGLE_R_SHIFT 21
#define ST_SINGLE_S (1U << 12)
#define DC_ZVA_ENCODING 0xD50B7420U
#define DCZID_SIZE_MASK 15U
#define SCTLR_ALIGNMENT (1ULL << 1)

/* Only 64-bit STP pre-indexed on SP or signed-offset on a base is supported. */
#define STP_PREINDEX_SP_MASK 0xFFC003E0U
#define STP_PREINDEX_SP_ENCODING 0xA98003E0U
#define STP_OFFSET_MASK 0xFFC00000U
#define STP_OFFSET_ENCODING 0xA9000000U
#define STP_IMMEDIATE_SHIFT 15
#define STP_IMMEDIATE_MASK 0x7FULL
#define STP_IMMEDIATE_SIGN (1ULL << 6)
#define STP_WRITEBACK (1U << 23)

#define ADD_SUB_SP_MASK 0xFF8003FFU
#define SUB_SP_ENCODING 0xD10003FFU
#define ADD_SP_ENCODING 0x910003FFU
#define ADD_SUB_IMMEDIATE_SHIFT 10
#define ADD_SUB_IMMEDIATE_MASK 0xFFFU
#define ADD_SUB_SHIFT_12 (1U << 22)
#define ADD_SUB_IMMEDIATE_SCALE 12
#define ADD_SUB_SUBTRACT (1U << 30)

#define ESR_CLASS_SHIFT 26
#define ESR_INSTRUCTION_32BIT (1ULL << 25)
#define ESR_WRITE (1ULL << 6)
#define ESR_STAGE1_WALK (1ULL << 7)
#define ESR_CACHE_MAINTENANCE (1ULL << 8)
#define ESR_FAULT_MASK 0x3FU
#define FSC_TRANSLATION_L0 4
#define FSC_PERMISSION_L3 15
#define FSC_ALIGNMENT 0x21

/* ESR_EL2.ISS fields when EC identifies a trapped system-register access. */
#define ESR_SYSREG_READ (1U << 0)
#define ESR_SYSREG_CRM_SHIFT 1
#define ESR_SYSREG_CRM_MASK 0xFU
#define ESR_SYSREG_RT_SHIFT 5
#define ESR_SYSREG_CRN_SHIFT 10
#define ESR_SYSREG_CRN_MASK 0xFU
#define ESR_SYSREG_OP1_SHIFT 14
#define ESR_SYSREG_OP1_MASK 0x7U
#define ESR_SYSREG_OP2_SHIFT 17
#define ESR_SYSREG_OP2_MASK 0x7U
#define ESR_SYSREG_OP0_SHIFT 20
#define ESR_SYSREG_OP0_MASK 0x3U

enum {
  HypEcUndefined            = 0,
  HypEcHvc64                = 0x16,
  HypEcSystemRegister       = 0x18,
  HypEcInstructionAbort     = 0x20,
  HypEcInstructionAbortSame = 0x21,
  HypEcDataAbortLower       = 0x24,
  HypEcDataAbortSame        = 0x25
};

#define PSTATE_MODE_MASK 15U
#define PSTATE_EL0T 0
#define PSTATE_EL1H 5
#define PSTATE_SP1 (1ULL << 0)
#define PSTATE_AARCH32 (1ULL << 4)
#define PSTATE_SINGLE_STEP (1ULL << 21)

#define PAR_FAULT (1ULL << 0)
#define PAR_STAGE2_FAULT (1ULL << 9)
#define PAR_FAULT_STATUS_SHIFT 1
#define PAR_FAULT_STATUS_MASK 0x3FU
#define PAR_ADDRESS_MASK 0x0000FFFFFFFFF000ULL
#define PAR_NORMAL_WB 0xFF
#define PAR_NORMAL_NC 0x44
#define PAR_DEVICE_MASK 0xF3
#define PAR_ATTRIBUTE_SHIFT 56

/* CTR_EL0 expresses cache-line sizes as log2 counts of four-byte words. */
#define CTR_DMINLINE_SHIFT 16
#define CTR_DMINLINE_MASK 0xFULL
#define CTR_WORD_BYTES 4ULL

#define HCR_VM (1ULL << 0)
#define HCR_TID3 (1ULL << 18)
#define HCR_TSC (1ULL << 19)

/* Armv8.0 VTCR_EL2: cacheable, inner-shareable 4 KiB translation tables. */
#define VTCR_RES1 (1ULL << 31)
#define VTCR_PS_40BIT (2ULL << 16)
#define VTCR_TG0_4KB (0ULL << 14)
#define VTCR_SH0_INNER_SHAREABLE (3ULL << 12)
#define VTCR_ORGN0_WBWA (1ULL << 10)
#define VTCR_IRGN0_WBWA (1ULL << 8)
#define VTCR_SL0_LEVEL1 (1ULL << 6)

/* T0SZ = 64 - log2(IPA size); 4 GiB requires 32 IPA bits. */
#define VTCR_T0SZ_4GB 32ULL
#define VTCR_IDENTITY_4GB                                                      \
  (VTCR_RES1 | VTCR_PS_40BIT | VTCR_TG0_4KB | VTCR_SH0_INNER_SHAREABLE |       \
   VTCR_ORGN0_WBWA | VTCR_IRGN0_WBWA | VTCR_SL0_LEVEL1 | VTCR_T0SZ_4GB)

#define MPIDR_AFF1_SHIFT 8
#define MPIDR_AFFINITY_MASK 0xFFULL
#define MIDR_IMPLEMENTER_SHIFT 24
#define MIDR_IMPLEMENTER_MASK 0xFFULL
#define MIDR_PART_SHIFT 4
#define MIDR_PART_MASK 0xFFFULL
#define MIDR_IMPLEMENTER_ARM 0x41
#define MIDR_PART_CORTEX_A53 0xD03
#define MIDR_PART_CORTEX_A57 0xD07

#define SYSREG_KEY(Op0, Op1, Crn, Crm, Op2)                                    \
  (((Op0) << 14) | ((Op1) << 11) | ((Crn) << 7) | ((Crm) << 3) | (Op2))

#endif
