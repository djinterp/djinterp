/*******************************************************************************
* djinterp [c][wasm]                                                    locale.h
*
* The C locale, and only it: localeconv's decimal point is always '.'.
*
*
* path:      /inc/djinterp/c/modules/wasm/libc/locale.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.11.18
*******************************************************************************/

#ifndef DJINTERP_C_WASM_LIBC_LOCALE_H
#define DJINTERP_C_WASM_LIBC_LOCALE_H 1

#ifdef __cplusplus
extern "C" {
#endif

struct lconv
{
    char* decimal_point;
    char* thousands_sep;
    char* grouping;
};

struct lconv* localeconv(void);

#ifdef __cplusplus
}
#endif

#endif  // DJINTERP_C_WASM_LIBC_LOCALE_H
