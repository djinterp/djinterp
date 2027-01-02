/*******************************************************************************
* djinterp [db]                                              neo4j_transaction.h
*
* Transactions: begun and ended by the program, or run by the layer, which runs
* them again when the server says that would help.
*   A cluster, and two transactions that lock the same nodes, can end a
* transaction through no fault of its own. The server says so in its code
* (d_neo4j_result_is_transient), and the work is right to run once more. That is
* what d_neo4j_transact does, as the managed transactions of Neo4j's own drivers
* do, so it is the one to use where the work can be a function.
*   A statement that fails in a transaction fails the transaction: until it is
* rolled back, every statement after it answers
* D_NEO4J_ERROR_TRANSACTION_MARKED_AS_FAILED without being sent.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/db/c/neo4j/neo4j_transaction.h"
*     static int move(struct dj_neo4j* db, void* user)
*     {
*         return d_neo4j_exec_params(db, "MATCH ...", user, 2);
*     }
*     d_neo4j_transact(db, NULL, move, parameters);
*
*   or d_neo4j_begin, the statements, and d_neo4j_commit or d_neo4j_rollback.
*
* OPTIONS
* -------
*   Those of neo4j_transaction_options.h, which this header includes: whether a
* transaction only reads, how long it may take, and what the server lists it as.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. cfg_neo4j_common.h's D_CFG_NEO4J builds
* the layer over net or as stubs.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/db/c/neo4j/neo4j_transaction.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  Work
         1.  dj_neo4j_work_fn
2.  TRANSACTIONS
    ------------
    1.  Beginning
    2.  Ending
    3.  State
    4.  Managed transactions
*/

#ifndef DJINTERP_C_DB_NEO4J_TRANSACTION_H
#define DJINTERP_C_DB_NEO4J_TRANSACTION_H 1

// djinterp
#include "../../../../c/djinterp.h"       // framework root
#include "./neo4j_common.h"               // dj_neo4j, the layer's results
#include "./neo4j_transaction_options.h"  // dj_neo4j_transaction_options
// re_std
#include "../../../../../re_std/c/cstdint/dstdint.h"  // INT64_MAX: the floor


// 64-bit floor: this header needs a 64-bit integer type, which dstdint.h
// declares only where the build can spell one. Below it - ISO strict C++98
// wherever int64_t is `long long`: a 32-bit target, 64-bit Windows or macOS -
// the header compiles to nothing.
#if defined(INT64_MAX)

D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    Work
//------------------------------------------------------------------------------
// 1.1.1
// dj_neo4j_work_fn
//   function pointer: a transaction's work: statements run through the handle,
// and nothing that begins or ends a transaction. It may be run more than once,
// so it changes nothing outside the database that a second run would change
// again. It returns 0 for the transaction to be committed, and anything else
// for it to be rolled back: the result of the statement that failed, so that
// d_neo4j_transact knows whether to run it again, or a value of its own.
typedef int (*dj_neo4j_work_fn)(
    struct dj_neo4j* _db,
    void*            _user
);


//==============================================================================
// 2.  TRANSACTIONS
//==============================================================================

// 2.1    Beginning
//------------------------------------------------------------------------------
// beginning - each begins a transaction in the database in use: one that may
// write, or one as its options say (NULL as the first). Each returns 0; the
// server's code; D_DB_UNSUPPORTED where a transaction is open already, which
// Neo4j does not nest; the connection's failure; or D_DB_INVALID_ARGUMENT for a
// NULL handle, a negative timeout, or metadata that cannot be sent
int
d_neo4j_begin(
    struct dj_neo4j* _db
) D_NOTHROW;

int
d_neo4j_begin_with(
    struct dj_neo4j*                           _db,
    const struct dj_neo4j_transaction_options* _options
) D_NOTHROW;

// 2.2    Ending
//------------------------------------------------------------------------------
// ending - _commit makes the transaction's changes last, and _rollback undoes
// them; either way the transaction is over, whatever is returned, and its
// cursors with it. A commit whose answer was lost with the connection may have
// been made or not. A failed transaction is rolled back by either, _commit
// answering D_NEO4J_ERROR_TRANSACTION_MARKED_AS_FAILED. Each returns 0; the
// server's code; the connection's failure; D_DB_UNSUPPORTED where no
// transaction is open; or D_DB_INVALID_ARGUMENT for a NULL handle
int
d_neo4j_commit(
    struct dj_neo4j* _db
) D_NOTHROW;

int
d_neo4j_rollback(
    struct dj_neo4j* _db
) D_NOTHROW;

// 2.3    State
//------------------------------------------------------------------------------
// state - whether a transaction is open, and whether it is open and has failed,
// so that all that is left is to roll it back; false for a NULL handle
bool
d_neo4j_in_transaction(
    const struct dj_neo4j* _db
) D_NOTHROW;

bool
d_neo4j_in_failed_transaction(
    const struct dj_neo4j* _db
) D_NOTHROW;

// 2.4    Managed transactions
//------------------------------------------------------------------------------
/**
 * @brief Runs work in a transaction of its own, commits it, and runs it again
 *        when it failed in a way that may pass.
 *
 * @note Between one try and the next it waits, a second at first and twice as
 *       long each time, give or take a fifth, for as long as its options allow.
 *       A connection that was lost is made again first (d_neo4j_reconnect), so
 *       that neo4j:// finds the cluster's new leader. A commit whose answer was
 *       lost is not tried again, since it may have been made: the caller learns
 *       of it as the connection's failure.
 *
 * @param[in,out] _db       the handle, with no transaction open.
 * @param[in]     _options  how each transaction is begun, and how long to go
 *                          on; `NULL` for the defaults.
 * @param[in]     _work     the work.
 * @param[in]     _user     passed to it.
 * @return 0 once a transaction is committed; what `_work` returned, where that
 *         is no failure that may pass, or the time is up; what beginning or
 *         committing returned; D_DB_UNSUPPORTED where a transaction is open;
 *         D_DB_INVALID_ARGUMENT for a `NULL` handle or `_work`.
 */
int
d_neo4j_transact(
    struct dj_neo4j*                           _db,
    const struct dj_neo4j_transaction_options* _options,
    dj_neo4j_work_fn                           _work,
    void*                                      _user
) D_NOTHROW;

D_EXTERN_C_END

#endif  // defined(INT64_MAX)


#endif  // DJINTERP_C_DB_NEO4J_TRANSACTION_H
