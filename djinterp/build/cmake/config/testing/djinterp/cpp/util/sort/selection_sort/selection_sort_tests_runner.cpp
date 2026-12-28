/*******************************************************************************
* djinterp [utility]                             selection_sort_tests_runner.cpp
*
*   main() for the selection_sort_tests executable.  Defines DTEST_SPEC_MODE
* so the suite header presents its spec-provider face (no fixtures compiled
* here), builds the option set, and hands the spec to run_module.
*
*
* requires:  C++20
* path:      /build/cmake/config/testing/djinterp/cpp/util/sort/selection_sort/selection_sort_tests_runner.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.22
*                                                            revised: 2026.12.23
*******************************************************************************/

#define DTEST_SPEC_MODE   // suite exposes its spec provider, not its fixtures

// std
#include <string>  // std::string
// djinterp
#include "selection_sort_tests.hpp"  // the suite's spec


/*
main
  The runner: the suite's spec, run with its report's options.
*/
int
main()
{
    namespace dt = ::djinterp::test;
    namespace tt = ::djinterp::testing;

    dt::DTestOptionSet opts = dt::default_test_options();

    opts.set<dt::DTestOption::document>(dt::test_doc_type::pdf);
    opts.set<dt::DTestOption::output_file>(
        std::string("selection_sort_tests.pdf"));

    return dt::run_module(
        tt::selection_sort_spec(),
        "selection_sort.hpp unit tests",
        "selection sort: the minimum-scan and pass primitives, the driver "
        "and the entry points",
        opts);
}
