/*******************************************************************************
* re_std [algorithm]                                                generate.hpp
*
* generate algorithm header:
*   Assigns the result of successive _g() calls to every element of
* [_first, _last). _g is invoked _last - _first times in sequence; it
* may carry state across calls.
*
*   PORTABILITY:
*   - std::generate is C++98.
*   - constexpr in std from C++20 (P0202); re_std lifts to C++14.
*
* HOW TO USE
* ----------
*   Include this header for re_std::generate, part of re_std's <algorithm>.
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
* path:      /include/re_std/cpp/algorithm/generate.hpp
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
1.  GENERATE
    --------
*/

#ifndef RE_STD_ALGORITHM_GENERATE_HPP
#define RE_STD_ALGORITHM_GENERATE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration


//==============================================================================
// 0.  COMPATIBILITY MACROS
//==============================================================================

namespace re_std
{


//==============================================================================
// 1.  GENERATE
//==============================================================================

/**
 * @brief Assigns _g() to every element, in order.
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 * @param[in] _g      the generator.
 */
template<typename ForwardIt,
         typename Gen>
RE_STD_CONSTEXPR_CPP14
void
generate(
    ForwardIt _first,
    ForwardIt _last,
    Gen       _g
)
{
    for (; _first != _last; ++_first)
    {
        *_first = _g();
    }

    return;
}

}  // re_std


#endif  // RE_STD_ALGORITHM_GENERATE_HPP
