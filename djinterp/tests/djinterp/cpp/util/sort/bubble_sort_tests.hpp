/*******************************************************************************
* djinterp [utility]                                       bubble_sort_tests.hpp
*
*   unit-test suite for bubble_sort.hpp.
* Declares every tests_bubble_sort_* predicate and the small adapters the
* suite's translation units share.
*
*   sections (one .cpp each):
*     bubble_sort_tests_primitives.cpp  bubble_compare_exchange / bubble_pass
*                                       - the strict exchange and the pass
*                                       that reports its last exchange
*     bubble_sort_tests_apply.cpp       internal::bubble_sort_apply - the
*                                       driver, its early exit, and its
*                                       shrinking boundary
*     bubble_sort_tests_entry.cpp       the public bubble_sort /
*                                       bubble_sort_ordered entry points
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/util/sort/bubble_sort_tests.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.19
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  ADAPTERS
    --------
2.  UNIT TESTS
    ----------
*/

#ifndef DJINTERP_TESTS_BUBBLE_SORT_TESTS_
#define DJINTERP_TESTS_BUBBLE_SORT_TESTS_ 1

// std
#include <cstddef>     // std::size_t, std::ptrdiff_t
#include <functional>  // std::less, std::greater
#include <vector>      // std::vector
// djinterp
//   core is ALWAYS first and unconditional - NS_* / D_* qualifiers and the
// language gates are needed by both faces of this header.
#include "../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#ifndef DTEST_SPEC_MODE
#include "../../../../../inc/djinterp/cpp/util/sort/bubble_sort.hpp"  // bubble_sort
// djinterp [test]
#include "./sort_support.hpp"  // DKeyedValue, keyed_value_less
#endif  // !DTEST_SPEC_MODE
#ifdef DTEST_SPEC_MODE
#include "../../../../../inc/djinterp/modules/test/cpp/test_defaults.hpp"  // spec, run_module
#endif  // DTEST_SPEC_MODE

NS_DJINTERP

//   djinterp::test has to be NAMEABLE in both faces: normal mode does not pull
// in test_defaults.hpp, so the namespace is declared here before it is aliased.
NS_TEST
NS_END  // test

NS_TESTING

//   dt names the entities under test (djinterp::test).  Declared
// UNCONDITIONALLY: the spec provider below needs dt::DModuleSpec too.
namespace dt = ::djinterp::test;

#ifndef DTEST_SPEC_MODE   // fixtures - normal mode only


//==============================================================================
// 1.  ADAPTERS
//==============================================================================
//   The battery drivers call their DSorter as DSorter(begin, end), so each
// entry point under test is presented through a two-argument adapter.  These
// are ordinary free functions rather than lambdas so a plain function pointer
// can be handed to the driver templates.

// bubble_apply_ints
//   helper: the internal driver over vector<int> iterators, ascending.
inline
void
bubble_apply_ints(
    std::vector<int>::iterator _first,
    std::vector<int>::iterator _last
)
{
    ::djinterp::internal::bubble_sort_apply(_first,
                                            _last,
                                            std::less<int>());

    return;
}

// bubble_sort_ints
//   helper: the two-argument public entry point over vector<int>.
inline
void
bubble_sort_ints(
    std::vector<int>::iterator _first,
    std::vector<int>::iterator _last
)
{
    bubble_sort(_first,
                _last);

    return;
}

// bubble_sort_ints_descending
//   helper: the three-argument public entry point under std::greater<int>.
inline
void
bubble_sort_ints_descending(
    std::vector<int>::iterator _first,
    std::vector<int>::iterator _last
)
{
    bubble_sort(_first,
                _last,
                std::greater<int>());

    return;
}

// bubble_sort_ints_raw
//   helper: the public entry point over raw pointers.
inline
void
bubble_sort_ints_raw(
    int* _first,
    int* _last
)
{
    bubble_sort(_first,
                _last);

    return;
}

// bubble_sort_keyed
//   helper: the public entry point under the key-only comparator, so that
// stability is observable.
inline
void
bubble_sort_keyed(
    std::vector<DKeyedValue>::iterator _first,
    std::vector<DKeyedValue>::iterator _last
)
{
    bubble_sort(_first,
                _last,
                keyed_value_less());

    return;
}

//   bubble_sort_ordered declares its fourth parameter as `bool` but passes it
// to DOrderComparator, which takes a sort_order: the template cannot be
// instantiated.  The probe detects that without naming the call directly.
D_TESTS_SORT_ORDERED_PROBE(bubble,
                           ::djinterp::bubble_sort_ordered)


//==============================================================================
// 2.  UNIT TESTS
//==============================================================================

#endif  // !DTEST_SPEC_MODE  (fixtures)

// primitives - bubble_compare_exchange / bubble_pass
bool
tests_bubble_sort_compare_exchange_is_strict();

bool
tests_bubble_sort_pass_reports_last_exchange();

bool
tests_bubble_sort_pass_degenerate_runs();

bool
tests_bubble_sort_pass_bound_invariant();

// apply - internal::bubble_sort_apply
bool
tests_bubble_sort_apply_degenerate_ranges();

bool
tests_bubble_sort_apply_ordering_battery();

bool
tests_bubble_sort_apply_early_exit();

bool
tests_bubble_sort_apply_shrinking_boundary();

bool
tests_bubble_sort_apply_exchange_traffic();

// entry - bubble_sort / bubble_sort_ordered
bool
tests_bubble_sort_entry_comparator();

bool
tests_bubble_sort_entry_default();

bool
tests_bubble_sort_entry_ordered();

bool
tests_bubble_sort_entry_stability();

bool
tests_bubble_sort_entry_pointer_iterators();

#ifdef DTEST_SPEC_MODE

// bubble_sort_primitives_block
//   provider: the "primitives" block of bubble_sort_spec.
inline
dt::DBlockSpec bubble_sort_primitives_block()
{
    return dt::DBlockSpec
    {
        "primitives",
        "bubble_compare_exchange / bubble_pass",
        {
            {
                "bubble_sort_compare_exchange_is_strict",
                "compare-exchange is strict",
                &tests_bubble_sort_compare_exchange_is_strict
            },
            {
                "bubble_sort_pass_reports_last_exchange",
                "pass reports its last exchange",
                &tests_bubble_sort_pass_reports_last_exchange
            },
            {
                "bubble_sort_pass_degenerate_runs",
                "pass over degenerate runs",
                &tests_bubble_sort_pass_degenerate_runs
            },
            {
                "bubble_sort_pass_bound_invariant",
                "pass bound invariant",
                &tests_bubble_sort_pass_bound_invariant
            }
        }
    };
}

// bubble_sort_apply_block
//   provider: the "apply" block of bubble_sort_spec.
inline
dt::DBlockSpec bubble_sort_apply_block()
{
    return dt::DBlockSpec
    {
        "apply",
        "internal::bubble_sort_apply",
        {
            {
                "bubble_sort_apply_degenerate_ranges",
                "degenerate ranges",
                &tests_bubble_sort_apply_degenerate_ranges
            },
            {
                "bubble_sort_apply_ordering_battery",
                "ordering battery",
                &tests_bubble_sort_apply_ordering_battery
            },
            {
                "bubble_sort_apply_early_exit",
                "early exit",
                &tests_bubble_sort_apply_early_exit
            },
            {
                "bubble_sort_apply_shrinking_boundary",
                "shrinking boundary",
                &tests_bubble_sort_apply_shrinking_boundary
            },
            {
                "bubble_sort_apply_exchange_traffic",
                "exchange traffic",
                &tests_bubble_sort_apply_exchange_traffic
            }
        }
    };
}

// bubble_sort_entry_block
//   provider: the "entry" block of bubble_sort_spec.
inline
dt::DBlockSpec bubble_sort_entry_block()
{
    return dt::DBlockSpec
    {
        "entry",
        "bubble_sort / bubble_sort_ordered",
        {
            {
                "bubble_sort_entry_comparator",
                "comparator",
                &tests_bubble_sort_entry_comparator
            },
            {
                "bubble_sort_entry_default",
                "default",
                &tests_bubble_sort_entry_default
            },
            {
                "bubble_sort_entry_ordered",
                "ordered",
                &tests_bubble_sort_entry_ordered
            },
            {
                "bubble_sort_entry_stability",
                "stability",
                &tests_bubble_sort_entry_stability
            },
            {
                "bubble_sort_entry_pointer_iterators",
                "pointer iterators",
                &tests_bubble_sort_entry_pointer_iterators
            }
        }
    };
}

// bubble_sort_spec
//   provider: the module spec for this suite, handed to run_module by
// bubble_sort_tests_runner.cpp.
inline
dt::DModuleSpec bubble_sort_spec()
{
    return dt::DModuleSpec
    {
        "bubble_sort.hpp",
        "bubble sort: the compare-exchange and pass primitives, the internal "
        "driver with its early exit and shrinking boundary, and the public "
        "entry points.",
        {
            bubble_sort_primitives_block(),
            bubble_sort_apply_block(),
            bubble_sort_entry_block()
        }
    };
}

#endif  // DTEST_SPEC_MODE

NS_END  // testing
NS_END  // djinterp


#endif  // DJINTERP_TESTS_BUBBLE_SORT_TESTS_
