/*******************************************************************************
* djinterp [container]                 container_traits_tests_classification.cpp
*
*   Section 13 - DContainerClass, the combined snapshot uniting this header's
* own axes with the re-exported ones.  These checks assert, member-for-member,
* the axes this header OWNS (lifetime via is_compile_time, the interval-aware
* bounds, the legacy storage split, uniqueness/multiplicity, and underlying vs
* fundamental) across a representative spread, plus has_reverse_iteration (an
* rbegin/rend fact) as a witness that the re-exported members are wired through.
* The remaining re-exported members (immutable/mutable/runtime, the iteration
* and ordering and sorted axes) are validated by their own trait suites.
*
*   Highlights: std::array is upper-bounded static-storage; std::set enforces
* uniqueness and is unbounded; DEmptyCt is simultaneously a compile-time
* container AND dynamic storage (the axes are independent); adaptor is
* underlying, not fundamental; and std::forward_list is neither static nor
* dynamic storage and has no reverse iteration.  A couple of std::vector bounds
* are C++20 readings.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/container/traits/container_traits_tests_classification.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.15
*                                                            revised: 2026.12.28
*******************************************************************************/

// std
#include <array>         // std::array
#include <deque>         // std::deque
#include <forward_list>  // std::forward_list
#include <set>           // std::set
#include <vector>        // std::vector
// djinterp
#include "container_traits_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

// tests_container_class
//   the aggregate, one representative per shape (owned members + a reverse
// witness).
bool
tests_container_class()
{
    bool _ct_ok = true;

    // - std::array<int,4>: upper-bounded, static storage, fundamental -
    {
        using C = DContainerClass<std::array<int, 4>>;
        D_CT_CHECK( (!C::is_compile_time) );
        D_CT_CHECK(( (C::is_upper_bounded) &&
                     (!C::is_lower_bounded) ));
        D_CT_CHECK(( (!C::is_unbounded) &&
                     (C::is_bounded) ));
        D_CT_CHECK(( (C::is_static_storage) &&
                     (!C::is_dynamic_storage) ));
        D_CT_CHECK(( (!C::enforces_uniqueness) &&
                     (C::allows_duplicates) ));
        D_CT_CHECK(( (C::is_fundamental) &&
                     (!C::is_underlying) ));
        D_CT_CHECK(( (!C::has_size_interval)          &&
                     (!C::has_multiplicity_interval)  &&
                     (!C::has_bounded_multiplicity) ));
        D_CT_CHECK( (C::has_reverse_iteration) );
    }

    // - std::vector<int>: dynamic storage, fundamental (bounds are C++20) -
    {
        using C = DContainerClass<std::vector<int>>;
        D_CT_CHECK( (!C::is_compile_time) );
        D_CT_CHECK(( (!C::is_static_storage) &&
                     (C::is_dynamic_storage) ));
        D_CT_CHECK(( (C::is_fundamental) &&
                     (!C::is_underlying) ));
        D_CT_CHECK(( (!C::enforces_uniqueness) &&
                     (C::allows_duplicates) ));
        D_CT_CHECK( (C::has_reverse_iteration) );
        // C++20: constexpr max_size < SIZE_MAX/2
        D_CT_CHECK(( (C::is_upper_bounded) &&
                     (!C::is_unbounded) ));
    }

    // - std::set<int>: enforces uniqueness, unbounded, dynamic -
    {
        using C = DContainerClass<std::set<int>>;
        D_CT_CHECK(( (C::enforces_uniqueness) &&
                     (!C::allows_duplicates) ));
        D_CT_CHECK(( (C::is_unbounded) &&
                     (!C::is_bounded) ));
        D_CT_CHECK(( (!C::is_static_storage) &&
                     (C::is_dynamic_storage) ));
        D_CT_CHECK(( (C::is_fundamental) &&
                     (!C::is_underlying) ));
        D_CT_CHECK( (C::has_reverse_iteration) );
    }

    //   - DEmptyCt: a compile-time container whose siting is not legible (no
    // inline aggregate, no allocator): the axes are independent -
    {
        using C = DContainerClass<DEmptyCt>;
        D_CT_CHECK( (C::is_compile_time) );
        D_CT_CHECK(( (!C::is_dynamic_storage) &&
                     (!C::is_static_storage) ));
        D_CT_CHECK( (C::is_unbounded) );
        D_CT_CHECK( (C::is_fundamental) );
        D_CT_CHECK(( (C::allows_duplicates) &&
                     (!C::enforces_uniqueness) ));
        D_CT_CHECK( (!C::has_reverse_iteration) );
    }

    // - adaptor: underlying, NOT fundamental -
    {
        using C = DContainerClass<DAdaptor>;
        D_CT_CHECK(( (C::is_underlying) &&
                     (!C::is_fundamental) ));
        // it delegates its storage: no allocator or reserve of its own
        D_CT_CHECK( (!C::is_dynamic_storage) );
        D_CT_CHECK( (C::is_unbounded) );
        D_CT_CHECK( (C::allows_duplicates) );
    }

    // - std::forward_list<int>: dynamic (its allocator); no reverse iteration -
    {
        using C = DContainerClass<std::forward_list<int>>;
        D_CT_CHECK(( (!C::is_static_storage) &&
                     (C::is_dynamic_storage) ));
        D_CT_CHECK( (!C::has_reverse_iteration) );
        D_CT_CHECK( (C::is_unbounded) );
        D_CT_CHECK( (C::is_fundamental) );
        D_CT_CHECK(( (C::allows_duplicates) &&
                     (!C::enforces_uniqueness) ));
    }

    return _ct_ok;
}

// tests_container_variable_templates
//   the `_v` companions agree with their `::value` forms.  Gated on inline-
//   variable support exactly as the header emits them.
bool
tests_container_variable_templates()
{
    bool _ct_ok = true;

#if D_ENV_CPP_FEATURE_LANG_INLINE_VARIABLES

    // method-detection companions
    D_CT_CHECK( (has_size_accessor_v<std::vector<int>> ==
                 has_size_accessor<std::vector<int>>::value) );
    D_CT_CHECK( (has_data_method_v<std::vector<int>>) );
    D_CT_CHECK( (!has_size_accessor_v<std::forward_list<int>>) );

    // constexpr / shape companions
    D_CT_CHECK( (has_constexpr_size_v<std::array<int, 4>> ==
                 has_constexpr_size<std::array<int, 4>>::value) );
    D_CT_CHECK( (has_fixed_size_v<DFixed4>) );
    D_CT_CHECK( (has_bounded_capacity_v<DBoundedCap>) );
    D_CT_CHECK( (!has_bounded_minimum_v<DFixed4>) );

    // array companions
    D_CT_CHECK( (is_c_array_v<int[4]> == is_c_array<int[4]>::value) );
    D_CT_CHECK( (is_std_array_v<std::array<int, 4>>) );

    // lifetime companions
    D_CT_CHECK( (is_compile_time_container_v<DEmptyCt> ==
                 is_compile_time_container<DEmptyCt>::value) );
    D_CT_CHECK( (is_not_compile_time_container_v<std::vector<int>>) );

    // bounds companions
    D_CT_CHECK( (is_lower_bounded_v<DMin5>) );
    D_CT_CHECK( (is_upper_bounded_v<std::array<int, 4>>) );
    D_CT_CHECK( (is_unbounded_v<std::deque<int>> ==
                 is_unbounded<std::deque<int>>::value) );
    D_CT_CHECK( (is_interval_bounded_v<std::array<int, 4>>) );

    // storage companions
    D_CT_CHECK( (is_static_storage_container_v<DFixed4> ==
                 is_static_storage_container<DFixed4>::value) );
    D_CT_CHECK( (is_dynamic_storage_container_v<std::vector<int>>) );

    // uniqueness / multiplicity companions
    D_CT_CHECK( (enforces_uniqueness_v<std::set<int>>) );
    D_CT_CHECK( (allows_duplicates_v<std::vector<int>>) );
    D_CT_CHECK( (has_bounded_multiplicity_v<DMultAccessors>) );

    // underlying companions
    D_CT_CHECK( (is_underlying_container_v<DAdaptor>) );
    D_CT_CHECK( (is_fundamental_container_v<std::vector<int>>) );

    // interval-validity companion
    D_CT_CHECK( (!has_valid_size_interval_v<DIntervalsBogus>) );

#endif  // D_ENV_CPP_FEATURE_LANG_INLINE_VARIABLES

    return _ct_ok;
}

NS_END  // testing
NS_END  // djinterp
