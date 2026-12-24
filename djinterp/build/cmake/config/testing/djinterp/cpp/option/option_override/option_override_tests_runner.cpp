/*******************************************************************************
* djinterp [option]                             option_override_tests_runner.cpp
*
*   Entry point for the option_override.hpp suite.  Defining
* DTEST_SPEC_MODE selects the header's spec-provider face (block-provider
* declarations + option_override_spec(), no fixtures); this TU contributes
* main() and the section TUs the bodies.  main() only configures options
* and hands option_override_spec() to run_module - all templating lives in
* test_defaults.hpp.
*
*
* requires:  C++20
* path:      /build/cmake/config/testing/djinterp/cpp/option/option_override/option_override_tests_runner.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.08
*                                                            revised: 2026.12.22
*******************************************************************************/

#define DTEST_SPEC_MODE  // the suite header's provider face

// std
#include <string>  // std::string
// djinterp
#include "option_override_tests.hpp"  // djinterp::testing::option_override_spec


int main()
{
    namespace dt = ::djinterp::test;
    namespace tt = ::djinterp::testing;

    dt::DTestOptionSet opts = dt::default_test_options();
    opts.set<dt::DTestOption::document>(dt::test_doc_type::pdf);
    opts.set<dt::DTestOption::output_file>(
        std::string("option_override_tests.pdf"));

    return dt::run_module(
        tt::option_override_spec(),
        "djinterp option_override<> unit tests",
        "engine + merge + lazy SFINAE + policies (C++20)",
        opts);
}
