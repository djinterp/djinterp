/*******************************************************************************
* djinterp [db]                                                    neo4j_query.c
*
* Implementation of neo4j_query.h: statements run for what they do, for one
* value or for all their rows, what the server said of the last, and the quoting
* that builds a statement's text.
*   Everything goes through the session's one way to run a statement. A
* statement run for nothing has its records let go by the server, which never
* sends them; one run for a value or for rows is read through a cursor and is
* only then known to have gone well, since a server makes records as they are
* asked for and may fail at any of them.
*   Quoting must hold against any text. Cypher reads \uXXXX as the character it
* names wherever it stands, even in a name's backticks, so a backslash is what
* has to be written so that no such escape can be made of what follows it.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/db/c/neo4j/neo4j_query.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "../../../../../../inc/djinterp/modules/db/c/neo4j/neo4j_query.h"  // corresponding header
// std
#include <stdarg.h>  // va_end, va_list, va_start
#include <stdlib.h>  // free
#include <string.h>  // memset, strcmp, strlen
// djinterp
#include "../../../../../../inc/djinterp/modules/db/c/db_common.h"  // D_DB_*, dj_db_rows
#include "../../../../../../inc/djinterp/modules/db/c/neo4j/neo4j_common.h"  // the results
#include "../../../../../../inc/djinterp/modules/db/c/neo4j/neo4j_cursor.h"  // d_neo4j_cursor_next
#include "../../../../../../inc/djinterp/modules/db/c/neo4j/neo4j_value.h"  // d_neo4j_value_*
#include "../../../../../../inc/djinterp/modules/db/config/c/neo4j/cfg_neo4j_common.h"  // D_INTERNAL_NEO4J
#include "../db_internal.h"  // d_internal_db_vformat, the names' builder
#include "./neo4j_internal.h"  // the session
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // int64_t


//==============================================================================
// STATEMENT TEXT
//==============================================================================

/**
 * @brief Appends a text between two quotes, some of its characters written
 *        another way.
 *
 * @param[in,out] _out     the buffer; on failure its length is as it was.
 * @param[in]     _text    the text.
 * @param[in]     _quote   the quote.
 * @param[in]     _double  what the quote inside the text is written as.
 * @param[in]     _slash   what a backslash is written as.
 * @return `true`, or `false` when memory ran out.
 */
static
bool
d_internal_quote(
    struct dj_internal_db_buffer* _out,
    const char*                   _text,
    char                          _quote,
    const char*                   _double,
    const char*                   _slash
)
{
    const size_t start = _out->length;
    bool         good  = d_internal_db_buffer_append(_out,
                                                     &_quote,
                                                     1u);

    for (const char* at = _text;
         ( (*at != '\0') &&
           (good) );
         ++at)
    {
        const char* const other = (*at == _quote) ? _double
                                  : (*at == '\\') ? _slash
                                                  : NULL;

        good = (other) ? d_internal_db_buffer_append(_out,
                                                     other,
                                                     strlen(other))
                       : d_internal_db_buffer_append(_out,
                                                     at,
                                                     1u);
    }

    good = ( (good) &&
             (d_internal_db_buffer_append(_out,
                                          &_quote,
                                          1u)) );

    if (!good)
    {
        _out->length = start;
    }

    return good;
}

/*
d_neo4j_internal_quote_literal
  A backslash is two, which Cypher reads as one that escapes nothing.
*/
bool
d_neo4j_internal_quote_literal(
    void*                         _context,
    struct dj_internal_db_buffer* _out,
    const char*                   _text
)
{
    (void)_context;

    return d_internal_quote(_out,
                            _text,
                            '\'',
                            "\\'",
                            "\\\\");
}

/*
d_neo4j_internal_quote_identifier
  A backslash escapes nothing between backticks, but would begin a \uXXXX with
what follows it; written as one itself it is a backslash and no more.
*/
bool
d_neo4j_internal_quote_identifier(
    void*                         _context,
    struct dj_internal_db_buffer* _out,
    const char*                   _text
)
{
    (void)_context;

    return d_internal_quote(_out,
                            _text,
                            '`',
                            "``",
                            "\\u005C");
}

#if (D_INTERNAL_NEO4J == 1)

/**
 * @brief Records on a handle why a format could not be written.
 *
 * @param[in,out] _db      the handle.
 * @param[in]     _result  the failure: of memory, or of the format.
 */
static
void
d_internal_refuse_format(
    struct dj_neo4j* _db,
    int              _result
)
{
    (void)d_neo4j_internal_fail(_db,
                                _result,
                                (_result == D_NEO4J_LAYER_NO_MEMORY)
                                    ? "out of memory for the statement"
                                    : "the format has a conversion the layer "
                                      "does not, or a value none can write");

    return;
}

#else

/**
 * @brief Does nothing: a build of stubs has no handle to record on.
 *
 * @param[in,out] _db      the handle.
 * @param[in]     _result  the failure.
 */
static
void
d_internal_refuse_format(
    struct dj_neo4j* _db,
    int              _result
)
{
    (void)_db;
    (void)_result;

    return;
}

#endif  // D_INTERNAL_NEO4J == 1

/*
d_neo4j_internal_vformat
  The dialect every layer shares, with Cypher's two quotes; its NULL is a null
in Cypher too, which reads a keyword in any case.
*/
int
d_neo4j_internal_vformat(
    struct dj_neo4j*              _db,
    struct dj_internal_db_buffer* _out,
    const char*                   _format,
    va_list                       _args
)
{
    const struct dj_internal_db_quoting quoting =
    {
        d_neo4j_internal_quote_literal, d_neo4j_internal_quote_identifier, NULL
    };

    const enum dj_internal_db_format_status status =
        (_format) ? d_internal_db_vformat(_out,
                                          &quoting,
                                          _format,
                                          _args)
                  : D_INTERNAL_DB_FORMAT_BAD;
    const int result = (status == D_INTERNAL_DB_FORMAT_OK) ? 0
                       : (status == D_INTERNAL_DB_FORMAT_NO_MEMORY)
                           ? (int)D_NEO4J_LAYER_NO_MEMORY
                           : (int)D_DB_INVALID_ARGUMENT;

    if ( (result != 0) &&
         (_db) )
    {
        d_internal_refuse_format(_db,
                                 result);
    }

    return result;
}

/*
d_neo4j_quote_identifier
  The buffer the name grew in is what is handed over.
*/
char*
d_neo4j_quote_identifier(
    const char* _name
)
{
    struct dj_internal_db_buffer text = { NULL, 0u, 0u };

    if ( (!_name)                                     ||
         (!d_neo4j_internal_quote_identifier(NULL,
                                             &text,
                                             _name))  ||
         (!d_internal_db_buffer_append(&text,
                                       "",
                                       1u)) )
    {
        d_internal_db_buffer_release(&text);
    }

    return text.data;
}

/*
d_neo4j_quote_literal
  As d_neo4j_quote_identifier.
*/
char*
d_neo4j_quote_literal(
    const char* _text
)
{
    struct dj_internal_db_buffer text = { NULL, 0u, 0u };

    if ( (!_text)                                  ||
         (!d_neo4j_internal_quote_literal(NULL,
                                          &text,
                                          _text))  ||
         (!d_internal_db_buffer_append(&text,
                                       "",
                                       1u)) )
    {
        d_internal_db_buffer_release(&text);
    }

    return text.data;
}

#if (D_INTERNAL_NEO4J == 1)


//==============================================================================
// 1.  WHAT A STATEMENT DID
//==============================================================================

// 1.2    The latest statement
//------------------------------------------------------------------------------
/*
d_neo4j_summary
  Read out of the map the last SUCCESS had, which the handle keeps whole. What
the server left out is nothing changed, or not said.
*/
int
d_neo4j_summary(
    const struct dj_neo4j*   _db,
    struct dj_neo4j_summary* _summary
)
{
    if ( (!_db) ||
         (!_summary) )
    {
        return D_DB_INVALID_ARGUMENT;
    }

    if (_db->summary.type != D_NEO4J_TYPE_MAP)
    {
        return D_DB_NOT_FOUND;
    }

    const struct dj_neo4j_value* const said  = &_db->summary;
    const struct dj_neo4j_value* const stats = d_neo4j_value_find(said,
                                                                  "stats");
    struct dj_neo4j_summary            made;  // filled before it is read
    const char*                        type  = "";

    memset(&made,
           0,
           sizeof(made));
    made.database     = "";
    made.available_ms = _db->available_ms;
    made.consumed_ms  = -1;
    made.metadata     = said;

    const struct
    {
        const char* name;  // the server's
        int64_t*    to;    // the summary's
    } counters[] =
    {
        { "nodes-created",         &made.counters.nodes_created         },
        { "nodes-deleted",         &made.counters.nodes_deleted         },
        { "relationships-created", &made.counters.relationships_created },
        { "relationships-deleted", &made.counters.relationships_deleted },
        { "properties-set",        &made.counters.properties_set        },
        { "labels-added",          &made.counters.labels_added          },
        { "labels-removed",        &made.counters.labels_removed        },
        { "indexes-added",         &made.counters.indexes_added         },
        { "indexes-removed",       &made.counters.indexes_removed       },
        { "constraints-added",     &made.counters.constraints_added     },
        { "constraints-removed",   &made.counters.constraints_removed   },
        { "system-updates",        &made.counters.system_updates        }
    };

    for (size_t i = 0u; i < (sizeof(counters) / sizeof(counters[0])); ++i)
    {
        (void)d_neo4j_value_to_int64(d_neo4j_value_find(stats,
                                                        counters[i].name),
                                     counters[i].to);
    }

    (void)d_neo4j_value_to_int64(d_neo4j_value_find(said,
                                                    "t_last"),
                                 &made.consumed_ms);
    (void)d_neo4j_value_to_text(d_neo4j_value_find(said,
                                                   "db"),
                                &made.database);
    (void)d_neo4j_value_to_text(d_neo4j_value_find(said,
                                                   "type"),
                                &type);
    made.type = (strcmp(type,
                        "r") == 0)    ? D_NEO4J_QUERY_READ
                : (strcmp(type,
                          "w") == 0)  ? D_NEO4J_QUERY_WRITE
                : (strcmp(type,
                          "rw") == 0) ? D_NEO4J_QUERY_READ_WRITE
                : (strcmp(type,
                          "s") == 0)  ? D_NEO4J_QUERY_SCHEMA
                                            : D_NEO4J_QUERY_UNKNOWN;
    *_summary = made;

    return 0;
}


//==============================================================================
// 2.  QUERIES
//==============================================================================

// 2.1    Running statements
//------------------------------------------------------------------------------
/**
 * @brief Runs a statement whose arguments are not yet checked.
 *
 * @param[in,out] _db          the handle.
 * @param[in]     _cypher      the statement.
 * @param[in]     _parameters  its parameters.
 * @param[in]     _count       how many.
 * @param[out]    _cursor      as d_neo4j_internal_run's.
 * @return as d_neo4j_internal_run; D_DB_INVALID_ARGUMENT, recorded where there
 *         is a handle, for a statement or parameters that are not there.
 */
static
int
d_internal_run_checked(
    struct dj_neo4j*             _db,
    const char*                  _cypher,
    const struct dj_neo4j_entry* _parameters,
    size_t                       _count,
    struct dj_neo4j_cursor**     _cursor
)
{
    if (!_db)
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
d_neo4j_exec
  Without parameters.
*/
int
d_neo4j_exec(
    struct dj_neo4j* _db,
    const char*      _cypher
)
{
    return d_internal_run_checked(_db,
                                  _cypher,
                                  NULL,
                                  0u,
                                  NULL);
}

/*
d_neo4j_execf
  The text is built, and run as d_neo4j_exec runs one.
*/
int
d_neo4j_execf(
    struct dj_neo4j* _db,
    const char*      _format,
    ...
)
{
    struct dj_internal_db_buffer text = { NULL, 0u, 0u };
    va_list                      args;  // filled before it is read

    va_start(args,
             _format);

    int result = d_neo4j_internal_vformat(_db,
                                          &text,
                                          _format,
                                          args);

    va_end(args);
    result = (result == 0) ? d_neo4j_exec(_db,
                                          text.data)
                           : result;
    d_internal_db_buffer_release(&text);

    return result;
}

/*
d_neo4j_exec_params
  With all it may have.
*/
int
d_neo4j_exec_params(
    struct dj_neo4j*             _db,
    const char*                  _cypher,
    const struct dj_neo4j_entry* _parameters,
    size_t                       _count
)
{
    return d_internal_run_checked(_db,
                                  _cypher,
                                  _parameters,
                                  _count,
                                  NULL);
}

// 2.2    Single values
//------------------------------------------------------------------------------
/**
 * @brief Runs a statement and finds the first value of its first record.
 *
 * @param[in,out] _db          the handle.
 * @param[in]     _cypher      the statement.
 * @param[in]     _parameters  its parameters.
 * @param[in]     _count       how many.
 * @param[out]    _cursor      receives the cursor the value lives in, `NULL`
 *                             where there is none, for d_internal_finish_first.
 * @param[out]    _first       receives the value.
 * @return 0; D_DB_NOT_FOUND, recorded, without a record; or a failure,
 *         recorded.
 */
static
int
d_internal_first(
    struct dj_neo4j*              _db,
    const char*                   _cypher,
    const struct dj_neo4j_entry*  _parameters,
    size_t                        _count,
    struct dj_neo4j_cursor**      _cursor,
    const struct dj_neo4j_value** _first
)
{
    const unsigned char* bytes  = NULL;
    size_t               size   = 0u;
    int                  result = d_internal_run_checked(_db,
                                                         _cypher,
                                                         _parameters,
                                                         _count,
                                                         _cursor);

    result = (result == 0) ? d_neo4j_internal_next(*_cursor,
                                                   &bytes,
                                                   &size)
                           : result;

    if (result != 0)
    {
        return result;
    }

    // a record without columns there cannot be
    if (!bytes)
    {
        return d_neo4j_internal_fail(_db,
                                     D_DB_NOT_FOUND,
                                     "the statement returned no record");
    }

    result = d_neo4j_internal_decode(bytes,
                                     size,
                                     (*_cursor)->columns.count,
                                     &(*_cursor)->arena,
                                     _first);

    return (result == 0) ? 0
                         : d_neo4j_internal_fail_record(*_cursor,
                                                        result);
}

/**
 * @brief Ends what d_internal_first began.
 *
 * @param[in,out] _db      the handle.
 * @param[in]     _cursor  the cursor; `NULL` where there is none.
 * @param[in]     _first   the value; `NULL` where there is none.
 * @param[in]     _result  what came of reading it.
 * @return the statement's failure where it failed after its first record, and
 *         else `_result`, a mismatch recorded.
 *
 * A statement that fails is undone whole, so a value it gave before that is no
 * result.
 */
static
int
d_internal_finish_first(
    struct dj_neo4j*             _db,
    struct dj_neo4j_cursor*      _cursor,
    const struct dj_neo4j_value* _first,
    int                          _result
)
{
    const char* const type = (_first) ? d_neo4j_type_name(_first->type)
                                      : "";

    if (_cursor)
    {
        const int ended = d_neo4j_internal_end(_cursor);

        d_neo4j_internal_free_cursor(_cursor);

        if (ended != 0)
        {
            return ended;
        }
    }

    return (_result == D_DB_MISMATCH)
               ? d_neo4j_internal_fail(_db,
                                       _result,
                                       "the statement returned a value of type "
                                       "%s, which does not convert to the one "
                                       "asked for",
                                       type)
               : _result;
}

/*
d_neo4j_internal_number
  A null leaves the 0 the number began as.
*/
int
d_neo4j_internal_number(
    struct dj_neo4j*             _db,
    const char*                  _cypher,
    const struct dj_neo4j_entry* _parameters,
    size_t                       _count,
    int64_t*                     _number
)
{
    struct dj_neo4j_cursor*      cursor = NULL;
    const struct dj_neo4j_value* first  = NULL;
    int64_t                      read   = 0;

    if ( (!_db) ||
         (!_number) )
    {
        return D_DB_INVALID_ARGUMENT;
    }

    int result = d_internal_first(_db,
                                  _cypher,
                                  _parameters,
                                  _count,
                                  &cursor,
                                  &first);

    if ( (result == 0) &&
         (first->type != D_NEO4J_TYPE_NULL) )
    {
        result = d_neo4j_value_to_int64(first,
                                        &read);
    }

    result = d_internal_finish_first(_db,
                                     cursor,
                                     first,
                                     result);

    if (result == 0)
    {
        *_number = read;
    }

    return result;
}

/*
d_neo4j_query_int64
  Without parameters.
*/
int
d_neo4j_query_int64(
    struct dj_neo4j* _db,
    int64_t*         _value,
    const char*      _cypher
)
{
    return d_neo4j_internal_number(_db,
                                   _cypher,
                                   NULL,
                                   0u,
                                   _value);
}

/*
d_neo4j_query_int64f
  The text is built, and run as d_neo4j_query_int64 runs one.
*/
int
d_neo4j_query_int64f(
    struct dj_neo4j* _db,
    int64_t*         _value,
    const char*      _format,
    ...
)
{
    struct dj_internal_db_buffer text = { NULL, 0u, 0u };
    va_list                      args;  // filled before it is read

    va_start(args,
             _format);

    int result = d_neo4j_internal_vformat(_db,
                                          &text,
                                          _format,
                                          args);

    va_end(args);
    result = (result == 0) ? d_neo4j_query_int64(_db,
                                                 _value,
                                                 text.data)
                           : result;
    d_internal_db_buffer_release(&text);

    return result;
}

/*
d_neo4j_query_double
  As d_neo4j_query_int64, for a double.
*/
int
d_neo4j_query_double(
    struct dj_neo4j* _db,
    double*          _value,
    const char*      _cypher
)
{
    struct dj_neo4j_cursor*      cursor = NULL;
    const struct dj_neo4j_value* first  = NULL;
    double                       read   = 0.0;

    if ( (!_db) ||
         (!_value) )
    {
        return D_DB_INVALID_ARGUMENT;
    }

    int result = d_internal_first(_db,
                                  _cypher,
                                  NULL,
                                  0u,
                                  &cursor,
                                  &first);

    if ( (result == 0) &&
         (first->type != D_NEO4J_TYPE_NULL) )
    {
        result = d_neo4j_value_to_double(first,
                                         &read);
    }

    result = d_internal_finish_first(_db,
                                     cursor,
                                     first,
                                     result);

    if (result == 0)
    {
        *_value = read;
    }

    return result;
}

/*
d_neo4j_query_doublef
  The text is built, and run as d_neo4j_query_double runs one.
*/
int
d_neo4j_query_doublef(
    struct dj_neo4j* _db,
    double*          _value,
    const char*      _format,
    ...
)
{
    struct dj_internal_db_buffer text = { NULL, 0u, 0u };
    va_list                      args;  // filled before it is read

    va_start(args,
             _format);

    int result = d_neo4j_internal_vformat(_db,
                                          &text,
                                          _format,
                                          args);

    va_end(args);
    result = (result == 0) ? d_neo4j_query_double(_db,
                                                  _value,
                                                  text.data)
                           : result;
    d_internal_db_buffer_release(&text);

    return result;
}

/*
d_neo4j_query_bool
  As d_neo4j_query_int64, for a boolean.
*/
int
d_neo4j_query_bool(
    struct dj_neo4j* _db,
    bool*            _value,
    const char*      _cypher
)
{
    struct dj_neo4j_cursor*      cursor = NULL;
    const struct dj_neo4j_value* first  = NULL;
    bool                         read   = false;

    if ( (!_db) ||
         (!_value) )
    {
        return D_DB_INVALID_ARGUMENT;
    }

    int result = d_internal_first(_db,
                                  _cypher,
                                  NULL,
                                  0u,
                                  &cursor,
                                  &first);

    if ( (result == 0) &&
         (first->type != D_NEO4J_TYPE_NULL) )
    {
        result = d_neo4j_value_to_bool(first,
                                       &read);
    }

    result = d_internal_finish_first(_db,
                                     cursor,
                                     first,
                                     result);

    if (result == 0)
    {
        *_value = read;
    }

    return result;
}

/*
d_neo4j_query_boolf
  The text is built, and run as d_neo4j_query_bool runs one.
*/
int
d_neo4j_query_boolf(
    struct dj_neo4j* _db,
    bool*            _value,
    const char*      _format,
    ...
)
{
    struct dj_internal_db_buffer text = { NULL, 0u, 0u };
    va_list                      args;  // filled before it is read

    va_start(args,
             _format);

    int result = d_neo4j_internal_vformat(_db,
                                          &text,
                                          _format,
                                          args);

    va_end(args);
    result = (result == 0) ? d_neo4j_query_bool(_db,
                                                _value,
                                                text.data)
                           : result;
    d_internal_db_buffer_release(&text);

    return result;
}

/*
d_neo4j_internal_text
  Any value, as its text; a null as NULL.
*/
int
d_neo4j_internal_text(
    struct dj_neo4j*             _db,
    const char*                  _cypher,
    const struct dj_neo4j_entry* _parameters,
    size_t                       _count,
    char**                       _text
)
{
    struct dj_neo4j_cursor*      cursor = NULL;
    const struct dj_neo4j_value* first  = NULL;
    char*                        read   = NULL;

    if ( (!_db) ||
         (!_text) )
    {
        return D_DB_INVALID_ARGUMENT;
    }

    int result = d_internal_first(_db,
                                  _cypher,
                                  _parameters,
                                  _count,
                                  &cursor,
                                  &first);

    if ( (result == 0) &&
         (first->type != D_NEO4J_TYPE_NULL) )
    {
        result = d_neo4j_value_format(first,
                                      &read);

        if (result != 0)
        {
            (void)d_neo4j_internal_fail_record(cursor,
                                               result);
        }
    }

    result = d_internal_finish_first(_db,
                                     cursor,
                                     first,
                                     result);

    if (result == 0)
    {
        *_text = read;
    }
    else
    {
        free(read);
    }

    return result;
}

/*
d_neo4j_query_text
  Without parameters.
*/
int
d_neo4j_query_text(
    struct dj_neo4j* _db,
    char**           _value,
    const char*      _cypher
)
{
    return d_neo4j_internal_text(_db,
                                 _cypher,
                                 NULL,
                                 0u,
                                 _value);
}

/*
d_neo4j_query_textf
  The text is built, and run as d_neo4j_query_text runs one.
*/
int
d_neo4j_query_textf(
    struct dj_neo4j* _db,
    char**           _value,
    const char*      _format,
    ...
)
{
    struct dj_internal_db_buffer text = { NULL, 0u, 0u };
    va_list                      args;  // filled before it is read

    va_start(args,
             _format);

    int result = d_neo4j_internal_vformat(_db,
                                          &text,
                                          _format,
                                          args);

    va_end(args);
    result = (result == 0) ? d_neo4j_query_text(_db,
                                                _value,
                                                text.data)
                           : result;
    d_internal_db_buffer_release(&text);

    return result;
}

// 2.3    Rows
//------------------------------------------------------------------------------
/*
d_neo4j_query_rows
  Without parameters.
*/
int
d_neo4j_query_rows(
    struct dj_neo4j*   _db,
    struct dj_db_rows* _rows,
    const char*        _cypher
)
{
    return d_neo4j_query_rows_params(_db,
                                     _rows,
                                     _cypher,
                                     NULL,
                                     0u);
}

/*
d_neo4j_query_rowsf
  The text is built, and run as d_neo4j_query_rows runs one.
*/
int
d_neo4j_query_rowsf(
    struct dj_neo4j*   _db,
    struct dj_db_rows* _rows,
    const char*        _format,
    ...
)
{
    struct dj_internal_db_buffer text = { NULL, 0u, 0u };
    va_list                      args;  // filled before it is read

    va_start(args,
             _format);

    int result = d_neo4j_internal_vformat(_db,
                                          &text,
                                          _format,
                                          args);

    va_end(args);
    result = (result == 0) ? d_neo4j_query_rows(_db,
                                                _rows,
                                                text.data)
                           : result;
    d_internal_db_buffer_release(&text);

    return result;
}

/*
d_neo4j_query_rows_params
  A page as long as the result. The cursor is at its end after it, or has
failed; ending it is for a failure of this side's in between.
*/
int
d_neo4j_query_rows_params(
    struct dj_neo4j*             _db,
    struct dj_db_rows*           _rows,
    const char*                  _cypher,
    const struct dj_neo4j_entry* _parameters,
    size_t                       _count
)
{
    struct dj_neo4j_cursor* cursor = NULL;

    if (!_rows)
    {
        return D_DB_INVALID_ARGUMENT;
    }

    int result = d_internal_run_checked(_db,
                                        _cypher,
                                        _parameters,
                                        _count,
                                        &cursor);

    if (result != 0)
    {
        return result;
    }

    result = d_neo4j_internal_rows(cursor,
                                   (size_t)-1,
                                   _rows);
    (void)d_neo4j_internal_end(cursor);
    d_neo4j_internal_free_cursor(cursor);

    return result;
}


//==============================================================================
// 3.  THE CATALOG'S QUESTIONS
//==============================================================================

/*
d_neo4j_internal_names
  The names are gathered as they come: a list can be long, and each is read into
the cursor's own room.
*/
int
d_neo4j_internal_names(
    struct dj_neo4j*             _db,
    const char*                  _cypher,
    const struct dj_neo4j_entry* _parameters,
    size_t                       _count,
    struct dj_db_name_list*      _names
)
{
    struct dj_internal_db_names  builder = { { NULL, 0u, 0u },
                                             { NULL, 0u, 0u },
                                             0u };
    struct dj_neo4j_cursor*      cursor  = NULL;
    const struct dj_neo4j_value* record  = NULL;

    if ( (!_db) ||
         (!_names) )
    {
        return D_DB_INVALID_ARGUMENT;
    }

    int result = d_neo4j_internal_run(_db,
                                      _cypher,
                                      _parameters,
                                      _count,
                                      &cursor);

    if (result != 0)
    {
        return result;
    }

    do
    {
        result = d_neo4j_cursor_next(cursor,
                                     &record);

        if ( (result == 0)                            &&
             (record)                                 &&
             (record[0].type == D_NEO4J_TYPE_STRING)  &&
             (!d_internal_db_names_add(&builder,
                                       record[0].as.text)) )
        {
            result = D_NEO4J_LAYER_NO_MEMORY;
        }
    }
    while ( (result == 0) &&
            (record) );

    if ( (result == 0) &&
         (!d_internal_db_names_finish(&builder,
                                      _names)) )
    {
        result = D_NEO4J_LAYER_NO_MEMORY;
    }

    if (result != 0)
    {
        d_internal_db_names_release(&builder);
    }

    (void)d_neo4j_internal_end(cursor);
    d_neo4j_internal_free_cursor(cursor);

    return (result == D_NEO4J_LAYER_NO_MEMORY)
               ? d_neo4j_internal_fail(_db,
                                       result,
                                       "out of memory for the names listed")
               : result;
}

/*
d_neo4j_internal_namesf
  The text is built, and asked with as d_neo4j_internal_names asks with one.
*/
int
d_neo4j_internal_namesf(
    struct dj_neo4j*        _db,
    struct dj_db_name_list* _names,
    const char*             _format,
    ...
)
{
    struct dj_internal_db_buffer cypher = { NULL, 0u, 0u };
    va_list                      args;  // filled before it is read

    va_start(args,
             _format);

    int result = d_neo4j_internal_vformat(_db,
                                          &cypher,
                                          _format,
                                          args);

    va_end(args);

    if (result != 0)
    {
        return result;
    }

    result = d_neo4j_internal_names(_db,
                                    cypher.data,
                                    NULL,
                                    0u,
                                    _names);
    d_internal_db_buffer_release(&cypher);

    return result;
}

/*
d_neo4j_internal_has
  A failure answers no, where there is somewhere to say it.
*/
int
d_neo4j_internal_has(
    struct dj_neo4j* _db,
    const char*      _cypher,
    const char*      _name,
    bool*            _exists
)
{
    int64_t found = 0;

    if (_exists)
    {
        *_exists = false;
    }

    if (!_db)
    {
        return D_DB_INVALID_ARGUMENT;
    }

    if ( (!_name) ||
         (!_exists) )
    {
        return d_neo4j_internal_fail(
                   _db,
                   D_DB_INVALID_ARGUMENT,
                   "a name and a place for the answer are needed");
    }

    const struct dj_neo4j_entry name   = { "name",
                                           d_neo4j_value_string(_name) };
    const int                   result = d_neo4j_internal_number(_db,
                                                                 _cypher,
                                                                 &name,
                                                                 1u,
                                                                 &found);

    *_exists = ( (result == 0) &&
                 (found > 0) );

    return result;
}

#else


//==============================================================================
// WITHOUT SOCKETS
//==============================================================================
// Built as stubs (D_CFG_NEO4J 0), no statement can be run: each function
// reports D_DB_UNSUPPORTED. Quoting needs no server, and is above.

/*
d_neo4j_summary
  Without a statement, D_DB_UNSUPPORTED.
*/
int
d_neo4j_summary(
    const struct dj_neo4j*   _db,
    struct dj_neo4j_summary* _summary
)
{
    (void)_db;
    (void)_summary;

    return D_DB_UNSUPPORTED;
}

/*
d_neo4j_exec
  Without a server, D_DB_UNSUPPORTED.
*/
int
d_neo4j_exec(
    struct dj_neo4j* _db,
    const char*      _cypher
)
{
    (void)_db;
    (void)_cypher;

    return D_DB_UNSUPPORTED;
}

/*
d_neo4j_execf
  Without a server, D_DB_UNSUPPORTED.
*/
int
d_neo4j_execf(
    struct dj_neo4j* _db,
    const char*      _format,
    ...
)
{
    (void)_db;
    (void)_format;

    return D_DB_UNSUPPORTED;
}

/*
d_neo4j_exec_params
  Without a server, D_DB_UNSUPPORTED.
*/
int
d_neo4j_exec_params(
    struct dj_neo4j*             _db,
    const char*                  _cypher,
    const struct dj_neo4j_entry* _parameters,
    size_t                       _count
)
{
    (void)_db;
    (void)_cypher;
    (void)_parameters;
    (void)_count;

    return D_DB_UNSUPPORTED;
}

/*
d_neo4j_query_int64
  Without a server, D_DB_UNSUPPORTED.
*/
int
d_neo4j_query_int64(
    struct dj_neo4j* _db,
    int64_t*         _value,
    const char*      _cypher
)
{
    (void)_db;
    (void)_value;
    (void)_cypher;

    return D_DB_UNSUPPORTED;
}

/*
d_neo4j_query_int64f
  Without a server, D_DB_UNSUPPORTED.
*/
int
d_neo4j_query_int64f(
    struct dj_neo4j* _db,
    int64_t*         _value,
    const char*      _format,
    ...
)
{
    (void)_db;
    (void)_value;
    (void)_format;

    return D_DB_UNSUPPORTED;
}

/*
d_neo4j_query_double
  Without a server, D_DB_UNSUPPORTED.
*/
int
d_neo4j_query_double(
    struct dj_neo4j* _db,
    double*          _value,
    const char*      _cypher
)
{
    (void)_db;
    (void)_value;
    (void)_cypher;

    return D_DB_UNSUPPORTED;
}

/*
d_neo4j_query_doublef
  Without a server, D_DB_UNSUPPORTED.
*/
int
d_neo4j_query_doublef(
    struct dj_neo4j* _db,
    double*          _value,
    const char*      _format,
    ...
)
{
    (void)_db;
    (void)_value;
    (void)_format;

    return D_DB_UNSUPPORTED;
}

/*
d_neo4j_query_bool
  Without a server, D_DB_UNSUPPORTED.
*/
int
d_neo4j_query_bool(
    struct dj_neo4j* _db,
    bool*            _value,
    const char*      _cypher
)
{
    (void)_db;
    (void)_value;
    (void)_cypher;

    return D_DB_UNSUPPORTED;
}

/*
d_neo4j_query_boolf
  Without a server, D_DB_UNSUPPORTED.
*/
int
d_neo4j_query_boolf(
    struct dj_neo4j* _db,
    bool*            _value,
    const char*      _format,
    ...
)
{
    (void)_db;
    (void)_value;
    (void)_format;

    return D_DB_UNSUPPORTED;
}

/*
d_neo4j_query_text
  Without a server, D_DB_UNSUPPORTED.
*/
int
d_neo4j_query_text(
    struct dj_neo4j* _db,
    char**           _value,
    const char*      _cypher
)
{
    (void)_db;
    (void)_value;
    (void)_cypher;

    return D_DB_UNSUPPORTED;
}

/*
d_neo4j_query_textf
  Without a server, D_DB_UNSUPPORTED.
*/
int
d_neo4j_query_textf(
    struct dj_neo4j* _db,
    char**           _value,
    const char*      _format,
    ...
)
{
    (void)_db;
    (void)_value;
    (void)_format;

    return D_DB_UNSUPPORTED;
}

/*
d_neo4j_query_rows
  Without a server, D_DB_UNSUPPORTED.
*/
int
d_neo4j_query_rows(
    struct dj_neo4j*   _db,
    struct dj_db_rows* _rows,
    const char*        _cypher
)
{
    (void)_db;
    (void)_rows;
    (void)_cypher;

    return D_DB_UNSUPPORTED;
}

/*
d_neo4j_query_rowsf
  Without a server, D_DB_UNSUPPORTED.
*/
int
d_neo4j_query_rowsf(
    struct dj_neo4j*   _db,
    struct dj_db_rows* _rows,
    const char*        _format,
    ...
)
{
    (void)_db;
    (void)_rows;
    (void)_format;

    return D_DB_UNSUPPORTED;
}

/*
d_neo4j_query_rows_params
  Without a server, D_DB_UNSUPPORTED.
*/
int
d_neo4j_query_rows_params(
    struct dj_neo4j*             _db,
    struct dj_db_rows*           _rows,
    const char*                  _cypher,
    const struct dj_neo4j_entry* _parameters,
    size_t                       _count
)
{
    (void)_db;
    (void)_rows;
    (void)_cypher;
    (void)_parameters;
    (void)_count;

    return D_DB_UNSUPPORTED;
}


#endif  // D_INTERNAL_NEO4J == 1
