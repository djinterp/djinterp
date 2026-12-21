/*******************************************************************************
* djinterp [utility]                              color_convert_tests_runner.cpp
*
*   Test runner for the color_convert suite.  Compiled with DTEST_SPEC_MODE
* defined, so the suite header presents its spec face: the section translation
* units supply the test bodies, and this file supplies main().
*
*   Build via the sibling CMakeLists.txt, which globs the section TUs and
* links them against this runner:
*
*       cmake --build . --target color_convert_tests
*       ./color_convert_tests
*
*
* requires:  C++20
* path:      /build/cmake/config/testing/djinterp/cpp/util/color/color_convert/color_convert_tests_runner.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.19
*                                                            revised: 2026.12.21
*******************************************************************************/

#define DTEST_SPEC_MODE 1

// std
#include <string>  // std::string
// djinterp
#include "color_convert_tests.hpp"  // the suite's spec


// main
//   entry point: hands the module spec to the framework runner, configured to
// emit a PDF report alongside the console summary.
int main()
{
    namespace dt = ::djinterp::test;
    namespace tt = ::djinterp::testing;

    dt::DTestOptionSet opts = dt::default_test_options();

    opts.set<dt::DTestOption::document>(dt::test_doc_type::pdf);
    opts.set<dt::DTestOption::output_file>(
        std::string("color_convert_tests.pdf"));

    return dt::run_module(
        tt::color_convert_spec(),
        "color_convert",
        "The hub-and-spoke conversion graph over the seven color models",
        opts);
}
