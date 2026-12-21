/******************************************************************************
* djinterp [test]                      option_diff_tests_runner.cpp
*
*   Entry point for the option_diff.hpp suite.  Defining DTEST_SPEC_MODE
* selects the header's spec-provider face (block-provider declarations +
* option_diff_spec(), no fixtures); this TU contributes main() and the
* section TUs the bodies.  main() only configures options and hands
* option_diff_spec() to run_module - all templating lives in
* test_defaults.hpp.
*
*
* requires:  C++20
* path:      /build/cmake/config/testing/djinterp/cpp/option/option_diff/option_diff_tests_runner.cpp
* author(s): Samuel 'teer' Neal-Blim
******************************************************************************/

#define DTEST_SPEC_MODE                    // suite exposes its spec provider, not fixtures

// std
#include <string>
// djinterp
#include "option_diff_tests.hpp"


int main()
{
    namespace dt = ::djinterp::test;
    namespace tt = ::djinterp::testing;

    dt::DTestOptionSet opts = dt::default_test_options();
    opts.set<dt::DTestOption::document>(dt::test_doc_type::pdf);
    opts.set<dt::DTestOption::output_file>(std::string("option_diff_tests.pdf"));

    return dt::run_module(
        tt::option_diff_spec(),
        "djinterp option_diff<> unit tests",
        "compile-time traits + runtime functions: keys, values, summary, merge",
        opts);
}
