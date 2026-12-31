/*******************************************************************************
* re_std [optional]                                       optional_three_way.hpp
*
* optional_three_way support header:
*   operator<=> for optional<T>, in all three overload families.
*
*   THE DISENGAGED ORDERING IS THE SAME RULE THE SIX RELATIONAL OPERATORS USE,
* stated once in one place: a disengaged optional is EQUAL to nullopt and LESS
* than every engaged optional and every bare value. Expressing it as
* `x.has_value() <=> y.has_value()` when engagement differs is not a
* shortcut - false < true is exactly the required ordering, and routing it
* through bool's own <=> keeps the two definitions from drifting apart.
*
*   THE nullopt OVERLOAD RETURNS strong_ordering UNCONDITIONALLY, even when T
* has no ordering at all. That is correct and deliberate: comparing against
* nullopt only ever inspects engagement, never a value, so T's comparison
* category is irrelevant. optional<T>{} <=> nullopt is well-formed for a T that
* is not three-way comparable.
*
*   STD IS C++20; re_std IS C++20 - hard ceiling, operator<=> is a core
* language feature.
*
* HOW TO USE
* ----------
*   Include this header for every facility of re_std's <optional> at once: it
* includes each header of its folder, optional/.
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
* requires:  C++20 <--> C++26
* path:      /include/re_std/cpp/optional/optional_three_way.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_OPTIONAL_THREE_WAY_HPP
#define RE_STD_OPTIONAL_THREE_WAY_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

#include "../type_traits/type_traits.hpp"  // type_traits
#include "../compare/compare"              // compare
#include "./optional.hpp"                  // optional
#include "./nullopt.hpp"                   // nullopt_t


namespace re_std
{

/**
 * @brief Orders two optionals (C++20): a disengaged one below any engaged one.
 *
 * @param[in] _a  the left optional.
 * @param[in] _b  the right optional.
 * @return *_a <=> *_b when both are engaged, else _a.has_value() <=>
 *         _b.has_value().
 */
template<typename Type,
         typename Other>
RE_STD_CONSTEXPR
typename compare_three_way_result<Type, Other>::type
operator<=>(
    const optional<Type>&  _a,
    const optional<Other>& _b
)
{
    return (_a.has_value() && _b.has_value())
               ? (*_a <=> *_b)
               : static_cast<
                     typename compare_three_way_result<Type, Other>::type>(
                         _a.has_value() <=> _b.has_value());
}

/**
 * @brief Orders an optional against nullopt (C++20); Type need not be
 *        comparable.
 *
 * @param[in] _a  the optional.
 * @return std::strong_ordering from _a.has_value() <=> false.
 */
template<typename Type>
RE_STD_CONSTEXPR
strong_ordering
operator<=>(
    const optional<Type>& _a,
    nullopt_t
) RE_STD_NOEXCEPT
{
    return _a.has_value() <=> false;
}

/**
 * @brief Orders an optional against a value (C++20): a disengaged one below
 *        every value.
 *
 * @param[in] _a  the optional.
 * @param[in] _b  the value.
 * @return *_a <=> _b when engaged, else less.
 */
template<typename Type,
         typename Other>
RE_STD_CONSTEXPR
typename compare_three_way_result<Type, Other>::type
operator<=>(
    const optional<Type>& _a,
    const Other&          _b
)
{
    return _a.has_value()
               ? (*_a <=> _b)
               : static_cast<
                     typename compare_three_way_result<Type, Other>::type>(
                         strong_ordering::less);
}

}

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER


#endif  // RE_STD_OPTIONAL_THREE_WAY_HPP
