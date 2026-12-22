/*******************************************************************************
* djinterp [net]                                        starttls_tests_openssl.c
*
* Tests of STARTTLS with the TLS kernel's OpenSSL-family engine.
*   A server thread and the test's own thread each hold one end of an
* AF_UNIX stream pair, adopted by tcp.c and owned by each side's session,
* and hold an SMTP-like conversation: a greeting, STARTTLS and its go-ahead,
* then one line each way under TLS. The certificates are net_tests_pki.c's,
* made once for the run by d_tests_starttls_openssl_setup; without the
* engine, or without them, the section skips these tests.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/net/c/starttls/starttls_tests_openssl.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.07
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./starttls_tests.h"  // the suite
// std
#include <ctype.h>   // tolower
#include <stdio.h>   // snprintf
#include <string.h>  // strcmp, strlen
// djinterp
#include "../../../../../../inc/djinterp/modules/net/c/tls/tls_openssl.h"  // the engine
#include "../net_tests_pki.h"  // certificates
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest
// posix
#include <pthread.h>  // pthread_create, pthread_join, pthread_t
#include <unistd.h>   // close, read, write


// dj_internal_pki, dj_internal_ready
//   variable: the run's certificates, and whether they and the engine are
// there to test with.
static struct dj_tests_net_pki dj_internal_pki;
static bool                    dj_internal_pki_made = false;
static bool                    dj_internal_ready    = false;

/*
d_tests_starttls_openssl_setup
  The engine first, then the certificates every test below uses.
*/
bool
d_tests_starttls_openssl_setup(void)
{
    dj_internal_pki_made = ( (d_tls_engine_openssl() != NULL) &&
                             (d_tests_net_pki_make(&dj_internal_pki)) );
    dj_internal_ready    = dj_internal_pki_made;

    return dj_internal_ready;
}

/*
d_tests_starttls_openssl_teardown
  Removes the certificates, if they were made.
*/
void
d_tests_starttls_openssl_teardown(void)
{
    // the suite's certificates go with it
    if (dj_internal_pki_made)
    {
        d_tests_net_pki_remove(&dj_internal_pki);
        dj_internal_pki_made = false;
    }

    dj_internal_ready = false;

    return;
}

// dj_tests_starttls_side
//   struct: what one context is made from: its role, whether it verifies its
// peer, the files it loads, each of which may be NULL, and its version
// floor, D_TLS_VERSION_NONE for the default.
struct dj_tests_starttls_side
{
    enum dj_starttls_role role;
    bool                  verify;
    const char*           ca_file;
    const char*           cert_file;
    const char*           key_file;
    enum dj_tls_version   min_version;
};

/**
 * @brief An OpenSSL-family context made from `_side`.
 *
 * @param[out] _out   receives the context.
 * @param[in]  _side  what the side presents and trusts.
 * @return true when made; false otherwise.
 *
 * Only the run's CA is trusted: the system store is left out, so a certificate
 * from anywhere else fails.
 */
static
bool
d_tests_starttls_context(
    struct dj_tls_context*               _out,
    const struct dj_tests_starttls_side* _side
)
{
    const bool           server = (_side->role == D_STARTTLS_ROLE_SERVER);
    struct dj_tls_config config = { .verify_hostname = false };

    d_tls_config_init(&config,
                      (server) ? D_TLS_ROLE_SERVER
                      : D_TLS_ROLE_CLIENT);
    config.use_system_trust = false;
    config.ca_file          = _side->ca_file;
    config.certificate_file = _side->cert_file;
    config.private_key_file = _side->key_file;
    config.verify           = (_side->verify) ? D_TLS_VERIFY_REQUIRED
                                              : D_TLS_VERIFY_NONE;
    config.verify_hostname  = ( (!server) &&
                                (_side->verify) );

    // a floor of its own, or the configured default
    if (_side->min_version != D_TLS_VERSION_NONE)
    {
        config.min_version = _side->min_version;
    }

    return (d_tls_context_init(_out,
                               d_tls_engine_openssl(),
                               &config) == D_TLS_OK);
}

/**
 * @brief A client that verifies against the run's CA.
 *
 * @return the side.
 */
static
struct dj_tests_starttls_side
d_tests_starttls_verifier(void)
{
    const struct dj_tests_starttls_side side =
    {
        .role        = D_STARTTLS_ROLE_CLIENT,
        .verify      = true,
        .ca_file     = dj_internal_pki.ca,
        .cert_file   = NULL,
        .key_file    = NULL,
        .min_version = D_TLS_VERSION_NONE
    };

    return side;
}

/**
 * @brief A server that presents `_cert_file` and `_key_file` and asks for no
 *        client certificate.
 *
 * @param[in] _cert_file  the certificate's path.
 * @param[in] _key_file   the key's path.
 * @return the side.
 */
static
struct dj_tests_starttls_side
d_tests_starttls_presenter(
    const char* _cert_file,
    const char* _key_file
)
{
    const struct dj_tests_starttls_side side =
    {
        .role        = D_STARTTLS_ROLE_SERVER,
        .verify      = false,
        .ca_file     = NULL,
        .cert_file   = _cert_file,
        .key_file    = _key_file,
        .min_version = D_TLS_VERSION_NONE
    };

    return side;
}

/**
 * @brief Whether `_text` contains `_word`, ignoring case; false for NULL text.
 *
 * @param[in] _text  the text; NULL is accepted.
 * @param[in] _word  the word.
 * @return true if so; false otherwise.
 */
static
bool
d_tests_starttls_mentions(
    const char* _text,
    const char* _word
)
{
    const size_t length = strlen(_word);

    // NULL mentions nothing
    if (!_text)
    {
        return false;
    }

    // every position the word could start at
    for (size_t at = 0; _text[at] != '\0'; ++at)
    {
        size_t i = 0;

        // as far as the text and the word agree, case aside
        while ( (i < length)             &&
                (_text[at + i] != '\0')  &&
                (tolower((unsigned char)_text[at + i]) ==
                 tolower((unsigned char)_word[i])) )
        {
            ++i;
        }

        // the whole word, here
        if (i == length)
        {
            return true;
        }
    }

    return false;
}

// dj_tests_starttls_server
//   struct: the server thread's orders, and what it saw.
struct dj_tests_starttls_server
{
    struct dj_tcp_connection     connection;  // its end; its session's
    int                          socket;      // that end's socket
    const struct dj_tls_context* tls;         // its context
    bool                         implicit;    // TLS from the first byte
    const char*                  go_ahead;    // sent as is after STARTTLS
    bool                         truncate;    // end without close_notify
    enum dj_starttls_error       upgrade;     // what its upgrade reported
    enum dj_starttls_error       read;        // what its secure read reported
    char                         line[128];   // the line that read returned
};

// dj_tests_starttls_client
//   struct: the client's orders, and what it saw.
struct dj_tests_starttls_client
{
    struct dj_tcp_connection     connection;       // its end; its session's
    int                          socket;           // that end's socket
    const struct dj_tls_context* tls;              // its context
    const char*                  server_name;      // whom it expects
    bool                         implicit;         // TLS from the first byte
    bool                         reject_leftover;  // fail, not discard
    size_t                       exact;            // go-ahead bytes; 0: line
    enum dj_starttls_error       upgrade;          // negotiation's outcome
    enum dj_starttls_error       reply;            // EHLO's answer, read
    enum dj_starttls_error       end;              // the read after it
    const char*                  detail;           // the session's detail
    size_t                       discarded;        // dropped at the switch
    unsigned int                 epoch;            // after the upgrade
};

/**
 * @brief Opens `_session` over a TCP connection adopting `_socket`, which the
 *        session then owns, with `_options`; on failure the connection is
 *        closed here.
 *
 * @param[out]    _session     the session.
 * @param[out]    _connection  the connection; closed on failure.
 * @param[in]     _socket      the socket.
 * @param[in,out] _options     the options.
 * @return true when open; false otherwise.
 */
static
bool
d_tests_starttls_session_on(
    struct dj_starttls_session* _session,
    struct dj_tcp_connection*   _connection,
    int                         _socket,
    struct dj_starttls_options* _options
)
{
    _options->owns_connection = true;

    if ( (d_tests_starttls_adopt(_connection,
                                 _socket)) &&
         (d_starttls_init(_session,
                          _options,
                          &_connection->base) == D_STARTTLS_OK) )
    {
        return true;
    }

    d_tcp_connection_close(_connection);

    return false;
}

/**
 * @brief The server thread: greets, waits for STARTTLS, sends the go-ahead it
 *        was given, and upgrades - or upgrades at once for implicit TLS - then
 *        reads a line, answers it, and closes, with close_notify unless told to
 *        truncate.
 *
 * @param[in,out] _argument  the server, as the thread was given it.
 * @return NULL, always.
 */
static
void*
d_tests_starttls_serve(
    void* _argument
)
{
    struct dj_tests_starttls_server* server  = _argument;
    struct dj_starttls_session       session =
    {
        .state = D_STARTTLS_STATE_CLOSED
    };
    struct dj_starttls_options       options =
        d_starttls_options_default(D_STARTTLS_ROLE_SERVER);
    const char*                      line    = NULL;
    size_t                           length  = 0;

    options.tls = server->tls;

    // no session over its end, nothing to serve
    if (!d_tests_starttls_session_on(&session,
                                     &server->connection,
                                     server->socket,
                                     &options))
    {
        return NULL;
    }

    // the plaintext exchange, unless TLS comes first
    if ( (server->implicit) ||
         ( (d_starttls_send_line(&session,
                                 "220 localhost ESMTP") == D_STARTTLS_OK)  &&
           (d_tests_starttls_line_is(&session,
                                     "STARTTLS"))                          &&
           (d_starttls_send(&session,
                            server->go_ahead,
                            strlen(server->go_ahead)) == D_STARTTLS_OK) ) )
    {
        server->upgrade = d_starttls_upgrade(&session);
    }

    // one line each way under TLS, then the end
    if (server->upgrade == D_STARTTLS_OK)
    {
        server->read = d_starttls_recv_line(&session,
                                            &line,
                                            &length);

        // a line under TLS is answered, and kept for the checks
        if (server->read == D_STARTTLS_OK)
        {
            (void)snprintf(server->line,
                           sizeof(server->line),
                           "%s",
                           line);
            (void)d_starttls_send_line(&session,
                                       "250 secure");
        }

        // a truncating server drops the link without close_notify
        if (!server->truncate)
        {
            (void)d_starttls_close(&session);
        }
    }

    d_starttls_destroy(&session);

    return NULL;
}

/**
 * @brief The client's secure half: sends a line, reads the answer, which must
 *        be "250 secure", and reads once more, which should find the server's
 *        close.
 *
 * @param[in,out] _client   the client.
 * @param[in,out] _session  the secure session.
 */
static
void
d_tests_starttls_exchange(
    struct dj_tests_starttls_client* _client,
    struct dj_starttls_session*      _session
)
{
    const char* line   = NULL;
    size_t      length = 0;

    _client->reply = d_starttls_send_line(_session,
                                          "EHLO secure");

    // each step only after the one before succeeded
    if (_client->reply == D_STARTTLS_OK)
    {
        _client->reply = d_starttls_recv_line(_session,
                                              &line,
                                              &length);
    }

    // an answer, but not the server's
    if ( (_client->reply == D_STARTTLS_OK) &&
         (strcmp(line,
                 "250 secure") != 0) )
    {
        _client->reply = D_STARTTLS_ERROR_PROTOCOL;
    }

    if (_client->reply == D_STARTTLS_OK)
    {
        _client->end = d_starttls_recv_line(_session,
                                            &line,
                                            &length);
    }

    return;
}

/**
 * @brief The client's side: reads the greeting and negotiates - or upgrades at
 *        once for implicit TLS - then, once secure, exchanges a line each way.
 *
 * @param[in,out] _client  the client.
 */
static
void
d_tests_starttls_converse(
    struct dj_tests_starttls_client* _client
)
{
    struct dj_starttls_session    session =
    {
        .state = D_STARTTLS_STATE_CLOSED
    };
    struct dj_tests_starttls_smtp smtp    =
    {
        .request_status = D_STARTTLS_OK,
        .exact          = _client->exact
    };
    struct dj_starttls_options    options =
        d_tests_starttls_options(D_STARTTLS_ROLE_CLIENT,
                                 D_STARTTLS_POLICY_REQUIRED,
                                 _client->tls);

    options.server_name     = _client->server_name;
    options.reject_leftover = _client->reject_leftover;

    if (!d_tests_starttls_session_on(&session,
                                     &_client->connection,
                                     _client->socket,
                                     &options))
    {
        return;
    }

    // implicit TLS from the first byte, or STARTTLS after the banner
    if (_client->implicit)
    {
        _client->upgrade = d_starttls_upgrade(&session);
    }
    else if (d_tests_starttls_line_is(&session,
                                      "220 localhost ESMTP"))
    {
        _client->upgrade =
            d_starttls_negotiate(&session,
                                 &dj_tests_starttls_smtp_negotiator,
                                 &smtp,
                                 true);
    }

    _client->epoch     = d_starttls_epoch(&session);
    _client->discarded = session.discarded;

    if (_client->upgrade == D_STARTTLS_OK)
    {
        d_tests_starttls_exchange(_client,
                                  &session);
    }

    _client->detail = d_starttls_detail(&session);
    (void)d_starttls_close(&session);
    d_starttls_destroy(&session);

    return;
}

/**
 * @brief Runs `_server` on a thread and `_client` on this one, over a fresh
 *        socket pair, and waits for the server to finish.
 *
 * @param[in,out] _client  the client.
 * @param[in,out] _server  the server.
 * @return true when the server finished; false when the pair or the thread
 *         could not be made.
 *
 * Every outcome starts out as D_TESTS_STARTTLS_UNREACHED.
 */
static
bool
d_tests_starttls_meet(
    struct dj_tests_starttls_client* _client,
    struct dj_tests_starttls_server* _server
)
{
    int       sockets[2] = { -1, -1 };
    pthread_t thread     = {0};

    _client->upgrade = D_TESTS_STARTTLS_UNREACHED;
    _client->reply   = D_TESTS_STARTTLS_UNREACHED;
    _client->end     = D_TESTS_STARTTLS_UNREACHED;
    _client->detail  = NULL;
    _server->upgrade = D_TESTS_STARTTLS_UNREACHED;
    _server->read    = D_TESTS_STARTTLS_UNREACHED;
    _server->line[0] = '\0';

    if (!d_tests_starttls_socket_pair(sockets))
    {
        return false;
    }

    _client->socket = sockets[0];
    _server->socket = sockets[1];

    // no server thread: both ends closed here
    if (pthread_create(&thread,
                       NULL,
                       d_tests_starttls_serve,
                       _server) != 0)
    {
        (void)close(sockets[0]);
        (void)close(sockets[1]);

        return false;
    }

    d_tests_starttls_converse(_client);

    return (pthread_join(thread,
                         NULL) == 0);
}

/**
 * @brief A client with `_client_tls` expecting `_server_name`, and a server
 *        with `_server_tls` that sends the go-ahead an honest server sends.
 *
 * @param[out] _client       the client.
 * @param[out] _server       the server.
 * @param[in]  _client_tls   the client's context.
 * @param[in]  _server_tls   the server's context.
 * @param[in]  _server_name  the name the client expects.
 */
static
void
d_tests_starttls_parties(
    struct dj_tests_starttls_client* _client,
    struct dj_tests_starttls_server* _server,
    const struct dj_tls_context*     _client_tls,
    const struct dj_tls_context*     _server_tls,
    const char*                      _server_name
)
{
    const struct dj_tests_starttls_client client =
    {
        .socket          = -1,
        .tls             = _client_tls,
        .server_name     = _server_name,
        .implicit        = false,
        .reject_leftover = true,
        .exact           = 0
    };
    const struct dj_tests_starttls_server server =
    {
        .socket   = -1,
        .tls      = _server_tls,
        .implicit = false,
        .go_ahead = "220 Go ahead\r\n",
        .truncate = false
    };

    *_client = client;
    *_server = server;

    return;
}

/**
 * @brief Whether both sides upgraded and exchanged their lines, and the client
 *        saw the server's close_notify.
 *
 * @param[in] _client  the client.
 * @param[in] _server  the server.
 * @return true if so; false otherwise.
 */
static
bool
d_tests_starttls_completed(
    const struct dj_tests_starttls_client* _client,
    const struct dj_tests_starttls_server* _server
)
{
    return ( (_client->upgrade == D_STARTTLS_OK)        &&
             (_client->epoch == 1)                      &&
             (_client->reply == D_STARTTLS_OK)          &&
             (_client->end == D_STARTTLS_ERROR_CLOSED)  &&
             (_server->upgrade == D_STARTTLS_OK)        &&
             (_server->read == D_STARTTLS_OK)           &&
             (strcmp(_server->line,
                     "EHLO secure") == 0) );
}

/**
 * @brief A client verifying against the run's CA, and a server presenting
 *        `_cert_file` and `_key_file` with the floor `_min_version`
 *        (D_TLS_VERSION_NONE for the default); both or neither are made.
 *
 * @param[out] _client_tls   receives the client's context.
 * @param[out] _server_tls   receives the server's context.
 * @param[in]  _cert_file    the certificate's path.
 * @param[in]  _key_file     the key's path.
 * @param[in]  _min_version  the floor; D_TLS_VERSION_NONE for the default.
 * @return true when both are made; false, neither left, otherwise.
 */
static
bool
d_tests_starttls_pair_of(
    struct dj_tls_context* _client_tls,
    struct dj_tls_context* _server_tls,
    const char*            _cert_file,
    const char*            _key_file,
    enum dj_tls_version    _min_version
)
{
    const struct dj_tests_starttls_side verifier = d_tests_starttls_verifier();
    struct dj_tests_starttls_side       server   =
        d_tests_starttls_presenter(_cert_file,
                                   _key_file);

    server.min_version = _min_version;

    if ( (!dj_internal_ready) ||
         (!d_tests_starttls_context(_client_tls,
                                    &verifier)) )
    {
        return false;
    }

    // half a pair is no pair
    if (!d_tests_starttls_context(_server_tls,
                                  &server))
    {
        d_tls_context_destroy(_client_tls);

        return false;
    }

    return true;
}

/**
 * @brief One conversation between the usual pair of contexts, the server
 *        presenting `_cert_file` and `_key_file` and the client expecting
 *        `_server_name`; `_client` and `_server` receive what each saw.
 *
 * @param[out] _client       the client; its outcome kept.
 * @param[out] _server       the server; its outcome kept.
 * @param[in]  _cert_file    the certificate's path.
 * @param[in]  _key_file     the key's path.
 * @param[in]  _server_name  the name the client expects.
 * @return true when they met; false when the contexts or the meeting could not
 *         be set up.
 */
static
bool
d_tests_starttls_conversation(
    struct dj_tests_starttls_client* _client,
    struct dj_tests_starttls_server* _server,
    const char*                      _cert_file,
    const char*                      _key_file,
    const char*                      _server_name
)
{
    struct dj_tls_context client_tls = { .engine = NULL };
    struct dj_tls_context server_tls = { .engine = NULL };

    if (!d_tests_starttls_pair_of(&client_tls,
                                  &server_tls,
                                  _cert_file,
                                  _key_file,
                                  D_TLS_VERSION_NONE))
    {
        return false;
    }

    d_tests_starttls_parties(_client,
                             _server,
                             &client_tls,
                             &server_tls,
                             _server_name);

    const bool met = d_tests_starttls_meet(_client,
                                           _server);

    d_tls_context_destroy(&client_tls);
    d_tls_context_destroy(&server_tls);

    return met;
}

/*
d_tests_starttls_openssl_starttls
  OpenSSL STARTTLS.
  Tests the following:
  - a greeting, STARTTLS, and the go-ahead in plaintext; then a verified
    handshake for localhost, and a line each way under TLS
  - the server's close_notify reaches the client as an orderly close
*/
bool
d_tests_starttls_openssl_starttls(
    struct dj_test_suite* _suite
)
{
    const char* const               TEST   = "OpenSSL STARTTLS";
    struct dj_tests_starttls_client client = { .socket = -1 };
    struct dj_tests_starttls_server server = { .socket = -1 };

    const bool met = d_tests_starttls_conversation(&client,
                                                   &server,
                                                   dj_internal_pki.server_cert,
                                                   dj_internal_pki.server_key,
                                                   "localhost");

    return D_TESTS_NET_ASSERT( (met) &&
                               (d_tests_starttls_completed(&client,
                                                           &server)),
                               TEST,
                               "upgraded, verified, a line each way, closed",
                               _suite);
}

/*
d_tests_starttls_openssl_implicit
  OpenSSL implicit TLS.
  Tests the following:
  - implicit TLS: both sides upgrade first thing
  - an IP literal is verified against the certificate's addresses
  - a server whose floor is TLS 1.3 still meets a default client
*/
bool
d_tests_starttls_openssl_implicit(
    struct dj_test_suite* _suite
)
{
    const char* const               TEST       = "OpenSSL implicit TLS";
    struct dj_tls_context           client_tls = { .engine = NULL };
    struct dj_tls_context           server_tls = { .engine = NULL };
    struct dj_tests_starttls_client client     = { .socket = -1 };
    struct dj_tests_starttls_server server     = { .socket = -1 };
    bool                            met        = false;

    if (d_tests_starttls_pair_of(&client_tls,
                                 &server_tls,
                                 dj_internal_pki.server_cert,
                                 dj_internal_pki.server_key,
                                 D_TLS_VERSION_TLS1_3))
    {
        d_tests_starttls_parties(&client,
                                 &server,
                                 &client_tls,
                                 &server_tls,
                                 "127.0.0.1");
        client.implicit = true;
        server.implicit = true;
        met             = d_tests_starttls_meet(&client,
                                                &server);
        d_tls_context_destroy(&client_tls);
        d_tls_context_destroy(&server_tls);
    }

    return D_TESTS_NET_ASSERT( (met) &&
                               (d_tests_starttls_completed(&client,
                                                           &server)),
                               TEST,
                               "implicit TLS to 127.0.0.1 at a 1.3 floor",
                               _suite);
}

/**
 * @brief A conversation in which the client must refuse the server's
 *        certificate: true if the client reports D_STARTTLS_ERROR_VERIFY with a
 *        detail that mentions `_word`, at epoch 0, and the server's upgrade
 *        fails too.
 *
 * @param[in] _cert_file    the certificate's path.
 * @param[in] _key_file     the key's path.
 * @param[in] _server_name  the name the client expects.
 * @param[in] _word         the word the detail must mention.
 * @return true when the client refused as it should; false otherwise.
 */
static
bool
d_tests_starttls_refuses(
    const char* _cert_file,
    const char* _key_file,
    const char* _server_name,
    const char* _word
)
{
    struct dj_tests_starttls_client client = { .socket = -1 };
    struct dj_tests_starttls_server server = { .socket = -1 };

    return ( (d_tests_starttls_conversation(&client,
                                            &server,
                                            _cert_file,
                                            _key_file,
                                            _server_name))  &&
             (client.upgrade == D_STARTTLS_ERROR_VERIFY)    &&
             (client.epoch == 0)                            &&
             (d_tests_starttls_mentions(client.detail,
                                        _word))             &&
             (server.upgrade != D_STARTTLS_OK)              &&
             (server.upgrade != D_TESTS_STARTTLS_UNREACHED) );
}

/*
d_tests_starttls_openssl_verify
  OpenSSL verification.
  Tests the following:
  - a certificate for another name, from an untrusted CA, or expired, is
    refused with D_STARTTLS_ERROR_VERIFY and the reason as its detail; so is
    an IP literal the certificate does not carry
*/
bool
d_tests_starttls_openssl_verify(
    struct dj_test_suite* _suite
)
{
    const char* const TEST   = "OpenSSL verification";
    bool              result = true;

    const bool named   = d_tests_starttls_refuses(dj_internal_pki.server_cert,
                                                  dj_internal_pki.server_key,
                                                  "wrong.example",
                                                  "mismatch");
    const bool rogue   = d_tests_starttls_refuses(dj_internal_pki.rogue_cert,
                                                  dj_internal_pki.rogue_key,
                                                  "localhost",
                                                  "issuer");
    const bool expired = d_tests_starttls_refuses(dj_internal_pki.expired_cert,
                                                  dj_internal_pki.expired_key,
                                                  "localhost",
                                                  "expired");
    const bool address = d_tests_starttls_refuses(dj_internal_pki.server_cert,
                                                  dj_internal_pki.server_key,
                                                  "127.0.0.2",
                                                  "mismatch");

    result = D_TESTS_NET_ASSERT(named,
                                TEST,
                                "a certificate for another name",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT(rogue,
                                TEST,
                                "a certificate from an untrusted CA",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT(expired,
                                TEST,
                                "an expired certificate",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT(address,
                                TEST,
                                "an IP address the certificate lacks",
                                _suite) && result;

    return result;
}

/*
d_tests_starttls_openssl_unverified
  OpenSSL unverified.
  Tests the following:
  - a client that does not verify, and names no server, accepts a
    certificate from an untrusted CA
*/
bool
d_tests_starttls_openssl_unverified(
    struct dj_test_suite* _suite
)
{
    const char* const                   TEST       = "OpenSSL unverified";
    const struct dj_tests_starttls_side trusting   =
    {
        .role        = D_STARTTLS_ROLE_CLIENT,
        .verify      = false,
        .ca_file     = NULL,
        .cert_file   = NULL,
        .key_file    = NULL,
        .min_version = D_TLS_VERSION_NONE
    };
    const struct dj_tests_starttls_side rogue      =
        d_tests_starttls_presenter(dj_internal_pki.rogue_cert,
                                   dj_internal_pki.rogue_key);
    struct dj_tls_context               client_tls = { .engine = NULL };
    struct dj_tls_context               server_tls = { .engine = NULL };
    struct dj_tests_starttls_client     client     = { .socket = -1 };
    struct dj_tests_starttls_server     server     = { .socket = -1 };
    bool                                accepted   = false;

    if ( (dj_internal_ready)                    &&
         (d_tests_starttls_context(&client_tls,
                                   &trusting))  &&
         (d_tests_starttls_context(&server_tls,
                                   &rogue)) )
    {
        d_tests_starttls_parties(&client,
                                 &server,
                                 &client_tls,
                                 &server_tls,
                                 NULL);
        accepted = ( (d_tests_starttls_meet(&client,
                                            &server)) &&
                     (d_tests_starttls_completed(&client,
                                                 &server)) );
    }

    d_tls_context_destroy(&client_tls);
    d_tls_context_destroy(&server_tls);

    return D_TESTS_NET_ASSERT(accepted,
                              TEST,
                              "a client that does not verify accepts it",
                              _suite);
}

/*
d_tests_starttls_openssl_truncation
  OpenSSL truncation.
  Tests the following:
  - a server that ends without close_notify leaves the client with a fatal
    D_STARTTLS_ERROR_TRUNCATED, after the data that did arrive
*/
bool
d_tests_starttls_openssl_truncation(
    struct dj_test_suite* _suite
)
{
    const char* const               TEST       = "OpenSSL truncation";
    struct dj_tls_context           client_tls = { .engine = NULL };
    struct dj_tls_context           server_tls = { .engine = NULL };
    struct dj_tests_starttls_client client     = { .socket = -1 };
    struct dj_tests_starttls_server server     = { .socket = -1 };
    bool                            met        = false;

    if (d_tests_starttls_pair_of(&client_tls,
                                 &server_tls,
                                 dj_internal_pki.server_cert,
                                 dj_internal_pki.server_key,
                                 D_TLS_VERSION_NONE))
    {
        d_tests_starttls_parties(&client,
                                 &server,
                                 &client_tls,
                                 &server_tls,
                                 "localhost");
        server.truncate = true;
        met             = d_tests_starttls_meet(&client,
                                                &server);
        d_tls_context_destroy(&client_tls);
        d_tls_context_destroy(&server_tls);
    }

    return D_TESTS_NET_ASSERT( (met)                                       &&
                               (client.upgrade == D_STARTTLS_OK)           &&
                               (client.reply == D_STARTTLS_OK)             &&
                               (client.end == D_STARTTLS_ERROR_TRUNCATED)  &&
                               (server.read == D_STARTTLS_OK),
                               TEST,
                               "an end without close_notify is truncation",
                               _suite);
}

/**
 * @brief A conversation with a server that appends plaintext to its go-ahead;
 *        the client reads the go-ahead as a line, or as exactly its bytes when
 *        `_exact`, and refuses or drops what follows as `_reject` says.
 *
 * @param[in,out] _client  the client.
 * @param[in,out] _server  the server.
 * @param[in]     _exact   whether the client reads the go-ahead by its exact
 *                         bytes, not as a line.
 * @param[in]     _reject  whether the client refuses what follows it.
 * @return true when they met; false otherwise.
 */
static
bool
d_tests_starttls_injected(
    struct dj_tests_starttls_client* _client,
    struct dj_tests_starttls_server* _server,
    bool                             _exact,
    bool                             _reject
)
{
    struct dj_tls_context client_tls = { .engine = NULL };
    struct dj_tls_context server_tls = { .engine = NULL };
    bool                  met        = false;

    if (d_tests_starttls_pair_of(&client_tls,
                                 &server_tls,
                                 dj_internal_pki.server_cert,
                                 dj_internal_pki.server_key,
                                 D_TLS_VERSION_NONE))
    {
        d_tests_starttls_parties(_client,
                                 _server,
                                 &client_tls,
                                 &server_tls,
                                 "localhost");
        _server->go_ahead        = "220 Go ahead\r\n250 injected\r\n";
        _client->exact           = (_exact) ? 14 : 0;
        _client->reject_leftover = _reject;
        met                      = d_tests_starttls_meet(_client,
                                                         _server);
        d_tls_context_destroy(&client_tls);
        d_tls_context_destroy(&server_tls);
    }

    return met;
}

/*
d_tests_starttls_openssl_injection
  OpenSSL injection.
  Tests the following:
  - a server that appends plaintext to its go-ahead is refused with
    D_STARTTLS_ERROR_INJECTION, whether the client's reply read buffered it
    or it still waits in the socket, which tcp.c counts
  - with reject_leftover off, the client drops it, counts it, and completes
    the handshake
*/
bool
d_tests_starttls_openssl_injection(
    struct dj_test_suite* _suite
)
{
    const char* const               TEST   = "OpenSSL injection";
    struct dj_tests_starttls_client client = { .socket = -1 };
    struct dj_tests_starttls_server server = { .socket = -1 };
    bool                            result = true;

    const bool buffered = ( (d_tests_starttls_injected(&client,
                                                       &server,
                                                       false,
                                                       true))               &&
                            (client.upgrade == D_STARTTLS_ERROR_INJECTION)  &&
                            (server.upgrade != D_STARTTLS_OK) );
    const bool waiting  = ( (d_tests_starttls_injected(&client,
                                                       &server,
                                                       true,
                                                       true))               &&
                            (client.upgrade == D_STARTTLS_ERROR_INJECTION)  &&
                            (server.upgrade != D_STARTTLS_OK) );
    const bool dropped  = ( (d_tests_starttls_injected(&client,
                                                       &server,
                                                       true,
                                                       false))     &&
                            (d_tests_starttls_completed(&client,
                                                        &server))  &&
                            (client.discarded == 14) );

    result = D_TESTS_NET_ASSERT(buffered,
                                TEST,
                                "appended plaintext, buffered, is refused",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT(waiting,
                                TEST,
                                "appended plaintext in the socket too",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT(dropped,
                                TEST,
                                "or dropped and counted when allowed",
                                _suite) && result;

    return result;
}

/**
 * @brief As the peer, reads `_socket` until it ends, keeping the first bytes in
 *        `_out`; false if a read fails or times out instead.
 *
 * @param[in]  _socket    the socket.
 * @param[out] _out       receives the first bytes, terminated.
 * @param[in]  _capacity  the size of `_out`.
 * @return true when the stream ended; false when a read failed or timed out.
 */
static
bool
d_tests_starttls_read_to_end(
    int    _socket,
    char*  _out,
    size_t _capacity
)
{
    size_t kept       = 0;
    char   chunk[256] = { 0 };

    // until the end of the stream
    for (;;)
    {
        const ssize_t count = read(_socket,
                                   chunk,
                                   sizeof(chunk));

        // the stream ended: what came is the whole of it
        if (count == 0)
        {
            _out[kept] = '\0';

            return true;
        }

        if (count < 0)
        {
            return false;
        }

        for (ssize_t i = 0;
             ( (i < count)              &&
               ((kept + 1) < _capacity) );
             ++i)
        {
            _out[kept++] = chunk[i];
        }
    }
}

/**
 * @brief Plays a client that pipelines a command after STARTTLS against
 *        `_server`, reading everything the server sends until it hangs up into
 *        `_heard`.
 *
 * @param[in,out] _server    the server.
 * @param[out]    _heard     receives what the server sent, terminated.
 * @param[in]     _capacity  the size of `_heard`.
 * @return true when played; false otherwise.
 */
static
bool
d_tests_starttls_attack(
    struct dj_tests_starttls_server* _server,
    char*                            _heard,
    size_t                           _capacity
)
{
    const char* const attack     = "STARTTLS\r\nMAIL FROM:<evil>\r\n";
    int               sockets[2] = { -1, -1 };
    pthread_t         thread     = {0};
    bool              played     = false;

    if (!d_tests_starttls_socket_pair(sockets))
    {
        return false;
    }

    _server->socket = sockets[1];

    if (pthread_create(&thread,
                       NULL,
                       d_tests_starttls_serve,
                       _server) == 0)
    {
        played = ( (write(sockets[0],
                          attack,
                          strlen(attack)) == (ssize_t)strlen(attack)) &&
                   (d_tests_starttls_read_to_end(sockets[0],
                                                 _heard,
                                                 _capacity)) );
        played = ( (pthread_join(thread,
                                 NULL) == 0) &&
                   (played) );
    }
    else
    {
        (void)close(sockets[1]);
    }

    (void)close(sockets[0]);

    return played;
}

/*
d_tests_starttls_openssl_pipelined
  OpenSSL pipelined command.
  Tests the following:
  - a server refuses a command pipelined after STARTTLS, the injection of
    CVE-2011-0411, after sending its go-ahead and nothing more
*/
bool
d_tests_starttls_openssl_pipelined(
    struct dj_test_suite* _suite
)
{
    const char* const               TEST       = "OpenSSL pipelined command";
    struct dj_tls_context           client_tls = { .engine = NULL };
    struct dj_tls_context           server_tls = { .engine = NULL };
    struct dj_tests_starttls_client client     = { .socket = -1 };
    struct dj_tests_starttls_server server     = { .socket = -1 };
    char                            heard[256] = { 0 };
    bool                            refused    = false;

    if (d_tests_starttls_pair_of(&client_tls,
                                 &server_tls,
                                 dj_internal_pki.server_cert,
                                 dj_internal_pki.server_key,
                                 D_TLS_VERSION_NONE))
    {
        d_tests_starttls_parties(&client,
                                 &server,
                                 &client_tls,
                                 &server_tls,
                                 "localhost");
        server.upgrade = D_TESTS_STARTTLS_UNREACHED;
        refused        = ( (d_tests_starttls_attack(&server,
                                                    heard,
                                                    sizeof(heard)))  &&
                           (strcmp(heard,
                                   "220 localhost ESMTP\r\n"
                                   "220 Go ahead\r\n") == 0)         &&
                           (server.upgrade == D_STARTTLS_ERROR_INJECTION) );
        d_tls_context_destroy(&client_tls);
        d_tls_context_destroy(&server_tls);
    }

    return D_TESTS_NET_ASSERT(refused,
                              TEST,
                              "a server refuses a pipelined command",
                              _suite);
}

/**
 * @brief A server that verifies its clients against the run's CA, and two
 *        clients: one presenting the run's client certificate, one presenting
 *        none.
 *
 * @param[out] _server_tls    receives the server's context.
 * @param[out] _holder_tls    receives the client's that presents a certificate.
 * @param[out] _stranger_tls  receives the client's that presents none.
 * @return true when all three are made; false, none left, otherwise.
 */
static
bool
d_tests_starttls_demanding(
    struct dj_tls_context* _server_tls,
    struct dj_tls_context* _holder_tls,
    struct dj_tls_context* _stranger_tls
)
{
    const struct dj_tests_starttls_side strict   =
    {
        .role        = D_STARTTLS_ROLE_SERVER,
        .verify      = true,
        .ca_file     = dj_internal_pki.ca,
        .cert_file   = dj_internal_pki.server_cert,
        .key_file    = dj_internal_pki.server_key,
        .min_version = D_TLS_VERSION_NONE
    };
    const struct dj_tests_starttls_side holder   =
    {
        .role        = D_STARTTLS_ROLE_CLIENT,
        .verify      = true,
        .ca_file     = dj_internal_pki.ca,
        .cert_file   = dj_internal_pki.client_cert,
        .key_file    = dj_internal_pki.client_key,
        .min_version = D_TLS_VERSION_NONE
    };
    const struct dj_tests_starttls_side stranger = d_tests_starttls_verifier();

    const bool made = ( (dj_internal_ready)                  &&
                        (d_tests_starttls_context(_server_tls,
                                                  &strict))  &&
                        (d_tests_starttls_context(_holder_tls,
                                                  &holder))  &&
                        (d_tests_starttls_context(_stranger_tls,
                                                  &stranger)) );

    // a context made before one that failed is not left behind
    if (!made)
    {
        d_tls_context_destroy(_server_tls);
        d_tls_context_destroy(_holder_tls);
        d_tls_context_destroy(_stranger_tls);
    }

    return made;
}

/*
d_tests_starttls_openssl_client_cert
  OpenSSL client certificates.
  Tests the following:
  - a verifying server accepts a client certificate from the run's CA
  - and fails a client that presents none, which then cannot use the
    connection either
*/
bool
d_tests_starttls_openssl_client_cert(
    struct dj_test_suite* _suite
)
{
    const char* const     TEST         = "OpenSSL client certificates";
    struct dj_tls_context strict_tls   = { .engine = NULL };
    struct dj_tls_context holder_tls   = { .engine = NULL };
    struct dj_tls_context stranger_tls = { .engine = NULL };

    struct dj_tests_starttls_client client      = { .socket = -1 };
    struct dj_tests_starttls_server server      = { .socket = -1 };
    bool                            accepted    = false;
    bool                            turned_away = false;
    bool                            result      = true;

    if (d_tests_starttls_demanding(&strict_tls,
                                   &holder_tls,
                                   &stranger_tls))
    {
        d_tests_starttls_parties(&client,
                                 &server,
                                 &holder_tls,
                                 &strict_tls,
                                 "localhost");
        accepted = ( (d_tests_starttls_meet(&client,
                                            &server)) &&
                     (d_tests_starttls_completed(&client,
                                                 &server)) );
        d_tests_starttls_parties(&client,
                                 &server,
                                 &stranger_tls,
                                 &strict_tls,
                                 "localhost");
        turned_away =
            ( (d_tests_starttls_meet(&client,
                                     &server))                &&
              (server.upgrade != D_STARTTLS_OK)               &&
              (server.upgrade != D_TESTS_STARTTLS_UNREACHED)  &&
              ( (client.upgrade != D_STARTTLS_OK) ||
                (client.reply != D_STARTTLS_OK) ) );
        d_tls_context_destroy(&strict_tls);
        d_tls_context_destroy(&holder_tls);
        d_tls_context_destroy(&stranger_tls);
    }

    result = D_TESTS_NET_ASSERT(accepted,
                                TEST,
                                "a client certificate from the CA is taken",
                                _suite) && result;
    result = D_TESTS_NET_ASSERT(turned_away,
                                TEST,
                                "a client without one is turned away",
                                _suite) && result;

    return result;
}
