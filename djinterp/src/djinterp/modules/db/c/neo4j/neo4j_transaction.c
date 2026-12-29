/*******************************************************************************
* djinterp [db]                                              neo4j_transaction.c
*
* Implementation of neo4j_transaction.h: transactions the program ends, and
* those the layer runs until they succeed.
*   A transaction that failed is over at the server already, which was told to
* RESET when it did (neo4j_session.c), so ending it costs no round trip. One
* that is rolled back with results still open is RESET as well: letting each
* result go would have the server make all of it first.
*   Whether a transaction may be run again turns on one moment: from when the
* COMMIT leaves until its answer comes, nobody on this side can say whether it
* was made. A connection lost then is reported and never followed by another
* try.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/db/c/neo4j/neo4j_transaction.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "../../../../../../inc/djinterp/modules/db/c/neo4j/neo4j_transaction.h"  // corresponding header
// std
#include <stddef.h>  // size_t
#include <string.h>  // memset
// djinterp
#include "../../../../../../inc/djinterp/c/dtime.h"  // d_monotonic_time_ms, d_sleep_ms
#include "../../../../../../inc/djinterp/modules/db/c/db_common.h"  // D_DB_*
#include "../../../../../../inc/djinterp/modules/db/c/neo4j/neo4j_common.h"  // the results
#include "../../../../../../inc/djinterp/modules/db/c/neo4j/neo4j_connection.h"  // d_neo4j_reconnect
#include "../../../../../../inc/djinterp/modules/db/c/neo4j/neo4j_value.h"  // d_neo4j_value_null
#include "../../../../../../inc/djinterp/modules/db/config/c/neo4j/cfg_neo4j_common.h"  // D_INTERNAL_NEO4J
#include "./neo4j_internal.h"  // struct dj_neo4j, the session
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // int64_t

#if (D_INTERNAL_NEO4J == 1)


//==============================================================================
// FILE-LOCAL DEFINITIONS
//==============================================================================

// RETRY_MS
//   constant: how long d_neo4j_transact goes on where its options do not say,
// as Neo4j's own drivers do.
static const int64_t RETRY_MS = 30000;

// PAUSE_MS
//   constant: how long it waits before the second try; each wait after it is
// twice as long.
static const int64_t PAUSE_MS = 1000;


//==============================================================================
// 2.  TRANSACTIONS
//==============================================================================

// 2.1    Beginning
//------------------------------------------------------------------------------
/*
d_neo4j_begin
  Without options.
*/
int
d_neo4j_begin(
    struct dj_neo4j* _db
)
{
    return d_neo4j_begin_with(_db,
                              NULL);
}

/*
d_neo4j_begin_with
  Results left open are read into memory first, since the server begins a
transaction only where it runs nothing. A connection for reading has
transactions for reading.
*/
int
d_neo4j_begin_with(
    struct dj_neo4j*                           _db,
    const struct dj_neo4j_transaction_options* _options
)
{
    struct dj_neo4j_transaction_options options;  // filled before it is read
    struct dj_neo4j_value               metadata = d_neo4j_value_null();

    memset(&options,
           0,
           sizeof(options));

    if (_options)
    {
        options = *_options;
    }

    if (!_db)
    {
        return D_DB_INVALID_ARGUMENT;
    }

    if ( (options.timeout_ms < 0l) ||
         ( (!options.metadata) &&
           (options.metadata_count > 0u) ) )
    {
        return d_neo4j_internal_fail(_db,
                                     D_DB_INVALID_ARGUMENT,
                                     "a negative timeout, or metadata counted "
                                     "and not given");
    }

    if (_db->transaction)
    {
        return d_neo4j_internal_fail(_db,
                                     D_DB_UNSUPPORTED,
                                     "a transaction is open already, and Neo4j "
                                     "does not nest them");
    }

    int result = d_neo4j_internal_settle(_db);

    if (result != 0)
    {
        return result;
    }

    struct dj_internal_neo4j_writer writer =
        d_neo4j_internal_request(_db,
                                 D_INTERNAL_NEO4J_REQUEST_BEGIN,
                                 1u);

    d_neo4j_internal_write_extra(_db,
                                 &writer,
                                 (_db->plan.access == D_NEO4J_ACCESS_READ)
                                     ? D_NEO4J_ACCESS_READ
                                     : options.access,
                                 options.timeout_ms,
                                 options.metadata,
                                 options.metadata_count);
    result = d_neo4j_internal_queue(_db,
                                    &writer);
    result = (result == 0) ? d_neo4j_internal_send(_db)
                           : result;
    result = (result == 0) ? d_neo4j_internal_answer(_db,
                                                     &metadata)
                           : result;

    if (d_neo4j_result_is_server(result))
    {
        d_neo4j_internal_recover(_db,
                                 0u);
    }

    _db->transaction = (result == 0);

    return result;
}

// 2.2    Ending
//------------------------------------------------------------------------------
/**
 * @brief Checks that there is a transaction to end.
 *
 * @param[in,out] _db  the handle; may be `NULL`.
 * @return 0, or what d_neo4j_commit and d_neo4j_rollback return, recorded.
 */
static
int
d_internal_check_open(
    struct dj_neo4j* _db
)
{
    if (!_db)
    {
        return D_DB_INVALID_ARGUMENT;
    }

    if (!_db->transport)
    {
        return d_neo4j_internal_fail(_db,
                                     D_NEO4J_LAYER_CLOSED,
                                     "the connection to %s is closed, and its "
                                     "transaction went with it",
                                     _db->address);
    }

    return (_db->transaction)
               ? 0
               : d_neo4j_internal_fail(_db,
                                       D_DB_UNSUPPORTED,
                                       "no transaction is open");
}

/**
 * @brief Commits the open transaction, and says whether it is known what came
 *        of that.
 *
 * @param[in,out] _db       the handle.
 * @param[out]    _unknown  receives whether the COMMIT left and its answer did
 *                          not come.
 * @return as d_neo4j_commit.
 */
static
int
d_internal_commit(
    struct dj_neo4j* _db,
    bool*            _unknown
)
{
    struct dj_neo4j_value metadata = d_neo4j_value_null();
    int                   result   = d_internal_check_open(_db);

    *_unknown = false;

    if (result != 0)
    {
        return result;
    }

    // results still open are let go first
    result = (_db->failed) ? 0
                           : d_neo4j_internal_let_go(_db);

    if (result != 0)
    {
        return result;
    }

    if (_db->failed)
    {
        result = d_neo4j_internal_fail(
            _db,
            D_NEO4J_ERROR_TRANSACTION_MARKED_AS_FAILED,
            "a statement of this transaction failed, so it was rolled back");
    }
    else
    {
        const struct dj_internal_neo4j_writer writer =
            d_neo4j_internal_request(_db,
                                     D_INTERNAL_NEO4J_REQUEST_COMMIT,
                                     0u);

        result = d_neo4j_internal_queue(_db,
                                        &writer);
        result = (result == 0) ? d_neo4j_internal_send(_db)
                               : result;
        result = (result == 0) ? d_neo4j_internal_answer(_db,
                                                         &metadata)
                               : result;
        *_unknown = d_neo4j_result_is_connection(result);
    }

    // one the server refused, or that never left, is undone there
    if ( (result != 0)   &&
         (!_db->failed)  &&
         (_db->transport) )
    {
        d_neo4j_internal_recover(_db,
                                 0u);
    }

    if (result == 0)
    {
        d_neo4j_internal_keep_bookmark(_db,
                                       &metadata);
    }

    _db->transaction = false;
    _db->failed      = false;

    return result;
}

/*
d_neo4j_commit
  What is not known of it is the connection's failure, and the caller's to see.
*/
int
d_neo4j_commit(
    struct dj_neo4j* _db
)
{
    bool unknown = false;

    return d_internal_commit(_db,
                             &unknown);
}

/*
d_neo4j_rollback
  One that failed is over at the server already.
*/
int
d_neo4j_rollback(
    struct dj_neo4j* _db
)
{
    int result = d_internal_check_open(_db);

    if (result != 0)
    {
        return result;
    }

    result = (_db->failed) ? 0
                           : d_neo4j_internal_roll_back(_db);
    _db->transaction = false;
    _db->failed      = false;

    return result;
}

// 2.3    State
//------------------------------------------------------------------------------
/*
d_neo4j_in_transaction
  A failed one is still open to the program.
*/
bool
d_neo4j_in_transaction(
    const struct dj_neo4j* _db
)
{
    return ( (_db) &&
             (_db->transaction) );
}

/*
d_neo4j_in_failed_transaction
  Set where the server was RESET with a transaction open.
*/
bool
d_neo4j_in_failed_transaction(
    const struct dj_neo4j* _db
)
{
    return ( (_db)               &&
             (_db->transaction)  &&
             (_db->failed) );
}

// 2.4    Managed transactions
//------------------------------------------------------------------------------
/**
 * @brief Runs work once, in a transaction of its own.
 *
 * @param[in,out] _db       the handle.
 * @param[in]     _options  how the transaction is begun.
 * @param[in]     _work     the work.
 * @param[in]     _user     passed to it.
 * @param[out]    _final    receives whether the result may not be followed by
 *                          another try: a commit nobody can say was made.
 * @return as d_neo4j_transact, for one try. The handle's last failure is that
 *         of what is returned, not of the rollback after it.
 */
static
int
d_internal_try(
    struct dj_neo4j*                           _db,
    const struct dj_neo4j_transaction_options* _options,
    dj_neo4j_work_fn                           _work,
    void*                                      _user,
    bool*                                      _final
)
{
    int result = d_neo4j_begin_with(_db,
                                    _options);

    *_final = false;

    if (result != 0)
    {
        return result;
    }

    result = _work(_db,
                   _user);

    if (result == 0)
    {
        return d_internal_commit(_db,
                                 _final);
    }

    // nothing to roll back where the connection went, or the work ended it
    if (_db->transaction)
    {
        _db->quiet = true;
        (void)d_neo4j_rollback(_db);
        _db->quiet = false;
    }

    return result;
}

/**
 * @brief Waits before the next try.
 *
 * @param[in] _db     the handle, whose place in memory tells one from another.
 * @param[in] _pause  about how long, in milliseconds.
 *
 * Give or take a fifth, so that transactions that failed on one another do not
 * all come back at the same moment.
 */
static
void
d_internal_wait(
    const struct dj_neo4j* _db,
    int64_t                _pause
)
{
    const int64_t fifth = _pause / 5;
    const int64_t place = (int64_t)(((size_t)_db >> 4) & 0xFFFFu);
    const int64_t more  = (d_monotonic_time_ms() + place) % ((2 * fifth) + 1);

    (void)d_sleep_ms((unsigned long)((_pause - fifth) + more));

    return;
}

/**
 * @brief Whether a failure is of the server the connection goes to rather than
 *        of the transaction, so that the next try wants another connection.
 *
 * @param[in] _db      the handle.
 * @param[in] _result  the failure, one that may pass.
 * @return `true` where the connection is gone, is to a server that no longer
 *         leads, or was signed in for too long.
 */
static
bool
d_internal_wants_another(
    const struct dj_neo4j* _db,
    int                    _result
)
{
    return ( (!_db->transport)                                            ||
             (_result == D_NEO4J_ERROR_CLUSTER_NOT_A_LEADER)              ||
             (_result ==
                  D_NEO4J_ERROR_GENERAL_FORBIDDEN_ON_READ_ONLY_DATABASE)  ||
             (_result == D_NEO4J_ERROR_SECURITY_AUTHORIZATION_EXPIRED) );
}

/*
d_neo4j_transact
  The time allowed is measured to the end of the next wait, so none is begun
that would outlast it. A connection of the program's own cannot be made again,
so its loss is final.
*/
int
d_neo4j_transact(
    struct dj_neo4j*                           _db,
    const struct dj_neo4j_transaction_options* _options,
    dj_neo4j_work_fn                           _work,
    void*                                      _user
)
{
    if ( (!_db) ||
         (!_work) )
    {
        return D_DB_INVALID_ARGUMENT;
    }

    if (_db->transaction)
    {
        return d_neo4j_internal_fail(_db,
                                     D_DB_UNSUPPORTED,
                                     "a transaction is open already, and Neo4j "
                                     "does not nest them");
    }

    const int64_t allowed = ( (_options) &&
                              (_options->retry_ms != 0l) )
                                ? (int64_t)_options->retry_ms
                                : RETRY_MS;
    const int64_t start   = d_monotonic_time_ms();
    bool          final   = false;
    int           result  = d_internal_try(_db,
                                           _options,
                                           _work,
                                           _user,
                                           &final);

    for (int64_t pause = PAUSE_MS;
         ( (!final) &&
           (d_neo4j_result_is_transient(result)) );
         pause *= 2)
    {
        const bool another = d_internal_wants_another(_db,
                                                      result);

        if ( (((d_monotonic_time_ms() - start) + pause) > allowed) ||
             ( (another) &&
               (_db->given) ) )
        {
            break;
        }

        d_internal_wait(_db,
                        pause);
        result = (another) ? d_neo4j_reconnect(_db)
                           : 0;
        result = (result == 0) ? d_internal_try(_db,
                                                _options,
                                                _work,
                                                _user,
                                                &final)
                               : result;
    }

    return result;
}

#else


//==============================================================================
// WITHOUT SOCKETS
//==============================================================================
// Built as stubs (D_CFG_NEO4J 0), nothing can be begun: each function reports
// D_DB_UNSUPPORTED, or false.

/*
d_neo4j_begin
  Without a server, D_DB_UNSUPPORTED.
*/
int
d_neo4j_begin(
    struct dj_neo4j* _db
)
{
    (void)_db;

    return D_DB_UNSUPPORTED;
}

/*
d_neo4j_begin_with
  Without a server, D_DB_UNSUPPORTED.
*/
int
d_neo4j_begin_with(
    struct dj_neo4j*                           _db,
    const struct dj_neo4j_transaction_options* _options
)
{
    (void)_db;
    (void)_options;

    return D_DB_UNSUPPORTED;
}

/*
d_neo4j_commit
  Without a server, D_DB_UNSUPPORTED.
*/
int
d_neo4j_commit(
    struct dj_neo4j* _db
)
{
    (void)_db;

    return D_DB_UNSUPPORTED;
}

/*
d_neo4j_rollback
  Without a server, D_DB_UNSUPPORTED.
*/
int
d_neo4j_rollback(
    struct dj_neo4j* _db
)
{
    (void)_db;

    return D_DB_UNSUPPORTED;
}

/*
d_neo4j_in_transaction
  Without a handle, false.
*/
bool
d_neo4j_in_transaction(
    const struct dj_neo4j* _db
)
{
    (void)_db;

    return false;
}

/*
d_neo4j_in_failed_transaction
  Without a handle, false.
*/
bool
d_neo4j_in_failed_transaction(
    const struct dj_neo4j* _db
)
{
    (void)_db;

    return false;
}

/*
d_neo4j_transact
  Without a server, D_DB_UNSUPPORTED, the work not run.
*/
int
d_neo4j_transact(
    struct dj_neo4j*                           _db,
    const struct dj_neo4j_transaction_options* _options,
    dj_neo4j_work_fn                           _work,
    void*                                      _user
)
{
    (void)_db;
    (void)_options;
    (void)_work;
    (void)_user;

    return D_DB_UNSUPPORTED;
}


#endif  // D_INTERNAL_NEO4J == 1
