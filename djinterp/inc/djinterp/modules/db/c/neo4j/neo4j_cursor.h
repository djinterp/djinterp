/*******************************************************************************
* djinterp [db]                                                   neo4j_cursor.h
*
* A query's records as they come, each value in its own type.
*   A cursor reads one statement's records in order, a batch at a time from the
* server (D_NEO4J_SETTING_FETCH_SIZE), so a result larger than the memory can be
* read, and the first record is there before the last is made. Its records are
* arrays of neo4j_value.h's values, a node a node; or, a page at a time, rows as
* neo4j_query.h's.
*   Several may be open on one handle. In a transaction each goes on reading
* from the server; outside one, Neo4j runs one statement at a time, so a
* statement run while a cursor is open has the layer read the rest of its
* records into memory first, where the cursor finds them.
*   A transaction's cursors end with it. The records the layer had read ahead by
* then are still read, and after them the cursor says why there are no more:
* D_NEO4J_ERROR_TRANSACTION_NOT_FOUND for one committed or rolled back, and
* D_NEO4J_ERROR_TRANSACTION_MARKED_AS_FAILED for one another statement failed.
* So it is with a connection that is lost, and with the connection's failure.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/db/c/neo4j/neo4j_cursor.h"
*     const struct dj_neo4j_value* record;
*     d_neo4j_query_cursor(db, &c, "MATCH (p:Person) RETURN p", NULL, 0);
*     while ((d_neo4j_cursor_next(c, &record) == 0) && record)
*         puts(record[0].as.node->element_id);
*     d_neo4j_cursor_close(c);
*
* OPTIONS
* -------
*   Each fetch's page size: d_neo4j_cursor_fetch takes how many records to read
* at most.
*
* CONFIGURATION
* -------------
*   cfg_neo4j_common.h's D_CFG_NEO4J_FETCH_SIZE is how many records the server
* is asked for at a time where no setting says.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/db/c/neo4j/neo4j_cursor.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CURSORS
    -------
    1.  Opening and closing
    2.  Columns
    3.  Reading
*/

#ifndef DJINTERP_C_DB_NEO4J_CURSOR_H
#define DJINTERP_C_DB_NEO4J_CURSOR_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../../c/djinterp.h"  // framework root
#include "../db_common.h"            // dj_db_rows
#include "./neo4j_common.h"          // dj_neo4j, dj_neo4j_cursor
#include "./neo4j_value.h"           // dj_neo4j_value, dj_neo4j_entry
// re_std
#include "../../../../../re_std/c/cstdint/dstdint.h"  // INT64_MAX: the floor


// 64-bit floor: this header needs a 64-bit integer type, which dstdint.h
// declares only where the build can spell one. Below it - ISO strict C++98
// wherever int64_t is `long long`: a 32-bit target, 64-bit Windows or macOS -
// the header compiles to nothing.
#if defined(INT64_MAX)

D_EXTERN_C_BEGIN


//==============================================================================
// 1.  CURSORS
//==============================================================================

// 1.1    Opening and closing
//------------------------------------------------------------------------------
/**
 * @brief Runs a statement and opens a cursor over its records.
 *
 * @param[in,out] _db          the handle.
 * @param[out]    _cursor      receives the cursor; `NULL` on failure.
 * @param[in]     _cypher      the statement.
 * @param[in]     _parameters  its parameters; may be `NULL` when `_count` is 0.
 * @param[in]     _count       how many parameters.
 * @return as d_neo4j_exec_params (neo4j_query.h). A failure the server meets
 *         while it makes the records comes later, from the call that reads
 *         them.
 * @post On success the caller closes `*_cursor` with d_neo4j_cursor_close,
 *       before the handle or after it: a cursor whose handle has closed is
 *       done.
 */
int
d_neo4j_query_cursor(
    struct dj_neo4j*             _db,
    struct dj_neo4j_cursor**     _cursor,
    const char*                  _cypher,
    const struct dj_neo4j_entry* _parameters,
    size_t                       _count
) D_NOTHROW;

// closes a cursor, letting go the records not read, and says whether the
// statement went well, as far as the server ran it: 0, or its failure, or the
// connection's. A cursor the program cut short, by ending its transaction or
// closing its handle, went well. NULL is accepted, and is 0
int
d_neo4j_cursor_close(
    struct dj_neo4j_cursor* _cursor
) D_NOTHROW;

// 1.2    Columns
//------------------------------------------------------------------------------
// columns - how many values each record has, and a column's name as the
// statement gives it; 0, and NULL for a column there is not, and for a NULL
// cursor
size_t
d_neo4j_cursor_column_count(
    const struct dj_neo4j_cursor* _cursor
) D_NOTHROW;

const char*
d_neo4j_cursor_column_name(
    const struct dj_neo4j_cursor* _cursor,
    size_t                        _column
) D_NOTHROW;

// 1.3    Reading
//------------------------------------------------------------------------------
/**
 * @brief Reads the next record.
 *
 * @param[in,out] _cursor  the cursor.
 * @param[out]    _record  receives the record, an array of as many values as
 *                         there are columns, which lives until the cursor is
 *                         read again or closed; `NULL` when the records are
 *                         done.
 * @return 0, with a record or without; the server's code for a failure it met
 *         making the records, or for the transaction's end, which ends the
 *         cursor; the connection's failure; D_NEO4J_LAYER_NO_MEMORY, or
 *         D_NEO4J_LAYER_TOO_DEEP for a record with a value nested deeper than
 *         D_CFG_NEO4J_DEPTH_MAX, which is passed over, so that the next call
 *         reads the one after it; D_DB_INVALID_ARGUMENT for a `NULL` argument.
 */
int
d_neo4j_cursor_next(
    struct dj_neo4j_cursor*       _cursor,
    const struct dj_neo4j_value** _record
) D_NOTHROW;

/**
 * @brief Reads the next records, up to a page, as rows.
 *
 * @param[in,out] _cursor  the cursor.
 * @param[in]     _max     the most to read, at least 1.
 * @param[out]    _rows    receives the rows, as neo4j_query.h's are - fewer
 *                         than `_max`, none possibly, when the records are
 *                         done; written only on success.
 * @return as d_neo4j_cursor_next, a failure passing over the whole page;
 *         D_NEO4J_LAYER_TOO_LARGE for a value whose text passes
 *         D_CFG_NEO4J_MESSAGE_MAX; D_DB_INVALID_ARGUMENT also for a `_max` of
 *         0.
 * @post On success the caller releases `_rows` with d_db_rows_free.
 */
int
d_neo4j_cursor_fetch(
    struct dj_neo4j_cursor* _cursor,
    size_t                  _max,
    struct dj_db_rows*      _rows
) D_NOTHROW;

// whether the cursor's records are done, or it failed; true for a NULL cursor.
// One may turn out to be done only when it is read
bool
d_neo4j_cursor_is_done(
    const struct dj_neo4j_cursor* _cursor
) D_NOTHROW;

D_EXTERN_C_END

#endif  // defined(INT64_MAX)


#endif  // DJINTERP_C_DB_NEO4J_CURSOR_H
