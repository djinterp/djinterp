/*******************************************************************************
* djinterp [meta]                            dtuple_wrap_partition_tests_cat.cpp
*
*   Section 1 of dtuple_wrap_partition.hpp: internal::pwe_cat, the type-level
* concatenation of two std::tuples that the walk uses to stitch each emitted
* chunk / passthrough onto the tail result.  It has a single specialization
* (tuple + tuple); pinned here across non-empty and empty operands, with order
* preserved left-to-right.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/meta/dtuple_wrap_partition_tests_cat.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.08
*                                                            revised: 2026.12.29
*******************************************************************************/

// std
#include <tuple>        // std::tuple
#include <type_traits>  // std::is_same
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "dtuple_wrap_partition_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

using namespace pwp_test_types;

namespace pi = ::djinterp::internal;


//==============================================================================
// 1.  NON-EMPTY OPERANDS  (order preserved)
//==============================================================================

D_STATIC_ASSERT((std::is_same<pi::pwe_cat<std::tuple<slot<0>>,
                                          std::tuple<slot<1>, slot<2>>>::type,
                              std::tuple<slot<0>, slot<1>, slot<2>>>::value),
                "cat: 1 + 2");
D_STATIC_ASSERT((std::is_same<pi::pwe_cat<std::tuple<slot<0>, slot<1>>,
                                          std::tuple<slot<2>, slot<3>>>::type,
                              std::tuple<slot<0>,
                                         slot<1>,
                                         slot<2>,
                                         slot<3>>>::value),
                "cat: 2 + 2");
D_STATIC_ASSERT((std::is_same<pi::pwe_cat<std::tuple<slot<1>, slot<2>>,
                                          std::tuple<slot<3>>>::type,
                              std::tuple<slot<1>, slot<2>, slot<3>>>::value),
                "cat: order preserved (not reordered)");
// heterogeneous element types (a wrapped chunk beside a passthrough)
D_STATIC_ASSERT((std::is_same<pi::pwe_cat<std::tuple<group<slot<0>, slot<1>>>,
                                          std::tuple<DPassA>>::type,
                              std::tuple<group<slot<0>, slot<1>>,
                                         DPassA>>::value),
                "cat: wrapped chunk + passthrough");


//==============================================================================
// 2.  EMPTY OPERANDS
//==============================================================================

D_STATIC_ASSERT((std::is_same<pi::pwe_cat<std::tuple<>,
                                          std::tuple<slot<0>>>::type,
                              std::tuple<slot<0>>>::value),
                "cat: empty left");
D_STATIC_ASSERT((std::is_same<pi::pwe_cat<std::tuple<slot<0>>,
                                          std::tuple<>>::type,
                              std::tuple<slot<0>>>::value),
                "cat: empty right");
D_STATIC_ASSERT((std::is_same<pi::pwe_cat<std::tuple<>, std::tuple<>>::type,
                              std::tuple<>>::value),
                "cat: both empty");


//==============================================================================
// 3.  RUN-TIME MIRRORS
//==============================================================================

/*
tests_pwp_cat_basic
  Two tuples joined keep their elements' order.
*/
bool
tests_pwp_cat_basic()
{
    bool _ok = true;

    _ok = ( (_ok) &&
            (std::is_same<pi::pwe_cat<std::tuple<slot<0>>,
                                 std::tuple<slot<1>, slot<2>>>::type,
                     std::tuple<slot<0>, slot<1>, slot<2>>>::value) );
    _ok = ( (_ok) &&
            (std::is_same<pi::pwe_cat<std::tuple<slot<1>, slot<2>>,
                                 std::tuple<slot<3>>>::type,
                     std::tuple<slot<1>, slot<2>, slot<3>>>::value) );
    _ok = ( (_ok) &&
            (std::is_same<pi::pwe_cat<std::tuple<group<slot<0>, slot<1>>>,
                                 std::tuple<DPassA>>::type,
                     std::tuple<group<slot<0>, slot<1>>,
                                DPassA>>::value) );

    return _ok;
}

/*
tests_pwp_cat_empty
  An empty tuple on either side adds nothing.
*/
bool
tests_pwp_cat_empty()
{
    bool _ok = true;

    _ok = ( (_ok) &&
            (std::is_same<pi::pwe_cat<std::tuple<>,
                                 std::tuple<slot<0>>>::type,
                     std::tuple<slot<0>>>::value) );
    _ok = ( (_ok) &&
            (std::is_same<pi::pwe_cat<std::tuple<slot<0>>,
                                 std::tuple<>>::type,
                     std::tuple<slot<0>>>::value) );
    _ok = ( (_ok) &&
            (std::is_same<pi::pwe_cat<std::tuple<>, std::tuple<>>::type,
                     std::tuple<>>::value) );

    return _ok;
}

NS_END  // testing
NS_END  // djinterp
