/*******************************************************************************
* djinterp [db]                                       neo4j_stubs_tests_runner.c
*
* The runner for modules/db/c/neo4j's suite over the stub build: one module
* spec, the suite's own.
*
*
* requires:  C17
* path:      /build/cmake/config/testing/djinterp/modules/db/c/neo4j/neo4j_stubs_tests_runner.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.27
*******************************************************************************/
// DTEST_SPEC_MODE
//   mode: the suite header's provider face, its tables and all.
#define DTEST_SPEC_MODE
// djinterp
#include "./neo4j_stubs_tests.h"  // d_tests_neo4j_stubs_spec
#include "../../../../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // dj_test_module_spec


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
    {
        d_tests_neo4j_stubs_spec()
    };

    return d_test_run_modules(_argc,
                              _argv,
                              "modules/db/c/neo4j: without its client",
                              modules,
                              1);
}
