/*******************************************************************************
* djinterp [paradigm]                                   visitor_tests_runner.cpp
*
*   Entry point for the visitor pattern unit-test module.  Defines DTEST_SPEC_MODE
* so the suite header compiles its visitor_spec() provider, builds the default
* option set, requests a PDF report, and hands the module spec to run_module.  The
* section translation units supply the predicate bodies the spec's entries
* reference.
*
*   The spec is dialect-INDEPENDENT: the variant and concept blocks are always
* present, and their predicates stand down and report success where the feature is
* absent.  So this runner needs no conditional wiring, and the test count is the
* same at every language level the module supports.
*
*
* requires:  C++20
* path:      /build/cmake/config/testing/djinterp/cpp/paradigm/visitor/visitor/visitor_tests_runner.cpp
* link(s):   TBA
* author(s): Sam 'teer' Neal-Blim                            created: 2026.07.11
*                                                            revised: 2026.12.21
*******************************************************************************/
#define DTEST_SPEC_MODE  // the suite header's provider face
// std
#include <string>  // std::string
// djinterp
#include "visitor_tests.hpp"  // djinterp::testing::visitor_spec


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
    opts.set<dt::DTestOption::output_file>(std::string("visitor_tests.pdf"));

    return dt::run_module(tt::visitor_spec(),
                          "djinterp::patterns::visitor",
                          "Visitor pattern unit tests: classic, acyclic, "
                          "static and variant dispatch",
                          opts);
}
