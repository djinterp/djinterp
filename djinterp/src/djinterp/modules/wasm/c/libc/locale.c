/*******************************************************************************
* djinterp [wasm]                                                       locale.c
*
* The C locale, and only it: localeconv's decimal point is always '.'.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/wasm/c/libc/locale.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.12.21
*******************************************************************************/

#include <locale.h>  // corresponding header


static char         g_point[]    = ".";
static char         g_empty[]    = "";
static struct lconv g_c_locale   = { g_point, g_empty, g_empty };

/*
localeconv
  The C locale's conventions, always: its decimal point is '.'.
*/
struct lconv*
localeconv(void)
{
    return &g_c_locale;
}
