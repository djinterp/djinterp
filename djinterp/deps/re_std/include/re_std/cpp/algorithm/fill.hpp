/*******************************************************************************
* re_std [algorithm]                                                    fill.hpp
*
* fill algorithm header:
*   Assigns _value to every element in [_first, _last).
*
*   PORTABILITY:
*   - std::fill is C++98.
*   - constexpr in std from C++20 (P0202); re_std lifts to C++14.
*
* HOW TO USE
* ----------
*   Include this header for re_std::fill, part of re_std's <algorithm>.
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
* path:      /include/re_std/cpp/algorithm/fill.hpp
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
1.  FILL
    ----
*/

#ifndef RE_STD_ALGORITHM_FILL_HPP
#define RE_STD_ALGORITHM_FILL_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration


//==============================================================================
// 0.  COMPATIBILITY MACROS
//==============================================================================

namespace re_std
{


//==============================================================================
// 1.  FILL
//==============================================================================

/**
 * @brief Assigns _value to every element.
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 * @param[in] _value  the value.
 */
template<typename ForwardIt,
         typename Type>
RE_STD_CONSTEXPR_CPP14
void
fill(
    ForwardIt   _first,
    ForwardIt   _last,
    const Type& _value
)
{
    for (; _first != _last; ++_first)
    {
        *_first = _value;
    }

    return;
}

}  // re_std


#endif  // RE_STD_ALGORITHM_FILL_HPP
