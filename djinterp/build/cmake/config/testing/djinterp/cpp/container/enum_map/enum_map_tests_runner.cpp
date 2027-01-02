/*******************************************************************************
* djinterp [container]                                 enum_map_tests_runner.cpp
*
* Runner for the enum_map suite (enum_map_tests.hpp): defines
* DTEST_SPEC_MODE, takes the suite's spec and hands it to DTest.
*
*
* requires:  C++20
* path:      /build/cmake/config/testing/djinterp/cpp/container/enum_map/enum_map_tests_runner.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.28
*******************************************************************************/
// suite exposes its spec provider, not fixtures
#define DTEST_SPEC_MODE

// std
#include <string>  // std::string
// djinterp
#include "enum_map_tests.hpp"  // relative to the tests dir via INCLUDES


int
main()
{
    namespace dt = ::djinterp::test;
    namespace tt = ::djinterp::testing;

    dt::DTestOptionSet opts = dt::default_test_options();
    opts.set<dt::DTestOption::document>(dt::test_doc_type::pdf);
    opts.set<dt::DTestOption::output_file>(std::string("enum_map_tests.pdf"));

    return dt::run_module(
               tt::enum_map_spec(),
               "container/map/enum_map unit tests",
               "DEnumMap over its default backing: construction, insertion, "
               "operator[], lookup, the stored type and erasure.",
               opts);
}
