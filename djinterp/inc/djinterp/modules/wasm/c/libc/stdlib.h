/*******************************************************************************
* djinterp [wasm]                                                       stdlib.h
*
* Memory, number reading and the environment for a wasm32 build. strtof,
* strtod and strtold read exactly, each rounding once to its type's
* precision, as glibc does, with its ERANGE (a library built with
* D_CFG_WASM_REALS_HOST asks the host for strtod's instead). A long double
* is binary128 on wasm32. getenv asks the host, whose environment is
* whatever the page gives it.
*   The heap grows the module's memory as it needs, up to D_CFG_WASM_HEAP_MAX
* bytes of memory when the library is built with it set (0, the default,
* leaves the engine's own limit). A size it cannot hold, or one that would
* pass that limit, gets NULL and ENOMEM, never a short block.
*   qsort is a stable merge sort, so that equal elements keep their order
* and a sort gives one answer in every build.
*
* HOW TO USE
* ----------
*   A unit compiled with the wasm32 kit's flags (build/wasm/build.sh
* --cflags, or wasm.mk's DJINTERP_WASM_CFLAGS) has this folder on
* -isystem, so it includes <stdlib.h> as C's own; the program links the
* kit's archive, libdjinterp_wasm_libc.a.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   Given to the library's own build with -D (build.sh's FLAGs, wasm.mk's
* DJINTERP_WASM_LIBC_FLAGS): D_CFG_WASM_HEAP_MAX, the bytes of memory the
* heap may grow to (0, the default, leaves the engine's limit); and
* D_CFG_WASM_REALS, which reads reals in C (D_CFG_WASM_REALS_C, the
* default) or asks the host (D_CFG_WASM_REALS_HOST).
*
*
* requires:  C99 <--> C23
* path:      /inc/djinterp/modules/wasm/c/libc/stdlib.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.12.25
*******************************************************************************/

#ifndef DJINTERP_C_WASM_LIBC_STDLIB_H
#define DJINTERP_C_WASM_LIBC_STDLIB_H 1

#include <stddef.h>  // size_t, NULL

#ifdef __cplusplus
extern "C" {
#endif  // __cplusplus

/**
 * @brief As C's: allocates a block.
 *
 * @param[in] _size  its size in bytes.
 * @return the block, aligned for any type, or `NULL`.
 */
void*
malloc(
    size_t _size
);

/**
 * @brief As C's: allocates a zeroed block of `_count` items.
 *
 * @param[in] _count  the count of items.
 * @param[in] _size   an item's size in bytes.
 * @return the block, or `NULL`, also when the size overflows.
 */
void*
calloc(
    size_t _count,
    size_t _size
);

/**
 * @brief As C's: resizes a block, moving it when it must.
 *
 * @param[in] _block  the block, or `NULL` to allocate.
 * @param[in] _size   its new size in bytes.
 * @return the block, or `NULL` with `_block` left as it was.
 */
void*
realloc(
    void*  _block,
    size_t _size
);

/**
 * @brief As C's: allocates a block whose address is a multiple of `_alignment`.
 *
 * @param[in] _alignment  the alignment, a power of two.
 * @param[in] _size       its size in bytes.
 * @return the block, which free and realloc take, or `NULL`.
 */
void*
aligned_alloc(
    size_t _alignment,
    size_t _size
);

/**
 * @brief As C's: frees a block.
 *
 * @param[in] _block  the block, or `NULL` for nothing.
 */
void
free(
    void* _block
);

/**
 * @brief As C's: reads a real from text.
 *
 * @param[in]  _text  the text.
 * @param[out] _end   receives where the reading stopped; may be `NULL`.
 * @return the value; with ERANGE when it overflows, or underflows and is not
 *         exact.
 */
double
strtod(
    const char* _text,
    char**      _end
);

/**
 * @brief As C's: reads a float from text, rounding once.
 *
 * @param[in]  _text  the text.
 * @param[out] _end   receives where the reading stopped; may be `NULL`.
 * @return the value; with ERANGE when it overflows, or when, rounded to a
 *         float's precision, it is below the least normal float and the
 *         float is not exact.
 */
float
strtof(
    const char* _text,
    char**      _end
);

/**
 * @brief As C's: reads a long double from text, rounding once.
 *
 * @param[in]  _text  the text.
 * @param[out] _end   receives where the reading stopped; may be `NULL`.
 * @return the value, binary128's nearest; with ERANGE as strtof's.
 */
long double
strtold(
    const char* _text,
    char**      _end
);

/**
 * @brief As C's: reads a long from text.
 *
 * @param[in]  _text  the text.
 * @param[out] _end   receives where the reading stopped; may be `NULL`.
 * @param[in]  _base  the base, 2 to 36, or 0 to read it from the prefix.
 * @return the value; LONG_MIN or LONG_MAX, with ERANGE, when it does not fit.
 */
long
strtol(
    const char* _text,
    char**      _end,
    int         _base
);

/**
 * @brief As C's: reads a long long from text.
 *
 * @param[in]  _text  the text.
 * @param[out] _end   receives where the reading stopped; may be `NULL`.
 * @param[in]  _base  the base, 2 to 36, or 0 to read it from the prefix.
 * @return the value; LLONG_MIN or LLONG_MAX, with ERANGE, when it does not fit.
 */
long long
strtoll(
    const char* _text,
    char**      _end,
    int         _base
);

/**
 * @brief As C's: reads an unsigned long from text.
 *
 * @param[in]  _text  the text.
 * @param[out] _end   receives where the reading stopped; may be `NULL`.
 * @param[in]  _base  the base, 2 to 36, or 0 to read it from the prefix.
 * @return the value; ULONG_MAX, with ERANGE, when it does not fit.
 */
unsigned long
strtoul(
    const char* _text,
    char**      _end,
    int         _base
);

/**
 * @brief As C's: reads an unsigned long long from text.
 *
 * @param[in]  _text  the text.
 * @param[out] _end   receives where the reading stopped; may be `NULL`.
 * @param[in]  _base  the base, 2 to 36, or 0 to read it from the prefix.
 * @return the value; ULLONG_MAX, with ERANGE, when it does not fit.
 */
unsigned long long
strtoull(
    const char* _text,
    char**      _end,
    int         _base
);

/**
 * @brief As C's: the host's value of an environment variable, held until the
 *        next call.
 *
 * @param[in] _name  the variable's name.
 * @return the value, or `NULL` when it is unset, or with ENOMEM when no memory
 *         is left to hold it.
 */
char*
getenv(
    const char* _name
);

/**
 * @brief As C's, and stable: sorts `_count` items of `_size` bytes.
 *
 * @param[in,out] _base     the items.
 * @param[in]     _count    the count of items.
 * @param[in]     _size     an item's size in bytes.
 * @param[in]     _compare  below, at or above 0 as its first item sorts before,
 *                          with or after its second.
 */
void
qsort(
    void*  _base,
    size_t _count,
    size_t _size,
    int (*_compare)(const void*, const void*)
);

/**
 * @brief As C's: finds an item in a sorted array.
 *
 * @param[in] _key      the item looked for.
 * @param[in] _base     the items, sorted by `_compare`.
 * @param[in] _count    the count of items.
 * @param[in] _size     an item's size in bytes.
 * @param[in] _compare  below, at or above 0 as the key sorts before, with or
 *                      after an item.
 * @return an item equal to the key, or `NULL`.
 */
void*
bsearch(
    const void* _key,
    const void* _base,
    size_t      _count,
    size_t      _size,
    int (*_compare)(const void*, const void*)
);

/**
 * @brief As C's: the absolute value.
 *
 * @param[in] _value  the value.
 * @return `_value` without its sign; undefined for INT_MIN, as in C.
 */
int
abs(
    int _value
);

/**
 * @brief As C's: the absolute value of a long.
 *
 * @param[in] _value  the value.
 * @return `_value` without its sign; undefined for LONG_MIN, as in C.
 */
long
labs(
    long _value
);

/**
 * @brief As C's: the host is told "abort", then the program traps.
 */
__attribute__((noreturn))
void
abort(void);

#ifdef __cplusplus
}
#endif  // __cplusplus


#endif  // DJINTERP_C_WASM_LIBC_STDLIB_H
