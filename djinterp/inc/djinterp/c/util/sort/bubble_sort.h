/*******************************************************************************
* djinterp [utility]                                               bubble_sort.h
*
* Bubble sort: the sequential driver.
*   In-place, iterative, stable, comparison-based. A pass sweeps the adjacent
* pairs of the unsorted region and exchanges those out of order, which carries
* the largest remaining element to the region's end; the sorted suffix grows by
* at least one element per pass until the whole range is ordered.
*
*   The driver is three lines of loop. Everything it does is in
* bubble_sort_common.h, so a concurrent driver added later shares the pass and
* the compare-exchange rather than restating them.
*
*   The shrinking bound. The next pass stops at the index of the previous pass's
* last exchange, not one short of where that pass stopped. Nothing at or after
* that index moved, so it is already in final position. A nearly-sorted range
* therefore converges in far fewer passes, and an ordered one in exactly one.
*
*   Complexity:
*     best:     O(n)        (already sorted - one pass, no exchanges)
*     average:  O(n^2)
*     worst:    O(n^2)
*     space:    O(1)        (in place; the exchange temporary is a stack block)
*     stable:   yes         (only a strict precedence exchanges a pair)
*
*   When to reach for it. Almost never on size alone - quadratic is quadratic.
* It earns its place on ranges already nearly ordered, where the shrinking bound
* makes it linear and beats an algorithm that cannot exploit existing order, and
* on ranges small enough that the constant factor decides.
*
*   Cost of the erased interface. Ordering is an indirect call and exchange is
* width-driven, which together cost roughly 3x a bubble sort compiled against a
* known element type. That is inherent to a C function generic over its element
* type; a caller in C++ who needs the difference should use bubble_sort.hpp,
* whose templates monomorphise.
*
* HOW TO USE
* ----------
*   d_bubble_sort(items, count, sizeof(item), &ordering, D_SORT_ORDER_ASCENDING)
* sorts in place and returns D_SORT_STATUS_OK, or the formal status of a
* malformed request, leaving the range untouched.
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
* path:      /inc/djinterp/c/util/sort/bubble_sort.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.07
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SORTING
    -------
*/

#ifndef DJINTERP_C_UTIL_SORT_BUBBLE_SORT_H
#define DJINTERP_C_UTIL_SORT_BUBBLE_SORT_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../djinterp.h"        // framework root
#include "./sort_common.h"         // dj_sort_status, dj_sort_comparator,
                                   // dj_sort_order
#include "./bubble_sort_common.h"  // dj_sort_comparator, dj_sort_order


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  SORTING
//==============================================================================

/**
 * @brief Sorts the range in place by repeated passes of adjacent exchanges.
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
d_bubble_sort(
    void*                            _base,
    size_t                           _count,
    size_t                           _elem_size,
    const struct dj_sort_comparator* _comparator,
    enum dj_sort_order               _order
);

D_EXTERN_C_END


#endif  // DJINTERP_C_UTIL_SORT_BUBBLE_SORT_H
