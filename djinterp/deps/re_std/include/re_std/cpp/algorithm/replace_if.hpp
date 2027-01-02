/*******************************************************************************
* re_std [algorithm]                                              replace_if.hpp
*
* replace_if algorithm header:
*   Walks [_first, _last) and replaces every element for which _pred
* returns true with _new_value.
*
*   PORTABILITY:
*   - std::replace_if is C++98.
*   - constexpr in std from C++20 (P0202); re_std lifts to C++14.
*
* HOW TO USE
* ----------
*   Include this header for re_std::replace_if, part of re_std's <algorithm>.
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
* path:      /include/re_std/cpp/algorithm/replace_if.hpp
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
1.  REPLACE_IF
    ----------
*/

#ifndef RE_STD_ALGORITHM_REPLACE_IF_HPP
#define RE_STD_ALGORITHM_REPLACE_IF_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration


//==============================================================================
// 0.  COMPATIBILITY MACROS
//==============================================================================

namespace re_std
{


//==============================================================================
// 1.  REPLACE_IF
//==============================================================================

/**
 * @brief Assigns _new_value to every element for which _pred holds.
 *
 * @param[in] _first      the first element.
 * @param[in] _last       one past the last element.
 * @param[in] _pred       the predicate.
 * @param[in] _new_value  the replacement.
 */
template<typename ForwardIt,
         typename Pred,
         typename Type>
RE_STD_CONSTEXPR_CPP14
void
replace_if(
    ForwardIt   _first,
    ForwardIt   _last,
    Pred        _pred,
    const Type& _new_value
)
{
    for (; _first != _last; ++_first)
    {
        if (_pred(*_first))
        {
            *_first = _new_value;
        }
    }

    return;
}

}  // re_std


#endif  // RE_STD_ALGORITHM_REPLACE_IF_HPP
