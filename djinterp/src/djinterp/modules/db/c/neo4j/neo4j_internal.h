/*******************************************************************************
* djinterp [db]                                                 neo4j_internal.h
*
* Private to the Neo4j layer's sources: the handle and the cursor, and the
* plumbing between them and the wire.
*   Three layers, each above the last. PackStream, Bolt's encoding of values,
* reads and writes them in memory (neo4j_pack.c). The wire carries whole
* messages, in chunks, and answers for every failure of the connection
* (neo4j_wire.c). Above it the session keeps the server's state and this side's
* in step: what is on its way, which cursor it is for, whether a transaction is
* open and has failed (neo4j_session.c).
*   One rule holds them together: every request is answered once, in order, by a
* SUCCESS, a FAILURE or, after one, an IGNORED, and records come only before the
* answer to the request that asked for them. So the layer knows at any moment
* what the next message can be, and anything else is a server that broke the
* protocol, after which the connection is closed, since nothing later on it can
* be trusted.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/db/c/neo4j/neo4j_internal.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  MEMORY
    ------
    1.  Arenas
         1.  dj_internal_neo4j_block
         2.  dj_internal_neo4j_arena
2.  PACKSTREAM
    ----------
    1.  Writing
         1.  dj_internal_neo4j_writer
    2.  Reading
         1.  dj_internal_neo4j_reader
3.  MESSAGES
    --------
    1.  Their tags
         1.  D_INTERNAL_NEO4J_REQUEST_<NAME>
         2.  D_INTERNAL_NEO4J_REPLY_<NAME>
4.  HANDLES
    -------
    1.  What a connection was asked for
         1.  dj_internal_neo4j_plan
    2.  What went wrong
         1.  dj_internal_neo4j_failure
    3.  The handle and the cursor
         1.  dj_neo4j
         2.  dj_internal_neo4j_cursor_state
         3.  dj_neo4j_cursor
5.  FAILURES
    --------
    1.  Recording
6.  THE WIRE
    --------
    1.  The connection
    2.  Requests and replies
7.  THE SESSION
    -----------
    1.  Settling
    2.  Statements
    3.  Records
    4.  Transactions
8.  STATEMENT TEXT
    --------------
    1.  Formatting
9.  THE CATALOG
    -----------
    1.  Answers
*/

#ifndef DJINTERP_C_DB_NEO4J_INTERNAL_H
#define DJINTERP_C_DB_NEO4J_INTERNAL_H 1

// std
#include <stdarg.h>  // va_list
#include <stddef.h>  // size_t
// djinterp
#include "../../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../../inc/djinterp/modules/db/c/neo4j/neo4j_common.h"  // results
#include "../../../../../../inc/djinterp/modules/db/c/neo4j/neo4j_connection_options.h"  // its enums
#include "../../../../../../inc/djinterp/modules/db/c/neo4j/neo4j_value.h"  // values
#include "../../../../../../inc/djinterp/modules/net/c/net_common.h"  // connections
#include "../../../../../../inc/djinterp/modules/net/c/tcp/tcp.h"  // dj_tcp_connection
#include "../../../../../../inc/djinterp/modules/net/c/tls/tls.h"  // sessions
#include "../db_internal.h"  // dj_internal_db_buffer, dj_db_name_list
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // int64_t


//==============================================================================
// 1.  MEMORY
//==============================================================================
// A record's values are many small pieces that live and die together, so they
// come from an arena: blocks taken from in order, never one by one freed.

// 1.1    Arenas
//------------------------------------------------------------------------------
// 1.1.1
// dj_internal_neo4j_block
//   struct: one block of an arena; its bytes follow it.
struct dj_internal_neo4j_block
{
    struct dj_internal_neo4j_block* next;      // the next, larger or the same
    size_t                          capacity;  // the bytes that follow
    size_t                          used;      // those taken
};

// 1.1.2
// dj_internal_neo4j_arena
//   struct: memory taken piece by piece and let go all at once. All zero is
// empty.
struct dj_internal_neo4j_arena
{
    struct dj_internal_neo4j_block* first;    // every block, in order
    struct dj_internal_neo4j_block* current;  // the one being taken from
};

/**
 * @brief Takes zeroed memory from an arena, aligned for any of the layer's
 *        types.
 *
 * @param[in,out] _arena  the arena.
 * @param[in]     _count  how many elements.
 * @param[in]     _size   each one's size.
 * @return the memory, which lives until the arena is reset or released; `NULL`
 *         when there is none, or for a product that overflows. Never `NULL` for
 *         want of anything else, a count of 0 included.
 */
void*
d_neo4j_internal_arena_take(
    struct dj_internal_neo4j_arena* _arena,
    size_t                          _count,
    size_t                          _size
);

// lets go everything taken: _reset keeps the blocks for the next use, and
// _release frees them
void
d_neo4j_internal_arena_reset(
    struct dj_internal_neo4j_arena* _arena
);

void
d_neo4j_internal_arena_release(
    struct dj_internal_neo4j_arena* _arena
);


//==============================================================================
// 2.  PACKSTREAM
//==============================================================================

// 2.1    Writing
//------------------------------------------------------------------------------
// 2.1.1
// dj_internal_neo4j_writer
//   struct: PackStream on its way into a buffer. The first failure stays, and
// every write after it does nothing, so a caller checks once, at the end.
struct dj_internal_neo4j_writer
{
    struct dj_internal_db_buffer* out;     // where it goes
    unsigned                      bolt;    // the connection's version, which
                                           // says what may be sent
    int                           result;  // 0, or the first failure
};

// writing - an integer; a text, or a map's key; the head of a list, of a map
// and of a structure, whose items the caller writes after it; and a value of
// any type a parameter may have, `_depth` the levels already open. What cannot
// be written is recorded in the writer, as neo4j_query.h's functions return it.
void
d_neo4j_internal_write_integer(
    struct dj_internal_neo4j_writer* _writer,
    int64_t                          _value
);

void
d_neo4j_internal_write_text(
    struct dj_internal_neo4j_writer* _writer,
    const char*                      _text
);

void
d_neo4j_internal_write_list(
    struct dj_internal_neo4j_writer* _writer,
    size_t                           _count
);

void
d_neo4j_internal_write_map(
    struct dj_internal_neo4j_writer* _writer,
    size_t                           _count
);

void
d_neo4j_internal_write_structure(
    struct dj_internal_neo4j_writer* _writer,
    unsigned                         _tag,
    unsigned                         _fields
);

void
d_neo4j_internal_write_value(
    struct dj_internal_neo4j_writer* _writer,
    const struct dj_neo4j_value*     _value,
    unsigned                         _depth
);

void
d_neo4j_internal_write_entries(
    struct dj_internal_neo4j_writer* _writer,
    const struct dj_neo4j_entry*     _entries,
    size_t                           _count,
    unsigned                         _depth
);

// 2.2    Reading
//------------------------------------------------------------------------------
// 2.2.1
// dj_internal_neo4j_reader
//   struct: PackStream being read from memory, into an arena. Nothing is
// believed of what a length says until the bytes are there. A value nested
// deeper than the layer goes is a failure in a record, which must be whole; in
// what the server says beside the records - a plan nests two levels an operator
// - `cuts` has it read as null, and the rest kept.
struct dj_internal_neo4j_reader
{
    const unsigned char*            at;     // the next byte
    const unsigned char*            end;    // past the last
    struct dj_internal_neo4j_arena* arena;  // where values go
    bool                            cuts;   // null for what is too deep
};

/**
 * @brief Reads one value and everything in it.
 *
 * @param[in,out] _reader  the reader, moved past the value.
 * @param[in]     _depth   the levels already open.
 * @param[out]    _value   receives the value, what it points at in the arena.
 * @return 0; D_NEO4J_LAYER_PROTOCOL for bytes that are no value; _TOO_DEEP; or
 *         _NO_MEMORY.
 */
int
d_neo4j_internal_read_value(
    struct dj_internal_neo4j_reader* _reader,
    unsigned                         _depth,
    struct dj_neo4j_value*           _value
);

/**
 * @brief Reads the head of a structure: a message, above all.
 *
 * @param[in,out] _reader  the reader, moved past the head.
 * @param[out]    _tag     receives its tag.
 * @param[out]    _fields  receives how many fields follow.
 * @return 0, or D_NEO4J_LAYER_PROTOCOL for bytes that are no structure.
 */
int
d_neo4j_internal_read_structure(
    struct dj_internal_neo4j_reader* _reader,
    unsigned*                        _tag,
    unsigned*                        _fields
);


//==============================================================================
// 3.  MESSAGES
//==============================================================================

// 3.1    Their tags
//------------------------------------------------------------------------------
// 3.1.1
// D_INTERNAL_NEO4J_REQUEST_<NAME>
//   constant: the tag of a message this side sends (the Bolt specification,
// "Messages").
#define D_INTERNAL_NEO4J_REQUEST_HELLO     0x01u
#define D_INTERNAL_NEO4J_REQUEST_GOODBYE   0x02u
#define D_INTERNAL_NEO4J_REQUEST_RESET     0x0Fu
#define D_INTERNAL_NEO4J_REQUEST_RUN       0x10u
#define D_INTERNAL_NEO4J_REQUEST_BEGIN     0x11u
#define D_INTERNAL_NEO4J_REQUEST_COMMIT    0x12u
#define D_INTERNAL_NEO4J_REQUEST_ROLLBACK  0x13u
#define D_INTERNAL_NEO4J_REQUEST_DISCARD   0x2Fu
#define D_INTERNAL_NEO4J_REQUEST_PULL      0x3Fu
#define D_INTERNAL_NEO4J_REQUEST_ROUTE     0x66u
#define D_INTERNAL_NEO4J_REQUEST_LOGON     0x6Au

// 3.1.2
// D_INTERNAL_NEO4J_REPLY_<NAME>
//   constant: the tag of a message the server sends.
#define D_INTERNAL_NEO4J_REPLY_SUCCESS     0x70u
#define D_INTERNAL_NEO4J_REPLY_RECORD      0x71u
#define D_INTERNAL_NEO4J_REPLY_IGNORED     0x7Eu
#define D_INTERNAL_NEO4J_REPLY_FAILURE     0x7Fu


//==============================================================================
// 4.  HANDLES
//==============================================================================

// 4.1    What a connection was asked for
//------------------------------------------------------------------------------
// 4.1.1
// dj_internal_neo4j_plan
//   struct: the options and the settings, read once and kept, so that the
// connection can be made again. Its texts are the handle's own, in one arena;
// the password's is wiped before it is freed.
struct dj_internal_neo4j_plan
{
    struct dj_internal_neo4j_arena texts;         // every text below
    const char*                    host;          // without brackets
    unsigned                       port;          // never 0
    bool                           routed;        // neo4j://
    enum dj_neo4j_tls              tls;           // off, verified, or any
    const char*                    ca_file;       // NULL: the system's
    const char*                    certificate;   // the client's; NULL: none
    const char*                    key;           // its key
    const char*                    scheme;        // "basic", "none", ...
    const char*                    user;          // NULL: none
    char*                          password;      // NULL: none
    const char*                    realm;         // NULL: none
    const char*                    impersonated;  // NULL: nobody
    const char*                    agent;         // the user agent
    const char*                    notify;        // NULL: the server's choice
    long                           connect_ms;    // 0: the system's
    long                           io_ms;         // 0: what the server advises
    long                           limit_ms;      // a transaction's; 0: the
                                                  // server's own
    int64_t                        fetch;         // records at a time
    enum dj_neo4j_access           access;        // what it is for
    size_t                         context_count;  // the routing context
    const struct dj_neo4j_entry*   context;       // its pairs, all texts
};

// 4.2    What went wrong
//------------------------------------------------------------------------------
// 4.2.1
// dj_internal_neo4j_failure
//   struct: a failure, whole. The handle keeps its last; a cursor cut short
// keeps its own, which may be read long after others have followed it.
struct dj_internal_neo4j_failure
{
    int                          result;    // 0: none
    struct dj_internal_db_buffer text;      // its message, terminated
    char                         name[96];  // the server's code
    char                         gql[6];    // its GQLSTATUS
};

// 4.3    The handle and the cursor
//------------------------------------------------------------------------------
// D_INTERNAL_NEO4J_INPUT
//   constant: the bytes read from the connection at a time.
#define D_INTERNAL_NEO4J_INPUT 16384u

// 4.3.1
// dj_neo4j
//   struct: a connection, by group:
//     the transport   what bytes move over: the layer's own socket, or the one
//                     given, or TLS over either.
//     the wire        bytes read and not yet used, a message being built, the
//                     requests to be sent, and the reply just read.
//     the server      what it said of itself.
//     the session     the database, the bookmarks, the transaction, the
//                     cursors, and which of them the next records are for.
//     the last        failure, and the last statement's summary.
struct dj_neo4j
{
    struct dj_internal_neo4j_plan plan;

    struct dj_tcp_connection  tcp;          // the layer's own socket
    struct dj_net_connection* given;        // the program's, or NULL
    bool                      given_owned;  // closed with the handle
    struct dj_tls_context     tls_context;  // live while `tls` is
    struct dj_tls_session*    tls;          // NULL: plain text
    struct dj_net_connection* transport;    // what bytes move over; NULL once
                                            // the connection is gone

    unsigned char                  input[D_INTERNAL_NEO4J_INPUT];
    size_t                         input_at;   // the next byte
    size_t                         input_end;  // past the last
    struct dj_internal_db_buffer   request;    // one message, whole
    struct dj_internal_db_buffer   output;     // requests in chunks, unsent
    struct dj_internal_db_buffer   reply;      // the last message read, whole
    struct dj_internal_neo4j_arena scratch;    // its values

    unsigned bolt;                // MAJOR*100 + MINOR
    char     agent[96];           // "Neo4j/5.26.35"
    char     connection_id[64];   // "bolt-17"
    char     address[D_NET_HOST_MAX + 8];  // "host:port", for messages

    char*                       database;     // NULL: the home database
    struct dj_internal_db_names bookmarks;    // waited for by the next
                                              // transaction
    char*                       bookmark;     // the latest; NULL: none
    bool                        transaction;  // one is open
    bool                        failed;       // and has failed
    struct dj_neo4j_cursor*     cursors;      // every open one, newest first
    struct dj_neo4j_cursor*     coming;       // the one whose records are on
                                              // their way; NULL: none

    struct dj_internal_neo4j_failure last;   // the last failure
    bool                             quiet;  // no failure is kept: one that
                                             // came before is being seen to

    struct dj_internal_neo4j_arena summary_arena;  // the summary's values
    struct dj_neo4j_value          summary;        // a MAP; NULL: none yet
    int64_t                        available_ms;   // that statement's first
                                                   // record; -1: not said
};

// 4.3.2
// dj_internal_neo4j_cursor_state
//   enum: where a cursor's records are.
enum dj_internal_neo4j_cursor_state
{
    D_INTERNAL_NEO4J_CURSOR_COMING = 0,  // some on their way
    D_INTERNAL_NEO4J_CURSOR_MORE,        // the server has more, not asked for
    D_INTERNAL_NEO4J_CURSOR_ENDED        // the server has no more, or the
                                         // cursor was cut short: its failure
                                         // says why
};

// 4.3.3
// dj_neo4j_cursor
//   struct: a statement's records. Those read ahead are kept as they came, each
// after its size, and decoded one at a time.
struct dj_neo4j_cursor
{
    struct dj_neo4j*                    db;        // NULL: closed before it
    struct dj_neo4j_cursor*             next;      // the handle's others
    enum dj_internal_neo4j_cursor_state state;
    struct dj_internal_neo4j_failure    failure;   // why it was cut short;
                                                   // none: it was not
    bool                                cut;       // by the program, which
                                                   // ended what it was in: its
                                                   // statement went well
    bool                                in_transaction;
    int64_t                             query;     // the server's number for it
                                                   // in a transaction; -1: none
    int64_t                             available_ms;  // until its first
                                                       // record; -1: not said
    struct dj_db_name_list              columns;   // their names
    struct dj_internal_db_buffer        kept;      // records read ahead
    size_t                              kept_at;   // the next of them
    struct dj_internal_neo4j_arena      arena;     // the current record
};


//==============================================================================
// 5.  FAILURES
//==============================================================================

// 5.1    Recording
//------------------------------------------------------------------------------
// recording - each records a failure on the handle and returns its result:
// _fail with a message of the layer's own, formatted as printf does; _fail_net
// with net's words, closing the connection; _fail_reply with what a FAILURE's
// map says; and _broken for a server that broke the protocol, saying how,
// closing the connection too
int
d_neo4j_internal_fail(
    struct dj_neo4j* _db,
    int              _result,
    const char*      _format,
    ...
);

int
d_neo4j_internal_fail_net(
    struct dj_neo4j*  _db,
    enum dj_net_error _error,
    const char*       _doing
);

int
d_neo4j_internal_fail_reply(
    struct dj_neo4j*             _db,
    const struct dj_neo4j_value* _metadata
);

int
d_neo4j_internal_broken(
    struct dj_neo4j* _db,
    const char*      _how
);

// keeping - each puts a failure over the one that was there, whose room it
// takes: _set_failure one of the layer's own, and _copy_failure another's. A
// message there is no memory for is left empty
void
d_neo4j_internal_set_failure(
    struct dj_internal_neo4j_failure* _failure,
    int                               _result,
    const char*                       _words
);

void
d_neo4j_internal_copy_failure(
    struct dj_internal_neo4j_failure*       _to,
    const struct dj_internal_neo4j_failure* _from
);


//==============================================================================
// 6.  THE WIRE
//==============================================================================

// 6.1    The connection
//------------------------------------------------------------------------------
/**
 * @brief Makes the connection the handle's plan asks for: the socket, TLS, the
 *        version of Bolt, the sign-in, and, for neo4j://, the way to a server
 *        of the cluster that is fit.
 *
 * @param[in,out] _db  the handle, without a connection.
 * @return 0, or the failure, recorded, the connection closed.
 */
int
d_neo4j_internal_open(
    struct dj_neo4j* _db
);

// closes the connection, saying goodbye first where `_politely` and it still
// stands, and ends every cursor that was not done with the result given
void
d_neo4j_internal_shut(
    struct dj_neo4j* _db,
    bool             _politely,
    int              _result
);

// 6.2    Requests and replies
//------------------------------------------------------------------------------
// a request is begun, its fields are written, and it is queued, which puts it
// in chunks after those queued before; _send sends all of them at once, over a
// connection that stands. _queue returns the writer's failure, recorded, and
// then nothing is queued
struct dj_internal_neo4j_writer
d_neo4j_internal_request(
    struct dj_neo4j* _db,
    unsigned         _tag,
    unsigned         _fields
);

int
d_neo4j_internal_queue(
    struct dj_neo4j*                       _db,
    const struct dj_internal_neo4j_writer* _writer
);

int
d_neo4j_internal_send(
    struct dj_neo4j* _db
);

/**
 * @brief Reads the next message whole, into the handle's `reply`.
 *
 * @param[in,out] _db      the handle, its connection standing.
 * @param[out]    _tag     receives its tag.
 * @param[out]    _reader  receives a reader at its first field, whose values go
 *                         to the handle's `scratch`.
 * @return 0; the connection's failure; D_NEO4J_LAYER_PROTOCOL for a message
 *         that is none of the server's, or has not the fields it should;
 *         D_NEO4J_LAYER_TOO_LARGE; or _NO_MEMORY - each recorded, and the
 *         connection closed.
 */
int
d_neo4j_internal_receive(
    struct dj_neo4j*                 _db,
    unsigned*                        _tag,
    struct dj_internal_neo4j_reader* _reader
);

/**
 * @brief Reads the map a SUCCESS or a FAILURE has.
 *
 * @param[in,out] _db        the handle.
 * @param[in,out] _reader    the reader d_neo4j_internal_receive gave.
 * @param[out]    _metadata  receives the map, in the handle's `scratch`.
 * @return 0; or D_NEO4J_LAYER_PROTOCOL or _NO_MEMORY, recorded, and the
 *         connection closed.
 */
int
d_neo4j_internal_metadata(
    struct dj_neo4j*                 _db,
    struct dj_internal_neo4j_reader* _reader,
    struct dj_neo4j_value*           _metadata
);

/**
 * @brief Reads the answer to a request that has no records.
 *
 * @param[in,out] _db        the handle.
 * @param[out]    _metadata  receives a SUCCESS's map, in the handle's
 *                           `scratch`, until the next message is read.
 * @return 0 for a SUCCESS; the server's code for a FAILURE, recorded; the
 *         connection's failure.
 */
int
d_neo4j_internal_answer(
    struct dj_neo4j*       _db,
    struct dj_neo4j_value* _metadata
);


//==============================================================================
// 7.  THE SESSION
//==============================================================================

// 7.1    Settling
//------------------------------------------------------------------------------
/**
 * @brief Brings the connection to where the next request may be sent: records
 *        on their way are read and kept, and, outside a transaction, so are all
 *        that their statement has.
 *
 * @param[in,out] _db  the handle.
 * @return 0; D_NEO4J_LAYER_CLOSED for a connection that is gone; a failure of
 *         the connection's. A failure of the statement whose records were read
 *         is its cursor's, and is not returned.
 */
int
d_neo4j_internal_settle(
    struct dj_neo4j* _db
);

/**
 * @brief Puts the server back where it takes requests, after a FAILURE: what
 *        was sent after the request that failed is ignored, and its transaction
 *        ended.
 *
 * @note The handle's last failure stays as it was, which is what the caller is
 *       to hear of. Where the connection is lost here, the next request finds
 *       it closed.
 *
 * @param[in,out] _db        the handle.
 * @param[in]     _awaiting  how many requests sent after the one that failed
 *                           are still to be answered.
 */
void
d_neo4j_internal_recover(
    struct dj_neo4j* _db,
    unsigned         _awaiting
);

// 7.2    Statements
//------------------------------------------------------------------------------
/**
 * @brief Runs a statement, and asks for its records or lets them go.
 *
 * @param[in,out] _db          the handle.
 * @param[in]     _cypher      the statement.
 * @param[in]     _parameters  its parameters.
 * @param[in]     _count       how many.
 * @param[out]    _cursor      receives a cursor over the records; `NULL` has
 *                             the first of them read and passed over and the
 *                             rest let go, and waits for the statement to end.
 * @return as d_neo4j_exec_params, recorded.
 */
int
d_neo4j_internal_run(
    struct dj_neo4j*             _db,
    const char*                  _cypher,
    const struct dj_neo4j_entry* _parameters,
    size_t                       _count,
    struct dj_neo4j_cursor**     _cursor
);

// 7.3    Records
//------------------------------------------------------------------------------
/**
 * @brief Reads a record's one field, a list, into an arena.
 *
 * @param[in]     _bytes    the field.
 * @param[in]     _size     its size.
 * @param[in]     _columns  how many values it should have.
 * @param[in,out] _arena    where the values go.
 * @param[out]    _values   receives them, `_columns` of them.
 * @return 0; D_NEO4J_LAYER_PROTOCOL for anything but a list of that many;
 *         _TOO_DEEP; or _NO_MEMORY.
 */
int
d_neo4j_internal_decode(
    const unsigned char*            _bytes,
    size_t                          _size,
    size_t                          _columns,
    struct dj_internal_neo4j_arena* _arena,
    const struct dj_neo4j_value**   _values
);

/**
 * @brief Records why a record that came could not be read, or made into rows.
 *
 * @param[in,out] _cursor  the record's cursor.
 * @param[in]     _result  the failure: as d_neo4j_internal_decode's.
 * @return `_result`; for D_NEO4J_LAYER_PROTOCOL the cursor is ended, and the
 *         connection closed.
 */
int
d_neo4j_internal_fail_record(
    struct dj_neo4j_cursor* _cursor,
    int                     _result
);

/**
 * @brief Finds a cursor's next record, asking the server for more when none is
 *        left on this side.
 *
 * @param[in,out] _cursor  the cursor.
 * @param[out]    _bytes   receives the record's one field, a list, until the
 *                         cursor or its handle is used again; `NULL` when the
 *                         records are done.
 * @param[out]    _size    receives its size.
 * @return 0, or the failure that cut the cursor short.
 */
int
d_neo4j_internal_next(
    struct dj_neo4j_cursor* _cursor,
    const unsigned char**   _bytes,
    size_t*                 _size
);

// lets a cursor go, ended before, its handle's list one shorter
void
d_neo4j_internal_free_cursor(
    struct dj_neo4j_cursor* _cursor
);

/**
 * @brief Ends a cursor: tells the server to let go what it has not sent.
 *
 * @param[in,out] _cursor  the cursor.
 * @return 0, or the statement's failure, or the connection's.
 */
int
d_neo4j_internal_end(
    struct dj_neo4j_cursor* _cursor
);

/**
 * @brief Reads up to a page of a cursor's records as rows.
 *
 * @param[in,out] _cursor  the cursor.
 * @param[in]     _max     the most to read.
 * @param[out]    _rows    receives the rows; written only on success.
 * @return as d_neo4j_cursor_fetch.
 */
int
d_neo4j_internal_rows(
    struct dj_neo4j_cursor* _cursor,
    size_t                  _max,
    struct dj_db_rows*      _rows
);

// 7.4    Transactions
//------------------------------------------------------------------------------
// what BEGIN, and a RUN outside a transaction, say of the transaction they
// begin: the database, the bookmarks, whom to act as, what it is for, and the
// options given. The writer is at the map's place, and is past it after.
void
d_neo4j_internal_write_extra(
    struct dj_neo4j*                 _db,
    struct dj_internal_neo4j_writer* _writer,
    enum dj_neo4j_access             _access,
    long                             _timeout_ms,
    const struct dj_neo4j_entry*     _metadata,
    size_t                           _metadata_count
);

// the bookmarks the next transaction waits for, as a list
void
d_neo4j_internal_write_bookmarks(
    const struct dj_neo4j*           _db,
    struct dj_internal_neo4j_writer* _writer
);

// keeps the bookmark a committed transaction's SUCCESS has, which the next
// transaction then waits for. Where memory runs out for it the handle has none,
// and the next waits for what this one did: the transaction is committed, so
// nothing here may fail
void
d_neo4j_internal_keep_bookmark(
    struct dj_neo4j*             _db,
    const struct dj_neo4j_value* _metadata
);

/**
 * @brief Has the server let go what the open transaction's cursors have not
 *        read, as it must before a COMMIT.
 *
 * @note Records read ahead stay to be read; after them each such cursor answers
 *       D_NEO4J_ERROR_TRANSACTION_NOT_FOUND.
 *
 * @param[in,out] _db  the handle, a transaction open.
 * @return 0, the transaction having failed where a statement of its did; or the
 *         connection's failure.
 */
int
d_neo4j_internal_let_go(
    struct dj_neo4j* _db
);

/**
 * @brief Rolls the open transaction back at the server, whatever of its results
 *        is on its way or still there.
 *
 * @note Records read ahead stay to be read; after them each cursor that was not
 *       done answers D_NEO4J_ERROR_TRANSACTION_NOT_FOUND.
 *
 * @param[in,out] _db  the handle, a transaction open that has not failed.
 * @return 0; the server's failure, recorded, the transaction over all the same;
 *         or the connection's.
 */
int
d_neo4j_internal_roll_back(
    struct dj_neo4j* _db
);

// ends every cursor that was not done, each to answer with the result given,
// and the words, once the records read ahead are read; `_cut` where that is the
// program's doing, or another statement's
void
d_neo4j_internal_end_cursors(
    struct dj_neo4j* _db,
    int              _result,
    const char*      _words,
    bool             _cut
);


//==============================================================================
// 8.  STATEMENT TEXT
//==============================================================================

// 8.1    Formatting
//------------------------------------------------------------------------------
/**
 * @brief Builds a statement from a format, quoting as Cypher does.
 *
 * @param[in,out] _db      the handle, on which a refusal is recorded; may be
 *                         `NULL`.
 * @param[out]    _out     receives the text; released by the caller on success.
 * @param[in]     _format  the format, as db_internal.h's d_internal_db_vformat
 *                         reads one.
 * @param[in]     _args    its arguments.
 * @return 0; D_NEO4J_LAYER_NO_MEMORY; or D_DB_INVALID_ARGUMENT.
 */
int
d_neo4j_internal_vformat(
    struct dj_neo4j*              _db,
    struct dj_internal_db_buffer* _out,
    const char*                   _format,
    va_list                       _args
);

// the two ways of quoting, as db_internal.h's d_internal_db_quoting calls them
bool
d_neo4j_internal_quote_literal(
    void*                         _context,
    struct dj_internal_db_buffer* _out,
    const char*                   _text
);

bool
d_neo4j_internal_quote_identifier(
    void*                         _context,
    struct dj_internal_db_buffer* _out,
    const char*                   _text
);


//==============================================================================
// 9.  THE CATALOG
//==============================================================================

// 9.1    Answers
//------------------------------------------------------------------------------
// answers - each runs a statement of the layer's own, one that asks, and reads
// its first column: _names every record's text, a null passed over; _number the
// first record's integer; and _text the first record's value as a text, to be
// released with free, NULL for a null. Each writes its answer on success alone,
// and returns as d_neo4j_exec_params, recorded; no record is D_DB_NOT_FOUND but
// to _names, whose list is then empty. _namesf builds its statement, as
// d_neo4j_execf does
int
d_neo4j_internal_names(
    struct dj_neo4j*             _db,
    const char*                  _cypher,
    const struct dj_neo4j_entry* _parameters,
    size_t                       _count,
    struct dj_db_name_list*      _names
);

int
d_neo4j_internal_namesf(
    struct dj_neo4j*        _db,
    struct dj_db_name_list* _names,
    const char*             _format,
    ...
);

int
d_neo4j_internal_number(
    struct dj_neo4j*             _db,
    const char*                  _cypher,
    const struct dj_neo4j_entry* _parameters,
    size_t                       _count,
    int64_t*                     _number
);

int
d_neo4j_internal_text(
    struct dj_neo4j*             _db,
    const char*                  _cypher,
    const struct dj_neo4j_entry* _parameters,
    size_t                       _count,
    char**                       _text
);

/**
 * @brief Asks whether there is a thing of a name.
 *
 * @param[in,out] _db      the handle; may be `NULL`.
 * @param[in]     _cypher  the statement: it counts what there is of $name.
 * @param[in]     _name    the name; may be `NULL`.
 * @param[out]    _exists  receives whether it counted any, `false` on a
 *                         failure; may be `NULL`.
 * @return as d_neo4j_exec_params; D_DB_INVALID_ARGUMENT for anything that is
 *         `NULL`.
 */
int
d_neo4j_internal_has(
    struct dj_neo4j* _db,
    const char*      _cypher,
    const char*      _name,
    bool*            _exists
);


#endif  // DJINTERP_C_DB_NEO4J_INTERNAL_H
