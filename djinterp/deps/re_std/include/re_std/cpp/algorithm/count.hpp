/*******************************************************************************
* re_std [algorithm]                                                   count.hpp
*
* count algorithm header:
*   Returns the number of elements in [_first, _last) that compare equal
* to _value via operator==. Well-defined and returns 0 for an empty
* range.
*
*   PORTABILITY:
*   - std::count is C++98.
*   - Return type is iterator_traits<It>::difference_type (signed).
*   - constexpr in std from C++20 (P0202); re_std lifts to C++14 (the
*     mutable accumulator requires relaxed constexpr).
*
* HOW TO USE
* ----------
*   Include this header for re_std::count, part of re_std's <algorithm>.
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
* path:      /include/re_std/cpp/algorithm/count.hpp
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
1.  COUNT
    -----
*/

#ifndef RE_STD_ALGORITHM_COUNT_HPP
#define RE_STD_ALGORITHM_COUNT_HPP 1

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
// 1.  COUNT
//==============================================================================

/**
 * @brief Counts the elements equal to _value by operator==.
 *
 * @param[in] _first  the first element.
 * @param[in] _last   one past the last element.
 * @param[in] _value  the value.
 * @return the count.
 */
template<typename InputIt,
         typename Type>
RE_STD_CONSTEXPR_CPP14
typename iterator_traits<InputIt>::difference_type
count(
    InputIt     _first,
    InputIt     _last,
    const Type& _value
)
{
    typename iterator_traits<InputIt>::difference_type result = 0;

    for (; _first != _last; ++_first)
    {
        if (*_first == _value)
        {
            ++result;
        }
    }

    return result;
}

}  // re_std


#endif  // RE_STD_ALGORITHM_COUNT_HPP
