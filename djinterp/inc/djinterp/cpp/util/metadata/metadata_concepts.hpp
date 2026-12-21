/*******************************************************************************
* djinterp [utility]                                       metadata_concepts.hpp
*
* Concepts that ask whether a type carries metadata: metadata_traits.hpp's
* questions, as C++20 concepts.
*   Each concept is a requires-expression over one of the same three names
* (`metadata`, `metadata_type` and `metadata_container_type`) in one of the
* same three member shapes: data member, member function, nested type alias.
*
*   A namespace of their own. A concept and a class template of one name in
* one namespace would clash, so the concepts live in djinterp::concepts, where
* they and metadata_traits.hpp's traits coexist:
*
*     using namespace djinterp::concepts;
*     template<has_metadata T> void foo(T const&);
*
*   The concepts. For each name, one concept per shape and one for any shape:
* has_metadata_data_member, has_metadata_method, has_metadata_nested_type and
* has_metadata; the same four for metadata_type and for
* metadata_container_type.
*
*   The extractors. The _t aliases (metadata_t, metadata_type_t and
* metadata_container_type_t) live in metadata_traits.hpp and serve C++20 as
* they are. This header names them in djinterp::concepts too, so a caller in
* that namespace need not leave it to extract a type.
*
*   C++20 or later; below it this header is empty.
*
* HOW TO USE
* ----------
*     using namespace djinterp::concepts;
*
*     template<has_metadata_type T>
*     metadata_type_t<T> tag_of(const T& _value);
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
* path:      /inc/djinterp/cpp/util/metadata/metadata_concepts.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.23
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  METADATA CONCEPTS
    -----------------
2.  METADATA_TYPE CONCEPTS
    ----------------------
3.  METADATA_CONTAINER_TYPE CONCEPTS
    --------------------------------
4.  THE EXTRACTORS, NAMED HERE
    --------------------------
*/

#ifndef DJINTERP_UTIL_METADATA_CONCEPTS_HPP
#define DJINTERP_UTIL_METADATA_CONCEPTS_HPP 1

// the floor, for now: below C++11 this file is empty rather than an error.
// Every level compiles first; a port down waits until something needs it.
// djinterp
#include "../../../env/env.h"  // D_ENV_LANG_IS_CPP11_OR_HIGHER
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <type_traits>  // std::remove_cvref_t
#include <utility>      // std::declval
// djinterp
#include "../../djinterp.hpp"     // framework root
#include "./metadata_traits.hpp"  // the _t aliases, trait_detect_pack_sink

#if D_ENV_CPP_FEATURE_LANG_CONCEPTS


NS_DJINTERP

namespace concepts {


//==============================================================================
// 1.  METADATA CONCEPTS
//==============================================================================
//   the `metadata` name, in each of the three shapes a class member takes.
// has_metadata is satisfied when any shape is well formed.
//   A data member is asked for as a type: the requirement is that decltype of
// the member access can be formed. A bare `_t.metadata;` would do on GCC and
// Clang, but MSVC takes it as well formed when `metadata` is a member
// function, so the concept would find a data member there and disagree with
// the trait. A member function named without a call has no decltype on any
// compiler. The sink is the trait engine's, trait_detect_pack_sink.

// has_metadata_data_member
//   concept: satisfied when `Type` exposes `metadata` as a non-static data
// member accessible on a const-qualified instance.
template<typename Type>
concept has_metadata_data_member = requires
{
    typename ::djinterp::internal::trait_detect_pack_sink<
        decltype(std::declval<const Type&>().metadata)>::type;
};

// has_metadata_method
//   concept: satisfied when `Type` exposes a member function `metadata()`,
// taking no arguments, callable on a const-qualified instance.
template<typename Type>
concept has_metadata_method = requires(const Type& _t)
{
    _t.metadata();
};

// has_metadata_nested_type
//   concept: satisfied when `Type` exposes a nested type alias named
// `metadata`, seen through any reference and cv-qualifier, as the trait sees
// it: a reference has no nested types of its own.
template<typename Type>
concept has_metadata_nested_type = requires
{
    typename std::remove_cvref_t<Type>::metadata;
};

// has_metadata
//   concept: satisfied when `Type` exposes `metadata` as a data member, a
// member function taking no arguments, or a nested type alias.
template<typename Type>
concept has_metadata =
    ( (has_metadata_data_member<Type>)  ||
      (has_metadata_method<Type>)       ||
      (has_metadata_nested_type<Type>) );


//==============================================================================
// 2.  METADATA_TYPE CONCEPTS
//==============================================================================
//   section 1's concepts, for the `metadata_type` name. It is usually a
// nested type alias, but the data member and member function shapes are
// detected too.

// has_metadata_type_data_member
//   concept: satisfied when `Type` exposes `metadata_type` as a non-static
// data member.
template<typename Type>
concept has_metadata_type_data_member = requires
{
    typename ::djinterp::internal::trait_detect_pack_sink<
        decltype(std::declval<const Type&>().metadata_type)>::type;
};

// has_metadata_type_method
//   concept: satisfied when `Type` exposes a member function
// `metadata_type()`, taking no arguments.
template<typename Type>
concept has_metadata_type_method = requires(const Type& _t)
{
    _t.metadata_type();
};

// has_metadata_type_nested_type
//   concept: satisfied when `Type` exposes a nested type alias named
// `metadata_type`.
template<typename Type>
concept has_metadata_type_nested_type = requires
{
    typename std::remove_cvref_t<Type>::metadata_type;
};

// has_metadata_type
//   concept: satisfied when `Type` exposes `metadata_type` as a data member,
// a member function taking no arguments, or a nested type alias.
template<typename Type>
concept has_metadata_type =
    ( (has_metadata_type_data_member<Type>)  ||
      (has_metadata_type_method<Type>)       ||
      (has_metadata_type_nested_type<Type>) );


//==============================================================================
// 3.  METADATA_CONTAINER_TYPE CONCEPTS
//==============================================================================
//   section 1's concepts, for the `metadata_container_type` name.

// has_metadata_container_type_data_member
//   concept: satisfied when `Type` exposes `metadata_container_type` as a
// non-static data member.
template<typename Type>
concept has_metadata_container_type_data_member = requires
{
    typename ::djinterp::internal::trait_detect_pack_sink<
        decltype(std::declval<const Type&>().metadata_container_type)>::type;
};

// has_metadata_container_type_method
//   concept: satisfied when `Type` exposes a member function
// `metadata_container_type()`, taking no arguments.
template<typename Type>
concept has_metadata_container_type_method = requires(const Type& _t)
{
    _t.metadata_container_type();
};

// has_metadata_container_type_nested_type
//   concept: satisfied when `Type` exposes a nested type alias named
// `metadata_container_type`.
template<typename Type>
concept has_metadata_container_type_nested_type = requires
{
    typename std::remove_cvref_t<Type>::metadata_container_type;
};

// has_metadata_container_type
//   concept: satisfied when `Type` exposes `metadata_container_type` as a
// data member, a member function taking no arguments, or a nested type alias.
template<typename Type>
concept has_metadata_container_type =
    ( (has_metadata_container_type_data_member<Type>)  ||
      (has_metadata_container_type_method<Type>)       ||
      (has_metadata_container_type_nested_type<Type>) );


//==============================================================================
// 4.  THE EXTRACTORS, NAMED HERE
//==============================================================================
//   the _t aliases live in metadata_traits.hpp; they are named here so a
// caller in djinterp::concepts need not leave it to extract a type.

// metadata_t
//   type: djinterp::metadata_t, named here.
using djinterp::metadata_t;

// metadata_type_t
//   type: djinterp::metadata_type_t, named here.
using djinterp::metadata_type_t;

// metadata_container_type_t
//   type: djinterp::metadata_container_type_t, named here.
using djinterp::metadata_container_type_t;

}  // namespace concepts

NS_END  // djinterp

#endif  // D_ENV_CPP_FEATURE_LANG_CONCEPTS

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_UTIL_METADATA_CONCEPTS_HPP
