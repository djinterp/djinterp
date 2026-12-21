/*******************************************************************************
* djinterp [wasm]                                                       locale.h
*
* The C locale, and only it: localeconv's decimal point is always '.'.
*
* HOW TO USE
* ----------
*   A unit compiled with the wasm32 kit's flags (build/wasm/build.sh
* --cflags, or wasm.mk's DJINTERP_WASM_CFLAGS) has this folder on
* -isystem, so it includes <locale.h> as C's own; the program links the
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
* path:      /inc/djinterp/modules/wasm/c/libc/locale.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_C_WASM_LIBC_LOCALE_H
#define DJINTERP_C_WASM_LIBC_LOCALE_H 1

#ifdef __cplusplus
extern "C" {
#endif  // __cplusplus

struct lconv
{
    char* decimal_point;
    char* thousands_sep;
    char* grouping;
};

/**
 * @brief As C's: the C locale's conventions, always.
 *
 * @return the conventions, whose decimal point is ".".
 */
struct lconv*
localeconv(void);

#ifdef __cplusplus
}
#endif  // __cplusplus


#endif  // DJINTERP_C_WASM_LIBC_LOCALE_H
