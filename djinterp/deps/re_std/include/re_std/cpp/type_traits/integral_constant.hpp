/*******************************************************************************
* re_std [type_traits]                                     integral_constant.hpp
*
* integral_constant trait header:
*   Wraps a compile-time constant of arithmetic type. Base class for all
* boolean traits in re_std. Provides:
*   - static const Type value         - the wrapped constant.
*   - typedef Type     value_type     - the constant's type.
*   - typedef integral_constant<Type, Value> type
*                                      - identity typedef.
*   - operator value_type() const      - implicit conversion to value.
*   - value_type operator()() const    - call operator (C++14+).
*
*   PORTABILITY:
*   - C++98/03: `static const`, out-of-class definition for ODR safety
*     when ::value is ODR-used (e.g. taken by reference).
*   - C++11+:   `static RE_STD_CONSTEXPR`, with implicit conversion and call
*     operator marked RE_STD_CONSTEXPR / RE_STD_NOEXCEPT.
*   - C++17+:   `static RE_STD_CONSTEXPR` is implicitly inline; out-of-class
*     definition becomes redundant but harmless.
*
* HOW TO USE
* ----------
*   Include this header for re_std::integral_constant, part of re_std's
* <type_traits>.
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
* path:      /include/re_std/cpp/type_traits/integral_constant.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.28
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  INTEGRAL_CONSTANT
    -----------------
2.  OUT-OF-CLASS DEFINITION OF ::value
    ----------------------------------
*/

#ifndef RE_STD_TYPE_TRAITS_INTEGRAL_CONSTANT_HPP
#define RE_STD_TYPE_TRAITS_INTEGRAL_CONSTANT_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration


namespace re_std
{


//==============================================================================
// 1.  INTEGRAL_CONSTANT
//==============================================================================

// integral_constant
//   trait: wraps a compile-time constant of arithmetic type Type with
// value Value. Foundation type for all boolean traits.
template<typename Type,
         Type Value>
struct integral_constant
{
    // value_type
    //   type: the constant's type.
    typedef Type                                value_type;

    // type
    //   type: this integral_constant itself.
    typedef integral_constant<Type, Value>     type;

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    static RE_STD_CONSTEXPR Type value = Value;

    /**
     * @brief Converts to the constant's value.
     *
     * @return value.
     */
    RE_STD_CONSTEXPR
    operator value_type() const RE_STD_NOEXCEPT
    {
        return value;
    }

    /**
     * @brief Returns the constant's value (C++14's call form, back-ported).
     *
     * @return value.
     */
    RE_STD_CONSTEXPR
    value_type operator()() const RE_STD_NOEXCEPT
    {
        return value;
    }
#else
    static const Type value;

    /**
     * @brief Converts to the constant's value (C++98/03).
     *
     * @return value.
     */
    operator value_type() const
    {
        return value;
    }
#endif
};


//==============================================================================
// 2.  OUT-OF-CLASS DEFINITION OF ::value
//==============================================================================
// required for ODR-safety on C++98/03 when ::value is taken by reference
// or address. Harmless on C++11+/C++17+ where inline variables make it
// redundant.

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    template<typename Type,
             Type Value>
    RE_STD_CONSTEXPR Type integral_constant<Type, Value>::value;

#else

    template<typename Type,
             Type Value>
    const Type integral_constant<Type, Value>::value = Value;

#endif

}  // re_std


#endif  // RE_STD_TYPE_TRAITS_INTEGRAL_CONSTANT_HPP
