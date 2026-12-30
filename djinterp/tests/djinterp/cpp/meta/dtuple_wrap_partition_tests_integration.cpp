/*******************************************************************************
* djinterp [meta]                    dtuple_wrap_partition_tests_integration.cpp
*
*   Section 5 of dtuple_wrap_partition.hpp: the partition_wrap_except_t alias,
* the engine's agnosticism to the wrapper it is handed, and end-to-end runs on
* longer mixed schemas.
*     - partition_wrap_except_t mirrors partition_wrap_except<...>::type for
*       both the pack and single-tuple forms;
*     - a different _Wrap (bundle) is used verbatim, and yields a result
*       distinct from the same schema wrapped with group;
*     - long schemas interleaving several chunks with passthroughs at various
*       boundaries resolve as expected, for _N == 2 and _N == 3.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/meta/dtuple_wrap_partition_tests_integration.cpp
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


//==============================================================================
// 1.  ALIAS CONSISTENCY  (partition_wrap_except_t == ::type)
//==============================================================================

D_STATIC_ASSERT((std::is_same<partition_wrap_except_t<group,
                                                      3,
                                                      is_pass,
                                                      slot<0>,
                                                      slot<1>,
                                                      slot<2>>,
                              partition_wrap_except<group,
                                                    3,
                                                    is_pass,
                                                    slot<0>,
                                                    slot<1>,
                                                    slot<2>>::type>::value),
                "alias == ::type (pack form)");
D_STATIC_ASSERT(
    (std::is_same<partition_wrap_except_t<group,
                                          2,
                                          is_pass,
                                          std::tuple<slot<0>, slot<1>>>,
                  partition_wrap_except<group,
                                        2,
                                        is_pass,
                                        std::tuple<slot<0>,
                                                   slot<1>>>::type>::value),
    "alias == ::type (single-tuple form)");


//==============================================================================
// 2.  ARBITRARY WRAPPER
//==============================================================================

D_STATIC_ASSERT(
    (std::is_same<partition_wrap_except_t<bundle,
                                          2,
                                          is_pass,
                                          slot<0>,
                                          slot<1>,
                                          DPassA,
                                          slot<2>,
                                          slot<3>>,
                  std::tuple<bundle<slot<0>, slot<1>>,
                             DPassA,
                             bundle<slot<2>, slot<3>>>>::value),
    "arbitrary wrapper: engine wraps with the handed template (bundle)");

// same schema, different wrapper -> different result
D_STATIC_ASSERT((!std::is_same<partition_wrap_except_t<bundle,
                                                       2,
                                                       is_pass,
                                                       slot<0>,
                                                       slot<1>>,
                               partition_wrap_except_t<group,
                                                       2,
                                                       is_pass,
                                                       slot<0>,
                                                       slot<1>>>::value),
                "arbitrary wrapper: bundle result differs from group result");


//==============================================================================
// 3.  COMPLEX MIXED SCHEMAS
//==============================================================================

// N=2: leading passthrough, two adjacent chunks, two adjacent passthroughs,
// a final chunk, and a trailing passthrough.
D_STATIC_ASSERT((std::is_same<DPartitionGrouped<2,
                                                DPassA,
                                                slot<0>,
                                                slot<1>,
                                                slot<2>,
                                                slot<3>,
                                                DPassB,
                                                DPassC,
                                                slot<4>,
                                                slot<5>,
                                                DPassA>,
                              std::tuple<DPassA,
                                         group<slot<0>, slot<1>>,
                                         group<slot<2>, slot<3>>,
                                         DPassB,
                                         DPassC,
                                         group<slot<4>, slot<5>>,
                                         DPassA>>::value),
                "complex N=2 mixed schema");

// N=3: three chunks with a single interior passthrough.
D_STATIC_ASSERT((std::is_same<DPartitionGrouped<3,
                                                slot<0>,
                                                slot<1>,
                                                slot<2>,
                                                DPassA,
                                                slot<3>,
                                                slot<4>,
                                                slot<5>,
                                                slot<6>,
                                                slot<7>,
                                                slot<8>>,
                              std::tuple<group<slot<0>, slot<1>, slot<2>>,
                                         DPassA,
                                         group<slot<3>, slot<4>, slot<5>>,
                                         group<slot<6>,
                                               slot<7>,
                                               slot<8>>>>::value),
                "complex N=3 mixed schema");


//==============================================================================
// 4.  RUN-TIME MIRRORS
//==============================================================================

/*
tests_pwp_integration_alias
  The alias is the trait's type.
*/
bool
tests_pwp_integration_alias()
{
    bool _ok = true;

    _ok =
        ( (_ok) &&
          (std::is_same<partition_wrap_except_t<group, 3, is_pass,
                                           slot<0>, slot<1>, slot<2>>,
                   partition_wrap_except<group, 3, is_pass,
                                         slot<0>, slot<1>, slot<2>>::type>::value) );
    _ok =
        ( (_ok) &&
          (std::is_same<partition_wrap_except_t<group, 2, is_pass,
                                           std::tuple<slot<0>,
                                                      slot<1>>>,
                   partition_wrap_except<group, 2, is_pass,
                                         std::tuple<slot<0>, slot<1>>>::type>::value) );

    return _ok;
}

/*
tests_pwp_integration_wrapper_arbitrary
  The wrapper can be any template.
*/
bool
tests_pwp_integration_wrapper_arbitrary()
{
    bool _ok = true;

    _ok =
        ( (_ok) &&
          (std::is_same<partition_wrap_except_t<bundle, 2, is_pass,
                                           slot<0>, slot<1>, DPassA, slot<2>, slot<3>>,
                   std::tuple<bundle<slot<0>, slot<1>>, DPassA,
                              bundle<slot<2>, slot<3>>>>::value) );
    _ok = ( (_ok) &&
            (!std::is_same<partition_wrap_except_t<bundle,
                                              2,
                                              is_pass,
                                              slot<0>,
                                              slot<1>>,
                      partition_wrap_except_t<group,
                                              2,
                                              is_pass,
                                              slot<0>,
                                              slot<1>>>::value) );

    return _ok;
}

/*
tests_pwp_integration_complex
  Groups, passed elements and a tuple's schema, all in one.
*/
bool
tests_pwp_integration_complex()
{
    bool _ok = true;

    _ok = ( (_ok) &&
            (std::is_same<
                     DPartitionGrouped<2, DPassA,
                                          slot<0>, slot<1>, slot<2>, slot<3>,
                                          DPassB, DPassC,
                                          slot<4>, slot<5>,
                                          DPassA>,
                     std::tuple<DPassA,
                                group<slot<0>,
                                      slot<1>>, group<slot<2>, slot<3>>,
                                DPassB, DPassC,
                                group<slot<4>, slot<5>>,
                                DPassA>>::value) );

    _ok = ( (_ok) &&
            (std::is_same<
                     DPartitionGrouped<3, slot<0>, slot<1>, slot<2>,
                                          DPassA,
                                          slot<3>, slot<4>, slot<5>,
                                          slot<6>, slot<7>, slot<8>>,
                     std::tuple<group<slot<0>, slot<1>, slot<2>>,
                                DPassA,
                                group<slot<3>, slot<4>, slot<5>>,
                                group<slot<6>, slot<7>, slot<8>>>>::value) );

    return _ok;
}

NS_END  // testing
NS_END  // djinterp
