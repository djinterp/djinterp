/*******************************************************************************
* djinterp [db]                                                    neo4j_query.h
*
* Running Cypher, and what came of it: whole results, single values, and what a
* statement did.
*   PARAMETERS. A value goes into a statement as a parameter: $name in the text,
* and an entry of that name beside it. The server never parses it as Cypher, so
* nothing in it can change the statement, and it keeps its type. What a
* parameter cannot be, a label or a property's name, the `f` forms quote.
*   TRANSACTIONS. A statement run outside a transaction (neo4j_transaction.h) is
* one of its own, committed when it succeeds.
*   ROWS. A result read whole comes back as db_common.h's rows, whatever the
* vendor: a boolean, an integer, a float, a text and bytes as themselves; every
* other type as text (neo4j_value.h, d_neo4j_value_format): a date as ISO
* 8601's, a list, a map, a node, a relationship and a path as JSON. A column's
* type is that of its values, where they are all of one, and its type_name is
* Neo4j's name for it, "Node". neo4j_cursor.h reads the values themselves, and a
* result too large to hold.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/db/c/neo4j/neo4j_query.h"
*     struct dj_neo4j_entry who = { "name", d_neo4j_value_string(name) };
*     struct dj_db_rows     rows;
*     d_neo4j_exec_params(db, "CREATE (:Person {name: $name})", &who, 1);
*     d_neo4j_query_rows(db, &rows, "MATCH (p:Person) RETURN p.name, p.born");
*     d_db_rows_free(&rows);
*
*   d_neo4j_summary says how many nodes that made.
*
* OPTIONS
* -------
*   The `f` forms read the format dialect every layer shares: %Q a text as a
* Cypher string, %I a name in backticks; a dollar sign stays a parameter's.
*
* CONFIGURATION
* -------------
*   cfg_neo4j_common.h's D_CFG_NEO4J builds the layer over net or as stubs, and
* its D_CFG_NEO4J_FETCH_SIZE is how many records are asked for at a time where
* no setting says.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/db/c/neo4j/neo4j_query.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  WHAT A STATEMENT DID
    --------------------
    1.  Types
         1.  dj_neo4j_query_type
         2.  dj_neo4j_counters
         3.  dj_neo4j_summary
    2.  The latest statement
2.  QUERIES
    -------
    1.  Running statements
    2.  Single values
    3.  Rows
    4.  Quoting
*/

#ifndef DJINTERP_C_DB_NEO4J_QUERY_H
#define DJINTERP_C_DB_NEO4J_QUERY_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../../c/djinterp.h"  // framework root
#include "../db_common.h"            // dj_db_rows
#include "./neo4j_common.h"          // dj_neo4j, the layer's results
#include "./neo4j_value.h"           // dj_neo4j_value, dj_neo4j_entry
// re_std
#include "../../../../../re_std/c/cstdint/dstdint.h"  // INT64_MAX: the floor;
                                                      // int64_t


// 64-bit floor: this header needs a 64-bit integer type, which dstdint.h
// declares only where the build can spell one. Below it - ISO strict C++98
// wherever int64_t is `long long`: a 32-bit target, 64-bit Windows or macOS -
// the header compiles to nothing.
#if defined(INT64_MAX)

D_EXTERN_C_BEGIN


//==============================================================================
// 1.  WHAT A STATEMENT DID
//==============================================================================

// 1.1    Types
//------------------------------------------------------------------------------
// 1.1.1
// dj_neo4j_query_type
//   enum: what a statement was, as the server read it.
enum dj_neo4j_query_type
{
    D_NEO4J_QUERY_UNKNOWN = 0,  // the server did not say
    D_NEO4J_QUERY_READ,         // it read
    D_NEO4J_QUERY_WRITE,        // it wrote
    D_NEO4J_QUERY_READ_WRITE,   // it did both
    D_NEO4J_QUERY_SCHEMA        // it changed the schema
};

// 1.1.2
// dj_neo4j_counters
//   struct: what a statement changed, as the server counted it. The system
// database counts what administration commands change in the last.
struct dj_neo4j_counters
{
    int64_t nodes_created;
    int64_t nodes_deleted;
    int64_t relationships_created;
    int64_t relationships_deleted;
    int64_t properties_set;
    int64_t labels_added;
    int64_t labels_removed;
    int64_t indexes_added;
    int64_t indexes_removed;
    int64_t constraints_added;
    int64_t constraints_removed;
    int64_t system_updates;
};

// 1.1.3
// dj_neo4j_summary
//   struct: what the server said of a statement once its records were read.
struct dj_neo4j_summary
{
    enum dj_neo4j_query_type     type;          // what it was
    struct dj_neo4j_counters     counters;      // what it changed
    const char*                  database;      // the database it ran in; ""
                                                // where the server did not say
    int64_t                      available_ms;  // until its first record; -1:
                                                // not said
    int64_t                      consumed_ms;   // until its last; -1: not said
    const struct dj_neo4j_value* metadata;      // everything the server said,
                                                // a MAP: notifications and
                                                // statuses, a plan, a profile;
                                                // null for what nests deeper
                                                // than D_CFG_NEO4J_DEPTH_MAX
};

// 1.2    The latest statement
//------------------------------------------------------------------------------
/**
 * @brief Hands back what the server said of the handle's latest statement whose
 *        records were all read or let go.
 *
 * @param[in]  _db       the handle.
 * @param[out] _summary  receives the summary, whose pointers live until the
 *                       handle's next statement ends or the handle closes;
 *                       written only on success.
 * @return 0; D_DB_NOT_FOUND before any statement ended; D_DB_INVALID_ARGUMENT
 *         for a `NULL` argument.
 */
int
d_neo4j_summary(
    const struct dj_neo4j*   _db,
    struct dj_neo4j_summary* _summary
) D_NOTHROW;


//==============================================================================
// 2.  QUERIES
//==============================================================================

// 2.1    Running statements
//------------------------------------------------------------------------------
// running statements - each runs one statement and lets its records go: as
// written, with parameters, or built from a format. A statement that writes is
// run whole, whatever it returns. One that only reads is run for as many
// records as a cursor would ask for at first, as Neo4j's own drivers have it,
// which is all of it for a procedure called for what it does; a failure it
// would meet past them is not met. Each returns 0; the server's code for the
// failure, which d_neo4j_error_message then describes; D_NEO4J_LAYER_CLOSED on
// a connection that is gone, and net's or TLS's failure where it goes now;
// D_NEO4J_LAYER_NO_MEMORY; D_NEO4J_LAYER_TOO_LARGE and D_NEO4J_LAYER_TOO_DEEP
// for parameters past the layer's limits; D_DB_UNSUPPORTED for a vector or a
// UUID the connection's version of Bolt does not have; or D_DB_INVALID_ARGUMENT
// for a NULL handle, statement or key, a parameter of a type that is only
// returned - a node, a relationship, a path - or a format the layer cannot read
int
d_neo4j_exec(
    struct dj_neo4j* _db,
    const char*      _cypher
) D_NOTHROW;

int
d_neo4j_execf(
    struct dj_neo4j* _db,
    const char*      _format,
    ...
) D_NOTHROW;

int
d_neo4j_exec_params(
    struct dj_neo4j*             _db,
    const char*                  _cypher,
    const struct dj_neo4j_entry* _parameters,
    size_t                       _count
) D_NOTHROW;

// 2.2    Single values
//------------------------------------------------------------------------------
// single values - each runs a statement and reads the first column of its first
// record. A record yields 0 and the value, written only then; no record is
// D_DB_NOT_FOUND; a failure is as for the statements above, and gives no value
// even where the server met it after the first record. A null reads as 0,
// false, or a NULL text. _int64 and _double read a number as
// d_neo4j_value_to_int64 and _to_double do, _bool a boolean alone, and _text
// any value, as d_neo4j_value_format writes it and fails, released with
// d_db_free. A value of another type is D_DB_MISMATCH, the statement having
// run.
int
d_neo4j_query_int64(
    struct dj_neo4j* _db,
    int64_t*         _value,
    const char*      _cypher
) D_NOTHROW;

int
d_neo4j_query_int64f(
    struct dj_neo4j* _db,
    int64_t*         _value,
    const char*      _format,
    ...
) D_NOTHROW;

int
d_neo4j_query_double(
    struct dj_neo4j* _db,
    double*          _value,
    const char*      _cypher
) D_NOTHROW;

int
d_neo4j_query_doublef(
    struct dj_neo4j* _db,
    double*          _value,
    const char*      _format,
    ...
) D_NOTHROW;

int
d_neo4j_query_bool(
    struct dj_neo4j* _db,
    bool*            _value,
    const char*      _cypher
) D_NOTHROW;

int
d_neo4j_query_boolf(
    struct dj_neo4j* _db,
    bool*            _value,
    const char*      _format,
    ...
) D_NOTHROW;

int
d_neo4j_query_text(
    struct dj_neo4j* _db,
    char**           _value,
    const char*      _cypher
) D_NOTHROW;

int
d_neo4j_query_textf(
    struct dj_neo4j* _db,
    char**           _value,
    const char*      _format,
    ...
) D_NOTHROW;

// 2.3    Rows
//------------------------------------------------------------------------------
// rows - each runs a statement and hands back every record of it, as the
// header's ROWS says; written only on success, and released with
// d_db_rows_free. A statement that returns nothing gives no columns and no
// rows. Each returns as the statements above; D_NEO4J_LAYER_NO_MEMORY where the
// rows do not fit; and D_NEO4J_LAYER_TOO_LARGE for a value whose text passes
// D_CFG_NEO4J_MESSAGE_MAX
int
d_neo4j_query_rows(
    struct dj_neo4j*   _db,
    struct dj_db_rows* _rows,
    const char*        _cypher
) D_NOTHROW;

int
d_neo4j_query_rowsf(
    struct dj_neo4j*   _db,
    struct dj_db_rows* _rows,
    const char*        _format,
    ...
) D_NOTHROW;

int
d_neo4j_query_rows_params(
    struct dj_neo4j*             _db,
    struct dj_db_rows*           _rows,
    const char*                  _cypher,
    const struct dj_neo4j_entry* _parameters,
    size_t                       _count
) D_NOTHROW;

// 2.4    Quoting
//------------------------------------------------------------------------------
// quoting - a name in backticks, each backtick in it doubled, for a label, a
// type, a property or anything else Cypher names; and a text as a Cypher
// string, in single quotes, what could end or change it escaped. Each is
// released with d_db_free, and is NULL for a NULL argument, or when memory runs
// out
char*
d_neo4j_quote_identifier(
    const char* _name
) D_NOTHROW;

char*
d_neo4j_quote_literal(
    const char* _text
) D_NOTHROW;

D_EXTERN_C_END

#endif  // defined(INT64_MAX)


#endif  // DJINTERP_C_DB_NEO4J_QUERY_H
