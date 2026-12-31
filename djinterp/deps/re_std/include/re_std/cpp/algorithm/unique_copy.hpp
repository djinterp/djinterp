/*******************************************************************************
* re_std [algorithm]                                             unique_copy.hpp
*
* unique_copy algorithm header:
*   Out-of-place sibling of unique. Copies elements from
* [_first, _last) into the output range starting at _d_first, collapsing
* each run of consecutive duplicates to a single representative.
* Returns the iterator one past the last element written. Two overloads:
*   - default operator==
*   - custom binary predicate
*
*   IMPLEMENTATION NOTE:
*   std::unique_copy dispatches between three forms (based on whether
*   the input or output is a forward iterator) to decide where to
*   remember the "previous" value. re_std takes the simplest correct
*   approach for every case: save the previous value in a local. This
*   imposes the requirement that the value type be copy-constructible
*   and copy-assignable (and for C++11+, optionally move-assignable),
*   which the std contract requires anyway for the "neither side is
*   forward" case.
*
*   PORTABILITY:
*   - std::unique_copy is C++98.
*   - constexpr in std from C++20 (P0202); re_std lifts to C++14.
*   - The local saved-value pattern naturally uses copy semantics; no
*     conditional move dance.
*
* HOW TO USE
* ----------
*   Include this header for re_std::unique_copy, part of re_std's <algorithm>.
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
* path:      /include/re_std/cpp/algorithm/unique_copy.hpp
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
1.  UNIQUE_COPY (DEFAULT ==)
    ------------------------
2.  UNIQUE_COPY (CUSTOM PRED)
    -------------------------
*/

#ifndef RE_STD_ALGORITHM_UNIQUE_COPY_HPP
#define RE_STD_ALGORITHM_UNIQUE_COPY_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration
// re_std
#include "../iterator/iterator_traits.hpp"  // iterator_traits


//==============================================================================
// 0.  COMPATIBILITY MACROS
//==============================================================================

namespace re_std
{


//==============================================================================
// 1.  UNIQUE_COPY (DEFAULT ==)
//==============================================================================

/**
 * @brief Copies the range to _d_first, each run of equal elements as one.
 *
 * @param[in] _first    the first element.
 * @param[in] _last     one past the last element.
 * @param[in] _d_first  the start of the output.
 * @return one past the last element written. _d_first for an empty input.
 */
template<typename InputIt,
         typename OutputIt>
RE_STD_CONSTEXPR_CPP14
OutputIt
unique_copy(
    InputIt  _first,
    InputIt  _last,
    OutputIt _d_first
)
{
    if (_first == _last)
    {
        return _d_first;
    }

    // remember the most recently written value to compare incoming
    // elements against; written-out type is the input value_type
    typedef typename iterator_traits<InputIt>::value_type value_type;

    value_type prev = *_first;
    *_d_first       = prev;
    ++_d_first;
    ++_first;

    for (; _first != _last; ++_first)
    {
        if (!(prev == *_first))
        {
            prev      = *_first;
            *_d_first = prev;
            ++_d_first;
        }
    }

    return _d_first;
}


//==============================================================================
// 2.  UNIQUE_COPY (CUSTOM PRED)
//==============================================================================

/**
 * @brief Copies the range to _d_first, each run of elements _pred finds equal
 *        as one.
 *
 * @param[in] _first    the first element.
 * @param[in] _last     one past the last element.
 * @param[in] _d_first  the start of the output.
 * @param[in] _pred     the equality predicate.
 * @return one past the last element written.
 */
template<typename InputIt,
         typename OutputIt,
         typename BinaryPred>
RE_STD_CONSTEXPR_CPP14
OutputIt
unique_copy(
    InputIt    _first,
    InputIt    _last,
    OutputIt   _d_first,
    BinaryPred _pred
)
{
    if (_first == _last)
    {
        return _d_first;
    }

    typedef typename iterator_traits<InputIt>::value_type value_type;

    value_type prev = *_first;
    *_d_first       = prev;
    ++_d_first;
    ++_first;

    for (; _first != _last; ++_first)
    {
        if (!_pred(prev, *_first))
        {
            prev      = *_first;
            *_d_first = prev;
            ++_d_first;
        }
    }

    return _d_first;
}

}  // re_std


#endif  // RE_STD_ALGORITHM_UNIQUE_COPY_HPP
