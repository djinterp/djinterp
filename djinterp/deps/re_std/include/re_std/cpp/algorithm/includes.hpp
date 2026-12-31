/*******************************************************************************
* re_std [algorithm]                                                includes.hpp
*
* includes algorithm header:
*   Returns true if every element of the sorted range [_first2, _last2)
* appears as a SUBSEQUENCE of the sorted range [_first1, _last1), with
* multiset semantics — each element of the second range must be
* matched by a distinct element of the first. Both ranges must be
* sorted under operator< (or _comp).
*
*   PORTABILITY:
*   - std::includes is C++98.
*   - constexpr in std from C++20 (P0202); re_std lifts to C++14.
*   - Two overloads: default operator< and custom comparator.
*
* HOW TO USE
* ----------
*   Include this header for re_std::includes, part of re_std's <algorithm>.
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
* path:      /include/re_std/cpp/algorithm/includes.hpp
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
1.  INCLUDES (DEFAULT operator<)
    ----------------------------
2.  INCLUDES (COMPARATOR)
    ---------------------
*/

#ifndef RE_STD_ALGORITHM_INCLUDES_HPP
#define RE_STD_ALGORITHM_INCLUDES_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration


//==============================================================================
// 0.  COMPATIBILITY MACROS
//==============================================================================

namespace re_std
{


//==============================================================================
// 1.  INCLUDES (DEFAULT operator<)
//==============================================================================

/**
 * @brief Tests whether [_first2, _last2) is a sub-multiset of [_first1,
 *        _last1), by operator<.
 *
 * @param[in] _first1  the first range's first element.
 * @param[in] _last1   one past its last.
 * @param[in] _first2  the second range's first element.
 * @param[in] _last2   one past its last.
 * @pre    Both ranges are sorted by the same ordering.
 * @return true when it is.
 */
template<typename InputIt1,
         typename InputIt2>
RE_STD_CONSTEXPR_CPP14
bool
includes(
    InputIt1 _first1,
    InputIt1 _last1,
    InputIt2 _first2,
    InputIt2 _last2
)
{
    while (_first2 != _last2)
    {
        if (_first1 == _last1)
        {
            // range1 exhausted with elements remaining in range2
            return false;
        }

        if (*_first2 < *_first1)
        {
            // range2 has an element smaller than anything left in range1
            return false;
        }

        if (!(*_first1 < *_first2))
        {
            // equivalent: consume one from each
            ++_first2;
        }

        ++_first1;
    }

    return true;
}


//==============================================================================
// 2.  INCLUDES (COMPARATOR)
//==============================================================================

/**
 * @brief Tests whether [_first2, _last2) is a sub-multiset of [_first1,
 *        _last1), by _comp.
 *
 * @param[in] _first1  the first range's first element.
 * @param[in] _last1   one past its last.
 * @param[in] _first2  the second range's first element.
 * @param[in] _last2   one past its last.
 * @param[in] _comp    the ordering, a strict weak order.
 * @pre    Both ranges are sorted by the same ordering.
 * @return true when it is.
 */
template<typename InputIt1,
         typename InputIt2,
         typename Compare>
RE_STD_CONSTEXPR_CPP14
bool
includes(
    InputIt1 _first1,
    InputIt1 _last1,
    InputIt2 _first2,
    InputIt2 _last2,
    Compare  _comp
)
{
    while (_first2 != _last2)
    {
        if (_first1 == _last1)
        {
            return false;
        }

        if (_comp(*_first2, *_first1))
        {
            return false;
        }

        if (!_comp(*_first1, *_first2))
        {
            ++_first2;
        }

        ++_first1;
    }

    return true;
}

}  // re_std


#endif  // RE_STD_ALGORITHM_INCLUDES_HPP
