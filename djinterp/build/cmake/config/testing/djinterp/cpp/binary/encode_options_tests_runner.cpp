/*******************************************************************************
* djinterp [binary]                              encode_options_tests_runner.cpp
*
* The runner for encode_options.hpp's suite.
*   Defining DTEST_SPEC_MODE selects the suite header's spec-provider face (its
* declarations and encode_options_spec(), no fixtures); this unit contributes
* main() and the section units the bodies. main() only configures the options
* and hands encode_options_spec() to run_module - all templating lives in
* test_defaults.hpp.
*
*
* requires:  C++20
* path:      /build/cmake/config/testing/djinterp/cpp/binary/encode_options_tests_runner.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.15
*                                                            revised: 2026.12.21
*******************************************************************************/
#define DTEST_SPEC_MODE  // the suite header's provider face
// std
#include <string>  // std::string
// djinterp
#include "encode_options_tests.hpp"  // djinterp::testing::encode_options_spec


/*
main
  The runner: the suite's spec, its report also written as a PDF.
*/
int
main()
{
    namespace dt = ::djinterp::test;
    namespace tt = ::djinterp::testing;

    dt::DTestOptionSet opts = dt::default_test_options();
    opts.set<dt::DTestOption::document>(dt::test_doc_type::pdf);
    opts.set<dt::DTestOption::output_file>(
        std::string("encode_options_tests.pdf"));

    return dt::run_module(tt::encode_options_spec(),
                          "encode_options.hpp unit tests",
                          "the parameterised encoder: "
                          "enums, writers, leaves, both byte orders",
                          opts);
}
