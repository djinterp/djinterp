/*******************************************************************************
* re_std [optional]                                   optional_greater_equal.hpp
*
* optional_greater_equal support header:
*   operator>= for optional<T>, in all three overload families.
*
*   Three overload families, as std specifies: optional vs optional, optional vs
* nullopt_t, and optional vs a bare value.  All three are needed - comparing an
* optional against a plain value is the common case, and without that family it
* would go through an implicit conversion to optional and allocate a temporary.
*
*   THE DISENGAGED ORDERING IS NOT ARBITRARY.
* A disengaged optional compares LESS than any engaged one, and two disengaged
* optionals compare equal.  That makes the ordering a total order consistent
* with nullopt being a value below all others, which is what lets optional<T> be
* used as a map key or sorted without surprises.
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
* requires:  C++11 <--> C++26
* path:      /include/re_std/cpp/optional/optional_greater_equal.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_OPTIONAL_GREATER_EQUAL_HPP
#define RE_STD_OPTIONAL_GREATER_EQUAL_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "../type_traits/type_traits.hpp"  // type_traits
#include "./optional.hpp"                  // optional
#include "./nullopt.hpp"                   // nullopt_t


namespace re_std
{

/**
 * @brief Tests whether the left operand is greater than or equal to the right,
 *        for two optionals: a disengaged optional is less than any engaged one.
 *
 * @param[in] _a  the left operand.
 * @param[in] _b  the right operand.
 * @return true when _b is disengaged; else false when _a is, else *_a >= *_b.
 */
template<typename Type>
RE_STD_CONSTEXPR
bool
operator>=(
    const optional<Type>& _a,
    const optional<Type>& _b
)
{
    return (_a.has_value() != _b.has_value())
               ? (_a.has_value())
               : (_a.has_value() ? (*_a >= *_b) : (true));
}

/**
 * @brief Tests whether the left operand is greater than or equal to the right,
 *        for an optional and nullopt: a disengaged optional equals nullopt and
 *        is less than anything else.
 *
 * @return true: anything is at least nullopt.
 */
template<typename Type>
RE_STD_CONSTEXPR
bool
operator>=(
    const optional<Type>&,
    nullopt_t
) RE_STD_NOEXCEPT
{
    return true;
}

/**
 * @brief Tests whether the left operand is greater than or equal to the right,
 *        for nullopt and an optional: a disengaged optional equals nullopt and
 *        is less than anything else.
 *
 * @param[in] _b  the right operand.
 * @return !_b: true when _b is disengaged.
 */
template<typename Type>
RE_STD_CONSTEXPR
bool
operator>=(
    nullopt_t,
    const optional<Type>& _b
) RE_STD_NOEXCEPT
{
    return !_b.has_value();
}

/**
 * @brief Tests whether the left operand is greater than or equal to the right,
 *        for an optional and a value: a disengaged optional is below every
 *        value.
 *
 * @param[in] _a  the left operand.
 * @param[in] _b  the right operand.
 * @return _a ? *_a >= _b : false.
 */
template<typename Type,
         typename Other>
RE_STD_CONSTEXPR
bool
operator>=(
    const optional<Type>& _a,
    const Other&          _b
)
{
    return _a.has_value() ? (*_a >= _b) : (false);
}

/**
 * @brief Tests whether the left operand is greater than or equal to the right,
 *        for a value and an optional: a disengaged optional is below every
 *        value.
 *
 * @param[in] _a  the left operand.
 * @param[in] _b  the right operand.
 * @return _b ? _a >= *_b : true.
 */
template<typename Type,
         typename Other>
RE_STD_CONSTEXPR
bool
operator>=(
    const Other&          _a,
    const optional<Type>& _b
)
{
    return _b.has_value() ? (_a >= *_b) : (true);
}

}  // re_std
#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_OPTIONAL_GREATER_EQUAL_HPP
