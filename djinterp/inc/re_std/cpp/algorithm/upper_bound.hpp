/*******************************************************************************
* djinterp [re_std]                                              upper_bound.hpp
*
* upper_bound algorithm header:
*   Binary search on a partitioned/sorted range [_first, _last).
* Returns the first iterator at which *iter is strictly greater than
* _value (per _comp or operator<). Equivalently: the rightmost
* insertion point for _value that preserves the partition w.r.t.
* operator<.
*
*   PORTABILITY:
*   - std::upper_bound is C++98.
*   - constexpr in std from C++20 (P0202); re_std lifts to C++14.
*   - O(log N) comparisons; O(log N) overall on random access, O(N)
*     stepping on forward.
*   - Two overloads: default operator< and custom comparator.
*
* HOW TO USE
* ----------
*   Include this header for re_std::upper_bound, part of re_std's <algorithm>.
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
* path:      /inc/re_std/cpp/algorithm/upper_bound.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
0.  COMPATIBILITY MACROS
    --------------------
1.  UPPER_BOUND (DEFAULT operator<)
    -------------------------------
2.  UPPER_BOUND (COMPARATOR)
    ------------------------
*/

#ifndef RE_STD_ALGORITHM_UPPER_BOUND_HPP
#define RE_STD_ALGORITHM_UPPER_BOUND_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration
// re_std
#include "../iterator/iterator_traits.hpp"  // iterator_traits
#include "../iterator/advance.hpp"          // advance
#include "../iterator/distance.hpp"         // distance


//==============================================================================
// 0.  COMPATIBILITY MACROS
//==============================================================================

namespace re_std
{


//==============================================================================
// 1.  UPPER_BOUND (DEFAULT operator<)
//==============================================================================

// upper_bound
//   function: returns the first iterator in [_first, _last) at which
// *iter is strictly greater than _value (per operator<). Returns _last
// if no element is greater.
template<typename ForwardIt,
         typename Type>
RE_STD_CONSTEXPR_CPP14
ForwardIt
upper_bound(
    ForwardIt   _first,
    ForwardIt   _last,
    const Type& _value
)
{
    typedef typename iterator_traits<
        ForwardIt>::difference_type difference_type;

    difference_type len = re_std::distance(_first,
                                           _last);
    while (len > 0)
    {
        difference_type half = len / 2;
        ForwardIt       mid  = _first;
        re_std::advance(mid,
                        half);
        if (_value < *mid)
        {
            len = half;
        }
        else
        {
            _first = mid;
            ++_first;
            len  -= half + 1;
        }
    }

    return _first;
}


//==============================================================================
// 2.  UPPER_BOUND (COMPARATOR)
//==============================================================================

// upper_bound (comparator)
//   function: as above but comparison is via _comp(_value, *iter).
template<typename ForwardIt,
         typename Type,
         typename Compare>
RE_STD_CONSTEXPR_CPP14
ForwardIt
upper_bound(
    ForwardIt   _first,
    ForwardIt   _last,
    const Type& _value,
    Compare     _comp
)
{
    typedef typename iterator_traits<
        ForwardIt>::difference_type difference_type;

    difference_type len = re_std::distance(_first,
                                           _last);
    while (len > 0)
    {
        difference_type half = len / 2;
        ForwardIt       mid  = _first;
        re_std::advance(mid,
                        half);
        if (_comp(_value, *mid))
        {
            len = half;
        }
        else
        {
            _first = mid;
            ++_first;
            len  -= half + 1;
        }
    }

    return _first;
}

}  // re_std


#endif  // RE_STD_ALGORITHM_UPPER_BOUND_HPP
