/*******************************************************************************
* djinterp [re_std]                                            make_optional.hpp
*
* make_optional:
*   An optional of a value, whose type is the value's; and one of the type that
* is named, made in place. make_optional<T&>(x) is, as std's, an optional<T> up
* to C++23, and an optional<T&> that refers to x from C++26 on.
*
* HOW TO USE
* ----------
*   Include this header for re_std::make_optional, part of re_std's <optional>;
* it needs C++11 or later.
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
* path:      /inc/re_std/cpp/optional/make_optional.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.25
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_OPTIONAL_MAKE_OPTIONAL_HPP
#define RE_STD_OPTIONAL_MAKE_OPTIONAL_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <initializer_list>  // initializer_list
// re_std
#include "../type_traits/type_traits.hpp"  // decay, enable_if
#include "../utility/forward.hpp"          // forward
#include "./in_place.hpp"                  // in_place
#include "./optional.hpp"                  // optional


namespace re_std
{

/**
 * @brief Makes an optional of _value, of the value's own type.
 *
 * @note    From C++26 on a call that names a type does not find this one: the
 *          numbers before the type, which are never there, keep it from that.
 *
 * @param[in] _value  the value, forwarded.
 * @return an optional that holds it.
 */
template<
#if RE_STD_LANG_IS_CPP26_OR_HIGHER
         int...,
#endif
         typename Type,
         typename enable_if<
             is_constructible<typename decay<Type>::type, Type>::value,
             int>::type = 0>
RE_STD_CONSTEXPR
optional<typename decay<Type>::type>
make_optional(
    Type&& _value
) noexcept(is_nothrow_constructible<typename decay<Type>::type, Type>::value)
{
    return optional<typename decay<Type>::type>(re_std::forward<Type>(_value));
}

/**
 * @brief Makes an optional<Type> whose value is made in place.
 *
 * @param[in] _args  what it is made of, forwarded.
 * @return the optional.
 */
template<typename    Type,
         typename... Args>
RE_STD_CONSTEXPR
typename enable_if<
    is_constructible<optional<Type>, in_place_t, Args...>::value,
    optional<Type> >::type
make_optional(
    Args&&... _args
) noexcept(is_nothrow_constructible<Type, Args...>::value)
{
    return optional<Type>(in_place,
                          re_std::forward<Args>(_args)...);
}

/**
 * @brief Makes an optional<Type> whose value is made in place of a list and
 *        what follows it.
 *
 * @param[in] _list  the list.
 * @param[in] _args  what follows it, forwarded.
 * @return the optional.
 */
template<typename    Type,
         typename    Item,
         typename... Args>
RE_STD_CONSTEXPR
typename enable_if<
    is_constructible<Type, std::initializer_list<Item>&, Args...>::value,
    optional<Type> >::type
make_optional(
    std::initializer_list<Item> _list,
    Args&&...                   _args
) noexcept(is_nothrow_constructible<Type,
                                    std::initializer_list<Item>&,
                                    Args...>::value)
{
    return optional<Type>(in_place,
                          _list,
                          re_std::forward<Args>(_args)...);
}

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_OPTIONAL_MAKE_OPTIONAL_HPP
