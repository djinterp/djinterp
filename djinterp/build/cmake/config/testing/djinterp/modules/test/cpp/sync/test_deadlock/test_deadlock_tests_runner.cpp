/******************************************************************************
* djinterp [tests]                              test_deadlock_tests_runner.cpp
*
*   Thin runner for the test_deadlock suite: options only, then run_module.
*
*
* requires:  C++20
* path:      /build/cmake/config/testing/djinterp/modules/test/cpp/sync/test_deadlock/test_deadlock_tests_runner.cpp
* author(s): Samuel 'teer' Neal-Blim
******************************************************************************/

#define DTEST_SPEC_MODE

// std
#include <string>
// djinterp
#include "test_deadlock_tests.hpp"


int main()
{
    namespace dt = ::djinterp::test;
    namespace tt = ::djinterp::testing;

    dt::DTestOptionSet opts = dt::default_test_options();
    opts.set<dt::DTestOption::document>(dt::test_doc_type::pdf);
    opts.set<dt::DTestOption::output_file>(
        std::string("test_deadlock_tests.pdf"));

    return dt::run_module(
        tt::deadlock_spec(),
        "test_deadlock.hpp unit tests",
        "Deadlock events and reports, the watchdog timer, the lock-order "
        "cycle tracker, and the RAII watchdog scope.",
        opts);
}
