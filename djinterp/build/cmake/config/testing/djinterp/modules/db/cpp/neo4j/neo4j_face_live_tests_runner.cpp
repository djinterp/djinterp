/*******************************************************************************
* djinterp [db]                                 neo4j_face_live_tests_runner.cpp
*
* The runner of neo4j_face_live_tests.hpp's suite: the Neo4j layer's C++ face,
* against a server.
*
*
* requires:  C++98 <--> C++26
* path:      /build/cmake/config/testing/djinterp/modules/db/cpp/neo4j/neo4j_face_live_tests_runner.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.27
*******************************************************************************/
// DTEST_SPEC_MODE
//   mode: the suite header's provider face, its tables and all.
#define DTEST_SPEC_MODE
// djinterp
#include "../../../../../../../../../tests/djinterp/modules/db/cpp/neo4j/neo4j_face_live_tests.hpp"  // d_tests_neo4j_face_live_spec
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
        d_tests_neo4j_face_live_spec()
    };

    return d_test_run_modules(_argc,
                              _argv,
                              "modules/db/cpp/neo4j: the face, on a server",
                              modules,
                              1);
}
