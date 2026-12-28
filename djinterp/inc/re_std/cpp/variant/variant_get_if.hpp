/*******************************************************************************
* djinterp [re_std]                                           variant_get_if.hpp
*
* get_if:
*   A pointer to the alternative of a number, or of a type that is there once,
* where the variant holds it, and null where it holds another.
*
* HOW TO USE
* ----------
*   Include this header for re_std::get_if, part of re_std's <variant>; it needs
* C++11 or later.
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
* path:      /inc/re_std/cpp/variant/variant_get_if.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.20
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_VARIANT_GET_IF_HPP
#define RE_STD_VARIANT_GET_IF_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // size_t
// re_std
#include "../memory/addressof.hpp"   // addressof
#include "./variant.hpp"             // variant
#include "./variant_match.hpp"       // variant_index_of
#include "./variant_visitation.hpp"  // variant_access


namespace re_std
{

/**
 * @brief Gives a pointer to alternative Index, if the variant holds it.
 *
 * @param[in] _variant  a pointer to the variant, or null.
 * @return the pointer, or null.
 */
template<std::size_t Index,
         typename... Types>
RE_STD_CONSTEXPR
typename internal::type_at<Index, Types...>::type*
get_if(
    variant<Types...>* _variant
) RE_STD_NOEXCEPT
{
    static_assert((Index < sizeof...(Types)),
        "re_std::get_if: the variant has no alternative of that number");

    return ( ( (_variant != nullptr) &&
               (_variant->index() == Index) )
             ? re_std::addressof(
                   internal::variant_access::at<Index>(*_variant))
             : nullptr );
}

/**
 * @brief Gives a pointer to the Type, if the variant holds it.
 *
 * @param[in] _variant  a pointer to the variant, or null.
 * @return the pointer, or null.
 */
template<typename    Type,
         typename... Types>
RE_STD_CONSTEXPR
Type*
get_if(
    variant<Types...>* _variant
) RE_STD_NOEXCEPT
{
    static_assert((internal::variant_has_once<Type, Types...>::value),
        "re_std::get_if: a type names an alternative that is there once");

    return re_std::get_if<internal::variant_index_of<Type, Types...>::value>(
        _variant);
}

/**
 * @brief Gives a pointer to alternative Index of a const variant, if the
 *        variant holds it.
 *
 * @param[in] _variant  a pointer to the variant, or null.
 * @return the pointer, or null.
 */
template<std::size_t Index,
         typename... Types>
RE_STD_CONSTEXPR
const typename internal::type_at<Index, Types...>::type*
get_if(
    const variant<Types...>* _variant
) RE_STD_NOEXCEPT
{
    static_assert((Index < sizeof...(Types)),
        "re_std::get_if: the variant has no alternative of that number");

    return ( ( (_variant != nullptr) &&
               (_variant->index() == Index) )
             ? re_std::addressof(
                   internal::variant_access::at<Index>(*_variant))
             : nullptr );
}

/**
 * @brief Gives a pointer to the Type of a const variant, if the variant holds
 *        it.
 *
 * @param[in] _variant  a pointer to the variant, or null.
 * @return the pointer, or null.
 */
template<typename    Type,
         typename... Types>
RE_STD_CONSTEXPR
const Type*
get_if(
    const variant<Types...>* _variant
) RE_STD_NOEXCEPT
{
    static_assert((internal::variant_has_once<Type, Types...>::value),
        "re_std::get_if: a type names an alternative that is there once");

    return re_std::get_if<internal::variant_index_of<Type, Types...>::value>(
        _variant);
}

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_VARIANT_GET_IF_HPP
