/*******************************************************************************
* djinterp [db]                                                  neo4j_session.c
*
* Implementation of neo4j_internal.h's section 7: what keeps the server's state
* and this side's in step.
*   A statement is a RUN and, in the same breath, a PULL for its first records,
* so it takes one round trip where they are all. What comes back is read by
* whoever needs it: the cursor, a record at a time; or, before anything else may
* be sent, the handle, which keeps the records for the cursor to find. In a
* transaction the server holds several results open and each is asked for by its
* number; outside one it runs a single statement at a time, so a result left
* open is read to its end before the next.
*   A FAILURE has the server ignore everything until it is told to RESET, which
* also ends its transaction. The layer does so at once: the handle is then ready
* for the next statement, and a transaction that failed is only remembered here
* until the program rolls it back.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/db/c/neo4j/neo4j_session.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "./neo4j_internal.h"  // corresponding header
// std
#include <stdlib.h>  // free, malloc
#include <string.h>  // memcpy, memset, strlen
// djinterp
#include "../../../../../../inc/djinterp/modules/db/c/db_common.h"  // D_DB_*, dj_db_rows
#include "../../../../../../inc/djinterp/modules/db/c/neo4j/neo4j_common.h"  // the results
#include "../../../../../../inc/djinterp/modules/db/c/neo4j/neo4j_value.h"  // d_neo4j_value_find
#include "../../../../../../inc/djinterp/modules/db/config/c/neo4j/cfg_neo4j_common.h"  // D_INTERNAL_NEO4J*
#include "../db_internal.h"  // dj_internal_db_buffer, dj_internal_db_rows
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // int64_t

#if (D_INTERNAL_NEO4J == 1)


//==============================================================================
// FILE-LOCAL DEFINITIONS
//==============================================================================

// EVERYTHING
//   constant: what a PULL or a DISCARD asks for where it asks for all.
static const int64_t EVERYTHING = -1;

// dj_internal_neo4j_column
//   struct: what a page's values in one column are.
struct dj_internal_neo4j_column
{
    enum dj_neo4j_type type;   // NULL: nothing else was seen
    bool               mixed;  // more than one
};


//==============================================================================
// 7.  THE SESSION
//==============================================================================

// 7.1    Settling
//------------------------------------------------------------------------------
/**
 * @brief Keeps what the server said of a statement whose records are done.
 *
 * @param[in,out] _db              the handle.
 * @param[in]     _metadata        the last SUCCESS's map, in `scratch`.
 * @param[in]     _in_transaction  whether a transaction ran it.
 * @param[in]     _available_ms    how long its first record took; -1: not said.
 *
 * The map's arena is traded for the last summary's, so nothing is copied and
 * nothing can fail. Outside a transaction the statement was one of its own, now
 * committed, and its bookmark is here.
 */
static
void
d_internal_keep_summary(
    struct dj_neo4j*             _db,
    const struct dj_neo4j_value* _metadata,
    bool                         _in_transaction,
    int64_t                      _available_ms
)
{
    const struct dj_internal_neo4j_arena before = _db->summary_arena;

    if (!_in_transaction)
    {
        d_neo4j_internal_keep_bookmark(_db,
                                       _metadata);
    }

    _db->summary       = *_metadata;
    _db->available_ms  = _available_ms;
    _db->summary_arena = _db->scratch;
    _db->scratch       = before;

    return;
}

/**
 * @brief Asks the server for more of a cursor's records, or to let them go.
 *
 * @param[in,out] _db      the handle, nothing on its way.
 * @param[in,out] _cursor  the cursor, of which the server has more.
 * @param[in]     _tag     PULL's tag or DISCARD's.
 * @param[in]     _count   how many records; EVERYTHING for all.
 * @return 0, or a failure, recorded, the connection closed: a request this
 *         small is refused only where there is no memory at all.
 */
static
int
d_internal_ask(
    struct dj_neo4j*        _db,
    struct dj_neo4j_cursor* _cursor,
    unsigned                _tag,
    int64_t                 _count
)
{
    const bool numbered = (_cursor->query >= 0);
    struct dj_internal_neo4j_writer writer = d_neo4j_internal_request(_db,
                                                                      _tag,
                                                                      1u);

    d_neo4j_internal_write_map(&writer,
                               (numbered) ? 2u
                                          : 1u);
    d_neo4j_internal_write_text(&writer,
                                "n");
    d_neo4j_internal_write_integer(&writer,
                                   _count);

    if (numbered)
    {
        d_neo4j_internal_write_text(&writer,
                                    "qid");
        d_neo4j_internal_write_integer(&writer,
                                       _cursor->query);
    }

    int result = d_neo4j_internal_queue(_db,
                                        &writer);

    if (result != 0)
    {
        d_neo4j_internal_shut(_db,
                              false,
                              result);

        return result;
    }

    result = d_neo4j_internal_send(_db);

    if (result == 0)
    {
        _cursor->state = D_INTERNAL_NEO4J_CURSOR_COMING;
        _db->coming    = _cursor;
    }

    return result;
}

/**
 * @brief Reads the next message of the cursor whose records are on their way.
 *
 * @param[in,out] _db     the handle, with such a cursor.
 * @param[out]    _bytes  receives a record's one field, in `reply`; `NULL` at
 *                        the end of what was asked for, the cursor then saying
 *                        whether the server has more.
 * @param[out]    _size   receives its size.
 * @return 0; the server's failure, which has ended the cursor; or the
 *         connection's.
 */
static
int
d_internal_read_coming(
    struct dj_neo4j*      _db,
    const unsigned char** _bytes,
    size_t*               _size
)
{
    struct dj_neo4j_cursor* const   cursor   = _db->coming;
    struct dj_neo4j_value           metadata = d_neo4j_value_null();
    struct dj_internal_neo4j_reader reader;  // filled before it is read
    unsigned                        tag      = 0u;
    bool                            more     = false;

    *_bytes = NULL;
    *_size  = 0u;

    int result = d_neo4j_internal_receive(_db,
                                          &tag,
                                          &reader);

    if (result != 0)
    {
        return result;
    }

    if (tag == D_INTERNAL_NEO4J_REPLY_RECORD)
    {
        *_bytes = reader.at;
        *_size  = (size_t)(reader.end - reader.at);

        return 0;
    }

    if (tag == D_INTERNAL_NEO4J_REPLY_IGNORED)
    {
        return d_neo4j_internal_broken(_db,
                                       "it ignored a request that nothing "
                                       "before had failed");
    }

    result = d_neo4j_internal_metadata(_db,
                                       &reader,
                                       &metadata);

    if (result != 0)
    {
        return result;
    }

    _db->coming = NULL;

    // the statement failed as it made its records
    if (tag == D_INTERNAL_NEO4J_REPLY_FAILURE)
    {
        result = d_neo4j_internal_fail_reply(_db,
                                             &metadata);
        d_neo4j_internal_copy_failure(&cursor->failure,
                                      &_db->last);
        cursor->state = D_INTERNAL_NEO4J_CURSOR_ENDED;
        cursor->cut   = false;
        d_neo4j_internal_recover(_db,
                                 0u);

        return result;
    }

    (void)d_neo4j_value_to_bool(d_neo4j_value_find(&metadata,
                                                   "has_more"),
                                &more);
    cursor->state = (more) ? D_INTERNAL_NEO4J_CURSOR_MORE
                           : D_INTERNAL_NEO4J_CURSOR_ENDED;

    if (!more)
    {
        d_internal_keep_summary(_db,
                                &metadata,
                                cursor->in_transaction,
                                cursor->available_ms);
    }

    return 0;
}

/**
 * @brief Keeps a record for its cursor to find.
 *
 * @param[in,out] _cursor  the cursor.
 * @param[in]     _bytes   the record's field.
 * @param[in]     _size    its size.
 *
 * Without memory for it the cursor is cut short there: what was kept before it
 * is still read, and then why there is no more.
 */
static
void
d_internal_keep_record(
    struct dj_neo4j_cursor* _cursor,
    const unsigned char*    _bytes,
    size_t                  _size
)
{
    struct dj_internal_db_buffer* const kept = &_cursor->kept;

    // after one that was lost none is kept
    if (_cursor->failure.result != 0)
    {
        return;
    }

    if (!d_internal_db_buffer_reserve(kept,
                                      sizeof(_size) + _size))
    {
        d_neo4j_internal_set_failure(&_cursor->failure,
                                     D_NEO4J_LAYER_NO_MEMORY,
                                     "out of memory for the records read ahead "
                                     "of the cursor");

        return;
    }

    (void)d_internal_db_buffer_append(kept,
                                      &_size,
                                      sizeof(_size));
    (void)d_internal_db_buffer_append(kept,
                                      _bytes,
                                      _size);

    return;
}

/**
 * @brief Records that the connection is closed.
 *
 * @param[in,out] _db  the handle.
 * @return D_NEO4J_LAYER_CLOSED.
 */
static
int
d_internal_closed(
    struct dj_neo4j* _db
)
{
    return d_neo4j_internal_fail(_db,
                                 D_NEO4J_LAYER_CLOSED,
                                 "the connection to %s is closed",
                                 _db->address);
}

/**
 * @brief Reads what is on its way to the end of what was asked for, and keeps
 *        it.
 *
 * @param[in,out] _db  the handle.
 * @return 0, a failure of the server's being its cursor's; or the connection's
 *         failure.
 */
static
int
d_internal_drain(
    struct dj_neo4j* _db
)
{
    while (_db->coming)
    {
        struct dj_neo4j_cursor* const cursor = _db->coming;
        const unsigned char*          bytes  = NULL;
        size_t                        size   = 0u;
        const int                     result = d_internal_read_coming(_db,
                                                                      &bytes,
                                                                      &size);

        // the connection went: with what was read, or after a failure of the
        // cursor's statement, which is not the caller's
        if (!_db->transport)
        {
            return (d_neo4j_result_is_server(result))
                       ? d_internal_closed(_db)
                       : result;
        }

        if (bytes)
        {
            d_internal_keep_record(cursor,
                                   bytes,
                                   size);
        }
    }

    return 0;
}

/*
d_neo4j_internal_settle
  Outside a transaction at most one cursor has more to come, since every
statement settles what came before it. Where the memory for its records has run
out, the rest is let go.
*/
int
d_neo4j_internal_settle(
    struct dj_neo4j* _db
)
{
    if (!_db->transport)
    {
        return d_internal_closed(_db);
    }

    int result = d_internal_drain(_db);

    for (struct dj_neo4j_cursor* cursor = _db->cursors;
         ( (cursor)       &&
           (result == 0)  &&
           (!_db->transaction) );
         cursor = cursor->next)
    {
        if (cursor->state != D_INTERNAL_NEO4J_CURSOR_MORE)
        {
            continue;
        }

        result = d_internal_ask(_db,
                                cursor,
                                (cursor->failure.result == 0)
                                    ? D_INTERNAL_NEO4J_REQUEST_PULL
                                    : D_INTERNAL_NEO4J_REQUEST_DISCARD,
                                EVERYTHING);
        result = (result == 0) ? d_internal_drain(_db)
                               : result;
    }

    return result;
}

/*
d_neo4j_internal_recover
  The server answers what was sent after the failure with an IGNORED each, and
then RESET with a SUCCESS.
*/
void
d_neo4j_internal_recover(
    struct dj_neo4j* _db,
    unsigned         _awaiting
)
{
    const struct dj_internal_neo4j_writer writer =
        d_neo4j_internal_request(_db,
                                 D_INTERNAL_NEO4J_REQUEST_RESET,
                                 0u);
    struct dj_internal_neo4j_reader reader;  // filled before it is read
    unsigned                        tag = 0u;

    const bool quiet = _db->quiet;

    _db->quiet = true;

    int result = d_neo4j_internal_queue(_db,
                                        &writer);

    if (result != 0)
    {
        d_neo4j_internal_shut(_db,
                              false,
                              result);
    }

    result = (result == 0) ? d_neo4j_internal_send(_db)
                           : result;

    for (unsigned i = 0u;
         ( (i <= _awaiting) &&
           (result == 0) );
         ++i)
    {
        const unsigned due = (i < _awaiting) ? D_INTERNAL_NEO4J_REPLY_IGNORED
                                             : D_INTERNAL_NEO4J_REPLY_SUCCESS;

        result = d_neo4j_internal_receive(_db,
                                          &tag,
                                          &reader);

        if ( (result == 0) &&
             (tag != due) )
        {
            result = d_neo4j_internal_broken(_db,
                                             "it did not take a RESET");
        }
    }

    _db->quiet = quiet;

    // the server's is gone; this side's is rolled back by the program
    if (_db->transaction)
    {
        _db->failed = true;
        d_neo4j_internal_end_cursors(
            _db,
            D_NEO4J_ERROR_TRANSACTION_MARKED_AS_FAILED,
            "the cursor's transaction failed before the rest of its records "
            "came",
            true);
    }

    return;
}

// 7.2    Statements
//------------------------------------------------------------------------------
/**
 * @brief Queues a statement, and the request for its first records.
 *
 * @param[in,out] _db          the handle.
 * @param[in]     _cypher      the statement.
 * @param[in]     _parameters  its parameters.
 * @param[in]     _count       how many.
 * @return 0, or the writer's failure, recorded, nothing left queued.
 */
static
int
d_internal_queue_run(
    struct dj_neo4j*             _db,
    const char*                  _cypher,
    const struct dj_neo4j_entry* _parameters,
    size_t                       _count
)
{
    struct dj_internal_neo4j_writer writer =
        d_neo4j_internal_request(_db,
                                 D_INTERNAL_NEO4J_REQUEST_RUN,
                                 3u);

    d_neo4j_internal_write_text(&writer,
                                _cypher);
    d_neo4j_internal_write_entries(&writer,
                                   _parameters,
                                   _count,
                                   0u);

    // a statement of its own says what a BEGIN would
    if (_db->transaction)
    {
        d_neo4j_internal_write_map(&writer,
                                   0u);
    }
    else
    {
        d_neo4j_internal_write_extra(_db,
                                     &writer,
                                     _db->plan.access,
                                     0l,
                                     NULL,
                                     0u);
    }

    int result = d_neo4j_internal_queue(_db,
                                        &writer);

    if (result != 0)
    {
        return result;
    }

    writer = d_neo4j_internal_request(_db,
                                      D_INTERNAL_NEO4J_REQUEST_PULL,
                                      1u);
    d_neo4j_internal_write_map(&writer,
                               1u);
    d_neo4j_internal_write_text(&writer,
                                "n");
    d_neo4j_internal_write_integer(&writer,
                                   _db->plan.fetch);
    result = d_neo4j_internal_queue(_db,
                                    &writer);

    if (result != 0)
    {
        _db->output.length = 0u;
    }

    return result;
}

/**
 * @brief Puts a cursor in the handle's list, its records on their way.
 *
 * @param[in,out] _db        the handle.
 * @param[in,out] _cursor    the cursor, all zero.
 * @param[in]     _metadata  the map its RUN's SUCCESS has.
 */
static
void
d_internal_start_cursor(
    struct dj_neo4j*             _db,
    struct dj_neo4j_cursor*      _cursor,
    const struct dj_neo4j_value* _metadata
)
{
    _cursor->db             = _db;
    _cursor->next           = _db->cursors;
    _cursor->state          = D_INTERNAL_NEO4J_CURSOR_COMING;
    _cursor->in_transaction = _db->transaction;
    _cursor->query          = -1;
    _cursor->available_ms   = -1;
    _db->cursors            = _cursor;
    _db->coming             = _cursor;
    (void)d_neo4j_value_to_int64(d_neo4j_value_find(_metadata,
                                                    "qid"),
                                 &_cursor->query);
    (void)d_neo4j_value_to_int64(d_neo4j_value_find(_metadata,
                                                    "t_first"),
                                 &_cursor->available_ms);

    return;
}

/**
 * @brief Keeps a cursor's columns' names.
 *
 * @param[in,out] _db        the handle.
 * @param[in,out] _cursor    the cursor, in its list.
 * @param[in]     _metadata  the map its RUN's SUCCESS has.
 * @return 0; D_NEO4J_LAYER_NO_MEMORY, not yet recorded; or
 *         D_NEO4J_LAYER_PROTOCOL, recorded, where the answer names none.
 */
static
int
d_internal_name_columns(
    struct dj_neo4j*             _db,
    struct dj_neo4j_cursor*      _cursor,
    const struct dj_neo4j_value* _metadata
)
{
    const struct dj_neo4j_value* const fields = d_neo4j_value_find(_metadata,
                                                                   "fields");
    struct dj_internal_db_names names = { { NULL, 0u, 0u }, { NULL, 0u, 0u },
                                          0u };
    bool                        kept  = true;

    if ( (!fields) ||
         (fields->type != D_NEO4J_TYPE_LIST) )
    {
        return d_neo4j_internal_broken(_db,
                                       "a statement's answer does not name "
                                       "its columns");
    }

    for (size_t i = 0u;
         ( (i < fields->size) &&
           (kept) );
         ++i)
    {
        const char* name = "";

        (void)d_neo4j_value_to_text(&fields->as.items[i],
                                    &name);
        kept = d_internal_db_names_add(&names,
                                       name);
    }

    if ( (!kept) ||
         (!d_internal_db_names_finish(&names,
                                      &_cursor->columns)) )
    {
        d_internal_db_names_release(&names);

        return D_NEO4J_LAYER_NO_MEMORY;
    }

    return 0;
}

/*
d_neo4j_internal_run
  The cursor is made before anything is sent, so that running out of memory for
it costs no statement. One whose columns' names there is no room for is ended
again: the statement has run by then.
  Where nobody wants the records there is a cursor all the same, ended at once.
Its first are asked for and passed over, as Neo4j's own drivers have it: the
server makes the records of a statement that only reads as they are asked for,
and without that would neither run a procedure that returns some nor say that
the statement fails.
*/
int
d_neo4j_internal_run(
    struct dj_neo4j*             _db,
    const char*                  _cypher,
    const struct dj_neo4j_entry* _parameters,
    size_t                       _count,
    struct dj_neo4j_cursor**     _cursor
)
{
    struct dj_neo4j_value metadata = d_neo4j_value_null();
    int                   result   = d_neo4j_internal_settle(_db);

    if (result != 0)
    {
        return result;
    }

    if (_db->failed)
    {
        return d_neo4j_internal_fail(
            _db,
            D_NEO4J_ERROR_TRANSACTION_MARKED_AS_FAILED,
            "a statement of this transaction failed, and all that is left is "
            "to roll it back");
    }

    struct dj_neo4j_cursor* const cursor =
        (struct dj_neo4j_cursor*)malloc(sizeof(*cursor));

    if (!cursor)
    {
        return d_neo4j_internal_fail(_db,
                                     D_NEO4J_LAYER_NO_MEMORY,
                                     "out of memory for a cursor");
    }

    memset(cursor,
           0,
           sizeof(*cursor));
    result = d_internal_queue_run(_db,
                                  _cypher,
                                  _parameters,
                                  _count);
    result = (result == 0) ? d_neo4j_internal_send(_db)
                           : result;

    if (result == 0)
    {
        result = d_neo4j_internal_answer(_db,
                                         &metadata);

        // the request for the records is ignored
        if (d_neo4j_result_is_server(result))
        {
            d_neo4j_internal_recover(_db,
                                     1u);
        }
    }

    if (result != 0)
    {
        free(cursor);

        return result;
    }

    d_internal_start_cursor(_db,
                            cursor,
                            &metadata);

    if (!_cursor)
    {
        result = d_neo4j_internal_end(cursor);
        d_neo4j_internal_free_cursor(cursor);

        return result;
    }

    result = d_internal_name_columns(_db,
                                     cursor,
                                     &metadata);

    if (result != 0)
    {
        (void)d_neo4j_internal_end(cursor);
        d_neo4j_internal_free_cursor(cursor);

        return (result == D_NEO4J_LAYER_NO_MEMORY)
                   ? d_neo4j_internal_fail(_db,
                                           result,
                                           "out of memory for the columns' "
                                           "names")
                   : result;
    }

    *_cursor = cursor;

    return 0;
}

// 7.3    Records
//------------------------------------------------------------------------------
/*
d_neo4j_internal_decode
  A record is a list of its values, and nothing after it.
*/
int
d_neo4j_internal_decode(
    const unsigned char*            _bytes,
    size_t                          _size,
    size_t                          _columns,
    struct dj_internal_neo4j_arena* _arena,
    const struct dj_neo4j_value**   _values
)
{
    struct dj_internal_neo4j_reader reader = { _bytes, _bytes + _size, _arena,
                                               false };
    struct dj_neo4j_value           list   = d_neo4j_value_null();
    const int                       result =
        d_neo4j_internal_read_value(&reader,
                                    0u,
                                    &list);

    if (result != 0)
    {
        return result;
    }

    if ( (list.type != D_NEO4J_TYPE_LIST)  ||
         (list.size != _columns)           ||
         (reader.at != reader.end) )
    {
        return D_NEO4J_LAYER_PROTOCOL;
    }

    *_values = list.as.items;

    return 0;
}

/*
d_neo4j_internal_next
  What was read ahead comes first. Then, as long as there is something, the
server is asked for more, once what is on its way for another cursor has been
read; a failure there may end this one too, which the loop then finds. After a
record that was lost there is none: what followed it would read as if nothing
were missing.
*/
int
d_neo4j_internal_next(
    struct dj_neo4j_cursor* _cursor,
    const unsigned char**   _bytes,
    size_t*                 _size
)
{
    struct dj_neo4j* const              db   = _cursor->db;
    struct dj_internal_db_buffer* const kept = &_cursor->kept;

    *_bytes = NULL;
    *_size  = 0u;

    if (_cursor->kept_at < kept->length)
    {
        const char* const at = kept->data + _cursor->kept_at;

        memcpy(_size,
               at,
               sizeof(*_size));
        *_bytes           = (const unsigned char*)at + sizeof(*_size);
        _cursor->kept_at += sizeof(*_size) + *_size;

        return 0;
    }

    d_internal_db_buffer_release(kept);
    _cursor->kept_at = 0u;

    while ( (_cursor->state != D_INTERNAL_NEO4J_CURSOR_ENDED) &&
            (_cursor->failure.result == 0) )
    {
        int result = 0;

        if (db->coming == _cursor)
        {
            result = d_internal_read_coming(db,
                                            _bytes,
                                            _size);
        }
        else if (db->coming)
        {
            result = d_internal_drain(db);
        }
        else
        {
            result = d_internal_ask(db,
                                    _cursor,
                                    D_INTERNAL_NEO4J_REQUEST_PULL,
                                    db->plan.fetch);
        }

        if ( (result != 0) ||
             (*_bytes) )
        {
            return result;
        }
    }

    // done, or cut short: what the server may still have is let go
    return d_neo4j_internal_end(_cursor);
}

/*
d_neo4j_internal_end
  Records on their way come whether they are wanted or not, and are passed over;
those the server has not sent yet it is told to let go. A cursor's own failure
is the handle's last again, whatever has followed it since.
*/
int
d_neo4j_internal_end(
    struct dj_neo4j_cursor* _cursor
)
{
    struct dj_neo4j* const db    = _cursor->db;
    const unsigned char*   bytes = NULL;
    size_t                 size  = 0u;

    d_internal_db_buffer_release(&_cursor->kept);
    _cursor->kept_at = 0u;

    while (_cursor->state != D_INTERNAL_NEO4J_CURSOR_ENDED)
    {
        // each step ends the cursor where it fails
        if (db->coming == _cursor)
        {
            (void)d_internal_read_coming(db,
                                         &bytes,
                                         &size);
        }
        else if (db->coming)
        {
            (void)d_internal_drain(db);
        }
        else
        {
            (void)d_internal_ask(db,
                                 _cursor,
                                 D_INTERNAL_NEO4J_REQUEST_DISCARD,
                                 EVERYTHING);
        }
    }

    if ( (db) &&
         (_cursor->failure.result != 0) )
    {
        d_neo4j_internal_copy_failure(&db->last,
                                      &_cursor->failure);
    }

    return _cursor->failure.result;
}

/*
d_neo4j_internal_free_cursor
  A cursor whose handle has closed is in no list.
*/
void
d_neo4j_internal_free_cursor(
    struct dj_neo4j_cursor* _cursor
)
{
    if (_cursor->db)
    {
        struct dj_neo4j_cursor** link = &_cursor->db->cursors;

        while ( (*link) &&
                (*link != _cursor) )
        {
            link = &(*link)->next;
        }

        *link = (*link) ? (*link)->next
                        : NULL;
    }

    d_db_name_list_free(&_cursor->columns);
    d_internal_db_buffer_release(&_cursor->kept);
    d_internal_db_buffer_release(&_cursor->failure.text);
    d_neo4j_internal_arena_release(&_cursor->arena);
    free(_cursor);

    return;
}

/**
 * @brief Ends a cursor at a record that is none, with the connection it came
 *        over.
 *
 * @param[in,out] _cursor  the record's cursor.
 *
 * Nothing the server sent after that is believed, read ahead or not.
 */
static
void
d_internal_break_cursor(
    struct dj_neo4j_cursor* _cursor
)
{
    static const char HOW[] = "a record is no list of as many values as there "
                              "are columns";
    struct dj_neo4j* const db = _cursor->db;

    d_internal_db_buffer_release(&_cursor->kept);
    _cursor->cut = false;

    // the handle's words name the server, where there is a handle; and a cursor
    // still open ends as the connection goes
    if (db)
    {
        (void)d_neo4j_internal_broken(db,
                                      HOW);
        d_neo4j_internal_copy_failure(&_cursor->failure,
                                      &db->last);
    }
    else
    {
        d_neo4j_internal_set_failure(&_cursor->failure,
                                     D_NEO4J_LAYER_PROTOCOL,
                                     HOW);
    }

    return;
}

/*
d_neo4j_internal_fail_record
  A record of another shape than its statement's columns is a server that broke
the protocol. The other failures are of the one record, and the next call goes
on after it.
*/
int
d_neo4j_internal_fail_record(
    struct dj_neo4j_cursor* _cursor,
    int                     _result
)
{
    if (_result == D_NEO4J_LAYER_PROTOCOL)
    {
        d_internal_break_cursor(_cursor);

        return _result;
    }

    // a cursor whose handle has closed has nowhere to say why
    if (!_cursor->db)
    {
        return _result;
    }

    if (_result == D_NEO4J_LAYER_TOO_DEEP)
    {
        return d_neo4j_internal_fail(_cursor->db,
                                     _result,
                                     "a record has a value nested deeper than "
                                     "%u levels (D_CFG_NEO4J_DEPTH_MAX)",
                                     D_INTERNAL_NEO4J_DEPTH_MAX);
    }

    if (_result == D_NEO4J_LAYER_TOO_LARGE)
    {
        return d_neo4j_internal_fail(_cursor->db,
                                     _result,
                                     "a record has a value whose text takes "
                                     "more than %lu bytes "
                                     "(D_CFG_NEO4J_MESSAGE_MAX)",
                                     (unsigned long)
                                         D_INTERNAL_NEO4J_MESSAGE_MAX);
    }

    return d_neo4j_internal_fail(_cursor->db,
                                 _result,
                                 "out of memory for a record");
}

/**
 * @brief Reads up to a page of a cursor's records into a buffer, each after its
 *        size.
 *
 * @param[in,out] _cursor  the cursor.
 * @param[in]     _max     the most to read.
 * @param[in,out] _page    takes them.
 * @return as d_neo4j_internal_next, or D_NEO4J_LAYER_NO_MEMORY; recorded.
 */
static
int
d_internal_read_page(
    struct dj_neo4j_cursor*       _cursor,
    size_t                        _max,
    struct dj_internal_db_buffer* _page
)
{
    for (size_t i = 0u; i < _max; ++i)
    {
        const unsigned char* bytes  = NULL;
        size_t               size   = 0u;
        const int            result = d_neo4j_internal_next(_cursor,
                                                            &bytes,
                                                            &size);

        if ( (result != 0) ||
             (!bytes) )
        {
            return result;
        }

        if ( (!d_internal_db_buffer_append(_page,
                                           &size,
                                           sizeof(size))) ||
             (!d_internal_db_buffer_append(_page,
                                           bytes,
                                           size)) )
        {
            return d_neo4j_internal_fail_record(_cursor,
                                                D_NEO4J_LAYER_NO_MEMORY);
        }
    }

    return 0;
}

/**
 * @brief Notes the types of a record's values, a column each.
 *
 * @param[in,out] _columns  what is known of the columns.
 * @param[in]     _count    how many.
 * @param[in]     _values   the record.
 */
static
void
d_internal_note_types(
    struct dj_internal_neo4j_column* _columns,
    size_t                           _count,
    const struct dj_neo4j_value*     _values
)
{
    for (size_t i = 0u; i < _count; ++i)
    {
        const enum dj_neo4j_type type = _values[i].type;

        // a null is of every type
        if (type == D_NEO4J_TYPE_NULL)
        {
            continue;
        }

        _columns[i].mixed = ( (_columns[i].mixed) ||
                              ( (_columns[i].type != D_NEO4J_TYPE_NULL) &&
                                (_columns[i].type != type) ) );
        _columns[i].type  = type;
    }

    return;
}

/**
 * @brief Gives db_common.h's type for one of Neo4j's.
 *
 * @param[in] _type  the type.
 * @return the type a column of it has; D_DB_TYPE_NONE for null.
 */
static
enum dj_db_type
d_internal_column_type(
    enum dj_neo4j_type _type
)
{
    switch (_type)
    {
        case D_NEO4J_TYPE_BOOLEAN:
            return D_DB_TYPE_BOOLEAN;
        case D_NEO4J_TYPE_INTEGER:
            return D_DB_TYPE_BIG_INTEGER;
        case D_NEO4J_TYPE_FLOAT:
            return D_DB_TYPE_FLOATING_POINT;
        case D_NEO4J_TYPE_BYTES:
            return D_DB_TYPE_BINARY;
        case D_NEO4J_TYPE_STRING:
        case D_NEO4J_TYPE_DURATION:
        case D_NEO4J_TYPE_POINT:
        case D_NEO4J_TYPE_UNSUPPORTED:
            return D_DB_TYPE_STRING;
        case D_NEO4J_TYPE_DATE:
            return D_DB_TYPE_DATE;
        case D_NEO4J_TYPE_TIME:
        case D_NEO4J_TYPE_LOCAL_TIME:
            return D_DB_TYPE_TIME;
        case D_NEO4J_TYPE_LOCAL_DATE_TIME:
            return D_DB_TYPE_DATETIME;
        case D_NEO4J_TYPE_DATE_TIME:
            return D_DB_TYPE_TIMESTAMP;
        case D_NEO4J_TYPE_UUID:
            return D_DB_TYPE_UUID;
        case D_NEO4J_TYPE_LIST:
        case D_NEO4J_TYPE_MAP:
        case D_NEO4J_TYPE_NODE:
        case D_NEO4J_TYPE_RELATIONSHIP:
        case D_NEO4J_TYPE_PATH:
        case D_NEO4J_TYPE_VECTOR:
            return D_DB_TYPE_JSON;
        default:
            return D_DB_TYPE_NONE;
    }
}

/**
 * @brief Adds a value to rows under construction.
 *
 * @param[in,out] _rows   the builder.
 * @param[in]     _value  the value.
 * @return 0, or as d_neo4j_value_format.
 */
static
int
d_internal_add_value(
    struct dj_internal_db_rows*  _rows,
    const struct dj_neo4j_value* _value
)
{
    char* text   = NULL;
    bool  added  = false;
    int   result = 0;

    switch (_value->type)
    {
        case D_NEO4J_TYPE_NULL:
            added = d_internal_db_rows_null(_rows);
            break;
        case D_NEO4J_TYPE_BOOLEAN:
            added = d_internal_db_rows_integer(_rows,
                                               (_value->as.boolean) ? 1
                                                                    : 0);
            break;
        case D_NEO4J_TYPE_INTEGER:
            added = d_internal_db_rows_integer(_rows,
                                               _value->as.integer);
            break;
        case D_NEO4J_TYPE_FLOAT:
            added = d_internal_db_rows_real(_rows,
                                            _value->as.real);
            break;
        case D_NEO4J_TYPE_BYTES:
            added = d_internal_db_rows_blob(_rows,
                                            _value->as.bytes,
                                            _value->size);
            break;
        case D_NEO4J_TYPE_STRING:
            added = d_internal_db_rows_text(_rows,
                                            _value->as.text,
                                            _value->size);
            break;
        default:
            result = d_neo4j_value_format(_value,
                                          &text);
            added  = ( (result == 0) &&
                       (d_internal_db_rows_text(_rows,
                                                text,
                                                strlen(text))) );
            free(text);
            break;
    }

    // what d_neo4j_value_format says, or memory
    return ( (added) ||
             (result != 0) ) ? result
                             : D_NEO4J_LAYER_NO_MEMORY;
}

/**
 * @brief Goes over a page's records once: to note their types, or, where there
 *        is a builder, to add their values to it.
 *
 * @param[in,out] _cursor   the cursor, whose arena holds a record at a time.
 * @param[in]     _page     the records.
 * @param[in,out] _columns  what is known of the columns.
 * @param[in,out] _rows     the builder, its columns described; `NULL` notes the
 *                          types.
 * @return 0, or the failure: of memory, of a record too deep, or of one that is
 *         none.
 */
static
int
d_internal_walk_page(
    struct dj_neo4j_cursor*             _cursor,
    const struct dj_internal_db_buffer* _page,
    struct dj_internal_neo4j_column*    _columns,
    struct dj_internal_db_rows*         _rows
)
{
    const size_t count  = _cursor->columns.count;
    size_t       at     = 0u;
    int          result = 0;

    while ( (at < _page->length) &&
            (result == 0) )
    {
        const struct dj_neo4j_value* values = NULL;
        size_t                       size   = 0u;

        memcpy(&size,
               _page->data + at,
               sizeof(size));
        at += sizeof(size);
        d_neo4j_internal_arena_reset(&_cursor->arena);
        result = d_neo4j_internal_decode((const unsigned char*)_page->data + at,
                                         size,
                                         count,
                                         &_cursor->arena,
                                         &values);
        at += size;

        if ( (result == 0) &&
             (!_rows) )
        {
            d_internal_note_types(_columns,
                                  count,
                                  values);
        }

        for (size_t i = 0u;
             ( (i < count)    &&
               (result == 0)  &&
               (_rows) );
             ++i)
        {
            result = d_internal_add_value(_rows,
                                          &values[i]);
        }
    }

    return result;
}

/*
d_neo4j_internal_rows
  A column's type is its values', and is described before the first of them, so
the page is gone over twice: once for the types, once for the values. The bytes
as they came are the smallest form to keep it in between.
*/
int
d_neo4j_internal_rows(
    struct dj_neo4j_cursor* _cursor,
    size_t                  _max,
    struct dj_db_rows*      _rows
)
{
    const size_t                     count = _cursor->columns.count;
    struct dj_internal_db_buffer     page  = { NULL, 0u, 0u };
    struct dj_internal_neo4j_arena   arena = { NULL, NULL };
    struct dj_internal_db_rows       made;  // filled before it is read
    struct dj_internal_neo4j_column* columns = NULL;
    int                              result  = d_internal_read_page(_cursor,
                                                                    _max,
                                                                    &page);
    bool                             own     = false;  // not yet recorded

    memset(&made,
           0,
           sizeof(made));

    if (result == 0)
    {
        columns = (struct dj_internal_neo4j_column*)d_neo4j_internal_arena_take(
                                                        &arena,
                                                        count,
                                                        sizeof(*columns));
        result  = (columns) ? d_internal_walk_page(_cursor,
                                                   &page,
                                                   columns,
                                                   NULL)
                            : D_NEO4J_LAYER_NO_MEMORY;
        own     = true;
    }

    for (size_t i = 0u;
         ( (i < count) &&
           (result == 0) );
         ++i)
    {
        const enum dj_neo4j_type type =
            (columns[i].mixed) ? D_NEO4J_TYPE_NULL
                               : columns[i].type;

        result = (d_internal_db_rows_column(&made,
                                            _cursor->columns.names[i],
                                            d_internal_column_type(type),
                                            (type == D_NEO4J_TYPE_NULL)
                                                ? ""
                                                : d_neo4j_type_name(type)))
                     ? 0
                     : D_NEO4J_LAYER_NO_MEMORY;
    }

    result = (result == 0) ? d_internal_walk_page(_cursor,
                                                  &page,
                                                  columns,
                                                  &made)
                           : result;

    if ( (result == 0) &&
         (!d_internal_db_rows_finish(&made,
                                     _rows)) )
    {
        result = D_NEO4J_LAYER_NO_MEMORY;
    }

    d_internal_db_rows_release(&made);
    d_internal_db_buffer_release(&page);
    d_neo4j_internal_arena_release(&arena);

    return ( (own) &&
             (result != 0) ) ? d_neo4j_internal_fail_record(_cursor,
                                                            result)
                             : result;
}

// 7.4    Transactions
//------------------------------------------------------------------------------
/*
d_neo4j_internal_write_bookmarks
  Each name is found by its offset in the builder that keeps them.
*/
void
d_neo4j_internal_write_bookmarks(
    const struct dj_neo4j*           _db,
    struct dj_internal_neo4j_writer* _writer
)
{
    const struct dj_internal_db_names* const names = &_db->bookmarks;

    d_neo4j_internal_write_list(_writer,
                                names->count);

    for (size_t i = 0u; i < names->count; ++i)
    {
        size_t offset = 0u;

        memcpy(&offset,
               names->offsets.data + (i * sizeof(offset)),
               sizeof(offset));
        d_neo4j_internal_write_text(_writer,
                                    names->text.data + offset);
    }

    return;
}

/*
d_neo4j_internal_write_extra
  The entries are counted before the map that says how many there are. What is
the server's to choose is left out: a transaction that writes, no limit of time,
the home database.
*/
void
d_neo4j_internal_write_extra(
    struct dj_neo4j*                 _db,
    struct dj_internal_neo4j_writer* _writer,
    enum dj_neo4j_access             _access,
    long                             _timeout_ms,
    const struct dj_neo4j_entry*     _metadata,
    size_t                           _metadata_count
)
{
    const bool   waits = (_db->bookmarks.count > 0u);
    const bool   reads = (_access == D_NEO4J_ACCESS_READ);
    const long   limit = (_timeout_ms > 0l) ? _timeout_ms
                                            : _db->plan.limit_ms;
    const size_t count = ((waits) ? 1u : 0u)                   +
                         ((reads) ? 1u : 0u)                   +
                         ((limit > 0l) ? 1u : 0u)              +
                         ((_metadata_count > 0u) ? 1u : 0u)    +
                         ((_db->database) ? 1u : 0u)           +
                         ((_db->plan.impersonated) ? 1u : 0u);

    d_neo4j_internal_write_map(_writer,
                               count);

    if (waits)
    {
        d_neo4j_internal_write_text(_writer,
                                    "bookmarks");
        d_neo4j_internal_write_bookmarks(_db,
                                         _writer);
    }

    if (reads)
    {
        d_neo4j_internal_write_text(_writer,
                                    "mode");
        d_neo4j_internal_write_text(_writer,
                                    "r");
    }

    if (limit > 0l)
    {
        d_neo4j_internal_write_text(_writer,
                                    "tx_timeout");
        d_neo4j_internal_write_integer(_writer,
                                       limit);
    }

    if (_metadata_count > 0u)
    {
        d_neo4j_internal_write_text(_writer,
                                    "tx_metadata");
        d_neo4j_internal_write_entries(_writer,
                                       _metadata,
                                       _metadata_count,
                                       0u);
    }

    if (_db->database)
    {
        d_neo4j_internal_write_text(_writer,
                                    "db");
        d_neo4j_internal_write_text(_writer,
                                    _db->database);
    }

    if (_db->plan.impersonated)
    {
        d_neo4j_internal_write_text(_writer,
                                    "imp_user");
        d_neo4j_internal_write_text(_writer,
                                    _db->plan.impersonated);
    }

    return;
}

/*
d_neo4j_internal_keep_bookmark
  Both copies are made before either old one goes. A SUCCESS without a bookmark
changes nothing.
*/
void
d_neo4j_internal_keep_bookmark(
    struct dj_neo4j*             _db,
    const struct dj_neo4j_value* _metadata
)
{
    const struct dj_neo4j_value* const value = d_neo4j_value_find(_metadata,
                                                                  "bookmark");
    struct dj_internal_db_names waited = { { NULL, 0u, 0u }, { NULL, 0u, 0u },
                                           0u };
    const char* text = NULL;

    if (d_neo4j_value_to_text(value,
                              &text) != 0)
    {
        return;
    }

    char* const copy = (char*)malloc(value->size + 1u);

    if (copy)
    {
        memcpy(copy,
               text,
               value->size + 1u);
    }

    free(_db->bookmark);
    _db->bookmark = copy;

    if ( (!copy) ||
         (!d_internal_db_names_add(&waited,
                                   copy)) )
    {
        // a list half made, or not at all
        d_internal_db_names_release(&waited);

        return;
    }

    d_internal_db_names_release(&_db->bookmarks);
    _db->bookmarks = waited;

    return;
}

/*
d_neo4j_internal_let_go
  A cursor given its reason first keeps no record more, so what comes of the
DISCARD is passed over; records read ahead stay to be read.
*/
int
d_neo4j_internal_let_go(
    struct dj_neo4j* _db
)
{
    int result = d_internal_drain(_db);

    for (struct dj_neo4j_cursor* cursor = _db->cursors;
         ( (cursor)       &&
           (result == 0)  &&
           (!_db->failed) );
         cursor = cursor->next)
    {
        if (cursor->state != D_INTERNAL_NEO4J_CURSOR_MORE)
        {
            continue;
        }

        if (cursor->failure.result == 0)
        {
            d_neo4j_internal_set_failure(
                &cursor->failure,
                D_NEO4J_ERROR_TRANSACTION_NOT_FOUND,
                "the cursor's transaction ended before "
                "the rest of its records were read");
            cursor->cut = true;
        }

        result = d_internal_ask(_db,
                                cursor,
                                D_INTERNAL_NEO4J_REQUEST_DISCARD,
                                EVERYTHING);
        result = (result == 0) ? d_internal_drain(_db)
                               : result;
    }

    return result;
}

/*
d_neo4j_internal_roll_back
  A ROLLBACK is for a server that runs nothing. With a result open RESET ends it
and the transaction at once, where letting it go would have the server make all
of it first. What was on its way comes all the same, its records and the one
answer to the request for them, whichever that is; then RESET's.
*/
int
d_neo4j_internal_roll_back(
    struct dj_neo4j* _db
)
{
    struct dj_neo4j_value           metadata = d_neo4j_value_null();
    struct dj_internal_neo4j_reader reader;  // filled before it is read
    unsigned                        tag    = 0u;
    bool                            coming = (_db->coming != NULL);
    bool                            open   = false;

    for (const struct dj_neo4j_cursor* cursor = _db->cursors;
         cursor;
         cursor = cursor->next)
    {
        open = ( (open) ||
                 (cursor->state != D_INTERNAL_NEO4J_CURSOR_ENDED) );
    }

    d_neo4j_internal_end_cursors(_db,
                                 D_NEO4J_ERROR_TRANSACTION_NOT_FOUND,
                                 "the cursor's transaction was rolled back "
                                 "before the rest of its records were read",
                                 true);

    const struct dj_internal_neo4j_writer writer =
        d_neo4j_internal_request(_db,
                                 (open) ? D_INTERNAL_NEO4J_REQUEST_RESET
                                        : D_INTERNAL_NEO4J_REQUEST_ROLLBACK,
                                 0u);
    int result = d_neo4j_internal_queue(_db,
                                        &writer);

    result = (result == 0) ? d_neo4j_internal_send(_db)
                           : result;

    while ( (coming) &&
            (result == 0) )
    {
        result = d_neo4j_internal_receive(_db,
                                          &tag,
                                          &reader);
        coming = (tag == D_INTERNAL_NEO4J_REPLY_RECORD);
    }

    result = (result == 0) ? d_neo4j_internal_answer(_db,
                                                     &metadata)
                           : result;

    // refused, or never sent: the server's transaction ends all the same
    if ( (result != 0) &&
         (_db->transport) )
    {
        d_neo4j_internal_recover(_db,
                                 0u);
    }

    return result;
}

/*
d_neo4j_internal_end_cursors
  Records read ahead stay to be read; only what the server still had is lost.
*/
void
d_neo4j_internal_end_cursors(
    struct dj_neo4j* _db,
    int              _result,
    const char*      _words,
    bool             _cut
)
{
    for (struct dj_neo4j_cursor* cursor = _db->cursors;
         cursor;
         cursor = cursor->next)
    {
        if (cursor->state == D_INTERNAL_NEO4J_CURSOR_ENDED)
        {
            continue;
        }

        cursor->state = D_INTERNAL_NEO4J_CURSOR_ENDED;

        // one cut short before keeps its own reason
        if (cursor->failure.result == 0)
        {
            d_neo4j_internal_set_failure(&cursor->failure,
                                         _result,
                                         _words);
            cursor->cut = _cut;
        }
    }

    _db->coming = NULL;

    return;
}


#endif  // D_INTERNAL_NEO4J == 1
