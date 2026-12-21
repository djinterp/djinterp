/*******************************************************************************
* djinterp [net]                                                    smtp_tests.h
*
* djinterp SMTP kernel tests, in DTest's C face.
*   Declarations for the tests of the C SMTP kernel: the protocol
* vocabulary (smtp_tests_common.c); the line reader, and client and server
* sessions, scripted over net_tests_peer.h's peer (smtp_tests_reader.c,
* _client.c and _server.c); STARTTLS on both sides, and how it fails, with
* the same file's toy engine (smtp_tests_tls.c); live sessions over
* loopback TCP, in plaintext and with the OpenSSL-family engine
* (smtp_tests_loopback.c); what they share (smtp_tests_support.c);
* and the section (smtp_tests.c).
*   The loopback tests need a TCP backend, and the TLS ones the engine and
* the certificates net_tests_pki.c makes; without them they pass as skipped.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/net/c/smtp/smtp_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.26
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SUPPORT
    -------
    1.  Types
         1.  dj_tests_smtp_case
         2.  dj_tests_smtp_inbox
    2.  Helpers
2.  TESTS
    -----
    1.  Vocabulary
    2.  The line reader
    3.  Client sessions
    4.  Server sessions
    5.  STARTTLS
    6.  Over loopback TCP
    7.  The section
*/

#ifndef DJINTERP_NET_SMTP_SMTP_TESTS_H
#define DJINTERP_NET_SMTP_SMTP_TESTS_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../../../../../../inc/djinterp/modules/net/c/smtp/smtp.h"  // the kernel
#include "../net_tests_peer.h"  // peer, toy engine
#include "../net_tests_assert.h"  // asserts
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  SUPPORT
//==============================================================================

// 1.1    Types
//------------------------------------------------------------------------------
// 1.1.1
// dj_tests_smtp_case
//   struct: a named test, as the section's table lists it.
struct dj_tests_smtp_case
{
    const char* name;
    bool        (*run)(struct dj_test_suite* _suite);
};

// 1.1.2
// dj_tests_smtp_inbox
//   struct: what the test handlers of a server saw: the messages delivered,
// the last one's recipients, sender, authenticated user and data.
struct dj_tests_smtp_inbox
{
    size_t messages;
    size_t recipients;
    char   sender[256];
    char   user[64];
    char   domain[256];
    char   data[4096];
};

// 1.2    Helpers
//------------------------------------------------------------------------------
// peers - a scripted peer that says `_script` at once and hangs up after
// it; and whether a peer's output is exactly `_expected`'s text
/**
 * @brief A scripted peer that says a script at once and hangs up after it.
 *
 * @param[in] _script  the script.
 * @return the peer, for d_tests_net_peer_free; NULL when it cannot be made.
 */
struct dj_tests_net_peer*
d_tests_smtp_peer(
    const char* _script
);

/**
 * @brief Whether a peer's output is an expectation built with
 *        d_tests_smtp_expect.
 *
 * @param[in] _peer      the peer.
 * @param[in] _expected  the expectation.
 * @return true if so; false otherwise.
 */
bool
d_tests_smtp_sent(
    const struct dj_tests_net_peer* _peer,
    const struct dj_smtp_buffer*    _expected
);

// expectations - appends `_text` to `_out`, through the toy cipher when
// `_sealed`, as the toy engine would put it on the wire
/**
 * @brief Appends to an expectation, sealed by the toy cipher when asked; one
 *        that does not fit fails its comparison.
 *
 * @param[in,out] _out     the expectation.
 * @param[in]     _text    the text.
 * @param[in]     _sealed  whether it is sealed.
 */
void
d_tests_smtp_expect(
    struct dj_smtp_buffer* _out,
    const char*            _text,
    bool                   _sealed
);

// contexts - a toy context for each role in `_contexts`, the server's
// first, which never verifies; the client's verifies when `_verify`. False,
// with neither left to destroy, when either cannot be made
/**
 * @brief A server's and a client's context over the toy engine.
 *
 * @param[out]    _contexts  receives the two contexts, the server's first.
 * @param[in,out] _toys      the two toy engines.
 * @param[in]     _verify    whether they verify.
 * @return true when both are made; false otherwise.
 */
bool
d_tests_smtp_toy_pair(
    struct dj_tls_context*   _contexts,
    struct dj_tests_net_toy* _toys,
    bool                     _verify
);

// clients - a fresh client attached to `_connection`, greeted, and past
// EHLO as "c.example"
/**
 * @brief Attaches a fresh SMTP client to a connection, takes the greeting, and
 *        sends EHLO.
 *
 * @param[out]    _client      the client.
 * @param[in,out] _connection  the connection.
 * @param[in]     _secure      whether the connection is secure already.
 * @return D_SMTP_OK; the first failure otherwise.
 */
enum dj_smtp_error
d_tests_smtp_open(
    struct dj_smtp_client*    _client,
    struct dj_net_connection* _connection,
    bool                      _secure
);

// servers - a handler that refuses recipients whose local part starts
// with "reject", records messages in `_inbox`, and, when `_with_auth`,
// accepts alice with s3cret; and one session over `_connection` with it
/**
 * @brief A server handler of the test callbacks.
 *
 * @param[out]    _handler    the handler.
 * @param[in,out] _inbox      where they record.
 * @param[in]     _with_auth  whether it takes AUTH.
 */
void
d_tests_smtp_handler(
    struct dj_smtp_server_handler* _handler,
    struct dj_tests_smtp_inbox*    _inbox,
    bool                           _with_auth
);

/**
 * @brief Serves one session over a connection with the test handlers.
 *
 * @param[in,out] _connection  the connection.
 * @param[in]     _config      the server's configuration.
 * @param[in,out] _inbox       where the handlers record.
 * @param[in]     _with_auth   whether it takes AUTH.
 * @return the session's result.
 */
enum dj_smtp_error
d_tests_smtp_serve(
    struct dj_net_connection*           _connection,
    const struct dj_smtp_server_config* _config,
    struct dj_tests_smtp_inbox*         _inbox,
    bool                                _with_auth
);


//==============================================================================
// 2.  TESTS
//==============================================================================

// 2.1    Vocabulary
//------------------------------------------------------------------------------
// smtp_tests_common.c
bool
d_tests_smtp_buffer(
    struct dj_test_suite* _suite
);

bool
d_tests_smtp_reply(
    struct dj_test_suite* _suite
);

bool
d_tests_smtp_capabilities(
    struct dj_test_suite* _suite
);

bool
d_tests_smtp_validation(
    struct dj_test_suite* _suite
);

bool
d_tests_smtp_commands(
    struct dj_test_suite* _suite
);

bool
d_tests_smtp_base64(
    struct dj_test_suite* _suite
);

bool
d_tests_smtp_data(
    struct dj_test_suite* _suite
);

bool
d_tests_smtp_errors_to_net(
    struct dj_test_suite* _suite
);

bool
d_tests_smtp_errors_from_net(
    struct dj_test_suite* _suite
);

bool
d_tests_smtp_errors_from_tls(
    struct dj_test_suite* _suite
);

// 2.2    The line reader
//------------------------------------------------------------------------------
// smtp_tests_reader.c
bool
d_tests_smtp_reader_lines(
    struct dj_test_suite* _suite
);

bool
d_tests_smtp_reader_limits(
    struct dj_test_suite* _suite
);

bool
d_tests_smtp_reader_failures(
    struct dj_test_suite* _suite
);

// 2.3    Client sessions
//------------------------------------------------------------------------------
// smtp_tests_client.c
bool
d_tests_smtp_client_script(
    struct dj_test_suite* _suite
);

bool
d_tests_smtp_client_cram(
    struct dj_test_suite* _suite
);

bool
d_tests_smtp_client_serial(
    struct dj_test_suite* _suite
);

bool
d_tests_smtp_client_guards(
    struct dj_test_suite* _suite
);

bool
d_tests_smtp_client_attach(
    struct dj_test_suite* _suite
);

bool
d_tests_smtp_client_attach_with(
    struct dj_test_suite* _suite
);

bool
d_tests_smtp_client_failures(
    struct dj_test_suite* _suite
);

bool
d_tests_smtp_client_replies(
    struct dj_test_suite* _suite
);

bool
d_tests_smtp_client_messages(
    struct dj_test_suite* _suite
);

bool
d_tests_smtp_client_batches(
    struct dj_test_suite* _suite
);

// 2.4    Server sessions
//------------------------------------------------------------------------------
// smtp_tests_server.c
bool
d_tests_smtp_server_script(
    struct dj_test_suite* _suite
);

bool
d_tests_smtp_server_auth(
    struct dj_test_suite* _suite
);

bool
d_tests_smtp_server_sasl_ends(
    struct dj_test_suite* _suite
);

bool
d_tests_smtp_server_arguments(
    struct dj_test_suite* _suite
);

bool
d_tests_smtp_server_contexts(
    struct dj_test_suite* _suite
);

bool
d_tests_smtp_server_failures(
    struct dj_test_suite* _suite
);

// 2.5    STARTTLS
//------------------------------------------------------------------------------
// smtp_tests_tls.c
bool
d_tests_smtp_starttls_client(
    struct dj_test_suite* _suite
);

bool
d_tests_smtp_starttls_unnamed(
    struct dj_test_suite* _suite
);

bool
d_tests_smtp_starttls_refusals(
    struct dj_test_suite* _suite
);

bool
d_tests_smtp_starttls_injection(
    struct dj_test_suite* _suite
);

bool
d_tests_smtp_starttls_failures(
    struct dj_test_suite* _suite
);

bool
d_tests_smtp_starttls_after(
    struct dj_test_suite* _suite
);

bool
d_tests_smtp_errors_from_tls_session(
    struct dj_test_suite* _suite
);

bool
d_tests_smtp_starttls_server(
    struct dj_test_suite* _suite
);

bool
d_tests_smtp_starttls_server_refusals(
    struct dj_test_suite* _suite
);

bool
d_tests_smtp_starttls_server_failures(
    struct dj_test_suite* _suite
);

// 2.6    Over loopback TCP
//------------------------------------------------------------------------------
// smtp_tests_loopback.c: setup makes the certificates the TLS tests use,
// and reports whether they and the engine are there; teardown removes them
/**
 * @brief Sets up the loopback tests: a TCP backend, the engine, and the
 *        certificates the TLS tests use.
 *
 * @return true when ready; false otherwise.
 */
bool
d_tests_smtp_loopback_setup(void);

/**
 * @brief Removes the certificates, if they were made.
 */
void
d_tests_smtp_loopback_teardown(void);

bool
d_tests_smtp_loopback(
    struct dj_test_suite* _suite
);

bool
d_tests_smtp_loopback_tls(
    struct dj_test_suite* _suite
);

bool
d_tests_smtp_loopback_mismatch(
    struct dj_test_suite* _suite
);

bool
d_tests_smtp_loopback_policy(
    struct dj_test_suite* _suite
);

bool
d_tests_smtp_connect_arguments(
    struct dj_test_suite* _suite
);

bool
d_tests_smtp_connect_failures(
    struct dj_test_suite* _suite
);

bool
d_tests_smtp_connect_options(
    struct dj_test_suite* _suite
);

bool
d_tests_smtp_identity(
    struct dj_test_suite* _suite
);

// 2.7    The section
//------------------------------------------------------------------------------
// smtp_tests.c's table, run in order, each a test of its own
bool
d_tests_smtp(
    struct dj_test_suite* _suite
);

D_EXTERN_C_END


#endif  // DJINTERP_NET_SMTP_SMTP_TESTS_H
