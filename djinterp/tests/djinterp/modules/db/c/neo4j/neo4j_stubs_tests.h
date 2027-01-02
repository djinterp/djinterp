/*******************************************************************************
* djinterp [db]                                              neo4j_stubs_tests.h
*
* The suite of modules/db/c/neo4j built without its client (D_CFG_NEO4J 0), in
* DTest's C spec form: every function answers as such a build must, and links
* nothing of net's or of TLS's.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/db/c/neo4j/neo4j_stubs_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.30
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TESTS
    -----
    1.  Results and values
    2.  Calls
    3.  The catalog
2.  SPEC
    ----
    1.  The provider
*/

#ifndef DJINTERP_TESTS_C_DB_NEO4J_STUBS_TESTS_H
#define DJINTERP_TESTS_C_DB_NEO4J_STUBS_TESTS_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // NULL
// djinterp
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TESTS
//==============================================================================

// 1.1    Results and values
//------------------------------------------------------------------------------
bool
d_tests_neo4j_stubs_results(void);

bool
d_tests_neo4j_stubs_values(void);

bool
d_tests_neo4j_stubs_quoting(void);

// 1.2    Calls
//------------------------------------------------------------------------------
bool
d_tests_neo4j_stubs_connections(void);

bool
d_tests_neo4j_stubs_handles(void);

bool
d_tests_neo4j_stubs_statements(void);

bool
d_tests_neo4j_stubs_cursors(void);

bool
d_tests_neo4j_stubs_transactions(void);

// 1.3    The catalog
//------------------------------------------------------------------------------
bool
d_tests_neo4j_stubs_catalog(void);


//==============================================================================
// 2.  SPEC
//==============================================================================

// 2.1    The provider
//------------------------------------------------------------------------------
#ifdef DTEST_SPEC_MODE

// dj_internal_d_tests_neo4j_stubs_results_rows
//   table: the results block's rows.
static const struct dj_test_case_spec
dj_internal_d_tests_neo4j_stubs_results_rows[] =
{
    D_TEST_CASE(d_tests_neo4j_stubs_results,
                "codes, kinds and messages, with this build's words"),
    D_TEST_CASE(d_tests_neo4j_stubs_values,
                "values made, compared, copied and written"),
    D_TEST_CASE(d_tests_neo4j_stubs_quoting,
                "names and texts quoted")
};

// dj_internal_d_tests_neo4j_stubs_calls_rows
//   table: the calls block's rows.
static const struct dj_test_case_spec
dj_internal_d_tests_neo4j_stubs_calls_rows[] =
{
    D_TEST_CASE(d_tests_neo4j_stubs_connections,
                "no handle, and why there is none"),
    D_TEST_CASE(d_tests_neo4j_stubs_handles,
                "what a handle would answer, call by call"),
    D_TEST_CASE(d_tests_neo4j_stubs_statements,
                "every statement's form; its outputs untouched"),
    D_TEST_CASE(d_tests_neo4j_stubs_cursors,
                "no cursor, and what one would answer"),
    D_TEST_CASE(d_tests_neo4j_stubs_transactions,
                "nothing begun, and no work run")
};

// dj_internal_d_tests_neo4j_stubs_catalog_rows
//   table: the catalog block's rows.
static const struct dj_test_case_spec
dj_internal_d_tests_neo4j_stubs_catalog_rows[] =
{
    D_TEST_CASE(d_tests_neo4j_stubs_catalog,
                "every call says it cannot be answered")
};

// dj_internal_d_tests_neo4j_stubs_blocks
//   table: the module's blocks.
static const struct dj_test_block_spec
dj_internal_d_tests_neo4j_stubs_blocks[] =
{
    { "results",
      "what needs no server works as it always does",
      dj_internal_d_tests_neo4j_stubs_results_rows,
      sizeof(dj_internal_d_tests_neo4j_stubs_results_rows) /
          sizeof(dj_internal_d_tests_neo4j_stubs_results_rows[0]),
      NULL, NULL, NULL, NULL },
    { "calls",
      "what needs one is D_DB_UNSUPPORTED",
      dj_internal_d_tests_neo4j_stubs_calls_rows,
      sizeof(dj_internal_d_tests_neo4j_stubs_calls_rows) /
          sizeof(dj_internal_d_tests_neo4j_stubs_calls_rows[0]),
      NULL, NULL, NULL, NULL },
    { "catalog",
      "what a database holds, and settings",
      dj_internal_d_tests_neo4j_stubs_catalog_rows,
      sizeof(dj_internal_d_tests_neo4j_stubs_catalog_rows) /
          sizeof(dj_internal_d_tests_neo4j_stubs_catalog_rows[0]),
      NULL, NULL, NULL, NULL }
};

// dj_internal_d_tests_neo4j_stubs_module
//   table: the module spec.
static const struct dj_test_module_spec
dj_internal_d_tests_neo4j_stubs_module =
{
    "neo4j_stubs",
    "modules/db/c/neo4j: the layer without its client",
    dj_internal_d_tests_neo4j_stubs_blocks,
    sizeof(dj_internal_d_tests_neo4j_stubs_blocks) /
        sizeof(dj_internal_d_tests_neo4j_stubs_blocks[0]),
    NULL,
    NULL
};

// d_tests_neo4j_stubs_spec
//   function: the suite's provider.
D_STATIC_INLINE
const struct dj_test_module_spec*
d_tests_neo4j_stubs_spec(void)
{
    return &dj_internal_d_tests_neo4j_stubs_module;
}

#endif  // DTEST_SPEC_MODE

D_EXTERN_C_END


#endif  // DJINTERP_TESTS_C_DB_NEO4J_STUBS_TESTS_H
