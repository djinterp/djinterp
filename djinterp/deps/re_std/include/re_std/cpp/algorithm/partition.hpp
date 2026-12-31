/*******************************************************************************
* re_std [algorithm]                                               partition.hpp
*
* partition algorithm header:
*   Rearranges the elements of [_first, _last) so that every element
* for which _pred returns true precedes every element for which it
* returns false. Returns the iterator to the first false-element (the
* partition point). Order within each half is not preserved (see
* stable_partition for that contract).
*
*   ALGORITHM:
*   Hoare-style two-cursor scan, requiring BidirectionalIterator. Walks
* a front cursor forward looking for falses and a back cursor backward
* looking for trues; swaps the pair when both are found and crosses
* when they meet.
*
*   PORTABILITY:
*   - std::partition is C++98 (returned the partition point from the
*     outset).
*   - std::partition requires only ForwardIterator in C++11+ and was
*     ForwardIterator-only-with-Bidirectional-fast-path before that.
*     re_std ships the BidirectionalIterator path on every tier
*     (DEVIATION FROM STD C++11+); the forward-only flavour is rotate-
*     based and adds substantial complexity for a niche use case.
*     Forward-only callers will get a compile error on the back-cursor
*     decrement.
*   - constexpr in std from C++26; re_std lifts to C++14.
*   - C++11+ uses iter_swap (which delegates to swap with ADL); on
*     C++98 the same code path is used since iter_swap exists at C++98.
*
* HOW TO USE
* ----------
*   Include this header for re_std::partition, part of re_std's <algorithm>.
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
* path:      /include/re_std/cpp/algorithm/partition.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
0.  COMPATIBILITY MACROS
    --------------------
1.  PARTITION
    ---------
*/

#ifndef RE_STD_ALGORITHM_PARTITION_HPP
#define RE_STD_ALGORITHM_PARTITION_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration
// re_std
#include "./iter_swap.hpp"  // iter_swap


//==============================================================================
// 0.  COMPATIBILITY MACROS
//==============================================================================

namespace re_std
{


//==============================================================================
// 1.  PARTITION
//==============================================================================

/**
 * @brief Moves the elements for which _pred holds before the others; unstable.
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 * @param[in] _pred   the predicate.
 * @return the first element for which it does not hold; _last when it holds for
 *         all.
 */
template<typename BidirIt,
         typename Pred>
RE_STD_CONSTEXPR_CPP14
BidirIt
partition(
    BidirIt _first,
    BidirIt _last,
    Pred    _pred
)
{
    while (true)
    {
        // advance _first to the first false-element
        while ( (_first != _last) &&
                _pred(*_first) )
        {
            ++_first;
        }
        if (_first == _last)
        {
            return _first;
        }

        // retreat _last to the last true-element (one past it stays as
        // _last for the swap target)
        do
        {
            --_last;
            if (_first == _last)
            {
                return _first;
            }
        }
        while (!_pred(*_last));

        re_std::iter_swap(_first,
                          _last);
        ++_first;
    }
}

}  // re_std


#endif  // RE_STD_ALGORITHM_PARTITION_HPP
