/*******************************************************************************
* djinterp [option]                            option_generator_tests_runner.cpp
*
*   Entry point for the option_generator.hpp suite.  Defining
* DTEST_SPEC_MODE selects the header's spec-provider face (block-provider
* declarations + option_generator_spec(), no fixtures); this TU
* contributes main() and the section TUs the bodies.  main() only
* configures options and hands option_generator_spec() to run_module - all
* templating lives in test_defaults.hpp.
*
*
* requires:  C++20
* path:      /build/cmake/config/testing/djinterp/cpp/option/option_generator/option_generator_tests_runner.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.15
*                                                            revised: 2026.12.22
*******************************************************************************/

#define DTEST_SPEC_MODE  // the suite header's provider face

// std
#include <string>  // std::string
// djinterp
#include "option_generator_tests.hpp"  // option_generator_spec


int main()
{
    namespace dt = ::djinterp::test;
    namespace tt = ::djinterp::testing;

    dt::DTestOptionSet opts = dt::default_test_options();
    opts.set<dt::DTestOption::document>(dt::test_doc_type::pdf);
    opts.set<dt::DTestOption::output_file>(
        std::string("option_generator_tests.pdf"));

    return dt::run_module(
        tt::option_generator_spec(),
        "djinterp option_generator<> unit tests",
        "spec carriers, stream parse, emitter, and the make_option_set "
        "front-end",
        opts);
}
