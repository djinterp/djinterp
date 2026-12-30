/*******************************************************************************
* djinterp [option]                               option_record_tests_runner.cpp
*
*   The runner of the option_record.hpp suite: its module, run by DTest, whose
* answer is the exit status.
*
*
* requires:  C++17 <--> C++26
* path:      /build/cmake/config/testing/djinterp/cpp/option/option_record/option_record_tests_runner.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.29
*                                                            revised: 2026.12.29
*******************************************************************************/
// std
#include <string>  // std::string
// djinterp
#include "option_record_tests.hpp"  // djinterp::testing::option_record_spec


/*
main
  Runs the module; the exit status is 0 when every test passed.
*/
int
main()
{
    namespace dt = ::djinterp::test;

    dt::DTestOptionSet opts = dt::default_test_options();

    opts.set<dt::DTestOption::document>(dt::test_doc_type::pdf);
    opts.set<dt::DTestOption::output_file>(
        std::string("option_record_tests.pdf"));

    return dt::run_module(::djinterp::testing::option_record_spec(),
                          "djinterp option_record unit tests",
                          "a record made at run time, and the cascade",
                          opts);
}
