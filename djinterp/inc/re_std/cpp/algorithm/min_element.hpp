/*******************************************************************************
* djinterp [re_std]                                              min_element.hpp
*
* min_element algorithm header:
*   Returns an iterator to the smallest element in [_first, _last),
* or _last if the range is empty.
*
*   PORTABILITY:
*   - std::min_element is C++98.
*   - constexpr in std from C++17 (P0202); re_std lifts to C++14.
*   - Two overloads: default operator< and custom comparator.
*   - The update test is STRICTLY less, so on a tie the FIRST
*     occurrence is retained, as the standard requires.
*
* HOW TO USE
* ----------
*   Include this header for re_std::min_element, part of re_std's <algorithm>.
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
* path:      /inc/re_std/cpp/algorithm/min_element.hpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.08.24
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
0.  COMPATIBILITY MACROS
    --------------------
1.  MIN_ELEMENT (DEFAULT operator<)
    -------------------------------
2.  MIN_ELEMENT (COMPARATOR)
    ------------------------
*/

#ifndef RE_STD_ALGORITHM_MIN_ELEMENT_HPP
#define RE_STD_ALGORITHM_MIN_ELEMENT_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration


//==============================================================================
// 0.  COMPATIBILITY MACROS
//==============================================================================

namespace re_std
{


//==============================================================================
// 1.  MIN_ELEMENT (DEFAULT operator<)
//==============================================================================

// min_element
//   function: iterator to the first smallest element, or _last when the
// range is empty.
template<typename ForwardIt>
RE_STD_CONSTEXPR_CPP14
ForwardIt
min_element(
    ForwardIt _first,
    ForwardIt _last
)
{
    if (_first == _last)
    {
        return _last;
    }

    ForwardIt smallest = _first;
    ++_first;

    for (; _first != _last; ++_first)
    {
        // strictly-less: ties leave _smallest alone, so the first
        // occurrence wins.
        if (*_first < *smallest)
        {
            smallest = _first;
        }
    }

    return smallest;
}


//==============================================================================
// 2.  MIN_ELEMENT (COMPARATOR)
//==============================================================================

// min_element (comparator)
//   function: as above but ordering is decided by _comp.
template<typename ForwardIt,
         typename Compare>
RE_STD_CONSTEXPR_CPP14
ForwardIt
min_element(
    ForwardIt _first,
    ForwardIt _last,
    Compare   _comp
)
{
    if (_first == _last)
    {
        return _last;
    }

    ForwardIt smallest = _first;
    ++_first;

    for (; _first != _last; ++_first)
    {
        if (_comp(*_first, *smallest))
        {
            smallest = _first;
        }
    }

    return smallest;
}

}  // re_std


#endif  // RE_STD_ALGORITHM_MIN_ELEMENT_HPP
