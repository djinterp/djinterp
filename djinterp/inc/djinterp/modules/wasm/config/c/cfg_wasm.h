/*******************************************************************************
* djinterp [c][wasm]                                                  cfg_wasm.h
*
*   Build-time configuration for the wasm module (modules/wasm/c) and the
* small C library in modules/wasm/c/libc: what a WebAssembly build of djinterp
* is made of. Each knob is #ifndef-guarded, so a user's -D wins, and each is
* checked. Natively nothing here has any effect.
*   Two of them act in the small C library, which is built apart and reads
* no djinterp header: D_CFG_WASM_REALS and D_CFG_WASM_HEAP_MAX are passed to
* its build with -D (build.sh's flags, or wasm.mk's DJINTERP_WASM_LIBC_FLAGS)
* with the same names and defaults, and this header makes the values the
* library was built with visible to djinterp's C. Two more are the link's:
* D_CFG_WASM_STACK_BYTES is flags.txt's stack line, and a build that changes
* one changes the other.
*
*   targets:  modules/wasm/c (wasm.h, host.h, console.c, host.c);
*             modules/wasm/c/libc (D_CFG_WASM_REALS, D_CFG_WASM_HEAP_MAX)
*   requires: cfg_common.h (helpers)
*
* HOW TO USE
* ----------
*   Nothing to call: dconfig.h includes this file. Define a knob before that,
* or pass it with -D, to change its default.
*
*     clang $(bash build/wasm/build.sh --cflags) -DD_CFG_WASM_HEAP_MAX=... \
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   D_CFG_WASM_LIBC (D_CFG_WASM_LIBC_OWN, the default, or
* D_CFG_WASM_LIBC_WASI), D_CFG_WASM_REALS (D_CFG_WASM_REALS_C, the default,
* or D_CFG_WASM_REALS_HOST), D_CFG_WASM_HEAP_MAX (0), D_CFG_WASM_STACK_BYTES
* (1 MiB), D_CFG_WASM_LONG_DOUBLE (0) and D_CFG_WASM_SIMD (0); each checked,
* and resolved as D_INTERNAL_WASM_*. Threads and relaxed SIMD are never
* knobs: a result must not depend on scheduling or on the engine.
*
*
* path:      /inc/djinterp/modules/wasm/config/c/cfg_wasm.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.18
*                                                            revised: 2026.12.07
*******************************************************************************/

#ifndef DJINTERP_CONFIG_C_WASM_CFG_WASM_H
#define DJINTERP_CONFIG_C_WASM_CFG_WASM_H 1

// djinterp
#include "../../../../config/cfg_common.h"  // D_CFG_* helpers, user overrides


// D_CFG_WASM_LIBC_OWN
//   constant: D_CFG_WASM_LIBC's value for the small library.
#define D_CFG_WASM_LIBC_OWN  0

// D_CFG_WASM_LIBC_WASI
//   constant: D_CFG_WASM_LIBC's value for wasi-sdk's libc.
#define D_CFG_WASM_LIBC_WASI 1

// D_CFG_WASM_LIBC
//   brief: the C library a module is built on. D_CFG_WASM_LIBC_OWN (0, the
// default) is the small one in modules/wasm/c/libc, with the host as the only
// system; D_CFG_WASM_LIBC_WASI (1) is wasi-sdk's libc and libc++, for C++
// and for a host that speaks WASI. The kit's flags choose the library; this
// says which, to djinterp's C.
#ifndef D_CFG_WASM_LIBC
#   define D_CFG_WASM_LIBC D_CFG_WASM_LIBC_OWN
#endif  // D_CFG_WASM_LIBC

#if ( (D_CFG_NORM(D_CFG_WASM_LIBC) != D_CFG_WASM_LIBC_OWN) &&                  \
      (D_CFG_NORM(D_CFG_WASM_LIBC) != D_CFG_WASM_LIBC_WASI) )
#   error "D_CFG_WASM_LIBC must be D_CFG_WASM_LIBC_OWN or D_CFG_WASM_LIBC_WASI"
#endif

// D_CFG_WASM_REALS_C
//   constant: D_CFG_WASM_REALS's value for the small library's conversions.
#define D_CFG_WASM_REALS_C    0

// D_CFG_WASM_REALS_HOST
//   constant: D_CFG_WASM_REALS's value for the host's conversions.
#define D_CFG_WASM_REALS_HOST 1

// D_CFG_WASM_REALS
//   brief: where a real becomes text, and text a real. D_CFG_WASM_REALS_C
// (0, the default): in the small library, exactly, as glibc gives them.
// D_CFG_WASM_REALS_HOST (1): through the host's gt_host_format_real and
// gt_host_strtod, as modules built before did. The library's build takes it
// with -D, as its internal.h reads it.
#ifndef D_CFG_WASM_REALS
#   define D_CFG_WASM_REALS D_CFG_WASM_REALS_C
#endif  // D_CFG_WASM_REALS

#if ( (D_CFG_NORM(D_CFG_WASM_REALS) != D_CFG_WASM_REALS_C) &&                  \
      (D_CFG_NORM(D_CFG_WASM_REALS) != D_CFG_WASM_REALS_HOST) )
#   error "D_CFG_WASM_REALS must be D_CFG_WASM_REALS_C or D_CFG_WASM_REALS_HOST"
#endif

// D_CFG_WASM_HEAP_MAX
//   brief: the most memory, in bytes, the small library's heap grows the
// module's memory to. Default 0: the engine's own limit. A size past it gets
// NULL and ENOMEM. It is also the floor a program's own budget of memory
// stands on; a link may write the same into the module (wasm-ld's
// --max-memory), so that the engine knows it too.
#ifndef D_CFG_WASM_HEAP_MAX
#   define D_CFG_WASM_HEAP_MAX 0
#endif  // D_CFG_WASM_HEAP_MAX

#if (D_CFG_NORM(D_CFG_WASM_HEAP_MAX) < 0)
#   error "D_CFG_WASM_HEAP_MAX must be 0 or a number of bytes"
#endif

// D_CFG_WASM_STACK_BYTES
//   brief: the module's stack, in bytes. Default 1 MiB, flags.txt's
// "link -zstack-size=1048576"; the two are changed together.
#ifndef D_CFG_WASM_STACK_BYTES
#   define D_CFG_WASM_STACK_BYTES 1048576
#endif  // D_CFG_WASM_STACK_BYTES

#if (D_CFG_NORM(D_CFG_WASM_STACK_BYTES) < 65536)
#   error "D_CFG_WASM_STACK_BYTES must be at least 65536"
#endif

// D_CFG_WASM_LONG_DOUBLE
//   brief: long double in a module. 0, the default: refused, by name, at the
// link, since wasm32's long double is binary128 in software. 1: compiler-rt's
// routines are linked, and a build adds them to its link.
#ifndef D_CFG_WASM_LONG_DOUBLE
#   define D_CFG_WASM_LONG_DOUBLE 0
#endif  // D_CFG_WASM_LONG_DOUBLE

#if ( (D_CFG_NORM(D_CFG_WASM_LONG_DOUBLE) < 0) ||                            \
      (D_CFG_NORM(D_CFG_WASM_LONG_DOUBLE) > 1) )
#   error "D_CFG_WASM_LONG_DOUBLE must be 0 or 1"
#endif

// D_CFG_WASM_SIMD
//   brief: SIMD128. 0, the default: off. 1: a build adds -msimd128, and code
// may use it; its results are the same in every engine but for a NaN's bits,
// and a NaN is kept out of every hash. Relaxed SIMD is never a knob.
#ifndef D_CFG_WASM_SIMD
#   define D_CFG_WASM_SIMD 0
#endif  // D_CFG_WASM_SIMD

#if ( (D_CFG_NORM(D_CFG_WASM_SIMD) < 0) ||                                   \
      (D_CFG_NORM(D_CFG_WASM_SIMD) > 1) )
#   error "D_CFG_WASM_SIMD must be 0 or 1"
#endif

// D_INTERNAL_WASM_LIBC
//   brief: the resolved library.
#define D_INTERNAL_WASM_LIBC         D_CFG_NORM(D_CFG_WASM_LIBC)

// D_INTERNAL_WASM_REALS
//   brief: the resolved place of the number conversions.
#define D_INTERNAL_WASM_REALS        D_CFG_NORM(D_CFG_WASM_REALS)

// D_INTERNAL_WASM_HEAP_MAX
//   brief: the resolved limit of memory, 0 for none of the library's own.
#define D_INTERNAL_WASM_HEAP_MAX     D_CFG_NORM(D_CFG_WASM_HEAP_MAX)

// D_INTERNAL_WASM_STACK_BYTES
//   brief: the resolved stack.
#define D_INTERNAL_WASM_STACK_BYTES  D_CFG_NORM(D_CFG_WASM_STACK_BYTES)

// D_INTERNAL_WASM_LONG_DOUBLE
//   brief: the resolved long double switch.
#define D_INTERNAL_WASM_LONG_DOUBLE  D_CFG_NORM(D_CFG_WASM_LONG_DOUBLE)

// D_INTERNAL_WASM_SIMD
//   brief: the resolved SIMD switch.
#define D_INTERNAL_WASM_SIMD         D_CFG_NORM(D_CFG_WASM_SIMD)

#endif  // DJINTERP_CONFIG_C_WASM_CFG_WASM_H
