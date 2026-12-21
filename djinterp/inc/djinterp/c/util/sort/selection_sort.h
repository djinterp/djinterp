/*******************************************************************************
* djinterp [utility]                                            selection_sort.h
*
* Selection sort: the sequential driver.
*   In-place, iterative, comparison-based, not stable. Each position takes the
* minimum of everything that remains, exchanged in from wherever it was found;
* the sorted prefix extends by exactly one element per step.
*
*   The driver is one call. Everything it does is in selection_sort_common.h, so
* a concurrent driver - which parallelises the scan rather than the sort -
* shares the search and the sweep rather than restating them.
*
*   Choose it for the writes, never for the comparisons. It always performs
* n(n-1)/2 comparisons, so insertion sort beats it on every input, ordered or
* not. What it offers is at most n-1 exchanges, one per position, no matter how
* disordered the input: an element travelling from the end of the array to the
* front costs one exchange, where bubble and insertion would touch every slot
* between. That trade pays only when elements are large and comparison is cheap.
*
*   Not stable. Exchanging the winner into place evicts whatever was there to
* the winner's old slot, past any number of equal elements. If stability
* matters, use insertion sort, which is both stable and faster; making this
* algorithm stable requires rotating instead of exchanging, which spends the
* writes that were the entire reason to choose it.
*
*   Complexity:
*     best:       O(n^2)    (the scan cannot be cut short)
*     average:    O(n^2)
*     worst:      O(n^2)
*     exchanges:  O(n)      (at most n-1; the reason to choose it)
*     space:      O(1)      (in place; the exchange temporary is a stack block)
*     stable:     no
*
*   Cost of the erased interface. Ordering is an indirect call, and this
* algorithm is nothing but comparisons, so the erased path pays for that more
* heavily than the others do. A caller in C++ should use selection_sort.hpp,
* whose templates monomorphise.
*
* HOW TO USE
* ----------
*   d_selection_sort(items, count, sizeof(item), &ordering,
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
* path:      /inc/djinterp/c/util/sort/selection_sort.h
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

#ifndef DJINTERP_C_UTIL_SORT_SELECTION_SORT_H
#define DJINTERP_C_UTIL_SORT_SELECTION_SORT_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../djinterp.h"           // framework root
#include "./sort_common.h"            // dj_sort_status, dj_sort_comparator,
                                      // dj_sort_order
#include "./selection_sort_common.h"  // dj_sort_comparator, dj_sort_order


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  SORTING
//==============================================================================

/**
 * @brief Sorts the range in place by giving each position the minimum of
 *        everything that remains.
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
d_selection_sort(
    void*                            _base,
    size_t                           _count,
    size_t                           _elem_size,
    const struct dj_sort_comparator* _comparator,
    enum dj_sort_order               _order
);

D_EXTERN_C_END


#endif  // DJINTERP_C_UTIL_SORT_SELECTION_SORT_H
