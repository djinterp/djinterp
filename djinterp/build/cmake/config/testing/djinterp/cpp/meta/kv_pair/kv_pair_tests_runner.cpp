/*******************************************************************************
* djinterp [meta]                                       kv_pair_tests_runner.cpp
*
*   The runner for kv_pair.hpp's suite: it selects the suite header's spec face
* (DTEST_SPEC_MODE) and hands the spec to run_module, which runs the tests and
* reports them (docs/djinterp_testing.html, section 5).
*
*
* requires:  C++20
* path:      /build/cmake/config/testing/djinterp/cpp/meta/kv_pair/kv_pair_tests_runner.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.25
*                                                            revised: 2026.12.29
*******************************************************************************/
#define DTEST_SPEC_MODE  // the suite header shows its spec provider

// std
#include <string>  // std::string
// djinterp
#include "kv_pair_tests.hpp"  // the suite, via INCLUDES (tests dir)


/*
main
  The runner: the default options and the suite's spec, to run_module.
*/
int
main()
{
    namespace dt = ::djinterp::test;
    namespace tt = ::djinterp::testing;

    dt::DTestOptionSet opts = dt::default_test_options();
    opts.set<dt::DTestOption::document>(dt::test_doc_type::pdf);
    opts.set<dt::DTestOption::output_file>(std::string("kv_pair_tests.pdf"));

    return dt::run_module(
        tt::kv_pair_spec(),
        "kv_pair.hpp unit tests",
        "The minimal key-value pair: construction, make_kv, and key-only "
        "comparison.",
        opts);
}
