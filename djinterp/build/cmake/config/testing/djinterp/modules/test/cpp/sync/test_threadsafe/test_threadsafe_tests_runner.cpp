/******************************************************************************
* djinterp [tests]                            test_threadsafe_tests_runner.cpp
*
*   Thin runner for the test_threadsafe umbrella suite: options only, then
* run_module.
*
*
* requires:  C++20
* path:      /build/cmake/config/testing/djinterp/modules/test/cpp/sync/test_threadsafe/test_threadsafe_tests_runner.cpp
* author(s): Samuel 'teer' Neal-Blim
******************************************************************************/

#define DTEST_SPEC_MODE

// std
#include <string>
// djinterp
#include "test_threadsafe_tests.hpp"


int main()
{
    namespace dt = ::djinterp::test;
    namespace tt = ::djinterp::testing;

    dt::DTestOptionSet opts = dt::default_test_options();
    opts.set<dt::DTestOption::document>(dt::test_doc_type::pdf);
    opts.set<dt::DTestOption::output_file>(
        std::string("test_threadsafe_tests.pdf"));

    return dt::run_module(
        tt::threadsafe_spec(),
        "test_threadsafe.hpp unit tests",
        "Umbrella reachability, the folded trait surface, the production "
        "threadsafe types, and cross-module integration.",
        opts);
}
