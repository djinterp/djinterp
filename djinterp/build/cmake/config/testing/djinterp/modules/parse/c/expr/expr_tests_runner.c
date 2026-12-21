/*******************************************************************************
* djinterp [parse.expr]                                      expr_tests_runner.c
*
* The runner for expression core v2's C suite: its options and its spec.
*   It defines DTEST_SPEC_MODE before the suite header, which then gives it
* the tests and the spec provider (test_suite.h 3.2).
*
*
* requires:  C99 <--> C23
* path:      /build/cmake/config/testing/djinterp/modules/parse/c/expr/expr_tests_runner.c
* link(s):   /docs/djinterp/modules/parse/c/expr/expression_core_v2.html
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.12.21
*******************************************************************************/
// DTEST_SPEC_MODE
//   macro: the suite header's provider face, which declares the spec and not
// the fixtures.
#define DTEST_SPEC_MODE
// djinterp
#include "./expr_tests.h"  // d_tests_parse_expr_spec


/**
 * @brief The runner: the spec's one module, run as the command line asks.
 *
 * @param[in] _argc  the count of arguments.
 * @param[in] _argv  the arguments, which choose what runs and how.
 * @return the process's exit code, as d_test_run_modules gives it.
 */
int
main(
    int   _argc,
    char* _argv[]
)
{
    const struct dj_test_module_spec* modules[1] = {0};

    modules[0] = d_tests_parse_expr_spec();

    return d_test_run_modules(_argc,
                              _argv,
                              "expression core v2: C tests",
                              modules,
                              1u);
}
