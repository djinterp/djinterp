/*******************************************************************************
* djinterp [c][wasm]                                                    stdlib.h
*
* Memory, number reading and the environment for a wasm32 build. strtod
* reads exactly, as glibc does, with its ERANGE (a library built with
* D_CFG_WASM_REALS_HOST asks the host instead). getenv asks the host, whose
* environment is whatever the page gives it.
*   The heap grows the module's memory as it needs, up to D_CFG_WASM_HEAP_MAX
* bytes of memory when the library is built with it set (0, the default,
* leaves the engine's own limit). A size it cannot hold, or one that would
* pass that limit, gets NULL and ENOMEM, never a short block.
*   qsort is a stable merge sort, so that equal elements keep their order
* and a sort gives one answer in every build.
*
*
* path:      /inc/djinterp/c/modules/wasm/libc/stdlib.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.11.18
*******************************************************************************/

#ifndef DJINTERP_C_WASM_LIBC_STDLIB_H
#define DJINTERP_C_WASM_LIBC_STDLIB_H 1

#include <stddef.h>  // size_t, NULL

#ifdef __cplusplus
extern "C" {
#endif

void*              malloc(size_t _size);
void*              calloc(size_t _count, size_t _size);
void*              realloc(void* _block, size_t _size);
void*              aligned_alloc(size_t _alignment, size_t _size);
void               free(void* _block);
double             strtod(const char* _text, char** _end);
long               strtol(const char* _text, char** _end, int _base);
long long          strtoll(const char* _text, char** _end, int _base);
unsigned long      strtoul(const char* _text, char** _end, int _base);
unsigned long long strtoull(const char* _text, char** _end, int _base);
char*              getenv(const char* _name);
void               qsort(void*  _base,
                         size_t _count,
                         size_t _size,
                         int    (*_compare)(const void*, const void*));
void*              bsearch(const void* _key,
                           const void* _base,
                           size_t      _count,
                           size_t      _size,
                           int         (*_compare)(const void*, const void*));
int                abs(int _value);
long               labs(long _value);
__attribute__((noreturn)) void abort(void);

#ifdef __cplusplus
}
#endif

#endif  // DJINTERP_C_WASM_LIBC_STDLIB_H
