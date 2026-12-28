/*******************************************************************************
* djinterp [db]                                neo4j_connection_tests_runner.cpp
*
* The runner of neo4j_connection_tests.hpp's suite: core/db's Neo4j connection,
* over scripted servers.
*
*
* requires:  C++17 <--> C++26
* path:      /build/cmake/config/testing/djinterp/modules/db/cpp/neo4j/neo4j_connection_tests_runner.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.27
*******************************************************************************/
// DTEST_SPEC_MODE
//   mode: the suite header's provider face.
#define DTEST_SPEC_MODE
// djinterp
#include "../../../../../../../../../tests/djinterp/modules/db/cpp/neo4j/neo4j_connection_tests.hpp"  // neo4j_connection_spec


/*
main
  The runner: the suite's own module, with what the command line says.
*/
int
main(
    int   _argc,
    char* _argv[]
)
{
    namespace dt = djinterp::test;
    namespace tt = djinterp::testing;

    return dt::run_module(_argc,
                          _argv,
                          tt::neo4j_connection_spec(),
                          "modules/db/cpp/neo4j: core/db's connection",
                          "over scripted servers");
}
