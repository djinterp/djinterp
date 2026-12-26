/*******************************************************************************
* djinterp [net]                                                     tls_tests.h
*
* Tests of the TLS kernel's contexts and sessions, and of a
* session as a net.h connection.
*   Contexts are made over an engine that counts what the kernel asks of
* it, so a refusal can be placed before the engine or in it. A client and a
* server session talk over net_memory.h's pipe, in one thread: the pipe
* answers a full or empty ring with WOULD_BLOCK, so each handshake and
* transfer is driven by calling both sides in turn, and every resumable path
* of the pump is exercised. The OpenSSL-family engine does the cryptography,
* over certificates net_tests_pki.c makes for the run; without it the suite
* reports that it skipped. An engine whose operations a switch can make
* answer what the contract forbids tests how the kernel holds an engine to
* it. The alerts' names and meanings, and what the kernel decides by itself -
* host names, addresses, ALPN, PEM and the rest - are tested with or without
* an engine. Each test returns true when every assertion held.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/net/c/tls/tls_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.13
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SUPPORT
    -------
    1.  Types
         1.  dj_tests_tls_case
         2.  dj_tests_tls_world
         3.  dj_tests_tls_pair
    2.  Helpers
2.  TESTS
    -----
    1.  Contexts
    2.  Sessions
    3.  Sessions as connections
    4.  Engines
    5.  Alerts
    6.  The kernel alone
    7.  The section
*/

#ifndef DJINTERP_NET_TLS_TLS_TESTS_H
#define DJINTERP_NET_TLS_TLS_TESTS_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../../../../../../inc/djinterp/modules/net/c/net_memory.h"  // dj_net_pipe
#include "../../../../../../inc/djinterp/modules/net/c/tls/tls.h"  // the kernel
#include "../../../../../../inc/djinterp/modules/net/c/tls/tls_openssl.h"  // the engine
#include "../net_tests_pki.h"  // certificates
#include "../net_tests_assert.h"  // asserts
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  SUPPORT
//==============================================================================

// 1.1    Types
//------------------------------------------------------------------------------
// 1.1.1
// dj_tests_tls_case
//   struct: a named test, as the section's table lists it.
struct dj_tests_tls_case
{
    const char* name;
    bool        (*run)(struct dj_test_suite* _suite);
};

// 1.1.2
// dj_tests_tls_world
//   struct: what every test shares: the run's certificates, a client context
// that trusts their CA and checks names, and a server context that presents the
// server certificate.
struct dj_tests_tls_world
{
    struct dj_tests_net_pki pki;
    struct dj_tls_context   client;
    struct dj_tls_context   server;
};

// 1.1.3
// dj_tests_tls_pair
//   struct: a client session over end A of a pipe and a server session over
// end B, with the pipe's storage. It must not move once opened: the pipe and
// the sessions point into it.
struct dj_tests_tls_pair
{
    struct dj_net_pipe    pipe;
    unsigned char         to_server[4096];
    unsigned char         to_client[4096];
    struct dj_tls_session client;
    struct dj_tls_session server;
};

// 1.2    Helpers
//------------------------------------------------------------------------------
// the world - d_tests_tls_world returns the run's, made by
// d_tests_tls_world_open, NULL before then or after a failure; a context
// may be remade from a configuration the test adjusts
/**
 * @brief Opens the TLS tests' world: the certificates, then a context for each
 *        side.
 *
 * @return true when open; false, nothing left open, otherwise.
 */
bool
d_tests_tls_world_open(void);

/**
 * @brief Closes the TLS tests' world.
 */
void
d_tests_tls_world_close(void);

/**
 * @brief A context over the OpenSSL-family engine.
 *
 * @param[out] _out     receives the context.
 * @param[in]  _config  the configuration.
 * @return true when made; false otherwise.
 */
bool
d_tests_tls_context(
    struct dj_tls_context*      _out,
    const struct dj_tls_config* _config
);

/**
 * @brief A client's configuration: it trusts the run's CA alone and checks the
 *        server's name.
 *
 * @param[out] _config  the configuration.
 */
void
d_tests_tls_client_config(
    struct dj_tls_config* _config
);

/**
 * @brief A server's configuration: it presents a certificate and key, asking
 *        nothing of clients.
 *
 * @param[out] _config       the configuration.
 * @param[in]  _certificate  the certificate's path.
 * @param[in]  _key          the key's path.
 */
void
d_tests_tls_server_config(
    struct dj_tls_config* _config,
    const char*           _certificate,
    const char*           _key
);

/**
 * @brief The TLS tests' world.
 *
 * @return the world; NULL until it is open.
 */
struct dj_tests_tls_world*
d_tests_tls_world(void);

// pairs - open makes the pipe and both sessions, the client naming `_host`;
// handshake calls both sides in turn until both are established or one
// fails, reporting the two outcomes; move sends `_size` bytes one way,
// reading them as they go, and checks they arrived whole
/**
 * @brief Opens a pipe, a client session over one end and a server session over
 *        the other.
 *
 * @param[out] _pair    the pair.
 * @param[in]  _client  the client's context.
 * @param[in]  _server  the server's context.
 * @param[in]  _host    the name the client checks; NULL for none.
 * @return true when open; false otherwise.
 */
bool
d_tests_tls_pair_open(
    struct dj_tests_tls_pair*    _pair,
    const struct dj_tls_context* _client,
    const struct dj_tls_context* _server,
    const char*                  _host
);

/**
 * @brief Closes a pair's two sessions.
 *
 * @param[in,out] _pair  the pair.
 */
void
d_tests_tls_pair_close(
    struct dj_tests_tls_pair* _pair
);

/**
 * @brief Handshakes each side in turn while it would block.
 *
 * @param[in,out] _pair           the pair.
 * @param[out]    _client_status  receives the client's last result.
 * @param[out]    _server_status  receives the server's last result.
 * @return true when both finished; false otherwise.
 */
bool
d_tests_tls_pair_handshake(
    struct dj_tests_tls_pair* _pair,
    enum dj_tls_error*        _client_status,
    enum dj_tls_error*        _server_status
);

/**
 * @brief Sends and receives in turns until every byte has arrived, a side
 *        fails, or the rounds run out.
 *
 * @param[in,out] _from  the session that sends.
 * @param[in,out] _to    the session that receives.
 * @param[in]     _size  how many bytes.
 * @return true when every byte arrived; false otherwise.
 */
bool
d_tests_tls_pair_move(
    struct dj_tls_session* _from,
    struct dj_tls_session* _to,
    size_t                 _size
);


//==============================================================================
// 2.  TESTS
//==============================================================================

// 2.1    Contexts
//------------------------------------------------------------------------------
bool
d_tests_tls_contexts(
    struct dj_test_suite* _suite
);

// 2.2    Sessions
//------------------------------------------------------------------------------
bool
d_tests_tls_init(
    struct dj_test_suite* _suite
);

bool
d_tests_tls_handshake(
    struct dj_test_suite* _suite
);

bool
d_tests_tls_exchange(
    struct dj_test_suite* _suite
);

bool
d_tests_tls_wants(
    struct dj_test_suite* _suite
);

bool
d_tests_tls_resume(
    struct dj_test_suite* _suite
);

bool
d_tests_tls_close_notify(
    struct dj_test_suite* _suite
);

bool
d_tests_tls_truncation(
    struct dj_test_suite* _suite
);

bool
d_tests_tls_transport_failure(
    struct dj_test_suite* _suite
);

bool
d_tests_tls_names(
    struct dj_test_suite* _suite
);

bool
d_tests_tls_trust(
    struct dj_test_suite* _suite
);

bool
d_tests_tls_alpn(
    struct dj_test_suite* _suite
);

bool
d_tests_tls_plaintext_first(
    struct dj_test_suite* _suite
);

bool
d_tests_tls_not_tls(
    struct dj_test_suite* _suite
);

// 2.3    Sessions as connections
//------------------------------------------------------------------------------
bool
d_tests_tls_view_transfers(
    struct dj_test_suite* _suite
);

bool
d_tests_tls_view_ends(
    struct dj_test_suite* _suite
);

bool
d_tests_tls_view_failures(
    struct dj_test_suite* _suite
);

bool
d_tests_tls_view_ownership(
    struct dj_test_suite* _suite
);

bool
d_tests_tls_view_shutdown(
    struct dj_test_suite* _suite
);

bool
d_tests_tls_view_destroyed(
    struct dj_test_suite* _suite
);

bool
d_tests_tls_view_endpoints(
    struct dj_test_suite* _suite
);

bool
d_tests_tls_nested(
    struct dj_test_suite* _suite
);

// 2.4    Engines
//------------------------------------------------------------------------------
bool
d_tests_tls_engine_names(
    struct dj_test_suite* _suite
);

bool
d_tests_tls_engine_creates(
    struct dj_test_suite* _suite
);

bool
d_tests_tls_engine_steps(
    struct dj_test_suite* _suite
);

// 2.5    Alerts
//------------------------------------------------------------------------------
bool
d_tests_tls_alerts(
    struct dj_test_suite* _suite
);

// 2.6    The kernel alone
//------------------------------------------------------------------------------
bool
d_tests_tls_kernel_hosts(
    struct dj_test_suite* _suite
);

bool
d_tests_tls_kernel_matching(
    struct dj_test_suite* _suite
);

bool
d_tests_tls_kernel_addresses(
    struct dj_test_suite* _suite
);

bool
d_tests_tls_kernel_alpn(
    struct dj_test_suite* _suite
);

bool
d_tests_tls_kernel_sniffing(
    struct dj_test_suite* _suite
);

bool
d_tests_tls_kernel_pem(
    struct dj_test_suite* _suite
);

bool
d_tests_tls_kernel_fingerprints(
    struct dj_test_suite* _suite
);

bool
d_tests_tls_kernel_names(
    struct dj_test_suite* _suite
);

// 2.7    The section
//------------------------------------------------------------------------------
bool
d_tests_tls(
    struct dj_test_suite* _suite
);

D_EXTERN_C_END


#endif  // DJINTERP_NET_TLS_TLS_TESTS_H
