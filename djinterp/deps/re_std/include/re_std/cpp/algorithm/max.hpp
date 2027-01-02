/*******************************************************************************
* re_std [algorithm]                                                     max.hpp
*
* max algorithm header:
*   Two families, each with a comparator overload:
*
*     max(a, b)            -> const T&
*     max(init_list)       -> T        (C++11+ only)
*
*   On a TIE the first of the two comes back, and the first of a list's equal
* largest values: so for two that compare equal, min and max give the same one,
* where minmax gives both.
*
*   PORTABILITY:
*   - std::max is C++98; the initializer_list forms are C++11, whose language can
*     form the type.
*   - constexpr in std from C++14; re_std matches at C++14.
*   - <windows.h> defines max as a function-like macro unless NOMINMAX is
*     defined, so the name is declared in parentheses. A program that has the
*     macro calls (re_std::max)(a, b).
*
* HOW TO USE
* ----------
*   Include this header for re_std::max, part of re_std's <algorithm>.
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
* path:      /include/re_std/cpp/algorithm/max.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  MAX (TWO ARGUMENTS, DEFAULT operator<)
    --------------------------------------
2.  MAX (TWO ARGUMENTS, COMPARATOR)
    -------------------------------
3.  MAX (INITIALIZER_LIST, DEFAULT operator<)
    -----------------------------------------
4.  MAX (INITIALIZER_LIST, COMPARATOR)
    ----------------------------------
*/

#ifndef RE_STD_ALGORITHM_MAX_HPP
#define RE_STD_ALGORITHM_MAX_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration
// re_std
#include "./max_element.hpp"                         // max_element
#include "../initializer_list/initializer_list.hpp"  // initializer_list


namespace re_std
{


//==============================================================================
// 1.  MAX (TWO ARGUMENTS, DEFAULT operator<)
//==============================================================================

/**
 * @brief Returns the larger of two values by operator<; on a tie, _a.
 *
 * @note    The result refers to an argument: a temporary's is gone at the end
 *          of the full expression.
 *
 * @param[in] _a  the first value.
 * @param[in] _b  the second value.
 * @return _b when _a compares less than _b, otherwise _a.
 */
template<typename Type>
RE_STD_CONSTEXPR_CPP14
const Type&
(max)(
    const Type& _a,
    const Type& _b
)
{
    return (_a < _b) ? _b : _a;
}


//==============================================================================
// 2.  MAX (TWO ARGUMENTS, COMPARATOR)
//==============================================================================

/**
 * @brief Returns the larger of two values by _comp; on a tie, _a.
 *
 * @param[in] _a     the first value.
 * @param[in] _b     the second value.
 * @param[in] _comp  the ordering, a strict weak order.
 * @return _b when _a compares less than _b by _comp, otherwise _a.
 */
template<typename Type,
         typename Compare>
RE_STD_CONSTEXPR_CPP14
const Type&
(max)(
    const Type& _a,
    const Type& _b,
    Compare     _comp
)
{
    return _comp(_a, _b) ? _b : _a;
}

#if RE_STD_LANG_IS_CPP11_OR_HIGHER


//==============================================================================
// 3.  MAX (INITIALIZER_LIST, DEFAULT operator<)
//==============================================================================

/**
 * @brief Returns the largest of a list by value, by operator<: the first of
 *        those that compare equal.
 *
 * @param[in] _list  the values.
 * @pre    The list is not empty.
 * @return the largest, copied.
 */
template<typename Type>
RE_STD_CONSTEXPR_CPP14
Type
(max)(
    initializer_list<Type> _list
)
{
    return *re_std::max_element(_list.begin(), _list.end());
}


//==============================================================================
// 4.  MAX (INITIALIZER_LIST, COMPARATOR)
//==============================================================================

/**
 * @brief Returns the largest of a list by value, by _comp.
 *
 * @param[in] _list  the values.
 * @param[in] _comp  the ordering, a strict weak order.
 * @pre    The list is not empty.
 * @return the largest, copied.
 */
template<typename Type,
         typename Compare>
RE_STD_CONSTEXPR_CPP14
Type
(max)(
    initializer_list<Type> _list,
    Compare                _comp
)
{
    return *re_std::max_element(_list.begin(), _list.end(), _comp);
}

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

}  // re_std


#endif  // RE_STD_ALGORITHM_MAX_HPP
