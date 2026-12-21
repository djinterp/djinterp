/******************************************************************************
* djinterp [tests]                                  test_race_tests_runner.cpp
*
*   Thin runner for the test_race suite: options only, then run_module.
*
*
* requires:  C++20
* path:      /build/cmake/config/testing/djinterp/modules/test/cpp/sync/test_race/test_race_tests_runner.cpp
* author(s): Samuel 'teer' Neal-Blim
******************************************************************************/

#define DTEST_SPEC_MODE

// std
#include <string>
// djinterp
#include "test_race_tests.hpp"


int main()
{
    namespace dt = ::djinterp::test;
    namespace tt = ::djinterp::testing;

    dt::DTestOptionSet opts = dt::default_test_options();
    opts.set<dt::DTestOption::document>(dt::test_doc_type::pdf);
    opts.set<dt::DTestOption::output_file>(
        std::string("test_race_tests.pdf"));

    return dt::run_module(
        tt::race_spec(),
        "test_race.hpp unit tests",
        "Race probe, atomicity observer, linearization log, and the "
        "sequential-consistency checker.",
        opts);
}
