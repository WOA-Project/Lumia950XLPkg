/** @file
  Decoded native-store operands and non-destructive guest SIMD access.
**/

#ifndef SOC899X_HYP_PROCESSOR_UPGRADE_STORE_H
#define SOC899X_HYP_PROCESSOR_UPGRADE_STORE_H

#include "ProcessorUpgrade.h"

#define STORE_REGISTER_COUNT 4
#define STORE_VECTOR_BYTES 16
#define STORE_MAX_ZERO_BYTES HYP_PAGE_SIZE

typedef struct {
  HYP_U64 Address;
  HYP_U64 Writeback;
  HYP_U32 Base;
  HYP_U32 Bytes;
  HYP_U32 Alignment;
  HYP_U32 Count;
  HYP_U32 Registers[STORE_REGISTER_COUNT];
  HYP_U32 Vector;
  HYP_U32 VectorOffset;
  HYP_U32 UpdateBase;
  HYP_U32 User;
  HYP_U32 Release;
  HYP_U32 Zero;
} HYP_STORE;

/**
  Read the live guest SIMD register without changing SIMD state.
**/
void HypReadVector(HYP_U32 Register, HYP_U64 Value[2]);

#endif
