/*******************************************************************************
* djinterp [container]              write_only_container_traits_tests_runner.cpp
*
*   The runner for write_only_container_traits.hpp's suite: it selects the suite header's spec
* face (DTEST_SPEC_MODE) and hands the spec to run_module, which runs the
* tests and reports them (docs/djinterp_testing.html, section 5).
*
*
* requires:  C++20
* path:      /build/cmake/config/testing/djinterp/cpp/container/traits/write_only_container_traits/write_only_container_traits_tests_runner.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.15
*                                                            revised: 2026.12.29
*******************************************************************************/
#define DTEST_SPEC_MODE  // the suite header shows its spec provider

// std
#include <string>  // std::string
// djinterp
#include "write_only_container_traits_tests.hpp"  // via INCLUDES (tests dir)


/*
main
  The runner: the default options, a PDF report, and the module.
*/
int
main()
{
    namespace dt = ::djinterp::test;
    namespace tt = ::djinterp::testing;

    dt::DTestOptionSet opts = dt::default_test_options();

    opts.set<dt::DTestOption::document>(dt::test_doc_type::pdf);
    opts.set<dt::DTestOption::output_file>(
        std::string("write_only_container_traits_tests.pdf"));

    return dt::run_module(
        tt::write_only_container_traits_spec(),
        "write_only_container_traits.hpp unit tests",
        "is_write_only_container, true iff a handle to the type grants "
        "mutation but NOT observation of...",
        opts);
}
