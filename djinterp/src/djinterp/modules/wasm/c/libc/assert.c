/*******************************************************************************
* djinterp [wasm]                                                       assert.c
*
* A failed assert: what failed, and where, said to the host before the trap.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/wasm/c/libc/assert.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.18
*                                                            revised: 2026.12.21
*******************************************************************************/

#include <assert.h>    // corresponding header
#include <stddef.h>    // size_t
#include <stdio.h>     // snprintf
#include "internal.h"  // d_libc_stop


/*
d_libc_assert_fail
  The text is cut to the buffer where it is longer; snprintf's count says how
much of it the host gets.
*/
__attribute__((noreturn))
void
d_libc_assert_fail(
    const char* _expression,
    const char* _file,
    int         _line,
    const char* _function
)
{
    char why[512];  // filled before it is read
    int  n = snprintf(why,
                      sizeof(why),
                      "%s:%d: %s: assertion failed: %s",
                      _file,
                      _line,
                      _function,
                      _expression);

    n = (n < 0)                    ? 0
      : ((size_t)n >= sizeof(why)) ? (int)sizeof(why) - 1
                                   : n;

    d_libc_stop(why,
                (size_t)n);
}
