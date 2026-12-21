/*******************************************************************************
* djinterp [utility]                                                merge_sort.h
*
* Merge sort: the sequential driver.
*   Stable, comparison-based, O(n log n) in every case - no input defeats it,
* which is what separates it from quicksort. It is the only algorithm in the
* subsystem that is not in place, and the only one whose entry point can fail
* for a reason that is not a caller error.
*
*   The two-call protocol. Nothing here allocates, so the caller supplies the
* scratch:
*
*       size_t bytes = d_merge_sort_scratch_size(count, sizeof(item));
*       void*  work  = malloc(bytes);
*       enum dj_sort_status s = d_merge_sort(items, count, sizeof(item),
*                                           &ordering, D_SORT_ORDER_ASCENDING,
*                                           work, bytes);
*
*   Measure, then sort. This is where the status enum's split earns itself: a
* buffer that is too small returns D_SORT_STATUS_BUFFER_TOO_SMALL, which is
* MECHANICAL - the request was well formed and the machinery ran short, so the
* caller can supply more and retry. Every other failure is FORMAL and means the
* request was never sortable. A caller that distinguishes them with
* D_SORT_STATUS_IS_MECHANICAL can retry the first and must not retry the second.
*
*   The scratch must be aligned for the element type. Elements are copied into
* it and then handed to the comparator, which dereferences them as their real
* type. Storage from malloc is suitably aligned for any type and is always safe;
* an array of the element type is safe; a `char` array on the stack is not, and
* is the one way to get this wrong.
*
*   Complexity:
*     best:       O(n)      comparisons (ordered input - ordered run pairs
*                           are detected and copied rather than merged)
*     average:    O(n log n)
*     worst:      O(n log n)   (guaranteed)
*     space:      O(n)      auxiliary, supplied by the caller
*     stable:     yes
*
*   When to reach for it. When the worst case matters - it has no bad input,
* where quicksort does - or when stability is required at O(n log n), which no
* other algorithm here offers. The price is the buffer.
*
* HOW TO USE
* ----------
*   Measure, then sort: d_merge_sort_scratch_size(count, sizeof(item)) gives the
* bytes of scratch, which the caller allocates, aligned for the element type
* (storage from malloc is), and passes to d_merge_sort with the range. A buffer
* too small returns D_SORT_STATUS_BUFFER_TOO_SMALL, which a caller may retry
* with more; any other failure is a malformed request.
*
* OPTIONS
* -------
*   Each call's comparator, with its context, its direction, enum dj_sort_order,
* and its scratch; there is no program-wide setting.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. The sort subsystem has no knobs, and
* nothing in it allocates.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/util/sort/merge_sort.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.10
*                                                            revised: 2026.12.15
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SORTING
    -------
*/

#ifndef DJINTERP_C_UTIL_SORT_MERGE_SORT_H
#define DJINTERP_C_UTIL_SORT_MERGE_SORT_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../djinterp.h"       // framework root
#include "./sort_common.h"        // dj_sort_status, dj_sort_comparator,
                                  // dj_sort_order
#include "./merge_sort_common.h"  // dj_sort_comparator, dj_sort_order


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  SORTING
//==============================================================================

/**
 * @brief The scratch, in bytes, that d_merge_sort needs for a range of `_count`
 *        elements of `_elem_size` bytes.
 *
 * @param[in] _count      element count.
 * @param[in] _elem_size  element width in bytes.
 * @return the required scratch in bytes, or 0 when none is needed or the range
 *         is not addressable.
 */
size_t
d_merge_sort_scratch_size(
    size_t _count,
    size_t _elem_size
);

/**
 * @brief Sorts the range in place, using the caller's scratch, by merging runs
 *        of doubling width until one run covers it.
 *
 * @param[in,out] _base          the range; may be NULL only when `_count` is 0.
 * @param[in]     _count         element count.
 * @param[in]     _elem_size     element width in bytes; must be non-zero.
 * @param[in]     _comparator    the ordering; must be non-NULL with a non-NULL
 *                               compare.
 * @param[in]     _order         the direction; NONE behaves as ascending.
 * @param[in,out] _scratch       auxiliary storage of at least
 *                               d_merge_sort_scratch_size bytes, aligned for
 *                               the element type; may be NULL only when the
 *                               range holds fewer than two elements.
 * @param[in]     _scratch_size  the size of `_scratch` in bytes.
 * @return D_SORT_STATUS_OK on success; D_SORT_STATUS_BUFFER_TOO_SMALL when the
 *         scratch does not cover the range, with the range left untouched;
 *         otherwise the formal status from d_sort_verify.
 */
enum dj_sort_status
d_merge_sort(
    void*                            _base,
    size_t                           _count,
    size_t                           _elem_size,
    const struct dj_sort_comparator* _comparator,
    enum dj_sort_order               _order,
    void*                            _scratch,
    size_t                           _scratch_size
);

D_EXTERN_C_END


#endif  // DJINTERP_C_UTIL_SORT_MERGE_SORT_H
