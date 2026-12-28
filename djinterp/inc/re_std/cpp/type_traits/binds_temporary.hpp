/*******************************************************************************
* djinterp [re_std]                                          binds_temporary.hpp
*
* Whether a reference would be left behind by what it is bound to:
*   A reference that is made of a value of another type may be bound to an
* object made for that alone, which is gone at the end of the expression. A
* class that keeps the reference has to refuse such a value. The compiler
* answers, by the builtin of reference_constructs_from_temporary or, with an
* older Clang, by the one that came before it. Without either the types answer,
* and refuse a little more: a const reference made of a class that converts to
* one, which cannot be told from a class that converts to a value.
*
* HOW TO USE
* ----------
*   Internal to re_std: a program asks
* re_std::reference_constructs_from_temporary.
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
* path:      /inc/re_std/cpp/type_traits/binds_temporary.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_TYPE_TRAITS_BINDS_TEMPORARY_HPP
#define RE_STD_TYPE_TRAITS_BINDS_TEMPORARY_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./integral_constant.hpp"                    // integral_constant
#include "./is_constructible.hpp"                     // is_constructible
#include "./is_convertible.hpp"                       // is_convertible
#include "./is_reference.hpp"                         // is_reference
#include "./reference_constructs_from_temporary.hpp"  // the first builtin
#include "./remove_reference.hpp"                     // remove_reference


// RE_STD_HAS_REFERENCE_BINDS_TO_TEMPORARY
//   constant: 1 if Clang's __reference_binds_to_temporary is available.
#ifndef RE_STD_HAS_REFERENCE_BINDS_TO_TEMPORARY
    #if defined(__has_builtin)
        #if __has_builtin(__reference_binds_to_temporary)
            #define RE_STD_HAS_REFERENCE_BINDS_TO_TEMPORARY 1
        #endif
    #endif
    #ifndef RE_STD_HAS_REFERENCE_BINDS_TO_TEMPORARY
        #define RE_STD_HAS_REFERENCE_BINDS_TO_TEMPORARY 0
    #endif
#endif

namespace re_std
{

namespace internal
{

#if RE_STD_HAS_REFERENCE_CONSTRUCTS_FROM_TEMPORARY

    // binds_temporary
    //   trait: whether a Reference made of a From is bound to a temporary; the
    // compiler answers.
    template<typename Reference,
             typename From>
    struct binds_temporary
        : integral_constant<bool,
              __reference_constructs_from_temporary(Reference, From)>
    {};

#elif RE_STD_HAS_REFERENCE_BINDS_TO_TEMPORARY

    // binds_temporary
    //   trait: whether a Reference made of a From is bound to a temporary;
    // Clang answers.
    template<typename Reference,
             typename From>
    struct binds_temporary
        : integral_constant<bool,
              __reference_binds_to_temporary(Reference, From)>
    {};

#else

    // binds_temporary
    //   trait: whether a Reference made of a From is bound to a temporary; here
    // the one that can be is a reference to const.
    template<typename Reference,
             typename From>
    struct binds_temporary
        : integral_constant<bool, false>
    {};

    // binds_temporary<const Type&, From>
    //   trait: not where a reference to what is not const could be made of it,
    // nor where it is a reference to a Type or to what derives from one.
    template<typename Type,
             typename From>
    struct binds_temporary<const Type&, From>
        : integral_constant<bool,
              ( (is_constructible<const Type&, From>::value)  &&
                (!is_constructible<Type&, From>::value)       &&
                ( (!is_reference<From>::value) ||
                  (!is_convertible<typename remove_reference<From>::type*,
                                   const Type*>::value) ) )>
    {};

#endif

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_TYPE_TRAITS_BINDS_TEMPORARY_HPP
