/*******************************************************************************
* djinterp [meta]                                math_vocabulary_tests_names.cpp
*
*   Section 3 of math_vocabulary_tests.hpp: math's ordering enum beside
* container's.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/meta/math_vocabulary_tests_names.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.23
*                                                            revised: 2026.12.28
*******************************************************************************/
// std
#include <type_traits>  // std::is_same
// djinterp
#include "math_vocabulary_tests.hpp"  // the suite


NS_DJINTERP
NS_TESTING

/*
tests_names_order_strength_beside_ordering_kind
  math's ordering enum beside container's, in one unit.
  Tests the following:
  - DOrderStrength and DOrderingKind are different types
  - each keeps its own members: DOrderStrength's well_ordered, and
    DOrderingKind's ordered
*/
bool
tests_names_order_strength_beside_ordering_kind()
{
    D_MV_CHECK(!std::is_same<DOrderStrength, DOrderingKind>::value);

    D_MV_CHECK(static_cast<int>(DOrderStrength::well_ordered) == 5);
    D_MV_CHECK(DOrderingKind::ordered != DOrderingKind::unordered);

    return true;
}

NS_END  // testing
NS_END  // djinterp
