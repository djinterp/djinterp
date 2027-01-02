/*******************************************************************************
* re_std [algorithm]                                        prev_permutation.hpp
*
* prev_permutation algorithm header:
*   Rearranges [_first, _last) into the previous permutation in
* lexicographic order. Returns true on success; returns false and
* rewinds the range to the largest permutation (descending order)
* when the input was already the smallest.
*
*   Exact mirror of next_permutation: every comparison is flipped,
* so the scan looks for the rightmost DESCENT rather than the
* rightmost ascent, and the swap partner is the rightmost element
* LESS than the pivot.
*
*   PORTABILITY:
*   - std::prev_permutation is C++98.
*   - constexpr in std from C++20 (P0202); re_std lifts to C++14.
*   - Two overloads: default operator< and custom comparator.
*   - Bidirectional iterators suffice.
*
* HOW TO USE
* ----------
*   Include this header for re_std::prev_permutation, part of re_std's
* <algorithm>.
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
* path:      /include/re_std/cpp/algorithm/prev_permutation.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): TBA                                             created: 2026.08.24
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
0.  COMPATIBILITY MACROS
    --------------------
1.  PREV_PERMUTATION (DEFAULT operator<)
    ------------------------------------
2.  PREV_PERMUTATION (COMPARATOR)
    -----------------------------
*/

#ifndef RE_STD_ALGORITHM_PREV_PERMUTATION_HPP
#define RE_STD_ALGORITHM_PREV_PERMUTATION_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration
// re_std
#include "./iter_swap.hpp"  // iter_swap
#include "./reverse.hpp"    // reverse


//==============================================================================
// 0.  COMPATIBILITY MACROS
//==============================================================================

namespace re_std
{


//==============================================================================
// 1.  PREV_PERMUTATION (DEFAULT operator<)
//==============================================================================

/**
 * @brief Rearranges the range into the previous permutation in dictionary order
 *        by operator<.
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 * @return true; false when it was the first, and the range is then sorted
 *         descending.
 */
template<typename BidirIt>
RE_STD_CONSTEXPR_CPP14
bool
prev_permutation(
    BidirIt _first,
    BidirIt _last
)
{
    if (_first == _last)
    {
        return false;
    }

    BidirIt i = _last;
    --i;
    if (_first == i)
    {
        return false;                       // single element
    }

    for (;;)
    {
        BidirIt descent = i;
        --i;

        if (*descent < *i)
        {
            // rightmost element less than *_i
            BidirIt j = _last;
            while (!(*--j < *i))
            {
                // empty
            }
            re_std::iter_swap(i,
                              j);
            re_std::reverse(descent,
                            _last);

            return true;
        }

        if (i == _first)
        {
            // wholly ascending: rewind to the largest permutation
            re_std::reverse(_first,
                            _last);

            return false;
        }
    }
}


//==============================================================================
// 2.  PREV_PERMUTATION (COMPARATOR)
//==============================================================================

/**
 * @brief Rearranges the range into the previous permutation in dictionary order
 *        by _comp.
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 * @param[in] _comp   the ordering, a strict weak order.
 * @return true; false when it was the first, and the range is then sorted
 *         descending.
 */
template<typename BidirIt,
         typename Compare>
RE_STD_CONSTEXPR_CPP14
bool
prev_permutation(
    BidirIt _first,
    BidirIt _last,
    Compare _comp
)
{
    if (_first == _last)
    {
        return false;
    }

    BidirIt i = _last;
    --i;
    if (_first == i)
    {
        return false;
    }

    for (;;)
    {
        BidirIt descent = i;
        --i;

        if (_comp(*descent, *i))
        {
            BidirIt j = _last;
            while (!_comp(*--j, *i))
            {
                // empty
            }
            re_std::iter_swap(i,
                              j);
            re_std::reverse(descent,
                            _last);

            return true;
        }

        if (i == _first)
        {
            re_std::reverse(_first,
                            _last);

            return false;
        }
    }
}

}  // re_std


#endif  // RE_STD_ALGORITHM_PREV_PERMUTATION_HPP
