/*******************************************************************************
* djinterp [cpp][test]                                        test_container.hpp
*
*   The test_container contract.  test_container is not a concrete type:
* it is the trait + concept surface that detects whether an arbitrary
* container qualifies to hold and run test_objects - the test-domain
* analogue of set_traits / set_concepts, expressed the way every other
* container category in the framework is.
*
*   The contract is layered, leanest first:
*   - is_test_object_container    the minimum: a value_type whose element
*                                 satisfies the test object protocol
*                                 (is_test_evaluable), sequential
*                                 traversal (begin/end), and capacity
*                                 (size/empty).  Flat or tree-shaped
*                                 containers alike may qualify.
*   - is_rooted_test_container    adds root(): the container is a forest
*                                 of roots, each the root of a tree of
*                                 test_objects reachable by navigation.
*   - is_buildable_test_container adds append_child(): the read/run
*                                 minimum plus the build surface that
*                                 rank-checked insertion and graft use.
*
*   Any user container meeting the minimum is an acceptable
* test_container; test_tree (test_tree.hpp) is the framework default,
* general-use implementation that satisfies the whole ladder.
*
*   The structural member probes are emitted through the framework
* detection-trait macro DSL (trait_detect.hpp); every `_v` companion is
* feature-gated.  Under C++20 the contract is restated as concepts that
* forward to the same traits, so the two agree by construction.  The
* element protocol check (is_test_evaluable) is reused from
* test_object.hpp (into which test_object_traits.hpp was folded).
*
*   This module supersedes the detection role of the retired
* test_tree_traits.hpp / test_tree_concepts.hpp: the genuinely useful
* structural probes are reworked here, and the test_tree-overlay-
* specific surface (underlying_container_type, validate_rank, the
* nary-backing predicates) is dropped.
*
* PORTABILITY
* -----------
*   C++11 minimum.  `_v` companions on C++14+.  Concepts on C++20.
*
* HOW TO USE
* ----------
*   Nothing to call: use the traits (is_test_object_container,
* is_buildable_test_container, is_rooted_test_container) to check that a
* container of your own qualifies to hold and run test_objects.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no D_CFG_* knob reaches this header.
*
*
* path:      /inc/djinterp/modules/test/cpp/test_container.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.17
*                                                            revised: 2026.10.01
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  STRUCTURAL MEMBER PROBES
    ------------------------
2.  ELEMENT PROTOCOL
    ----------------
3.  TEST-CONTAINER CONTRACT
    -----------------------
4.  CONCEPTS
    --------
*/

#ifndef DJINTERP_TEST_CONTAINER_HPP
#define DJINTERP_TEST_CONTAINER_HPP 1

// djinterp
#include "../../../env/env.h"  // D_ENV_LANG_IS_CPP11_OR_HIGHER: this header's
                               // floor

#if D_ENV_LANG_IS_CPP11_OR_HIGHER


// std
#include <cstddef>      // unused here
#include <type_traits>  // unused here
#include <utility>      // std::declval
// djinterp
#include "../../../cpp/djinterp.hpp"    // framework root
#include "../../../cpp/meta/type_utility.hpp" // clean_t
#include "../../../cpp/meta/type_traits.hpp" // unused here
#include "../../../cpp/meta/trait_detect.hpp" // D_TYPE_TRAIT_HAS_TYPE
#include "./test_common.hpp"            // unused here
#include "./test_object.hpp"            // is_test_evaluable (folded in from
                                        // test_object_traits; element protocol,
                                        // section II)


NS_DJINTERP
NS_TEST


//==============================================================================
// 1.  STRUCTURAL MEMBER PROBES
//==============================================================================

//   The minimal structural members the trait family probes for.  Each
// is emitted through trait_detect.hpp's SFINAE engine, so the `_v`
// companion is generated and feature-gated automatically.  The probes
// query Type directly; the contract predicates below apply clean_t
// before invoking them, so a const / ref-qualified container agrees
// with its bare form.

// has_value_type
//   trait: true iff `Type` exposes a nested value_type alias - the
// element type the container holds.
D_TYPE_TRAIT_HAS_TYPE(has_value_type, value_type)

// has_size_accessor
//   trait: true iff `Type` exposes size() on a const lvalue.
D_TYPE_TRAIT_TRUE(has_size_accessor,
    decltype(std::declval<const Type&>().size()))

// has_empty_method
//   trait: true iff `Type` exposes empty() on a const lvalue.
D_TYPE_TRAIT_TRUE(has_empty_method,
    decltype(std::declval<const Type&>().empty()))

// has_begin_end
//   trait: true iff `Type` exposes both begin() and end() on a
// non-const lvalue - the sequential traversal a runner walks.
D_TYPE_TRAIT_TRUE(has_begin_end,
    decltype(std::declval<Type&>().begin()),
    decltype(std::declval<Type&>().end()))

// has_root_method
//   trait: true iff `Type` exposes root() on a non-const lvalue - the
// forest entry point each tree of test_objects hangs from.
D_TYPE_TRAIT_TRUE(has_root_method,
    decltype(std::declval<Type&>().root()))

// has_clear_method
//   trait: true iff `Type` exposes clear() on a non-const lvalue.
D_TYPE_TRAIT_TRUE(has_clear_method,
    decltype(std::declval<Type&>().clear()))

// has_append_child_method
//   trait: true iff `Type` exposes append_child(node_type*,
// value_type) - the build-surface entry point for growing a tree of
// test_objects.
D_TYPE_TRAIT_TRUE(has_append_child_method,
    decltype(std::declval<Type&>().append_child(
        std::declval<typename Type::node_type*>(),
        std::declval<typename Type::value_type>())))


//==============================================================================
// 2.  ELEMENT PROTOCOL
//==============================================================================

NS_INTERNAL

    // container_element_evaluable
    //   trait: guarded element check.  The primary template (no
    // value_type) is false; the guard keeps the contract predicates
    // well-formed for types that do not expose value_type, where
    // naming Type::value_type would otherwise be a hard error.
    template<typename Type,
             bool     HasValueType>
    struct container_element_evaluable
    {
        static constexpr bool value = false;
    };

    // container_element_evaluable (value_type present)
    //   trait: defers to is_test_evaluable on the element type.
    template<typename Type>
    struct container_element_evaluable<Type, true>
    {
        static constexpr bool value =
            is_test_evaluable<typename Type::value_type>::value;
    };

NS_END  // internal


//==============================================================================
// 3.  TEST-CONTAINER CONTRACT
//==============================================================================

// is_test_object_container
//   trait: the MINIMUM contract - true iff `Type` can hold and run
// test_objects.  Requires a value_type whose element satisfies the
// test object protocol (is_test_evaluable), sequential traversal
// (begin/end), and capacity reporting (size/empty).  This is the lean
// "container of test_objects" bar - tree-shaped or flat.
template<typename Type>
struct is_test_object_container
{
private:
    using clean_type = clean_t<Type>;

public:
    static constexpr bool value =
        ( has_value_type<clean_type>::value     &&
          has_begin_end<clean_type>::value      &&
          has_size_accessor<clean_type>::value  &&
          has_empty_method<clean_type>::value   &&
          internal::container_element_evaluable<
              clean_type,
              has_value_type<clean_type>::value>::value );
};

D_TYPE_TRAIT_VALUE_BOOL(is_test_object_container)


// is_rooted_test_container
//   trait: a forest / tree-shaped DTestObject container - the minimum
// contract PLUS a root() entry point, so each held element may be the
// root of a tree of test_objects walked by child navigation.
template<typename Type>
struct is_rooted_test_container
{
private:
    using clean_type = clean_t<Type>;

public:
    static constexpr bool value =
        ( is_test_object_container<clean_type>::value &&
          has_root_method<clean_type>::value );
};

D_TYPE_TRAIT_VALUE_BOOL(is_rooted_test_container)


// is_buildable_test_container
//   trait: a rooted DTestObject container that can also be GROWN - adds
// the append_child(node_type*, value_type) build surface used by
// rank-checked insertion and graft.  Separates the build capability
// from the read / run minimum above.
template<typename Type>
struct is_buildable_test_container
{
private:
    using clean_type = clean_t<Type>;

public:
    static constexpr bool value =
        ( is_rooted_test_container<clean_type>::value &&
          has_append_child_method<clean_type>::value );
};

D_TYPE_TRAIT_VALUE_BOOL(is_buildable_test_container)


//==============================================================================
// 4.  CONCEPTS
//==============================================================================

#if D_ENV_CPP_FEATURE_LANG_CONCEPTS

//   The contract restated as C++20 concepts.  Each forwards to the
// trait of the same shape, so a type satisfies the concept iff it
// satisfies the trait - one source of truth.

// value_typed_test_container
//   concept: exposes a value_type alias.
template<typename Type>
concept value_typed_test_container =
    has_value_type<clean_t<Type>>::value;

// iterable_test_container
//   concept: exposes begin()/end() for sequential traversal.
template<typename Type>
concept iterable_test_container =
    has_begin_end<clean_t<Type>>::value;

// sized_test_container
//   concept: exposes size() and empty().
template<typename Type>
concept sized_test_container =
    ( has_size_accessor<clean_t<Type>>::value &&
      has_empty_method<clean_t<Type>>::value );

// rootable_test_container
//   concept: exposes root().
template<typename Type>
concept rootable_test_container =
    has_root_method<clean_t<Type>>::value;

// growable_test_container
//   concept: exposes append_child(node_type*, value_type).
template<typename Type>
concept growable_test_container =
    has_append_child_method<clean_t<Type>>::value;


// test_object_container
//   concept: the MINIMUM contract; mirrors is_test_object_container.
template<typename Type>
concept test_object_container =
    is_test_object_container<clean_t<Type>>::value;

// rooted_test_container
//   concept: forest / tree-shaped container; mirrors
// is_rooted_test_container.
template<typename Type>
concept rooted_test_container =
    is_rooted_test_container<clean_t<Type>>::value;

// buildable_test_container
//   concept: growable container; mirrors is_buildable_test_container.
template<typename Type>
concept buildable_test_container =
    is_buildable_test_container<clean_t<Type>>::value;

#endif  // D_ENV_CPP_FEATURE_LANG_CONCEPTS


NS_END  // test
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

#endif  // DJINTERP_TEST_CONTAINER_HPP
