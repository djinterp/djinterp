/*******************************************************************************
* djinterp [re_std]                                      variant_alternative.hpp
*
* variant_alternative trait header:
*   variant_alternative<I, V>::type yields the I-th alternative
* type of variant V.
*
*     variant_alternative<1, variant<int, double, string>>::type == double
*
*   Out-of-range I produces a compile error (no specialisation matches).
*
* HOW TO USE
* ----------
*   Include this header for re_std::variant_alternative and
* re_std::variant_alternative_t, part of re_std's <variant>; it needs C++11 or
* later.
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
* path:      /inc/re_std/cpp/variant/variant_alternative.hpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.05.20
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  VARIANT_ALTERNATIVE — primary
    -----------------------------
2.  VARIANT<Types...> SPECIALISATION — recursive walk
    -------------------------------------------------
3.  CV-QUALIFIED PASSTHROUGH (LWG-style)
    ------------------------------------
4.  VARIANT_ALTERNATIVE_T (C++14+)
    ------------------------------
*/

#ifndef RE_STD_VARIANT_ALTERNATIVE_HPP
#define RE_STD_VARIANT_ALTERNATIVE_HPP 1

// std
#include <cstddef>  // size_t
// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER


namespace re_std
{

// forward declarations
template<typename... Types>
class variant;  // variant.hpp's; specializations name it


//==============================================================================
// 1.  VARIANT_ALTERNATIVE — primary
//==============================================================================

template<std::size_t I,
         typename V>
struct variant_alternative;


//==============================================================================
// 2.  VARIANT<Types...> SPECIALISATION — recursive walk
//==============================================================================

namespace internal
{

    // type_at
    //   trait: the I-th type of a pack: peel off the head and decrement I.
    template<std::size_t I,
             typename Head,
             typename... Tail>
    struct type_at
    {
        // type
        //   type: the (I - 1)-th type of Tail....
        typedef typename type_at<I - 1, Tail...>::type type;
    };

    // type_at<0, Head, Tail...>
    //   trait: type 0 is Head.
    template<typename Head,
             typename... Tail>
    struct type_at<0, Head, Tail...>
    {
        // type
        //   type: Head.
        typedef Head type;
    };

}  // internal

// variant_alternative<I, variant<Types...> >
//   trait: alternative I of a variant.
template<std::size_t I,
         typename... Types>
struct variant_alternative<I, variant<Types...> >
{
    static_assert(I < sizeof...(Types),
                  "re_std::variant_alternative: index out of bounds");

    // type
    //   type: the I-th of Types....
    typedef typename internal::type_at<I, Types...>::type type;
};


//==============================================================================
// 3.  CV-QUALIFIED PASSTHROUGH (LWG-style)
//==============================================================================

// variant_alternative<I, V const>
//   trait: an alternative of a const variant is const.
template<std::size_t I,
         typename V>
struct variant_alternative<I, V const>
{
    // type
    //   type: the alternative's type, made const.
    typedef typename variant_alternative<I, V>::type const type;
};

// variant_alternative<I, V volatile>
//   trait: an alternative of a volatile variant is volatile.
template<std::size_t I,
         typename V>
struct variant_alternative<I, V volatile>
{
    // type
    //   type: the alternative's type, made volatile.
    typedef typename variant_alternative<I, V>::type volatile type;
};

// variant_alternative<I, V const volatile>
//   trait: an alternative of a const volatile variant is const volatile.
template<std::size_t I,
         typename V>
struct variant_alternative<I, V const volatile>
{
    // type
    //   type: the alternative's type, made const volatile.
    typedef typename variant_alternative<I, V>::type const volatile type;
};


//==============================================================================
// 4.  VARIANT_ALTERNATIVE_T (C++14+)
//==============================================================================

#if RE_STD_LANG_HAS_ALIAS_TEMPLATES

template<std::size_t I,
         typename V>
using variant_alternative_t = typename variant_alternative<I, V>::type;

#endif

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_VARIANT_ALTERNATIVE_HPP
