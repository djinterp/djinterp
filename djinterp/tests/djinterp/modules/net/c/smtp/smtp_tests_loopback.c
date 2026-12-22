/*******************************************************************************
* djinterp [net]                                           smtp_tests_loopback.c
*
* djinterp SMTP kernel tests - over loopback TCP.
*   Live sessions: the client connects with d_smtp_client_connect to a
* server engine running on a thread of its own behind a tcp.h listener on
* 127.0.0.1. Plaintext first; then, with the OpenSSL-family engine and the
* certificates net_tests_pki.c makes for the run, STARTTLS verified against
* a name, implicit TLS verified against an address, and a certificate for
* another name refused. Then what connect refuses before it opens anything,
* how it fails when it cannot open or upgrade, and the EHLO identity it
* finds when it is given none. Without a TCP backend, or without the engine
* or the certificates, the tests that need them pass as skipped.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/net/c/smtp/smtp_tests_loopback.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.13
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./smtp_tests.h"  // the suite
// std
#include <stdbool.h>  // bool
#include <stdio.h>    // snprintf
#include <string.h>   // memcpy, strchr, strcmp, strlen
// djinterp
#include "../../../../../../inc/djinterp/modules/net/c/tls/tls_openssl.h"  // the engine
#include "../../../../../../inc/djinterp/modules/net/c/tcp/tcp.h"      // TCP
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest
#include "../../../../../../inc/djinterp/c/sync/dmutex.h"  // threads
#include "../net_tests_pki.h"  // certificates
#include "../net_tests_support.h"  // dj_tests_net_mock


// dj_internal_pki, dj_internal_pki_made
//   variable: the run's certificates, and whether they and the engine are
// there to test with.
static struct dj_tests_net_pki dj_internal_pki;
static bool                    dj_internal_pki_made = false;

/*
d_tests_smtp_loopback_setup
  A TCP backend and the engine first, then the certificates the TLS tests
use.
*/
bool
d_tests_smtp_loopback_setup(void)
{
    dj_internal_pki_made = ( (d_tcp_available())               &&
                             (d_tls_engine_openssl() != NULL)  &&
                             (d_tests_net_pki_make(&dj_internal_pki)) );

    return dj_internal_pki_made;
}

/*
d_tests_smtp_loopback_teardown
  Removes the certificates, if they were made.
*/
void
d_tests_smtp_loopback_teardown(void)
{
    // the suite's certificates go with it
    if (dj_internal_pki_made)
    {
        d_tests_net_pki_remove(&dj_internal_pki);
        dj_internal_pki_made = false;
    }

    return;
}

// dj_tests_smtp_server
//   struct: a server thread's setup and outcome: its listener, settings
// and handlers, the context it makes implicit TLS with, if any, what it
// says in place of a session, if anything, what it saw, and how its
// session ended.
struct dj_tests_smtp_server
{
    struct dj_tcp_listener        listener;
    struct dj_smtp_server_config  config;
    struct dj_smtp_server_handler handler;
    struct dj_tests_smtp_inbox    inbox;
    const struct dj_tls_context*  implicit;
    const char*                   refusal;
    unsigned int                  port;
    enum dj_smtp_error            result;
};

/**
 * @brief Implicit TLS: the handshake comes before the greeting (RFC 8314), and
 *        the session runs over the TLS session's view, which says close_notify
 *        as the session ends, where it still can.
 *
 * @param[in,out] _server      the server.
 * @param[in,out] _connection  the connection accepted.
 * @return the session's result; D_SMTP_ERROR_TLS when the handshake fails.
 */
static
enum dj_smtp_error
d_tests_smtp_serve_implicit(
    struct dj_tests_smtp_server* _server,
    struct dj_tcp_connection*    _connection
)
{
    const struct dj_pack_text none   = { "",
                                        0u };
    struct dj_tls_session     tls    = { .base = { .vtable = NULL } };
    enum dj_smtp_error        result = D_SMTP_ERROR_TLS;

    // a session not made holds nothing to release
    if (d_tls_session_init(&tls,
                           _server->implicit,
                           &_connection->base,
                           none) != D_TLS_OK)
    {
        return D_SMTP_ERROR_TLS;
    }

    // a session only once TLS is up
    if (d_tls_session_handshake(&tls) == D_TLS_OK)
    {
        result = d_smtp_server_session(&tls.base,
                                       &_server->config,
                                       &_server->handler);
    }

    (void)d_tls_session_shutdown(&tls);
    d_tls_session_destroy(&tls);

    return result;
}

/**
 * @brief Server thread: accepts one connection, and runs one session over it -
 *        in TLS from the first byte when asked, or none at all, only a refusal
 *        - then closes it.
 *
 * @param[in,out] _server  the server, as the thread was given it.
 * @return D_THREAD_SUCCESS, always.
 */
static
dj_thread_result_t
d_tests_smtp_serve_thread(
    void* _server
)
{
    struct dj_tests_smtp_server* server     = _server;
    struct dj_tcp_connection     connection = { .base = { .vtable = NULL } };

    d_tcp_connection_init(&connection);

    const enum dj_net_error accepted = d_tcp_accept_wait(&server->listener,
                                                         &connection,
                                                         10000L);

    // a connection that never came is the session's end
    if (accepted != D_NET_OK)
    {
        server->result = d_smtp_error_from_net(accepted);

        return D_THREAD_SUCCESS;
    }

    // a refusal in place of a greeting, or a session
    if (server->refusal)
    {
        (void)d_net_write_all(&connection.base,
                              server->refusal,
                              strlen(server->refusal),
                              NULL);
        server->result = D_SMTP_ERROR_REJECTED;
    }
    else
    {
        server->result = (server->implicit)
                             ? d_tests_smtp_serve_implicit(server,
                                                           &connection)
                             : d_smtp_server_session(&connection.base,
                                                     &server->config,
                                                     &server->handler);
    }

    d_tcp_connection_close(&connection);

    return D_THREAD_SUCCESS;
}

/**
 * @brief Listens on a port of 127.0.0.1 the system chooses, and starts the
 *        server thread; false, with nothing left open, when either fails.
 *
 * @param[in,out] _server  the server.
 * @param[out]    _thread  receives the thread.
 * @return true when started; false, nothing left open, otherwise.
 */
static
bool
d_tests_smtp_server_start(
    struct dj_tests_smtp_server* _server,
    dj_thread_t*                 _thread
)
{
    struct dj_net_endpoint endpoint = { .port = 0 };
    struct dj_net_endpoint bound    = { .port = 0 };
    struct dj_tcp_options  options  = { .io_timeout_ms = 0 };

    d_net_endpoint_init(&endpoint);
    d_net_endpoint_init(&bound);
    d_tcp_options_init(&options);
    memcpy(endpoint.host,
           "127.0.0.1",
           sizeof("127.0.0.1"));
    endpoint.protocol     = D_NET_PROTOCOL_TCP;
    options.io_timeout_ms = 10000L;
    d_tcp_listener_init(&_server->listener);
    d_tests_smtp_handler(&_server->handler,
                         &_server->inbox,
                         true);
    _server->result = D_SMTP_ERROR_STATE;

    // a listener, its port, and the thread that serves it
    if ( (d_tcp_listen(&_server->listener,
                       &endpoint,
                       &options) == D_NET_OK)     &&
         (d_tcp_listener_local_endpoint(&_server->listener,
                                        &bound))  &&
         (d_thread_create(_thread,
                          d_tests_smtp_serve_thread,
                          _server) == 0) )
    {
        _server->port = bound.port;

        return true;
    }

    d_tcp_listener_close(&_server->listener);

    return false;
}

/**
 * @brief Waits for the server thread, then closes its listener.
 *
 * @param[in,out] _server  the server.
 * @param[in]     _thread  the thread.
 */
static
void
d_tests_smtp_server_stop(
    struct dj_tests_smtp_server* _server,
    dj_thread_t                  _thread
)
{
    (void)d_thread_join(_thread,
                        NULL);
    d_tcp_listener_close(&_server->listener);

    return;
}

/**
 * @brief One client session against a started server: connect, authenticate
 *        when asked, send to two recipients, and quit.
 *
 * @param[out] _client        the client.
 * @param[in]  _options       the client's options.
 * @param[in]  _authenticate  whether it signs in.
 * @param[in]  _message       the message's text.
 * @return D_SMTP_OK; the first error otherwise.
 *
 * `_client` is left closed, its reply and causes kept - by connect itself, when
 * that is what fails, so callers see that it does.
 */
static
enum dj_smtp_error
d_tests_smtp_deliver(
    struct dj_smtp_client*               _client,
    const struct dj_smtp_client_options* _options,
    bool                                 _authenticate,
    const char*                          _message
)
{
    static const char* const         RECIPIENTS[] = { "bob@example.com",
                                                      "carol@example.com" };
    const struct dj_smtp_credentials credentials  = { .user   = "alice",
                                                     .secret = "s3cret" };
    const struct dj_smtp_envelope    envelope     =
    {
        .sender          = "alice@example.org",
        .recipients      = RECIPIENTS,
        .recipient_count = 2u
    };

    enum dj_smtp_error result = d_smtp_client_connect(_client,
                                                      _options);

    // a failed connect leaves the client closed, or nothing does
    if (result != D_SMTP_OK)
    {
        return result;
    }

    if (_authenticate)
    {
        result = d_smtp_client_authenticate(_client,
                                            &credentials);
    }

    if (result == D_SMTP_OK)
    {
        result = d_smtp_client_send(_client,
                                    &envelope,
                                    _message,
                                    strlen(_message),
                                    NULL);
    }

    if (result == D_SMTP_OK)
    {
        result = d_smtp_client_quit(_client);
    }

    d_smtp_client_close(_client);

    return result;
}

/**
 * @brief Options for the server on `_port`, as c.example, with ten-second
 *        limits.
 *
 * @param[out] _options   the options.
 * @param[in]  _port      the server's port.
 * @param[in]  _security  the security asked.
 * @param[in]  _tls       the context; NULL for none.
 */
static
void
d_tests_smtp_options(
    struct dj_smtp_client_options* _options,
    unsigned int                   _port,
    enum dj_smtp_security          _security,
    const struct dj_tls_context*   _tls
)
{
    d_smtp_client_options_init(_options);
    _options->host               = "127.0.0.1";
    _options->port               = _port;
    _options->security           = _security;
    _options->tls                = _tls;
    _options->helo_domain        = "client.example";
    _options->connect_timeout_ms = 10000L;
    _options->io_timeout_ms      = 10000L;

    return;
}

/*
d_tests_smtp_loopback
  Loopback.
  Tests the following:
  - a real client and server over loopback TCP, in plaintext
  - the message arrives with transparency undone and CRLF line endings
  - the server's session ends at QUIT
*/
bool
d_tests_smtp_loopback(
    struct dj_test_suite* _suite
)
{
    const char* const             TEST    = "loopback (plaintext)";
    struct dj_tests_smtp_server   server  = { .implicit = NULL };
    struct dj_smtp_client_options options = { .host = NULL };
    struct dj_smtp_client         client  = { .utf8 = false };
    dj_thread_t                   thread  = {0};

    // without TCP there is no loopback; noted as skipped
    if (!d_tcp_available())
    {
        return D_TESTS_NET_ASSERT(true,
                                  TEST,
                                  "skipped: no TCP backend",
                                  _suite);
    }

    d_smtp_server_config_init(&server.config);

    // no server, nothing to talk to
    if (!d_tests_smtp_server_start(&server,
                                   &thread))
    {
        return D_TESTS_NET_ASSERT(false,
                                  TEST,
                                  "the loopback server starts",
                                  _suite);
    }

    d_smtp_client_init(&client);
    d_tests_smtp_options(&options,
                         server.port,
                         D_SMTP_SECURITY_NONE,
                         NULL);

    const enum dj_smtp_error sent =
        d_tests_smtp_deliver(&client,
                             &options,
                             false,
                             "Subject: loop\r\n\r\n.dot\nend");

    d_tests_smtp_server_stop(&server,
                             thread);

    return D_TESTS_NET_ASSERT(
               ( (sent == D_SMTP_OK)              &&
                 (server.result == D_SMTP_OK)     &&
                 (server.inbox.messages == 1u)    &&
                 (server.inbox.recipients == 2u)  &&
                 (strcmp(server.inbox.domain,
                         "client.example") == 0)  &&
                 (strcmp(server.inbox.data,
                         "Subject: loop\r\n\r\n.dot\r\nend\r\n") == 0) ),
               TEST,
               "a message crosses loopback intact",
               _suite);
}

/**
 * @brief The run's two OpenSSL-family contexts: a server presenting the PKI's
 *        certificate for localhost and 127.0.0.1, and a client trusting the
 *        PKI's CA alone and checking names.
 *
 * @param[out] _server  receives the server's context.
 * @param[out] _client  receives the client's context.
 * @return true when both are made; false, neither left to destroy, otherwise.
 */
static
bool
d_tests_smtp_contexts(
    struct dj_tls_context* _server,
    struct dj_tls_context* _client
)
{
    struct dj_tls_config server = { .verify_hostname = false };
    struct dj_tls_config client = { .verify_hostname = false };

    d_tls_config_init(&server,
                      D_TLS_ROLE_SERVER);
    d_tls_config_init(&client,
                      D_TLS_ROLE_CLIENT);
    server.certificate_file = dj_internal_pki.server_cert;
    server.private_key_file = dj_internal_pki.server_key;
    server.verify           = D_TLS_VERIFY_NONE;
    client.use_system_trust = false;
    client.ca_file          = dj_internal_pki.ca;
    client.verify           = D_TLS_VERIFY_REQUIRED;
    client.verify_hostname  = true;

    // the server's first, and only with it the client's
    if (d_tls_context_init(_server,
                           d_tls_engine_openssl(),
                           &server) != D_TLS_OK)
    {
        return false;
    }

    if (d_tls_context_init(_client,
                           d_tls_engine_openssl(),
                           &client) != D_TLS_OK)
    {
        d_tls_context_destroy(_server);

        return false;
    }

    return true;
}

/**
 * @brief One loopback session, by `_security` with the run's client context and
 *        `_name` to check, against a server that requires TLS and AUTH: in TLS
 *        from the first byte for implicit TLS, offering STARTTLS otherwise.
 *
 * @param[in,out] _server    the server.
 * @param[out]    _client    the client.
 * @param[in]     _contexts  the run's contexts, the server's first.
 * @param[in]     _security  the security asked.
 * @param[in]     _name      the name the client checks.
 * @return the client's result; D_SMTP_ERROR_TRANSPORT when the server cannot
 *         start.
 *
 * The server's outcome is left in `_server`, and the client's in `_client`.
 */
static
enum dj_smtp_error
d_tests_smtp_tls_round(
    struct dj_tests_smtp_server* _server,
    struct dj_smtp_client*       _client,
    const struct dj_tls_context* _contexts,
    enum dj_smtp_security        _security,
    const char*                  _name
)
{
    const bool                    implicit = (_security ==
                                              D_SMTP_SECURITY_TLS);
    struct dj_smtp_client_options options  = { .host = NULL };
    dj_thread_t                   thread   = {0};

    memset(&_server->inbox,
           0,
           sizeof(_server->inbox));
    d_smtp_server_config_init(&_server->config);
    _server->config.tls          = (implicit) ? NULL : &_contexts[0];
    _server->config.secure       = implicit;
    _server->config.require_tls  = true;
    _server->config.require_auth = true;
    _server->implicit            = (implicit) ? &_contexts[0] : NULL;

    // no server, nothing to talk to
    if (!d_tests_smtp_server_start(_server,
                                   &thread))
    {
        return D_SMTP_ERROR_TRANSPORT;
    }

    d_tests_smtp_options(&options,
                         _server->port,
                         _security,
                         &_contexts[1]);
    options.server_name = _name;

    const enum dj_smtp_error sent = d_tests_smtp_deliver(_client,
                                                         &options,
                                                         true,
                                                         "Subject: tls\r\n"
                                                         "\r\nsecret\r\n");

    d_tests_smtp_server_stop(_server,
                             thread);

    return sent;
}

/*
d_tests_smtp_loopback_tls
  Loopback, TLS.
  Tests the following:
  - STARTTLS checked against a name, then AUTH PLAIN, then delivery, to a
    server that requires both TLS and authentication
  - implicit TLS checked against an IP address
*/
bool
d_tests_smtp_loopback_tls(
    struct dj_test_suite* _suite
)
{
    const char* const           TEST        = "loopback (TLS)";
    struct dj_tests_smtp_server server      = { .implicit = NULL };
    struct dj_tls_context       contexts[2] = { { .engine = NULL } };
    struct dj_smtp_client       client      = { .utf8 = false };
    bool                        result      = true;

    if (!dj_internal_pki_made)
    {
        // nothing to run them on: the test is skipped, not passed
        (void)d_test_suite_skip(_suite,
                                "no TLS engine, or no certificates");

        return true;
    }

    if (!D_TESTS_NET_ASSERT(d_tests_smtp_contexts(&contexts[0],
                                                  &contexts[1]),
                            TEST,
                            "a server's context and a client's",
                            _suite))
    {
        return false;
    }

    d_smtp_client_init(&client);

    const enum dj_smtp_error starttls =
        d_tests_smtp_tls_round(&server,
                               &client,
                               contexts,
                               D_SMTP_SECURITY_STARTTLS,
                               "localhost");

    result =
        D_TESTS_NET_ASSERT(( (starttls == D_SMTP_OK)        &&
                             (server.result == D_SMTP_OK)   &&
                             (server.inbox.messages == 1u)  &&
                             (strcmp(server.inbox.user,
                                     "alice") == 0)         &&
                             (strcmp(server.inbox.data,
                                     "Subject: tls\r\n\r\nsecret\r\n") == 0) ),
                           TEST,
                           "STARTTLS, AUTH PLAIN and delivery",
                           _suite) && result;

    const enum dj_smtp_error implicit =
        d_tests_smtp_tls_round(&server,
                               &client,
                               contexts,
                               D_SMTP_SECURITY_TLS,
                               NULL);

    result = D_TESTS_NET_ASSERT( ( (implicit == D_SMTP_OK)       &&
                                   (server.result == D_SMTP_OK)  &&
                                   (server.inbox.messages == 1u) ),
                                 TEST,
                                 "implicit TLS checked against 127.0.0.1",
                                 _suite) && result;
    d_tls_context_destroy(&contexts[1]);
    d_tls_context_destroy(&contexts[0]);

    return result;
}

/*
d_tests_smtp_loopback_mismatch
  Loopback, wrong name.
  Tests the following:
  - a certificate that does not carry the expected name fails the
    handshake, by STARTTLS and in TLS from the first byte alike: TLS,
    VERIFY kept, the client closed, and the server's session failed with
    nothing delivered
*/
bool
d_tests_smtp_loopback_mismatch(
    struct dj_test_suite* _suite
)
{
    const char* const           TEST        = "loopback (wrong name)";
    struct dj_tests_smtp_server server      = { .implicit = NULL };
    struct dj_tls_context       contexts[2] = { { .engine = NULL } };
    struct dj_smtp_client       client      = { .utf8 = false };
    bool                        refused     = true;

    if (!dj_internal_pki_made)
    {
        // nothing to run them on: the test is skipped, not passed
        (void)d_test_suite_skip(_suite,
                                "no TLS engine, or no certificates");

        return true;
    }

    if (!D_TESTS_NET_ASSERT(d_tests_smtp_contexts(&contexts[0],
                                                  &contexts[1]),
                            TEST,
                            "a server's context and a client's",
                            _suite))
    {
        return false;
    }

    d_smtp_client_init(&client);

    // by STARTTLS, then in TLS from the first byte
    for (size_t i = 0; i < 2u; ++i)
    {
        const enum dj_smtp_error sent =
            d_tests_smtp_tls_round(&server,
                                   &client,
                                   contexts,
                                   (i == 1u) ? D_SMTP_SECURITY_TLS
                                             : D_SMTP_SECURITY_STARTTLS,
                                   "wrong.example");

        refused = ( (sent == D_SMTP_ERROR_TLS)                 &&
                    (client.tls_status == D_TLS_ERROR_VERIFY)  &&
                    (client.state == D_SMTP_CLIENT_CLOSED)     &&
                    (server.result != D_SMTP_OK)               &&
                    (server.inbox.messages == 0u)              &&
                    (refused) );
    }

    d_tls_context_destroy(&contexts[1]);
    d_tls_context_destroy(&contexts[0]);

    return D_TESTS_NET_ASSERT(refused,
                              TEST,
                              "a certificate for another name is refused",
                              _suite);
}

/*
d_tests_smtp_loopback_policy
  Loopback, TLS policy.
  Tests the following:
  - STARTTLS optional upgrades when the server offers it, then
    authenticates and delivers to a server that requires both
  - plaintext never upgrades, even with a context and the offer: the
    client will not send a secret in the clear, INSECURE, and nothing is
    delivered
*/
bool
d_tests_smtp_loopback_policy(
    struct dj_test_suite* _suite
)
{
    const char* const           TEST        = "loopback (TLS policy)";
    struct dj_tests_smtp_server server      = { .implicit = NULL };
    struct dj_tls_context       contexts[2] = { { .engine = NULL } };
    struct dj_smtp_client       client      = { .utf8 = false };
    bool                        result      = true;

    if (!dj_internal_pki_made)
    {
        // nothing to run them on: the test is skipped, not passed
        (void)d_test_suite_skip(_suite,
                                "no TLS engine, or no certificates");

        return true;
    }

    if (!D_TESTS_NET_ASSERT(d_tests_smtp_contexts(&contexts[0],
                                                  &contexts[1]),
                            TEST,
                            "a server's context and a client's",
                            _suite))
    {
        return false;
    }

    d_smtp_client_init(&client);

    const enum dj_smtp_error optional =
        d_tests_smtp_tls_round(&server,
                               &client,
                               contexts,
                               D_SMTP_SECURITY_STARTTLS_OPTIONAL,
                               "localhost");

    result = D_TESTS_NET_ASSERT( ( (optional == D_SMTP_OK)       &&
                                   (server.result == D_SMTP_OK)  &&
                                   (server.inbox.messages == 1u) ),
                                 TEST,
                                 "optional, and offered: upgraded",
                                 _suite) && result;

    const enum dj_smtp_error plain =
        d_tests_smtp_tls_round(&server,
                               &client,
                               contexts,
                               D_SMTP_SECURITY_NONE,
                               "localhost");

    result = D_TESTS_NET_ASSERT( ( (plain == D_SMTP_ERROR_INSECURE)  &&
                                   (!client.secure)                  &&
                                   (server.inbox.messages == 0u) ),
                                 TEST,
                                 "plaintext never upgrades: INSECURE",
                                 _suite) && result;
    d_tls_context_destroy(&contexts[1]);
    d_tls_context_destroy(&contexts[0]);

    return result;
}

/**
 * @brief Whether connect refuses `_options` as an invalid argument before
 *        opening anything, leaving the client closed.
 *
 * @param[in] _options  the options.
 * @return true if so; false otherwise.
 */
static
bool
d_tests_smtp_refused_connect(
    const struct dj_smtp_client_options* _options
)
{
    struct dj_smtp_client client = { .utf8 = false };

    d_smtp_client_init(&client);

    return ( (d_smtp_client_connect(&client,
                                    _options) ==
              D_SMTP_ERROR_INVALID_ARGUMENT)         &&
             (client.state == D_SMTP_CLIENT_CLOSED)  &&
             (!client.owns_tcp) );
}

// dj_tests_smtp_bad_options
//   struct: what one set of options connect must refuse differs in.
struct dj_tests_smtp_bad_options
{
    const char*                  host;
    unsigned int                 port;
    enum dj_smtp_security        security;
    const struct dj_tls_context* tls;
};

/**
 * @brief Every option connect refuses, one at a time: no host, an empty one,
 *        one too long; a port past 65535; a mode past TLS; modes that need TLS
 *        without a context, or with one never made; a server's context; and a
 *        context that checks names with only a malformed host to check.
 *
 * @param[in] _server  the server's context.
 * @param[in] _client  the client's context.
 * @return true when every one was refused; false otherwise.
 *
 * And no client, or no options.
 */
static
bool
d_tests_smtp_refused_options(
    const struct dj_tls_context* _server,
    const struct dj_tls_context* _client
)
{
    static char long_host[D_NET_HOST_MAX + 2u] =
        { 0 };

    const struct dj_tls_context            empty   = { .engine = NULL };
    const struct dj_tests_smtp_bad_options BAD[]   =
    {
        { NULL,         25u,    D_SMTP_SECURITY_NONE,              NULL    },
        { "",           25u,    D_SMTP_SECURITY_NONE,              NULL    },
        { long_host,    25u,    D_SMTP_SECURITY_NONE,              NULL    },
        { "127.0.0.1",  65536u, D_SMTP_SECURITY_NONE,              NULL    },
        { "127.0.0.1",  25u,    (enum dj_smtp_security)9,           NULL    },
        { "127.0.0.1",  25u,    D_SMTP_SECURITY_STARTTLS,          NULL    },
        { "127.0.0.1",  25u,    D_SMTP_SECURITY_TLS,               NULL    },
        { "127.0.0.1",  25u,    D_SMTP_SECURITY_TLS,               &empty  },
        { "127.0.0.1",  25u,    D_SMTP_SECURITY_STARTTLS,          _server },
        { "127.0.0.1",  25u,    D_SMTP_SECURITY_STARTTLS_OPTIONAL, _server },
        { "not a host", 25u,    D_SMTP_SECURITY_STARTTLS,          _client }
    };
    struct dj_smtp_client_options          options = { .host = NULL };
    bool                                   refused = true;

    memset(long_host,
           'a',
           D_NET_HOST_MAX + 1u);
    long_host[D_NET_HOST_MAX + 1u] = '\0';

    // each set, from the same good defaults
    for (size_t i = 0; i < sizeof(BAD) / sizeof(BAD[0]); ++i)
    {
        d_tests_smtp_options(&options,
                             BAD[i].port,
                             BAD[i].security,
                             BAD[i].tls);
        options.host = BAD[i].host;
        refused      = ( (d_tests_smtp_refused_connect(&options)) &&
                         (refused) );
    }

    return ( (refused)                             &&
             (d_tests_smtp_refused_connect(NULL))  &&
             (d_smtp_client_connect(NULL,
                                    &options) ==
              D_SMTP_ERROR_INVALID_ARGUMENT)       &&
             (d_smtp_client_connect(NULL,
                                    NULL) ==
              D_SMTP_ERROR_INVALID_ARGUMENT) );
}

/*
d_tests_smtp_connect_arguments
  Connect, arguments.
  Tests the following:
  - every bad option is refused before anything is opened, one at a time,
    and so are a NULL client and NULL options
  - a client that is not closed is out of sequence
*/
bool
d_tests_smtp_connect_arguments(
    struct dj_test_suite* _suite
)
{
    const char* const             TEST        =
        "d_smtp_client_connect (arguments)";
    struct dj_tests_net_toy       toys[2]     = { { .alerts = false } };
    struct dj_tls_context         contexts[2] = { { .engine = NULL } };
    struct dj_tests_net_peer*     peer        = d_tests_smtp_peer("220 x\r\n");
    struct dj_smtp_client_options options     = { .host = NULL };
    struct dj_smtp_client         client      = { .utf8 = false };
    bool                          result      = true;
    const bool                    made        =
        ( (peer) &&
          (d_tests_smtp_toy_pair(contexts,
                                 toys,
                                 true)) );

    if (!D_TESTS_NET_ASSERT(made,
                            TEST,
                            "a peer and two toy contexts",
                            _suite))
    {
        d_tests_net_peer_free(peer);

        return false;
    }

    d_smtp_client_init(&client);
    d_tests_smtp_options(&options,
                         25u,
                         D_SMTP_SECURITY_NONE,
                         NULL);
    result = D_TESTS_NET_ASSERT(d_tests_smtp_refused_options(&contexts[0],
                                                             &contexts[1]),
                                TEST,
                                "every bad option, before opening anything",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT(
                 ( (d_smtp_client_attach(&client,
                                         d_tests_net_peer_connection(peer,
                                                                     true),
                                         false) == D_SMTP_OK)               &&
                   (d_smtp_client_connect(&client,
                                          &options) == D_SMTP_ERROR_STATE)  &&
                   (client.state == D_SMTP_CLIENT_GREETING) ),
                 TEST,
                 "a client already attached is out of sequence",
                 _suite) && result;
    d_smtp_client_close(&client);
    d_tls_context_destroy(&contexts[1]);
    d_tls_context_destroy(&contexts[0]);
    d_tests_net_peer_free(peer);

    return result;
}

/**
 * @brief A port on 127.0.0.1 nothing listens on: one the system chose for a
 *        listener, which is then closed.
 *
 * @return the port; 0 when none could be had.
 */
static
unsigned int
d_tests_smtp_free_port(void)
{
    struct dj_tcp_listener listener = { .protocol = D_NET_PROTOCOL_TCP };
    struct dj_net_endpoint endpoint = { .port = 0 };
    unsigned int           port     = 0u;

    d_net_endpoint_init(&endpoint);
    memcpy(endpoint.host,
           "127.0.0.1",
           sizeof("127.0.0.1"));
    endpoint.protocol = D_NET_PROTOCOL_TCP;
    d_tcp_listener_init(&listener);

    // the port the system gave the listener, once it is gone
    if ( (d_tcp_listen(&listener,
                       &endpoint,
                       NULL) == D_NET_OK) &&
         (d_tcp_listener_local_endpoint(&listener,
                                        &endpoint)) )
    {
        port = endpoint.port;
    }

    d_tcp_listener_close(&listener);

    return port;
}

/**
 * @brief A client whose last session was refused, and whose TLS had failed,
 *        then connects where nothing listens: CONNECT, the refusal kept as the
 *        cause, and the earlier session's reply and status forgotten.
 *
 * @return true when it held; false otherwise.
 */
static
bool
d_tests_smtp_refused_port(void)
{
    struct dj_tests_net_peer*     peer      = d_tests_smtp_peer("554 no\r\n");
    struct dj_smtp_client_options options   = { .host = NULL };
    struct dj_smtp_client         client    = { .utf8 = false };
    bool                          forgotten = false;

    d_smtp_client_init(&client);
    d_tests_smtp_options(&options,
                         d_tests_smtp_free_port(),
                         D_SMTP_SECURITY_NONE,
                         NULL);

    // an earlier session's end, explained
    if ( (peer)                                      &&
         (options.port != 0u)                        &&
         (d_smtp_client_attach(&client,
                               d_tests_net_peer_connection(peer,
                                                           true),
                               false) == D_SMTP_OK)  &&
         (d_smtp_client_greeting(&client) == D_SMTP_ERROR_REJECTED) )
    {
        d_smtp_client_close(&client);
        client.tls_status = D_TLS_ERROR_VERIFY;
        forgotten = ( (d_smtp_client_connect(&client,
                                             &options) ==
                       D_SMTP_ERROR_CONNECT)                  &&
                      (client.reader.net_error ==
                       D_NET_ERROR_CONNECTION_REFUSED)        &&
                      (client.reply.code == 0u)               &&
                      (client.tls_status == D_TLS_OK)         &&
                      (client.state == D_SMTP_CLIENT_CLOSED)  &&
                      (!client.owns_tcp) );
    }

    d_tests_net_peer_free(peer);

    return forgotten;
}

/**
 * @brief One session against a plaintext server, by `_security` with a toy
 *        client context: STARTTLS required must fail closed, UNSUPPORTED, while
 *        STARTTLS optional goes on in plaintext and delivers.
 *
 * @param[in] _security  the security asked.
 * @param[in] _tls       the toy client's context.
 * @param[in] _expected  the result expected.
 * @return true when it held; false otherwise.
 */
static
bool
d_tests_smtp_policy_round(
    enum dj_smtp_security        _security,
    const struct dj_tls_context* _tls,
    enum dj_smtp_error           _expected
)
{
    struct dj_tests_smtp_server   server  = { .implicit = NULL };
    struct dj_smtp_client_options options = { .host = NULL };
    struct dj_smtp_client         client  = { .utf8 = false };
    dj_thread_t                   thread  = {0};

    d_smtp_server_config_init(&server.config);
    server.config.allow_insecure_auth = true;

    if (!d_tests_smtp_server_start(&server,
                                   &thread))
    {
        return false;
    }

    d_smtp_client_init(&client);
    d_tests_smtp_options(&options,
                         server.port,
                         _security,
                         _tls);

    const enum dj_smtp_error sent = d_tests_smtp_deliver(&client,
                                                         &options,
                                                         false,
                                                         "x\r\n");

    d_tests_smtp_server_stop(&server,
                             thread);

    return ( (sent == _expected)                     &&
             (client.state == D_SMTP_CLIENT_CLOSED)  &&
             (server.inbox.messages == ((sent == D_SMTP_OK) ? 1u
                                        : 0u))       &&
             (server.result == ((sent == D_SMTP_OK)
                                ? D_SMTP_OK
                                : D_SMTP_ERROR_CLOSED)) );
}

/**
 * @brief A server that answers a connection with 554 and nothing more: connect,
 *        by STARTTLS with `_tls`, must report REJECTED, the 554 kept and the
 *        client closed, before anything is made of STARTTLS.
 *
 * @param[in] _tls  the client's context.
 * @return true when it held; false otherwise.
 */
static
bool
d_tests_smtp_refused_greeting(
    const struct dj_tls_context* _tls
)
{
    struct dj_tests_smtp_server   server  = { .implicit = NULL };
    struct dj_smtp_client_options options = { .host = NULL };
    struct dj_smtp_client         client  = { .utf8 = false };
    dj_thread_t                   thread  = {0};

    d_smtp_server_config_init(&server.config);
    server.refusal = "554 5.3.2 Not now\r\n";

    if (!d_tests_smtp_server_start(&server,
                                   &thread))
    {
        return false;
    }

    d_smtp_client_init(&client);
    d_tests_smtp_options(&options,
                         server.port,
                         D_SMTP_SECURITY_STARTTLS,
                         _tls);

    const enum dj_smtp_error sent = d_tests_smtp_deliver(&client,
                                                         &options,
                                                         false,
                                                         "x\r\n");

    d_tests_smtp_server_stop(&server,
                             thread);

    return ( (sent == D_SMTP_ERROR_REJECTED)         &&
             (client.reply.code == 554u)             &&
             (client.state == D_SMTP_CLIENT_CLOSED)  &&
             (!client.owns_tcp) );
}

/*
d_tests_smtp_connect_failures
  Connect, failures.
  Tests the following:
  - a port nothing listens on: CONNECT, the refusal kept as the cause, and
    an earlier session's reply and TLS status forgotten
  - STARTTLS required but not offered fails closed: UNSUPPORTED, the
    client closed, and the server sees it hang up
  - STARTTLS optional and not offered goes on in plaintext, and delivers
  - a greeting refused is REJECTED, the client closed, whatever the mode
*/
bool
d_tests_smtp_connect_failures(
    struct dj_test_suite* _suite
)
{
    const char* const       TEST   = "d_smtp_client_connect (failures)";
    struct dj_tests_net_toy toy    = { .create_status = D_TLS_OK };
    struct dj_tls_context   tls    = { .engine = NULL };
    bool                    result = true;

    // without TCP there is no connect to fail; noted as skipped
    if (!d_tcp_available())
    {
        return D_TESTS_NET_ASSERT(true,
                                  TEST,
                                  "skipped: no TCP backend",
                                  _suite);
    }

    if (!D_TESTS_NET_ASSERT(d_tests_net_toy_context(&tls,
                                                    &toy,
                                                    D_TLS_ROLE_CLIENT,
                                                    true),
                            TEST,
                            "a toy client context",
                            _suite))
    {
        return false;
    }

    result = D_TESTS_NET_ASSERT(d_tests_smtp_refused_port(),
                                TEST,
                                "nothing listening: CONNECT, afresh",
                                _suite) && result;
    result =
        D_TESTS_NET_ASSERT(d_tests_smtp_policy_round(D_SMTP_SECURITY_STARTTLS,
                                                     &tls,
                                                     D_SMTP_ERROR_UNSUPPORTED),
                           TEST,
                           "STARTTLS required, not offered: fails closed",
                           _suite) && result;
    result = D_TESTS_NET_ASSERT(
                 d_tests_smtp_policy_round(D_SMTP_SECURITY_STARTTLS_OPTIONAL,
                                           &tls,
                                           D_SMTP_OK),
                 TEST,
                 "STARTTLS optional, not offered: plaintext",
                 _suite) && result;
    result = D_TESTS_NET_ASSERT(d_tests_smtp_refused_greeting(&tls),
                                TEST,
                                "a refused greeting: REJECTED, closed",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT( (toy.creates == 0),
                                 TEST,
                                 "no TLS session made for either",
                                 _suite) && result;
    d_tls_context_destroy(&tls);

    return result;
}

/**
 * @brief Whether connect takes `_options`, whatever then becomes of the
 *        connection, rather than refusing them; the client is closed after.
 *
 * @param[in] _options  the options.
 * @return true if so; false otherwise.
 */
static
bool
d_tests_smtp_taken(
    const struct dj_smtp_client_options* _options
)
{
    struct dj_smtp_client client = { .utf8 = false };

    d_smtp_client_init(&client);

    const enum dj_smtp_error result = d_smtp_client_connect(&client,
                                                            _options);

    d_smtp_client_close(&client);

    return (result != D_SMTP_ERROR_INVALID_ARGUMENT);
}

/**
 * @brief Whether connect takes four sets of options it might be thought to
 *        refuse: plaintext with a server's context, `_server`, which it
 *        ignores; STARTTLS optional with none; port 65535; and a host of
 *        D_NET_HOST_MAX characters, which no one can find.
 *
 * @param[in] _port    a port nothing listens on.
 * @param[in] _server  a server's context.
 * @return true if so; false otherwise.
 *
 * All but the third go to `_port`, where nothing listens.
 */
static
bool
d_tests_smtp_lenient(
    unsigned int                 _port,
    const struct dj_tls_context* _server
)
{
    static char longest[D_NET_HOST_MAX + 1u] = { 0 };

    struct dj_smtp_client_options options = { .host = NULL };

    memset(longest,
           'a',
           D_NET_HOST_MAX);
    d_tests_smtp_options(&options,
                         _port,
                         D_SMTP_SECURITY_NONE,
                         _server);

    const bool plain = d_tests_smtp_taken(&options);

    options.security = D_SMTP_SECURITY_STARTTLS_OPTIONAL;
    options.tls      = NULL;

    const bool optional = d_tests_smtp_taken(&options);

    options.port = 65535u;

    const bool highest = d_tests_smtp_taken(&options);

    options.port = _port;
    options.host = longest;

    return ( (plain)     &&
             (optional)  &&
             (highest)   &&
             (d_tests_smtp_taken(&options)) );
}

/**
 * @brief One session against a plaintext server that allows AUTH in the clear,
 *        from a client whose options allow it, or not: allowed, alice signs in
 *        and delivers; not, the client will not send her secret, INSECURE.
 *
 * @param[in] _allowed   whether the options allow AUTH in the clear.
 * @param[in] _expected  the result expected.
 * @return true when it held; false otherwise.
 */
static
bool
d_tests_smtp_insecure_round(
    bool               _allowed,
    enum dj_smtp_error _expected
)
{
    struct dj_tests_smtp_server   server  = { .implicit = NULL };
    struct dj_smtp_client_options options = { .host = NULL };
    struct dj_smtp_client         client  = { .utf8 = false };
    dj_thread_t                   thread  = {0};

    d_smtp_server_config_init(&server.config);
    server.config.allow_insecure_auth = true;

    if (!d_tests_smtp_server_start(&server,
                                   &thread))
    {
        return false;
    }

    d_smtp_client_init(&client);
    d_tests_smtp_options(&options,
                         server.port,
                         D_SMTP_SECURITY_NONE,
                         NULL);
    options.allow_insecure_auth = _allowed;

    const enum dj_smtp_error sent = d_tests_smtp_deliver(&client,
                                                         &options,
                                                         true,
                                                         "x\r\n");

    d_tests_smtp_server_stop(&server,
                             thread);

    return ( (sent == _expected) &&
             (server.inbox.messages == ((sent == D_SMTP_OK) ? 1u
                                        : 0u)) );
}

/**
 * @brief Whether `_options` hold d_smtp_client_options_init's defaults.
 *
 * @param[in] _options  the options.
 * @return true if so; false otherwise.
 */
static
bool
d_tests_smtp_defaults_are(
    const struct dj_smtp_client_options* _options
)
{
    return ( (_options->host == NULL)                                  &&
             (_options->port == 0u)                                    &&
             (_options->security == D_SMTP_SECURITY_STARTTLS)          &&
             (_options->tls == NULL)                                   &&
             (_options->server_name == NULL)                           &&
             (_options->helo_domain == NULL)                           &&
             (_options->connect_timeout_ms ==
              D_SMTP_CLIENT_CONNECT_TIMEOUT_MS)                        &&
             (_options->io_timeout_ms == D_SMTP_CLIENT_IO_TIMEOUT_MS)  &&
             (!_options->allow_insecure_auth) );
}

/*
d_tests_smtp_connect_options
  Connect, options.
  Tests the following:
  - the defaults: no host, the port by mode, STARTTLS required, no context
    or names, the D_SMTP_CLIENT_* timeouts, and no AUTH in the clear; NULL
    is ignored
  - a plaintext session takes a context, even a server's, and ignores it;
    STARTTLS optional needs none; 65535 is a port; and a host of
    D_NET_HOST_MAX characters is a host, which no one can find
  - AUTH goes in the clear only when the options allow it
*/
bool
d_tests_smtp_connect_options(
    struct dj_test_suite* _suite
)
{
    const char* const             TEST     = "d_smtp_client_connect (options)";
    struct dj_tests_net_toy       toy      = { .create_status = D_TLS_OK };
    struct dj_tls_context         server   = { .engine = NULL };
    struct dj_smtp_client_options defaults = { .host = "set" };
    const unsigned int            port     = d_tests_smtp_free_port();

    d_smtp_client_options_init(&defaults);
    d_smtp_client_options_init(NULL);

    bool result = D_TESTS_NET_ASSERT(d_tests_smtp_defaults_are(&defaults),
                                     TEST,
                                     "the defaults",
                                     _suite);

    // nowhere to connect to: the options cannot be tried
    if (port == 0u)
    {
        return ( (D_TESTS_NET_ASSERT(true,
                                     TEST,
                                     "skipped: no TCP backend",
                                     _suite)) &&
                 (result) );
    }

    if (!D_TESTS_NET_ASSERT(d_tests_net_toy_context(&server,
                                                    &toy,
                                                    D_TLS_ROLE_SERVER,
                                                    false),
                            TEST,
                            "a toy server context",
                            _suite))
    {
        return false;
    }

    result = D_TESTS_NET_ASSERT(d_tests_smtp_lenient(port,
                                                     &server),
                                TEST,
                                "a context ignored, none needed, the highest "
                                "port, the longest host",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT(
                 ( (d_tests_smtp_insecure_round(true,
                                                D_SMTP_OK)) &&
                   (d_tests_smtp_insecure_round(false,
                                                D_SMTP_ERROR_INSECURE)) ),
                 TEST,
                 "AUTH in the clear only when the options allow it",
                 _suite) && result;
    d_tls_context_destroy(&server);

    return result;
}

// dj_tests_smtp_placed
//   struct: a connection that knows only where it is: `local` is its local
// endpoint's host. Its reads and writes fail; identity never makes them.
struct dj_tests_smtp_placed
{
    struct dj_net_connection base;   // must stay first
    const char*             local;  // its address
};

/**
 * @brief Reading the placed connection, which is closed: nothing, and
 *        D_NET_ERROR_CLOSED.
 *
 * @param[in]  _connection  the placed connection.
 * @param[out] _buffer      receives nothing.
 * @param[in]  _size        how many bytes, at most.
 * @return nothing read, and D_NET_ERROR_CLOSED.
 */
static
struct dj_net_io_result
d_tests_smtp_placed_read(
    struct dj_net_connection* _connection,
    void*                     _buffer,
    size_t                    _size
)
{
    (void)_connection;
    (void)_buffer;
    (void)_size;

    return d_net_io_result_make(0u,
                                D_NET_ERROR_CLOSED);
}

/**
 * @brief Writing to the placed connection, which is closed: nothing, and
 *        D_NET_ERROR_CLOSED.
 *
 * @param[in] _connection  the placed connection.
 * @param[in] _data        the bytes.
 * @param[in] _size        how many.
 * @return nothing written, and D_NET_ERROR_CLOSED.
 */
static
struct dj_net_io_result
d_tests_smtp_placed_write(
    struct dj_net_connection* _connection,
    const void*               _data,
    size_t                    _size
)
{
    (void)_connection;
    (void)_data;
    (void)_size;

    return d_net_io_result_make(0u,
                                D_NET_ERROR_CLOSED);
}

/**
 * @brief Whether the placed connection is open: it says it always is.
 *
 * @param[in] _connection  the placed connection.
 * @return true, always.
 */
static
bool
d_tests_smtp_placed_open(
    const struct dj_net_connection* _connection
)
{
    (void)_connection;

    return true;
}

/**
 * @brief Closing the placed connection does nothing.
 *
 * @param[in,out] _connection  the connection.
 */
static
void
d_tests_smtp_placed_close(
    struct dj_net_connection* _connection
)
{
    (void)_connection;

    return;
}

/**
 * @brief The connection's address, on port 25.
 *
 * @param[in]  _connection  the placed connection.
 * @param[out] _out         receives the address.
 * @return true, always.
 */
static
bool
d_tests_smtp_placed_local(
    const struct dj_net_connection* _connection,
    struct dj_net_endpoint*         _out
)
{
    const struct dj_tests_smtp_placed* placed =
        (const struct dj_tests_smtp_placed*)_connection;

    (void)snprintf(_out->host,
                   sizeof(_out->host),
                   "%s",
                   placed->local);
    _out->port     = 25u;
    _out->protocol = D_NET_PROTOCOL_TCP;

    return true;
}

/*
PLACED_OPERATIONS
  The placed connection's table: the four required operations and its
local endpoint.
*/
static const struct dj_net_connection_vtable PLACED_OPERATIONS =
{
    d_tests_smtp_placed_read,
    d_tests_smtp_placed_write,
    d_tests_smtp_placed_open,
    d_tests_smtp_placed_close,
    NULL,
    NULL,
    d_tests_smtp_placed_local,
    NULL,
    NULL
};

/**
 * @brief This machine's name when it is fully qualified and valid in EHLO,
 *        which d_smtp_client_identity prefers to any address; "" otherwise.
 *
 * @param[out] _out       receives the text, terminated.
 * @param[in]  _capacity  the size of `_out`.
 */
static
void
d_tests_smtp_fqdn(
    char*  _out,
    size_t _capacity
)
{
    char name[D_SMTP_DOMAIN_MAX + 1u] = { 0 };

    _out[0] = '\0';

    // a name that is fully qualified, and valid as EHLO's argument
    if ( (d_tcp_host_name(name,
                          sizeof(name)) == D_NET_OK)  &&
         (strchr(name,
                 '.') != NULL)                        &&
         (d_smtp_domain_is_valid(name,
                                 strlen(name),
                                 false)) )
    {
        (void)snprintf(_out,
                       _capacity,
                       "%s",
                       name);
    }

    return;
}

/**
 * @brief The identity found for a connection placed at `_local` - or one that
 *        knows no address, for NULL - must be this machine's fully qualified
 *        name if it has one, and otherwise `_literal`, or UNSUPPORTED for NULL.
 *
 * @param[in] _local    the connection's local address; NULL for one that knows
 *                      none.
 * @param[in] _literal  the address literal expected without a name.
 * @return true when it is; false otherwise.
 */
static
bool
d_tests_smtp_identity_is(
    const char* _local,
    const char* _literal
)
{
    char fqdn[D_SMTP_DOMAIN_MAX + 1u] = { 0 };
    char text[D_SMTP_DOMAIN_MAX + 1u] = { 0 };

    struct dj_smtp_buffer       found  = { .data     = text,
                                          .capacity = sizeof(text),
                                          .length   = 0 };
    struct dj_tests_smtp_placed placed = { .local = _local };
    struct dj_tests_net_mock    mock   = { .input = NULL };
    const char*                 wanted = NULL;

    d_tests_smtp_fqdn(fqdn,
                      sizeof(fqdn));
    d_tests_net_mock_init(&mock,
                          true);
    (void)d_net_connection_init(&placed.base,
                                &PLACED_OPERATIONS);
    wanted = (fqdn[0] != '\0') ? fqdn : _literal;

    const enum dj_smtp_error result =
        d_smtp_client_identity((_local) ? &placed.base : &mock.base,
                               &found);

    return (wanted) ? ( (result == D_SMTP_OK) &&
                        (strcmp(text,
                                wanted) == 0) )
                    : ( (result == D_SMTP_ERROR_UNSUPPORTED) &&
                        (text[0] == '\0') );
}

/**
 * @brief A session connected without an identity says the one found for its end
 *        of the connection, 127.0.0.1, to the server.
 *
 * @return true when it was; false otherwise.
 */
static
bool
d_tests_smtp_identity_said(void)
{
    char fqdn[D_SMTP_DOMAIN_MAX + 1u] = { 0 };

    struct dj_tests_smtp_server   server  = { .implicit = NULL };
    struct dj_smtp_client_options options = { .host = NULL };
    struct dj_smtp_client         client  = { .utf8 = false };
    dj_thread_t                   thread  = {0};

    d_tests_smtp_fqdn(fqdn,
                      sizeof(fqdn));
    d_smtp_server_config_init(&server.config);

    if (!d_tests_smtp_server_start(&server,
                                   &thread))
    {
        return false;
    }

    d_smtp_client_init(&client);
    d_tests_smtp_options(&options,
                         server.port,
                         D_SMTP_SECURITY_NONE,
                         NULL);
    options.helo_domain = NULL;

    const enum dj_smtp_error sent = d_tests_smtp_deliver(&client,
                                                         &options,
                                                         false,
                                                         "x\r\n");

    d_tests_smtp_server_stop(&server,
                             thread);

    return ( (sent == D_SMTP_OK) &&
             (strcmp(server.inbox.domain,
                     (fqdn[0] != '\0') ? fqdn
                     : "[127.0.0.1]") == 0) );
}

/*
d_tests_smtp_identity
  Identity.
  Tests the following:
  - a fully qualified host name is preferred; failing it, an IPv4 address
    is "[a.b.c.d]" and an IPv6 one "[IPv6:...]"
  - a connection that knows no address, or one whose address makes no
    literal, leaves nothing to offer: UNSUPPORTED
  - a buffer too small is LINE_TOO_LONG, and NULL arguments are refused
  - connect without an identity says the one found to the server
*/
bool
d_tests_smtp_identity(
    struct dj_test_suite* _suite
)
{
    const char* const           TEST    = "d_smtp_client_identity";
    char                        tiny[4] = { 0 };
    struct dj_smtp_buffer       small   = { .data     = tiny,
                                           .capacity = sizeof(tiny),
                                           .length   = 0 };
    struct dj_tests_smtp_placed placed  = { .local = "192.0.2.7" };
    bool                        result  = true;

    (void)d_net_connection_init(&placed.base,
                                &PLACED_OPERATIONS);
    result =
        D_TESTS_NET_ASSERT(( (d_tests_smtp_identity_is("192.0.2.7",
                                                       "[192.0.2.7]"))       &&
                             (d_tests_smtp_identity_is("2001:db8::7",
                                                       "[IPv6:2001:db8::7]")) ),
                           TEST,
                           "the name, or else an address literal",
                           _suite) && result;
    result = D_TESTS_NET_ASSERT(( (d_tests_smtp_identity_is(NULL,
                                                            NULL))       &&
                                  (d_tests_smtp_identity_is("nowhere",
                                                            NULL)) ),
                                TEST,
                                "no address, or no literal of it: UNSUPPORTED",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT(( (d_smtp_client_identity(&placed.base,
                                                          &small) ==
                                   D_SMTP_ERROR_LINE_TOO_LONG)     &&
                                  (d_smtp_client_identity(NULL,
                                                          &small) ==
                                   D_SMTP_ERROR_INVALID_ARGUMENT)  &&
                                  (d_smtp_client_identity(&placed.base,
                                                          NULL) ==
                                   D_SMTP_ERROR_INVALID_ARGUMENT) ),
                                TEST,
                                "too small a buffer, and NULL arguments",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT( ( (!d_tcp_available()) ||
                                   (d_tests_smtp_identity_said()) ),
                                 TEST,
                                 "connect says the identity it found",
                                 _suite) && result;

    return result;
}
