/******************************************************************************
* djinterp [tests]                                test_stress_tests_runner.cpp
*
*   Thin runner for the test_stress suite: options only, then run_module.
*
*
* requires:  C++20
* path:      /build/cmake/config/testing/djinterp/modules/test/cpp/sync/test_stress/test_stress_tests_runner.cpp
* author(s): Samuel 'teer' Neal-Blim
******************************************************************************/

#define DTEST_SPEC_MODE

// std
#include <string>
// djinterp
#include "test_stress_tests.hpp"


int main()
{
    namespace dt = ::djinterp::test;
    namespace tt = ::djinterp::testing;

    dt::DTestOptionSet opts = dt::default_test_options();
    opts.set<dt::DTestOption::document>(dt::test_doc_type::pdf);
    opts.set<dt::DTestOption::output_file>(
        std::string("test_stress_tests.pdf"));

    return dt::run_module(
        tt::stress_spec(),
        "test_stress.hpp unit tests",
        "Stress reporting, fixed-iteration and timed runners, the operation "
        "descriptor, and the weighted chaos runner.",
        opts);
}
