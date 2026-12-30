/*******************************************************************************
* djinterp [utility]                                sort_common_tests_runner.cpp
*
*   main() for the sort_common_tests executable.  Defines DTEST_SPEC_MODE so
* the suite header presents its spec-provider face (no fixtures compiled
* here), builds the option set, and hands the spec to run_module.
*
*
* requires:  C++20
* path:      /build/cmake/config/testing/djinterp/cpp/util/sort/sort_common/sort_common_tests_runner.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.22
*                                                            revised: 2026.12.29
*******************************************************************************/

#define DTEST_SPEC_MODE   // suite exposes its spec provider, not its fixtures

// std
#include <string>  // std::string
// djinterp
#include "sort_common_tests.hpp"  // the suite's spec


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
        std::string("sort_common_tests.pdf"));

    return dt::run_module(
        tt::sort_common_spec(),
        "sort_common.hpp unit tests",
        "shared vocabulary: DSortOrder, internal::DOrderComparator and "
        "the comparator algebra seam",
        opts);
}
