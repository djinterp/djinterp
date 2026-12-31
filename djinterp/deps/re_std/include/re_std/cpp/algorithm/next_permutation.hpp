/*******************************************************************************
* re_std [algorithm]                                        next_permutation.hpp
*
* next_permutation algorithm header:
*   Rearranges [_first, _last) into the next permutation in
* lexicographic order. Returns true on success; returns false and
* rewinds the range to the smallest permutation (ascending order)
* when the input was already the largest.
*
*   ALGORITHM (Pandita's, O(N)):
*     1. scan right-to-left for the rightmost ascent, i.e. the last
*        position i with *i < *(i+1);
*     2. if none exists the range is descending - reverse it and
*        report false;
*     3. otherwise scan right-to-left for the rightmost j with
*        *i < *j, swap i and j, and reverse the suffix after i.
*
*   PORTABILITY:
*   - std::next_permutation is C++98.
*   - constexpr in std from C++20 (P0202); re_std lifts to C++14.
*   - Two overloads: default operator< and custom comparator.
*   - Bidirectional iterators suffice.
*
* HOW TO USE
* ----------
*   Include this header for re_std::next_permutation, part of re_std's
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
* path:      /include/re_std/cpp/algorithm/next_permutation.hpp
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
1.  NEXT_PERMUTATION (DEFAULT operator<)
    ------------------------------------
2.  NEXT_PERMUTATION (COMPARATOR)
    -----------------------------
*/

#ifndef RE_STD_ALGORITHM_NEXT_PERMUTATION_HPP
#define RE_STD_ALGORITHM_NEXT_PERMUTATION_HPP 1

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
// 1.  NEXT_PERMUTATION (DEFAULT operator<)
//==============================================================================

/**
 * @brief Rearranges the range into the next permutation in dictionary order by
 *        operator<.
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 * @return true; false when it was the last, and the range is then sorted
 *         ascending.
 */
template<typename BidirIt>
RE_STD_CONSTEXPR_CPP14
bool
next_permutation(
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
        BidirIt ascent = i;
        --i;

        if (*i < *ascent)
        {
            // rightmost element greater than *_i
            BidirIt j = _last;
            while (!(*i < *--j))
            {
                // empty - the scan itself does the work
            }
            re_std::iter_swap(i,
                              j);
            re_std::reverse(ascent,
                            _last);

            return true;
        }

        if (i == _first)
        {
            // wholly descending: rewind to the smallest permutation
            re_std::reverse(_first,
                            _last);

            return false;
        }
    }
}


//==============================================================================
// 2.  NEXT_PERMUTATION (COMPARATOR)
//==============================================================================

/**
 * @brief Rearranges the range into the next permutation in dictionary order by
 *        _comp.
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 * @param[in] _comp   the ordering, a strict weak order.
 * @return true; false when it was the last, and the range is then sorted
 *         ascending.
 */
template<typename BidirIt,
         typename Compare>
RE_STD_CONSTEXPR_CPP14
bool
next_permutation(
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
        BidirIt ascent = i;
        --i;

        if (_comp(*i, *ascent))
        {
            BidirIt j = _last;
            while (!_comp(*i, *--j))
            {
                // empty
            }
            re_std::iter_swap(i,
                              j);
            re_std::reverse(ascent,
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


#endif  // RE_STD_ALGORITHM_NEXT_PERMUTATION_HPP
