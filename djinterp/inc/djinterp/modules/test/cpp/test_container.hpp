/*******************************************************************************
* djinterp [cpp][test]                                        test_container.hpp
*
* The test container contract.
*   A test container is not a type: it is the traits and concepts that say
* whether a container may hold and run test objects, DTest's counterpart of
* set_traits and set_concepts, written as every other container category in
* the framework is.
*
*   The contract has three rungs, leanest first. is_test_object_container is
* the least: a value_type whose element meets the test object protocol
* (is_test_evaluable), begin and end to walk it, and size and empty; a flat
* container or a tree may qualify. is_rooted_test_container adds root(): the
* container is a forest, each element the root of a tree of test objects
* reached by navigating. is_buildable_test_container adds append_child(): the
* build surface that rank-checked insertion and graft use.
*
*   Any container meeting the least rung is a test container; DTestTree
* (test_tree.hpp) is the framework's default, and meets all three.
*
*   The member probes are made by trait_detect.hpp's macros, and every `_v`
* companion is gated on the language. From C++20 the contract is restated as
* concepts that forward to the same traits, so the two agree by construction.
* The element check (is_test_evaluable) is test_object.hpp's.
*
*   This header took over the detection test_tree_traits.hpp and
* test_tree_concepts.hpp did, since retired: the useful probes are reworked
* here, and the surface only DTestTree's overlay needed
* (underlying_container_type, validate_rank, the n-ary backing predicates) is
* gone.
*
*   C++11 or later; the `_v` companions from C++14 and the concepts from
* C++20. Below C++11 this header is empty.
*
* HOW TO USE
* ----------
*     static_assert(is_test_object_container<MySuite>::value,
*                   "MySuite must hold and run test objects");
*
*   Nothing to call: the traits (is_test_object_container,
* is_rooted_test_container, is_buildable_test_container) check that a
* container of your own qualifies to hold and run test objects.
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
*                                                            revised: 2026.12.07
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  MEMBER PROBES
    -------------
    1.  has_value_type
    2.  has_size_accessor
    3.  has_empty_method
    4.  has_begin_end
    5.  has_root_method
    6.  has_clear_method
    7.  has_append_child_method
2.  THE ELEMENT
    -----------
    1.  container_element_evaluable
3.  THE CONTRACT
    ------------
    1.  is_test_object_container
    2.  is_rooted_test_container
    3.  is_buildable_test_container
4.  CONCEPTS
    --------
    1.  The members
    2.  The contract
*/

#ifndef DJINTERP_TEST_CONTAINER_HPP
#define DJINTERP_TEST_CONTAINER_HPP 1

// the floor: below C++11 this file is empty
#include "../../../env/env.h"  // D_ENV_LANG_IS_CPP11_OR_HIGHER
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>      // unused here
#include <type_traits>  // unused here
#include <utility>      // std::declval
// djinterp
#include "../../../cpp/djinterp.hpp"            // framework root
#include "../../../cpp/meta/type_utility.hpp"   // clean_t
#include "../../../cpp/meta/type_traits.hpp"    // unused here
#include "../../../cpp/meta/trait_detect.hpp"   // D_TYPE_TRAIT_HAS_TYPE
#include "./test_common.hpp"                    // unused here
#include "./test_object.hpp"                    // is_test_evaluable


NS_DJINTERP
NS_TEST


//==============================================================================
// 1.  MEMBER PROBES
//==============================================================================
//   the members the contract looks for. Each is made by trait_detect.hpp, so
// its `_v` companion comes gated with it. A probe asks of Type as given; the
// contract cleans Type with clean_t first, so a const or reference container
// answers as its bare type does.


// 1.1    has_value_type
//------------------------------------------------------------------------------
// has_value_type
//   trait: true when Type has a nested value_type, the element it holds.
D_TYPE_TRAIT_HAS_TYPE(has_value_type,
                      value_type)

// 1.2    has_size_accessor
//------------------------------------------------------------------------------
// has_size_accessor
//   trait: true when Type has size() on a const lvalue.
D_TYPE_TRAIT_TRUE(has_size_accessor,
                  decltype(std::declval<const Type&>().size()))

// 1.3    has_empty_method
//------------------------------------------------------------------------------
// has_empty_method
//   trait: true when Type has empty() on a const lvalue.
D_TYPE_TRAIT_TRUE(has_empty_method,
                  decltype(std::declval<const Type&>().empty()))

// 1.4    has_begin_end
//------------------------------------------------------------------------------
// has_begin_end
//   trait: true when Type has both begin() and end() on a lvalue: the walk a
// runner takes.
D_TYPE_TRAIT_TRUE(has_begin_end,
                  decltype(std::declval<Type&>().begin()),
                  decltype(std::declval<Type&>().end()))

// 1.5    has_root_method
//------------------------------------------------------------------------------
// has_root_method
//   trait: true when Type has root() on a lvalue: where each tree of test
// objects in the forest hangs from.
D_TYPE_TRAIT_TRUE(has_root_method,
                  decltype(std::declval<Type&>().root()))

// 1.6    has_clear_method
//------------------------------------------------------------------------------
// has_clear_method
//   trait: true when Type has clear() on a lvalue.
D_TYPE_TRAIT_TRUE(has_clear_method,
                  decltype(std::declval<Type&>().clear()))

// 1.7    has_append_child_method
//------------------------------------------------------------------------------
// has_append_child_method
//   trait: true when Type has append_child(node_type*, value_type): the build
// surface's way to grow a tree of test objects.
D_TYPE_TRAIT_TRUE(has_append_child_method,
                  decltype(std::declval<Type&>().append_child(
                      std::declval<typename Type::node_type*>(),
                      std::declval<typename Type::value_type>())))


//==============================================================================
// 2.  THE ELEMENT
//==============================================================================


// 2.1    container_element_evaluable
//------------------------------------------------------------------------------
NS_INTERNAL

    // container_element_evaluable
    //   trait: the element check, guarded: false for a Type without a
    // value_type, where naming Type::value_type would be a hard error; the
    // guard keeps the contract well-formed for any type.
    template<typename Type,
             bool     HasValueType>
    struct container_element_evaluable
    {
        static constexpr bool value = false;
    };

    // container_element_evaluable specialization (value_type present)
    //   trait: is_test_evaluable of the element type.
    template<typename Type>
    struct container_element_evaluable<Type, true>
    {
        static constexpr bool value =
            is_test_evaluable<typename Type::value_type>::value;
    };

NS_END  // internal


//==============================================================================
// 3.  THE CONTRACT
//==============================================================================


// 3.1    is_test_object_container
//------------------------------------------------------------------------------
// is_test_object_container
//   trait: the least rung: true when Type can hold and run test objects. It
// takes a value_type whose element meets the test object protocol
// (is_test_evaluable), begin and end, and size and empty; a tree or a flat
// container may meet it.
template<typename Type>
struct is_test_object_container
{
private:
    using clean_type = clean_t<Type>;

public:
    static constexpr bool value =
        ( has_value_type<clean_type>::value    &&
          has_begin_end<clean_type>::value     &&
          has_size_accessor<clean_type>::value &&
          has_empty_method<clean_type>::value  &&
          internal::container_element_evaluable<
              clean_type,
              has_value_type<clean_type>::value>::value );
};

// is_test_object_container_v
//   value: is_test_object_container's value, as a variable template, from
// C++14.
D_TYPE_TRAIT_VALUE_BOOL(is_test_object_container)

// 3.2    is_rooted_test_container
//------------------------------------------------------------------------------
// is_rooted_test_container
//   trait: a forest of test objects: the least rung and a root(), so each
// element may be the root of a tree walked by navigating its children.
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

// is_rooted_test_container_v
//   value: is_rooted_test_container's value, as a variable template, from
// C++14.
D_TYPE_TRAIT_VALUE_BOOL(is_rooted_test_container)

// 3.3    is_buildable_test_container
//------------------------------------------------------------------------------
// is_buildable_test_container
//   trait: a rooted container that can also grow: it adds the
// append_child(node_type*, value_type) that rank-checked insertion and graft
// use, keeping building apart from reading and running.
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

// is_buildable_test_container_v
//   value: is_buildable_test_container's value, as a variable template, from
// C++14.
D_TYPE_TRAIT_VALUE_BOOL(is_buildable_test_container)


//==============================================================================
// 4.  CONCEPTS
//==============================================================================
//   the contract restated as C++20 concepts. Each forwards to the trait of the
// same shape, so a type meets the concept exactly when it meets the trait.


#if D_ENV_CPP_FEATURE_LANG_CONCEPTS

// 4.1    The members
//------------------------------------------------------------------------------
// value_typed_test_container
//   concept: has a value_type.
template<typename Type>
concept value_typed_test_container =
    has_value_type<clean_t<Type>>::value;

// iterable_test_container
//   concept: has begin() and end(), to walk it.
template<typename Type>
concept iterable_test_container =
    has_begin_end<clean_t<Type>>::value;

// sized_test_container
//   concept: has size() and empty().
template<typename Type>
concept sized_test_container =
    ( has_size_accessor<clean_t<Type>>::value &&
      has_empty_method<clean_t<Type>>::value );

// rootable_test_container
//   concept: has root().
template<typename Type>
concept rootable_test_container =
    has_root_method<clean_t<Type>>::value;

// growable_test_container
//   concept: has append_child(node_type*, value_type).
template<typename Type>
concept growable_test_container =
    has_append_child_method<clean_t<Type>>::value;

// 4.2    The contract
//------------------------------------------------------------------------------
// test_object_container
//   concept: the least rung, as is_test_object_container.
template<typename Type>
concept test_object_container =
    is_test_object_container<clean_t<Type>>::value;

// rooted_test_container
//   concept: a forest of test objects, as is_rooted_test_container.
template<typename Type>
concept rooted_test_container =
    is_rooted_test_container<clean_t<Type>>::value;

// buildable_test_container
//   concept: a forest that can grow, as is_buildable_test_container.
template<typename Type>
concept buildable_test_container =
    is_buildable_test_container<clean_t<Type>>::value;

#endif  // D_ENV_CPP_FEATURE_LANG_CONCEPTS


NS_END  // test
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

#endif  // DJINTERP_TEST_CONTAINER_HPP
