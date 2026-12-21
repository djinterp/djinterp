/*******************************************************************************
* djinterp [utility]                                color_ycbcr_tests_runner.cpp
*
*   Test runner for the color_ycbcr suite.  Compiled with DTEST_SPEC_MODE
* defined, so the suite header presents its spec face: the section translation
* units supply the test bodies, and this file supplies main().
*
*   Build via the sibling CMakeLists.txt, which globs the section TUs and
* links them against this runner:
*
*       cmake --build . --target color_ycbcr_tests
*       ./color_ycbcr_tests
*
*
* requires:  C++20
* path:      /build/cmake/config/testing/djinterp/cpp/util/color/color_ycbcr/color_ycbcr_tests_runner.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.19
*                                                            revised: 2026.12.21
*******************************************************************************/

#define DTEST_SPEC_MODE 1

// std
#include <string>  // std::string
// djinterp
#include "color_ycbcr_tests.hpp"  // the suite's spec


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
        std::string("color_ycbcr_tests.pdf"));

    return dt::run_module(
        tt::color_ycbcr_spec(),
        "color_ycbcr",
        "The YCbCr luma/chroma model (full-range BT.601)",
        opts);
}
