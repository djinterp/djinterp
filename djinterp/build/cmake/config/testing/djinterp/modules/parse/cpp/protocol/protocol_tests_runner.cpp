/*******************************************************************************
* djinterp [parse]                                     protocol_tests_runner.cpp
*
* The runner for the protocols' suite: its options and its spec.
*   It defines DTEST_SPEC_MODE before the suite header, which then gives it
* the tests and the spec provider (test_suite.h 3.2).
*
*
* requires:  C++11 <--> C++26
* path:      /build/cmake/config/testing/djinterp/modules/parse/cpp/protocol/protocol_tests_runner.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.30
*                                                            revised: 2026.12.30
*******************************************************************************/

#define DTEST_SPEC_MODE  // the suite header's provider face
// djinterp
#include "./protocol_tests.hpp"  // d_tests_parse_protocol_spec


/*
main
  The runner: the spec's one module, run as the command line asks.
*/
int
main(
    int   _argc,
    char* _argv[]
)
{
    const struct dj_test_module_spec* modules[1];

    modules[0] = d_tests_parse_protocol_spec();

    return d_test_run_modules(_argc, _argv,
                              "modules/parse/cpp/: the selective, and a parser",
                              modules, 1u);
}
