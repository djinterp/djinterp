/*******************************************************************************
* djinterp [re_std]                                              variant_get.hpp
*
* get, for a variant:
*   The alternative of a number, or of a type that is there once; what is asked
* and not there throws bad_variant_access.
*
* HOW TO USE
* ----------
*   Include this header for re_std::get of a variant, part of re_std's
* <variant>; it needs C++11 or later.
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
* path:      /inc/re_std/cpp/variant/variant_get.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.20
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_VARIANT_GET_HPP
#define RE_STD_VARIANT_GET_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // size_t
// re_std
#include "../utility/move.hpp"       // move
#include "./bad_variant_access.hpp"  // throw_bad_variant_access
#include "./variant.hpp"             // variant
#include "./variant_match.hpp"       // variant_index_of
#include "./variant_visitation.hpp"  // variant_access


namespace re_std
{

/**
 * @brief Gives alternative Index; throws bad_variant_access where the
 *        variant holds another.
 *
 * @param[in] _variant  the variant.
 * @return a reference to it.
 */
template<std::size_t Index,
         typename... Types>
RE_STD_CONSTEXPR
typename internal::type_at<Index, Types...>::type&
get(
    variant<Types...>& _variant
)
{
    static_assert((Index < sizeof...(Types)),
        "re_std::get: the variant has no alternative of that number");

    return ( (_variant.index() == Index)
             ? internal::variant_access::at<Index>(_variant)
             : ( internal::throw_bad_variant_access(),
                 internal::variant_access::at<Index>(
                     _variant) ) );
}

/**
 * @brief Gives alternative Index of a variant that is an rvalue; throws
 *        bad_variant_access where the variant holds another.
 *
 * @param[in] _variant  the variant.
 * @return a reference to it.
 */
template<std::size_t Index,
         typename... Types>
RE_STD_CONSTEXPR
typename internal::type_at<Index, Types...>::type&&
get(
    variant<Types...>&& _variant
)
{
    static_assert((Index < sizeof...(Types)),
        "re_std::get: the variant has no alternative of that number");

    return ( (_variant.index() == Index)
             ? internal::variant_access::at<Index>(re_std::move(_variant))
             : ( internal::throw_bad_variant_access(),
                 internal::variant_access::at<Index>(
                     re_std::move(_variant)) ) );
}

/**
 * @brief Gives alternative Index of a const variant; throws bad_variant_access
 *        where the variant holds another.
 *
 * @param[in] _variant  the variant.
 * @return a reference to it.
 */
template<std::size_t Index,
         typename... Types>
RE_STD_CONSTEXPR
const typename internal::type_at<Index, Types...>::type&
get(
    const variant<Types...>& _variant
)
{
    static_assert((Index < sizeof...(Types)),
        "re_std::get: the variant has no alternative of that number");

    return ( (_variant.index() == Index)
             ? internal::variant_access::at<Index>(_variant)
             : ( internal::throw_bad_variant_access(),
                 internal::variant_access::at<Index>(
                     _variant) ) );
}

/**
 * @brief Gives alternative Index of a const variant that is an rvalue; throws
 *        bad_variant_access where the variant holds another.
 *
 * @param[in] _variant  the variant.
 * @return a reference to it.
 */
template<std::size_t Index,
         typename... Types>
RE_STD_CONSTEXPR
const typename internal::type_at<Index, Types...>::type&&
get(
    const variant<Types...>&& _variant
)
{
    static_assert((Index < sizeof...(Types)),
        "re_std::get: the variant has no alternative of that number");

    return ( (_variant.index() == Index)
             ? internal::variant_access::at<Index>(re_std::move(_variant))
             : ( internal::throw_bad_variant_access(),
                 internal::variant_access::at<Index>(
                     re_std::move(_variant)) ) );
}

/**
 * @brief Gives the Type; throws bad_variant_access where the variant
 *        holds another alternative.
 *
 * @param[in] _variant  the variant.
 * @return a reference to it.
 */
template<typename    Type,
         typename... Types>
RE_STD_CONSTEXPR
Type&
get(
    variant<Types...>& _variant
)
{
    static_assert((internal::variant_has_once<Type, Types...>::value),
        "re_std::get: a type names an alternative that is there once");

    return re_std::get<internal::variant_index_of<Type, Types...>::value>(
        _variant);
}

/**
 * @brief Gives the Type of a variant that is an rvalue; throws
 *        bad_variant_access where the variant holds another alternative.
 *
 * @param[in] _variant  the variant.
 * @return a reference to it.
 */
template<typename    Type,
         typename... Types>
RE_STD_CONSTEXPR
Type&&
get(
    variant<Types...>&& _variant
)
{
    static_assert((internal::variant_has_once<Type, Types...>::value),
        "re_std::get: a type names an alternative that is there once");

    return re_std::get<internal::variant_index_of<Type, Types...>::value>(
        re_std::move(_variant));
}

/**
 * @brief Gives the Type of a const variant; throws bad_variant_access where the
 *        variant holds another alternative.
 *
 * @param[in] _variant  the variant.
 * @return a reference to it.
 */
template<typename    Type,
         typename... Types>
RE_STD_CONSTEXPR
const Type&
get(
    const variant<Types...>& _variant
)
{
    static_assert((internal::variant_has_once<Type, Types...>::value),
        "re_std::get: a type names an alternative that is there once");

    return re_std::get<internal::variant_index_of<Type, Types...>::value>(
        _variant);
}

/**
 * @brief Gives the Type of a const variant that is an rvalue; throws
 *        bad_variant_access where the variant holds another alternative.
 *
 * @param[in] _variant  the variant.
 * @return a reference to it.
 */
template<typename    Type,
         typename... Types>
RE_STD_CONSTEXPR
const Type&&
get(
    const variant<Types...>&& _variant
)
{
    static_assert((internal::variant_has_once<Type, Types...>::value),
        "re_std::get: a type names an alternative that is there once");

    return re_std::get<internal::variant_index_of<Type, Types...>::value>(
        re_std::move(_variant));
}

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_VARIANT_GET_HPP
