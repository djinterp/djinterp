/*******************************************************************************
* djinterp [container]                         sorted_container_tests_runner.cpp
*
*   Thin runner for the sorted_container suite: defines DTEST_SPEC_MODE,
* includes the suite header, builds a default option set, and hands the spec to
* run_module.  No per-test logic, no report formatting.
*
*
* requires:  C++20
* path:      /build/cmake/config/testing/djinterp/cpp/container/sorted_container/sorted_container_tests_runner.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.15
*                                                            revised: 2026.12.29
*******************************************************************************/
#define DTEST_SPEC_MODE  // the suite header shows its spec provider

// std
#include <string>  // std::string
// djinterp
#include "sorted_container_tests.hpp"  // the suite, via INCLUDES (tests dir)


/*
main
  The runner: the default options and the suite's spec, to run_module.
*/
int
main()
{
    namespace dt = ::djinterp::test;
    namespace tt = ::djinterp::testing;

    dt::DTestOptionSet opts = dt::default_test_options();

    // console (txt) by default so the runner builds without the PDF pipeline.
    // To emit a PDF as well, uncomment the two lines below:
    //   opts.set<dt::DTestOption::document>(dt::test_doc_type::pdf);
    //   opts.set<dt::DTestOption::output_file>(
    //       std::string("sorted_container_tests.pdf"));

    return dt::run_module(
        tt::sorted_container_spec(),
        "sorted_container.hpp unit tests",
        "The SORTEDNESS axis: is_sorted_range and its ordered-only gate",
        opts);
}
