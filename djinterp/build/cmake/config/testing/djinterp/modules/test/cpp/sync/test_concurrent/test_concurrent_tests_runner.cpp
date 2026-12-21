/******************************************************************************
* djinterp [tests]                            test_concurrent_tests_runner.cpp
*
*   Thin runner for the test_concurrent suite: options only, then run_module.
*
*
* requires:  C++20
* path:      /build/cmake/config/testing/djinterp/modules/test/cpp/sync/test_concurrent/test_concurrent_tests_runner.cpp
* author(s): Samuel 'teer' Neal-Blim
******************************************************************************/

#define DTEST_SPEC_MODE

// std
#include <string>
// djinterp
#include "test_concurrent_tests.hpp"


int main()
{
    namespace dt = ::djinterp::test;
    namespace tt = ::djinterp::testing;

    dt::DTestOptionSet opts = dt::default_test_options();
    opts.set<dt::DTestOption::document>(dt::test_doc_type::pdf);
    opts.set<dt::DTestOption::output_file>(
        std::string("test_concurrent_tests.pdf"));

    return dt::run_module(
        tt::concurrent_spec(),
        "test_concurrent.hpp unit tests",
        "Run reports, the concurrent runner, execution patterns, and the "
        "barrier-separated phase pipeline.",
        opts);
}
