/*******************************************************************************
* re_std [algorithm]                                             swap_ranges.hpp
*
* swap_ranges algorithm header:
*   Exchanges elements in [_first1, _last1) with the parallel range
* starting at _first2. Returns the iterator one past the last swapped
* element in the second range. The ranges must not overlap.
*
*   PORTABILITY:
*   - std::swap_ranges is C++98.
*   - constexpr in std from C++20 (P0202); re_std lifts to C++14.
*
* HOW TO USE
* ----------
*   Include this header for re_std::swap_ranges, part of re_std's <algorithm>.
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
* path:      /include/re_std/cpp/algorithm/swap_ranges.hpp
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
1.  SWAP_RANGES
    -----------
*/

#ifndef RE_STD_ALGORITHM_SWAP_RANGES_HPP
#define RE_STD_ALGORITHM_SWAP_RANGES_HPP 1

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
// 1.  SWAP_RANGES
//==============================================================================

/**
 * @brief Exchanges each element of [_first1, _last1) with its partner from
 *        _first2.
 *
 * @param[in] _first1  the first range's first element.
 * @param[in] _last1   one past its last.
 * @param[in] _first2  the second range's first element.
 * @pre    The second range is long enough and does not overlap the first.
 * @return one past the last element exchanged in the second range.
 */
template<typename ForwardIt1,
         typename ForwardIt2>
RE_STD_CONSTEXPR_CPP14
ForwardIt2
swap_ranges(
    ForwardIt1 _first1,
    ForwardIt1 _last1,
    ForwardIt2 _first2
)
{
    for (; _first1 != _last1; ++_first1, (void)++_first2)
    {
        re_std::iter_swap(_first1,
                          _first2);
    }

    return _first2;
}

}  // re_std


#endif  // RE_STD_ALGORITHM_SWAP_RANGES_HPP
