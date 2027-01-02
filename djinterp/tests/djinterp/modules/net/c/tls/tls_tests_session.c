/*******************************************************************************
* djinterp [net]                                             tls_tests_session.c
*
* Tests of the TLS kernel's sessions over a net.h connection.
*   Each test opens a client and a server session over a pipe and drives
* them in turn: through a handshake, a transfer, the ways a stream ends, and
* the ways a peer is refused. The transport is an ordinary connection
* throughout, so these are also the tests of how the pump reads and writes
* one.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/net/c/tls/tls_tests_session.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.13
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "./tls_tests.h"  // corresponding header
// std
#include <string.h>  // memcmp, strcmp
// djinterp
#include "../net_tests_support.h"  // d_tests_net_pattern
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t


/**
 * @brief Opens a pair over the run's contexts and handshakes it; false if
 *        either step failed.
 *
 * @param[out] _pair  the pair.
 * @param[in]  _host  the name the client checks.
 * @return true when open and handshaken; false otherwise.
 */
static
bool
d_tests_tls_ready_pair(
    struct dj_tests_tls_pair* _pair,
    const char*               _host
)
{
    struct dj_tests_tls_world* const world  = d_tests_tls_world();
    enum dj_tls_error                client = D_TLS_OK;
    enum dj_tls_error                server = D_TLS_OK;

    return ( (world)                         &&
             (d_tests_tls_pair_open(_pair,
                                    &world->client,
                                    &world->server,
                                    _host))  &&
             (d_tests_tls_pair_handshake(_pair,
                                         &client,
                                         &server)) );
}

// dj_tests_tls_broken
//   struct: a transport whose writes all succeed and whose reads fail with
// `error`, for a session that meets a broken connection.
struct dj_tests_tls_broken
{
    struct dj_net_connection base;
    enum dj_net_error        error;
};

/**
 * @brief A broken connection's read: it fails with the error it was given.
 *
 * @param[in]  _connection  the connection.
 * @param[out] _buffer      receives nothing.
 * @param[in]  _size        how many, at most.
 * @return nothing read, and the error.
 */
static
struct dj_net_io_result
d_tests_tls_broken_read(
    struct dj_net_connection* _connection,
    void*                     _buffer,
    size_t                    _size
)
{
    (void)_buffer;
    (void)_size;

    return d_net_io_result_make(0u,
                                ((struct dj_tests_tls_broken*)_connection)
                                ->error);
}

/**
 * @brief A broken connection's write: it takes everything.
 *
 * @param[in] _connection  the connection.
 * @param[in] _data        the bytes.
 * @param[in] _size        how many.
 * @return every byte taken.
 */
static
struct dj_net_io_result
d_tests_tls_broken_write(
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
 * @brief Whether a broken connection is open: always, the failure being in its
 *        reads.
 *
 * @param[in] _connection  the connection.
 * @return true, always.
 */
static
bool
d_tests_tls_broken_is_open(
    const struct dj_net_connection* _connection
)
{
    (void)_connection;

    return true;
}

/**
 * @brief Nothing to release.
 *
 * @param[in] _connection  the connection.
 */
static
void
d_tests_tls_broken_close(
    struct dj_net_connection* _connection
)
{
    (void)_connection;

    return;
}

/*
BROKEN_OPERATIONS
  The broken transport's table: the four required operations.
*/
static const struct dj_net_connection_vtable BROKEN_OPERATIONS =
{
    d_tests_tls_broken_read,
    d_tests_tls_broken_write,
    d_tests_tls_broken_is_open,
    d_tests_tls_broken_close,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL
};

/*
PARTIAL_OPERATIONS
  A table without its required write, which a session must refuse.
*/
static const struct dj_net_connection_vtable PARTIAL_OPERATIONS =
{
    d_tests_tls_broken_read,
    NULL,
    d_tests_tls_broken_is_open,
    d_tests_tls_broken_close,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL
};

/**
 * @brief The host half of d_tests_tls_init: a server names none, a verifying
 *        client must name one, and a name must be well formed.
 *
 * @param[in]     _world  the world.
 * @param[in,out] _suite  the suite the checks are counted in.
 * @return true when every check held; false otherwise.
 */
static
bool
d_tests_tls_init_hosts(
    struct dj_tests_tls_world* _world,
    struct dj_test_suite*      _suite
)
{
    struct dj_net_pipe        pipe    = { .rings[0].size = 0u };
    unsigned char             a[64]   = { 0 };
    unsigned char             b[64]   = { 0 };
    struct dj_tls_session     session = { .owns_transport = false };
    const struct dj_pack_text named   = { "localhost", 9u };
    const struct dj_pack_text none    = { "", 0u };
    const struct dj_pack_text bad     = { "bad..name", 9u };

    (void)d_net_pipe_init(&pipe,
                          a,
                          sizeof(a),
                          b,
                          sizeof(b));

    struct dj_net_connection* const end = d_net_pipe_connection(&pipe,
                                                                D_NET_PIPE_A);

    const bool refused =
        ( (d_tls_session_init(&session,
                              &_world->server,
                              end,
                              named) == D_TLS_ERROR_INVALID_ARGUMENT)  &&
          (d_tls_session_init(&session,
                              &_world->client,
                              end,
                              none) == D_TLS_ERROR_INVALID_ARGUMENT)   &&
          (d_tls_session_init(&session,
                              &_world->client,
                              end,
                              bad) == D_TLS_ERROR_MALFORMED) );

    d_tls_session_destroy(&session);

    return D_TESTS_NET_ASSERT(refused,
                              "d_tls_session_init",
                              "hosts: none for servers, valid for clients",
                              _suite);
}

/*
d_tests_tls_init
  Session init.
  Tests the following:
  - NULL arguments, and a transport without a required operation, are
    refused
  - a refused session is still a connection, a closed one, whose reads
    report CLOSED
  - hosts (d_tests_tls_init_hosts)
*/
bool
d_tests_tls_init(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_tls_world* const world   = d_tests_tls_world();
    struct dj_tests_tls_broken       broken  = { { NULL }, D_NET_OK };
    struct dj_tests_tls_broken       partial = { { &PARTIAL_OPERATIONS },
                                                D_NET_OK };
    struct dj_tls_session            session = { .owns_transport = false };
    const struct dj_pack_text        host    = { "localhost", 9u };
    unsigned char                    byte    = 0u;
    bool                             result  = true;

    (void)d_net_connection_init(&broken.base,
                                &BROKEN_OPERATIONS);

    const bool refused =
        ( (world)                                                     &&
          (d_tls_session_init(NULL,
                              &world->client,
                              &broken.base,
                              host) == D_TLS_ERROR_INVALID_ARGUMENT)  &&
          (d_tls_session_init(&session,
                              NULL,
                              &broken.base,
                              host) == D_TLS_ERROR_INVALID_ARGUMENT)  &&
          (d_tls_session_init(&session,
                              &world->client,
                              NULL,
                              host) == D_TLS_ERROR_INVALID_ARGUMENT)  &&
          (d_tls_session_init(&session,
                              &world->client,
                              &partial.base,
                              host) == D_TLS_ERROR_INVALID_ARGUMENT) );
    const bool closed =
        ( (!d_net_connection_is_open(&session.base)) &&
          (d_net_connection_read(&session.base,
                                 &byte,
                                 1u).error == D_NET_ERROR_CLOSED) );

    result = D_TESTS_NET_ASSERT(refused,
                                "d_tls_session_init",
                                "NULLs and incomplete transports are refused",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT(closed,
                                "d_tls_session_init",
                                "a refused session is a closed connection",
                                _suite) && result;

    return ( (world)                           &&
             (d_tests_tls_init_hosts(world,
                                     _suite))  &&
             (result) );
}

/*
d_tests_tls_handshake
  Handshakes.
  Tests the following:
  - a handshake over a pipe cutting every read and write to 7 bytes, with
    both sides blocking on it in turn, completes
  - the client knows the version, the cipher, and the server's certificate;
    the server checked nothing of the client
  - neither side waits on anything afterwards
*/
bool
d_tests_tls_handshake(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_tls_world* const world  = d_tests_tls_world();
    struct dj_tests_tls_pair         pair   = { .pipe.rings[0].size = 0u };
    struct dj_tls_info               client = { .version = D_TLS_VERSION_NONE };
    struct dj_tls_info               server = { .version = D_TLS_VERSION_NONE };
    enum dj_tls_error                cs     = D_TLS_OK;
    enum dj_tls_error                ss     = D_TLS_OK;

    const bool opened = ( (world) &&
                          (d_tests_tls_pair_open(&pair,
                                                 &world->client,
                                                 &world->server,
                                                 "localhost")) );

    d_net_pipe_set_chunk(&pair.pipe,
                         D_NET_PIPE_A,
                         7u);
    d_net_pipe_set_chunk(&pair.pipe,
                         D_NET_PIPE_B,
                         7u);

    const bool shaken =
        ( (opened)                                                   &&
          (d_tests_tls_pair_handshake(&pair,
                                      &cs,
                                      &ss))                          &&
          (d_tls_session_state(&pair.client) ==
           D_TLS_STATE_ESTABLISHED)                                  &&
          (d_tls_session_wants(&pair.client) == D_TLS_WANT_NOTHING)  &&
          (d_tls_session_wants(&pair.server) == D_TLS_WANT_NOTHING)  &&
          (d_tls_session_info(&pair.client,
                              &client))                              &&
          (d_tls_session_info(&pair.server,
                              &server)) );
    const bool learned =
        ( (shaken)                                   &&
          (client.version >= D_TLS_VERSION_TLS1_2)   &&
          (client.cipher[0] != '\0')                 &&
          (client.has_peer_certificate)              &&
          (client.verify == D_TLS_VERIFY_FLAG_NONE)  &&
          (server.verify == D_TLS_VERIFY_FLAG_NOT_PERFORMED) );

    d_tests_tls_pair_close(&pair);

    return D_TESTS_NET_ASSERT( (learned),
                               "d_tls_session_handshake",
                               "completes 7 bytes at a time, and learns",
                               _suite);
}

/*
d_tests_tls_exchange
  Exchanges.
  Tests the following:
  - 100,000 bytes from the client and 50,000 from the server arrive whole
    and in order, through rings far smaller than either
  - each side counts ciphertext both ways
*/
bool
d_tests_tls_exchange(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_tls_pair pair = { .pipe.rings[0].size = 0u };

    const bool moved =
        ( (d_tests_tls_ready_pair(&pair,
                                  "localhost"))  &&
          (d_tests_tls_pair_move(&pair.client,
                                 &pair.server,
                                 100000u))       &&
          (d_tests_tls_pair_move(&pair.server,
                                 &pair.client,
                                 50000u))        &&
          (pair.client.bytes_out > 100000u)      &&
          (pair.client.bytes_in > 50000u) );

    d_tests_tls_pair_close(&pair);

    return D_TESTS_NET_ASSERT(moved,
                              "d_tls_session_read and write",
                              "both ways, whole and in order",
                              _suite);
}

/*
d_tests_tls_resume
  Resuming a TLS session, over the OpenSSL engine.
  Tests the following:
  - a resumption offer is refused for a NULL argument, a server's session, a
    session not yet established, sessions of different contexts, and a session
    already past its handshake
  - after the first session has read the server's data, and with it, under TLS
    1.3, the server's session tickets, a second session offered the first
    resumes it and says so; the first did not
*/
bool
d_tests_tls_resume(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_tls_world* const world  = d_tests_tls_world();
    struct dj_tests_tls_pair         first  = { .pipe.rings[0].size = 0u };
    struct dj_tests_tls_pair         second = { .pipe.rings[0].size = 0u };
    struct dj_tls_context            other  = { .engine = NULL };
    struct dj_tls_config             config = { .role = D_TLS_ROLE_CLIENT };
    struct dj_tls_info               info   = { .resumed = false };
    enum dj_tls_error                client = D_TLS_OK;
    enum dj_tls_error                server = D_TLS_OK;
    bool                             result = true;

    // the world's contexts, and a second client context
    if (!D_TESTS_NET_ASSERT(world != NULL,
                            "d_tls_session_resume",
                            "the test world is open",
                            _suite))
    {
        return false;
    }

    d_tests_tls_client_config(&config);

    const bool opened =
        ( (d_tests_tls_pair_open(&first,
                                 &world->client,
                                 &world->server,
                                 "localhost"))  &&
          (d_tests_tls_pair_open(&second,
                                 &world->client,
                                 &world->server,
                                 "localhost"))  &&
          (d_tests_tls_context(&other,
                               &config)) );

    result = D_TESTS_NET_ASSERT(
                 ( (opened)                        &&
                   (d_tls_session_resume(NULL,
                                         &first.client) ==
                    D_TLS_ERROR_INVALID_ARGUMENT)  &&
                   (d_tls_session_resume(&second.client,
                                         NULL) ==
                    D_TLS_ERROR_INVALID_ARGUMENT)  &&
                   (d_tls_session_resume(&second.server,
                                         &first.server) ==
                    D_TLS_ERROR_INVALID_ARGUMENT)  &&
                   (d_tls_session_resume(&second.client,
                                         &first.client) ==
                    D_TLS_ERROR_INVALID_ARGUMENT) ),
                 "d_tls_session_resume",
                 "refuses NULL, a server, and a session not established",
                 _suite) && result;

    const bool resumed =
        ( (d_tests_tls_pair_handshake(&first,
                                      &client,
                                      &server))              &&
          (d_tests_tls_pair_move(&first.server,
                                 &first.client,
                                 64u))                       &&
          (d_tls_session_resume(&second.client,
                                &first.client) == D_TLS_OK)  &&
          (d_tests_tls_pair_handshake(&second,
                                      &client,
                                      &server))              &&
          (d_tls_session_info(&second.client,
                              &info))                        &&
          (info.resumed) );

    result = D_TESTS_NET_ASSERT(resumed,
                                "d_tls_session_resume",
                                "a second session resumes the first",
                                _suite) && result;

    const bool first_full = ( (d_tls_session_info(&first.client,
                                                  &info)) &&
                              (!info.resumed) );

    result = D_TESTS_NET_ASSERT(
                 ( (first_full) &&
                   (d_tls_session_resume(&second.client,
                                         &first.client) ==
                    D_TLS_ERROR_INVALID_ARGUMENT) ),
                 "d_tls_session_resume",
                 "the first was full; an established session takes no offer",
                 _suite) && result;
    d_tests_tls_pair_close(&second);

    // a session of another context is refused
    struct dj_tls_session stranger = { .context = NULL };
    const struct dj_pack_text host = { "localhost",
                                      9u };

    result = D_TESTS_NET_ASSERT(
                 ( (d_tls_session_init(&stranger,
                                       &other,
                                       d_net_pipe_connection(&first.pipe,
                                                             D_NET_PIPE_A),
                                       host) == D_TLS_OK) &&
                   (d_tls_session_resume(&stranger,
                                         &first.client) ==
                    D_TLS_ERROR_INVALID_ARGUMENT) ),
                 "d_tls_session_resume",
                 "refuses a session of another context",
                 _suite) && result;
    d_tls_session_destroy(&stranger);
    d_tests_tls_pair_close(&first);
    d_tls_context_destroy(&other);

    return result;
}

/**
 * @brief Reads `_size` bytes at a pair's server into `_out`, flushing the
 *        client whenever it waits to write; false on any failure, or if the
 *        rounds run out.
 *
 * @param[in,out] _pair  the pair.
 * @param[out]    _out   receives the bytes.
 * @param[in]     _size  how many.
 * @return true when every byte arrived; false otherwise.
 */
static
bool
d_tests_tls_collect(
    struct dj_tests_tls_pair* _pair,
    unsigned char*            _out,
    size_t                    _size
)
{
    size_t received = 0u;
    bool   going    = true;

    // turn by turn, until everything has arrived
    for (unsigned int round = 0u;
         ( (going)             &&
           (received < _size)  &&
           (round < 100000u) );
         ++round)
    {
        size_t                  count = 0u;
        enum dj_tls_error       flush = D_TLS_OK;
        const enum dj_tls_error read  = d_tls_session_read(&_pair->server,
                                                           _out + received,
                                                           _size - received,
                                                           &count);

        received += count;

        // the client's ciphertext goes on once the pipe has room
        if (d_tls_session_wants(&_pair->client) == D_TLS_WANT_WRITE)
        {
            flush = d_tls_session_flush(&_pair->client);
        }

        going = ( ( (read == D_TLS_OK) ||
                    (read == D_TLS_ERROR_WOULD_BLOCK) ) &&
                  ( (flush == D_TLS_OK) ||
                    (flush == D_TLS_ERROR_WOULD_BLOCK) ) );
    }

    return (received == _size);
}

// dj_tests_tls_record
//   struct: a whole record's plaintext, as sent and as it arrived.
struct dj_tests_tls_record
{
    unsigned char sent[D_TLS_RECORD_PLAINTEXT_MAX];
    unsigned char seen[D_TLS_RECORD_PLAINTEXT_MAX];
};

/*
d_tests_tls_wants
  What a session awaits.
  Tests the following:
  - an established session awaits nothing
  - a read with nothing to read would block, awaiting the transport's
    bytes
  - a write of a whole record - more than the session's stage holds -
    into a pipe that takes less is taken whole, and awaits the transport's
    room for the rest
  - the rest goes out as the peer reads, whole, and then nothing is awaited
*/
bool
d_tests_tls_wants(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_tls_record record = { { 0 }, { 0 } };
    struct dj_tests_tls_pair   pair   = { .pipe.rings[0].size = 0u };
    unsigned char              byte   = 0u;
    size_t                     count  = 0u;
    size_t                     taken  = 0u;
    bool                       result = true;

    d_tests_net_pattern(record.sent,
                        sizeof(record.sent),
                        3u);

    const bool ready   = d_tests_tls_ready_pair(&pair,
                                                "localhost");
    const bool waiting =
        ( (ready)                                                    &&
          (d_tls_session_wants(&pair.client) == D_TLS_WANT_NOTHING)  &&
          (d_tls_session_read(&pair.server,
                              &byte,
                              1u,
                              &count) == D_TLS_ERROR_WOULD_BLOCK)    &&
          (d_tls_session_wants(&pair.server) == D_TLS_WANT_READ)     &&
          (d_tls_session_write(&pair.client,
                               record.sent,
                               sizeof(record.sent),
                               &taken) == D_TLS_OK)                  &&
          (taken == sizeof(record.sent))                             &&
          (d_tls_session_wants(&pair.client) == D_TLS_WANT_WRITE) );
    const bool arrived =
        ( (waiting)                                        &&
          (d_tests_tls_collect(&pair,
                               record.seen,
                               sizeof(record.seen)))       &&
          (memcmp(record.seen,
                  record.sent,
                  sizeof(record.sent)) == 0)               &&
          (d_tls_session_flush(&pair.client) == D_TLS_OK)  &&
          (d_tls_session_wants(&pair.client) == D_TLS_WANT_NOTHING) );

    d_tests_tls_pair_close(&pair);

    result = D_TESTS_NET_ASSERT(waiting,
                                "d_tls_session_wants",
                                "a blocked call says what it awaits",
                                _suite) && result;

    return ( (D_TESTS_NET_ASSERT(arrived,
                                 "d_tls_session_wants",
                                 "a record past the stage goes out whole",
                                 _suite)) &&
             (result) );
}

/*
d_tests_tls_close_notify
  close_notify.
  Tests the following:
  - the server's close_notify reaches the client as CLOSED, on every read
  - the client answers with its own, and both sessions are then CLOSED
  - a write after this end's close_notify is refused
*/
bool
d_tests_tls_close_notify(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_tls_pair pair  = { .pipe.rings[0].size = 0u };
    unsigned char            byte  = 0u;
    size_t                   count = 0u;

    const bool ready = d_tests_tls_ready_pair(&pair,
                                              "localhost");
    const bool ended =
        ( (ready)                                                    &&
          (d_tls_session_shutdown(&pair.server) == D_TLS_OK)         &&
          (d_tls_session_read(&pair.client,
                              &byte,
                              1u,
                              &count) == D_TLS_ERROR_CLOSED)         &&
          (d_tls_session_read(&pair.client,
                              &byte,
                              1u,
                              &count) == D_TLS_ERROR_CLOSED)         &&
          (d_tls_session_shutdown(&pair.client) == D_TLS_OK)         &&
          (d_tls_session_state(&pair.client) == D_TLS_STATE_CLOSED)  &&
          (d_tls_session_read(&pair.server,
                              &byte,
                              1u,
                              &count) == D_TLS_ERROR_CLOSED)         &&
          (d_tls_session_state(&pair.server) == D_TLS_STATE_CLOSED)  &&
          (d_tls_session_write(&pair.client,
                               "x",
                               1u,
                               &count) == D_TLS_ERROR_STATE) );

    d_tests_tls_pair_close(&pair);

    return D_TESTS_NET_ASSERT(ended,
                              "close_notify",
                              "an orderly end, both ways",
                              _suite);
}

/*
d_tests_tls_truncation
  Truncation.
  Tests the following:
  - a transport that ends without close_notify is TRUNCATED, never CLOSED,
    and the failure sticks
  - the transport's last word was the end of its stream: D_NET_OK
*/
bool
d_tests_tls_truncation(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_tls_pair pair  = { .pipe.rings[0].size = 0u };
    unsigned char            byte  = 0u;
    size_t                   count = 0u;

    const bool ready = d_tests_tls_ready_pair(&pair,
                                              "localhost");

    // the server's end goes without a word
    d_net_connection_close(d_net_pipe_connection(&pair.pipe,
                                                 D_NET_PIPE_B));

    const bool truncated =
        ( (ready)                                                         &&
          (d_tls_session_read(&pair.client,
                              &byte,
                              1u,
                              &count) == D_TLS_ERROR_TRUNCATED)           &&
          (d_tls_session_state(&pair.client) == D_TLS_STATE_FAILED)       &&
          (d_tls_session_failure(&pair.client) == D_TLS_ERROR_TRUNCATED)  &&
          (d_tls_session_flush(&pair.client) == D_TLS_ERROR_TRUNCATED)    &&
          (d_tls_session_transport_error(&pair.client) == D_NET_OK) );

    d_tests_tls_pair_close(&pair);

    return D_TESTS_NET_ASSERT(truncated,
                              "truncation",
                              "an end without close_notify is TRUNCATED",
                              _suite);
}

/*
d_tests_tls_transport_failure
  Transport failures.
  Tests the following:
  - a transport whose reads fail makes the handshake fail with TRANSPORT,
    and the session keeps the transport's own error
  - a session that has not failed reports no failure
  - no session at all reads as FAILED, with no failure, no transport
    error, and nothing awaited
*/
bool
d_tests_tls_transport_failure(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_tls_world* const world   = d_tests_tls_world();
    struct dj_tests_tls_broken       broken  = { { NULL },
                                                D_NET_ERROR_TIMED_OUT };
    struct dj_tls_session            session = { .owns_transport = false };
    const struct dj_pack_text        host    = { "localhost", 9u };

    const bool nothing =
        ( (d_tls_session_state(NULL) == D_TLS_STATE_FAILED)  &&
          (d_tls_session_failure(NULL) == D_TLS_OK)          &&
          (d_tls_session_transport_error(NULL) == D_NET_OK)  &&
          (d_tls_session_wants(NULL) == D_TLS_WANT_NOTHING) );

    (void)d_net_connection_init(&broken.base,
                                &BROKEN_OPERATIONS);

    const bool failed =
        ( (world)                                                       &&
          (d_tls_session_init(&session,
                              &world->client,
                              &broken.base,
                              host) == D_TLS_OK)                        &&
          (d_tls_session_failure(&session) == D_TLS_OK)                 &&
          (d_tls_session_handshake(&session) == D_TLS_ERROR_TRANSPORT)  &&
          (d_tls_session_failure(&session) == D_TLS_ERROR_TRANSPORT)    &&
          (d_tls_session_transport_error(&session) ==
           D_NET_ERROR_TIMED_OUT) );

    d_tls_session_destroy(&session);

    return ( (D_TESTS_NET_ASSERT(failed,
                                 "transport failures",
                                 "TRANSPORT, with the transport's own error",
                                 _suite)) &&
             (D_TESTS_NET_ASSERT(nothing,
                                 "transport failures",
                                 "no session has failed in name only",
                                 _suite)) );
}

/**
 * @brief Handshakes a pair whose client names `_host`, expecting the client to
 *        refuse the server with VERIFY and the flag `_flag`.
 *
 * @param[in] _client  the client's context.
 * @param[in] _server  the server's context.
 * @param[in] _host    the name the client checks.
 * @param[in] _flag    the flag expected.
 * @return true when it held; false otherwise.
 */
static
bool
d_tests_tls_refused(
    const struct dj_tls_context* _client,
    const struct dj_tls_context* _server,
    const char*                  _host,
    uint32_t                     _flag
)
{
    struct dj_tests_tls_pair pair = { .pipe.rings[0].size = 0u };
    struct dj_tls_info       info = { .version = D_TLS_VERSION_NONE };
    enum dj_tls_error        cs   = D_TLS_OK;
    enum dj_tls_error        ss   = D_TLS_OK;

    const bool refused =
        ( (d_tests_tls_pair_open(&pair,
                                 _client,
                                 _server,
                                 _host))      &&
          (!d_tests_tls_pair_handshake(&pair,
                                       &cs,
                                       &ss))  &&
          (cs == D_TLS_ERROR_VERIFY)          &&
          (d_tls_session_info(&pair.client,
                              &info))         &&
          ((info.verify & _flag) != 0u) );

    d_tests_tls_pair_close(&pair);

    return refused;
}

/*
d_tests_tls_names
  Host names.
  Tests the following:
  - a server not named for the host the client meant is refused
  - an IP literal is checked against the certificate's addresses, and the
    server's 127.0.0.1 is accepted
  - one trailing dot on a name changes nothing
*/
bool
d_tests_tls_names(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_tls_world* const world  = d_tests_tls_world();
    struct dj_tests_tls_pair         pair   = { .pipe.rings[0].size = 0u };
    bool                             result = true;

    const bool mismatch =
        ( (world)                                                     &&
          (d_tests_tls_refused(&world->client,
                               &world->server,
                               "other.example",
                               D_TLS_VERIFY_FLAG_HOSTNAME_MISMATCH))  &&
          (d_tests_tls_refused(&world->client,
                               &world->server,
                               "127.0.0.2",
                               D_TLS_VERIFY_FLAG_HOSTNAME_MISMATCH)) );
    const bool address = d_tests_tls_ready_pair(&pair,
                                                "127.0.0.1");

    d_tests_tls_pair_close(&pair);

    const bool dotted = d_tests_tls_ready_pair(&pair,
                                               "localhost.");

    d_tests_tls_pair_close(&pair);

    result = D_TESTS_NET_ASSERT(mismatch,
                                "host names",
                                "a server named otherwise is refused",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT( ( (address) &&
                                   (dotted) ),
                                 "host names",
                                 "addresses and trailing dots match",
                                 _suite) && result;

    return result;
}

/*
d_tests_tls_trust
  Trust.
  Tests the following:
  - a certificate from an untrusted CA, and an expired one, are refused
  - verification is off only when asked, and then the untrusted server is
    accepted unauthenticated
*/
bool
d_tests_tls_trust(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_tls_world* const world    = d_tests_tls_world();
    struct dj_tls_config             config   = { .verify_hostname = false };
    struct dj_tls_context            rogue    = { .engine = NULL };
    struct dj_tls_context            expired  = { .engine = NULL };
    struct dj_tls_context            trusting = { .engine = NULL };
    struct dj_tests_tls_pair         pair     = { .pipe.rings[0].size = 0u };
    struct dj_tls_info               info     = { .resumed = false };
    enum dj_tls_error                cs       = D_TLS_OK;
    enum dj_tls_error                ss       = D_TLS_OK;

    d_tests_tls_server_config(&config,
                              (world) ? world->pki.rogue_cert : NULL,
                              (world) ? world->pki.rogue_key : NULL);

    const bool made = ( (world) &&
                        (d_tests_tls_context(&rogue,
                                             &config)) );

    d_tests_tls_server_config(&config,
                              (world) ? world->pki.expired_cert : NULL,
                              (world) ? world->pki.expired_key : NULL);

    const bool refused =
        ( (made)                                              &&
          (d_tests_tls_context(&expired,
                               &config))                      &&
          (d_tests_tls_refused(&world->client,
                               &rogue,
                               "localhost",
                               D_TLS_VERIFY_FLAG_UNTRUSTED))  &&
          (d_tests_tls_refused(&world->client,
                               &expired,
                               "localhost",
                               D_TLS_VERIFY_FLAG_EXPIRED)) );

    d_tests_tls_client_config(&config);
    config.verify          = D_TLS_VERIFY_NONE;
    config.verify_hostname = false;

    const bool unverified =
        ( (made)                                &&
          (d_tests_tls_context(&trusting,
                               &config))        &&
          (d_tests_tls_pair_open(&pair,
                                 &trusting,
                                 &rogue,
                                 "localhost"))  &&
          (d_tests_tls_pair_handshake(&pair,
                                      &cs,
                                      &ss))     &&
          (d_tls_session_info(&pair.client,
                              &info))           &&
          (info.verify == D_TLS_VERIFY_FLAG_NOT_PERFORMED) );

    d_tests_tls_pair_close(&pair);
    d_tls_context_destroy(&trusting);
    d_tls_context_destroy(&expired);
    d_tls_context_destroy(&rogue);

    return ( (D_TESTS_NET_ASSERT(refused,
                                 "trust",
                                 "untrusted and expired servers are refused",
                                 _suite)) &&
             (D_TESTS_NET_ASSERT(unverified,
                                 "trust",
                                 "verification is off only when asked",
                                 _suite)) );
}

/**
 * @brief A context like the world's client or server, offering the ALPN wire
 *        list `_list`.
 *
 * @param[out] _out     receives the context.
 * @param[in]  _server  whether it is a server's.
 * @param[in]  _list    the ALPN wire list.
 * @param[in]  _length  its length.
 * @return true when made; false otherwise.
 */
static
bool
d_tests_tls_alpn_context(
    struct dj_tls_context* _out,
    bool                   _server,
    const char*            _list,
    size_t                 _length
)
{
    struct dj_tests_tls_world* const world  = d_tests_tls_world();
    struct dj_tls_config             config = { .verify_hostname = false };

    // the world's settings for the side
    if (_server)
    {
        d_tests_tls_server_config(&config,
                                  world->pki.server_cert,
                                  world->pki.server_key);
    }
    else
    {
        d_tests_tls_client_config(&config);
    }

    config.alpn.data = (const unsigned char*)_list;
    config.alpn.size = _length;

    return d_tests_tls_context(_out,
                               &config);
}

/*
d_tests_tls_alpn
  ALPN.
  Tests the following:
  - a client offering h2 and http/1.1 and a server choosing from
    http/1.1 alone agree on http/1.1, and both sessions say so
*/
bool
d_tests_tls_alpn(
    struct dj_test_suite* _suite
)
{
    static const char        CLIENT_LIST[] = "\x02h2\x08http/1.1";
    static const char        SERVER_LIST[] = "\x08http/1.1";
    struct dj_tls_context    client        = { .engine = NULL };
    struct dj_tls_context    server        = { .engine = NULL };
    struct dj_tests_tls_pair pair          = { .pipe.rings[0].size = 0u };
    struct dj_tls_info       seen          = { .version = D_TLS_VERSION_NONE };
    struct dj_tls_info       chosen        = { .version = D_TLS_VERSION_NONE };
    enum dj_tls_error        cs            = D_TLS_OK;
    enum dj_tls_error        ss            = D_TLS_OK;

    const bool agreed =
        ( (d_tests_tls_world())                                 &&
          (d_tests_tls_alpn_context(&client,
                                    false,
                                    CLIENT_LIST,
                                    sizeof(CLIENT_LIST) - 1u))  &&
          (d_tests_tls_alpn_context(&server,
                                    true,
                                    SERVER_LIST,
                                    sizeof(SERVER_LIST) - 1u))  &&
          (d_tests_tls_pair_open(&pair,
                                 &client,
                                 &server,
                                 "localhost"))                  &&
          (d_tests_tls_pair_handshake(&pair,
                                      &cs,
                                      &ss))                     &&
          (d_tls_session_info(&pair.client,
                              &seen))                           &&
          (d_tls_session_info(&pair.server,
                              &chosen))                         &&
          (strcmp(seen.alpn,
                  "http/1.1") == 0)                             &&
          (strcmp(chosen.alpn,
                  "http/1.1") == 0) );

    d_tests_tls_pair_close(&pair);
    d_tls_context_destroy(&client);
    d_tls_context_destroy(&server);

    return D_TESTS_NET_ASSERT(agreed,
                              "ALPN",
                              "negotiated, and read on both sides",
                              _suite);
}

/*
d_tests_tls_plaintext_first
  Plaintext first.
  Tests the following:
  - a pipe that has carried plaintext both ways carries a handshake and
    data afterwards, as a STARTTLS upgrade needs
*/
bool
d_tests_tls_plaintext_first(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_tls_world* const world    = d_tests_tls_world();
    struct dj_tests_tls_pair         pair     = { .pipe.rings[0].size = 0u };
    char                             read[16] = { 0 };
    enum dj_tls_error                cs       = D_TLS_OK;
    enum dj_tls_error                ss       = D_TLS_OK;

    const bool opened = ( (world) &&
                          (d_tests_tls_pair_open(&pair,
                                                 &world->client,
                                                 &world->server,
                                                 "localhost")) );

    struct dj_net_connection* const a = d_net_pipe_connection(&pair.pipe,
                                                              D_NET_PIPE_A);
    struct dj_net_connection* const b = d_net_pipe_connection(&pair.pipe,
                                                              D_NET_PIPE_B);

    const bool upgraded =
        ( (opened)                                &&
          (d_net_write_all(a,
                           "STARTTLS\r\n",
                           10u,
                           NULL) == D_NET_OK)     &&
          (d_net_read_exactly(b,
                              read,
                              10u,
                              NULL) == D_NET_OK)  &&
          (d_net_write_all(b,
                           "220 Go\r\n",
                           8u,
                           NULL) == D_NET_OK)     &&
          (d_net_read_exactly(a,
                              read,
                              8u,
                              NULL) == D_NET_OK)  &&
          (memcmp(read,
                  "220 Go\r\n",
                  8u) == 0)                       &&
          (d_tests_tls_pair_handshake(&pair,
                                      &cs,
                                      &ss))       &&
          (d_tests_tls_pair_move(&pair.client,
                                 &pair.server,
                                 1000u)) );

    d_tests_tls_pair_close(&pair);

    return D_TESTS_NET_ASSERT(upgraded,
                              "upgrades",
                              "plaintext, then TLS, on one connection",
                              _suite);
}

/*
d_tests_tls_not_tls
  Not TLS.
  Tests the following:
  - a server whose peer speaks plaintext where the handshake should begin
    fails with NOT_TLS, its engine never having seen the bytes
*/
bool
d_tests_tls_not_tls(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_tls_world* const world = d_tests_tls_world();
    struct dj_tests_tls_pair         pair  = { .pipe.rings[0].size = 0u };

    const bool opened = ( (world) &&
                          (d_tests_tls_pair_open(&pair,
                                                 &world->client,
                                                 &world->server,
                                                 "localhost")) );
    const bool sniffed =
        ( (opened)                                                        &&
          (d_net_write_all(d_net_pipe_connection(&pair.pipe,
                                                 D_NET_PIPE_A),
                           "EHLO client.example\r\n",
                           21u,
                           NULL) == D_NET_OK)                             &&
          (d_tls_session_handshake(&pair.server) == D_TLS_ERROR_NOT_TLS)  &&
          (d_tls_session_failure(&pair.server) == D_TLS_ERROR_NOT_TLS) );

    d_tests_tls_pair_close(&pair);

    return D_TESTS_NET_ASSERT(sniffed,
                              "sniffing",
                              "plaintext where TLS belongs is NOT_TLS",
                              _suite);
}
