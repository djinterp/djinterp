/*******************************************************************************
* djinterp [db]                                                neo4j_fuzz_wire.c
*
* A libFuzzer harness for the Neo4j layer's reading of what a server sends.
*   An input's first byte chooses the version of Bolt, and whether the rest is
* all the server says, the handshake with it, or what it says once the layer is
* signed in; the second how many bytes a read gives. Over that the layer runs a
* program of every kind of call: a statement, two cursors side by side, rows, a
* transaction and its end. Each value it reads is copied, compared with its
* copy, and written as JSON and as text. It aborts when a copy differs, when a
* call that succeeded gives nothing, or when a handle whose connection broke
* says that it stands; the sanitizers catch the rest. Built only with clang's
* -fsanitize=fuzzer, outside the regular suites.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/db/c/neo4j/neo4j_fuzz_wire.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.28
*******************************************************************************/
// std
#include <stddef.h>  // size_t
#include <stdlib.h>  // abort
#include <string.h>  // memcpy, memset, strcmp, strstr
// djinterp
#include "../../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../../inc/djinterp/modules/db/c/neo4j/neo4j.h"  // under test
#include "../../../../../../inc/djinterp/modules/net/c/net_common.h"  // dj_net_connection
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint8_t


// dj_fuzz_neo4j_server
//   struct: a server that says what it is given, and takes whatever it is sent.
struct dj_fuzz_neo4j_server
{
    struct dj_net_connection base;       // the connection; must stay first
    const uint8_t*           parts[2];   // what it says: a welcome of the
                                         // harness's, and the input's
    size_t                   sizes[2];
    size_t                   part;       // the one being read
    size_t                   at;         // the next byte of it
    size_t                   piece;      // the most bytes a read gives
    bool                     open;       // until closed
};

/**
 * @brief The connection's read: a piece of what is left, then the end.
 *
 * @param[in,out] _connection  the server.
 * @param[out]    _buffer      receives the bytes.
 * @param[in]     _size        its size.
 * @return the count, and D_NET_OK.
 */
static
struct dj_net_io_result
d_fuzz_neo4j_read(
    struct dj_net_connection* _connection,
    void*                     _buffer,
    size_t                    _size
)
{
    struct dj_fuzz_neo4j_server* const server =
        (struct dj_fuzz_neo4j_server*)_connection;

    // on to the input where the welcome is read
    if ( (server->part == 0u) &&
         (server->at == server->sizes[0]) )
    {
        server->part = 1u;
        server->at   = 0u;
    }

    const size_t left = server->sizes[server->part] - server->at;
    const size_t most = (server->piece < _size) ? server->piece
                                                : _size;
    const size_t size = (left < most) ? left
                                      : most;

    if (size > 0u)
    {
        memcpy(_buffer,
               server->parts[server->part] + server->at,
               size);
        server->at += size;
    }

    return d_net_io_result_make(size,
                                D_NET_OK);
}

/**
 * @brief The connection's write: everything is taken.
 *
 * @param[in,out] _connection  the server.
 * @param[in]     _data        the bytes.
 * @param[in]     _size        how many.
 * @return `_size`, and D_NET_OK.
 */
static
struct dj_net_io_result
d_fuzz_neo4j_write(
    struct dj_net_connection* _connection,
    const void*               _data,
    size_t                    _size
)
{
    (void)_connection;
    (void)_data;

    return d_net_io_result_make(_size,
                                D_NET_OK);
}

/**
 * @brief Whether the connection was not closed.
 *
 * @param[in] _connection  the server.
 * @return `true` until it is.
 */
static
bool
d_fuzz_neo4j_is_open(
    const struct dj_net_connection* _connection
)
{
    return ((const struct dj_fuzz_neo4j_server*)_connection)->open;
}

/**
 * @brief Closes the connection.
 *
 * @param[in,out] _connection  the server.
 */
static
void
d_fuzz_neo4j_close(
    struct dj_net_connection* _connection
)
{
    ((struct dj_fuzz_neo4j_server*)_connection)->open = false;

    return;
}

// dj_internal_fuzz_neo4j_vtable
//   table: the server's operations: the four a connection must have.
static const struct dj_net_connection_vtable dj_internal_fuzz_neo4j_vtable =
{
    d_fuzz_neo4j_read, d_fuzz_neo4j_write, d_fuzz_neo4j_is_open,
    d_fuzz_neo4j_close, NULL, NULL, NULL, NULL, NULL
};

/**
 * @brief Aborts where something that must hold does not.
 *
 * @param[in] _holds  whether it does.
 */
static
void
d_fuzz_neo4j_check(
    bool _holds
)
{
    if (!_holds)
    {
        abort();
    }

    return;
}

/**
 * @brief Does with a value read whatever a program may.
 *
 * @param[in] _value  the value.
 *
 * Nothing nests deeper here than the layer read, so only memory could fail, and
 * a text that would be longer than a message may be.
 */
static
void
d_fuzz_neo4j_use_value(
    const struct dj_neo4j_value* _value
)
{
    struct dj_neo4j_value* copy  = NULL;
    char*                  json  = NULL;
    char*                  again = NULL;
    char*                  text  = NULL;

    d_fuzz_neo4j_check(d_neo4j_value_copy(_value,
                                          &copy) == 0);

    const int result = d_neo4j_value_to_json(_value,
                                             &json);

    d_fuzz_neo4j_check( (result == 0) ||
                        (result == D_NEO4J_LAYER_TOO_LARGE) );
    d_fuzz_neo4j_check(d_neo4j_value_to_json(copy,
                                             &again) == result);
    d_fuzz_neo4j_check(d_neo4j_value_format(_value,
                                            &text) == result);

    if (result == 0)
    {
        // what a server could not send equals nothing but itself
        d_fuzz_neo4j_check(strcmp(json,
                                  again) == 0);
        d_fuzz_neo4j_check( (d_neo4j_value_equal(_value,
                                                 copy)) ||
                            (strstr(json,
                                    ", which needs Bolt ") != NULL) );
    }

    (void)d_neo4j_value_find(_value,
                             "a");
    d_db_free(json);
    d_db_free(again);
    d_db_free(text);
    d_db_free(copy);

    return;
}

/**
 * @brief Reads a cursor to its end, or its failure, and closes it.
 *
 * @param[in,out] _cursor  the cursor; may be `NULL`.
 */
static
void
d_fuzz_neo4j_drain(
    struct dj_neo4j_cursor* _cursor
)
{
    const struct dj_neo4j_value* record = NULL;

    while (!d_neo4j_cursor_is_done(_cursor))
    {
        const int result = d_neo4j_cursor_next(_cursor,
                                               &record);

        for (size_t i = 0u;
             ( (record) &&
               (i < d_neo4j_cursor_column_count(_cursor)) );
             ++i)
        {
            d_fuzz_neo4j_use_value(&record[i]);
        }

        // a record passed over is followed by others; anything else ends it
        d_fuzz_neo4j_check( (result == 0)                       ||
                            (result == D_NEO4J_LAYER_TOO_DEEP)  ||
                            (d_neo4j_cursor_is_done(_cursor)) );
    }

    (void)d_neo4j_cursor_close(_cursor);

    return;
}

/**
 * @brief A program over a handle: a call of every kind.
 *
 * @param[in,out] _db  the handle.
 */
static
void
d_fuzz_neo4j_program(
    struct dj_neo4j* _db
)
{
    struct dj_neo4j_cursor* first   = NULL;
    struct dj_neo4j_cursor* second  = NULL;
    struct dj_db_rows       rows    = { 0u, 0u, NULL, NULL };
    struct dj_neo4j_summary summary;  // filled before it is read
    char*                   text    = NULL;

    (void)d_neo4j_exec(_db,
                       "A");

    if (d_neo4j_summary(_db,
                        &summary) == 0)
    {
        d_fuzz_neo4j_use_value(summary.metadata);
    }

    // two side by side, the first read ahead
    (void)d_neo4j_query_cursor(_db,
                               &first,
                               "B",
                               NULL,
                               0u);
    (void)d_neo4j_query_cursor(_db,
                               &second,
                               "C",
                               NULL,
                               0u);
    d_fuzz_neo4j_drain(second);
    d_fuzz_neo4j_drain(first);

    if (d_neo4j_query_rows(_db,
                           &rows,
                           "D") == 0)
    {
        d_db_rows_free(&rows);
    }

    (void)d_neo4j_query_text(_db,
                             &text,
                             "E");
    d_db_free(text);
    (void)d_neo4j_begin(_db);
    first  = NULL;
    second = NULL;
    (void)d_neo4j_query_cursor(_db,
                               &first,
                               "F",
                               NULL,
                               0u);
    (void)d_neo4j_query_cursor(_db,
                               &second,
                               "G",
                               NULL,
                               0u);
    (void)d_neo4j_commit(_db);
    d_fuzz_neo4j_drain(first);
    d_fuzz_neo4j_drain(second);
    (void)d_neo4j_ping(_db);
    d_fuzz_neo4j_check( (!d_neo4j_in_transaction(_db)) &&
                        ( (d_neo4j_is_open(_db)) ||
                          (d_neo4j_exec(_db,
                                        "H") == D_NEO4J_LAYER_CLOSED) ) );

    return;
}

/*
LLVMFuzzerTestOneInput
  libFuzzer's entry: one input, one server.
*/
int
LLVMFuzzerTestOneInput(
    const uint8_t* _data,
    size_t         _size
)
{
    // each: the version agreed on, HELLO's answer, and LOGON's but for 5.0's
    static const uint8_t welcomes[4][22] =
    {
        { 0u, 0u, 0u, 5u, 0u, 3u, 0xB1u, 0x70u, 0xA0u, 0u, 0u },
        { 0u, 0u, 4u, 5u, 0u, 3u, 0xB1u, 0x70u, 0xA0u, 0u, 0u, 0u, 3u, 0xB1u,
          0x70u, 0xA0u, 0u, 0u },
        { 0u, 0u, 8u, 5u, 0u, 3u, 0xB1u, 0x70u, 0xA0u, 0u, 0u, 0u, 3u, 0xB1u,
          0x70u, 0xA0u, 0u, 0u },
        { 0u, 0u, 1u, 6u, 0u, 3u, 0xB1u, 0x70u, 0xA0u, 0u, 0u, 0u, 3u, 0xB1u,
          0x70u, 0xA0u, 0u, 0u }
    };
    static const struct dj_neo4j_setting fetch[1] =
    {
        { D_NEO4J_SETTING_FETCH_SIZE, 2ul, NULL }
    };
    struct dj_fuzz_neo4j_server server;  // filled before it is read
    struct dj_neo4j*            db = NULL;

    if (_size < 2u)
    {
        return 0;
    }

    const unsigned version = _data[0] & 3u;

    memset(&server,
           0,
           sizeof(server));
    (void)d_net_connection_init(&server.base,
                                &dj_internal_fuzz_neo4j_vtable);
    server.open     = true;
    server.piece    = (_data[1] == 0u) ? 65536u
                                       : _data[1];
    server.parts[0] = welcomes[version];
    server.sizes[0] = ((_data[0] & 4u) != 0u) ? 0u
                      : (version == 0u)       ? 11u
                                              : 18u;
    server.parts[1] = _data + 2;
    server.sizes[1] = _size - 2u;

    const int result = d_neo4j_adopt(&server.base,
                                     false,
                                     NULL,
                                     fetch,
                                     1u,
                                     &db,
                                     NULL);

    d_fuzz_neo4j_check((result == 0) == (db != NULL));

    if (db)
    {
        d_fuzz_neo4j_program(db);
        (void)d_neo4j_close(db);
    }

    d_fuzz_neo4j_check(server.open);

    return 0;
}
