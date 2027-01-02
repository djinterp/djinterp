/*******************************************************************************
* re_std [algorithm]                                                  any_of.hpp
*
* any_of algorithm header:
*   Returns true if the unary predicate _pred holds for at least one
* element in the range [_first, _last). False for an empty range. Short-
* circuits on the first true.
*
*   PORTABILITY:
*   - std::any_of is C++11; re_std back-ports to C++98 (no language blocker).
*   - constexpr in std from C++20 (P0202); re_std lifts to C++14.
*
* HOW TO USE
* ----------
*   Include this header for re_std::any_of, part of re_std's <algorithm>.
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
* path:      /include/re_std/cpp/algorithm/any_of.hpp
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
1.  ANY_OF
    ------
*/

#ifndef RE_STD_ALGORITHM_ANY_OF_HPP
#define RE_STD_ALGORITHM_ANY_OF_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration


//==============================================================================
// 0.  COMPATIBILITY MACROS
//==============================================================================

namespace re_std
{


//==============================================================================
// 1.  ANY_OF
//==============================================================================

/**
 * @brief Tests whether _pred holds for at least one element.
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 * @param[in] _pred   the predicate.
 * @return true when it does; false for an empty range.
 */
template<typename InputIt,
         typename Pred>
RE_STD_CONSTEXPR_CPP14
bool
any_of(
    InputIt _first,
    InputIt _last,
    Pred    _pred
)
{
    for (; _first != _last; ++_first)
    {
        if (_pred(*_first))
        {
            return true;
        }
    }

    return false;
}

}  // re_std


#endif  // RE_STD_ALGORITHM_ANY_OF_HPP
