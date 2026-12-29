/*******************************************************************************
* djinterp [net]                                                starttls_tests.h
*
* Tests of the STARTTLS common module.
*   Most tests run a session against net_tests_peer.h's scripted peer: a
* net.h connection that releases each of its turns once the session has
* sent the text the turn waits for, so a test reads as the exchange it
* checks and needs no thread. Behind the peer, the same file's toy engine
* of the TLS kernel stands in for a real one: it shakes hands with nine
* bytes each way, shaped as TLS record headers so the kernel takes them for
* TLS, and seals data by rotating letters and digits, so sealed text stays
* readable. Sessions over TCP are tested over
* socket pairs that tcp.c adopts, and the OpenSSL-family engine, where it is
* compiled, over a socket pair with a server thread and the certificates
* net_tests_pki.c makes for the run. Each test returns true when every
* assertion held.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/net/c/starttls/starttls_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.07
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SUPPORT
    -------
    1.  Constants
         1.  D_TESTS_STARTTLS_UNREACHED
    2.  Types
         1.  dj_tests_starttls_case
         2.  dj_tests_starttls_smtp
         3.  dj_tests_starttls_forget
         4.  dj_tests_starttls_fixture
    3.  Helpers
2.  TESTS
    -----
    1.  Lifecycle and queries
    2.  Line and byte I/O
    3.  Negotiation and upgrade
    4.  Once secure
    5.  Over TCP
    6.  OpenSSL-family engine
    7.  The section
*/

#ifndef DJINTERP_NET_STARTTLS_STARTTLS_TESTS_H
#define DJINTERP_NET_STARTTLS_STARTTLS_TESTS_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../../../../../../inc/djinterp/modules/net/c/tls/tls.h"  // the kernel
#include "../../../../../../inc/djinterp/modules/net/c/starttls/starttls.h"  // the module
#include "../../../../../../inc/djinterp/modules/net/c/tcp/tcp.h"      // TCP
#include "../net_tests_peer.h"                                         // peer,
                                                                       // toy
#include "../net_tests_assert.h"  // asserts
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  SUPPORT
//==============================================================================

// 1.1    Constants
//------------------------------------------------------------------------------
// 1.1.1
// D_TESTS_STARTTLS_UNREACHED
//   constant: a status no call returns, for a step a test never reached.
#define D_TESTS_STARTTLS_UNREACHED ((enum dj_starttls_error)99)

// 1.2    Types
//------------------------------------------------------------------------------
// 1.2.1
// dj_tests_starttls_case
//   struct: a named test, as the section's table lists it.
struct dj_tests_starttls_case
{
    const char* name;
    bool        (*run)(struct dj_test_suite* _suite);
};

// 1.2.2
// dj_tests_starttls_smtp
//   struct: an SMTP-like negotiator's context. The request is STARTTLS; a
// reply of 220 proceeds, 454 refuses, anything else is malformed. `exact`
// reads the reply as that many bytes instead of as a line, leaving whatever
// follows in the connection.
struct dj_tests_starttls_smtp
{
    enum dj_starttls_error request_status;  // a failure to report instead
    enum dj_starttls_error reply_status;    // a failure to report instead
    size_t                 exact;           // bytes to read; 0 for a line
    int                    requests;        // calls to request
    int                    replies;         // calls to reply
    char                   reply[128];      // the reply read
};

// 1.2.3
// dj_tests_starttls_forget
//   struct: what an on_upgrade callback saw.
struct dj_tests_starttls_forget
{
    int                         calls;    // times it ran
    struct dj_starttls_session* session;  // the session it was given
    bool                        secure;   // whether it was already secure
    unsigned int                epoch;    // its epoch then
};

// 1.2.4
// dj_tests_starttls_fixture
//   struct: what most scripted tests start from: a peer, a toy context in
// the session's role that verifies as a client, the countable connection of
// the peer, and options for that role, which own the connection. It must
// not move once opened: the context points into it.
struct dj_tests_starttls_fixture
{
    struct dj_tests_net_peer*  peer;        // the other party
    struct dj_tests_net_toy    toy;         // the engine's record
    struct dj_tls_context      tls;         // the context over `toy`
    struct dj_net_connection*  connection;  // the peer's
    struct dj_starttls_options options;     // for the role, using `tls`
};

// 1.3    Helpers
//------------------------------------------------------------------------------
// negotiation - the SMTP-like negotiator, and an on_upgrade that records
extern const struct dj_starttls_negotiator dj_tests_starttls_smtp_negotiator;

/**
 * @brief Records a call to forget: a test has none of what a protocol module
 *        would discard.
 *
 * @param[in]     _session  the session.
 * @param[in,out] _context  the count of calls.
 */
void
d_tests_starttls_forget(
    struct dj_starttls_session* _session,
    void*                       _context
);

// sessions - options for a scripted session: the module's defaults with
// the role, the policy, the context, and for a client the server name; a
// plaintext client over a peer that may never upgrade, with a buffer of
// `_buffer_bytes` (0 for the default); and whether the next line received
// is `_expected`
/**
 * @brief The module's defaults, with what every scripted session sets.
 *
 * @param[in] _role    the role.
 * @param[in] _policy  the policy.
 * @param[in] _tls     the context; NULL for none.
 * @return the options.
 */
struct dj_starttls_options
d_tests_starttls_options(
    enum dj_starttls_role        _role,
    enum dj_starttls_policy      _policy,
    const struct dj_tls_context* _tls
);

/**
 * @brief A client session with STARTTLS disabled, over a peer's connection, for
 *        tests of plaintext I/O.
 *
 * @param[out]    _session       the session; it owns the connection.
 * @param[in,out] _peer          the peer.
 * @param[in]     _buffer_bytes  the size of its buffer.
 * @param[in]     _strict_crlf   whether lines must end in CRLF.
 * @return true when made; false otherwise.
 */
bool
d_tests_starttls_plain(
    struct dj_starttls_session* _session,
    struct dj_tests_net_peer*   _peer,
    size_t                      _buffer_bytes,
    bool                        _strict_crlf
);

/**
 * @brief Receives one line and compares it, length included.
 *
 * @param[in,out] _session   the session.
 * @param[in]     _expected  the line expected.
 * @return true when it is; false otherwise.
 */
bool
d_tests_starttls_line_is(
    struct dj_starttls_session* _session,
    const char*                 _expected
);

// fixtures - opened for a role and a policy, and closed again
/**
 * @brief Opens a fixture: a peer, a toy context for a role, the peer's counting
 *        connection, and options that own it.
 *
 * @param[out] _fixture  the fixture.
 * @param[in]  _role     the role.
 * @param[in]  _policy   the policy.
 * @return true when open; false otherwise.
 */
bool
d_tests_starttls_fixture_open(
    struct dj_tests_starttls_fixture* _fixture,
    enum dj_starttls_role             _role,
    enum dj_starttls_policy           _policy
);

/**
 * @brief Destroys a fixture's context and frees its peer.
 *
 * @param[in,out] _fixture  the fixture.
 */
void
d_tests_starttls_fixture_close(
    struct dj_tests_starttls_fixture* _fixture
);

// sockets - a connected AF_UNIX stream pair with five-second deadlines;
// whether a descriptor is closed; and a TCP connection adopting a socket,
// with five-second I/O deadlines, the socket closed if adopting fails
/**
 * @brief A connected pair of sockets, each with a five-second deadline.
 *
 * @param[out] _sockets  receive the two sockets.
 * @return true when made; false otherwise.
 */
bool
d_tests_starttls_socket_pair(
    int _sockets[2]
);

/**
 * @brief Whether a descriptor is closed.
 *
 * @param[in] _socket  the descriptor.
 * @return true if so; false otherwise.
 */
bool
d_tests_starttls_is_closed(
    int _socket
);

/**
 * @brief Has a connection adopt a socket, which it owns from then on, even when
 *        adopting fails.
 *
 * @param[in,out] _connection  the connection.
 * @param[in]     _socket      the socket.
 * @return true when adopted; false otherwise.
 */
bool
d_tests_starttls_adopt(
    struct dj_tcp_connection* _connection,
    int                       _socket
);


//==============================================================================
// 2.  TESTS
//==============================================================================

// 2.1    Lifecycle and queries
//------------------------------------------------------------------------------
bool
d_tests_starttls_defaults(
    struct dj_test_suite* _suite
);

bool
d_tests_starttls_init_arguments(
    struct dj_test_suite* _suite
);

bool
d_tests_starttls_init_values(
    struct dj_test_suite* _suite
);

bool
d_tests_starttls_init_contexts(
    struct dj_test_suite* _suite
);

bool
d_tests_starttls_new_session(
    struct dj_test_suite* _suite
);

bool
d_tests_starttls_close(
    struct dj_test_suite* _suite
);

bool
d_tests_starttls_ownership(
    struct dj_test_suite* _suite
);

bool
d_tests_starttls_null_queries(
    struct dj_test_suite* _suite
);

bool
d_tests_starttls_names(
    struct dj_test_suite* _suite
);

bool
d_tests_starttls_errors_to_net(
    struct dj_test_suite* _suite
);

bool
d_tests_starttls_errors_from_net(
    struct dj_test_suite* _suite
);

// 2.2    Line and byte I/O
//------------------------------------------------------------------------------
bool
d_tests_starttls_lines(
    struct dj_test_suite* _suite
);

bool
d_tests_starttls_lines_trickled(
    struct dj_test_suite* _suite
);

bool
d_tests_starttls_line_endings(
    struct dj_test_suite* _suite
);

bool
d_tests_starttls_failed_session(
    struct dj_test_suite* _suite
);

bool
d_tests_starttls_line_limit(
    struct dj_test_suite* _suite
);

bool
d_tests_starttls_literal(
    struct dj_test_suite* _suite
);

bool
d_tests_starttls_byte_refusals(
    struct dj_test_suite* _suite
);

bool
d_tests_starttls_stream_ends(
    struct dj_test_suite* _suite
);

bool
d_tests_starttls_send_line(
    struct dj_test_suite* _suite
);

bool
d_tests_starttls_send_limit(
    struct dj_test_suite* _suite
);

bool
d_tests_starttls_send_long(
    struct dj_test_suite* _suite
);

bool
d_tests_starttls_broken_writes(
    struct dj_test_suite* _suite
);

bool
d_tests_starttls_broken_reads(
    struct dj_test_suite* _suite
);

// 2.3    Negotiation and upgrade
//------------------------------------------------------------------------------
bool
d_tests_starttls_policy_offer(
    struct dj_test_suite* _suite
);

bool
d_tests_starttls_policy_reply(
    struct dj_test_suite* _suite
);

bool
d_tests_starttls_policy_callbacks(
    struct dj_test_suite* _suite
);

bool
d_tests_starttls_negotiate_refusals(
    struct dj_test_suite* _suite
);

bool
d_tests_starttls_upgrade_client(
    struct dj_test_suite* _suite
);

bool
d_tests_starttls_secure_traffic(
    struct dj_test_suite* _suite
);

bool
d_tests_starttls_upgrade_server(
    struct dj_test_suite* _suite
);

bool
d_tests_starttls_upgrade_implicit(
    struct dj_test_suite* _suite
);

bool
d_tests_starttls_injection_client(
    struct dj_test_suite* _suite
);

bool
d_tests_starttls_injection_server(
    struct dj_test_suite* _suite
);

bool
d_tests_starttls_leftover_dropped(
    struct dj_test_suite* _suite
);

bool
d_tests_starttls_engine_failures(
    struct dj_test_suite* _suite
);

bool
d_tests_starttls_failure_details(
    struct dj_test_suite* _suite
);

bool
d_tests_starttls_upgrade_disabled(
    struct dj_test_suite* _suite
);

bool
d_tests_starttls_secure_end(
    struct dj_test_suite* _suite
);

// 2.4    Once secure
//------------------------------------------------------------------------------
bool
d_tests_starttls_secure_failures(
    struct dj_test_suite* _suite
);

bool
d_tests_starttls_optional_client(
    struct dj_test_suite* _suite
);

// 2.5    Over TCP
//------------------------------------------------------------------------------
bool
d_tests_starttls_tcp_exchange(
    struct dj_test_suite* _suite
);

bool
d_tests_starttls_tcp_ownership(
    struct dj_test_suite* _suite
);

bool
d_tests_starttls_tcp_deadline(
    struct dj_test_suite* _suite
);

bool
d_tests_starttls_tcp_vanished(
    struct dj_test_suite* _suite
);

// 2.6    OpenSSL-family engine
//------------------------------------------------------------------------------
// setup makes the run's certificates and reports whether the engine and
// they are there to test with; teardown removes them
/**
 * @brief Sets up the OpenSSL tests: the engine, then the certificates.
 *
 * @return true when ready; false otherwise.
 */
bool
d_tests_starttls_openssl_setup(void);

/**
 * @brief Removes the certificates, if they were made.
 */
void
d_tests_starttls_openssl_teardown(void);

bool
d_tests_starttls_openssl_starttls(
    struct dj_test_suite* _suite
);

bool
d_tests_starttls_openssl_implicit(
    struct dj_test_suite* _suite
);

bool
d_tests_starttls_openssl_verify(
    struct dj_test_suite* _suite
);

bool
d_tests_starttls_openssl_unverified(
    struct dj_test_suite* _suite
);

bool
d_tests_starttls_openssl_truncation(
    struct dj_test_suite* _suite
);

bool
d_tests_starttls_openssl_injection(
    struct dj_test_suite* _suite
);

bool
d_tests_starttls_openssl_pipelined(
    struct dj_test_suite* _suite
);

bool
d_tests_starttls_openssl_client_cert(
    struct dj_test_suite* _suite
);

// 2.7    The section
//------------------------------------------------------------------------------
bool
d_tests_starttls(
    struct dj_test_suite* _suite
);

D_EXTERN_C_END


#endif  // DJINTERP_NET_STARTTLS_STARTTLS_TESTS_H
