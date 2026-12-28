/*******************************************************************************
* djinterp [db]                                                   neo4j_cursor.c
*
* Implementation of neo4j_cursor.h: the program's side of a cursor.
*   The session finds a cursor's records and keeps those that came too early
* (neo4j_session.c); here each is made into values, in an arena of the cursor's
* own that the next record takes over, so a result of any length costs the room
* of its largest record.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/db/c/neo4j/neo4j_cursor.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.27
*******************************************************************************/
#include "../../../../../../inc/djinterp/modules/db/c/neo4j/neo4j_cursor.h"  // corresponding header
// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../../../../inc/djinterp/modules/db/c/db_common.h"  // D_DB_*, dj_db_rows
#include "../../../../../../inc/djinterp/modules/db/config/c/neo4j/cfg_neo4j_common.h"  // D_INTERNAL_NEO4J
#include "./neo4j_internal.h"  // struct dj_neo4j_cursor, the session

#if (D_INTERNAL_NEO4J == 1)


//==============================================================================
// 1.  CURSORS
//==============================================================================

// 1.1    Opening and closing
//------------------------------------------------------------------------------
/*
d_neo4j_query_cursor
  The first records are asked for with the statement, so they are on their way
when this returns.
*/
int
d_neo4j_query_cursor(
    struct dj_neo4j*             _db,
    struct dj_neo4j_cursor**     _cursor,
    const char*                  _cypher,
    const struct dj_neo4j_entry* _parameters,
    size_t                       _count
)
{
    if (_cursor)
    {
        *_cursor = NULL;
    }

    if ( (!_db) ||
         (!_cursor) )
    {
        return D_DB_INVALID_ARGUMENT;
    }

    if ( (!_cypher) ||
         ( (!_parameters) &&
           (_count > 0u) ) )
    {
        return d_neo4j_internal_fail(_db,
                                     D_DB_INVALID_ARGUMENT,
                                     "no statement, or parameters counted and "
                                     "not given");
    }

    return d_neo4j_internal_run(_db,
                                _cypher,
                                _parameters,
                                _count,
                                _cursor);
}

/*
d_neo4j_cursor_close
  A cursor the program cut short, by ending its transaction or closing its
handle, is one whose statement went well.
*/
int
d_neo4j_cursor_close(
    struct dj_neo4j_cursor* _cursor
)
{
    if (!_cursor)
    {
        return 0;
    }

    const int  result = d_neo4j_internal_end(_cursor);
    const bool cut    = _cursor->cut;

    d_neo4j_internal_free_cursor(_cursor);

    return (cut) ? 0
                 : result;
}

// 1.2    Columns
//------------------------------------------------------------------------------
/*
d_neo4j_cursor_column_count
  As the statement's answer named them, before any record.
*/
size_t
d_neo4j_cursor_column_count(
    const struct dj_neo4j_cursor* _cursor
)
{
    return (_cursor) ? _cursor->columns.count
                     : 0u;
}

/*
d_neo4j_cursor_column_name
  As d_neo4j_cursor_column_count.
*/
const char*
d_neo4j_cursor_column_name(
    const struct dj_neo4j_cursor* _cursor,
    size_t                        _column
)
{
    return (_column < d_neo4j_cursor_column_count(_cursor))
               ? _cursor->columns.names[_column]
               : NULL;
}

// 1.3    Reading
//------------------------------------------------------------------------------
/*
d_neo4j_cursor_next
  A record that cannot be read is passed over: the next call goes on after it,
unless the server broke the protocol.
*/
int
d_neo4j_cursor_next(
    struct dj_neo4j_cursor*       _cursor,
    const struct dj_neo4j_value** _record
)
{
    const unsigned char* bytes = NULL;
    size_t               size  = 0u;

    if (_record)
    {
        *_record = NULL;
    }

    if ( (!_cursor) ||
         (!_record) )
    {
        return D_DB_INVALID_ARGUMENT;
    }

    int result = d_neo4j_internal_next(_cursor,
                                       &bytes,
                                       &size);

    if ( (result != 0) ||
         (!bytes) )
    {
        return result;
    }

    d_neo4j_internal_arena_reset(&_cursor->arena);
    result = d_neo4j_internal_decode(bytes,
                                     size,
                                     _cursor->columns.count,
                                     &_cursor->arena,
                                     _record);

    return (result == 0) ? 0
                         : d_neo4j_internal_fail_record(_cursor,
                                                        result);
}

/*
d_neo4j_cursor_fetch
  The session's, as every result read whole is.
*/
int
d_neo4j_cursor_fetch(
    struct dj_neo4j_cursor* _cursor,
    size_t                  _max,
    struct dj_db_rows*      _rows
)
{
    if ( (!_cursor)  ||
         (!_rows)    ||
         (_max == 0u) )
    {
        return D_DB_INVALID_ARGUMENT;
    }

    return d_neo4j_internal_rows(_cursor,
                                 _max,
                                 _rows);
}

/*
d_neo4j_cursor_is_done
  Nothing read ahead, and nothing more to come.
*/
bool
d_neo4j_cursor_is_done(
    const struct dj_neo4j_cursor* _cursor
)
{
    return ( (!_cursor) ||
             ( (_cursor->state == D_INTERNAL_NEO4J_CURSOR_ENDED) &&
               (_cursor->kept_at >= _cursor->kept.length) ) );
}

#else


//==============================================================================
// WITHOUT SOCKETS
//==============================================================================
// Built as stubs (D_CFG_NEO4J 0), no cursor can be opened: each function
// answers as it does for a cursor that is not there.

/*
d_neo4j_query_cursor
  Without a server, D_DB_UNSUPPORTED.
*/
int
d_neo4j_query_cursor(
    struct dj_neo4j*             _db,
    struct dj_neo4j_cursor**     _cursor,
    const char*                  _cypher,
    const struct dj_neo4j_entry* _parameters,
    size_t                       _count
)
{
    (void)_db;
    (void)_cypher;
    (void)_parameters;
    (void)_count;

    if (_cursor)
    {
        *_cursor = NULL;
    }

    return D_DB_UNSUPPORTED;
}

/*
d_neo4j_cursor_close
  Nothing to close.
*/
int
d_neo4j_cursor_close(
    struct dj_neo4j_cursor* _cursor
)
{
    (void)_cursor;

    return 0;
}

/*
d_neo4j_cursor_column_count
  Without a cursor, 0.
*/
size_t
d_neo4j_cursor_column_count(
    const struct dj_neo4j_cursor* _cursor
)
{
    (void)_cursor;

    return 0u;
}

/*
d_neo4j_cursor_column_name
  Without a cursor, NULL.
*/
const char*
d_neo4j_cursor_column_name(
    const struct dj_neo4j_cursor* _cursor,
    size_t                        _column
)
{
    (void)_cursor;
    (void)_column;

    return NULL;
}

/*
d_neo4j_cursor_next
  Without a cursor, D_DB_UNSUPPORTED.
*/
int
d_neo4j_cursor_next(
    struct dj_neo4j_cursor*       _cursor,
    const struct dj_neo4j_value** _record
)
{
    (void)_cursor;

    if (_record)
    {
        *_record = NULL;
    }

    return D_DB_UNSUPPORTED;
}

/*
d_neo4j_cursor_fetch
  Without a cursor, D_DB_UNSUPPORTED.
*/
int
d_neo4j_cursor_fetch(
    struct dj_neo4j_cursor* _cursor,
    size_t                  _max,
    struct dj_db_rows*      _rows
)
{
    (void)_cursor;
    (void)_max;
    (void)_rows;

    return D_DB_UNSUPPORTED;
}

/*
d_neo4j_cursor_is_done
  Without a cursor, true.
*/
bool
d_neo4j_cursor_is_done(
    const struct dj_neo4j_cursor* _cursor
)
{
    (void)_cursor;

    return true;
}


#endif  // D_INTERNAL_NEO4J == 1
