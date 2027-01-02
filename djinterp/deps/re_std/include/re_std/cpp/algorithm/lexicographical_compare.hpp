/*******************************************************************************
* re_std [algorithm]                                 lexicographical_compare.hpp
*
* lexicographical_compare algorithm header:
*   Dictionary-order strict-less over two ranges: true iff
* [_first1, _last1) compares less than [_first2, _last2).
*
*   The first position at which the ranges differ decides the result.
* If one range is a proper prefix of the other, the SHORTER compares
* less. Two equal ranges compare false, as strict-less requires.
*
*   PORTABILITY:
*   - std::lexicographical_compare is C++98.
*   - constexpr in std from C++20 (P0202); re_std lifts to C++14.
*   - Two overloads: default operator< and custom comparator.
*   - Input iterators suffice: each range is traversed once.
*
* HOW TO USE
* ----------
*   Include this header for re_std::lexicographical_compare, part of re_std's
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
* path:      /include/re_std/cpp/algorithm/lexicographical_compare.hpp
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
1.  LEXICOGRAPHICAL_COMPARE (DEFAULT operator<)
    -------------------------------------------
2.  LEXICOGRAPHICAL_COMPARE (COMPARATOR)
    ------------------------------------
*/

#ifndef RE_STD_ALGORITHM_LEXICOGRAPHICAL_COMPARE_HPP
#define RE_STD_ALGORITHM_LEXICOGRAPHICAL_COMPARE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration


//==============================================================================
// 0.  COMPATIBILITY MACROS
//==============================================================================

namespace re_std
{


//==============================================================================
// 1.  LEXICOGRAPHICAL_COMPARE (DEFAULT operator<)
//==============================================================================

/**
 * @brief Tests whether [_first1, _last1) comes before [_first2, _last2) in
 *        dictionary order, by operator<.
 *
 * @param[in] _first1  the first range's first element.
 * @param[in] _last1   one past its last.
 * @param[in] _first2  the second range's first element.
 * @param[in] _last2   one past its last.
 * @return true when it does.
 */
template<typename InputIt1,
         typename InputIt2>
RE_STD_CONSTEXPR_CPP14
bool
lexicographical_compare(
    InputIt1 _first1,
    InputIt1 _last1,
    InputIt2 _first2,
    InputIt2 _last2
)
{
    for (;
         (_first1 != _last1) && (_first2 != _last2);
         ++_first1, (void)++_first2)
    {
        if (*_first1 < *_first2)
        {
            return true;
        }

        if (*_first2 < *_first1)
        {
            return false;
        }
    }

    // common prefix exhausted: range 1 is less exactly when it ran out
    // first and range 2 did not.
    return (_first1 == _last1) && (_first2 != _last2);
}


//==============================================================================
// 2.  LEXICOGRAPHICAL_COMPARE (COMPARATOR)
//==============================================================================

/**
 * @brief Tests whether [_first1, _last1) comes before [_first2, _last2) in
 *        dictionary order, by _comp.
 *
 * @param[in] _first1  the first range's first element.
 * @param[in] _last1   one past its last.
 * @param[in] _first2  the second range's first element.
 * @param[in] _last2   one past its last.
 * @param[in] _comp    the ordering, a strict weak order.
 * @return true when it does.
 */
template<typename InputIt1,
         typename InputIt2,
         typename Compare>
RE_STD_CONSTEXPR_CPP14
bool
lexicographical_compare(
    InputIt1 _first1,
    InputIt1 _last1,
    InputIt2 _first2,
    InputIt2 _last2,
    Compare  _comp
)
{
    for (;
         (_first1 != _last1) && (_first2 != _last2);
         ++_first1, (void)++_first2)
    {
        if (_comp(*_first1, *_first2))
        {
            return true;
        }

        if (_comp(*_first2, *_first1))
        {
            return false;
        }
    }

    return (_first1 == _last1) && (_first2 != _last2);
}

}  // re_std


#endif  // RE_STD_ALGORITHM_LEXICOGRAPHICAL_COMPARE_HPP
