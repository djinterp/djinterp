/*******************************************************************************
* djinterp [utility]                                         metadata_traits.hpp
*
* Traits that ask whether a type carries metadata, and of what type.
*   A type is classified by the three names it may expose: `metadata`,
* `metadata_type` and `metadata_container_type`. No inheritance, tag or fixed
* metadata class hierarchy is involved. The old metadata.hpp, with its
* metadata_value, metadata_entry and metadata_collection, is superseded on
* purpose: djinterp has no metadata type any more, only the questions of
* whether a type carries metadata, what type it has, and what holds it.
*
*   Three shapes per name. For each name X, three member shapes are detected:
* a data member (`t.X` is well formed), a member function (`t.X()` is well
* formed), and a nested type alias (`typename T::X` names a type). A class
* cannot use one name for two members, so the shapes never overlap, and
* detecting the name is an OR over disjoint cases.
*
*   The traits. For each name, one trait per shape and one for any shape:
* has_metadata_data_member, has_metadata_method, has_metadata_nested_type and
* has_metadata; the same four for metadata_type and for
* metadata_container_type. Each has a _v companion from C++17.
*
*   The extractors. metadata_t<T>, metadata_type_t<T> and
* metadata_container_type_t<T> give the type behind each name, looked for as
* a nested type alias first, then a data member, then a member function, and
* cleaned of cv and reference qualifiers by clean_t. A type that shows none of
* the shapes makes the alias ill-formed.
*
*   C++11 or later; the _v companions from C++17.
*
* HOW TO USE
* ----------
*     struct DPoint
*     {
*         using metadata_type = int;
*     };
*
*     has_metadata_type<DPoint>::value;   // true
*     metadata_type_t<DPoint> tag = 0;    // an int
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/util/metadata/metadata_traits.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.23
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DETECTING METADATA
    ------------------
2.  DETECTING METADATA_TYPE
    -----------------------
3.  DETECTING METADATA_CONTAINER_TYPE
    ---------------------------------
4.  EXTRACTING THE TYPES
    --------------------
    1.  The dispatchers (internal)
    2.  The aliases
*/

#ifndef DJINTERP_UTIL_METADATA_TRAITS_HPP
#define DJINTERP_UTIL_METADATA_TRAITS_HPP 1

// the floor, for now: below C++11 this file is empty rather than an error.
// Every level compiles first; a port down waits until something needs it.
// djinterp
#include "../../../env/env.h"  // D_ENV_LANG_IS_CPP11_OR_HIGHER
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <type_traits>  // std::integral_constant
#include <utility>      // std::declval
// djinterp
#include "../../djinterp.hpp"           // framework root
#include "../../meta/trait_detect.hpp"  // the trait-making macros


NS_DJINTERP


//==============================================================================
// 1.  DETECTING METADATA
//==============================================================================
//   the `metadata` name, in each of the three shapes a class member takes.
// has_metadata is true when any shape is well formed for the type asked
// about.

// has_metadata_data_member
//   trait: detects a non-static data member named `metadata` accessible on a
// const-qualified instance.
D_TYPE_TRAIT_TRUE(has_metadata_data_member,
                  decltype(std::declval<const Type&>().metadata))

// has_metadata_method
//   trait: detects a member function `metadata()`, taking no arguments,
// callable on a const-qualified instance.
D_TYPE_TRAIT_TRUE(has_metadata_method,
                  decltype(std::declval<const Type&>().metadata()))

// has_metadata_nested_type
//   trait: detects a nested type alias named `metadata`.
D_TYPE_TRAIT_HAS_TYPE(has_metadata_nested_type,
                      metadata)

// has_metadata
//   trait: true when `Type` exposes `metadata` as a data member, a member
// function taking no arguments, or a nested type alias.
template<typename Type>
struct has_metadata : std::integral_constant<
                          bool,
                          ( (has_metadata_data_member<Type>::value)  ||
                            (has_metadata_method<Type>::value)       ||
                            (has_metadata_nested_type<Type>::value) )>
{};

#if D_ENV_CPP_FEATURE_LANG_INLINE_VARIABLES
    // has_metadata_v
    //   value: has_metadata's value, as a variable template.
    template<typename Type>
    D_CONSTEXPR_INLINE_VAR bool has_metadata_v = has_metadata<Type>::value;
#endif  // D_ENV_CPP_FEATURE_LANG_INLINE_VARIABLES


//==============================================================================
// 2.  DETECTING METADATA_TYPE
//==============================================================================
//   section 1's traits, for the `metadata_type` name. It is usually a nested
// type alias, but the data member and member function shapes are detected
// too.

// has_metadata_type_data_member
//   trait: detects a non-static data member named `metadata_type`
// accessible on a const-qualified instance.
D_TYPE_TRAIT_TRUE(has_metadata_type_data_member,
                  decltype(std::declval<const Type&>().metadata_type))

// has_metadata_type_method
//   trait: detects a member function `metadata_type()`, taking no arguments,
// callable on a const-qualified instance.
D_TYPE_TRAIT_TRUE(has_metadata_type_method,
                  decltype(std::declval<const Type&>().metadata_type()))

// has_metadata_type_nested_type
//   trait: detects a nested type alias named `metadata_type`.
D_TYPE_TRAIT_HAS_TYPE(has_metadata_type_nested_type,
                      metadata_type)

// has_metadata_type
//   trait: true when `Type` exposes `metadata_type` as a data member, a
// member function taking no arguments, or a nested type alias.
template<typename Type>
struct has_metadata_type
    : std::integral_constant<
          bool,
          ( (has_metadata_type_data_member<Type>::value)  ||
            (has_metadata_type_method<Type>::value)       ||
            (has_metadata_type_nested_type<Type>::value) )>
{};

#if D_ENV_CPP_FEATURE_LANG_INLINE_VARIABLES
    // has_metadata_type_v
    //   value: has_metadata_type's value, as a variable template.
    template<typename Type>
    D_CONSTEXPR_INLINE_VAR bool has_metadata_type_v =
        has_metadata_type<Type>::value;
#endif  // D_ENV_CPP_FEATURE_LANG_INLINE_VARIABLES


//==============================================================================
// 3.  DETECTING METADATA_CONTAINER_TYPE
//==============================================================================
//   section 1's traits, for the `metadata_container_type` name.

// has_metadata_container_type_data_member
//   trait: detects a non-static data member named `metadata_container_type`
// accessible on a const-qualified instance.
D_TYPE_TRAIT_TRUE(
    has_metadata_container_type_data_member,
    decltype(std::declval<const Type&>().metadata_container_type))

// has_metadata_container_type_method
//   trait: detects a member function `metadata_container_type()`, taking no
// arguments, callable on a const-qualified instance.
D_TYPE_TRAIT_TRUE(
    has_metadata_container_type_method,
    decltype(std::declval<const Type&>().metadata_container_type()))

// has_metadata_container_type_nested_type
//   trait: detects a nested type alias named `metadata_container_type`.
D_TYPE_TRAIT_HAS_TYPE(has_metadata_container_type_nested_type,
                      metadata_container_type)

// has_metadata_container_type
//   trait: true when `Type` exposes `metadata_container_type` as a data
// member, a member function taking no arguments, or a nested type alias.
template<typename Type>
struct has_metadata_container_type
    : std::integral_constant<
          bool,
          ( (has_metadata_container_type_data_member<Type>::value)  ||
            (has_metadata_container_type_method<Type>::value)       ||
            (has_metadata_container_type_nested_type<Type>::value) )>
{};

#if D_ENV_CPP_FEATURE_LANG_INLINE_VARIABLES
    // has_metadata_container_type_v
    //   value: has_metadata_container_type's value, as a variable template.
    template<typename Type>
    D_CONSTEXPR_INLINE_VAR bool has_metadata_container_type_v =
        has_metadata_container_type<Type>::value;
#endif  // D_ENV_CPP_FEATURE_LANG_INLINE_VARIABLES


//==============================================================================
// 4.  EXTRACTING THE TYPES
//==============================================================================
//   for each name, a _t alias gives the type behind whichever shape the type
// asked about exposes: a nested type alias first, then a data member, then a
// member function's return. The result is cleaned of cv and reference
// qualifiers by clean_t. A type with no shape fails substitution.

// 4.1    The dispatchers (internal)
//------------------------------------------------------------------------------
NS_INTERNAL

    // metadata_extractor_helper
    //   trait: chooses among the three shapes for metadata_t. The primary
    // template is the case where no shape is detected, and has no type.
    template<typename Type,
             bool     HasNested,
             bool     HasMember,
             bool     HasMethod>
    struct metadata_extractor_helper
    {};

    // metadata_extractor_helper<Type, true, ...>
    //   trait: `typename Type::metadata`, when it is a nested type alias.
    template<typename Type,
             bool     HasMember,
             bool     HasMethod>
    struct metadata_extractor_helper<Type, true, HasMember, HasMethod>
    {
        using type = typename clean_t<Type>::metadata;
    };

    // metadata_extractor_helper<Type, false, true, ...>
    //   trait: the cleaned type of `Type::metadata`, when it is only a data
    // member.
    template<typename Type,
             bool     HasMethod>
    struct metadata_extractor_helper<Type, false, true, HasMethod>
    {
        using type =
            clean_t<decltype(std::declval<const Type&>().metadata)>;
    };

    // metadata_extractor_helper<Type, false, false, true>
    //   trait: the cleaned return type of `Type::metadata()`, when it is only
    // a member function.
    template<typename Type>
    struct metadata_extractor_helper<Type, false, false, true>
    {
        using type =
            clean_t<decltype(std::declval<const Type&>().metadata())>;
    };

    // metadata_type_extractor_helper
    //   trait: chooses among the three shapes for metadata_type_t. The
    // primary template is the case where no shape is detected.
    template<typename Type,
             bool     HasNested,
             bool     HasMember,
             bool     HasMethod>
    struct metadata_type_extractor_helper
    {};

    // metadata_type_extractor_helper<Type, true, ...>
    //   trait: `typename Type::metadata_type`, when it is a nested type
    // alias.
    template<typename Type,
             bool     HasMember,
             bool     HasMethod>
    struct metadata_type_extractor_helper<Type, true, HasMember, HasMethod>
    {
        using type = typename clean_t<Type>::metadata_type;
    };

    // metadata_type_extractor_helper<Type, false, true, ...>
    //   trait: the cleaned type of `Type::metadata_type`, when it is only a
    // data member.
    template<typename Type,
             bool     HasMethod>
    struct metadata_type_extractor_helper<Type, false, true, HasMethod>
    {
        using type =
            clean_t<decltype(std::declval<const Type&>().metadata_type)>;
    };

    // metadata_type_extractor_helper<Type, false, false, true>
    //   trait: the cleaned return type of `Type::metadata_type()`, when it is
    // only a member function.
    template<typename Type>
    struct metadata_type_extractor_helper<Type, false, false, true>
    {
        using type =
            clean_t<decltype(std::declval<const Type&>().metadata_type())>;
    };

    // metadata_container_type_extractor_helper
    //   trait: chooses among the three shapes for metadata_container_type_t.
    // The primary template is the case where no shape is detected.
    template<typename Type,
             bool     HasNested,
             bool     HasMember,
             bool     HasMethod>
    struct metadata_container_type_extractor_helper
    {};

    // metadata_container_type_extractor_helper<Type, true, ...>
    //   trait: `typename Type::metadata_container_type`, when it is a nested
    // type alias.
    template<typename Type,
             bool     HasMember,
             bool     HasMethod>
    struct metadata_container_type_extractor_helper<Type,
                                                    true,
                                                    HasMember,
                                                    HasMethod>
    {
        using type = typename clean_t<Type>::metadata_container_type;
    };

    // metadata_container_type_extractor_helper<Type, false, true, ...>
    //   trait: the cleaned type of `Type::metadata_container_type`, when it
    // is only a data member.
    template<typename Type,
             bool     HasMethod>
    struct metadata_container_type_extractor_helper<Type,
                                                    false,
                                                    true,
                                                    HasMethod>
    {
        using type =
            clean_t<decltype(
                std::declval<const Type&>().metadata_container_type)>;
    };

    // metadata_container_type_extractor_helper<Type, false, false, true>
    //   trait: the cleaned return type of `Type::metadata_container_type()`,
    // when it is only a member function.
    template<typename Type>
    struct metadata_container_type_extractor_helper<Type,
                                                    false,
                                                    false,
                                                    true>
    {
        using type =
            clean_t<decltype(
                std::declval<const Type&>().metadata_container_type())>;
    };

NS_END  // internal

// 4.2    The aliases
//------------------------------------------------------------------------------
// metadata_t
//   type: the type behind `Type::metadata`, as a nested type alias, a data
// member or a member function. Ill-formed when there is none.
template<typename Type>
using metadata_t = typename internal::metadata_extractor_helper<
        Type,
        has_metadata_nested_type<Type>::value,
        has_metadata_data_member<Type>::value,
        has_metadata_method<Type>::value
    >::type;

// metadata_type_t
//   type: the type behind `Type::metadata_type`, as a nested type alias, a
// data member or a member function. Ill-formed when there is none.
template<typename Type>
using metadata_type_t = typename internal::metadata_type_extractor_helper<
        Type,
        has_metadata_type_nested_type<Type>::value,
        has_metadata_type_data_member<Type>::value,
        has_metadata_type_method<Type>::value
    >::type;

// metadata_container_type_t
//   type: the type behind `Type::metadata_container_type`, as a nested type
// alias, a data member or a member function. Ill-formed when there is none.
template<typename Type>
using metadata_container_type_t =
    typename internal::metadata_container_type_extractor_helper<
        Type,
        has_metadata_container_type_nested_type<Type>::value,
        has_metadata_container_type_data_member<Type>::value,
        has_metadata_container_type_method<Type>::value
    >::type;

NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_UTIL_METADATA_TRAITS_HPP
