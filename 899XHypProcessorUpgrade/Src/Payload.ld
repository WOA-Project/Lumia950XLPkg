#include "DeviceMemoryMap.h"

ENTRY(HypDispatch)

HypStock64 = SOC899X_STOCK_HYP_BASE + 0x8C04;
HypStock32 = SOC899X_STOCK_HYP_BASE + 0x8E04;
HypStockWake = SOC899X_STOCK_HYP_BASE + 0x208;

PHDRS
{
  code PT_LOAD FLAGS(5);
  data PT_LOAD FLAGS(6);
  shims PT_LOAD FLAGS(5);
}

SECTIONS
{
  . = SOC899X_UPGRADE_BASE;
  HypStart = .;
  .text :
  {
    *(.text.vectors)
    *(.text*)
  } :code

  .rodata :
  {
    *(.rodata*)
  } :code

  .data : ALIGN(4096)
  {
    *(.data*)
  } :data
  HypBlobEnd = .;

  .bss (NOLOAD) : ALIGN(4096)
  {
    *(.bss*)
    *(COMMON)
  } :data
  HypEnd = .;
  ASSERT(HypEnd <= SOC899X_UPGRADE_LIMIT, "899X HYP-Based Processor Upgrade exceeds reserved memory")

  . = SOC899X_STOCK_HYP_BASE + 0x8820;
  .shim.entry : { *(.shim.entry) } :shims
  ASSERT(SIZEOF(.shim.entry) <= 0x60, "HYP entry shim exceeds vector padding")

  . = SOC899X_STOCK_HYP_BASE + 0x88A0;
  .shim.return : { *(.shim.return) } :shims
  ASSERT(SIZEOF(.shim.return) <= 0x60, "HYP return shim exceeds vector padding")

  /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) }
}
