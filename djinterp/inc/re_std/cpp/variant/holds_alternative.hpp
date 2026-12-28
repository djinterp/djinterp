/*******************************************************************************
* djinterp [re_std]                                        holds_alternative.hpp
*
* holds_alternative:
*   Whether a variant holds the alternative of a type, which is there once.
*
* HOW TO USE
* ----------
*   Include this header for re_std::holds_alternative, part of re_std's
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
* path:      /inc/re_std/cpp/variant/holds_alternative.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.20
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_VARIANT_HOLDS_ALTERNATIVE_HPP
#define RE_STD_VARIANT_HOLDS_ALTERNATIVE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./variant.hpp"        // variant
#include "./variant_match.hpp"  // variant_index_of


namespace re_std
{

/**
 * @brief Says whether a variant holds a Type.
 *
 * @param[in] _variant  the variant.
 * @return true if it does.
 */
template<typename    Type,
         typename... Types>
RE_STD_CONSTEXPR
bool
holds_alternative(
    const variant<Types...>& _variant
) RE_STD_NOEXCEPT
{
    static_assert((internal::variant_has_once<Type, Types...>::value),
        "re_std::holds_alternative: a type names an alternative that is there "
        "once");

    return (_variant.index() ==
            internal::variant_index_of<Type, Types...>::value);
}

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_VARIANT_HOLDS_ALTERNATIVE_HPP
