/*******************************************************************************
* djinterp [utility]                                        git_tests_runner.cpp
*
* The runner for git.hpp's suite: one module spec, the suite's own, run through
* DTest's C face, so that the same runner serves every level from C++14.
*
*
* requires:  C++14 <--> C++26
* path:      /build/cmake/config/testing/djinterp/cpp/util/git/git_tests_runner.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.28
*                                                            revised: 2026.12.28
*******************************************************************************/
// djinterp
#include "./git_tests.hpp"  // tests_git_spec


/*
main
  The runner: one module spec, the suite's own.
*/
int
main(
    int   _argc,
    char* _argv[]
)
{
    const struct dj_test_module_spec* modules[1] =
        { ::djinterp::testing::tests_git_spec() };

    return d_test_run_modules(_argc,
                              _argv,
                              "git unit tests",
                              modules,
                              1);
}
