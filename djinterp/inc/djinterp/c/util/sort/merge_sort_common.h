/*******************************************************************************
* djinterp [utility]                                         merge_sort_common.h
*
* The primitives every merge sort is built from.
*   A merge sort is a driver wrapped around two operations: merge two adjacent
* ordered runs into one, and sweep a whole range doing that at a fixed run
* width. What distinguishes one merge sort from another is only how the runs are
* chosen and by how many threads.
*
*   Bottom-up, not recursive. Runs start at width 1 - every single element is
* trivially ordered - and each pass doubles the width until one run covers the
* range. This costs the same comparisons as the recursive formulation and buys
* two things: no call stack at all, which matters where stack depth is budgeted,
* and a shape that partitions. Within a pass the run pairs are disjoint, so they
* may be merged in any order or all at once, which is why a concurrent driver
* hands each worker a slice of the same pass rather than a branch of a recursion
* tree. It is also the formulation sort_monoid.hpp describes: mconcat over a
* foldable of singleton runs is this loop.
*
*   The source and destination are separate, and the driver swaps them. A merge
* cannot write into the range it is reading, so each pass reads one buffer and
* writes the other; the driver exchanges their roles between passes and copies
* back at the end if the result landed in the scratch. Merging into scratch and
* copying back every pass would be correct and would cost twice the copying,
* which is why these take a destination rather than assuming one.
*
*   Stability is one comparison's direction. The merge takes from the right run
* only when the right element strictly precedes the left one; on equivalence it
* takes from the left. Since the left run holds the earlier elements, equal
* elements keep their input order. Reversing that test is a one-character change
* that still merges correctly and destroys stability.
*
*   Already-ordered run pairs are copied, not merged. If the first element of
* the right run does not precede the last element of the left, every element of
* the left run belongs before every element of the right, and the merge is a
* single block copy. One comparison replaces a whole span of them, so a range
* that arrives ordered costs O(n) comparisons in total instead of O(n log n) -
* and in the erased C path, where every comparison is an indirect call, that is
* the difference between the algorithms. The copies still happen, so the pass
* count is unchanged.
*
*   Complexity:
*     best:       O(n)      comparisons (ordered input; see above)
*     average:    O(n log n)
*     worst:      O(n log n)   (guaranteed - no input defeats it)
*     copies:     O(n log n)
*     space:      O(n)      auxiliary, supplied by the caller
*     stable:     yes
*
* HOW TO USE
* ----------
*   A driver calls d_merge_pass at widths 1, 2, 4 and so on, exchanging its
* source and destination between passes, or d_merge_runs for one pair of
* adjacent ordered runs. Neither checks its request: the driver does, with
* d_sort_verify.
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
* path:      /inc/djinterp/c/util/sort/merge_sort_common.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.10
*                                                            revised: 2026.12.15
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  PROPERTIES
    ----------
2.  MERGING
    -------
*/

#ifndef DJINTERP_C_UTIL_SORT_MERGE_SORT_COMMON_H
#define DJINTERP_C_UTIL_SORT_MERGE_SORT_COMMON_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../djinterp.h"  // framework root
#include "./sort_common.h"   // dj_sort_comparator, dj_sort_order


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  PROPERTIES
//==============================================================================

// D_MERGE_SORT_IS_STABLE
//   macro: 1 - the merge takes from the right run only on a strict
// precedence, so equal elements keep their input order.
#define D_MERGE_SORT_IS_STABLE     1

// D_MERGE_SORT_IS_IN_PLACE
//   macro: 0 - the only algorithm in the subsystem that needs auxiliary
// storage, one element per element of the range.
#define D_MERGE_SORT_IS_IN_PLACE   0

// D_MERGE_SORT_IS_ADAPTIVE
//   macro: 1 - in comparisons only. An ordered run pair is detected in one
// comparison and copied rather than merged, so ordered input costs O(n)
// comparisons instead of O(n log n). The copies are unaffected.
#define D_MERGE_SORT_IS_ADAPTIVE   1


//==============================================================================
// 2.  MERGING
//==============================================================================

/**
 * @brief Merges the ordered runs [`_begin`, `_mid`) and [`_mid`, `_end`) of
 *        `_src` into [`_begin`, `_end`) of `_dst`.
 *
 * @param[in]  _src         the range being read; never NULL.
 * @param[out] _dst         the range being written; never NULL, and distinct
 *                          from `_src`.
 * @param[in]  _begin       first index of the left run.
 * @param[in]  _mid         one past the left run, and the first index of the
 *                          right run; must lie in [`_begin`, `_end`].
 * @param[in]  _end         one past the right run.
 * @param[in]  _elem_size   element width in bytes; must be non-zero.
 * @param[in]  _comparator  the ordering; must be non-NULL with a non-NULL
 *                          compare.
 * @param[in]  _order       the direction; NONE behaves as ascending.
 */
void
d_merge_runs(
    const void*                      _src,
    void*                            _dst,
    size_t                           _begin,
    size_t                           _mid,
    size_t                           _end,
    size_t                           _elem_size,
    const struct dj_sort_comparator* _comparator,
    enum dj_sort_order               _order
);

/**
 * @brief Merges every adjacent pair of `_width`-element runs from `_src` into
 *        `_dst`, covering all `_count` elements.
 *
 * @param[in]  _src         the range being read; never NULL.
 * @param[out] _dst         the range being written; never NULL, and distinct
 *                          from `_src`.
 * @param[in]  _count       element count of both ranges.
 * @param[in]  _width       run width for this pass; must be non-zero.
 * @param[in]  _elem_size   element width in bytes; must be non-zero.
 * @param[in]  _comparator  the ordering; must be non-NULL with a non-NULL
 *                          compare.
 * @param[in]  _order       the direction; NONE behaves as ascending.
 */
void
d_merge_pass(
    const void*                      _src,
    void*                            _dst,
    size_t                           _count,
    size_t                           _width,
    size_t                           _elem_size,
    const struct dj_sort_comparator* _comparator,
    enum dj_sort_order               _order
);

D_EXTERN_C_END


#endif  // DJINTERP_C_UTIL_SORT_MERGE_SORT_COMMON_H
