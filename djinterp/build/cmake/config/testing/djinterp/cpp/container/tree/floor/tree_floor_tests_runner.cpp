/*******************************************************************************
* djinterp [container]                               tree_floor_tests_runner.cpp
*
*   The runner for tree_floor_tests.hpp: its spec, run as one module.
*
*
* requires:  C++20
* path:      /build/cmake/config/testing/djinterp/cpp/container/tree/floor/tree_floor_tests_runner.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.23
*                                                            revised: 2026.12.28
*******************************************************************************/
#define DTEST_SPEC_MODE  // the suite's spec provider, not its fixtures

// std
#include <string>  // std::string
// djinterp
#include "tree_floor_tests.hpp"  // the suite, through INCLUDES


int
main()
{
    namespace dt = ::djinterp::test;
    namespace tt = ::djinterp::testing;

    dt::DTestOptionSet opts = dt::default_test_options();
    opts.set<dt::DTestOption::document>(dt::test_doc_type::pdf);
    opts.set<dt::DTestOption::output_file>(std::string("tree_floor_tests.pdf"));

    return dt::run_module(
               tt::tree_floor_spec(),
               "container/tree floor unit tests",
               "The arena path helper, the AVL header, and the n-ary trees' "
               "traits and concepts.",
               opts);
}
