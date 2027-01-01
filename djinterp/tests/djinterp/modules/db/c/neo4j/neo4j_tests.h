/*******************************************************************************
* djinterp [db]                                                    neo4j_tests.h
*
* The suite of modules/db/c/neo4j against a Neo4j server, in DTest's C spec
* form. Its module opens by reading from the environment where the server is,
* and closes by deleting what the run made.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/db/c/neo4j/neo4j_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.30
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TESTS
    -----
    0.  The run
    1.  Connections
    2.  Values
    3.  Statements
    4.  Cursors
    5.  Transactions
    6.  The catalog
2.  SPEC
    ----
    1.  The provider
*/

#ifndef DJINTERP_TESTS_C_DB_NEO4J_TESTS_H
#define DJINTERP_TESTS_C_DB_NEO4J_TESTS_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // NULL
// djinterp
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TESTS
//==============================================================================

// 1.0    The run
//------------------------------------------------------------------------------
// before the first test, where the server is, from the environment; after the
// last, what the run made is deleted. Both are true whatever is there: the
// first test says whether the server is
bool
d_tests_neo4j_live_open(void);

bool
d_tests_neo4j_live_close(void);

// 1.1    Connections
//------------------------------------------------------------------------------
bool
d_tests_neo4j_live_reach(void);

bool
d_tests_neo4j_live_features(void);

bool
d_tests_neo4j_live_refused(void);

bool
d_tests_neo4j_live_routed(void);

bool
d_tests_neo4j_live_killed(void);

bool
d_tests_neo4j_live_database(void);

bool
d_tests_neo4j_live_notifications(void);

// 1.2    Values
//------------------------------------------------------------------------------
bool
d_tests_neo4j_live_values(void);

bool
d_tests_neo4j_live_texts(void);

bool
d_tests_neo4j_live_quoting(void);

bool
d_tests_neo4j_live_sizes(void);

bool
d_tests_neo4j_live_graph(void);

// 1.3    Statements
//------------------------------------------------------------------------------
bool
d_tests_neo4j_live_counters(void);

bool
d_tests_neo4j_live_failures(void);

bool
d_tests_neo4j_live_singles(void);

bool
d_tests_neo4j_live_rows(void);

bool
d_tests_neo4j_live_plan(void);

// 1.4    Cursors
//------------------------------------------------------------------------------
bool
d_tests_neo4j_live_cursor_large(void);

bool
d_tests_neo4j_live_cursor_early(void);

bool
d_tests_neo4j_live_cursor_several(void);

// 1.5    Transactions
//------------------------------------------------------------------------------
bool
d_tests_neo4j_live_transaction_ends(void);

bool
d_tests_neo4j_live_transaction_failed(void);

bool
d_tests_neo4j_live_transaction_options(void);

bool
d_tests_neo4j_live_transaction_bookmarks(void);

bool
d_tests_neo4j_live_transact(void);

bool
d_tests_neo4j_live_transact_deadlock(void);

// 1.6    The catalog
//------------------------------------------------------------------------------
bool
d_tests_neo4j_live_databases(void);

bool
d_tests_neo4j_live_labels(void);

bool
d_tests_neo4j_live_constraints(void);

bool
d_tests_neo4j_live_indexes(void);

bool
d_tests_neo4j_live_schema_transaction(void);

bool
d_tests_neo4j_live_settings(void);

bool
d_tests_neo4j_live_maintenance(void);


//==============================================================================
// 2.  SPEC
//==============================================================================

// 2.1    The provider
//------------------------------------------------------------------------------
#ifdef DTEST_SPEC_MODE

// dj_internal_d_tests_neo4j_live_connection_rows
//   table: the connection block's rows.
static const struct dj_test_case_spec
dj_internal_d_tests_neo4j_live_connection_rows[] =
{
    D_TEST_CASE(d_tests_neo4j_live_reach,
                "a server is there, and says what it is"),
    D_TEST_CASE(d_tests_neo4j_live_features,
                "what each version of Bolt has, by doing it"),
    D_TEST_CASE(d_tests_neo4j_live_refused,
                "a user there is none of"),
    D_TEST_CASE(d_tests_neo4j_live_routed,
                "neo4j:// to a server alone is that server"),
    D_TEST_CASE(d_tests_neo4j_live_killed,
                "a connection the server ends, made again"),
    D_TEST_CASE(d_tests_neo4j_live_database,
                "the home database by its name, and none"),
    D_TEST_CASE(d_tests_neo4j_live_notifications,
                "those asked for, and none")
};

// dj_internal_d_tests_neo4j_live_values_rows
//   table: the values block's rows.
static const struct dj_test_case_spec
dj_internal_d_tests_neo4j_live_values_rows[] =
{
    D_TEST_CASE(d_tests_neo4j_live_values,
                "every type a parameter may have, sent back"),
    D_TEST_CASE(d_tests_neo4j_live_texts,
                "the layer's text of a value is the server's"),
    D_TEST_CASE(d_tests_neo4j_live_quoting,
                "hostile names and texts, as literals"),
    D_TEST_CASE(d_tests_neo4j_live_sizes,
                "a large text, large bytes, a long list"),
    D_TEST_CASE(d_tests_neo4j_live_graph,
                "nodes, relationships and a path")
};

// dj_internal_d_tests_neo4j_live_statements_rows
//   table: the statements block's rows.
static const struct dj_test_case_spec
dj_internal_d_tests_neo4j_live_statements_rows[] =
{
    D_TEST_CASE(d_tests_neo4j_live_counters,
                "what a statement changed, as it counted it"),
    D_TEST_CASE(d_tests_neo4j_live_failures,
                "the codes of ten things that go wrong"),
    D_TEST_CASE(d_tests_neo4j_live_singles,
                "single values of each kind"),
    D_TEST_CASE(d_tests_neo4j_live_rows,
                "a whole result, typed"),
    D_TEST_CASE(d_tests_neo4j_live_plan,
                "a plan, a profile, and one too deep")
};

// dj_internal_d_tests_neo4j_live_cursors_rows
//   table: the cursors block's rows.
static const struct dj_test_case_spec
dj_internal_d_tests_neo4j_live_cursors_rows[] =
{
    D_TEST_CASE(d_tests_neo4j_live_cursor_large,
                "ten thousand records, a hundred at a time"),
    D_TEST_CASE(d_tests_neo4j_live_cursor_early,
                "a result without end, let go"),
    D_TEST_CASE(d_tests_neo4j_live_cursor_several,
                "two in a transaction, two outside one")
};

// dj_internal_d_tests_neo4j_live_transactions_rows
//   table: the transactions block's rows.
static const struct dj_test_case_spec
dj_internal_d_tests_neo4j_live_transactions_rows[] =
{
    D_TEST_CASE(d_tests_neo4j_live_transaction_ends,
                "seen by others once committed, or never"),
    D_TEST_CASE(d_tests_neo4j_live_transaction_failed,
                "nothing of a failed one lasts"),
    D_TEST_CASE(d_tests_neo4j_live_transaction_options,
                "reading, metadata, a limit of time"),
    D_TEST_CASE(d_tests_neo4j_live_transaction_bookmarks,
                "what one wrote, another waits for"),
    D_TEST_CASE(d_tests_neo4j_live_transact,
                "work that is committed, and work that is not"),
    D_TEST_CASE(d_tests_neo4j_live_transact_deadlock,
                "two that lock each other out both commit")
};

// dj_internal_d_tests_neo4j_live_catalog_rows
//   table: the catalog block's rows.
static const struct dj_test_case_spec
dj_internal_d_tests_neo4j_live_catalog_rows[] =
{
    D_TEST_CASE(d_tests_neo4j_live_databases,
                "those there are, and the one in use"),
    D_TEST_CASE(d_tests_neo4j_live_labels,
                "nodes and relationships, counted and gone"),
    D_TEST_CASE(d_tests_neo4j_live_constraints,
                "one kept, refused, described and dropped"),
    D_TEST_CASE(d_tests_neo4j_live_indexes,
                "one of every kind, filled and dropped"),
    D_TEST_CASE(d_tests_neo4j_live_schema_transaction,
                "what may share a transaction, and not"),
    D_TEST_CASE(d_tests_neo4j_live_settings,
                "reading alone, a limit, the server's own"),
    D_TEST_CASE(d_tests_neo4j_live_maintenance,
                "sampled, planned anew, written down")
};

// dj_internal_d_tests_neo4j_live_blocks
//   table: the module's blocks.
static const struct dj_test_block_spec
dj_internal_d_tests_neo4j_live_blocks[] =
{
    { "connection",
      "reaching the server, and losing it",
      dj_internal_d_tests_neo4j_live_connection_rows,
      sizeof(dj_internal_d_tests_neo4j_live_connection_rows) /
          sizeof(dj_internal_d_tests_neo4j_live_connection_rows[0]),
      NULL, NULL, NULL, NULL },
    { "values",
      "values there and back",
      dj_internal_d_tests_neo4j_live_values_rows,
      sizeof(dj_internal_d_tests_neo4j_live_values_rows) /
          sizeof(dj_internal_d_tests_neo4j_live_values_rows[0]),
      NULL, NULL, NULL, NULL },
    { "statements",
      "statements and what they did",
      dj_internal_d_tests_neo4j_live_statements_rows,
      sizeof(dj_internal_d_tests_neo4j_live_statements_rows) /
          sizeof(dj_internal_d_tests_neo4j_live_statements_rows[0]),
      NULL, NULL, NULL, NULL },
    { "cursors",
      "records as they come",
      dj_internal_d_tests_neo4j_live_cursors_rows,
      sizeof(dj_internal_d_tests_neo4j_live_cursors_rows) /
          sizeof(dj_internal_d_tests_neo4j_live_cursors_rows[0]),
      NULL, NULL, NULL, NULL },
    { "transactions",
      "transactions, and work run again",
      dj_internal_d_tests_neo4j_live_transactions_rows,
      sizeof(dj_internal_d_tests_neo4j_live_transactions_rows) /
          sizeof(dj_internal_d_tests_neo4j_live_transactions_rows[0]),
      NULL, NULL, NULL, NULL },
    { "catalog",
      "what a database holds, and settings",
      dj_internal_d_tests_neo4j_live_catalog_rows,
      sizeof(dj_internal_d_tests_neo4j_live_catalog_rows) /
          sizeof(dj_internal_d_tests_neo4j_live_catalog_rows[0]),
      NULL, NULL, NULL, NULL }
};

// dj_internal_d_tests_neo4j_live_module
//   table: the module spec.
static const struct dj_test_module_spec
dj_internal_d_tests_neo4j_live_module =
{
    "neo4j",
    "modules/db/c/neo4j: the layer against a server",
    dj_internal_d_tests_neo4j_live_blocks,
    sizeof(dj_internal_d_tests_neo4j_live_blocks) /
        sizeof(dj_internal_d_tests_neo4j_live_blocks[0]),
    d_tests_neo4j_live_open,
    d_tests_neo4j_live_close
};

// d_tests_neo4j_live_spec
//   function: the suite's provider.
D_STATIC_INLINE
const struct dj_test_module_spec*
d_tests_neo4j_live_spec(void)
{
    return &dj_internal_d_tests_neo4j_live_module;
}

#endif  // DTEST_SPEC_MODE

D_EXTERN_C_END


#endif  // DJINTERP_TESTS_C_DB_NEO4J_TESTS_H
