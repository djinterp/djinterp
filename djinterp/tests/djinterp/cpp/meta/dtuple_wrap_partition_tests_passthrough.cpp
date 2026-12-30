/*******************************************************************************
* djinterp [meta]                    dtuple_wrap_partition_tests_passthrough.cpp
*
*   Section 3 of dtuple_wrap_partition.hpp: passthrough survival - types
* satisfying _IsPassthrough are emitted UNWRAPPED at their positions, which sit
* at chunk boundaries.  This drives dispatch specialization (1) (head is a
* passthrough, chunk empty).  Coverage:
*     - a passthrough at the START, at the END, and BETWEEN two chunks;
*     - CONSECUTIVE passthroughs at one boundary;
*     - a schema of ONLY passthroughs (no chunk ever forms);
*     - passthroughs under _N == 1, where a boundary passthrough hits the
*       dispatch (1) case with _ChunkCompletes == true (the (0 + 1 == 1) edge).
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/meta/dtuple_wrap_partition_tests_passthrough.cpp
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
// 1.  PASSTHROUGH AT START
//==============================================================================

D_STATIC_ASSERT((std::is_same<DPartitionGrouped<3,
                                                DPassA,
                                                slot<0>,
                                                slot<1>,
                                                slot<2>>,
                              std::tuple<DPassA,
                                         group<slot<0>,
                                               slot<1>,
                                               slot<2>>>>::value),
                "passthrough at start");
D_STATIC_ASSERT((std::is_same<DPartitionGrouped<3,
                                                DPassA,
                                                DPassB,
                                                slot<0>,
                                                slot<1>,
                                                slot<2>>,
                              std::tuple<DPassA,
                                         DPassB,
                                         group<slot<0>,
                                               slot<1>,
                                               slot<2>>>>::value),
                "two passthroughs at start");


//==============================================================================
// 2.  PASSTHROUGH AT END
//==============================================================================

D_STATIC_ASSERT((std::is_same<DPartitionGrouped<3,
                                                slot<0>,
                                                slot<1>,
                                                slot<2>,
                                                DPassA>,
                              std::tuple<group<slot<0>, slot<1>, slot<2>>,
                                         DPassA>>::value),
                "passthrough at end");
D_STATIC_ASSERT((std::is_same<DPartitionGrouped<2,
                                                slot<0>,
                                                slot<1>,
                                                DPassA,
                                                DPassB>,
                              std::tuple<group<slot<0>, slot<1>>,
                                         DPassA,
                                         DPassB>>::value),
                "two passthroughs at end");


//==============================================================================
// 3.  PASSTHROUGH BETWEEN CHUNKS
//==============================================================================

D_STATIC_ASSERT((std::is_same<DPartitionGrouped<2,
                                                slot<0>,
                                                slot<1>,
                                                DPassA,
                                                slot<2>,
                                                slot<3>>,
                              std::tuple<group<slot<0>, slot<1>>,
                                         DPassA,
                                         group<slot<2>, slot<3>>>>::value),
                "passthrough between two chunks");
// start + between + end, all in one schema
D_STATIC_ASSERT((std::is_same<DPartitionGrouped<2,
                                                DPassA,
                                                slot<0>,
                                                slot<1>,
                                                DPassB,
                                                slot<2>,
                                                slot<3>,
                                                DPassC>,
                              std::tuple<DPassA,
                                         group<slot<0>, slot<1>>,
                                         DPassB,
                                         group<slot<2>, slot<3>>,
                                         DPassC>>::value),
                "passthroughs at start, between, and end together");


//==============================================================================
// 4.  CONSECUTIVE PASSTHROUGHS
//==============================================================================

D_STATIC_ASSERT((std::is_same<DPartitionGrouped<2,
                                                slot<0>,
                                                slot<1>,
                                                DPassA,
                                                DPassB,
                                                slot<2>,
                                                slot<3>>,
                              std::tuple<group<slot<0>, slot<1>>,
                                         DPassA,
                                         DPassB,
                                         group<slot<2>, slot<3>>>>::value),
                "consecutive passthroughs at a boundary");
D_STATIC_ASSERT((std::is_same<DPartitionGrouped<3,
                                                DPassA,
                                                DPassB,
                                                DPassC,
                                                slot<0>,
                                                slot<1>,
                                                slot<2>>,
                              std::tuple<DPassA,
                                         DPassB,
                                         DPassC,
                                         group<slot<0>,
                                               slot<1>,
                                               slot<2>>>>::value),
                "three consecutive leading passthroughs");


//==============================================================================
// 5.  ONLY PASSTHROUGHS  (no chunk ever forms)
//==============================================================================

D_STATIC_ASSERT((std::is_same<DPartitionGrouped<3, DPassA>,
                              std::tuple<DPassA>>::value),
                "only: single passthrough");
D_STATIC_ASSERT((std::is_same<DPartitionGrouped<3, DPassA, DPassB, DPassC>,
                              std::tuple<DPassA, DPassB, DPassC>>::value),
                "only: several passthroughs (N irrelevant, no chunk)");


//==============================================================================
// 6.  PASSTHROUGHS UNDER _N == 1  (_ChunkCompletes == true on the boundary)
//==============================================================================

D_STATIC_ASSERT((std::is_same<DPartitionGrouped<1,
                                                DPassA,
                                                slot<0>,
                                                DPassB,
                                                slot<1>>,
                              std::tuple<DPassA,
                                         group<slot<0>>,
                                         DPassB,
                                         group<slot<1>>>>::value),
                "N=1: passthroughs interleaved with singleton wraps");
D_STATIC_ASSERT((std::is_same<DPartitionGrouped<1,
                                                slot<0>,
                                                DPassA,
                                                DPassB,
                                                slot<1>>,
                              std::tuple<group<slot<0>>,
                                         DPassA,
                                         DPassB,
                                         group<slot<1>>>>::value),
                "N=1: consecutive passthroughs between singleton wraps");


//==============================================================================
// 7.  RUN-TIME MIRRORS
//==============================================================================

/*
tests_pwp_passthrough_start
  A passed element before the first group.
*/
bool
tests_pwp_passthrough_start()
{
    bool _ok = true;
    _ok = ( (_ok) &&
            (std::is_same<DPartitionGrouped<3,
                                       DPassA,
                                       slot<0>,
                                       slot<1>,
                                       slot<2>>,
                     std::tuple<DPassA,
                                group<slot<0>,
                                      slot<1>,
                                      slot<2>>>>::value) );
    _ok = ( (_ok) &&
            (std::is_same<DPartitionGrouped<3,
                                       DPassA,
                                       DPassB,
                                       slot<0>,
                                       slot<1>,
                                       slot<2>>,
                     std::tuple<DPassA,
                                DPassB,
                                group<slot<0>,
                                      slot<1>,
                                      slot<2>>>>::value) );

    return _ok;
}

/*
tests_pwp_passthrough_end
  A passed element after the last group.
*/
bool
tests_pwp_passthrough_end()
{
    bool _ok = true;
    _ok = ( (_ok) &&
            (std::is_same<DPartitionGrouped<3,
                                       slot<0>,
                                       slot<1>,
                                       slot<2>,
                                       DPassA>,
                     std::tuple<group<slot<0>, slot<1>, slot<2>>,
                                DPassA>>::value) );
    _ok = ( (_ok) &&
            (std::is_same<DPartitionGrouped<2,
                                       slot<0>,
                                       slot<1>,
                                       DPassA,
                                       DPassB>,
                     std::tuple<group<slot<0>, slot<1>>,
                                DPassA,
                                DPassB>>::value) );

    return _ok;
}

/*
tests_pwp_passthrough_between
  A passed element between two groups.
*/
bool
tests_pwp_passthrough_between()
{
    bool _ok = true;
    _ok = ( (_ok) &&
            (std::is_same<DPartitionGrouped<2,
                                       slot<0>,
                                       slot<1>,
                                       DPassA,
                                       slot<2>,
                                       slot<3>>,
                     std::tuple<group<slot<0>, slot<1>>, DPassA,
                                group<slot<2>, slot<3>>>>::value) );
    _ok = ( (_ok) &&
            (std::is_same<DPartitionGrouped<2, DPassA, slot<0>, slot<1>, DPassB,
                                          slot<2>, slot<3>, DPassC>,
                     std::tuple<DPassA, group<slot<0>,
                                              slot<1>>, DPassB,
                                group<slot<2>,
                                      slot<3>>, DPassC>>::value) );

    return _ok;
}

/*
tests_pwp_passthrough_consecutive
  Passed elements next to each other.
*/
bool
tests_pwp_passthrough_consecutive()
{
    bool _ok = true;
    _ok = ( (_ok) &&
            (std::is_same<DPartitionGrouped<2, slot<0>, slot<1>, DPassA, DPassB,
                                          slot<2>, slot<3>>,
                     std::tuple<group<slot<0>,
                                      slot<1>>, DPassA, DPassB,
                                group<slot<2>, slot<3>>>>::value) );

    return _ok;
}

/*
tests_pwp_passthrough_only
  Passed elements and nothing to group.
*/
bool
tests_pwp_passthrough_only()
{
    bool _ok = true;
    _ok = ( (_ok) &&
            (std::is_same<DPartitionGrouped<3, DPassA>,
                     std::tuple<DPassA>>::value) );
    _ok = ( (_ok) &&
            (std::is_same<DPartitionGrouped<3, DPassA, DPassB, DPassC>,
                     std::tuple<DPassA, DPassB, DPassC>>::value) );

    return _ok;
}

/*
tests_pwp_passthrough_n1
  Passed elements among groups of one.
*/
bool
tests_pwp_passthrough_n1()
{
    bool _ok = true;
    _ok = ( (_ok) &&
            (std::is_same<DPartitionGrouped<1,
                                       DPassA,
                                       slot<0>,
                                       DPassB,
                                       slot<1>>,
                     std::tuple<DPassA,
                                group<slot<0>>,
                                DPassB,
                                group<slot<1>>>>::value) );
    _ok = ( (_ok) &&
            (std::is_same<DPartitionGrouped<1,
                                       slot<0>,
                                       DPassA,
                                       DPassB,
                                       slot<1>>,
                     std::tuple<group<slot<0>>,
                                DPassA,
                                DPassB,
                                group<slot<1>>>>::value) );

    return _ok;
}

NS_END  // testing
NS_END  // djinterp
