/*******************************************************************************
* djinterp [container]                                    arena_tests_runner.cpp
*
* The runner for the container arena suite (arena_tests.hpp): the suite's
* spec, run by DTest's C++ face, its report written to arena_tests.pdf.
*
*
* requires:  C++20
* path:      /build/cmake/config/testing/djinterp/cpp/container/arena/arena_tests_runner.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.16
*                                                            revised: 2026.12.21
*******************************************************************************/
// DTEST_SPEC_MODE
//   macro: selects the suite header's spec face, arena_spec(), over its
// fixtures. DTest reads it by this name.
#define DTEST_SPEC_MODE

// std
#include <string>  // std::string
// djinterp
#include "arena_tests.hpp"  // djinterp::testing::arena_spec


/*
main
  The runner: the suite's spec, run with a PDF report.
*/
int
main()
{
    namespace dt = ::djinterp::test;
    namespace tt = ::djinterp::testing;

    dt::DTestOptionSet opts = dt::default_test_options();

    opts.set<dt::DTestOption::document>(dt::test_doc_type::pdf);
    opts.set<dt::DTestOption::output_file>(std::string("arena_tests.pdf"));

    return dt::run_module(tt::arena_spec(),
                          "container/arena unit tests",
                          "The node ids, the link flags and policies, "
                          "DArenaNode, DNodeArena, their traits and "
                          "concepts, and the arena tree with its traits and "
                          "concepts.",
                          opts);
}
