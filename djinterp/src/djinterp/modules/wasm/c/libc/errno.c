/*******************************************************************************
* djinterp [wasm]                                                        errno.c
*
* errno: one module, one thread, so a plain global.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/wasm/c/libc/errno.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.12.21
*******************************************************************************/

#include <errno.h>  // corresponding header


int errno = 0;
