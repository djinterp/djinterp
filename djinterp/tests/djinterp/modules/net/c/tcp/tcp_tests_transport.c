/*******************************************************************************
* djinterp [net]                                           tcp_tests_transport.c
*
* Tests of TCP connections and listeners, one thread each.
*   Everything here fits in one thread: a connect completes into the
* listener's backlog before accept is called, and the texts exchanged are far
* smaller than a socket buffer.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/net/c/tcp/tcp_tests_transport.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.28
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./tcp_tests.h"  // the suite
// djinterp
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest
// std
#include <stdio.h>   // fopen, fclose
#include <string.h>  // memset, strcmp, strlen


/**
 * @brief Whether the three inits overwrite records holding other values
 *        throughout: options come out as the defaults, and a connection and a
 *        listener closed, with nothing recorded.
 *
 * @return true if so; false otherwise.
 */
static
bool
d_tests_tcp_init_forgets(void)
{
    struct dj_tcp_options    options    = { .connect_timeout_ms = 5,
                                           .io_timeout_ms      = 7,
                                           .listen_backlog     = 3,
                                           .no_delay           = true,
                                           .reuse_address      = false,
                                           .reuse_port         = true };
    struct dj_tcp_connection connection = { .socket     = 987654,
                                           .protocol   = D_NET_PROTOCOL_UDP,
                                           .timeout_ms = 9 };
    struct dj_tcp_listener   listener   = { .socket        = 987654,
                                           .wake_read     = 987655,
                                           .wake_write    = 987656,
                                           .protocol      =
                                               D_NET_PROTOCOL_UNIX,
                                           .io_timeout_ms = 9,
                                           .no_delay      = true,
                                           .owns_path     = true };
    struct dj_net_endpoint   endpoint   = { .port = 0u };

    // somewhere recorded at every end
    (void)d_tests_tcp_endpoint(&connection.remote,
                               "192.0.2.1",
                               80u);
    (void)d_tests_tcp_endpoint(&connection.local,
                               "192.0.2.2",
                               81u);
    (void)d_tests_tcp_endpoint(&listener.local,
                               "192.0.2.3",
                               82u);

    d_tcp_options_init(&options);
    d_tcp_connection_init(&connection);
    d_tcp_listener_init(&listener);

    return ( (options.connect_timeout_ms == 0)               &&
             (options.io_timeout_ms == 0)                    &&
             (options.listen_backlog == 128)                 &&
             (!options.no_delay)                             &&
             (options.reuse_address)                         &&
             (!options.reuse_port)                           &&
             (connection.socket == D_TCP_SOCKET_INVALID)     &&
             (connection.protocol == D_NET_PROTOCOL_TCP)     &&
             (connection.timeout_ms == 0)                    &&
             (!d_tcp_connection_remote_endpoint(&connection,
                                                &endpoint))  &&
             (!d_tcp_connection_local_endpoint(&connection,
                                               &endpoint))   &&
             (listener.socket == D_TCP_SOCKET_INVALID)       &&
             (listener.wake_read == D_TCP_SOCKET_INVALID)    &&
             (listener.wake_write == D_TCP_SOCKET_INVALID)   &&
             (listener.protocol == D_NET_PROTOCOL_TCP)       &&
             (listener.io_timeout_ms == 0)                   &&
             (!listener.no_delay)                            &&
             (!listener.owns_path)                           &&
             (!d_tcp_listener_local_endpoint(&listener,
                                             &endpoint)) );
}

/*
d_tests_tcp_options
  Options.
  Tests the following:
  - d_tcp_options_init gives tcp.hpp's defaults, the backlog from cfg_tcp.h
  - a NULL argument is ignored
  - each init overwrites whatever its record held
  - the BSD backend is built and available
*/
bool
d_tests_tcp_options(
    struct dj_test_suite* _suite
)
{
    const char* const     TEST    = "d_tcp_options_init";
    struct dj_tcp_options options = { .connect_timeout_ms = 5 };
    bool                  result  = true;

    d_tcp_options_init(&options);
    d_tcp_options_init(NULL);

    const bool defaults = ( (options.connect_timeout_ms == 0)  &&
                            (options.io_timeout_ms == 0)       &&
                            (options.listen_backlog == 128)    &&
                            (!options.no_delay)                &&
                            (options.reuse_address)            &&
                            (!options.reuse_port) );

    result = D_TESTS_NET_ASSERT(defaults,
                                TEST,
                                "tcp.hpp's defaults; NULL is ignored",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT(d_tests_tcp_init_forgets(),
                                TEST,
                                "inits overwrite whatever a record held",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT(d_tcp_available(),
                                TEST,
                                "the BSD backend is available",
                                _suite) && result;

    return result;
}

/*
d_tests_tcp_closed
  Closed connections.
  Tests the following:
  - a fresh connection is closed: no socket, no endpoints; reads, writes,
    and shutdowns report D_NET_ERROR_CLOSED; release yields nothing
  - a fresh listener is closed, and accepting on it reports closed
  - closing either twice is harmless
*/
bool
d_tests_tcp_closed(
    struct dj_test_suite* _suite
)
{
    const char* const        TEST       = "closed connections";
    struct dj_tcp_connection connection = { .socket = D_TCP_SOCKET_INVALID };
    struct dj_tcp_listener   listener   = { .socket = D_TCP_SOCKET_INVALID };
    struct dj_net_endpoint   endpoint   = { .port = 0u };
    char                     byte       = 'x';
    bool                     result     = true;

    d_tcp_connection_init(&connection);
    d_tcp_listener_init(&listener);

    const struct dj_net_io_result got = d_tcp_connection_read(&connection,
                                                              &byte,
                                                              1u);
    const struct dj_net_io_result put = d_tcp_connection_write(&connection,
                                                               &byte,
                                                               1u);

    const bool closed = ( (!d_tcp_connection_is_open(&connection))        &&
                          (d_tcp_connection_native(&connection) ==
                           D_TCP_SOCKET_INVALID)                          &&
                          (got.count == 0u)                               &&
                          (got.error == D_NET_ERROR_CLOSED)               &&
                          (put.error == D_NET_ERROR_CLOSED)               &&
                          (d_tcp_connection_shutdown(&connection,
                                                     D_NET_SHUTDOWN_BOTH) ==
                           D_NET_ERROR_CLOSED)                            &&
                          (!d_tcp_connection_remote_endpoint(&connection,
                                                             &endpoint))  &&
                          (!d_tcp_connection_local_endpoint(&connection,
                                                            &endpoint))   &&
                          (d_tcp_connection_release(&connection) ==
                           D_TCP_SOCKET_INVALID) );
    const bool idle   = ( (!d_tcp_listener_is_open(&listener))         &&
                          (d_tcp_listener_native(&listener) ==
                           D_TCP_SOCKET_INVALID)                       &&
                          (!d_tcp_listener_local_endpoint(&listener,
                                                          &endpoint))  &&
                          (d_tcp_accept(&listener,
                                        &connection) ==
                           D_NET_ERROR_CLOSED) );

    d_tcp_connection_close(&connection);
    d_tcp_connection_close(&connection);
    d_tcp_listener_close(&listener);
    d_tcp_listener_close(&listener);
    result = D_TESTS_NET_ASSERT(closed,
                                TEST,
                                "a fresh connection is closed throughout",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT(idle,
                                TEST,
                                "a fresh listener is closed; accept says so",
                                _suite) && result;

    return result;
}

/**
 * @brief Whether connect and listen refuse an endpoint turned UDP, and adopt
 *        refuses no socket, leaving the connection closed.
 *
 * @param[in,out] _connection  the connection.
 * @param[in,out] _listener    the listener.
 * @param[in,out] _endpoint    an endpoint; turned UDP.
 * @return true if so; false otherwise.
 */
static
bool
d_tests_tcp_refuses_udp(
    struct dj_tcp_connection* _connection,
    struct dj_tcp_listener*   _listener,
    struct dj_net_endpoint*   _endpoint
)
{
    _endpoint->protocol = D_NET_PROTOCOL_UDP;

    return ( (d_tcp_connect(_connection,
                            _endpoint,
                            NULL) == D_NET_ERROR_INVALID_ARGUMENT)  &&
             (d_tcp_listen(_listener,
                           _endpoint,
                           NULL) == D_NET_ERROR_INVALID_ARGUMENT)   &&
             (d_tcp_connection_adopt(_connection,
                                     D_TCP_SOCKET_INVALID,
                                     D_NET_PROTOCOL_TCP) ==
              D_NET_ERROR_INVALID_ARGUMENT)                         &&
             (!d_tcp_connection_is_open(_connection)) );
}

/*
d_tests_tcp_refusals
  Argument refusals.
  Tests the following:
  - NULL connections, listeners, endpoints, and buffers are refused
  - a UDP endpoint is refused by connect and listen alike
  - adopting no socket is refused
*/
bool
d_tests_tcp_refusals(
    struct dj_test_suite* _suite
)
{
    const char* const        TEST       = "argument refusals";
    struct dj_tcp_connection connection = { .socket = D_TCP_SOCKET_INVALID };
    struct dj_tcp_listener   listener   = { .socket = D_TCP_SOCKET_INVALID };
    struct dj_net_endpoint   endpoint   = { .port = 0u };
    bool                     result     = true;

    d_tcp_listener_init(&listener);

    const bool prepared = d_tests_tcp_endpoint(&endpoint,
                                               "127.0.0.1",
                                               9u);
    const bool nulls    = ( (d_tcp_connect(NULL,
                                           &endpoint,
                                           NULL) ==
                             D_NET_ERROR_INVALID_ARGUMENT)  &&
                            (d_tcp_connect(&connection,
                                           NULL,
                                           NULL) ==
                             D_NET_ERROR_INVALID_ARGUMENT)  &&
                            (d_tcp_listen(NULL,
                                          &endpoint,
                                          NULL) ==
                             D_NET_ERROR_INVALID_ARGUMENT)  &&
                            (d_tcp_accept(NULL,
                                          &connection) ==
                             D_NET_ERROR_INVALID_ARGUMENT)  &&
                            (d_tcp_accept(&listener,
                                          NULL) ==
                             D_NET_ERROR_INVALID_ARGUMENT)  &&
                            (d_tcp_connection_read(NULL,
                                                   NULL,
                                                   0u).error ==
                             D_NET_ERROR_INVALID_ARGUMENT)  &&
                            (d_tcp_connection_read(&connection,
                                                   NULL,
                                                   1u).error ==
                             D_NET_ERROR_INVALID_ARGUMENT)  &&
                            (d_tcp_connection_shutdown(NULL,
                                                       D_NET_SHUTDOWN_BOTH) ==
                             D_NET_ERROR_INVALID_ARGUMENT) );

    const bool udp = d_tests_tcp_refuses_udp(&connection,
                                             &listener,
                                             &endpoint);

    result = D_TESTS_NET_ASSERT(( (prepared) &&
                                  (nulls) ),
                                TEST,
                                "NULL arguments are refused",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT(udp,
                                TEST,
                                "UDP, and adopting no socket, are refused",
                                _suite) && result;

    return result;
}

/*
d_tests_tcp_loopback
  Loopback.
  Tests the following:
  - a listener on port 0 records its ephemeral port
  - each end records both endpoints, and they agree across the connection
  - bytes cross in both directions
*/
bool
d_tests_tcp_loopback(
    struct dj_test_suite* _suite
)
{
    const char* const        TEST   = "loopback connections";
    struct dj_tests_tcp_pair pair   = { .client = { .socket = -1 } };
    struct dj_net_endpoint   bound  = { .port = 0u };
    struct dj_net_endpoint   remote = { .port = 0u };
    struct dj_net_endpoint   local  = { .port = 0u };
    struct dj_net_endpoint   peer   = { .port = 0u };
    bool                     result = true;

    const bool opened = d_tests_tcp_pair_open(&pair,
                                              NULL);
    const bool agreed = ( (opened)                                     &&
                          (d_tcp_listener_local_endpoint(&pair.listener,
                                                         &bound))      &&
                          (strcmp(bound.host,
                                  "127.0.0.1") == 0)                   &&
                          (bound.port != 0u)                           &&
                          (d_tcp_connection_remote_endpoint(&pair.client,
                                                            &remote))  &&
                          (d_net_endpoint_equal(&remote,
                                                &bound))               &&
                          (d_tcp_connection_local_endpoint(&pair.client,
                                                           &local))    &&
                          (d_tcp_connection_remote_endpoint(&pair.server,
                                                            &peer))    &&
                          (d_net_endpoint_equal(&local,
                                                &peer)) );
    const bool crossed = ( (opened)                                  &&
                           (d_tcp_connection_is_open(&pair.client))  &&
                           (d_tcp_connection_is_open(&pair.server))  &&
                           (d_tests_tcp_exchange(&pair.client,
                                                 &pair.server,
                                                 "hello, server"))   &&
                           (d_tests_tcp_exchange(&pair.server,
                                                 &pair.client,
                                                 "hello, client")) );

    d_tests_tcp_pair_close(&pair);
    result = D_TESTS_NET_ASSERT(agreed,
                                TEST,
                                "endpoints are recorded and agree",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT(crossed,
                                TEST,
                                "bytes cross in both directions",
                                _suite) && result;

    return result;
}

/*
d_tests_tcp_half_close
  Half close.
  Tests the following:
  - after a write shutdown the peer reads the end of the stream as (0, OK)
  - the other direction still carries bytes
  - writing after one's own shutdown reports a reset, not SIGPIPE
*/
bool
d_tests_tcp_half_close(
    struct dj_test_suite* _suite
)
{
    const char* const        TEST   = "half-closed connections";
    struct dj_tests_tcp_pair pair   = { .client = { .socket = -1 } };
    char                     byte   = 'x';
    bool                     result = true;

    const bool opened = ( (d_tests_tcp_pair_open(&pair,
                                                 NULL)) &&
                          (d_tcp_connection_shutdown(&pair.client,
                                                     D_NET_SHUTDOWN_WRITE) ==
                           D_NET_OK) );

    const struct dj_net_io_result end = d_tcp_connection_read(&pair.server,
                                                              &byte,
                                                              1u);
    const struct dj_net_io_result put = d_tcp_connection_write(&pair.client,
                                                               &byte,
                                                               1u);

    result = D_TESTS_NET_ASSERT( (opened)           &&
                                 (end.count == 0u)  &&
                                 (end.error == D_NET_OK),
                                 TEST,
                                 "the peer reads the end of the stream",
                                 _suite) && result;
    result = D_TESTS_NET_ASSERT( (opened) &&
                                 (d_tests_tcp_exchange(&pair.server,
                                                       &pair.client,
                                                       "still open")),
                                 TEST,
                                 "the other direction still carries bytes",
                                 _suite) && result;
    result = D_TESTS_NET_ASSERT(put.error == D_NET_ERROR_CONNECTION_RESET,
                                TEST,
                                "a write after shutdown is a reset",
                                _suite) && result;
    d_tests_tcp_pair_close(&pair);

    return result;
}

/*
d_tests_tcp_net_view
  The net.h view.
  Tests the following:
  - &connection->base is a dj_net_connection that answers for the socket
  - net.h's dispatch reaches the endpoints, shutdown, and close
  - closing through the view releases the descriptor
*/
bool
d_tests_tcp_net_view(
    struct dj_test_suite* _suite
)
{
    const char* const        TEST   = "the dj_net_connection view";
    struct dj_tests_tcp_pair pair   = { .client = { .socket = -1 } };
    struct dj_net_endpoint   direct = { .port = 0u };
    struct dj_net_endpoint   viewed = { .port = 0u };
    char                     byte   = 'x';
    bool                     result = true;

    const bool opened = d_tests_tcp_pair_open(&pair,
                                              NULL);
    const bool agrees = ( (opened)                                       &&
                          (d_net_connection_is_open(&pair.client.base))  &&
                          (d_tcp_connection_remote_endpoint(&pair.client,
                                                            &direct))    &&
                          (d_net_connection_remote_endpoint(&pair.client.base,
                                                            &viewed))    &&
                          (d_net_endpoint_equal(&direct,
                                                &viewed))                &&
                          (d_net_connection_shutdown(&pair.client.base,
                                                     D_NET_SHUTDOWN_WRITE) ==
                           D_NET_OK)                                     &&
                          (d_net_connection_read(&pair.server.base,
                                                 &byte,
                                                 1u).count == 0u) );
    const dj_tcp_socket native = d_tcp_connection_native(&pair.client);

    d_net_connection_close(&pair.client.base);
    result = D_TESTS_NET_ASSERT(agrees,
                                TEST,
                                "the view dispatches to the socket",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT( (opened)                   &&
                                 (!d_net_connection_is_open(
                                       &pair.client.base))  &&
                                 (d_tests_tcp_descriptor_closed(native)),
                                 TEST,
                                 "closing through the view frees the socket",
                                 _suite) && result;
    d_tests_tcp_pair_close(&pair);

    return result;
}

/*
d_tests_tcp_refused
  Refused connections.
  Tests the following:
  - connecting to a port nothing listens on reports a refusal, blocking or
    with a timeout, and leaves the connection closed
  The timeout is far above the refusal's time: Windows tries a refused
connect again for about two seconds, even on loopback, before reporting
it, and the test is of the refusal, not its speed.
*/
bool
d_tests_tcp_refused(
    struct dj_test_suite* _suite
)
{
    const char* const        TEST       = "refused connections";
    struct dj_tcp_listener   listener   = { .socket = D_TCP_SOCKET_INVALID };
    struct dj_tcp_connection connection = { .socket = D_TCP_SOCKET_INVALID };
    struct dj_net_endpoint   where      = { .port = 0u };
    struct dj_tcp_options    timed      = { .connect_timeout_ms = 0 };
    bool                     result     = true;

    d_tcp_listener_init(&listener);
    d_tcp_options_init(&timed);
    timed.connect_timeout_ms = 10000;

    // a port just released has no listener
    const bool freed = ( (d_tests_tcp_endpoint(&where,
                                               "127.0.0.1",
                                               0u))        &&
                         (d_tcp_listen(&listener,
                                       &where,
                                       NULL) == D_NET_OK)  &&
                         (d_tcp_listener_local_endpoint(&listener,
                                                        &where)) );

    d_tcp_listener_close(&listener);

    const bool blocking = ( (freed)                           &&
                            (d_tcp_connect(&connection,
                                           &where,
                                           NULL) ==
                             D_NET_ERROR_CONNECTION_REFUSED)  &&
                            (!d_tcp_connection_is_open(&connection)) );
    const bool bounded  = ( (freed)                           &&
                            (d_tcp_connect(&connection,
                                           &where,
                                           &timed) ==
                             D_NET_ERROR_CONNECTION_REFUSED)  &&
                            (!d_tcp_connection_is_open(&connection)) );

    result = D_TESTS_NET_ASSERT(blocking,
                                TEST,
                                "a blocking connect is refused",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT(bounded,
                                TEST,
                                "a timed connect is refused too",
                                _suite) && result;

    return result;
}

/*
d_tests_tcp_names
  Resolved names.
  Tests the following:
  - a listener on the empty host serves every local address
  - "localhost" resolves, trying each address until one connects
  - an empty host connects to loopback
  - an unresolvable name fails, leaving the connection closed
  - a name the resolver says doesn't exist is HOST_NOT_FOUND, by net's
    decision 50; where the resolver can't answer at all, the failure is
    UNKNOWN, and a note says the code went unchecked
*/
bool
d_tests_tcp_names(
    struct dj_test_suite* _suite
)
{
    const char* const        TEST     = "resolved names";
    const char* const        UNKNOWN  = "djinterp-no-such-host.invalid";
    struct dj_tests_tcp_pair pair     = { .client = { .socket = -1 } };
    struct dj_net_endpoint   anywhere = { .port = 0u };
    struct dj_net_endpoint   named    = { .port = 0u };
    bool                     result   = true;

    d_tcp_listener_init(&pair.listener);
    d_tcp_connection_init(&pair.client);
    d_tcp_connection_init(&pair.server);

    const bool bound         = ( (d_tests_tcp_endpoint(&anywhere,
                                                       "",
                                                       0u))        &&
                                 (d_tcp_listen(&pair.listener,
                                               &anywhere,
                                               NULL) == D_NET_OK)  &&
                                 (d_tcp_listener_local_endpoint(&pair.listener,
                                                                &anywhere)) );
    const bool by_name       = ( (bound)                                &&
                                 (d_tests_tcp_endpoint(&named,
                                                       "localhost",
                                                       anywhere.port))  &&
                                 (d_tcp_connect(&pair.client,
                                                &named,
                                                NULL) == D_NET_OK)      &&
                                 (d_tcp_accept(&pair.listener,
                                               &pair.server) ==
                                  D_NET_OK) );
    const bool by_empty      = ( (bound)                                &&
                                 (d_tests_tcp_endpoint(&named,
                                                       "",
                                                       anywhere.port))  &&
                                 (d_tcp_connect(&pair.client,
                                                &named,
                                                NULL) == D_NET_OK) );
    const bool named_unknown = d_tests_tcp_endpoint(&named,
                                                    UNKNOWN,
                                                    80u);

    const enum dj_net_error unresolved =
        (named_unknown) ? d_tcp_connect(&pair.server,
                                        &named,
                                        NULL)
                        : D_NET_OK;
    const bool              unknown    =
        ( (named_unknown)           &&
          (unresolved != D_NET_OK)  &&
          (!d_tcp_connection_is_open(&pair.server)) );

    d_tests_tcp_pair_close(&pair);
    result = D_TESTS_NET_ASSERT(( (by_name) &&
                                  (by_empty) ),
                                TEST,
                                "localhost and the empty host connect",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT(unknown,
                                TEST,
                                "an unresolvable name fails cleanly",
                                _suite) && result;

    // a resolver with no server to ask can't say the name doesn't exist
    if (unresolved == D_NET_ERROR_UNKNOWN)
    {
        (void)d_test_suite_note(_suite,
                                "the resolver could not answer for %s; "
                                "HOST_NOT_FOUND went unchecked",
                                UNKNOWN);
    }
    else
    {
        result = D_TESTS_NET_ASSERT(unresolved == D_NET_ERROR_HOST_NOT_FOUND,
                                    TEST,
                                    "a name that doesn't exist is "
                                    "HOST_NOT_FOUND",
                                    _suite) && result;
    }

    return result;
}

/*
d_tests_tcp_adopt
  Adopt and release.
  Tests the following:
  - release hands the socket over open, leaving the connection closed
  - adopt makes a working connection of it, recording its endpoints
  - adopting as UDP records UDP endpoints, as tcp.hpp's constructor did
  - a refused adoption closes the socket rather than leaking it
*/
bool
d_tests_tcp_adopt(
    struct dj_test_suite* _suite
)
{
    const char* const        TEST    = "adopt and release";
    struct dj_tests_tcp_pair pair    = { .client = { .socket = -1 } };
    struct dj_tcp_connection adopted = { .socket = D_TCP_SOCKET_INVALID };
    struct dj_net_endpoint   remote  = { .port = 0u };
    struct dj_net_endpoint   bound   = { .port = 0u };
    bool                     result  = true;

    const bool          opened   = d_tests_tcp_pair_open(&pair,
                                                         NULL);
    const dj_tcp_socket released = d_tcp_connection_release(&pair.client);
    const bool          handed   = ( (opened)                            &&
                                     (released != D_TCP_SOCKET_INVALID)  &&
                                     (!d_tcp_connection_is_open(
                                           &pair.client))                &&
                                     (!d_tests_tcp_descriptor_closed(
                                           released)) );
    const bool          working  = ( (handed)                        &&
                                     (d_tcp_connection_adopt(
                                          &adopted,
                                          released,
                                          D_NET_PROTOCOL_TCP) ==
                                      D_NET_OK)                      &&
                                     (d_tcp_connection_remote_endpoint(
                                          &adopted,
                                          &remote))                  &&
                                     (d_tcp_listener_local_endpoint(
                                          &pair.listener,
                                          &bound))                   &&
                                     (d_net_endpoint_equal(&remote,
                                                           &bound))  &&
                                     (d_tests_tcp_exchange(&adopted,
                                                           &pair.server,
                                                           "adopted")) );
    const dj_tcp_socket refused  = d_tcp_connection_release(&pair.server);

    result = D_TESTS_NET_ASSERT(working,
                                TEST,
                                "a released socket is adopted and works",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT( (d_tcp_connection_adopt(
                                      &pair.server,
                                      refused,
                                      (enum dj_net_protocol)7) ==
                                  D_NET_ERROR_INVALID_ARGUMENT) &&
                                 (d_tests_tcp_descriptor_closed(refused)),
                                 TEST,
                                 "a refused adoption closes the socket",
                                 _suite) && result;
    d_tcp_connection_close(&adopted);
    d_tests_tcp_pair_close(&pair);

    return result;
}

/*
d_tests_tcp_adopt_udp
  Adopting as UDP.
  Tests the following:
  - a connected socket adopted as UDP opens, its IP endpoints recorded as
    UDP, as tcp.hpp's socket_connection recorded the protocol it was given
*/
bool
d_tests_tcp_adopt_udp(
    struct dj_test_suite* _suite
)
{
    const char* const        TEST    = "adopting as UDP";
    struct dj_tests_tcp_pair pair    = { .client = { .socket = -1 } };
    struct dj_tcp_connection adopted = { .socket = D_TCP_SOCKET_INVALID };
    struct dj_net_endpoint   remote  = { .port = 0u };
    bool                     result  = true;

    const bool opened = d_tests_tcp_pair_open(&pair,
                                              NULL);
    const bool marked = ( (opened)                                     &&
                          (d_tcp_connection_adopt(
                               &adopted,
                               d_tcp_connection_release(&pair.client),
                               D_NET_PROTOCOL_UDP) == D_NET_OK)        &&
                          (d_tcp_connection_is_open(&adopted))         &&
                          (d_tcp_connection_remote_endpoint(&adopted,
                                                            &remote))  &&
                          (remote.protocol == D_NET_PROTOCOL_UDP) );

    d_tcp_connection_close(&adopted);
    d_tests_tcp_pair_close(&pair);
    result = D_TESTS_NET_ASSERT(marked,
                                TEST,
                                "an adopted UDP socket's endpoints say UDP",
                                _suite) && result;

    return result;
}

/*
d_tests_tcp_would_block
  Non-blocking reads.
  Tests the following:
  - a non-blocking socket with nothing to read reports WOULD_BLOCK, the
    mapping reactor.hpp relies on
  - under a limit as well: the socket's own mode decides, not the limit
  - once a byte arrives, the same read returns it
*/
bool
d_tests_tcp_would_block(
    struct dj_test_suite* _suite
)
{
    const char* const        TEST   = "non-blocking reads";
    struct dj_tests_tcp_pair pair   = { .client = { .socket = -1 } };
    char                     byte   = '\0';
    bool                     result = true;

    const bool opened = d_tests_tcp_pair_open(&pair,
                                              NULL);
    const bool set = ( (opened) &&
                       (d_tests_tcp_nonblocking(
                            d_tcp_connection_native(&pair.server))) );

    const struct dj_net_io_result empty = d_tcp_connection_read(&pair.server,
                                                                &byte,
                                                                1u);
    const bool                    limit = ( (set) &&
                                            (d_tcp_connection_set_timeout(
                                                 &pair.server,
                                                 100) == D_NET_OK) );
    const struct dj_net_io_result still = d_tcp_connection_read(&pair.server,
                                                                &byte,
                                                                1u);
    const struct dj_net_io_result sent  = d_tcp_connection_write(&pair.client,
                                                                 "y",
                                                                 1u);

    d_tests_tcp_pause_ms(50L);

    const struct dj_net_io_result full = d_tcp_connection_read(&pair.server,
                                                               &byte,
                                                               1u);

    result = D_TESTS_NET_ASSERT( (set)                &&
                                 (empty.count == 0u)  &&
                                 (empty.error == D_NET_ERROR_WOULD_BLOCK),
                                 TEST,
                                 "an empty non-blocking read would block",
                                 _suite) && result;
    result = D_TESTS_NET_ASSERT( (limit)              &&
                                 (still.count == 0u)  &&
                                 (still.error == D_NET_ERROR_WOULD_BLOCK),
                                 TEST,
                                 "under a limit, the socket's mode decides",
                                 _suite) && result;
    result = D_TESTS_NET_ASSERT( (sent.count == 1u)  &&
                                 (full.count == 1u)  &&
                                 (byte == 'y'),
                                 TEST,
                                 "an arrived byte is then read",
                                 _suite) && result;
    d_tests_tcp_pair_close(&pair);

    return result;
}

/**
 * @brief Whether both ends of a pair opened with `_no_delay` have Nagle's
 *        algorithm off exactly when it was asked: the client's by connect, the
 *        server's by accept.
 *
 * @param[in] _no_delay  whether TCP_NODELAY is asked.
 * @return true if so; false otherwise.
 */
static
bool
d_tests_tcp_nagle_at(
    bool _no_delay
)
{
    struct dj_tests_tcp_pair pair    = { .listener.socket = 0 };
    struct dj_tcp_options    options = { .connect_timeout_ms = 0 };
    bool                     client  = !_no_delay;
    bool                     server  = !_no_delay;

    d_tcp_options_init(&options);
    options.no_delay = _no_delay;

    const bool asked =
        ( (d_tests_tcp_pair_open(&pair,
                                 &options))  &&
          (d_tests_tcp_no_delay(d_tcp_connection_native(&pair.client),
                                &client))    &&
          (d_tests_tcp_no_delay(d_tcp_connection_native(&pair.server),
                                &server)) );

    d_tests_tcp_pair_close(&pair);

    return ( (asked)                &&
             (client == _no_delay)  &&
             (server == _no_delay) );
}

/*
d_tests_tcp_nagle
  Nagle at both ends.
  Tests the following:
  - with no_delay, both ends of a connection have Nagle's algorithm off,
    the accepted one included; without it, both have it on
*/
bool
d_tests_tcp_nagle(
    struct dj_test_suite* _suite
)
{
    return D_TESTS_NET_ASSERT( (d_tests_tcp_nagle_at(true)) &&
                               (d_tests_tcp_nagle_at(false)),
                               "no_delay",
                               "Nagle is off at both ends exactly when asked",
                               _suite);
}

/*
d_tests_tcp_native
  Native helpers.
  Tests the following:
  - d_tcp_error_from_native maps the platform's native codes as the
    transport does
  - d_tcp_socket_cloexec marks an inheritable socket not to be inherited:
    a BSD dup(), or a Winsock socket marked inheritable
  - neither preparation minds an invalid socket
*/
bool
d_tests_tcp_native(
    struct dj_test_suite* _suite
)
{
    const char* const        TEST   = "native errors and sockets";
    struct dj_tests_tcp_pair pair   = { .client = { .socket = -1 } };
    bool                     result = true;

    const struct dj_tests_tcp_codes codes  = d_tests_tcp_native_codes();
    const bool                      mapped =
        ( (d_tcp_error_from_native(0) ==
           D_NET_OK)                        &&
          (d_tcp_error_from_native(codes.would_block) ==
           D_NET_ERROR_WOULD_BLOCK)         &&
          (d_tcp_error_from_native(codes.refused) ==
           D_NET_ERROR_CONNECTION_REFUSED)  &&
          (d_tcp_error_from_native(codes.reset) ==
           D_NET_ERROR_CONNECTION_RESET) );
    const bool                      opened = d_tests_tcp_pair_open(&pair,
                                                                   NULL);
    const dj_tcp_socket             copy   =
        (opened)
            ? d_tests_tcp_inheritable(d_tcp_connection_native(&pair.client))
            : D_TCP_SOCKET_INVALID;
    const bool                      plain  = ( (copy != D_TCP_SOCKET_INVALID) &&
                                               (d_tests_tcp_inherited(copy)) );

    d_tcp_socket_cloexec(copy);
    d_tcp_socket_no_sigpipe(copy);
    d_tcp_socket_cloexec(D_TCP_SOCKET_INVALID);
    d_tcp_socket_no_sigpipe(D_TCP_SOCKET_INVALID);

    const bool marked = ( (plain) &&
                          (!d_tests_tcp_inherited(copy)) );

    d_tests_tcp_drop(copy);
    d_tests_tcp_pair_close(&pair);
    result = D_TESTS_NET_ASSERT(mapped,
                                TEST,
                                "native codes map as the transport's do",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT(marked,
                                TEST,
                                "an inheritable socket is marked close-on-exec",
                                _suite) && result;

    return result;
}

/*
d_tests_tcp_listener_errors
  Listener errors.
  Tests the following:
  - binding a port another listener holds reports ADDRESS_IN_USE, with or
    without SO_REUSEADDR, and leaves the second listener closed
  - listening again on an open listener closes the first binding
  - listening on a well-formed address this host doesn't have reports
    ADDRESS_UNAVAILABLE (net's decision 50), and leaves the listener closed
*/
bool
d_tests_tcp_listener_errors(
    struct dj_test_suite* _suite
)
{
    const char* const      TEST   = "listener errors";
    struct dj_tcp_listener first  = { .socket = D_TCP_SOCKET_INVALID };
    struct dj_tcp_listener second = { .socket = D_TCP_SOCKET_INVALID };
    struct dj_net_endpoint where  = { .port = 0u };
    struct dj_net_endpoint fresh  = { .port = 0u };
    struct dj_tcp_options  strict = { .connect_timeout_ms = 0 };
    struct dj_tcp_listener other  = { .socket = D_TCP_SOCKET_INVALID };
    struct dj_net_endpoint absent = { .port = 0u };
    bool                   result = true;

    d_tcp_listener_init(&first);
    d_tcp_listener_init(&second);
    d_tcp_listener_init(&other);
    d_tcp_options_init(&strict);
    strict.reuse_address = false;

    const bool held = ( (d_tests_tcp_endpoint(&fresh,
                                              "127.0.0.1",
                                              0u))        &&
                        (d_tcp_listen(&first,
                                      &fresh,
                                      NULL) == D_NET_OK)  &&
                        (d_tcp_listener_local_endpoint(&first,
                                                       &where)) );
    const bool taken = ( (held)                        &&
                         (d_tcp_listen(&second,
                                       &where,
                                       &strict) ==
                          D_NET_ERROR_ADDRESS_IN_USE)  &&
                         (d_tcp_listen(&second,
                                       &where,
                                       NULL) ==
                          D_NET_ERROR_ADDRESS_IN_USE)  &&
                         (!d_tcp_listener_is_open(&second)) );

    // rebinding the first frees its old port for the second
    const bool rebound = ( (held)                            &&
                           (d_tcp_listen(&first,
                                         &fresh,
                                         NULL) == D_NET_OK)  &&
                           (d_tcp_listen(&second,
                                         &where,
                                         NULL) == D_NET_OK) );

    // TEST-NET-1 (RFC 5737): well formed, and no host's own address
    const bool foreign = ( (d_tests_tcp_endpoint(&absent,
                                                 "192.0.2.1",
                                                 0u))         &&
                           (d_tcp_listen(&other,
                                         &absent,
                                         NULL) ==
                            D_NET_ERROR_ADDRESS_UNAVAILABLE)  &&
                           (!d_tcp_listener_is_open(&other)) );

    d_tcp_listener_close(&first);
    d_tcp_listener_close(&second);
    d_tcp_listener_close(&other);
    result = D_TESTS_NET_ASSERT(taken,
                                TEST,
                                "a held port is in use, reuse or not",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT(rebound,
                                TEST,
                                "listening again releases the old binding",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT(foreign,
                                TEST,
                                "an address this host lacks is unavailable",
                                _suite) && result;

    return result;
}

/**
 * @brief Without unix-domain support: listen and connect both refuse a
 *        unix-domain endpoint as UNSUPPORTED, as tcp.h says, leaving no path
 *        behind.
 *
 * @param[in]     _test   the test's name, for its report.
 * @param[in,out] _suite  the suite the checks are counted in.
 * @return true when every check held; false otherwise.
 */
static
bool
d_tests_tcp_unix_refused(
    const char*           _test,
    struct dj_test_suite* _suite
)
{
    struct dj_tcp_listener   listener   = { .socket = D_TCP_SOCKET_INVALID };
    struct dj_tcp_connection connection = { .socket = D_TCP_SOCKET_INVALID };
    struct dj_net_endpoint   where      = { .port = 0u };
    char                     path[256]  = { 0 };

    d_tcp_listener_init(&listener);
    d_tcp_connection_init(&connection);

    const bool                made  = d_tests_tcp_unix_path(path,
                                                            sizeof(path),
                                                            "refused");
    const struct dj_pack_text text  = { path,
                                       (made) ? strlen(path) : 0u };
    const bool                named = ( (made) &&
                                        (d_net_endpoint_set_local(&where,
                                                                  text) ==
                                         D_NET_OK) );

    const bool refused = ( (named)                    &&
                           (d_tcp_listen(&listener,
                                         &where,
                                         NULL) ==
                            D_NET_ERROR_UNSUPPORTED)  &&
                           (d_tcp_connect(&connection,
                                          &where,
                                          NULL) ==
                            D_NET_ERROR_UNSUPPORTED)  &&
                           (!d_tests_tcp_path_exists(path)) );

    d_tcp_connection_close(&connection);
    d_tcp_listener_close(&listener);

    return D_TESTS_NET_ASSERT(refused,
                              _test,
                              "without unix-domain support, refused",
                              _suite);
}

/*
d_tests_tcp_unix
  Unix-domain.
  Tests the following:
  - a unix-domain listener creates its path and records it
  - a client connects by path; bytes cross both ways
  - the client records the listener's path as its peer; the server finds
    its unnamed client has no endpoint
  - closing the listener removes the path
*/
bool
d_tests_tcp_unix(
    struct dj_test_suite* _suite
)
{
    const char* const        TEST   = "unix-domain connections";
    struct dj_tests_tcp_pair pair   = { .client = { .socket = -1 } };
    struct dj_net_endpoint   where  = { .port = 0u };
    struct dj_net_endpoint   peer   = { .port = 0u };
    bool                     result = true;

    // without unix-domain support, both ends refuse such an endpoint
    if (!D_ENV_TCP_HAS_UNIX)
    {
        return d_tests_tcp_unix_refused(TEST,
                                        _suite);
    }

    // this test's own path
    char path[128] = { 0 };

    d_tcp_listener_init(&pair.listener);
    d_tcp_connection_init(&pair.client);
    d_tcp_connection_init(&pair.server);

    const struct dj_pack_text text = { path,
                                      (d_tests_tcp_unix_path(path,
                                                             sizeof(path),
                                                             "basic"))
                                          ? strlen(path)
                                          : 0u };

    const bool opened = ( (d_net_endpoint_set_local(&where,
                                                    text) ==
                           D_NET_OK)                         &&
                          (d_tcp_listen(&pair.listener,
                                        &where,
                                        NULL) == D_NET_OK)   &&
                          (d_tests_tcp_path_exists(path))    &&
                          (d_tcp_connect(&pair.client,
                                         &where,
                                         NULL) == D_NET_OK)  &&
                          (d_tcp_accept(&pair.listener,
                                        &pair.server) ==
                           D_NET_OK) );
    const bool named  = ( (opened)                                   &&
                          (d_tcp_connection_remote_endpoint(&pair.client,
                                                            &peer))  &&
                          (d_net_endpoint_equal(&peer,
                                                &where))             &&
                          (!d_tcp_connection_remote_endpoint(&pair.server,
                                                             &peer)) );

    result = D_TESTS_NET_ASSERT( (opened)                           &&
                                 (d_tests_tcp_exchange(&pair.client,
                                                       &pair.server,
                                                       "by path"))  &&
                                 (d_tests_tcp_exchange(&pair.server,
                                                       &pair.client,
                                                       "and back")),
                                 TEST,
                                 "bytes cross a unix-domain connection",
                                 _suite) && result;
    d_tests_tcp_pair_close(&pair);
    result = D_TESTS_NET_ASSERT( (named) &&
                                 (!d_tests_tcp_path_exists(path)),
                                 TEST,
                                 "endpoints recorded; the path is removed",
                                 _suite) && result;

    return result;
}

/**
 * @brief Leaves an ordinary file at a path, as a crashed listener would leave
 *        its socket file.
 *
 * @param[in] _path  the path.
 * @return true when left; false otherwise.
 */
static
bool
d_tests_tcp_make_stale(
    const char* _path
)
{
    FILE* stale = fopen(_path,
                        "w");

    // the file only has to exist
    if (!stale)
    {
        return false;
    }

    return (fclose(stale) == 0);
}

/**
 * @brief Whether listen and connect both refuse a unix-domain path, as address
 *        problems rather than system errors.
 *
 * @param[in,out] _listener    the listener.
 * @param[in,out] _connection  the connection.
 * @param[in]     _path        the path.
 * @return true if so; false otherwise.
 */
static
bool
d_tests_tcp_refuses_path(
    struct dj_tcp_listener*   _listener,
    struct dj_tcp_connection* _connection,
    const char*               _path
)
{
    const struct dj_pack_text text  = { _path,
                                       strlen(_path) };
    struct dj_net_endpoint    where = { .port = 0u };

    return ( (d_net_endpoint_set_local(&where,
                                       text) == D_NET_OK)         &&
             (d_tcp_listen(_listener,
                           &where,
                           NULL) == D_NET_ERROR_ADDRESS_INVALID)  &&
             (d_tcp_connect(_connection,
                            &where,
                            NULL) == D_NET_ERROR_ADDRESS_INVALID) );
}

/*
d_tests_tcp_unix_paths
  Unix-domain paths.
  Tests the following:
  - a file already at the path is replaced, as tcp.hpp replaced it
  - a path too long for sun_path is refused by listen and connect
  - connecting to a path nothing listens on fails
*/
bool
d_tests_tcp_unix_paths(
    struct dj_test_suite* _suite
)
{
    const char* const        TEST       = "unix-domain paths";
    struct dj_tcp_listener   listener   = { .socket = D_TCP_SOCKET_INVALID };
    struct dj_tcp_connection connection = { .socket = D_TCP_SOCKET_INVALID };
    struct dj_net_endpoint   where      = { .port = 0u };
    bool                     result     = true;

    // without unix-domain support, both ends refuse such an endpoint
    if (!D_ENV_TCP_HAS_UNIX)
    {
        return d_tests_tcp_unix_refused(TEST,
                                        _suite);
    }

    // this test's own path, and one too long for any sun_path
    char path[128] = { 0 };
    char long_path[200] = { 0 };

    d_tcp_listener_init(&listener);
    memset(long_path,
           'p',
           sizeof(long_path) - 1u);

    const struct dj_pack_text text = { path,
                                      (d_tests_tcp_unix_path(path,
                                                             sizeof(path),
                                                             "stale"))
                                          ? strlen(path)
                                          : 0u };

    const bool replaced = ( (d_tests_tcp_make_stale(path))  &&
                            (d_net_endpoint_set_local(&where,
                                                      text) ==
                             D_NET_OK)                      &&
                            (d_tcp_listen(&listener,
                                          &where,
                                          NULL) == D_NET_OK) );

    d_tcp_listener_close(&listener);

    const bool missing = ( (d_tcp_connect(&connection,
                                          &where,
                                          NULL) != D_NET_OK) &&
                           (!d_tcp_connection_is_open(&connection)) );
    const bool refused = d_tests_tcp_refuses_path(&listener,
                                                  &connection,
                                                  long_path);

    result = D_TESTS_NET_ASSERT(( (replaced) &&
                                  (missing) ),
                                TEST,
                                "a stale file is replaced; absence fails",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT(refused,
                                TEST,
                                "an overlong path is refused",
                                _suite) && result;

    return result;
}
