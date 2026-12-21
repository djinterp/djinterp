/*******************************************************************************
* djinterp [utility]                                        bubble_sort_common.h
*
* The primitives every bubble sort is built from, sequential or concurrent.
*   A bubble sort is a driver wrapped around two operations: exchange an
* adjacent pair if it is out of order, and sweep a run of adjacent pairs doing
* so. What distinguishes one bubble sort from another is only which pairs get
* swept, in what order, and by how many threads. Those two operations live here
* so that the drivers do not each carry a copy.
*
*   What the drivers do with them:
*
*     - The sequential driver (bubble_sort.h) sweeps [1, end) repeatedly,
*       shrinking `end` to the last exchange each time.
*
*     - A block-partitioned concurrent driver gives each worker a sub-range and
*       calls d_bubble_pass on it, then reconciles the boundaries.
*
*     - An odd-even transposition driver - the standard parallel bubble sort
*       - alternates two phases: pairs (0,1),(2,3),... Then (1,2),(3,4),...
*       Within a phase every pair is disjoint, so the pairs can be exchanged in
*       any order or all at once, which is what makes the algorithm parallel.
*       That driver uses d_bubble_compare_exchange directly and never needs a
*       sweep at all.
*
*   The atom is where stability lives. D_bubble_compare_exchange exchanges only
* on a strict precedence, so equivalent elements are never moved past one
* another. Every driver built on it inherits that, and any driver that
* open-codes the comparison instead may not - which is the practical reason the
* atom is a function and not advice.
*
*   Complexity of one pass:
*     comparisons: exactly (end - begin)
*     exchanges:   0 to (end - begin)
*     space:       O(1)
*
* HOW TO USE
* ----------
*   A driver calls d_bubble_pass over the pairs it wants swept and shrinks its
* bound to the index the pass returns; an odd-even driver calls
* d_bubble_compare_exchange on each disjoint pair of a phase. Neither checks its
* request: the driver does, with d_sort_verify.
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
* path:      /inc/djinterp/c/util/sort/bubble_sort_common.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.10
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  PROPERTIES
    ----------
2.  SWEEPING A RUN OF PAIRS
    -----------------------
3.  THE ADJACENT PAIR
    -----------------
*/

#ifndef DJINTERP_C_UTIL_SORT_BUBBLE_SORT_COMMON_H
#define DJINTERP_C_UTIL_SORT_BUBBLE_SORT_COMMON_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../djinterp.h"  // framework root
#include "../swap.h"         // d_memswap
#include "./sort_common.h"   // dj_sort_comparator, dj_sort_order


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  PROPERTIES
//==============================================================================

// D_BUBBLE_SORT_IS_STABLE
//   macro: 1 - only a strict precedence exchanges a pair, so equivalent
// elements never move past one another.
#define D_BUBBLE_SORT_IS_STABLE     1

// D_BUBBLE_SORT_IS_IN_PLACE
//   macro: 1 - O(1) auxiliary storage, none of it allocated.
#define D_BUBBLE_SORT_IS_IN_PLACE   1

// D_BUBBLE_SORT_IS_ADAPTIVE
//   macro: 1 - a sweep reports where it last exchanged, which lets a driver
// shrink its bound and finish ordered input in one pass.
#define D_BUBBLE_SORT_IS_ADAPTIVE   1


//==============================================================================
// 2.  SWEEPING A RUN OF PAIRS
//==============================================================================

/**
 * @brief Sweeps the adjacent pairs (i-1, i) for i in [`_begin`, `_end`),
 *        exchanging each pair that is out of order, and reports where it last
 *        had to.
 *
 * @param[in,out] _base        the range; never NULL.
 * @param[in]     _begin       index of the first pair's later element; must be
 *                             at least 1.
 * @param[in]     _end         one past the last pair's later element; must not
 *                             exceed the element count.
 * @param[in]     _elem_size   element width in bytes; must be non-zero.
 * @param[in]     _comparator  the ordering; must be non-NULL with a non-NULL
 *                             compare.
 * @param[in]     _order       the direction; NONE behaves as ascending.
 * @return the index of the later element of the last pair exchanged, or 0 when
 *         the sweep exchanged nothing.
 */
size_t
d_bubble_pass(
    void*                            _base,
    size_t                           _begin,
    size_t                           _end,
    size_t                           _elem_size,
    const struct dj_sort_comparator* _comparator,
    enum dj_sort_order               _order
);


//==============================================================================
// 3.  THE ADJACENT PAIR
//==============================================================================

/**
 * @brief Exchanges the pair at `_earlier` and `_later` when the later element
 *        strictly precedes the earlier one.
 *
 * @param[in,out] _earlier     the earlier element of the pair; never NULL.
 * @param[in,out] _later       the later element; never NULL.
 * @param[in]     _elem_size   element width in bytes.
 * @param[in]     _comparator  the ordering; must be non-NULL with a non-NULL
 *                             compare.
 * @param[in]     _order       the direction; NONE behaves as ascending.
 * @return true when the pair was out of order and has been exchanged.
 *
 * The atom of every bubble sort. STRICT precedence is what makes the family
 * stable: an exchange on equivalence would reorder equal elements, so this is
 * the one comparison no driver should open-code.
 *
 * Inline because it is the innermost operation of every driver; the exchange it
 * delegates to is not, since that is a loop of its own.
 */
D_STATIC_INLINE
bool
d_bubble_compare_exchange(
    void*                            _earlier,
    void*                            _later,
    size_t                           _elem_size,
    const struct dj_sort_comparator* _comparator,
    enum dj_sort_order               _order
)
{
    // out of order only when the LATER element strictly precedes the earlier
    if (!d_sort_precedes(_comparator,
                         _order,
                         _later,
                         _earlier))
    {
        return false;
    }

    d_memswap(_earlier,
              _later,
              _elem_size);

    return true;
}

D_EXTERN_C_END


#endif  // DJINTERP_C_UTIL_SORT_BUBBLE_SORT_COMMON_H
