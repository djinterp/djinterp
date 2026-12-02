/*******************************************************************************
* djinterp [cpp][utility]                                  metadata_concepts.hpp
*
* djinterp metadata concepts module:
*   C++20 concept-based companions to `metadata_traits.hpp`. Provides
* `requires`-expression checks for the same three canonical metadata names
* — `metadata`, `metadata_type`, and `metadata_container_type` — across
* their three natural class-member shapes (data member, member function,
* nested type alias).
*
*   NAMESPACE
*   =========
*   To allow this header and `metadata_traits.hpp` to coexist without
* collision (a concept and a class template sharing a name in the same
* namespace would clash), all concepts live in the `djinterp::concepts`
* sub-namespace. Idiomatic use:
*     using namespace djinterp::concepts;
*     template<has_metadata T> void foo(T const&);
*
*   CONCEPTS
*   ========
*     has_metadata_data_member<T>
*     has_metadata_method<T>
*     has_metadata_nested_type<T>
*     has_metadata<T>                                  — any of the three above
*     has_metadata_type_data_member<T>
*     has_metadata_type_method<T>
*     has_metadata_type_nested_type<T>
*     has_metadata_type<T>                             — any of the three above
*     has_metadata_container_type_data_member<T>
*     has_metadata_container_type_method<T>
*     has_metadata_container_type_nested_type<T>
*     has_metadata_container_type<T>                   — any of the three above
*
*   EXTRACTORS
*   ==========
*   The `_t` type-extraction aliases (`metadata_t`,
* `metadata_type_t`, `metadata_container_type_t`) live in
* `metadata_traits.hpp` and apply equally under C++20. This header
* re-exports them inside the `concepts` sub-namespace via using
* declarations for ergonomics.
*
*   PORTABILITY
*   ===========
*     version: C++20 or higher (header is empty under earlier standards).
*     dependencies:
*       - djinterp.hpp           : NS_DJINTERP, D_ENV_CPP_FEATURE_*
*       - metadata_traits.hpp    : `_t` aliases re-exported here
*
*
* path:      /inc/djinterp/cpp/util/metadata/metadata_concepts.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.23
*                                                            revised: 2026.12.01
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  `metadata` CONCEPTS
    -------------------
2.  `metadata_type` CONCEPTS
    ------------------------
3.  `metadata_container_type` CONCEPTS
    ----------------------------------
4.  TYPE-EXTRACTION RE-EXPORTS
    --------------------------
*/

#ifndef DJINTERP_UTIL_METADATA_METADATA_CONCEPTS_HPP
#define DJINTERP_UTIL_METADATA_METADATA_CONCEPTS_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <utility>  // std::declval
// djinterp
#include "../../djinterp.hpp"  // framework root
#include "./metadata_traits.hpp"  // metadata_t, metadata_type_t,
                                  // metadata_container_type_t,
                                  // trait_detect_pack_sink


#if D_ENV_CPP_FEATURE_LANG_CONCEPTS


NS_DJINTERP

namespace concepts {


//==============================================================================
// 1.  `metadata` CONCEPTS
//==============================================================================
//   Concept-form detection of the `metadata` name across the
// three natural class-member shapes. The unifying `has_metadata`
// concept is satisfied if any of the shapes is well-formed.
//   A data member is asked for as a type: the requirement is that
// decltype of the member access can be formed. A bare `_t.metadata;`
// would do on GCC and Clang, but MSVC takes it as well-formed when
// `metadata` is a member function, so the concept would find a data
// member there and disagree with the trait. A member function named
// without a call has no decltype on any compiler. The sink is the
// trait engine's, trait_detect_pack_sink.

// has_metadata_data_member
//   concept: satisfied when `Type` exposes `metadata` as a
// non-static data member accessible on a const-qualified
// instance.
template<typename Type>
concept has_metadata_data_member = requires
{
    typename ::djinterp::internal::trait_detect_pack_sink<
        decltype(std::declval<const Type&>().metadata)>::type;
};

// has_metadata_method
//   concept: satisfied when `Type` exposes a no-argument
// member function `metadata()` callable on a const-qualified
// instance.
template<typename Type>
concept has_metadata_method = requires(const Type& _t)
{
    _t.metadata();
};

// has_metadata_nested_type
//   concept: satisfied when `Type` exposes a nested type
// alias named `metadata`, seen through any reference and
// cv-qualifier, as the trait sees it - a reference has no
// nested types of its own.
template<typename Type>
concept has_metadata_nested_type = requires
{
    typename std::remove_cvref_t<Type>::metadata;
};

// has_metadata
//   concept: satisfied iff `Type` exposes `metadata` as a
// data member, a no-argument member function, or a nested type
// alias.
template<typename Type>
concept has_metadata =
    ( has_metadata_data_member<Type>  ||
      has_metadata_method<Type>       ||
      has_metadata_nested_type<Type> );


//==============================================================================
// 2.  `metadata_type` CONCEPTS
//==============================================================================
//   Mirror of section I for the `metadata_type` name. In typical
// usage `metadata_type` will be a nested type alias, but member
// and method forms are detected for completeness.

// has_metadata_type_data_member
//   concept: satisfied when `Type` exposes `metadata_type` as
// a non-static data member.
template<typename Type>
concept has_metadata_type_data_member = requires
{
    typename ::djinterp::internal::trait_detect_pack_sink<
        decltype(std::declval<const Type&>().metadata_type)>::type;
};

// has_metadata_type_method
//   concept: satisfied when `Type` exposes a no-argument
// member function `metadata_type()`.
template<typename Type>
concept has_metadata_type_method = requires(const Type& _t)
{
    _t.metadata_type();
};

// has_metadata_type_nested_type
//   concept: satisfied when `Type` exposes a nested type
// alias named `metadata_type`.
template<typename Type>
concept has_metadata_type_nested_type = requires
{
    typename std::remove_cvref_t<Type>::metadata_type;
};

// has_metadata_type
//   concept: satisfied iff `Type` exposes `metadata_type` as
// a data member, a no-argument member function, or a nested
// type alias.
template<typename Type>
concept has_metadata_type =
    ( has_metadata_type_data_member<Type>  ||
      has_metadata_type_method<Type>       ||
      has_metadata_type_nested_type<Type> );


//==============================================================================
// 3.  `metadata_container_type` CONCEPTS
//==============================================================================
//   Mirror of section I for the `metadata_container_type` name.

// has_metadata_container_type_data_member
//   concept: satisfied when `Type` exposes
// `metadata_container_type` as a non-static data member.
template<typename Type>
concept has_metadata_container_type_data_member = requires
{
    typename ::djinterp::internal::trait_detect_pack_sink<
        decltype(std::declval<const Type&>().metadata_container_type)>::type;
};

// has_metadata_container_type_method
//   concept: satisfied when `Type` exposes a no-argument
// member function `metadata_container_type()`.
template<typename Type>
concept has_metadata_container_type_method = requires(const Type& _t)
{
    _t.metadata_container_type();
};

// has_metadata_container_type_nested_type
//   concept: satisfied when `Type` exposes a nested type
// alias named `metadata_container_type`.
template<typename Type>
concept has_metadata_container_type_nested_type = requires
{
    typename std::remove_cvref_t<Type>::metadata_container_type;
};

// has_metadata_container_type
//   concept: satisfied iff `Type` exposes
// `metadata_container_type` as a data member, a no-argument
// member function, or a nested type alias.
template<typename Type>
concept has_metadata_container_type =
    ( has_metadata_container_type_data_member<Type>  ||
      has_metadata_container_type_method<Type>       ||
      has_metadata_container_type_nested_type<Type> );


//==============================================================================
// 4.  TYPE-EXTRACTION RE-EXPORTS
//==============================================================================
//   The `_t` aliases live in `metadata_traits.hpp` and are
// re-exported here so callers using the `concepts` namespace
// don't need to switch namespaces for type extraction.

// metadata_t
//   alias: re-export of `djinterp::metadata_t`.
using djinterp::metadata_t;

// metadata_type_t
//   alias: re-export of `djinterp::metadata_type_t`.
using djinterp::metadata_type_t;

// metadata_container_type_t
//   alias: re-export of `djinterp::metadata_container_type_t`.
using djinterp::metadata_container_type_t;


}  // namespace concepts

NS_END  // djinterp


#endif  // D_ENV_CPP_FEATURE_LANG_CONCEPTS

#endif  // floor, for now

#endif  // DJINTERP_UTIL_METADATA_METADATA_CONCEPTS_HPP
