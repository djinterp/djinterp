/******************************************************************************
* djinterp [test]                       optionator_tests_runner.cpp
*
*   Entry point for the optionator.hpp suite.  Defining DTEST_SPEC_MODE
* selects the header's spec-provider face (block-provider declarations +
* optionator_spec(), no fixtures); this TU contributes main() and the
* section TUs the bodies.  main() only configures options and hands
* optionator_spec() to run_module - all templating lives in
* test_defaults.hpp.
*
*
* requires:  C++20
* path:      /build/cmake/config/testing/djinterp/cpp/option/optionator/optionator_tests_runner.cpp
* author(s): Samuel 'teer' Neal-Blim
******************************************************************************/

#define DTEST_SPEC_MODE                    // suite exposes its spec provider, not fixtures

// std
#include <string>
// djinterp
#include "optionator_tests.hpp"


int main()
{
    namespace dt = ::djinterp::test;
    namespace tt = ::djinterp::testing;

    dt::DTestOptionSet opts = dt::default_test_options();
    opts.set<dt::DTestOption::document>(dt::test_doc_type::pdf);
    opts.set<dt::DTestOption::output_file>(std::string("optionator_tests.pdf"));

    return dt::run_module(
        tt::optionator_spec(),
        "djinterp optionator<> unit tests",
        "configurable stages, descriptors, pipeline internals, operator| assembly, and identification traits",
        opts);
}
