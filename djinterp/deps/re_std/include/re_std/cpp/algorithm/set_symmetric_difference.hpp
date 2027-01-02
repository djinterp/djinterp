/*******************************************************************************
* re_std [algorithm]                                set_symmetric_difference.hpp
*
* set_symmetric_difference algorithm header:
*   Multiset symmetric difference (range1 XOR range2). For each value,
* the output contains |n1 - n2| copies, drawn from whichever range has
* the surplus. Returns one past the last element written.
*
*   PORTABILITY:
*   - std::set_symmetric_difference is C++98.
*   - constexpr in std from C++20 (P0202); re_std lifts to C++14.
*   - Two overloads: default operator< and custom comparator.
*
* HOW TO USE
* ----------
*   Include this header for re_std::set_symmetric_difference, part of re_std's
* <algorithm>.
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
* path:      /include/re_std/cpp/algorithm/set_symmetric_difference.hpp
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
1.  SET_SYMMETRIC_DIFFERENCE (DEFAULT operator<)
    --------------------------------------------
2.  SET_SYMMETRIC_DIFFERENCE (COMPARATOR)
    -------------------------------------
*/

#ifndef RE_STD_ALGORITHM_SET_SYMMETRIC_DIFFERENCE_HPP
#define RE_STD_ALGORITHM_SET_SYMMETRIC_DIFFERENCE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration


//==============================================================================
// 0.  COMPATIBILITY MACROS
//==============================================================================

namespace re_std
{


//==============================================================================
// 1.  SET_SYMMETRIC_DIFFERENCE (DEFAULT operator<)
//==============================================================================

/**
 * @brief Writes the elements in exactly one of the ranges, as multisets, by
 *        operator<.
 *
 * @param[in] _first1   the first range's first element.
 * @param[in] _last1    one past its last.
 * @param[in] _first2   the second range's first element.
 * @param[in] _last2    one past its last.
 * @param[in] _d_first  the start of the output.
 * @pre    Both ranges are sorted by the same ordering.
 * @return one past the last element written.
 */
template<typename InputIt1,
         typename InputIt2,
         typename OutputIt>
RE_STD_CONSTEXPR_CPP14
OutputIt
set_symmetric_difference(
    InputIt1 _first1,
    InputIt1 _last1,
    InputIt2 _first2,
    InputIt2 _last2,
    OutputIt _d_first
)
{
    while ( (_first1 != _last1) &&
            (_first2 != _last2) )
    {
        if (*_first1 < *_first2)
        {
            *_d_first = *_first1;
            ++_first1;
            ++_d_first;
        }
        else if (*_first2 < *_first1)
        {
            *_d_first = *_first2;
            ++_first2;
            ++_d_first;
        }
        else
        {
            ++_first1;
            ++_first2;
        }
    }

    // drain whichever side still has elements
    while (_first1 != _last1)
    {
        *_d_first = *_first1;
        ++_first1;
        ++_d_first;
    }
    while (_first2 != _last2)
    {
        *_d_first = *_first2;
        ++_first2;
        ++_d_first;
    }

    return _d_first;
}


//==============================================================================
// 2.  SET_SYMMETRIC_DIFFERENCE (COMPARATOR)
//==============================================================================

/**
 * @brief Writes the elements in exactly one of the ranges, as multisets, by
 *        _comp.
 *
 * @param[in] _first1   the first range's first element.
 * @param[in] _last1    one past its last.
 * @param[in] _first2   the second range's first element.
 * @param[in] _last2    one past its last.
 * @param[in] _d_first  the start of the output.
 * @param[in] _comp     the ordering, a strict weak order.
 * @pre    Both ranges are sorted by the same ordering.
 * @return one past the last element written.
 */
template<typename InputIt1,
         typename InputIt2,
         typename OutputIt,
         typename Compare>
RE_STD_CONSTEXPR_CPP14
OutputIt
set_symmetric_difference(
    InputIt1 _first1,
    InputIt1 _last1,
    InputIt2 _first2,
    InputIt2 _last2,
    OutputIt _d_first,
    Compare  _comp
)
{
    while ( (_first1 != _last1) &&
            (_first2 != _last2) )
    {
        if (_comp(*_first1, *_first2))
        {
            *_d_first = *_first1;
            ++_first1;
            ++_d_first;
        }
        else if (_comp(*_first2, *_first1))
        {
            *_d_first = *_first2;
            ++_first2;
            ++_d_first;
        }
        else
        {
            ++_first1;
            ++_first2;
        }
    }

    while (_first1 != _last1)
    {
        *_d_first = *_first1;
        ++_first1;
        ++_d_first;
    }
    while (_first2 != _last2)
    {
        *_d_first = *_first2;
        ++_first2;
        ++_d_first;
    }

    return _d_first;
}

}  // re_std


#endif  // RE_STD_ALGORITHM_SET_SYMMETRIC_DIFFERENCE_HPP
