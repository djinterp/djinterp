/*******************************************************************************
* djinterp [container]                container_transform_traits_tests_stage.cpp
*
*   Section 3 - the stage at which a container admits mapping: compile-time when
* its data are compile-staged (a literal type, the map assumed statically
* evaluable), else runtime; none for a non-source.
*
*   The stage is independent of the capability and strategy: std::array is
* input-only with an EXTERNAL strategy yet is a literal type, so it maps at
* COMPILE-TIME, while the growable heap containers (std::vector, std::set, ...)
* are runtime.  A non-container short-circuits to none before the literal test
* is even reached.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/container/traits/container_transform_traits_tests_stage.cpp
* link(s):   TBA
* author(s): unit-test suite                                 created: 2026.10.15
*                                                            revised: 2026.12.27
*******************************************************************************/

// std
#include <array>         // std::array
#include <deque>         // std::deque
#include <forward_list>  // std::forward_list
#include <map>           // std::map
#include <set>           // std::set
#include <string>        // std::string
#include <vector>        // std::vector
// djinterp
#include "container_transform_traits_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

// tests_transform_stage_name
//   the stable spellings.
bool tests_transform_stage_name()
{
    bool _tx_ok = true;

    D_TX_CHECK( (tx_cstr_eq(transform_stage_name(DTransformStage::none),
                            "none")) );
    D_TX_CHECK( (tx_cstr_eq(transform_stage_name(DTransformStage::runtime),
                            "runtime")) );
    D_TX_CHECK( (tx_cstr_eq(transform_stage_name(DTransformStage::compile_time),
                            "compile_time")) );

    D_TX_CHECK( (!tx_cstr_eq(transform_stage_name(DTransformStage::runtime),
                             "compile_time")) );

    return _tx_ok;
}

// tests_transform_stage_of
//   compile-time for literal sources, runtime for the rest, none for
// non-sources.
bool tests_transform_stage_of()
{
    bool _tx_ok = true;

    // compile-time: literal-type sources (even the source-only, external ones)
    // input-only, yet compile-time
    D_TX_CHECK( (transform_stage_of<std::array<int, 4>>::value ==
                 DTransformStage::compile_time) );
    D_TX_CHECK( (transform_stage_of<DNativeBox>::value ==
                 DTransformStage::compile_time) );
    D_TX_CHECK( (transform_stage_of<DReadOnlySeq>::value ==
                 DTransformStage::compile_time) );
    D_TX_CHECK( (transform_stage_of<Box<int>>::value ==
                 DTransformStage::compile_time) );

    // runtime: heap-backed containers (not literal types)
    D_TX_CHECK( (transform_stage_of<std::vector<int>>::value ==
                 DTransformStage::runtime) );
    D_TX_CHECK( (transform_stage_of<std::deque<int>>::value ==
                 DTransformStage::runtime) );
    D_TX_CHECK( (transform_stage_of<std::forward_list<int>>::value ==
                 DTransformStage::runtime) );
    D_TX_CHECK( (transform_stage_of<std::set<int>>::value ==
                 DTransformStage::runtime) );
    D_TX_CHECK( (transform_stage_of<std::map<int, int>>::value ==
                 DTransformStage::runtime) );
    D_TX_CHECK( (transform_stage_of<std::string>::value ==
                 DTransformStage::runtime) );

    // none: not a source
    D_TX_CHECK( (transform_stage_of<int>::value == DTransformStage::none) );

    return _tx_ok;
}

NS_END  // testing
NS_END  // djinterp
