/*******************************************************************************
* djinterp [re_std]                                     incrementable_traits.hpp
*
* incrementable_traits:
*   The type that says how far one value of a type is from another: a pointer's
* is ptrdiff_t; a class may name its difference_type; and where it names none,
* the signed form of what a - b gives. A program may specialize the trait for a
* type of its own.
*
*   iter_difference_t.hpp is what an iterator's is.
*
* HOW TO USE
* ----------
*   Include this header for re_std::incrementable_traits, part of re_std's
* <iterator>; it needs C++11 or later.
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
* path:      /inc/re_std/cpp/iterator/incrementable_traits.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_ITERATOR_INCREMENTABLE_TRAITS_HPP
#define RE_STD_ITERATOR_INCREMENTABLE_TRAITS_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>   // ptrdiff_t
#include <iterator>  // incrementable_traits, for what a program told std
// re_std
#include "../type_traits/type_traits.hpp"  // enable_if, is_integral,
                                           // is_object, make_signed, void_t
#include "../utility/declval.hpp"  // declval


namespace re_std
{

namespace internal
{

    // difference_told_std
    //   trait: the difference type of a type that neither names one nor can be
    // subtracted: what a program told std's trait of it, if there is that.
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    template<typename Type>
    struct difference_told_std
        : std::incrementable_traits<Type>
    {};
#else
    template<typename Type>
    struct difference_told_std
    {};
#endif

    // difference_subtracted
    //   trait: that of a type which names none.
    template<typename Type,
             typename = void>
    struct difference_subtracted
        : difference_told_std<Type>
    {};

    // difference_subtracted<Type, enable_if<...>>
    //   trait: and whose values can be subtracted, for an integer.
    template<typename Type>
    struct difference_subtracted<
        Type,
        typename enable_if<
            is_integral<decltype(re_std::declval<const Type&>() -
                                 re_std::declval<const Type&>())>::value>::type>
    {
        // difference_type
        //   type: that integer's signed form.
        typedef typename make_signed<
            decltype(re_std::declval<Type>() -
                     re_std::declval<Type>())>::type difference_type;
    };

    // difference_named
    //   trait: that of any type.
    template<typename Type,
             typename = void>
    struct difference_named
        : difference_subtracted<Type>
    {};

    // difference_named<Type, void_t<...>>
    //   trait: that of a type which names it.
    template<typename Type>
    struct difference_named<Type, void_t<typename Type::difference_type> >
    {
        // difference_type
        //   type: Type::difference_type.
        typedef typename Type::difference_type difference_type;
    };

    // difference_of_pointer
    //   trait: that of a pointer to Type: none, of a function or of void.
    template<typename Type,
             bool     IsObject = is_object<Type>::value>
    struct difference_of_pointer
    {};

    // difference_of_pointer<Type, true>
    //   trait: that of a pointer to an object.
    template<typename Type>
    struct difference_of_pointer<Type, true>
    {
        // difference_type
        //   type: ptrdiff_t.
        typedef std::ptrdiff_t difference_type;
    };

}  // internal

// incrementable_traits
//   trait: the difference_type of a type, if it has one.
template<typename Type>
struct incrementable_traits
    : internal::difference_named<Type>
{};

// incrementable_traits<Type*>
//   trait: a pointer's.
template<typename Type>
struct incrementable_traits<Type*>
    : internal::difference_of_pointer<Type>
{};

// incrementable_traits<const Type>
//   trait: Type's.
template<typename Type>
struct incrementable_traits<const Type>
    : incrementable_traits<Type>
{};

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ITERATOR_INCREMENTABLE_TRAITS_HPP
