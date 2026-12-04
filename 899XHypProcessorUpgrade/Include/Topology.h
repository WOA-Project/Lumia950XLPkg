/** @file
  CPU topology and per-CPU stack layout.

  Aff1=0 contains four A53s; Aff1=1 contains two (8992) or four (8994) A57s.
**/

#ifndef SOC899X_TOPOLOGY_H
#define SOC899X_TOPOLOGY_H

#define SOC899X_CPUS_PER_CLUSTER 4
#define SOC899X_CPU_STACK_SHIFT 14
#if SILICON_PLATFORM == 8992
#define SOC899X_CPU_COUNT 6
#elif SILICON_PLATFORM == 8994
#define SOC899X_CPU_COUNT 8
#else
#error Unsupported 899X silicon platform
#endif

#endif
