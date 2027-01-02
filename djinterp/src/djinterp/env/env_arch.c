/*******************************************************************************
* djinterp [env]                                                      env_arch.c
*
*   Compile-time verification of env_arch.h's pointer width. The header
* declares only macros, which need no definitions, so this unit holds one of
* its claims instead, for the compiler to check wherever the unit is built:
* D_ENV_ARCH_POINTER_BITS, where it states a width, is the width the compiler
* gives `void*`.
*   re_std states the same width for itself (RE_STD_POINTER_BITS), and a unit of
* its own repository's holds that one to `void*` too, so the two answer alike
* wherever both compile, with neither including the other's.
* scripts/ci/check_env_arch.sh compiles this one in 32-bit processes and for
* 16-bit, embedded and other systems' targets, and every build of djinterp's
* tests compiles it.
*   It is checked under automatic detection only: a build that configures the
* architecture by hand (D_CFG_ENV_ARCH_ENABLED at 0) may describe a target
* that is not the compiler's.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/env/env_arch.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.28
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "../../../inc/djinterp/env/env_arch.h"  // corresponding header
// std
#include <limits.h>  // CHAR_BIT


// D_INTERNAL_ENV_ARCH_IS_DETECTED
//   constant (internal): 1 where the compiler in use was asked for the
// architecture, 0 where the build states it.
#if D_CFG_IS_ON(D_CFG_ENV_ARCH_ENABLED)
    #define D_INTERNAL_ENV_ARCH_IS_DETECTED 1
#else
    #define D_INTERNAL_ENV_ARCH_IS_DETECTED 0
#endif

// dj_internal_env_arch_pointer_bits_held
//   type (internal): the claim: an array of negative size, which no compiler
// accepts, where the width stated is not that of `void*`. The root's
// D_STATIC_ASSERT would say it with a message, but the root needs a C library,
// which the embedded targets' builds go without. The type stands in every
// configuration, so the unit is never empty.
typedef char dj_internal_env_arch_pointer_bits_held
    [ ( (D_INTERNAL_ENV_ARCH_IS_DETECTED == 0)  ||
        (D_ENV_ARCH_POINTER_BITS == 0)          ||
        (D_ENV_ARCH_POINTER_BITS == (sizeof(void*) * CHAR_BIT)) ) ? 1 : -1 ];
