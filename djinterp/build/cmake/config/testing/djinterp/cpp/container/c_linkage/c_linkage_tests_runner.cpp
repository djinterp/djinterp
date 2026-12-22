/*******************************************************************************
* djinterp [container]                                c_linkage_tests_runner.cpp
*
* Runner for the C linkage suite (c_linkage_tests.hpp): defines
* DTEST_SPEC_MODE, takes the suite's spec and hands it to DTest.
*
*
* requires:  C++20
* path:      /build/cmake/config/testing/djinterp/cpp/container/c_linkage/c_linkage_tests_runner.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/
// suite exposes its spec provider, not fixtures
#define DTEST_SPEC_MODE

// std
#include <string>  // std::string
// djinterp
#include "c_linkage_tests.hpp"  // relative to the tests dir via INCLUDES


int main()
{
    namespace dt = ::djinterp::test;
    namespace tt = ::djinterp::testing;

    dt::DTestOptionSet opts = dt::default_test_options();
    opts.set<dt::DTestOption::document>(dt::test_doc_type::pdf);
    opts.set<dt::DTestOption::output_file>(
        std::string("c_linkage_tests.pdf"));

    return dt::run_module(
        tt::c_linkage_spec(),
        "container C linkage tests",
        "container's fifteen C headers, included into C++ without extern "
        "\"C\", link against their C sources.",
        opts);
}
