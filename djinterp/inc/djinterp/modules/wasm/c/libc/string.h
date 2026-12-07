/*******************************************************************************
* djinterp [c][wasm]                                                    string.h
*
* The <string.h> functions djinterp's portable modules use, for a wasm32
* build that has no C library of its own.
*
* HOW TO USE
* ----------
*   A unit compiled with the wasm32 kit's flags (build/wasm/build.sh
* --cflags, or wasm.mk's DJINTERP_WASM_CFLAGS) has this folder on
* -isystem, so it includes <string.h> as C's own; the program links the
* kit's archive, libdjinterp_wasm_libc.a.
*
* OPTIONS
* -------
*   None.
*
* CONFIGURATION
* -------------
*   None.
*
*
* path:      /inc/djinterp/modules/wasm/c/libc/string.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.11.30
*******************************************************************************/

#ifndef DJINTERP_C_WASM_LIBC_STRING_H
#define DJINTERP_C_WASM_LIBC_STRING_H 1

#include <stddef.h>  // size_t, NULL


#ifdef __cplusplus
extern "C" {
#endif  // __cplusplus

void*
memcpy(
    void*       _dst,
    const void* _src,
    size_t      _size
);
void*
memmove(
    void*       _dst,
    const void* _src,
    size_t      _size
);
void*
memset(
    void*  _dst,
    int    _byte,
    size_t _size
);
int
memcmp(
    const void* _a,
    const void* _b,
    size_t      _size
);
void*
memchr(
    const void* _block,
    int         _byte,
    size_t      _size
);
size_t
strlen(
    const char* _text
);
int
strcmp(
    const char* _a,
    const char* _b
);
int
strncmp(
    const char* _a,
    const char* _b,
    size_t      _size
);
char*
strchr(
    const char* _text,
    int         _c
);
char*
strrchr(
    const char* _text,
    int         _c
);
char*
strstr(
    const char* _text,
    const char* _part
);
size_t
strspn(
    const char* _text,
    const char* _set
);
size_t
strcspn(
    const char* _text,
    const char* _set
);
char*
strpbrk(
    const char* _text,
    const char* _set
);
char*
strerror(
    int _errno
);
char*
strcpy(
    char*       _dst,
    const char* _src
);
char*
strncpy(
    char*       _dst,
    const char* _src,
    size_t      _size
);

#ifdef __cplusplus
}
#endif  // __cplusplus

#endif  // DJINTERP_C_WASM_LIBC_STRING_H
