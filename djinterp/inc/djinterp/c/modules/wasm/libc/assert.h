/*******************************************************************************
* djinterp [c][wasm]                                                    assert.h
*
* assert, for a wasm32 build: a failed one traps.
*
*
* path:      /inc/djinterp/c/modules/wasm/libc/assert.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.11.18
*******************************************************************************/

#ifndef DJINTERP_C_WASM_LIBC_ASSERT_H
#define DJINTERP_C_WASM_LIBC_ASSERT_H 1

#ifdef NDEBUG
    #define assert(x) ((void)0)
#else
    #define assert(x) ((x) ? (void)0 : __builtin_trap())
#endif

#endif  // DJINTERP_C_WASM_LIBC_ASSERT_H
