/** @file
  Private runtime activation, CPU-slot and vector-store constants.
**/

#ifndef SOC899X_HYP_PROCESSOR_UPGRADE_RUNTIME_H
#define SOC899X_HYP_PROCESSOR_UPGRADE_RUNTIME_H

#include "ProcessorUpgrade.h"

/* Activation cookie, published only after translation-table initialization. */
#define READY_SIGNATURE 0x4C554D4941485950ULL
#define EVENT_POWERGATE_WAKE 2

/* Match Entry.S: four CPU slots per cluster and a 16 KiB stack per slot. */
#define CPUS_PER_CLUSTER SOC899X_CPUS_PER_CLUSTER
#define CPU_STACK_SIZE (1U << SOC899X_CPU_STACK_SHIFT)
#define VECTOR_STORE_ALIGNMENT (2 * sizeof(HYP_U64))

/* Diagnostic stop, not a bypass: an instruction/page pair is not progressing.
 */
#define REPEATED_FAULT_LIMIT 1024

/* Diagnostic stop only; never steal a stalled CPU's lock or resume its guest.
 */
#define LOCK_WAIT_SECONDS 5

#endif
