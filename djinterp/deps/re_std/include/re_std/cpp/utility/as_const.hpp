/*******************************************************************************
* re_std [utility]                                                  as_const.hpp
*
* const-view cast utility:
*   Provides re_std::as_const, which returns a const reference to its
* argument. Useful for triggering const-qualified overloads of member
* functions or for capturing-by-const-ref in a way that's explicit at
* the call site.
*
*   Two overloads:
*     as_const(T&)          -> const T&    (returns the const view)
*     as_const(const T&&)   = delete       (banned: would dangle)
*
*   STANDARD STATUS:
*   Introduced in C++17. re_std back-ports to C++11+ (the implementation
* needs only `= delete` and add_const, both available since C++11).
*
* HOW TO USE
* ----------
*   Include this header for re_std::as_const, part of re_std's <utility>; it
* needs C++11 or later.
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
* requires:  C++11 <--> C++26
* path:      /include/re_std/cpp/utility/as_const.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.02
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_UTILITY_AS_CONST_HPP
#define RE_STD_UTILITY_AS_CONST_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "../type_traits/add_const.hpp"  // add_const


namespace re_std
{

// =============================================================================
// AS_CONST
// =============================================================================

/**
 * @brief Returns _value as a const lvalue.
 *
 * @param[in,out] _value  the object.
 * @return a const reference to _value.
 */
template<typename Type>
RE_STD_CONSTEXPR
typename add_const<Type>::type&
as_const(
    Type& _value
) noexcept
{
    return _value;
}

/**
 * @brief Deleted: as_const on an rvalue would return a reference to a temporary
 *        about to die, as std forbids.
 */
template<typename Type>
void
as_const(
    const Type&&
) = delete;

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_UTILITY_AS_CONST_HPP
