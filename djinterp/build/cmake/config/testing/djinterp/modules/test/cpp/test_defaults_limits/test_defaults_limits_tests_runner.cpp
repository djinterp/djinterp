/*******************************************************************************
* djinterp [test]                          test_defaults_limits_tests_runner.cpp
*
*   Entry point for the suite of the C++ face's built time limits, the
* watchdog and isolation: one module spec, the suite's own, run by the
* command-line runner.
*
*
* requires:  C++20
* path:      /build/cmake/config/testing/djinterp/modules/test/cpp/test_defaults_limits/test_defaults_limits_tests_runner.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.03
*                                                            revised: 2026.12.21
*******************************************************************************/
#define DTEST_SPEC_MODE  // the suite header's provider face
// djinterp
#include "test_defaults_limits_tests.hpp"  // limits_spec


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
    return ::djinterp::test::run_module(_argc,
                                        _argv,
                                        ::djinterp::testing::limits_spec(),
                                        "test_defaults limits unit tests");
}
