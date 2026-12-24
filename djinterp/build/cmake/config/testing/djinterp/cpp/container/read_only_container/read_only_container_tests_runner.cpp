/*******************************************************************************
* djinterp [container]                      read_only_container_tests_runner.cpp
*
*   The runner for the read_only_container.hpp suite: a thin main() that
* selects the suite header's provider face, builds a DTestOptionSet, and hands
* the spec to run_module.  It formats nothing itself - run_module drives the
* console report and (per the options below) renders the run's own PDF.
*
*   The module under test is header-only and link-free.  See the BUILD
* PREREQUISITE note in the suite header for the include-path defect the
* harness works around and the CMakeLists does not.
*
*
* requires:  C++20
* path:      /build/cmake/config/testing/djinterp/cpp/container/read_only_container/read_only_container_tests_runner.cpp
* link(s):   TBA
* author(s): DTest contributors                              created: 2026.07.23
*                                                            revised: 2026.12.29
*******************************************************************************/
#define DTEST_SPEC_MODE  // the suite header shows its spec provider

// std
#include <string>  // std::string
// djinterp
#include "read_only_container_tests.hpp"  // the suite, via INCLUDES (tests dir)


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
    opts.set<dt::DTestOption::output_file>(
        std::string("read_only_container_tests.pdf"));

    return dt::run_module(
        tt::read_only_container_spec(),
        "read_only_container.hpp unit tests",
        "the access overlay that holds its container privately and forwards "
        "only the const observation surface, sealed both by the absence of "
        "every mutator and by the constness of what the observers return",
        opts);
}
