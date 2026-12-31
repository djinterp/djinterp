/*******************************************************************************
* re_std [algorithm]                                             max_element.hpp
*
* max_element algorithm header:
*   Returns an iterator to the largest element in [_first, _last),
* or _last if the range is empty.
*
*   PORTABILITY:
*   - std::max_element is C++98.
*   - constexpr in std from C++17 (P0202); re_std lifts to C++14.
*   - Two overloads: default operator< and custom comparator.
*   - The test is `*_largest < *_first`, i.e. the incumbent on the
*     LEFT, so an equal element does not displace it and the FIRST
*     occurrence of the maximum is returned.
*
* HOW TO USE
* ----------
*   Include this header for re_std::max_element, part of re_std's <algorithm>.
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
* path:      /include/re_std/cpp/algorithm/max_element.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): TBA                                             created: 2026.08.24
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
0.  COMPATIBILITY MACROS
    --------------------
1.  MAX_ELEMENT (DEFAULT operator<)
    -------------------------------
2.  MAX_ELEMENT (COMPARATOR)
    ------------------------
*/

#ifndef RE_STD_ALGORITHM_MAX_ELEMENT_HPP
#define RE_STD_ALGORITHM_MAX_ELEMENT_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration


//==============================================================================
// 0.  COMPATIBILITY MACROS
//==============================================================================

namespace re_std
{


//==============================================================================
// 1.  MAX_ELEMENT (DEFAULT operator<)
//==============================================================================

/**
 * @brief Finds the first largest element by operator<.
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 * @return it; _last for an empty range.
 */
template<typename ForwardIt>
RE_STD_CONSTEXPR_CPP14
ForwardIt
max_element(
    ForwardIt _first,
    ForwardIt _last
)
{
    if (_first == _last)
    {
        return _last;
    }

    ForwardIt largest = _first;
    ++_first;

    for (; _first != _last; ++_first)
    {
        // incumbent on the left: only a STRICTLY greater candidate
        // displaces it, so the first occurrence wins.
        if (*largest < *_first)
        {
            largest = _first;
        }
    }

    return largest;
}


//==============================================================================
// 2.  MAX_ELEMENT (COMPARATOR)
//==============================================================================

/**
 * @brief Finds the first largest element by _comp.
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 * @param[in] _comp   the ordering, a strict weak order.
 * @return it; _last for an empty range.
 */
template<typename ForwardIt,
         typename Compare>
RE_STD_CONSTEXPR_CPP14
ForwardIt
max_element(
    ForwardIt _first,
    ForwardIt _last,
    Compare   _comp
)
{
    if (_first == _last)
    {
        return _last;
    }

    ForwardIt largest = _first;
    ++_first;

    for (; _first != _last; ++_first)
    {
        if (_comp(*largest, *_first))
        {
            largest = _first;
        }
    }

    return largest;
}

}  // re_std


#endif  // RE_STD_ALGORITHM_MAX_ELEMENT_HPP
