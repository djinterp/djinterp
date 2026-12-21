/*******************************************************************************
* djinterp [wasm]                                                       assert.h
*
* assert, for a wasm32 build: a failed one tells the host which, where, and
* in what function (d_host_abort), then traps. static_assert is C11's.
*   Unlike C's, this header is guarded: it reads NDEBUG the first time it is
* included in a unit, not each time.
*
* HOW TO USE
* ----------
*   A unit compiled with the wasm32 kit's flags (build/wasm/build.sh
* --cflags, or wasm.mk's DJINTERP_WASM_CFLAGS) has this folder on
* -isystem, so it includes <assert.h> as C's own; the program links the
* kit's archive, libdjinterp_wasm_libc.a.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99 <--> C23
* path:      /inc/djinterp/modules/wasm/c/libc/assert.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_C_WASM_LIBC_ASSERT_H
#define DJINTERP_C_WASM_LIBC_ASSERT_H 1

#ifdef __cplusplus
extern "C" {
#endif  // __cplusplus

/**
 * @brief Says "FILE:LINE: FUNCTION: assertion failed: EXPRESSION" to the host,
 *        then traps.
 *
 * @param[in] _expression  the expression that was false, as text.
 * @param[in] _file        the file it is in.
 * @param[in] _line        its line.
 * @param[in] _function    the function it is in.
 */
__attribute__((noreturn))
void
d_libc_assert_fail(
    const char* _expression,
    const char* _file,
    int         _line,
    const char* _function
);

#ifdef __cplusplus
}
#endif  // __cplusplus

// assert
//   macro: nothing under NDEBUG; otherwise, when x is false, tells the host
// what failed and where, then traps.
#ifdef NDEBUG
    #define assert(x) ((void)0)
#else
    #define assert(x)                                                          \
        ((x) ? (void)0                                                         \
             : d_libc_assert_fail(#x, __FILE__, __LINE__, __func__))
#endif  // NDEBUG

// static_assert
//   macro: C11's _Static_assert, by C++'s name; C++ has its own.
#ifndef __cplusplus
    #define static_assert _Static_assert
#endif  // __cplusplus


#endif  // DJINTERP_C_WASM_LIBC_ASSERT_H
