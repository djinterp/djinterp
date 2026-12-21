/*******************************************************************************
* djinterp [paradigm]                                   memento_tests_runner.cpp
*
*   Entry point for the memento pattern unit-test module. Defines
* DTEST_SPEC_MODE so the suite header compiles its memento_spec() provider,
* builds the default option set, requests a PDF report, and hands the module
* spec to run_module. The section translation units supply the predicate bodies
* the spec's entries reference.
*
*
* requires:  C++20
* path:      /build/cmake/config/testing/djinterp/cpp/paradigm/momento/momento/memento_tests_runner.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.10
*                                                            revised: 2026.12.21
*******************************************************************************/
#define DTEST_SPEC_MODE  // the suite header's provider face
// std
#include <string>  // std::string
// djinterp
#include "memento_tests.hpp"  // djinterp::testing::memento_spec


/*
main
  The runner: the suite's spec, its report written as a PDF.
*/
int
main()
{
    namespace dt = ::djinterp::test;
    namespace tt = ::djinterp::testing;

    dt::DTestOptionSet opts = dt::default_test_options();
    opts.set<dt::DTestOption::document>(dt::test_doc_type::pdf);
    opts.set<dt::DTestOption::output_file>(std::string("memento_tests.pdf"));

    return dt::run_module(tt::memento_spec(),
                          "djinterp::paradigm::memento",
                          "Memento pattern module unit tests",
                          opts);
}
