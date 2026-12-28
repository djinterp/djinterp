/*******************************************************************************
* djinterp [container]               container_traits_tests_constexpr_traits.cpp
*
*   Section 3 - the constexpr-evaluated shape traits: has_constexpr_size /
* _max_size / _min_size (is `T{}.size()` etc. a constant expression?),
* has_fixed_size (size()==max_size()), has_bounded_capacity (max_size() <
* SIZE_MAX/2), has_bounded_minimum (min_size() > 0), and the interval-validity
* traits.
*
*   Because "is T{}.size() a constant expression?" is standard/stdlib-dependent
* for std:: containers (std::vector is constexpr-sized in C++20, not C++17), the
* deterministic branch coverage rests on the custom fixtures, whose explicit
* constexpr members fix the answer on any toolchain.  std::array (always
* constexpr-sized) and std::deque (never) anchor the two stable std:: ends; a
* couple of C++20-specific std readings are noted where included.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/container/traits/container_traits_tests_constexpr_traits.cpp
* link(s):   TBA
* author(s): unit-test suite                                 created: 2026.10.15
*                                                            revised: 2026.12.27
*******************************************************************************/

// std
#include <array>   // std::array
#include <deque>   // std::deque
#include <list>    // std::list
#include <set>     // std::set
#include <vector>  // std::vector
// djinterp
#include "container_traits_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

// tests_constexpr_size_traits
//   has_constexpr_size / has_constexpr_max_size / has_constexpr_min_size.
bool tests_constexpr_size_traits()
{
    bool _ct_ok = true;

    // constexpr size(): the fixtures all expose one; std::array does;
    // std::deque does not (not constexpr-constructible)
    D_CT_CHECK( (has_constexpr_size<DEmptyCt>::value) );
    D_CT_CHECK( (has_constexpr_size<DFixed4>::value) );
    D_CT_CHECK( (has_constexpr_size<DMin5>::value) );
    D_CT_CHECK( (has_constexpr_size<DUnboundedHuge>::value) );
    D_CT_CHECK( (has_constexpr_size<std::array<int, 4>>::value) );
    D_CT_CHECK( (!has_constexpr_size<std::deque<int>>::value) );
    D_CT_CHECK( (!has_constexpr_size<std::list<int>>::value) );
    D_CT_CHECK( (!has_constexpr_size<int>::value) );          // no size()
    // C++20: vector is constexpr-sized
    D_CT_CHECK( (has_constexpr_size<std::vector<int>>::value) );

    // constexpr max_size(): fixtures WITH a max_size(); not DEmptyCt / min5
    D_CT_CHECK( (has_constexpr_max_size<DFixed4>::value) );
    D_CT_CHECK( (has_constexpr_max_size<DBoundedCap>::value) );
    D_CT_CHECK( (has_constexpr_max_size<DUnboundedHuge>::value) );
    D_CT_CHECK( (has_constexpr_max_size<std::array<int, 4>>::value) );
    D_CT_CHECK( (!has_constexpr_max_size<DEmptyCt>::value) );   // no max_size()
    // no max_size()
    D_CT_CHECK( (!has_constexpr_max_size<DMin5>::value) );
    D_CT_CHECK( (!has_constexpr_max_size<std::deque<int>>::value) );

    // constexpr min_size(): only the min5 fixture (no std container has
    // min_size)
    D_CT_CHECK( (has_constexpr_min_size<DMin5>::value) );
    D_CT_CHECK( (!has_constexpr_min_size<DFixed4>::value) );
    D_CT_CHECK( (!has_constexpr_min_size<std::array<int, 4>>::value) );
    D_CT_CHECK( (!has_constexpr_min_size<std::vector<int>>::value) );

    return _ct_ok;
}

// tests_size_shape_traits
//   has_fixed_size / has_bounded_capacity / has_bounded_minimum.
bool tests_size_shape_traits()
{
    bool _ct_ok = true;

    // fixed size: size() == max_size() (both constexpr)
    D_CT_CHECK( (has_fixed_size<std::array<int, 4>>::value) );  // 4 == 4
    D_CT_CHECK( (has_fixed_size<DFixed4>::value) );              // 4 == 4
    D_CT_CHECK( (!has_fixed_size<DBoundedCap>::value) );        // 0 != 100
    D_CT_CHECK( (!has_fixed_size<DUnboundedHuge>::value) );     // 0 != SIZE_MAX
    D_CT_CHECK( (!has_fixed_size<DEmptyCt>::value) );           // no max_size()
    D_CT_CHECK( (!has_fixed_size<std::vector<int>>::value) );   // 0 != max_size
    D_CT_CHECK( (!has_fixed_size<std::deque<int>>::value) );

    // bounded capacity: max_size() < SIZE_MAX/2
    D_CT_CHECK( (has_bounded_capacity<std::array<int, 4>>::value) );  // 4
    D_CT_CHECK( (has_bounded_capacity<DFixed4>::value) );             // 4
    D_CT_CHECK( (has_bounded_capacity<DBoundedCap>::value) );        // 100
    D_CT_CHECK( (has_bounded_capacity<DAllocBounded>::value) );      // 100
    D_CT_CHECK( (!has_bounded_capacity<DUnboundedHuge>::value) );    // SIZE_MAX
    // no max_size()
    D_CT_CHECK( (!has_bounded_capacity<DEmptyCt>::value) );
    D_CT_CHECK( (!has_bounded_capacity<std::deque<int>>::value) );

    // bounded minimum: min_size() > 0
    D_CT_CHECK( (has_bounded_minimum<DMin5>::value) );
    // no min_size()
    D_CT_CHECK( (!has_bounded_minimum<DFixed4>::value) );
    D_CT_CHECK( (!has_bounded_minimum<std::vector<int>>::value) );
    D_CT_CHECK( (!has_bounded_minimum<std::array<int, 4>>::value) );

    return _ct_ok;
}

// tests_interval_validity
//   has_valid_size / depth / multiplicity_interval - a declared alias that is
//   NOT a math interval is rejected (int is no interval), and absent aliases
//   are false.  (The positive branch needs math/interval, unavailable here.)
bool tests_interval_validity()
{
    bool _ct_ok = true;

    // DIntervalsBogus declares the aliases, but they are `int` - not intervals,
    // so the validity check rejects them
    D_CT_CHECK( (!has_valid_size_interval<DIntervalsBogus>::value) );
    D_CT_CHECK( (!has_valid_depth_interval<DIntervalsBogus>::value) );
    D_CT_CHECK( (!has_valid_multiplicity_interval<DIntervalsBogus>::value) );

    // no interval alias at all -> false
    D_CT_CHECK( (!has_valid_size_interval<std::vector<int>>::value) );
    D_CT_CHECK( (!has_valid_depth_interval<std::array<int, 4>>::value) );
    D_CT_CHECK( (!has_valid_multiplicity_interval<std::set<int>>::value) );
    D_CT_CHECK( (!has_valid_size_interval<int>::value) );

    return _ct_ok;
}

NS_END  // testing
NS_END  // djinterp
