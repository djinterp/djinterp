/*******************************************************************************
* djinterp [re_std]                                             variant_size.hpp
*
* variant_size trait header:
*   variant_size<V> yields the number of alternatives in V as a
* compile-time size_t.
*
*     variant_size<variant<int, double, string>>::value == 3
*
*   Cv-qualified specialisations forward to the unqualified primary.
*
* HOW TO USE
* ----------
*   Include this header for re_std::variant_size and re_std::variant_size_v,
* part of re_std's <variant>; it needs C++11 or later.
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
* path:      /inc/re_std/cpp/variant/variant_size.hpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.05.20
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  VARIANT_SIZE — primary template
    -------------------------------
2.  SPECIALISATION FOR VARIANT
    --------------------------
3.  CV-QUALIFIED PASSTHROUGH (LWG-style)
    ------------------------------------
4.  VARIANT_SIZE_V (C++14+)
    -----------------------
*/

#ifndef RE_STD_VARIANT_SIZE_HPP
#define RE_STD_VARIANT_SIZE_HPP 1

// std
#include <cstddef>  // size_t
// re_std
#include "../../config.hpp"                      // RE_STD_* configuration
#include "../type_traits/integral_constant.hpp"  // integral_constant

#if RE_STD_LANG_IS_CPP11_OR_HIGHER


namespace re_std
{

// forward declarations
template<typename... Types>
class variant;  // variant.hpp's (much larger); specializations name it


//==============================================================================
// 1.  VARIANT_SIZE — primary template
//==============================================================================

// primary template: not defined. Specialisations below handle the
// supported cases (variant and its cv-qualified forms). Missing
// specialisations produce a compile error at instantiation —
// matches std.
template<typename V>
struct variant_size;


//==============================================================================
// 2.  SPECIALISATION FOR VARIANT
//==============================================================================

// variant_size<variant<Types...> >
//   trait: the number of alternatives.
template<typename... Types>
struct variant_size<variant<Types...> >
    : re_std::integral_constant<std::size_t, sizeof...(Types)>
{};


//==============================================================================
// 3.  CV-QUALIFIED PASSTHROUGH (LWG-style)
//==============================================================================

// variant_size<V const>
//   trait: a const variant has the size of the unqualified one.
template<typename V>
struct variant_size<V const>
    : re_std::integral_constant<std::size_t, variant_size<V>::value>
{};

// variant_size<V volatile>
//   trait: a volatile variant has the size of the unqualified one.
template<typename V>
struct variant_size<V volatile>
    : re_std::integral_constant<std::size_t, variant_size<V>::value>
{};

// variant_size<V const volatile>
//   trait: a const volatile variant has the size of the unqualified one.
template<typename V>
struct variant_size<V const volatile>
    : re_std::integral_constant<std::size_t, variant_size<V>::value>
{};


//==============================================================================
// 4.  VARIANT_SIZE_V (C++14+)
//==============================================================================

#if RE_STD_LANG_HAS_VARIABLE_TEMPLATES

template<typename V>
RE_STD_CONSTEXPR std::size_t variant_size_v = variant_size<V>::value;

#endif

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_VARIANT_SIZE_HPP
