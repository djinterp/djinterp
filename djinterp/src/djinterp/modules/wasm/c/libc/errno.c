/*******************************************************************************
* djinterp [c][wasm]                                                     errno.c
*
* errno: one module, one thread, so a plain global.
*
*
* path:      /src/djinterp/c/modules/wasm/libc/errno.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.11.18
*******************************************************************************/

#include <errno.h>  // corresponding header


int errno = 0;
