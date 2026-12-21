/*******************************************************************************
* djinterp [re_std]                                              lower_bound.hpp
*
* lower_bound algorithm header:
*   Binary search on a partitioned/sorted range [_first, _last).
* Returns the first iterator at which *iter is NOT less than _value (per
* _comp or operator<). Equivalently: the leftmost insertion point for
* _value that preserves the partition w.r.t. operator<.
*
*   PORTABILITY:
*   - std::lower_bound is C++98.
*   - constexpr in std from C++20 (P0202); re_std lifts to C++14 (the
*     mutable len/half locals need relaxed constexpr).
*   - Works on forward iterators in O(log N) comparisons but O(N)
*     stepping; on random access it is O(log N) overall.
*   - Two overloads: default operator< and custom comparator.
*
* HOW TO USE
* ----------
*   Include this header for re_std::lower_bound, part of re_std's <algorithm>.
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
* path:      /inc/re_std/cpp/algorithm/lower_bound.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
0.  COMPATIBILITY MACROS
    --------------------
1.  LOWER_BOUND (DEFAULT operator<)
    -------------------------------
2.  LOWER_BOUND (COMPARATOR)
    ------------------------
*/

#ifndef RE_STD_ALGORITHM_LOWER_BOUND_HPP
#define RE_STD_ALGORITHM_LOWER_BOUND_HPP 1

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
// 1.  LOWER_BOUND (DEFAULT operator<)
//==============================================================================

// lower_bound
//   function: returns the first iterator in [_first, _last) at which
// *iter is NOT less than _value (per operator<). Returns _last if
// _value compares greater than every element.
template<typename ForwardIt,
         typename Type>
RE_STD_CONSTEXPR_CPP14
ForwardIt
lower_bound(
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
        if (*mid < _value)
        {
            _first = mid;
            ++_first;
            len  -= half + 1;
        }
        else
        {
            len = half;
        }
    }

    return _first;
}


//==============================================================================
// 2.  LOWER_BOUND (COMPARATOR)
//==============================================================================

// lower_bound (comparator)
//   function: as above but element-vs-value comparison is via _comp.
// The range must be partitioned with respect to _comp(*iter, _value).
template<typename ForwardIt,
         typename Type,
         typename Compare>
RE_STD_CONSTEXPR_CPP14
ForwardIt
lower_bound(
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
        if (_comp(*mid, _value))
        {
            _first = mid;
            ++_first;
            len  -= half + 1;
        }
        else
        {
            len = half;
        }
    }

    return _first;
}

}  // re_std


#endif  // RE_STD_ALGORITHM_LOWER_BOUND_HPP
