// Stands for clang's immintrin.h on ARM64 (this folder comes first on the include path): SSE to AVX2 through SIMDe, and the control register through FPCR.
#pragma once
#if !defined(__aarch64__)
#error "for ARM64 only"
#endif
#define SIMDE_ENABLE_NATIVE_ALIASES
#include <simde/x86/avx2.h>
#include <simde/x86/fma.h>
#include <simde/x86/f16c.h>
#undef _MM_ROUND_NEAREST
#undef _MM_ROUND_TOWARD_ZERO
#undef _MM_ROUND_UP
#undef _MM_ROUND_DOWN
#define _MM_ROUND_NEAREST SIMDE_MM_ROUND_NEAREST
#define _MM_ROUND_TOWARD_ZERO SIMDE_MM_ROUND_TOWARD_ZERO
#define _MM_ROUND_UP SIMDE_MM_ROUND_UP
#define _MM_ROUND_DOWN SIMDE_MM_ROUND_DOWN
#include "kz/arm_fp.h"
// "yield" does nothing on these processors; isb takes about as long as x86's pause, which the spin counts are made for
#undef _mm_pause
static inline void kz_pause(void) { __asm__ volatile("isb" ::: "memory"); }
#define _mm_pause kz_pause
#undef __rdtsc
static inline unsigned long long kz_ticks(void) { unsigned long long v; __asm__ volatile("mrs %0, cntvct_el0" : "=r"(v)); return v; }
#define __rdtsc kz_ticks
