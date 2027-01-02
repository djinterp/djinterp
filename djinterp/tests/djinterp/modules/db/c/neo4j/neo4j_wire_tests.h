/*******************************************************************************
* djinterp [db]                                               neo4j_wire_tests.h
*
* The suite of modules/db/c/neo4j without a server of Neo4j's: the layer over
* connections that are scripts, and over sockets on this machine, in DTest's C
* spec form.
*   neo4j_wire_tests_support.h's server is the other side. What it says and what
* it hears are written in the tests as messages of Bolt, so each shows an
* exchange whole; and it encodes and decodes them itself, so the layer's own
* codec is tested and not trusted. neo4j_tests.h's suite runs the same layer
* against Neo4j.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/db/c/neo4j/neo4j_wire_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.30
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TESTS
    -----
    1.  Results
    2.  Values
    3.  PackStream and chunks
    4.  Connections
    5.  Statements
    6.  Cursors
    7.  Transactions
    8.  Real sockets
    9.  The catalog
2.  SPEC
    ----
    1.  The provider
*/

#ifndef DJINTERP_TESTS_C_DB_NEO4J_WIRE_TESTS_H
#define DJINTERP_TESTS_C_DB_NEO4J_WIRE_TESTS_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // NULL
// djinterp
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// tests
#include "./neo4j_wire_tests_support.h"  // the scripted server, the layer


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TESTS
//==============================================================================

// 1.1    Results
//------------------------------------------------------------------------------
bool
d_tests_neo4j_result_names(void);

bool
d_tests_neo4j_result_unknown_names(void);

bool
d_tests_neo4j_result_classes(void);

bool
d_tests_neo4j_result_messages(void);

bool
d_tests_neo4j_result_kinds(void);

bool
d_tests_neo4j_result_kind_set(void);

bool
d_tests_neo4j_no_handle(void);

// 1.2    Values
//------------------------------------------------------------------------------
bool
d_tests_neo4j_value_making(void);

bool
d_tests_neo4j_value_names(void);

bool
d_tests_neo4j_value_finding(void);

bool
d_tests_neo4j_value_conversions(void);

bool
d_tests_neo4j_value_equality(void);

bool
d_tests_neo4j_value_calendar(void);

bool
d_tests_neo4j_value_copies(void);

bool
d_tests_neo4j_value_nesting(void);

bool
d_tests_neo4j_value_walks(void);

bool
d_tests_neo4j_value_text_plain(void);

bool
d_tests_neo4j_value_text_times(void);

bool
d_tests_neo4j_value_text_others(void);

bool
d_tests_neo4j_quoting(void);

// 1.3    PackStream and chunks
//------------------------------------------------------------------------------
bool
d_tests_neo4j_codec_reads(void);

bool
d_tests_neo4j_codec_paths(void);

bool
d_tests_neo4j_codec_refuses(void);

bool
d_tests_neo4j_codec_sends(void);

bool
d_tests_neo4j_codec_sizes(void);

bool
d_tests_neo4j_codec_chunks(void);

bool
d_tests_neo4j_codec_depth(void);

bool
d_tests_neo4j_codec_cut(void);

bool
d_tests_neo4j_codec_nesting(void);

bool
d_tests_neo4j_codec_too_large(void);

bool
d_tests_neo4j_codec_walks(void);

bool
d_tests_neo4j_codec_refuses_parameters(void);

// 1.4    Connections
//------------------------------------------------------------------------------
bool
d_tests_neo4j_connection_versions(void);

bool
d_tests_neo4j_connection_handshakes(void);

bool
d_tests_neo4j_connection_sign_in(void);

bool
d_tests_neo4j_connection_refused(void);

bool
d_tests_neo4j_connection_settings(void);

bool
d_tests_neo4j_connection_options(void);

bool
d_tests_neo4j_connection_addresses(void);

bool
d_tests_neo4j_connection_server(void);

bool
d_tests_neo4j_connection_owned(void);

bool
d_tests_neo4j_connection_cut(void);

bool
d_tests_neo4j_connection_database(void);

// 1.5    Statements
//------------------------------------------------------------------------------
bool
d_tests_neo4j_statement_sent(void);

bool
d_tests_neo4j_statement_summary(void);

bool
d_tests_neo4j_statement_failures(void);

bool
d_tests_neo4j_statement_codes(void);

bool
d_tests_neo4j_statement_records(void);

bool
d_tests_neo4j_statement_values(void);

bool
d_tests_neo4j_statement_values_rest(void);

bool
d_tests_neo4j_statement_rows(void);

bool
d_tests_neo4j_statement_rows_types(void);

bool
d_tests_neo4j_statement_formats(void);

bool
d_tests_neo4j_statement_protocol(void);

bool
d_tests_neo4j_statement_lost(void);

// 1.6    Cursors
//------------------------------------------------------------------------------
bool
d_tests_neo4j_cursor_batches(void);

bool
d_tests_neo4j_cursor_early(void);

bool
d_tests_neo4j_cursor_failure(void);

bool
d_tests_neo4j_cursor_ahead(void);

bool
d_tests_neo4j_cursor_transaction(void);

bool
d_tests_neo4j_cursor_ended(void);

bool
d_tests_neo4j_cursor_outlives(void);

bool
d_tests_neo4j_cursor_broken(void);

bool
d_tests_neo4j_cursor_pages(void);

// 1.7    Transactions
//------------------------------------------------------------------------------
bool
d_tests_neo4j_transaction_ends(void);

bool
d_tests_neo4j_transaction_options(void);

bool
d_tests_neo4j_transaction_failed(void);

bool
d_tests_neo4j_transaction_refused(void);

bool
d_tests_neo4j_transaction_bookmarks(void);

bool
d_tests_neo4j_transaction_ping(void);

bool
d_tests_neo4j_transact_once(void);

bool
d_tests_neo4j_transact_again(void);

bool
d_tests_neo4j_transact_lost(void);

// 1.8    Real sockets
//------------------------------------------------------------------------------
bool
d_tests_neo4j_loopback_addresses(void);

bool
d_tests_neo4j_loopback_port(void);

bool
d_tests_neo4j_loopback_nobody(void);

bool
d_tests_neo4j_loopback_route(void);

bool
d_tests_neo4j_loopback_route_on(void);

bool
d_tests_neo4j_loopback_silence(void);

bool
d_tests_neo4j_loopback_again(void);

bool
d_tests_neo4j_loopback_transact(void);

bool
d_tests_neo4j_loopback_tls(void);

bool
d_tests_neo4j_loopback_tls_given(void);

// 1.9    The catalog
//------------------------------------------------------------------------------
bool
d_tests_neo4j_catalog_has(void);

bool
d_tests_neo4j_catalog_has_property(void);

bool
d_tests_neo4j_catalog_lists(void);

bool
d_tests_neo4j_catalog_describes(void);

bool
d_tests_neo4j_catalog_counts(void);

bool
d_tests_neo4j_catalog_deletes(void);

bool
d_tests_neo4j_catalog_databases(void);

bool
d_tests_neo4j_catalog_creates(void);

bool
d_tests_neo4j_catalog_drops(void);

bool
d_tests_neo4j_catalog_settings(void);

bool
d_tests_neo4j_catalog_server_settings(void);

bool
d_tests_neo4j_catalog_maintenance(void);


//==============================================================================
// 2.  SPEC
//==============================================================================

// 2.1    The provider
//------------------------------------------------------------------------------
#ifdef DTEST_SPEC_MODE

// dj_internal_d_tests_neo4j_wire_results_rows
//   table: the results block's rows.
static const struct dj_test_case_spec
dj_internal_d_tests_neo4j_wire_results_rows[] =
{
    D_TEST_CASE(d_tests_neo4j_result_names,
                "131 codes, each as its text and back"),
    D_TEST_CASE(d_tests_neo4j_result_unknown_names,
                "a new code is its class's; other texts none"),
    D_TEST_CASE(d_tests_neo4j_result_classes,
                "whose a result is, and whether to try again"),
    D_TEST_CASE(d_tests_neo4j_result_messages,
                "a sentence for every result"),
    D_TEST_CASE(d_tests_neo4j_result_kinds,
                "every code is of a kind; one of each, by name"),
    D_TEST_CASE(d_tests_neo4j_result_kind_set,
                "a program's own sorting, and none again"),
    D_TEST_CASE(d_tests_neo4j_no_handle,
                "what a NULL handle answers, call by call")
};

// dj_internal_d_tests_neo4j_wire_values_rows
//   table: the values block's rows.
static const struct dj_test_case_spec
dj_internal_d_tests_neo4j_wire_values_rows[] =
{
    D_TEST_CASE(d_tests_neo4j_value_making,
                "each constructor's type, size and fields"),
    D_TEST_CASE(d_tests_neo4j_value_names,
                "the types' names; a vector's numbers' sizes"),
    D_TEST_CASE(d_tests_neo4j_value_finding,
                "by name, in a map, a node, a relationship"),
    D_TEST_CASE(d_tests_neo4j_value_conversions,
                "exact, at the edges of each of C's types"),
    D_TEST_CASE(d_tests_neo4j_value_equality,
                "every type against every other"),
    D_TEST_CASE(d_tests_neo4j_value_calendar,
                "days and dates, both ways, past any year"),
    D_TEST_CASE(d_tests_neo4j_value_copies,
                "copies outlive what they were made of"),
    D_TEST_CASE(d_tests_neo4j_value_nesting,
                "every kind in its own kind, at the limit"),
    D_TEST_CASE(d_tests_neo4j_value_walks,
                "paths that pass the same places often"),
    D_TEST_CASE(d_tests_neo4j_value_text_plain,
                "null, numbers, texts, bytes, lists, maps"),
    D_TEST_CASE(d_tests_neo4j_value_text_times,
                "dates, times and durations in ISO 8601"),
    D_TEST_CASE(d_tests_neo4j_value_text_others,
                "points, vectors, UUIDs; what has no text"),
    D_TEST_CASE(d_tests_neo4j_quoting,
                "names and texts that try to end their quotes")
};

// dj_internal_d_tests_neo4j_wire_codec_rows
//   table: the codec block's rows.
static const struct dj_test_case_spec
dj_internal_d_tests_neo4j_wire_codec_rows[] =
{
    D_TEST_CASE(d_tests_neo4j_codec_reads,
                "every marker and structure, short and long"),
    D_TEST_CASE(d_tests_neo4j_codec_paths,
                "a path walked both ways; steps that are none"),
    D_TEST_CASE(d_tests_neo4j_codec_refuses,
                "bytes that are no value end the connection"),
    D_TEST_CASE(d_tests_neo4j_codec_sends,
                "every type a parameter may have"),
    D_TEST_CASE(d_tests_neo4j_codec_sizes,
                "0 to 200,000 items, where the heads change"),
    D_TEST_CASE(d_tests_neo4j_codec_chunks,
                "chunks and reads of one byte; keep-alives"),
    D_TEST_CASE(d_tests_neo4j_codec_depth,
                "nesting at the limit, and past it"),
    D_TEST_CASE(d_tests_neo4j_codec_cut,
                "what a statement's end says, cut at the limit"),
    D_TEST_CASE(d_tests_neo4j_codec_nesting,
                "what each kind of value holds, at the limit"),
    D_TEST_CASE(d_tests_neo4j_codec_too_large,
                "a statement and a record past the limit"),
    D_TEST_CASE(d_tests_neo4j_codec_walks,
                "a small path whose text is past the limit"),
    D_TEST_CASE(d_tests_neo4j_codec_refuses_parameters,
                "what cannot be sent is not, and why")
};

// dj_internal_d_tests_neo4j_wire_connection_rows
//   table: the connection block's rows.
static const struct dj_test_case_spec
dj_internal_d_tests_neo4j_wire_connection_rows[] =
{
    D_TEST_CASE(d_tests_neo4j_connection_versions,
                "each version of Bolt, and what it says"),
    D_TEST_CASE(d_tests_neo4j_connection_handshakes,
                "other answers to the handshake"),
    D_TEST_CASE(d_tests_neo4j_connection_sign_in,
                "as whom: every scheme, and nobody"),
    D_TEST_CASE(d_tests_neo4j_connection_refused,
                "a sign-in the server does not accept"),
    D_TEST_CASE(d_tests_neo4j_connection_settings,
                "settings that are none, refused unsent"),
    D_TEST_CASE(d_tests_neo4j_connection_options,
                "where, said twice or not at all"),
    D_TEST_CASE(d_tests_neo4j_connection_addresses,
                "33 texts that are no address, and why"),
    D_TEST_CASE(d_tests_neo4j_connection_server,
                "what the server says of itself"),
    D_TEST_CASE(d_tests_neo4j_connection_owned,
                "whose the program's connection is"),
    D_TEST_CASE(d_tests_neo4j_connection_cut,
                "a server gone at every byte of its welcome"),
    D_TEST_CASE(d_tests_neo4j_connection_database,
                "the database in use")
};

// dj_internal_d_tests_neo4j_wire_statements_rows
//   table: the statements block's rows.
static const struct dj_test_case_spec
dj_internal_d_tests_neo4j_wire_statements_rows[] =
{
    D_TEST_CASE(d_tests_neo4j_statement_sent,
                "one round trip, and what goes with it"),
    D_TEST_CASE(d_tests_neo4j_statement_summary,
                "what a statement did, as the server says"),
    D_TEST_CASE(d_tests_neo4j_statement_failures,
                "refused, and failed as it ran"),
    D_TEST_CASE(d_tests_neo4j_statement_codes,
                "codes known, new, strange and missing"),
    D_TEST_CASE(d_tests_neo4j_statement_records,
                "a statement whose records nobody wants"),
    D_TEST_CASE(d_tests_neo4j_statement_values,
                "a single value, as each type of C's"),
    D_TEST_CASE(d_tests_neo4j_statement_values_rest,
                "what follows the first record"),
    D_TEST_CASE(d_tests_neo4j_statement_rows,
                "whole results, over several batches"),
    D_TEST_CASE(d_tests_neo4j_statement_rows_types,
                "Neo4j's own types as text"),
    D_TEST_CASE(d_tests_neo4j_statement_formats,
                "the format dialect, in every f form"),
    D_TEST_CASE(d_tests_neo4j_statement_protocol,
                "a server that breaks the protocol"),
    D_TEST_CASE(d_tests_neo4j_statement_lost,
                "a server gone at every byte of its answer")
};

// dj_internal_d_tests_neo4j_wire_cursors_rows
//   table: the cursors block's rows.
static const struct dj_test_case_spec
dj_internal_d_tests_neo4j_wire_cursors_rows[] =
{
    D_TEST_CASE(d_tests_neo4j_cursor_batches,
                "a batch at a time, asked for as it is read"),
    D_TEST_CASE(d_tests_neo4j_cursor_early,
                "closed early; the failure closing finds"),
    D_TEST_CASE(d_tests_neo4j_cursor_failure,
                "a failure between records stays its own"),
    D_TEST_CASE(d_tests_neo4j_cursor_ahead,
                "read ahead where another statement runs"),
    D_TEST_CASE(d_tests_neo4j_cursor_transaction,
                "several at once in a transaction"),
    D_TEST_CASE(d_tests_neo4j_cursor_ended,
                "a transaction that ends before its records"),
    D_TEST_CASE(d_tests_neo4j_cursor_outlives,
                "the connection, then the handle, go first"),
    D_TEST_CASE(d_tests_neo4j_cursor_broken,
                "a record that is none ends its cursor"),
    D_TEST_CASE(d_tests_neo4j_cursor_pages,
                "pages over batches of another size")
};

// dj_internal_d_tests_neo4j_wire_transactions_rows
//   table: the transactions block's rows.
static const struct dj_test_case_spec
dj_internal_d_tests_neo4j_wire_transactions_rows[] =
{
    D_TEST_CASE(d_tests_neo4j_transaction_ends,
                "begun, committed, rolled back"),
    D_TEST_CASE(d_tests_neo4j_transaction_options,
                "reading alone, a limit, metadata"),
    D_TEST_CASE(d_tests_neo4j_transaction_failed,
                "one whose statement failed"),
    D_TEST_CASE(d_tests_neo4j_transaction_refused,
                "an end the server refuses, or loses"),
    D_TEST_CASE(d_tests_neo4j_transaction_bookmarks,
                "what each waits for"),
    D_TEST_CASE(d_tests_neo4j_transaction_ping,
                "asking, in a transaction and outside one"),
    D_TEST_CASE(d_tests_neo4j_transact_once,
                "work committed, rolled back, refused"),
    D_TEST_CASE(d_tests_neo4j_transact_again,
                "work that is run again, and for how long"),
    D_TEST_CASE(d_tests_neo4j_transact_lost,
                "the program's connection, lost for good")
};

// dj_internal_d_tests_neo4j_wire_loopback_rows
//   table: the loopback block's rows.
static const struct dj_test_case_spec
dj_internal_d_tests_neo4j_wire_loopback_rows[] =
{
    D_TEST_CASE(d_tests_neo4j_loopback_addresses,
                "addresses, their parts and the options'"),
    D_TEST_CASE(d_tests_neo4j_loopback_port,
                "where an address without a port goes"),
    D_TEST_CASE(d_tests_neo4j_loopback_nobody,
                "a port nobody listens on"),
    D_TEST_CASE(d_tests_neo4j_loopback_route,
                "neo4j:// to a server fit itself"),
    D_TEST_CASE(d_tests_neo4j_loopback_route_on,
                "neo4j:// on to the one that is"),
    D_TEST_CASE(d_tests_neo4j_loopback_silence,
                "a server that says nothing more"),
    D_TEST_CASE(d_tests_neo4j_loopback_again,
                "a connection made again"),
    D_TEST_CASE(d_tests_neo4j_loopback_transact,
                "work run again over a new connection"),
    D_TEST_CASE(d_tests_neo4j_loopback_tls,
                "TLS, and whom it trusts"),
    D_TEST_CASE(d_tests_neo4j_loopback_tls_given,
                "TLS over a connection given")
};

// dj_internal_d_tests_neo4j_wire_catalog_rows
//   table: the catalog block's rows.
static const struct dj_test_case_spec
dj_internal_d_tests_neo4j_wire_catalog_rows[] =
{
    D_TEST_CASE(d_tests_neo4j_catalog_has,
                "whether there is one of a name"),
    D_TEST_CASE(d_tests_neo4j_catalog_has_property,
                "whether a label or a type has one"),
    D_TEST_CASE(d_tests_neo4j_catalog_lists,
                "every list, of all and of one label"),
    D_TEST_CASE(d_tests_neo4j_catalog_describes,
                "constraints and indexes as rows"),
    D_TEST_CASE(d_tests_neo4j_catalog_counts,
                "nodes and relationships"),
    D_TEST_CASE(d_tests_neo4j_catalog_deletes,
                "a lot at a time, or in a transaction"),
    D_TEST_CASE(d_tests_neo4j_catalog_databases,
                "made, dropped, and the one in use"),
    D_TEST_CASE(d_tests_neo4j_catalog_creates,
                "constraints and indexes of every kind"),
    D_TEST_CASE(d_tests_neo4j_catalog_drops,
                "what is there, and what is not"),
    D_TEST_CASE(d_tests_neo4j_catalog_settings,
                "access, a limit, records at a time"),
    D_TEST_CASE(d_tests_neo4j_catalog_server_settings,
                "read and changed, new and old"),
    D_TEST_CASE(d_tests_neo4j_catalog_maintenance,
                "each procedure and its arguments")
};

// dj_internal_d_tests_neo4j_wire_blocks
//   table: the module's blocks.
static const struct dj_test_block_spec
dj_internal_d_tests_neo4j_wire_blocks[] =
{
    { "results",
      "the codes, their kinds, and what may pass",
      dj_internal_d_tests_neo4j_wire_results_rows,
      sizeof(dj_internal_d_tests_neo4j_wire_results_rows) /
          sizeof(dj_internal_d_tests_neo4j_wire_results_rows[0]),
      NULL, NULL, NULL, NULL },
    { "values",
      "values without a server",
      dj_internal_d_tests_neo4j_wire_values_rows,
      sizeof(dj_internal_d_tests_neo4j_wire_values_rows) /
          sizeof(dj_internal_d_tests_neo4j_wire_values_rows[0]),
      NULL, NULL, NULL, NULL },
    { "codec",
      "values and messages as bytes",
      dj_internal_d_tests_neo4j_wire_codec_rows,
      sizeof(dj_internal_d_tests_neo4j_wire_codec_rows) /
          sizeof(dj_internal_d_tests_neo4j_wire_codec_rows[0]),
      NULL, NULL, NULL, NULL },
    { "connection",
      "from the handshake to the goodbye",
      dj_internal_d_tests_neo4j_wire_connection_rows,
      sizeof(dj_internal_d_tests_neo4j_wire_connection_rows) /
          sizeof(dj_internal_d_tests_neo4j_wire_connection_rows[0]),
      NULL, NULL, NULL, NULL },
    { "statements",
      "statements and whole results",
      dj_internal_d_tests_neo4j_wire_statements_rows,
      sizeof(dj_internal_d_tests_neo4j_wire_statements_rows) /
          sizeof(dj_internal_d_tests_neo4j_wire_statements_rows[0]),
      NULL, NULL, NULL, NULL },
    { "cursors",
      "records as they come",
      dj_internal_d_tests_neo4j_wire_cursors_rows,
      sizeof(dj_internal_d_tests_neo4j_wire_cursors_rows) /
          sizeof(dj_internal_d_tests_neo4j_wire_cursors_rows[0]),
      NULL, NULL, NULL, NULL },
    { "transactions",
      "transactions, and work run again",
      dj_internal_d_tests_neo4j_wire_transactions_rows,
      sizeof(dj_internal_d_tests_neo4j_wire_transactions_rows) /
          sizeof(dj_internal_d_tests_neo4j_wire_transactions_rows[0]),
      NULL, NULL, NULL, NULL },
    { "loopback",
      "servers on this machine",
      dj_internal_d_tests_neo4j_wire_loopback_rows,
      sizeof(dj_internal_d_tests_neo4j_wire_loopback_rows) /
          sizeof(dj_internal_d_tests_neo4j_wire_loopback_rows[0]),
      NULL, NULL, NULL, NULL },
    { "catalog",
      "what a database holds, and settings",
      dj_internal_d_tests_neo4j_wire_catalog_rows,
      sizeof(dj_internal_d_tests_neo4j_wire_catalog_rows) /
          sizeof(dj_internal_d_tests_neo4j_wire_catalog_rows[0]),
      NULL, NULL, NULL, NULL }
};

// dj_internal_d_tests_neo4j_wire_module
//   table: the module spec.
static const struct dj_test_module_spec
dj_internal_d_tests_neo4j_wire_module =
{
    "neo4j_wire",
    "modules/db/c/neo4j: the layer over scripted servers",
    dj_internal_d_tests_neo4j_wire_blocks,
    sizeof(dj_internal_d_tests_neo4j_wire_blocks) /
        sizeof(dj_internal_d_tests_neo4j_wire_blocks[0]),
    NULL,
    NULL
};

// d_tests_neo4j_wire_spec
//   function: the suite's provider.
D_STATIC_INLINE
const struct dj_test_module_spec*
d_tests_neo4j_wire_spec(void)
{
    return &dj_internal_d_tests_neo4j_wire_module;
}

#endif  // DTEST_SPEC_MODE

D_EXTERN_C_END


#endif  // DJINTERP_TESTS_C_DB_NEO4J_WIRE_TESTS_H
