/*******************************************************************************
* re_std [algorithm]                                                 reverse.hpp
*
* reverse algorithm header:
*   In-place reversal of the elements in [_first, _last). Walks
* inward from both ends and iter_swaps each pair.
*
*   PORTABILITY:
*   - std::reverse is C++98.
*   - constexpr in std from C++20 (P0202); re_std lifts to C++14.
*   - Requires bidirectional iterators.
*
* HOW TO USE
* ----------
*   Include this header for re_std::reverse, part of re_std's <algorithm>.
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
* path:      /include/re_std/cpp/algorithm/reverse.hpp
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
1.  REVERSE
    -------
*/

#ifndef RE_STD_ALGORITHM_REVERSE_HPP
#define RE_STD_ALGORITHM_REVERSE_HPP 1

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
// 1.  REVERSE
//==============================================================================

/**
 * @brief Reverses the range in place, swapping from both ends until they meet.
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 */
template<typename BidirIt>
RE_STD_CONSTEXPR_CPP14
void
reverse(
    BidirIt _first,
    BidirIt _last
)
{
    while (_first != _last)
    {
        --_last;
        if (_first == _last)
        {
            break;
        }

        re_std::iter_swap(_first,
                          _last);
        ++_first;
    }

    return;
}

}  // re_std


#endif  // RE_STD_ALGORITHM_REVERSE_HPP
