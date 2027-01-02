/*******************************************************************************
* djinterp [utility]                                       quick_sort_common.hpp
*
* The primitives every quicksort is built from.
*   A quicksort is a driver wrapped around two operations: choose a pivot and
* move it to the front of the range, then partition the rest around it. What
* distinguishes one quicksort from another is how it recurses - which side it
* descends, which it loops on, and where it stops subdividing.
*
*     - The sequential driver (quick_sort.hpp) partitions, recurses into the
*       smaller side and loops on the larger, and hands any sub-range of
*       insertion_threshold elements or fewer to insertion sort.
*     - A task-parallel driver partitions the same way and gives the two sides
*       to different workers; the partition is a primitive here so that driver
*       can share it.
*     - A selection (nth-element) driver partitions and descends into one side
*       only.
*
*   Median of three, moved to the front. The pivot is the median of the first,
* middle and last elements, which keeps ordered and reversed input - the cases a
* first-element pivot turns quadratic - at O(n log n). The three are put in
* order in place, so the middle one is the median, and that median is then
* exchanged to the front, where the partition expects its pivot.
*
*   Hoare convergence, stopping on equals. Two indices close in from the ends of
* the range; each stops at an element equivalent to the pivot, and the two
* stopped elements are exchanged. Stopping on equals costs exchanges that a run
* of equivalent elements does not need, but it splits such a run down the
* middle - a partitioner that skipped equals would put the whole run on one
* side, and an input of one repeated value would go quadratic.
*
* HOW TO USE
* ----------
*   A caller sorting a range includes quick_sort.hpp instead; this header is for
* the drivers. quick_sort_traits holds the family's properties, and the
* primitives (quick_sort_median_of_three, quick_sort_partition) are in
* internal::.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   D_CFG_SORT_QUICK_INSERTION_THRESHOLD (cfg_sort.h, 16 by default) sets
* quick_sort_traits::insertion_threshold.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/cpp/util/sort/quick_sort_common.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.12
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  ALGORITHM TRAITS
    ----------------
2.  PRIMITIVES
    ----------
*/

#ifndef DJINTERP_UTIL_SORT_QUICK_SORT_COMMON_HPP
#define DJINTERP_UTIL_SORT_QUICK_SORT_COMMON_HPP 1

// std
#include <algorithm>  // std::iter_swap
// djinterp
#include "../../djinterp.hpp"                        // framework root
#include "../../../config/cpp/util/sort/cfg_sort.h"  // insertion threshold


NS_DJINTERP


//==============================================================================
// 1.  ALGORITHM TRAITS
//==============================================================================

// quick_sort_traits
//   struct: compile-time properties of the quicksort family, so a caller
// choosing between algorithms can branch on the property rather than the name.
//   - is_stable:   no   (the partition exchanges across the whole range)
//   - is_in_place: yes  (no buffer; the recursion stack is O(log n) deep,
//                        because only the smaller side is recursed into)
//   - is_adaptive: no   (ordered input is partitioned like any other; the
//                        median-of-three pivot keeps it O(n log n), not O(n))
//   - insertion_threshold: sub-ranges of this many elements or fewer are
//                        finished with insertion sort.
//                        D_CFG_SORT_QUICK_INSERTION_THRESHOLD; 16 by default.
struct quick_sort_traits
{
    static D_CONSTEXPR_VAR bool is_stable   = false;
    static D_CONSTEXPR_VAR bool is_in_place = true;
    static D_CONSTEXPR_VAR bool is_adaptive = false;

    static D_CONSTEXPR_VAR int  insertion_threshold =
        D_INTERNAL_SORT_QUICK_INSERTION_THRESHOLD;
};


//==============================================================================
// 2.  PRIMITIVES
//==============================================================================

NS_INTERNAL

    /**
     * @brief Orders the elements at _first, _mid and _end so that *_first,
     *        *_mid, *_end ascend under _comparator, then exchanges the median -
     *        now at _mid - to _first, where quick_sort_partition expects the
     *        pivot. On return *_mid holds the smallest of the three and *_end
     *        the largest.
     *
     * @note The three positions may coincide; an exchange of a position with
     *       itself leaves it unchanged, so a degenerate triple is harmless.
     *
     * @tparam    RandomIterator  a random-access iterator.
     * @tparam    Comparator      a strict weak order on the elements.
     * @param[in] _first          the first position.
     * @param[in] _mid            the middle position.
     * @param[in] _end            the last position.
     * @param[in] _comparator     the comparison, a strict weak order.
     */
    template<typename RandomIterator,
             typename Comparator>
    void
    quick_sort_median_of_three(
        RandomIterator _first,
        RandomIterator _mid,
        RandomIterator _end,
        Comparator     _comparator
    )
    {
        // put the triple in order: *_first, *_mid, *_end
        if (_comparator(*_mid,
                        *_first))
        {
            std::iter_swap(_first,
                           _mid);
        }

        if (_comparator(*_end,
                        *_first))
        {
            std::iter_swap(_first,
                           _end);
        }

        if (_comparator(*_end,
                        *_mid))
        {
            std::iter_swap(_mid,
                           _end);
        }

        // the median goes to the front, where the partition takes its pivot
        std::iter_swap(_first,
                       _mid);

        return;
    }

    /**
     * @brief Partitions [_first, _last) around the pivot at *_first and returns
     *        the pivot's final position. On return no element before it follows
     *        the pivot and no element after it precedes the pivot.
     *
     * @note _low advances past elements that strictly precede the pivot and
     *       _high retreats past elements the pivot strictly precedes; both stop
     *       at an equivalent, and the two stopped elements are exchanged. When
     *       the indices cross, _high is the last slot of the left side, and the
     *       pivot is exchanged into it.
     *
     * @note The range must not be empty: the pivot is read from *_first and the
     *       scan starts at _last - 1. quick_sort_apply never calls it on one.
     *
     * @tparam    RandomIterator  a random-access iterator.
     * @tparam    Comparator      a strict weak order on the elements.
     * @param[in] _first          the range's first element.
     * @param[in] _last           one past the range's last element.
     * @param[in] _comparator     the comparison, a strict weak order.
     * @return the pivot's final position.
     */
    template<typename RandomIterator,
             typename Comparator>
    RandomIterator
    quick_sort_partition(
        RandomIterator _first,
        RandomIterator _last,
        Comparator     _comparator
    )
    {
        RandomIterator low  = _first + 1;
        RandomIterator high = _last - 1;

        for (;;)
        {
            // the left side takes everything that strictly precedes the pivot
            while ( (low <= high) &&
                    (_comparator(*low,
                                 *_first)) )
            {
                ++low;
            }

            // the right side, everything the pivot strictly precedes
            while ( (low <= high) &&
                    (_comparator(*_first,
                                 *high)) )
            {
                --high;
            }

            // crossed: the partition is complete
            if (low > high)
            {
                break;
            }

            // two misplaced elements - or two equivalents of the pivot,
            // which this splits between the sides
            std::iter_swap(low,
                           high);

            ++low;
            --high;
        }

        // the pivot into its final position
        std::iter_swap(_first,
                       high);

        return high;
    }

NS_END  // internal

NS_END  // djinterp


#endif  // DJINTERP_UTIL_SORT_QUICK_SORT_COMMON_HPP
