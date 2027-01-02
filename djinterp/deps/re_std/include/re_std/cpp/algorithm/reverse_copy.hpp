/*******************************************************************************
* re_std [algorithm]                                            reverse_copy.hpp
*
* reverse_copy algorithm header:
*   Out-of-place sibling of reverse. Copies elements from
* [_first, _last) into the range starting at _d_first in reverse
* order. Returns the iterator one past the last element written.
*
*   PORTABILITY:
*   - std::reverse_copy is C++98.
*   - constexpr in std from C++20 (P0202); re_std lifts to C++14.
*   - Requires bidirectional input iterators.
*
* HOW TO USE
* ----------
*   Include this header for re_std::reverse_copy, part of re_std's <algorithm>.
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
* path:      /include/re_std/cpp/algorithm/reverse_copy.hpp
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
1.  REVERSE_COPY
    ------------
*/

#ifndef RE_STD_ALGORITHM_REVERSE_COPY_HPP
#define RE_STD_ALGORITHM_REVERSE_COPY_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration


//==============================================================================
// 0.  COMPATIBILITY MACROS
//==============================================================================

namespace re_std
{


//==============================================================================
// 1.  REVERSE_COPY
//==============================================================================

/**
 * @brief Copies the range to _d_first in reverse order.
 *
 * @param[in] _first    the first element.
 * @param[in] _last     one past the last element.
 * @param[in] _d_first  the start of the output.
 * @pre    The output does not overlap the input.
 * @return one past the last element written.
 */
template<typename BidirIt,
         typename OutputIt>
RE_STD_CONSTEXPR_CPP14
OutputIt
reverse_copy(
    BidirIt  _first,
    BidirIt  _last,
    OutputIt _d_first
)
{
    while (_first != _last)
    {
        --_last;
        *_d_first = *_last;
        ++_d_first;
    }

    return _d_first;
}

}  // re_std


#endif  // RE_STD_ALGORITHM_REVERSE_COPY_HPP
