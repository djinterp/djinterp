/*******************************************************************************
* re_std [algorithm]                                                 find_if.hpp
*
* find_if algorithm header:
*   Linear search for the first element in [_first, _last) satisfying
* the unary predicate _pred. Returns _last on no-match.
*
*   PORTABILITY:
*   - std::find_if is C++98.
*   - constexpr in std from C++20 (P0202); re_std lifts to C++14.
*
* HOW TO USE
* ----------
*   Include this header for re_std::find_if, part of re_std's <algorithm>.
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
* path:      /include/re_std/cpp/algorithm/find_if.hpp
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
1.  FIND_IF
    -------
*/

#ifndef RE_STD_ALGORITHM_FIND_IF_HPP
#define RE_STD_ALGORITHM_FIND_IF_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration


//==============================================================================
// 0.  COMPATIBILITY MACROS
//==============================================================================

namespace re_std
{


//==============================================================================
// 1.  FIND_IF
//==============================================================================

/**
 * @brief Finds the first element for which _pred holds.
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 * @param[in] _pred   the predicate.
 * @return the element; _last when there is none.
 */
template<typename InputIt,
         typename Pred>
RE_STD_CONSTEXPR_CPP14
InputIt
find_if(
    InputIt _first,
    InputIt _last,
    Pred    _pred
)
{
    for (; _first != _last; ++_first)
    {
        if (_pred(*_first))
        {
            return _first;
        }
    }

    return _last;
}

}  // re_std


#endif  // RE_STD_ALGORITHM_FIND_IF_HPP
