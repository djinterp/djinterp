/*******************************************************************************
* re_std [algorithm]                                           inplace_merge.hpp
*
* inplace_merge algorithm header:
*   Merges two consecutive sorted subranges [_first, _middle) and
* [_middle, _last) into a single sorted range [_first, _last), in
* place. Stable: equivalent elements from the left subrange precede
* equivalent elements from the right subrange.
*
*   ALGORITHM:
*   No-buffer divide-and-rotate (Knuth, TAOCP 5.2.4). Recursive; stack
* depth O(log N). The merge step:
*     1. If either half is empty, done. Single 1+1 case is one swap.
*     2. Otherwise split the LARGER half at its midpoint, binary-search
*        the mirror position in the other half (lower_bound or
*        upper_bound depending on which half was split — to preserve
*        stability), rotate the inner segment, recurse on the two
*        resulting halves.
*   The asymmetric binary-search choice (lower_bound when probing the
* right with a left-side element; upper_bound when probing the left
* with a right-side element) is what keeps the merge stable.
*
*   COMPLEXITY:
*   O((N1 + N2) * log(min(N1, N2))) — allocator-free. std's typical
* implementation uses get_temporary_buffer for O(N1 + N2) when
* allocation succeeds; re_std accepts the asymptotic loss for the
* allocator-free guarantee.
*
*   PORTABILITY:
*   - std::inplace_merge is C++98.
*   - constexpr in std from C++26; re_std does NOT lift (recursion depth
*     is data-dependent and rotate is a heavy primitive — mirrors std).
*   - Requires BidirectionalIterator.
*   - Two overloads: default operator< and custom comparator.
*   - This file IS the source of truth for the in-place merge
*     algorithm. stable_sort.hpp currently inlines a private copy
*     (_stable_in_place_merge_); when that file refactors it should
*     delete the private version and call re_std::inplace_merge.
*
* HOW TO USE
* ----------
*   Include this header for re_std::inplace_merge, part of re_std's <algorithm>.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. The language level config.hpp finds
* chooses what it declares.
*
*
* requires:  C++98 <--> C++26
* path:      /include/re_std/cpp/algorithm/inplace_merge.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
0.  INTERNAL DRIVER
    ---------------
1.  INPLACE_MERGE (DEFAULT operator<)
    ---------------------------------
2.  INPLACE_MERGE (COMPARATOR)
    --------------------------
*/

#ifndef RE_STD_ALGORITHM_INPLACE_MERGE_HPP
#define RE_STD_ALGORITHM_INPLACE_MERGE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration
// re_std
#include "./iter_swap.hpp"                  // iter_swap
#include "./lower_bound.hpp"                // lower_bound
#include "./upper_bound.hpp"                // upper_bound
#include "./rotate.hpp"                     // rotate
#include "../iterator/iterator_traits.hpp"  // iterator_traits
#include "../iterator/distance.hpp"         // distance
#include "../iterator/advance.hpp"          // advance
#include "../functional/less.hpp"           // less


namespace re_std
{


//==============================================================================
// 0.  INTERNAL DRIVER
//==============================================================================

/**
 * @brief Merges two sorted runs in place, recursively, by rotation; the lengths
 *        come in so they are not counted again.
 *
 * @param[in] _first   the first run's first element.
 * @param[in] _middle  the second run's first element.
 * @param[in] _last    one past the second run.
 * @param[in] _len1    the first run's length.
 * @param[in] _len2    the second run's length.
 * @param[in] _comp    the ordering, a strict weak order.
 */
template<typename BidirIt,
         typename Distance,
         typename Compare>
void
_inplace_merge_recurse_(
    BidirIt  _first,
    BidirIt  _middle,
    BidirIt  _last,
    Distance _len1,
    Distance _len2,
    Compare  _comp
)
{
    // empty half: nothing to merge
    if ( (_len1 == 0) ||
         (_len2 == 0) )
    {
        return;
    }

    // 1 + 1 base case: at most one swap
    if ((_len1 + _len2) == 2)
    {
        if (_comp(*_middle, *_first))
        {
            re_std::iter_swap(_first,
                              _middle);
        }

        return;
    }

    BidirIt  cut1;
    BidirIt  cut2;
    Distance len11;
    Distance len22;

    if (_len1 > _len2)
    {
        // split the larger (left) half at its midpoint
        len11 = _len1 / 2;
        cut1  = _first;
        re_std::advance(cut1,
                        len11);
        // *_cut1 is a left-side element; lower_bound on right preserves
        // left-before-right for equivalents
        cut2 = re_std::lower_bound(_middle,
                                   _last,
                                   *cut1,
                                   _comp);
        len22 = re_std::distance(_middle,
                                 cut2);
    }
    else
    {
        len22 = _len2 / 2;
        cut2  = _middle;
        re_std::advance(cut2,
                        len22);
        // *_cut2 is a right-side element; upper_bound on left preserves
        // left-before-right for equivalents
        cut1 = re_std::upper_bound(_first,
                                   _middle,
                                   *cut2,
                                   _comp);
        len11 = re_std::distance(_first,
                                 cut1);
    }

    // rotate the inner segment to bring matching halves together
    re_std::rotate(cut1,
                   _middle,
                   cut2);

    BidirIt new_middle = _first;
    re_std::advance(new_middle,
                    len11 + len22);

    _inplace_merge_recurse_(_first, cut1, new_middle,
                            len11, len22, _comp);
    _inplace_merge_recurse_(new_middle, cut2, _last,
                            _len1 - len11, _len2 - len22, _comp);

    return;
}


//==============================================================================
// 1.  INPLACE_MERGE (DEFAULT operator<)
//==============================================================================

/**
 * @brief Merges the sorted runs [_first, _middle) and [_middle, _last) into one
 *        sorted range, stably, without a buffer.
 *
 * @param[in] _first   the first run's first element.
 * @param[in] _middle  the second run's first element.
 * @param[in] _last    one past the second run.
 * @pre    Both runs are sorted by operator<.
 */
template<typename BidirIt>
void
inplace_merge(
    BidirIt _first,
    BidirIt _middle,
    BidirIt _last
)
{
    typedef typename iterator_traits<BidirIt>::value_type      value_type;
    typedef typename iterator_traits<BidirIt>::difference_type difference_type;

    difference_type len1 = re_std::distance(_first,
                                            _middle);
    difference_type len2 = re_std::distance(_middle,
                                            _last);

    _inplace_merge_recurse_(_first, _middle, _last, len1, len2,
                            re_std::less<value_type>());

    return;
}


//==============================================================================
// 2.  INPLACE_MERGE (COMPARATOR)
//==============================================================================

/**
 * @brief Merges the sorted runs [_first, _middle) and [_middle, _last) by
 *        _comp, stably, without a buffer.
 *
 * @param[in] _first   the first run's first element.
 * @param[in] _middle  the second run's first element.
 * @param[in] _last    one past the second run.
 * @param[in] _comp    the ordering, a strict weak order.
 * @pre    Both runs are sorted by _comp.
 */
template<typename BidirIt,
         typename Compare>
void
inplace_merge(
    BidirIt _first,
    BidirIt _middle,
    BidirIt _last,
    Compare _comp
)
{
    typedef typename iterator_traits<BidirIt>::difference_type difference_type;

    difference_type len1 = re_std::distance(_first,
                                            _middle);
    difference_type len2 = re_std::distance(_middle,
                                            _last);

    _inplace_merge_recurse_(_first,
                            _middle,
                            _last,
                            len1,
                            len2,
                            _comp);

    return;
}

}  // re_std


#endif  // RE_STD_ALGORITHM_INPLACE_MERGE_HPP
