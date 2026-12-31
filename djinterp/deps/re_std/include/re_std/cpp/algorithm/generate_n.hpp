/*******************************************************************************
* re_std [algorithm]                                              generate_n.hpp
*
* generate_n algorithm header:
*   Assigns the result of successive _g() calls to the first _n
* elements of the range starting at _first. Returns the iterator one
* past the last element written. Non-positive _n is a no-op.
*
*   PORTABILITY:
*   - std::generate_n is C++98 but did not return an iterator until
*     C++11; re_std ships the C++11 signature on every tier.
*   - constexpr in std from C++20 (P0202); re_std lifts to C++14.
*
* HOW TO USE
* ----------
*   Include this header for re_std::generate_n, part of re_std's <algorithm>.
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
* path:      /include/re_std/cpp/algorithm/generate_n.hpp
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
1.  GENERATE_N
    ----------
*/

#ifndef RE_STD_ALGORITHM_GENERATE_N_HPP
#define RE_STD_ALGORITHM_GENERATE_N_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration


//==============================================================================
// 0.  COMPATIBILITY MACROS
//==============================================================================

namespace re_std
{


//==============================================================================
// 1.  GENERATE_N
//==============================================================================

/**
 * @brief Assigns _g() to _n elements from _first, in order.
 *
 * @param[in] _first  the first element.
 * @param[in] _n      how many; zero or negative assigns none.
 * @param[in] _g      the generator.
 * @return one past the last element assigned; _first when none is.
 */
template<typename OutputIt,
         typename Size,
         typename Gen>
RE_STD_CONSTEXPR_CPP14
OutputIt
generate_n(
    OutputIt _first,
    Size     _n,
    Gen      _g
)
{
    for (; _n > 0; --_n, (void)++_first)
    {
        *_first = _g();
    }

    return _first;
}

}  // re_std


#endif  // RE_STD_ALGORITHM_GENERATE_N_HPP
