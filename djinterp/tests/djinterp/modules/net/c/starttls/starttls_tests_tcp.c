/*******************************************************************************
* djinterp [net]                                            starttls_tests_tcp.c
*
* Tests of a session over TCP: one end of an AF_UNIX stream pair
* is adopted by tcp.c and handed to the session, and the test plays the peer
* on the other end with plain reads and writes. What tcp.c reports - a
* deadline, a peer that has gone - reaches the session through
* d_starttls_error_from_net, with its own error kept as the cause.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/net/c/starttls/starttls_tests_tcp.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.13
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./starttls_tests.h"  // the suite
// djinterp
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest
// std
#include <signal.h>  // sigaction, sigemptyset, SIGPIPE, sig_atomic_t
#include <string.h>  // memcmp, strlen
// posix
#include <unistd.h>  // close, read, write


// dj_internal_sigpipes
//   variable: SIGPIPEs delivered while d_tests_starttls_tcp_vanished
// listened for them.
static volatile sig_atomic_t dj_internal_sigpipes = 0;

/**
 * @brief Counts a SIGPIPE, which tcp.c exists to prevent.
 *
 * @param[in] _signal  the signal.
 */
static
void
d_tests_starttls_on_sigpipe(
    int _signal
)
{
    (void)_signal;
    dj_internal_sigpipes = dj_internal_sigpipes + 1;

    return;
}

/**
 * @brief Writes `_text` to `_socket` with one write, as the peer.
 *
 * @param[in] _socket  the socket.
 * @param[in] _text    the text.
 * @return true when written whole; false otherwise.
 */
static
bool
d_tests_starttls_write_text(
    int         _socket,
    const char* _text
)
{
    const size_t length = strlen(_text);

    return (write(_socket,
                  _text,
                  length) == (ssize_t)length);
}

/**
 * @brief Whether the next bytes on `_socket` are `_expected`, read as the peer.
 *
 * @param[in] _socket    the socket.
 * @param[in] _expected  the bytes expected.
 * @return true if so; false otherwise.
 */
static
bool
d_tests_starttls_read_text(
    int         _socket,
    const char* _expected
)
{
    const size_t length      = strlen(_expected);
    char         buffer[128] = { 0 };
    size_t       got         = 0;

    // more expected than the read can hold
    if (length > sizeof(buffer))
    {
        return false;
    }

    // until as many bytes as expected have arrived
    while (got < length)
    {
        const ssize_t count = read(_socket,
                                   buffer + got,
                                   length - got);

        // the end, or a failure, before the bytes came
        if (count <= 0)
        {
            return false;
        }

        got += (size_t)count;
    }

    return (memcmp(buffer,
                   _expected,
                   length) == 0);
}

/**
 * @brief A plaintext client session over `_connection`, owning it or not.
 *
 * @param[out]    _session     the session.
 * @param[in,out] _connection  the connection.
 * @param[in]     _owns        whether it owns the connection.
 * @return true when made; false otherwise.
 */
static
bool
d_tests_starttls_tcp_session(
    struct dj_starttls_session* _session,
    struct dj_tcp_connection*   _connection,
    bool                        _owns
)
{
    struct dj_starttls_options options =
        d_tests_starttls_options(D_STARTTLS_ROLE_CLIENT,
                                 D_STARTTLS_POLICY_DISABLED,
                                 NULL);

    options.owns_connection = _owns;

    return (d_starttls_init(_session,
                            &options,
                            &_connection->base) == D_STARTTLS_OK);
}

/**
 * @brief Whether five bytes the peer writes on `_peer` are counted as waiting
 *        by the session's connection, without being taken, and then received.
 *
 * @param[in,out] _session  the session.
 * @param[in]     _peer     the peer's socket.
 * @return true if so; false otherwise.
 */
static
bool
d_tests_starttls_counts(
    struct dj_starttls_session* _session,
    int                         _peer
)
{
    size_t waiting  = 0;
    char   bytes[5] = { 0 };

    return ( (d_tests_starttls_write_text(_peer,
                                          "12345"))                   &&
             (d_net_connection_available(_session->connection,
                                         &waiting))                   &&
             (waiting == 5)                                           &&
             (d_starttls_recv_exact(_session,
                                    bytes,
                                    sizeof(bytes)) == D_STARTTLS_OK)  &&
             (memcmp(bytes,
                     "12345",
                     sizeof(bytes)) == 0) );
}

/**
 * @brief A socket pair whose first end a TCP connection adopts; false, with
 *        nothing left open, if either step failed.
 *
 * @param[out] _connection  the connection, over the first end.
 * @param[out] _sockets     receive the two sockets.
 * @return true when made; false, nothing left open, otherwise.
 */
static
bool
d_tests_starttls_tcp_pair(
    struct dj_tcp_connection* _connection,
    int                       _sockets[2]
)
{
    // no pair, no connection to adopt one end
    if (!d_tests_starttls_socket_pair(_sockets))
    {
        return false;
    }

    // the connection owns the first end even when adopting fails
    if (!d_tests_starttls_adopt(_connection,
                                _sockets[0]))
    {
        d_tcp_connection_close(_connection);
        (void)close(_sockets[1]);

        return false;
    }

    return true;
}

/*
d_tests_starttls_tcp_exchange
  TCP exchange.
  Tests the following:
  - lines travel both ways over the connection
  - the connection counts bytes waiting without taking them
  - the peer's end of the stream is an orderly close
  - closing the session closes an owned connection, and its socket
*/
bool
d_tests_starttls_tcp_exchange(
    struct dj_test_suite* _suite
)
{
    const char* const          TEST       = "TCP exchange";
    struct dj_starttls_session session    =
        { .state = D_STARTTLS_STATE_CLOSED };
    struct dj_tcp_connection   connection = { .socket = D_TCP_SOCKET_INVALID };
    int                        sockets[2] = { -1, -1 };
    const char*                line       = NULL;
    size_t                     length     = 0;
    bool                       result     = true;

    if (!D_TESTS_NET_ASSERT(d_tests_starttls_tcp_pair(&connection,
                                                      sockets),
                            TEST,
                            "a TCP connection over a socket pair",
                            _suite))
    {
        return false;
    }

    const bool talked  =
        ( (d_tests_starttls_tcp_session(&session,
                                        &connection,
                                        true))             &&
          (d_tests_starttls_write_text(sockets[1],
                                       "220 ready\r\n"))   &&
          (d_tests_starttls_line_is(&session,
                                    "220 ready"))          &&
          (d_starttls_send_line(&session,
                                "QUIT") == D_STARTTLS_OK)  &&
          (d_tests_starttls_read_text(sockets[1],
                                      "QUIT\r\n")) );
    const bool counted = ( (talked) &&
                           (d_tests_starttls_counts(&session,
                                                    sockets[1])) );

    (void)close(sockets[1]);

    const bool ended   =
        ( (counted)                                                   &&
          (d_starttls_recv_line(&session,
                                &line,
                                &length) == D_STARTTLS_ERROR_CLOSED)  &&
          (d_starttls_get_state(&session) ==
           D_STARTTLS_STATE_PLAINTEXT)                                &&
          (d_starttls_close(&session) == D_STARTTLS_OK)               &&
          (!d_tcp_connection_is_open(&connection))                    &&
          (d_tests_starttls_is_closed(sockets[0])) );

    d_starttls_destroy(&session);
    d_tcp_connection_close(&connection);
    result = D_TESTS_NET_ASSERT(talked,
                                TEST,
                                "lines both ways",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT(counted,
                                TEST,
                                "waiting bytes are counted, not taken",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT(ended,
                                TEST,
                                "the peer's end; close closes the socket",
                                _suite) && result;

    return result;
}

/*
d_tests_starttls_tcp_ownership
  TCP ownership.
  Tests the following:
  - a borrowed connection outlives the session, its socket open
  - an owned one is destroyed by destroy when close was never called, its
    socket closed
*/
bool
d_tests_starttls_tcp_ownership(
    struct dj_test_suite* _suite
)
{
    const char* const          TEST       = "TCP ownership";
    struct dj_starttls_session session    =
        { .state = D_STARTTLS_STATE_CLOSED };
    struct dj_tcp_connection   connection = { .socket = D_TCP_SOCKET_INVALID };
    int                        sockets[2] = { -1, -1 };
    bool                       result     = true;

    if (!D_TESTS_NET_ASSERT(d_tests_starttls_tcp_pair(&connection,
                                                      sockets),
                            TEST,
                            "a TCP connection over a socket pair",
                            _suite))
    {
        return false;
    }

    const bool lent = d_tests_starttls_tcp_session(&session,
                                                   &connection,
                                                   false);

    d_starttls_destroy(&session);

    const bool kept  = ( (lent)                                   &&
                         (d_tcp_connection_is_open(&connection))  &&
                         (!d_tests_starttls_is_closed(sockets[0])) );
    const bool owned = d_tests_starttls_tcp_session(&session,
                                                    &connection,
                                                    true);

    d_starttls_destroy(&session);

    const bool gone = ( (owned)                                   &&
                        (!d_tcp_connection_is_open(&connection))  &&
                        (d_tests_starttls_is_closed(sockets[0])) );

    d_tcp_connection_close(&connection);
    (void)close(sockets[1]);
    result = D_TESTS_NET_ASSERT(kept,
                                TEST,
                                "a borrowed connection outlives the session",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT(gone,
                                TEST,
                                "destroy closes an owned connection",
                                _suite) && result;

    return result;
}

/*
d_tests_starttls_tcp_deadline
  TCP deadline.
  Tests the following:
  - the connection's deadline ends a receive that waits too long with a
    fatal D_STARTTLS_ERROR_TIMED_OUT, the connection's TIMED_OUT kept as
    its cause
*/
bool
d_tests_starttls_tcp_deadline(
    struct dj_test_suite* _suite
)
{
    const char* const          TEST       = "TCP deadline";
    struct dj_starttls_session session    =
        { .state = D_STARTTLS_STATE_CLOSED };
    struct dj_tcp_connection   connection = { .socket = D_TCP_SOCKET_INVALID };
    int                        sockets[2] = { -1, -1 };
    const char*                line       = NULL;
    size_t                     length     = 0;
    bool                       result     = true;

    if (!D_TESTS_NET_ASSERT(d_tests_starttls_tcp_pair(&connection,
                                                      sockets),
                            TEST,
                            "a TCP connection over a socket pair",
                            _suite))
    {
        return false;
    }

    const bool expired =
        ( (d_tcp_connection_set_timeout(&connection,
                                        50L) == D_NET_OK)            &&
          (d_tests_starttls_tcp_session(&session,
                                        &connection,
                                        true))                       &&
          (d_starttls_recv_line(&session,
                                &line,
                                &length) ==
           D_STARTTLS_ERROR_TIMED_OUT)                               &&
          (d_starttls_net_error(&session) == D_NET_ERROR_TIMED_OUT)  &&
          (d_starttls_get_state(&session) ==
           D_STARTTLS_STATE_FAILED) );

    d_starttls_destroy(&session);
    d_tcp_connection_close(&connection);
    (void)close(sockets[1]);
    result = D_TESTS_NET_ASSERT(expired,
                                TEST,
                                "an expired deadline is a fatal timeout",
                                _suite) && result;

    return result;
}

/*
d_tests_starttls_tcp_vanished
  TCP peer vanished.
  Tests the following:
  - a send to a peer that has gone is fatal: the connection was lost, so
    D_STARTTLS_ERROR_CLOSED, with the reset kept as the cause
  - and raises no SIGPIPE
*/
bool
d_tests_starttls_tcp_vanished(
    struct dj_test_suite* _suite
)
{
    const char* const          TEST       = "TCP vanished";
    struct dj_starttls_session session    =
        { .state = D_STARTTLS_STATE_CLOSED };
    struct dj_tcp_connection   connection = { .socket = D_TCP_SOCKET_INVALID };
    struct sigaction           catcher    = { .sa_flags = 0 };
    struct sigaction           previous   = { .sa_flags = 0 };
    int                        sockets[2] = { -1, -1 };
    bool                       result     = true;

    if (!D_TESTS_NET_ASSERT(d_tests_starttls_tcp_pair(&connection,
                                                      sockets),
                            TEST,
                            "a TCP connection over a socket pair",
                            _suite))
    {
        return false;
    }

    catcher.sa_handler = d_tests_starttls_on_sigpipe;
    (void)sigemptyset(&catcher.sa_mask);
    dj_internal_sigpipes = 0;

    const bool listening = (sigaction(SIGPIPE,
                                      &catcher,
                                      &previous) == 0);

    (void)close(sockets[1]);

    const bool failed =
        ( (listening)                                                &&
          (d_tests_starttls_tcp_session(&session,
                                        &connection,
                                        true))                       &&
          (d_starttls_send_line(&session,
                                "NOOP") == D_STARTTLS_ERROR_CLOSED)  &&
          (d_starttls_net_error(&session) ==
           D_NET_ERROR_CONNECTION_RESET)                             &&
          (d_starttls_get_state(&session) == D_STARTTLS_STATE_FAILED) );

    d_starttls_destroy(&session);
    d_tcp_connection_close(&connection);

    // SIGPIPE's handler back as it was
    if (listening)
    {
        (void)sigaction(SIGPIPE,
                        &previous,
                        NULL);
    }

    result = D_TESTS_NET_ASSERT(failed,
                                TEST,
                                "a vanished peer is a fatal lost connection",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT(dj_internal_sigpipes == 0,
                                TEST,
                                "and raises no SIGPIPE",
                                _suite) && result;

    return result;
}
