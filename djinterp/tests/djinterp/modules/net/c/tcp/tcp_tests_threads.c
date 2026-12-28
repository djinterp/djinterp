/*******************************************************************************
* djinterp [net]                                             tcp_tests_threads.c
*
* Tests of the TCP transport that need a second party.
*   A POSIX thread plays the peer: blocked in accept while the listener
* closes, or writing and reading amounts well beyond a socket buffer while
* the test thread does the other half. net.h's algorithms run over the
* sockets unchanged - exact and bulk transfers, framing, and pumping.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/net/c/tcp/tcp_tests_threads.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.28
*                                                            revised: 2026.12.27
*******************************************************************************/
#include "./tcp_tests.h"  // the suite
// djinterp
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest
// std
#include <string.h>  // memcmp, memset
// djinterp
#include "../../../../../../inc/djinterp/c/sync/dmutex.h"  // threads


// dj_tests_tcp_peer
//   struct: one thread's share of a transfer: the connection it works, the
// bytes it writes or fills, and how it ended.
struct dj_tests_tcp_peer
{
    struct dj_tcp_connection* connection;
    unsigned char*            bytes;
    size_t                    size;
    size_t                    done;
    enum dj_net_error         outcome;
};

// dj_tests_tcp_waiter
//   struct: a thread blocked in accept, and what accept returned.
struct dj_tests_tcp_waiter
{
    struct dj_tcp_listener*  listener;
    struct dj_tcp_connection connection;
    enum dj_net_error        outcome;
};

// BULK_SIZE, PUMP_SIZE
//   constant: transfers far beyond any loopback socket buffer.
static const size_t BULK_SIZE = 1024u * 1024u;
static const size_t PUMP_SIZE = 256u * 1024u;

// dj_internal_frame_sizes
//   constant: the frames the framing test sends, the empty one included.
static const size_t dj_internal_frame_sizes[] = { 0u, 1u, 1000u, 70000u };

// the transfers' bytes: what is sent, and what arrives
static unsigned char dj_internal_sent[1024u * 1024u];
static unsigned char dj_internal_received[1024u * 1024u];

/**
 * @brief Fills a buffer with bytes that differ at every short period, so a
 *        misplaced or dropped byte cannot compare equal.
 *
 * @param[out] _bytes  receives the pattern.
 * @param[in]  _size   how many bytes.
 */
static
void
d_tests_tcp_pattern(
    unsigned char* _bytes,
    size_t         _size
)
{
    // each byte from its index
    for (size_t i = 0u; i < _size; ++i)
    {
        _bytes[i] = (unsigned char)((i * 31u + 7u) & 0xFFu);
    }

    return;
}

/**
 * @brief Writes the peer's bytes whole, then shuts down its writing side, which
 *        the reader sees as the end of the stream.
 *
 * @param[in,out] _argument  the peer, as the thread was given it.
 * @return D_THREAD_SUCCESS, always.
 */
static
dj_thread_result_t
d_tests_tcp_writer(
    void* _argument
)
{
    struct dj_tests_tcp_peer* peer = (struct dj_tests_tcp_peer*)_argument;

    peer->outcome = d_net_write_all(&peer->connection->base,
                                    peer->bytes,
                                    peer->size,
                                    &peer->done);
    (void)d_tcp_connection_shutdown(peer->connection,
                                    D_NET_SHUTDOWN_WRITE);

    return D_THREAD_SUCCESS;
}

/**
 * @brief Reads exactly the peer's size into its bytes.
 *
 * @param[in,out] _argument  the peer, as the thread was given it.
 * @return D_THREAD_SUCCESS, always.
 */
static
dj_thread_result_t
d_tests_tcp_reader(
    void* _argument
)
{
    struct dj_tests_tcp_peer* peer = (struct dj_tests_tcp_peer*)_argument;

    peer->outcome = d_net_read_exactly(&peer->connection->base,
                                       peer->bytes,
                                       peer->size,
                                       &peer->done);

    return D_THREAD_SUCCESS;
}

/**
 * @brief Writes one frame of each size in dj_internal_frame_sizes, then closes.
 *
 * @param[in,out] _argument  the peer, as the thread was given it.
 * @return D_THREAD_SUCCESS, always.
 */
static
dj_thread_result_t
d_tests_tcp_framer(
    void* _argument
)
{
    struct dj_tests_tcp_peer* peer = (struct dj_tests_tcp_peer*)_argument;
    const size_t count = sizeof(dj_internal_frame_sizes) /
                         sizeof(dj_internal_frame_sizes[0]);

    peer->outcome = D_NET_OK;

    // each frame in turn, stopping at a failure
    for (size_t i = 0u;
         ( (i < count)                 &&
           (peer->outcome == D_NET_OK) );
         ++i)
    {
        peer->outcome = d_net_write_frame(&peer->connection->base,
                                          peer->bytes,
                                          dj_internal_frame_sizes[i],
                                          peer->size);
    }

    d_tcp_connection_close(peer->connection);

    return D_THREAD_SUCCESS;
}

/**
 * @brief Blocks in accept until a connection comes or the listener closes.
 *
 * @param[in,out] _argument  the listener, as the thread was given it.
 * @return D_THREAD_SUCCESS, always.
 */
static
dj_thread_result_t
d_tests_tcp_waiting(
    void* _argument
)
{
    struct dj_tests_tcp_waiter* waiter = (struct dj_tests_tcp_waiter*)_argument;

    waiter->outcome = d_tcp_accept(waiter->listener,
                                   &waiter->connection);

    return D_THREAD_SUCCESS;
}

/*
d_tests_tcp_accept_wake
  Accept wake.
  Tests the following:
  - an accept blocked in one thread returns D_NET_ERROR_CLOSED when another
    thread closes the listener: the wake pipe's purpose
  - accepting on the closed listener then reports closed at once
*/
bool
d_tests_tcp_accept_wake(
    struct dj_test_suite* _suite
)
{
    const char* const          TEST     = "a close wakes a blocked accept";
    struct dj_tcp_listener     listener = { .socket = D_TCP_SOCKET_INVALID };
    struct dj_net_endpoint     where    = { .port = 0u };
    struct dj_tests_tcp_waiter waiter   = { .listener = &listener };
    dj_thread_t                thread   = {0};
    bool                       result   = true;

    d_tcp_listener_init(&listener);
    waiter.outcome = D_NET_ERROR_UNKNOWN;

    const bool started = ( (d_tests_tcp_endpoint(&where,
                                                 "127.0.0.1",
                                                 0u))        &&
                           (d_tcp_listen(&listener,
                                         &where,
                                         NULL) == D_NET_OK)  &&
                           (d_thread_create(&thread,
                                            d_tests_tcp_waiting,
                                            &waiter) == 0) );

    // the waiter has time to block before the close
    if (started)
    {
        d_tests_tcp_pause_ms(100L);
        d_tcp_listener_close(&listener);
        (void)d_thread_join(thread,
                            NULL);
    }

    result = D_TESTS_NET_ASSERT( (started)                               &&
                                 (waiter.outcome == D_NET_ERROR_CLOSED)  &&
                                 (!d_tcp_connection_is_open(
                                       &waiter.connection)),
                                 TEST,
                                 "the blocked accept returns closed",
                                 _suite) && result;
    result = D_TESTS_NET_ASSERT(d_tcp_accept(&listener,
                                             &waiter.connection) ==
                                D_NET_ERROR_CLOSED,
                                TEST,
                                "a closed listener then refuses at once",
                                _suite) && result;

    return result;
}

/*
d_tests_tcp_accept_race
  Closing with an accept just begun.
  Tests the following:
  - an accept that is anywhere between its first look at the listener and its
    wait returns D_NET_ERROR_CLOSED when the listener is closed
  - it is off the listener's descriptors before they close: another listener,
    opened at once and so given the same numbers, is not the one it waits on
*/
bool
d_tests_tcp_accept_race(
    struct dj_test_suite* _suite
)
{
    enum { ROUNDS = 200 };

    const char* const      TEST   = "a close with an accept just begun";
    struct dj_net_endpoint where  = { .port = 0u };
    int                    closed = 0;
    bool                   result = true;

    bool started = d_tests_tcp_endpoint(&where,
                                        "127.0.0.1",
                                        0u);

    for (int round = 0; ( (round < ROUNDS) && (started) ); ++round)
    {
        struct dj_tcp_listener     listener =
            { .socket = D_TCP_SOCKET_INVALID };
        struct dj_tcp_listener     other    =
            { .socket = D_TCP_SOCKET_INVALID };
        struct dj_tests_tcp_waiter waiter   = { .listener = &listener };
        dj_thread_t                thread   = {0};

        d_tcp_listener_init(&listener);
        d_tcp_listener_init(&other);
        waiter.outcome = D_NET_ERROR_UNKNOWN;
        started        = ( (d_tcp_listen(&listener,
                                         &where,
                                         NULL) == D_NET_OK)  &&
                           (d_thread_create(&thread,
                                            d_tests_tcp_waiting,
                                            &waiter) == 0) );

        // no time for the waiter to block, or some, as it falls
        if (started)
        {
            d_tcp_listener_close(&listener);
            started = (d_tcp_listen(&other,
                                    &where,
                                    NULL) == D_NET_OK);
            (void)d_thread_join(thread,
                                NULL);
            closed += (waiter.outcome == D_NET_ERROR_CLOSED) ? 1 : 0;
            d_tcp_listener_close(&other);
        }
    }

    result = D_TESTS_NET_ASSERT( (started)          &&
                                 (closed == ROUNDS),
                                 TEST,
                                 "every accept returns closed",
                                 _suite) && result;

    return result;
}

/*
d_tests_tcp_bulk
  Bulk transfers.
  Tests the following:
  - d_net_write_all and d_net_read_exactly move 1 MiB across a socket, the
    writer on its own thread, byte for byte
  - one byte more reads as the stream ending too soon
*/
bool
d_tests_tcp_bulk(
    struct dj_test_suite* _suite
)
{
    const char* const        TEST   = "bulk transfers";
    struct dj_tests_tcp_pair pair   = { .client = { .socket = -1 } };
    struct dj_tests_tcp_peer writer = { .bytes = dj_internal_sent };
    size_t                   read   = 0u;
    size_t                   extra  = 0u;
    dj_thread_t              thread = {0};
    bool                     result = true;

    d_tests_tcp_pattern(dj_internal_sent,
                        BULK_SIZE);
    memset(dj_internal_received,
           0,
           BULK_SIZE);
    writer.connection = &pair.client;
    writer.size       = BULK_SIZE;

    const bool started = ( (d_tests_tcp_pair_open(&pair,
                                                  NULL)) &&
                           (d_thread_create(&thread,
                                            d_tests_tcp_writer,
                                            &writer) == 0) );
    const bool arrived = ( (started) &&
                           (d_net_read_exactly(&pair.server.base,
                                               dj_internal_received,
                                               BULK_SIZE,
                                               &read) == D_NET_OK) );
    const bool ended   = ( (started)             &&
                           (d_net_read_exactly(&pair.server.base,
                                               dj_internal_received,
                                               1u,
                                               &extra) ==
                            D_NET_ERROR_CLOSED)  &&
                           (extra == 0u) );

    // the writer finishes once its bytes are read
    if (started)
    {
        (void)d_thread_join(thread,
                            NULL);
    }

    d_tests_tcp_pair_close(&pair);
    result = D_TESTS_NET_ASSERT( (arrived)                     &&
                                 (read == BULK_SIZE)           &&
                                 (writer.outcome == D_NET_OK)  &&
                                 (memcmp(dj_internal_sent,
                                         dj_internal_received,
                                         BULK_SIZE) == 0),
                                 TEST,
                                 "1 MiB arrives intact",
                                 _suite) && result;
    result = D_TESTS_NET_ASSERT(ended,
                                TEST,
                                "a byte past the end: ended too soon",
                                _suite) && result;

    return result;
}

/**
 * @brief Reads one frame per dj_internal_frame_sizes entry, checking each
 *        length and prefix of the pattern; then the closed stream reports
 *        D_NET_ERROR_CLOSED.
 *
 * @param[in,out] _connection  the connection.
 * @return true when every check held; false otherwise.
 */
static
bool
d_tests_tcp_read_frames(
    struct dj_tcp_connection* _connection
)
{
    const size_t count  = sizeof(dj_internal_frame_sizes) /
                          sizeof(dj_internal_frame_sizes[0]);
    size_t       length = 0u;
    bool         good   = true;

    // each frame, as the framer sent it
    for (size_t i = 0u;
         ( (i < count) &&
           (good) );
         ++i)
    {
        good = ( (d_net_read_frame(&_connection->base,
                                   dj_internal_received,
                                   BULK_SIZE,
                                   &length) == D_NET_OK)  &&
                 (length == dj_internal_frame_sizes[i])   &&
                 (memcmp(dj_internal_received,
                         dj_internal_sent,
                         length) == 0) );
    }

    return ( (good) &&
             (d_net_read_frame(&_connection->base,
                               dj_internal_received,
                               BULK_SIZE,
                               &length) == D_NET_ERROR_CLOSED) );
}

/*
d_tests_tcp_frames
  Frames.
  Tests the following:
  - frames of 0, 1, 1000, and 70000 bytes cross a socket intact, the
    framer on its own thread
  - after the framer closes, the next frame reports D_NET_ERROR_CLOSED
*/
bool
d_tests_tcp_frames(
    struct dj_test_suite* _suite
)
{
    const char* const        TEST   = "frames over TCP";
    struct dj_tests_tcp_pair pair   = { .client = { .socket = -1 } };
    struct dj_tests_tcp_peer framer = { .bytes = dj_internal_sent };
    dj_thread_t              thread = {0};
    bool                     result = true;

    d_tests_tcp_pattern(dj_internal_sent,
                        BULK_SIZE);
    framer.connection = &pair.client;
    framer.size       = BULK_SIZE;

    const bool started = ( (d_tests_tcp_pair_open(&pair,
                                                  NULL)) &&
                           (d_thread_create(&thread,
                                            d_tests_tcp_framer,
                                            &framer) == 0) );
    const bool framed  = ( (started) &&
                           (d_tests_tcp_read_frames(&pair.server)) );

    // the framer has closed its end by the time the reads finish
    if (started)
    {
        (void)d_thread_join(thread,
                            NULL);
    }

    d_tests_tcp_pair_close(&pair);
    result = D_TESTS_NET_ASSERT( (framed) &&
                                 (framer.outcome == D_NET_OK),
                                 TEST,
                                 "each frame arrives; then the stream ends",
                                 _suite) && result;

    return result;
}

/*
d_tests_tcp_pump
  Pumping.
  Tests the following:
  - d_net_pump relays 256 KiB from one TCP connection into another until
    the source ends, with a writer and a reader on threads of their own
  - the relay counts every byte, and the far end receives them in order
*/
bool
d_tests_tcp_pump(
    struct dj_test_suite* _suite
)
{
    const char* const        TEST       = "pumping between sockets";
    struct dj_tests_tcp_pair in         = { .client = { .socket = -1 } };
    struct dj_tests_tcp_pair out        = { .client = { .socket = -1 } };
    struct dj_tests_tcp_peer writer     = { .bytes = dj_internal_sent };
    struct dj_tests_tcp_peer reader     = { .bytes = dj_internal_received };
    size_t                   total      = 0u;
    dj_thread_t              threads[2] = {0};
    bool                     result     = true;

    d_tests_tcp_pattern(dj_internal_sent,
                        PUMP_SIZE);
    memset(dj_internal_received,
           0,
           PUMP_SIZE);
    writer.connection = &in.client;
    writer.size       = PUMP_SIZE;
    reader.connection = &out.server;
    reader.size       = PUMP_SIZE;

    const bool started = ( (d_tests_tcp_pair_open(&in,
                                                  NULL))    &&
                           (d_tests_tcp_pair_open(&out,
                                                  NULL))    &&
                           (d_thread_create(&threads[0],
                                            d_tests_tcp_writer,
                                            &writer) == 0)  &&
                           (d_thread_create(&threads[1],
                                            d_tests_tcp_reader,
                                            &reader) == 0) );
    const bool pumped  = ( (started) &&
                           (d_net_pump(&in.server.base,
                                       &out.client.base,
                                       &total) == D_NET_OK) );

    // both threads end once the relay has carried everything
    if (started)
    {
        (void)d_thread_join(threads[0],
                            NULL);
        (void)d_thread_join(threads[1],
                            NULL);
    }

    d_tests_tcp_pair_close(&in);
    d_tests_tcp_pair_close(&out);
    result = D_TESTS_NET_ASSERT( (pumped)                      &&
                                 (total == PUMP_SIZE)          &&
                                 (reader.outcome == D_NET_OK)  &&
                                 (memcmp(dj_internal_sent,
                                         dj_internal_received,
                                         PUMP_SIZE) == 0),
                                 TEST,
                                 "256 KiB relayed, counted, and in order",
                                 _suite) && result;

    return result;
}
