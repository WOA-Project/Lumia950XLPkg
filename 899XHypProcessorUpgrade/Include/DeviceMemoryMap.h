/** @file
  Select configuration generated from the authoritative UEFI memory map.
**/

#ifndef SOC899X_HYP_DEVICE_MEMORY_MAP_H
#define SOC899X_HYP_DEVICE_MEMORY_MAP_H

#if SILICON_PLATFORM == 8992
#if MEMORY_4GB == 1
#include "../Generated/MemoryMap8992_4GB.h"
#else
#include "../Generated/MemoryMap8992.h"
#endif
#elif SILICON_PLATFORM == 8994
#if MEMORY_4GB == 1
#include "../Generated/MemoryMap8994_4GB.h"
#else
#include "../Generated/MemoryMap8994.h"
#endif
#else
#error Unsupported 899X silicon platform
#endif

#endif
