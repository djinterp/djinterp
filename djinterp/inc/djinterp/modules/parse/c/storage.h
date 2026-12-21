/*******************************************************************************
* djinterp [parse]                                                     storage.h
*
* The one growth policy the subframework's containers share.
*   Four containers here hold an array that may be caller-supplied or owned:
* the operator registry, the operand pool's two arrays, the instruction stream,
* and the diagnostic sink. Each had written the same twelve lines - refuse if
* the storage is not ours, double until the requirement fits, reallocate, zero
* the tail - and the fourth copy is the one that justifies extracting it.
*
*   WHAT IS NOT EXTRACTED, AND WHY. Not the containers themselves. A generic
* buffer carrying an element size would turn every access into a runtime
* multiply against a loaded stride, and d_parse_op_set_find is the innermost
* thing in the system: it must stay `&set->ops[code]`, a shift and a load
* against a typed array. So the containers keep their typed fields and share
* only the algorithm, which is where the duplication actually was.
*
*   The diagnostic sink deliberately does not use this: a full sink keeps
* tallying what it can no longer store, which is a better behaviour than
* growing without bound while something upstream misbehaves.
*
*   Requires: c/djinterp.h (qualifier kit) and config/parse/cfg_parse.h.
*
* HOW TO USE
* ----------
*   A container calls d_parse_grow with its array, its capacity, the count it
* needs and its element's size; the array grows, its new tail zeroed, or the
* call says it cannot.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. The policy is fixed.
*
* CONFIGURATION
* -------------
*   d_parse_grow exists only where some part of parse may allocate
* (D_INTERNAL_PARSE_HEAP, from the heap knobs of cfg_parse.h).
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/parse/c/storage.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.19
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_C_PARSE_STORAGE_H
#define DJINTERP_C_PARSE_STORAGE_H 1

// djinterp
#include "../../../c/djinterp.h"    // framework root
#include "../config/c/cfg_parse.h"  // D_INTERNAL_PARSE_HEAP
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t

#if (D_INTERNAL_PARSE_HEAP == 1)


D_EXTERN_C_BEGIN

/**
 * @brief Ensures an array can hold a given number of elements, reallocating if
 *        it must.
 *
 * @warning Growth doubles, so the caller's own pointers into the old storage
 *          are invalid afterwards. Every container here stores offsets rather
 *          than interior pointers for exactly this reason.
 *
 * @param[in,out] _data      the current storage; may be NULL for a container
 *                           that has none.
 * @param[in,out] _capacity  in, the elements the storage holds; out, what it
 *                           holds afterwards.
 * @param[in]     _needed    the elements it must hold; must be at least 1.
 * @param[in]     _stride    the size of one element in bytes.
 * @param[in]     _owned     non-zero when this storage was allocated by its
 *                           container, and may therefore be reallocated.
 *                           Caller-supplied storage never is.
 * @pre _capacity is not NULL and _needed is not 0, so NULL unambiguously means
 *      failure rather than "nothing to do".
 * @return the storage to use - the same pointer when it was already large
 *         enough, a new one when it grew - or NULL when the storage is not
 *         growable, the requirement overflows, or the allocator refused.
 */
void*
d_parse_grow(
    void*     _data,
    uint32_t* _capacity,
    uint32_t  _needed,
    uint32_t  _stride,
    int       _owned
);

D_EXTERN_C_END

#endif  // D_INTERNAL_PARSE_HEAP


#endif  // DJINTERP_C_PARSE_STORAGE_H
