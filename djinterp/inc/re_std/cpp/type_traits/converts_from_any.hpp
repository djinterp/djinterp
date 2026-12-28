/*******************************************************************************
* djinterp [re_std]                                        converts_from_any.hpp
*
* converts_from_any:
*   Whether a type is made of a whole, in any of the four ways that one can be
* given: std's converts-from-any-cvref. A holder of such a type that is made of
* another holder takes that one for a value, and does not look inside.
*
* HOW TO USE
* ----------
*   Internal to re_std: include re_std's <optional> or <expected> instead.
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
* path:      /inc/re_std/cpp/type_traits/converts_from_any.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_TYPE_TRAITS_CONVERTS_FROM_ANY_HPP
#define RE_STD_TYPE_TRAITS_CONVERTS_FROM_ANY_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./disjunction.hpp"       // disjunction
#include "./is_constructible.hpp"  // is_constructible
#include "./is_convertible.hpp"    // is_convertible


namespace re_std
{

namespace internal
{

    // converts_from_any
    //   trait: whether a Type is made of a Whole, const or not, moved or not,
    // or one converts to it.
    template<typename Type,
             typename Whole>
    struct converts_from_any
        : disjunction<
              is_constructible<Type, Whole&>,
              is_convertible<Whole&, Type>,
              is_constructible<Type, Whole>,
              is_convertible<Whole, Type>,
              is_constructible<Type, const Whole&>,
              is_convertible<const Whole&, Type>,
              is_constructible<Type, const Whole>,
              is_convertible<const Whole, Type> >
    {};

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_TYPE_TRAITS_CONVERTS_FROM_ANY_HPP
