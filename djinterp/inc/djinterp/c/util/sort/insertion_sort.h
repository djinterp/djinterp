/*******************************************************************************
* djinterp [utility]                                            insertion_sort.h
*
* Insertion sort: the sequential driver.
*   In-place, iterative, stable, comparison-based. Each element is placed into
* the ordered run growing behind it, so the sorted prefix extends by exactly one
* element per step until it is the whole range.
*
*   The driver is one call. Everything it does is in insertion_sort_common.h, so
* a concurrent driver, or a small-range fallback inside quicksort, shares the
* placement and the sweep rather than restating them.
*
*   One sweep, not many. Insertion and bubble move elements the same way - one
* place at a time, between adjacent neighbours - and differ in when they stop.
* Bubble sweeps until a sweep exchanges nothing; insertion sweeps once, because
* each step leaves the prefix fully ordered rather than only pushing one element
* to its end. That, plus shifting rather than exchanging, is why insertion beats
* bubble on the same input despite sharing its complexity class.
*
*   Complexity:
*     best:     O(n)        (already sorted - one comparison per element,
*                            and no writes at all)
*     average:  O(n^2)
*     worst:    O(n^2)
*     space:    O(1)        (in place; the lift is a stack block)
*     stable:   yes         (a candidate never travels past an equivalent)
*
*   When to reach for it. The default choice among the quadratic sorts: it beats
* bubble and selection on nearly every input, it is stable, and it is what the
* O(n log n) algorithms fall back to on small sub-ranges, where its low constant
* factor wins outright.
*
*   Cost of the erased interface. Ordering is an indirect call and placement is
* width-driven, which together cost several times an insertion sort compiled
* against a known element type. That is inherent to a C function generic over
* its element type; a caller in C++ who needs the difference should use
* insertion_sort.hpp, whose templates monomorphise.
*
* HOW TO USE
* ----------
*   d_insertion_sort(items, count, sizeof(item), &ordering,
* D_SORT_ORDER_ASCENDING) sorts in place and returns D_SORT_STATUS_OK, or the
* formal status of a malformed request, leaving the range untouched.
*
* OPTIONS
* -------
*   Each call's comparator, with its context, and its direction, enum
* dj_sort_order; there is no program-wide setting.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. The sort subsystem has no knobs, and
* nothing in it allocates.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/util/sort/insertion_sort.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.10
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SORTING
    -------
*/

#ifndef DJINTERP_C_UTIL_SORT_INSERTION_SORT_H
#define DJINTERP_C_UTIL_SORT_INSERTION_SORT_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../djinterp.h"           // framework root
#include "./sort_common.h"            // dj_sort_status, dj_sort_comparator,
                                      // dj_sort_order
#include "./insertion_sort_common.h"  // dj_sort_comparator, dj_sort_order


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  SORTING
//==============================================================================

/**
 * @brief Sorts the range in place by placing each element into the ordered
 *        prefix behind it.
 *
 * @param[in,out] _base        the range; may be NULL only when `_count` is 0.
 * @param[in]     _count       element count.
 * @param[in]     _elem_size   element width in bytes; must be non-zero.
 * @param[in]     _comparator  the ordering; must be non-NULL with a non-NULL
 *                             compare.
 * @param[in]     _order       the direction; NONE behaves as ascending.
 * @return D_SORT_STATUS_OK on success, otherwise the formal status from
 *         d_sort_verify describing what is wrong with the request.
 */
enum dj_sort_status
d_insertion_sort(
    void*                            _base,
    size_t                           _count,
    size_t                           _elem_size,
    const struct dj_sort_comparator* _comparator,
    enum dj_sort_order               _order
);

D_EXTERN_C_END


#endif  // DJINTERP_C_UTIL_SORT_INSERTION_SORT_H
