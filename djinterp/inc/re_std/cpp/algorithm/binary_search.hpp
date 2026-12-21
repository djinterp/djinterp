/*******************************************************************************
* djinterp [re_std]                                            binary_search.hpp
*
* binary_search algorithm header:
*   Returns true if _value occurs in the sorted/partitioned range
* [_first, _last) per operator< (or _comp). Built on lower_bound; the
* second comparison checks that the located position holds a value
* equivalent to _value (not just one not-less-than).
*
*   PORTABILITY:
*   - std::binary_search is C++98.
*   - constexpr in std from C++20 (P0202); re_std lifts to C++14.
*   - Two overloads: default operator< and custom comparator.
*
* HOW TO USE
* ----------
*   Include this header for re_std::binary_search, part of re_std's <algorithm>.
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
* path:      /inc/re_std/cpp/algorithm/binary_search.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
0.  COMPATIBILITY MACROS
    --------------------
1.  BINARY_SEARCH (DEFAULT operator<)
    ---------------------------------
2.  BINARY_SEARCH (COMPARATOR)
    --------------------------
*/

#ifndef RE_STD_ALGORITHM_BINARY_SEARCH_HPP
#define RE_STD_ALGORITHM_BINARY_SEARCH_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration
// re_std
#include "./lower_bound.hpp"  // lower_bound


//==============================================================================
// 0.  COMPATIBILITY MACROS
//==============================================================================

namespace re_std
{


//==============================================================================
// 1.  BINARY_SEARCH (DEFAULT operator<)
//==============================================================================

// binary_search
//   function: returns true if some element of [_first, _last) is
// equivalent to _value per operator< (i.e., neither x < _value nor
// _value < x).
template<typename ForwardIt,
         typename Type>
RE_STD_CONSTEXPR_CPP14
bool
binary_search(
    ForwardIt   _first,
    ForwardIt   _last,
    const Type& _value
)
{
    _first = re_std::lower_bound(_first,
                                 _last,
                                 _value);

    return (_first != _last) && !(_value < *_first);
}


//==============================================================================
// 2.  BINARY_SEARCH (COMPARATOR)
//==============================================================================

// binary_search (comparator)
//   function: as above but comparison is via _comp.
template<typename ForwardIt,
         typename Type,
         typename Compare>
RE_STD_CONSTEXPR_CPP14
bool
binary_search(
    ForwardIt   _first,
    ForwardIt   _last,
    const Type& _value,
    Compare     _comp
)
{
    _first = re_std::lower_bound(_first,
                                 _last,
                                 _value,
                                 _comp);

    return (_first != _last) && !_comp(_value,
                                       *_first);
}

}  // re_std


#endif  // RE_STD_ALGORITHM_BINARY_SEARCH_HPP
