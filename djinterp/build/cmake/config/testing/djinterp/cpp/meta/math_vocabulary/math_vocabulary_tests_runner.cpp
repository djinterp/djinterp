/*******************************************************************************
* djinterp [meta]                               math_vocabulary_tests_runner.cpp
*
*   The runner for math_vocabulary_tests.hpp: its spec, run as one module.
*
*
* requires:  C++20
* path:      /build/cmake/config/testing/djinterp/cpp/meta/math_vocabulary/math_vocabulary_tests_runner.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.23
*                                                            revised: 2026.12.28
*******************************************************************************/
#define DTEST_SPEC_MODE  // the suite's spec provider, not its fixtures

// std
#include <string>  // std::string
// djinterp
#include "math_vocabulary_tests.hpp"  // the suite, through INCLUDES


int
main()
{
    namespace dt = ::djinterp::test;
    namespace tt = ::djinterp::testing;

    dt::DTestOptionSet opts = dt::default_test_options();
    opts.set<dt::DTestOption::document>(dt::test_doc_type::pdf);
    opts.set<dt::DTestOption::output_file>(
        std::string("math_vocabulary_tests.pdf"));

    return dt::run_module(
               tt::math_vocabulary_spec(),
               "math_vocabulary.hpp unit tests",
               "The math vocabulary's values, its traits, and its old names in "
               "djinterp::math.",
               opts);
}
