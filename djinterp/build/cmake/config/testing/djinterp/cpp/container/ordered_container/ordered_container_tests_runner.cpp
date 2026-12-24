/*******************************************************************************
* djinterp [container]                        ordered_container_tests_runner.cpp
*
*   Thin runner for the ordered_container suite.  It defines DTEST_SPEC_MODE so
* the suite header presents its spec provider, builds a default option set, and
* hands the spec to run_module.  It contains no per-test logic and no report
* formatting - swapping the output face is a one-line options change.
*
*
* requires:  C++20
* path:      /build/cmake/config/testing/djinterp/cpp/container/ordered_container/ordered_container_tests_runner.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.15
*                                                            revised: 2026.12.29
*******************************************************************************/
#define DTEST_SPEC_MODE  // the suite header shows its spec provider

// std
#include <string>  // std::string
// djinterp
#include "ordered_container_tests.hpp"  // the suite, via INCLUDES (tests dir)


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
    //       std::string("ordered_container_tests.pdf"));

    return dt::run_module(
        tt::ordered_container_spec(),
        "ordered_container.hpp unit tests",
        "The ORDER axis: positional identity, ordered_base, order algorithms",
        opts);
}
