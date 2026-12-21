/*******************************************************************************
* djinterp [wasm]                                                        types.h
*
* ssize_t, which djinterp's root takes from <sys/types.h> on POSIX.
*
* HOW TO USE
* ----------
*   A unit compiled with the wasm32 kit's flags (build/wasm/build.sh
* --cflags, or wasm.mk's DJINTERP_WASM_CFLAGS) has this folder on
* -isystem, so it includes <sys/types.h> as C's own; the program links the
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
* path:      /inc/djinterp/modules/wasm/c/libc/sys/types.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_C_WASM_LIBC_SYS_TYPES_H
#define DJINTERP_C_WASM_LIBC_SYS_TYPES_H 1

typedef long ssize_t;


#endif  // DJINTERP_C_WASM_LIBC_SYS_TYPES_H
