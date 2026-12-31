/*******************************************************************************
* re_std [algorithm]                                                    find.hpp
*
* find algorithm header:
*   Linear search for the first element in [_first, _last) equal to
* _value (via operator==). Returns _last on no-match.
*
*   PORTABILITY:
*   - std::find is C++98.
*   - constexpr in std from C++20 (P0202); re_std lifts to C++14.
*
* HOW TO USE
* ----------
*   Include this header for re_std::find, part of re_std's <algorithm>.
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
* path:      /include/re_std/cpp/algorithm/find.hpp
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
1.  FIND
    ----
*/

#ifndef RE_STD_ALGORITHM_FIND_HPP
#define RE_STD_ALGORITHM_FIND_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration


//==============================================================================
// 0.  COMPATIBILITY MACROS
//==============================================================================

namespace re_std
{


//==============================================================================
// 1.  FIND
//==============================================================================

/**
 * @brief Finds the first element equal to _value by operator==.
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 * @param[in] _value  the value.
 * @return the element; _last when there is none.
 */
template<typename InputIt,
         typename Type>
RE_STD_CONSTEXPR_CPP14
InputIt
find(
    InputIt     _first,
    InputIt     _last,
    const Type& _value
)
{
    for (; _first != _last; ++_first)
    {
        if (*_first == _value)
        {
            return _first;
        }
    }

    return _last;
}

}  // re_std


#endif  // RE_STD_ALGORITHM_FIND_HPP
