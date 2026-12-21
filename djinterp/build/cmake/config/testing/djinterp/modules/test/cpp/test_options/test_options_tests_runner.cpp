/******************************************************************************
* djinterp [test]                     test_options_tests_runner.cpp
*
*   The entry point for the test_options unit-test suite.  Defining
* DTEST_SPEC_MODE selects the suite header's spec-provider face (declarations +
* options_spec, no fixture bodies), so this translation unit contributes main()
* and the section TUs contribute the test bodies.  main() renders the module to
* a PDF via run_module.
*
*
* requires:  C++20
* path:      /build/cmake/config/testing/djinterp/modules/test/cpp/test_options/test_options_tests_runner.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                       created: 2026.07.06
******************************************************************************/

#define DTEST_SPEC_MODE

#include <string>

#include "../../../../../../../../../tests/djinterp/modules/test/cpp/test_options_tests.hpp"


int main()
{
    namespace dt = ::djinterp::test;
    namespace tt = ::djinterp::testing;

    dt::DTestOptionSet opts = dt::default_test_options();
    opts.set<dt::DTestOption::document>(dt::test_doc_type::pdf);
    opts.set<dt::DTestOption::output_file>(std::string("test_options_tests.pdf"));

    return dt::run_module(
        tt::options_spec(),
        "djinterp::test::test_options",
        "Unit tests for the option subframework: value enums + test_sink algebra, "
        "the predicate IR, DTestRoute + resolve, and the option-set accessors.",
        opts);
}
