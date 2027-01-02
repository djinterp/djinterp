/*******************************************************************************
* re_std [algorithm]                                                     min.hpp
*
* min algorithm header:
*   Two families, each with a comparator overload:
*
*     min(a, b)            -> const T&
*     min(init_list)       -> T        (C++11+ only)
*
*   On a TIE the first of the two comes back, and the first of a list's equal
* smallest values: so for two that compare equal, min and max give the same one,
* where minmax gives both.
*
*   PORTABILITY:
*   - std::min is C++98; the initializer_list forms are C++11, whose language can
*     form the type.
*   - constexpr in std from C++14; re_std matches at C++14.
*   - <windows.h> defines min as a function-like macro unless NOMINMAX is
*     defined, so the name is declared in parentheses. A program that has the
*     macro calls (re_std::min)(a, b).
*
* HOW TO USE
* ----------
*   Include this header for re_std::min, part of re_std's <algorithm>.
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
* path:      /include/re_std/cpp/algorithm/min.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  MIN (TWO ARGUMENTS, DEFAULT operator<)
    --------------------------------------
2.  MIN (TWO ARGUMENTS, COMPARATOR)
    -------------------------------
3.  MIN (INITIALIZER_LIST, DEFAULT operator<)
    -----------------------------------------
4.  MIN (INITIALIZER_LIST, COMPARATOR)
    ----------------------------------
*/

#ifndef RE_STD_ALGORITHM_MIN_HPP
#define RE_STD_ALGORITHM_MIN_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration
// re_std
#include "./min_element.hpp"                         // min_element
#include "../initializer_list/initializer_list.hpp"  // initializer_list


namespace re_std
{


//==============================================================================
// 1.  MIN (TWO ARGUMENTS, DEFAULT operator<)
//==============================================================================

/**
 * @brief Returns the smaller of two values by operator<; on a tie, _a.
 *
 * @note    The result refers to an argument: a temporary's is gone at the end
 *          of the full expression.
 *
 * @param[in] _a  the first value.
 * @param[in] _b  the second value.
 * @return _b when _b compares less than _a, otherwise _a.
 */
template<typename Type>
RE_STD_CONSTEXPR_CPP14
const Type&
(min)(
    const Type& _a,
    const Type& _b
)
{
    return (_b < _a) ? _b : _a;
}


//==============================================================================
// 2.  MIN (TWO ARGUMENTS, COMPARATOR)
//==============================================================================

/**
 * @brief Returns the smaller of two values by _comp; on a tie, _a.
 *
 * @param[in] _a     the first value.
 * @param[in] _b     the second value.
 * @param[in] _comp  the ordering, a strict weak order.
 * @return _b when _b compares less than _a by _comp, otherwise _a.
 */
template<typename Type,
         typename Compare>
RE_STD_CONSTEXPR_CPP14
const Type&
(min)(
    const Type& _a,
    const Type& _b,
    Compare     _comp
)
{
    return _comp(_b, _a) ? _b : _a;
}

#if RE_STD_LANG_IS_CPP11_OR_HIGHER


//==============================================================================
// 3.  MIN (INITIALIZER_LIST, DEFAULT operator<)
//==============================================================================

/**
 * @brief Returns the smallest of a list by value, by operator<: the first of
 *        those that compare equal.
 *
 * @param[in] _list  the values.
 * @pre    The list is not empty.
 * @return the smallest, copied.
 */
template<typename Type>
RE_STD_CONSTEXPR_CPP14
Type
(min)(
    initializer_list<Type> _list
)
{
    return *re_std::min_element(_list.begin(), _list.end());
}


//==============================================================================
// 4.  MIN (INITIALIZER_LIST, COMPARATOR)
//==============================================================================

/**
 * @brief Returns the smallest of a list by value, by _comp.
 *
 * @param[in] _list  the values.
 * @param[in] _comp  the ordering, a strict weak order.
 * @pre    The list is not empty.
 * @return the smallest, copied.
 */
template<typename Type,
         typename Compare>
RE_STD_CONSTEXPR_CPP14
Type
(min)(
    initializer_list<Type> _list,
    Compare                _comp
)
{
    return *re_std::min_element(_list.begin(), _list.end(), _comp);
}

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

}  // re_std


#endif  // RE_STD_ALGORITHM_MIN_HPP
