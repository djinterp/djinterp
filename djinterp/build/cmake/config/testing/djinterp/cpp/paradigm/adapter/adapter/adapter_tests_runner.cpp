/*******************************************************************************
* djinterp [paradigm]                                   adapter_tests_runner.cpp
*
*   The entry point for the adapter unit-test suite.  Defining DTEST_SPEC_MODE
* selects the suite header's spec-provider face (declarations + adapter_spec,
* no fixture bodies), so this translation unit contributes main() and the
* section TUs contribute the test bodies.  main() renders the module to a PDF
* via run_module.
*
*
* requires:  C++20
* path:      /build/cmake/config/testing/djinterp/cpp/paradigm/adapter/adapter/adapter_tests_runner.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.09
*                                                            revised: 2026.12.21
*******************************************************************************/
#define DTEST_SPEC_MODE  // the suite header's provider face
// std
#include <string>  // std::string
// djinterp
#include "adapter_tests.hpp"  // djinterp::testing::adapter_spec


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
    opts.set<dt::DTestOption::output_file>(std::string("adapter_tests.pdf"));

    return dt::run_module(tt::adapter_spec(),
                          "djinterp::paradigm::adapter",
                          "Unit tests for the adapter pattern module: "
                          "ownership policies, adaptation traits, the object "
                          "/ class / interface adapters, the function + view "
                          "adapters, the convenience factories, and the C++20 "
                          "concept surface.",
                          opts);
}
