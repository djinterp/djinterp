/*******************************************************************************
* re_std [optional]                                            make_optional.hpp
*
* make_optional factory header:
*   optional<T> factories.
*
*   Three overloads: deduce from a value, construct in place from an argument
* pack, and construct in place from an initializer_list plus a pack.  The
* in-place forms exist because `optional<T>(args...)` cannot express them - a
* constructor call with several arguments is ambiguous with the converting
* constructor - which is why std spells them with the in_place tag.
*
*   The deducing overload strips cv and reference (decay), so
* make_optional(x) always yields optional of a value type, never
* optional<const T&>.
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
* path:      /include/re_std/cpp/optional/make_optional.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_OPTIONAL_MAKE_OPTIONAL_HPP
#define RE_STD_OPTIONAL_MAKE_OPTIONAL_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "../type_traits/type_traits.hpp"  // decay
#include "./optional.hpp"                  // optional


namespace re_std
{

/**
 * @brief Makes an engaged optional holding a decayed copy of _value.
 *
 * @param[in] _value  the value, forwarded.
 * @return an optional<decay_t<Type>> holding _value.
 */
template<typename Type>
RE_STD_CONSTEXPR
optional<typename decay<Type>::type>
make_optional(
    Type&& _value
)
{
    return optional<typename decay<Type>::type>(static_cast<Type&&>(_value));
}

/**
 * @brief Makes an engaged optional whose value is built in place from _args.
 *
 * @param[in] _args  the constructor's arguments, forwarded.
 * @return an optional<Type> holding Type(_args...).
 */
template<typename Type,
         typename... Args>
RE_STD_CONSTEXPR
optional<Type>
make_optional(
    Args&&... _args
)
{
    return optional<Type>(in_place,
                          static_cast<Args&&>(_args)...);
}

}

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_OPTIONAL_MAKE_OPTIONAL_HPP
