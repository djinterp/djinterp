/*******************************************************************************
* djinterp [utility]                              color_cie_lab_tests_runner.cpp
*
*   Test runner for the color_cie_lab suite.  Compiled with DTEST_SPEC_MODE
* defined, so the suite header presents its spec face: the section translation
* units supply the test bodies, and this file supplies main().
*
*   Build via the sibling CMakeLists.txt, which globs the section TUs and
* links them against this runner:
*
*       cmake --build . --target color_cie_lab_tests
*       ./color_cie_lab_tests
*
*
* requires:  C++20
* path:      /build/cmake/config/testing/djinterp/cpp/util/color/color_cie_lab/color_cie_lab_tests_runner.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.19
*                                                            revised: 2026.12.21
*******************************************************************************/

#define DTEST_SPEC_MODE 1

// std
#include <string>  // std::string
// djinterp
#include "color_cie_lab_tests.hpp"  // the suite's spec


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
        std::string("color_cie_lab_tests.pdf"));

    return dt::run_module(
        tt::color_cie_lab_spec(),
        "color_cie_lab",
        "The CIE XYZ tristimulus hub and the L*a*b* perceptual space",
        opts);
}
