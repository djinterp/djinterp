/*******************************************************************************
* djinterp [option]                              option_builder_tests_runner.cpp
*
*   Entry point for the option_builder.hpp suite.  Defining
* DTEST_SPEC_MODE selects the header's spec-provider face (block-provider
* declarations + option_builder_spec(), no fixtures); this TU contributes
* main() and the section TUs the bodies.  main() only configures options
* and hands option_builder_spec() to run_module - all templating lives in
* test_defaults.hpp.
*
*
* requires:  C++20
* path:      /build/cmake/config/testing/djinterp/cpp/option/option_builder/option_builder_tests_runner.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.08
*                                                            revised: 2026.12.22
*******************************************************************************/

#define DTEST_SPEC_MODE  // the suite header's provider face

// std
#include <string>  // std::string
// djinterp
#include "option_builder_tests.hpp"  // djinterp::testing::option_builder_spec


int main()
{
    namespace dt = ::djinterp::test;
    namespace tt = ::djinterp::testing;

    dt::DTestOptionSet opts = dt::default_test_options();
    opts.set<dt::DTestOption::document>(dt::test_doc_type::pdf);
    opts.set<dt::DTestOption::output_file>(
        std::string("option_builder_tests.pdf"));

    return dt::run_module(
        tt::option_builder_spec(),
        "djinterp option_builder unit tests",
        "chunk wrapper + tuple lift + flat-schema pipeline",
        opts);
}
