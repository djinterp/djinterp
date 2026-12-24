/*******************************************************************************
* djinterp [parse]                                   combinator_tests_runner.cpp
*
*   Entry point for the unit tests of the parser combinators. It defines
* DTEST_SPEC_MODE, so that the suite header gives its spec, and hands that to
* run_module; the section units supply the predicates the spec names.
*
*
* requires:  C++20
* path:      /build/cmake/config/testing/djinterp/modules/parse/cpp/parser/combinator_tests_runner.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/
#define DTEST_SPEC_MODE  // the suite header's provider face
// std
#include <string>  // std::string
// djinterp
#include "combinator_tests.hpp"  // djinterp::testing::combinator_spec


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
    opts.set<dt::DTestOption::output_file>(
        std::string("combinator_tests.pdf"));

    return dt::run_module(tt::combinator_spec(),
                          "djinterp::parse",
                          "Parser combinator unit tests",
                          opts);
}
