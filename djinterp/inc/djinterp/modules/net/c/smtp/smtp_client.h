/*******************************************************************************
* djinterp [net]                                                   smtp_client.h
*
* djinterp SMTP client.
*   A submission and relay client for RFC 5321 with the extensions a modern
* submission service expects: STARTTLS (RFC 3207) and implicit TLS (RFC
* 8314), SMTP AUTH (RFC 4954) with PLAIN, LOGIN, CRAM-MD5 and XOAUTH2,
* PIPELINING (RFC 2920), SIZE (RFC 1870), 8BITMIME (RFC 6152) and SMTPUTF8
* (RFC 6531).
*   The client drives any net.h connection. d_smtp_client_connect() opens a
* TCP connection with tcp.h and runs the whole opening - greeting, EHLO and
* the STARTTLS policy - while d_smtp_client_attach() adopts a caller's
* connection and leaves those steps to the caller. Either way,
* d_smtp_client_send() carries out a whole mail transaction. TLS, implicit
* or by STARTTLS, is a session of the TLS kernel over the connection, made
* from a client dj_tls_context the caller configured: its engine, its trust,
* and its version floor.
*   Defaults are strict: STARTTLS is required unless the caller opts down,
* certificates are verified, credentials never cross an unencrypted channel
* without an explicit opt-in, and every address and argument is validated, so
* CR, LF and NUL can never inject a command.
*   The client holds its TLS session, so the header needs the TLS kernel's
* 64-bit integer type, and compiles to nothing where the build has none.
*   It speaks LMTP (RFC 2033) too, as net/lmtp's client: a session whose
* options name D_SMTP_DIALECT_LMTP says LHLO, never HELO, reads one final
* reply to the data for each recipient accepted, and refuses port 25. A
* client of either dialect may connect to a unix-domain socket, as LMTP's
* servers commonly listen.
*
*   Where D_INTERNAL_NET_HAS_INT64 is 0, with no 64-bit integer type, it
* compiles to nothing, unless D_CFG_NET_REQUIRE_BACKENDS asks for an #error
* (decision 101 of the register).
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/net/c/smtp/smtp_client.h"
*     struct dj_smtp_client_options o;
*     d_smtp_client_options_init(&o);
*     o.host = "smtp.example.com";
*     o.tls  = &context;  // a client dj_tls_context
*     d_smtp_client_init(&client);
*     if (d_smtp_client_connect(&client, &o) == D_SMTP_OK &&
*         d_smtp_client_authenticate(&client, &credentials) == D_SMTP_OK)
*         d_smtp_client_send(&client, &envelope, message, length, &report);
*     d_smtp_client_quit(&client);
*     d_smtp_client_close(&client);
*   d_smtp_client_attach adopts a connection the caller opened instead, and
* leaves the greeting, EHLO and STARTTLS to the caller.
*
* OPTIONS
* -------
*   Each connect's dj_smtp_client_options: host and port, security
* (D_SMTP_SECURITY_STARTTLS, the default, STARTTLS_OPTIONAL, TLS or NONE), tls
* and server_name, helo_domain, connect_timeout_ms and io_timeout_ms,
* allow_insecure_auth, dialect and local. An attached client's
* dj_smtp_client_attach_options.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Where D_INTERNAL_NET_HAS_INT64 is 0,
* with no 64-bit integer type, it compiles to nothing, unless
* D_CFG_NET_REQUIRE_BACKENDS asks for an #error (decision 101 of the register).
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/net/c/smtp/smtp_client.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.26
*                                                            revised: 2026.12.15
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONFIGURATION
    -------------
    1.  Security modes
         1.  dj_smtp_security
    2.  Credentials
         1.  dj_smtp_credentials
    3.  Client options
         1.  dj_smtp_client_options
2.  TRANSACTIONS
    ------------
    1.  Envelope
         1.  dj_smtp_envelope
    2.  Send report
         1.  dj_smtp_recipient_status
         2.  dj_smtp_send_report
3.  CLIENT
    ------
    1.  Client state
         1.  dj_smtp_client_state
         2.  dj_smtp_client
    2.  Session setup
    3.  Mail transactions
    4.  Session control
    5.  Queries
*/

#ifndef DJINTERP_C_NET_SMTP_CLIENT_H
#define DJINTERP_C_NET_SMTP_CLIENT_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../../../../c/djinterp.h"  // framework root
#include "../net_common.h"           // dj_net_connection
#include "../tls/tls.h"              // dj_tls_context, dj_tls_session
#include "../tcp/tcp.h"              // dj_tcp_connection
#include "./smtp_common.h"           // replies, capabilities, errors
#include "./smtp_reader.h"           // dj_smtp_reader
#include "../../config/c/cfg_net.h"  // D_INTERNAL_NET_REQUIRE_BACKENDS


// 64-bit floor: this header needs a 64-bit integer type, and compiles to
// nothing where the build has none - ISO strict C++98 wherever int64_t is
// `long long`: a 32-bit target, 64-bit Windows or macOS (the owner's ruling of
// 2026.10.03 on round 3's question 1, (a)). The answer is net_common.h's, taken
// once per translation unit, so that net's gated headers agree.
#if (D_INTERNAL_NET_HAS_INT64 == 1)

D_EXTERN_C_BEGIN


//==============================================================================
// 1.  CONFIGURATION
//==============================================================================
// how a client connects, secures its channel, and proves who it is.

// 1.1    Security modes
//------------------------------------------------------------------------------
// 1.1.1
// dj_smtp_security
//   enum: how the channel is protected. STARTTLS is the default because it
// fails closed: a server that does not offer the upgrade - which is also
// what an attacker stripping it produces - ends the connection.
enum dj_smtp_security
{
    D_SMTP_SECURITY_NONE = 0,           // plaintext; never upgrades
    D_SMTP_SECURITY_STARTTLS_OPTIONAL,  // upgrade when offered, else plaintext
    D_SMTP_SECURITY_STARTTLS,           // upgrade, or fail
    D_SMTP_SECURITY_TLS                 // implicit TLS from the first byte
};

// 1.2    Credentials
//------------------------------------------------------------------------------
// 1.2.1
// dj_smtp_credentials
//   struct: an identity and its secret. `mechanism` is a mask of acceptable
// D_SMTP_AUTH_* mechanisms; D_SMTP_AUTH_NONE accepts any password mechanism
// the server offers, in the order PLAIN, LOGIN, CRAM-MD5. XOAUTH2 takes a
// bearer token as its secret, so it is used only when requested.
struct dj_smtp_credentials
{
    const char*  user;
    const char*  secret;
    unsigned int mechanism;
};

// 1.3    Client options
//------------------------------------------------------------------------------
// D_SMTP_CLIENT_CONNECT_TIMEOUT_MS
//   constant: default limit on each connection attempt.
#define D_SMTP_CLIENT_CONNECT_TIMEOUT_MS  30000L

// D_SMTP_CLIENT_IO_TIMEOUT_MS
//   constant: default limit on each read and write - the five minutes RFC
// 5321 section 4.5.3.2 recommends for most replies.
#define D_SMTP_CLIENT_IO_TIMEOUT_MS       300000L

// 1.3.1
// dj_smtp_client_options
//   struct: everything d_smtp_client_connect() needs. Strings are borrowed
// for the duration of the call. `tls` is a client context of the TLS kernel,
// borrowed for as long as the session lasts; the modes that require TLS
// need one, and STARTTLS_OPTIONAL without one stays in plaintext.
// `server_name` is the name the server's certificate must carry, and the
// SNI sent; it comes from the caller, never from the server.
//   With `local`, `host` is the path of a unix-domain socket (where
// D_ENV_TCP_HAS_UNIX), `port` is not read, and a context that checks names
// needs `server_name`, since a path is no name to check. LMTP has no port
// of its own: its sessions over TCP need one, and never 25.
struct dj_smtp_client_options
{
    const char*                  host;                 // or a socket's path
    unsigned int                 port;                 // 0: by security mode
    enum dj_smtp_security        security;
    const struct dj_tls_context* tls;                  // NULL: plaintext only
    const char*                  server_name;          // NULL: host
    const char*                  helo_domain;          // NULL: this machine
    long                         connect_timeout_ms;
    long                         io_timeout_ms;
    bool                         allow_insecure_auth;  // AUTH without TLS
    enum dj_smtp_dialect         dialect;              // SMTP, or LMTP
    bool                         local;                // `host` is a socket
};

// dj_smtp_client_attach_options
//   struct: what d_smtp_client_attach_with() takes with a caller's stream:
// whether it is already encrypted, the identity d_smtp_client_hello()
// announces when given NULL, whether AUTH may run without TLS (decision
// 107 of the register), and the dialect the session speaks. Strings are
// borrowed for the call.
struct dj_smtp_client_attach_options
{
    bool                 secure;               // the stream is encrypted
    const char*          helo_domain;          // NULL: hello() names one
    bool                 allow_insecure_auth;  // AUTH without TLS
    enum dj_smtp_dialect dialect;              // SMTP, or LMTP
};


//==============================================================================
// 2.  TRANSACTIONS
//==============================================================================
// one message: who it is from, who it is for, and what became of each.

// 2.1    Envelope
//------------------------------------------------------------------------------
// 2.1.1
// dj_smtp_envelope
//   struct: the SMTP envelope. The addresses are bare mailboxes, without
// angle brackets; an empty sender is the null reverse-path used for bounces.
struct dj_smtp_envelope
{
    const char*        sender;
    const char* const* recipients;
    size_t             recipient_count;
    bool               eight_bit;        // BODY=8BITMIME (RFC 6152)
    bool               utf8;             // SMTPUTF8 (RFC 6531)
};

// 2.2    Send report
//------------------------------------------------------------------------------
// 2.2.1
// dj_smtp_recipient_status
//   struct: the server's answer to one RCPT, or to the data for one
// recipient.
struct dj_smtp_recipient_status
{
    unsigned int          code;
    struct dj_smtp_status status;
};

// 2.2.2
// dj_smtp_send_report
//   struct: what became of a transaction. `recipients` and `deliveries`,
// when not NULL, are each caller-owned storage for one entry per envelope
// recipient: `recipients` the reply to its RCPT, `deliveries` the final
// reply that concerns it - SMTP's one reply to the data, for every
// recipient accepted, or LMTP's own reply for each. A recipient refused, or
// whose final reply never came, has a delivery code of 0: RFC 2033 section
// 5 has a client take such a one as a temporary failure.
struct dj_smtp_send_report
{
    struct dj_smtp_recipient_status* recipients;
    size_t                           accepted;    // recipients accepted
    unsigned int                     data_code;   // the last final reply's
                                                 // code; 0 if the data was
                                                 // not sent
    struct dj_smtp_recipient_status* deliveries;  // final replies, or NULL
    size_t                           delivered;   // recipients delivered to
};


//==============================================================================
// 3.  CLIENT
//==============================================================================
// A client is a state machine over one connection. It is large - it embeds
// its read buffer, its last reply, the TCP connection connect() opens, and
// the TLS session it makes - and must not move while connected, since its
// reader points into it.

// 3.1    Client state
//------------------------------------------------------------------------------
// 3.1.1
// dj_smtp_client_state
//   enum: where a session stands.
enum dj_smtp_client_state
{
    D_SMTP_CLIENT_CLOSED = 0,  // no transport
    D_SMTP_CLIENT_GREETING,    // connected; the server's 220 is next
    D_SMTP_CLIENT_HELLO,       // greeted; EHLO or HELO is next
    D_SMTP_CLIENT_READY,       // session open; a transaction may start
    D_SMTP_CLIENT_MAIL,        // MAIL accepted; RCPT or DATA may follow
    D_SMTP_CLIENT_QUIT         // QUIT sent, or STARTTLS failed after its
                               // go-ahead: only close remains
};

// 3.1.2
// dj_smtp_client
//   struct: one client session. `reply` always holds the last reply read, so
// a D_SMTP_ERROR_REJECTED can be explained; it survives d_smtp_client_close.
//   `connection` is the stream the session runs on: `tcp`'s when connect()
// opened it, or the caller's, which is borrowed. Once this client has made
// TLS over it, `tls` is that session and the reader reads its view. Why a
// session failed is kept: `reader.net_error` holds what the connection
// reported, and `tls_status` what the TLS kernel did when TLS failed,
// D_TLS_OK otherwise.
struct dj_smtp_client
{
    struct dj_smtp_reader       reader;               // reads the stream
    struct dj_net_connection*   connection;           // the plaintext stream
    struct dj_tcp_connection    tcp;                  // when connect() opened
    struct dj_tls_session       tls;                  // when this client made
    struct dj_smtp_capabilities capabilities;
    struct dj_smtp_reply        reply;
    enum dj_smtp_client_state   state;
    enum dj_tls_error           tls_status;           // why TLS failed
    bool                        owns_tcp;             // connect() opened `tcp`
    bool                        has_tls;              // `tls` is live
    bool                        secure;               // channel encrypted
    bool                        allow_insecure_auth;
    bool                        authenticated;
    bool                        utf8;                 // SMTPUTF8 transaction
    enum dj_smtp_dialect        dialect;              // SMTP, or LMTP
    size_t                      accepted;             // RCPTs accepted in the
                                                     // open transaction
    char                       helo[D_SMTP_DOMAIN_MAX + 1u];
};

// 3.2    Session setup
//------------------------------------------------------------------------------
// initialization - neither fails; NULL is ignored. Options default to
// SMTP over TCP, STARTTLS and the D_SMTP_CLIENT_*_TIMEOUT_MS limits,
// without a context.
/**
 * @brief Fills a client's options with the defaults.
 *
 * @note The defaults: SMTP over TCP, STARTTLS, no TLS context, the
 *       D_SMTP_CLIENT_*_TIMEOUT_MS limits, and AUTH in the clear refused.
 *
 * @param[out] _options  the options; NULL is ignored.
 */
void
d_smtp_client_options_init(
    struct dj_smtp_client_options* _options
);

/**
 * @brief Makes a closed client, in SMTP's dialect.
 *
 * @param[out] _client  the client; NULL is ignored.
 */
void
d_smtp_client_init(
    struct dj_smtp_client* _client
);

/**
 * @brief Connects, reads the greeting, says EHLO - LHLO in LMTP - and
 *        applies the STARTTLS policy, leaving the session ready for
 *        authentication or mail.
 *
 * @note Opening the connection is judged apart from what the session reads
 *       and writes: a host whose name does not resolve, or that no route
 *       reaches, is D_SMTP_ERROR_RESOLVE - tcp.h reports them as
 *       D_NET_ERROR_HOST_NOT_FOUND and D_NET_ERROR_HOST_UNREACHABLE - and
 *       one that refuses or drops the connection D_SMTP_ERROR_CONNECT.
 *       A socket's path too long for the platform is malformed, and
 *       D_SMTP_ERROR_RESOLVE too.
 * @note With no `helo_domain` over a unix-domain socket, the identity is
 *       this machine's fully qualified name, or "localhost" where it has
 *       none: a local socket has no address to name.
 *
 * @param[in,out] _client   a closed client.
 * @param[in]     _options  where and how to connect.
 * @post On failure the client is closed again; `_client->reply` explains a
 *       D_SMTP_ERROR_REJECTED.
 * @return D_SMTP_OK; D_SMTP_ERROR_INVALID_ARGUMENT for bad options, a mode
 *         that requires TLS without a client context, a context that
 *         checks names with neither a server name nor a host to check, or
 *         an LMTP session over TCP on port 0 or 25;
 *         D_SMTP_ERROR_UNSUPPORTED when STARTTLS is required but not
 *         offered, without a TCP backend, for a unix-domain socket where
 *         the platform has none, or with no `helo_domain` and no identity
 *         d_smtp_client_identity() can find; D_SMTP_ERROR_RESOLVE;
 *         D_SMTP_ERROR_CONNECT; D_SMTP_ERROR_TIMED_OUT; any error of
 *         d_smtp_client_starttls(); or D_SMTP_ERROR_REJECTED.
 */
enum dj_smtp_error
d_smtp_client_connect(
    struct dj_smtp_client*               _client,
    const struct dj_smtp_client_options* _options
);

/**
 * @brief Adopts a caller's connection; the greeting is the next step.
 *
 * @note It is d_smtp_client_attach_with() with the defaults and `_secure`:
 *       AUTH without TLS stays refused.
 *
 * @param[in,out] _client      a closed client.
 * @param[in]     _connection  the stream, with net.h's four required
 *                             operations; borrowed, so it must outlive the
 *                             session, and its owner closes it.
 * @param[in]     _secure      whether the stream is already encrypted.
 * @return D_SMTP_OK, D_SMTP_ERROR_INVALID_ARGUMENT, or D_SMTP_ERROR_STATE.
 */
enum dj_smtp_error
d_smtp_client_attach(
    struct dj_smtp_client*    _client,
    struct dj_net_connection* _connection,
    bool                      _secure
);

/**
 * @brief Sets attach options to their defaults: a plaintext stream, no
 *        identity yet, and no AUTH without TLS.
 *
 * @param[out] _options  the options; NULL is ignored.
 */
void
d_smtp_client_attach_options_init(
    struct dj_smtp_client_attach_options* _options
);

/**
 * @brief Adopts a caller's connection with the options that apply to one;
 *        the greeting is the next step.
 *
 * @param[in,out] _client      a closed client.
 * @param[in]     _connection  the stream, with net.h's four required
 *                             operations; borrowed, so it must outlive the
 *                             session, and its owner closes it.
 * @param[in]     _options     whether the stream is encrypted, the identity
 *                             hello announces when given NULL, and whether
 *                             AUTH may run without TLS.
 * @return D_SMTP_OK; D_SMTP_ERROR_INVALID_ARGUMENT for a NULL argument, a
 *         connection without the four operations, or a malformed or overlong
 *         `helo_domain`, leaving the client as it was; or
 *         D_SMTP_ERROR_STATE for a client not closed.
 */
enum dj_smtp_error
d_smtp_client_attach_with(
    struct dj_smtp_client*                      _client,
    struct dj_net_connection*                   _connection,
    const struct dj_smtp_client_attach_options* _options
);

/**
 * @brief Reads the server's greeting.
 *
 * @param[in,out] _client  a client in D_SMTP_CLIENT_GREETING.
 * @return D_SMTP_OK on 220; D_SMTP_ERROR_REJECTED otherwise; or a transport
 *         or protocol error.
 */
enum dj_smtp_error
d_smtp_client_greeting(
    struct dj_smtp_client* _client
);

/**
 * @brief Sends EHLO, falling back to HELO when the server does not know
 *        EHLO, and records the capabilities offered. An LMTP session sends
 *        LHLO, and has no fallback: an LMTP server never accepts HELO.
 *
 * @param[in,out] _client  a greeted client.
 * @param[in]     _domain  identity to announce, or NULL to reuse the last.
 * @return D_SMTP_OK; D_SMTP_ERROR_INVALID_ARGUMENT for a malformed or missing
 *         identity; D_SMTP_ERROR_REJECTED; or a transport error.
 */
enum dj_smtp_error
d_smtp_client_hello(
    struct dj_smtp_client* _client,
    const char*            _domain
);

/**
 * @brief Upgrades the session with STARTTLS and repeats EHLO over TLS, as
 *        RFC 3207 section 4.2 requires.
 *
 * @note Bytes the server sent after its 220 would be read as if they had
 *       been protected; their presence - already read, or waiting in a
 *       connection that can count them - fails the upgrade with
 *       D_SMTP_ERROR_PROTOCOL (response injection) before any TLS.
 *
 * @param[in,out] _client       a client in D_SMTP_CLIENT_READY, not yet
 *                              secure.
 * @param[in]     _tls          a client context, borrowed for as long as
 *                              the session lasts.
 * @param[in]     _server_name  the name the server's certificate must
 *                              carry, sent as SNI; required when the
 *                              context checks names.
 * @post After the server's go-ahead, a failure to make TLS leaves the
 *       client in D_SMTP_CLIENT_QUIT: the server awaits a handshake, so no
 *       plaintext command can follow, and only d_smtp_client_close
 *       remains. Once TLS is made, EHLO fails as d_smtp_client_hello does.
 * @return D_SMTP_OK; D_SMTP_ERROR_INVALID_ARGUMENT for a missing or server
 *         context, or a missing or malformed name; D_SMTP_ERROR_UNSUPPORTED
 *         when STARTTLS is not offered; D_SMTP_ERROR_PROTOCOL;
 *         D_SMTP_ERROR_REJECTED; D_SMTP_ERROR_TLS when the handshake or
 *         the check of the server failed, `tls_status` saying why;
 *         D_SMTP_ERROR_CLOSED when the server hung up during it;
 *         D_SMTP_ERROR_TIMED_OUT; D_SMTP_ERROR_OUT_OF_MEMORY; or
 *         D_SMTP_ERROR_TRANSPORT.
 */
enum dj_smtp_error
d_smtp_client_starttls(
    struct dj_smtp_client*       _client,
    const struct dj_tls_context* _tls,
    const char*                  _server_name
);

/**
 * @brief Authenticates with the best mechanism both sides allow.
 *
 * @param[in,out] _client       a client in D_SMTP_CLIENT_READY.
 * @param[in]     _credentials  identity, secret and acceptable mechanisms.
 * @return D_SMTP_OK; D_SMTP_ERROR_INSECURE on a plaintext channel without
 *         `allow_insecure_auth`; D_SMTP_ERROR_UNSUPPORTED when no acceptable
 *         mechanism is offered; D_SMTP_ERROR_AUTH when the server refuses;
 *         D_SMTP_ERROR_LINE_TOO_LONG for oversized credentials; or a transport
 *         error.
 */
enum dj_smtp_error
d_smtp_client_authenticate(
    struct dj_smtp_client*            _client,
    const struct dj_smtp_credentials* _credentials
);

// 3.3    Mail transactions
//------------------------------------------------------------------------------
/**
 * @brief Starts a transaction with MAIL FROM.
 *
 * @param[in,out] _client    a client in D_SMTP_CLIENT_READY.
 * @param[in]     _envelope  sender and extension flags; recipients unused.
 * @param[in]     _size      message size for SIZE=, or 0 to omit it.
 * @return D_SMTP_OK; D_SMTP_ERROR_INVALID_ARGUMENT for a malformed sender;
 *         D_SMTP_ERROR_UNSUPPORTED for 8BITMIME or SMTPUTF8 not offered;
 *         D_SMTP_ERROR_LINE_TOO_LONG above the server's declared SIZE;
 *         D_SMTP_ERROR_REJECTED; or a transport error.
 */
enum dj_smtp_error
d_smtp_client_mail(
    struct dj_smtp_client*         _client,
    const struct dj_smtp_envelope* _envelope,
    size_t                         _size
);

/**
 * @brief Adds one recipient with RCPT TO.
 *
 * @param[in,out] _client     a client in D_SMTP_CLIENT_MAIL.
 * @param[in]     _recipient  a mailbox.
 * @return D_SMTP_OK; D_SMTP_ERROR_INVALID_ARGUMENT; D_SMTP_ERROR_REJECTED; or a
 *         transport error.
 */
enum dj_smtp_error
d_smtp_client_rcpt(
    struct dj_smtp_client* _client,
    const char*            _recipient
);

/**
 * @brief Sends the message with DATA, applying transparency and CRLF
 *        normalization, and ends the transaction.
 *
 * @note It is d_smtp_client_data_replies() keeping no reply but the last,
 *       in `_client->reply`.
 *
 * @param[in,out] _client   a client in D_SMTP_CLIENT_MAIL.
 * @param[in]     _message  the message, headers included.
 * @param[in]     _length   its length.
 * @return D_SMTP_OK; D_SMTP_ERROR_LINE_TOO_LONG for a line over 998 bytes;
 *         D_SMTP_ERROR_REJECTED; or a transport error.
 */
enum dj_smtp_error
d_smtp_client_data(
    struct dj_smtp_client* _client,
    const char*            _message,
    size_t                 _length
);

/**
 * @brief Sends the message with DATA, as d_smtp_client_data() does, and
 *        keeps each final reply: SMTP's one, or LMTP's one per recipient
 *        accepted, in the order of their RCPTs.
 *
 * @note An LMTP server answers each recipient as it delivers to it; if the
 *       connection fails partway, the replies that came are kept and
 *       counted, and RFC 2033 section 5 has the rest taken as temporary
 *       failures.
 *
 * @param[in,out] _client    a client in D_SMTP_CLIENT_MAIL.
 * @param[in]     _message   the message, headers included.
 * @param[in]     _length    its length.
 * @param[out]    _replies   storage for the final replies, or NULL.
 * @param[in]     _capacity  entries `_replies` holds; replies past it are
 *                           read and not kept.
 * @param[out]    _count     how many final replies came, or NULL.
 * @return D_SMTP_OK when at least one final reply is positive, the last
 *         reply read in `_client->reply`; D_SMTP_ERROR_REJECTED when none
 *         is, the last refusal there; D_SMTP_ERROR_INVALID_ARGUMENT;
 *         D_SMTP_ERROR_STATE; D_SMTP_ERROR_LINE_TOO_LONG for a line over
 *         998 bytes; or a transport error.
 */
enum dj_smtp_error
d_smtp_client_data_replies(
    struct dj_smtp_client*           _client,
    const char*                      _message,
    size_t                           _length,
    struct dj_smtp_recipient_status* _replies,
    size_t                           _capacity,
    size_t*                          _count
);

/**
 * @brief Carries out a whole transaction: MAIL, every RCPT, DATA and the
 *        message - batched in one write when the server offers PIPELINING.
 *
 * @note The message is delivered if at least one recipient is accepted;
 *       the report says which were refused. When no recipient is accepted,
 *       or MAIL or DATA is refused, the transaction is reset and the reply
 *       that refused it is left in `_client->reply`.
 * @note In LMTP each recipient accepted has a final reply of its own, which
 *       the report's `deliveries` keep, and the call succeeds when one of
 *       them is positive; in SMTP the one reply to the data stands for
 *       every recipient accepted.
 *
 * @param[in,out] _client    a client in D_SMTP_CLIENT_READY.
 * @param[in]     _envelope  sender, recipients and extension flags.
 * @param[in]     _message   the message, headers included.
 * @param[in]     _length    its length.
 * @param[out]    _report    per-recipient results, or NULL.
 * @return D_SMTP_OK, or any error of d_smtp_client_mail(),
 *         d_smtp_client_rcpt() or d_smtp_client_data().
 */
enum dj_smtp_error
d_smtp_client_send(
    struct dj_smtp_client*         _client,
    const struct dj_smtp_envelope* _envelope,
    const char*                    _message,
    size_t                         _length,
    struct dj_smtp_send_report*    _report
);

// 3.4    Session control
//------------------------------------------------------------------------------
// RSET, NOOP and QUIT - each returns D_SMTP_OK on a 2yz reply,
// D_SMTP_ERROR_REJECTED otherwise, D_SMTP_ERROR_STATE out of sequence, or a
// transport error. QUIT leaves the client in D_SMTP_CLIENT_QUIT either way.
/**
 * @brief Sends RSET, ending the transaction in progress.
 *
 * @param[in,out] _client  the client.
 * @return D_SMTP_OK on a 2yz reply; D_SMTP_ERROR_REJECTED on any other;
 *         D_SMTP_ERROR_STATE out of sequence; or a transport error.
 */
enum dj_smtp_error
d_smtp_client_reset(
    struct dj_smtp_client* _client
);

/**
 * @brief Sends NOOP.
 *
 * @param[in,out] _client  the client.
 * @return D_SMTP_OK on a 2yz reply; D_SMTP_ERROR_REJECTED on any other;
 *         D_SMTP_ERROR_STATE out of sequence; or a transport error.
 */
enum dj_smtp_error
d_smtp_client_noop(
    struct dj_smtp_client* _client
);

/**
 * @brief Sends QUIT, ending the session.
 *
 * @param[in,out] _client  the client; in D_SMTP_CLIENT_QUIT after, whatever the
 *                         reply.
 * @return D_SMTP_OK on a 2yz reply; D_SMTP_ERROR_REJECTED on any other;
 *         D_SMTP_ERROR_STATE out of sequence; or a transport error.
 */
enum dj_smtp_error
d_smtp_client_quit(
    struct dj_smtp_client* _client
);

/**
 * @brief Ends the session without QUIT.
 *
 * @note The TLS session the client made sends close_notify and is released, and
 *       a connection connect() opened is closed; an attached one is left to its
 *       owner. The last reply is kept.
 *
 * @param[in,out] _client  the client; NULL is ignored, and closing twice is
 *                         harmless.
 */
void
d_smtp_client_close(
    struct dj_smtp_client* _client
);

// 3.5    Queries
//------------------------------------------------------------------------------
// d_smtp_client_tls_session - the TLS session this client made, which tells
// what was negotiated and, after D_SMTP_ERROR_TLS, why it failed; NULL
// before one was made, after close, or for NULL
/**
 * @brief Gives the TLS session a client made.
 *
 * @param[in] _client  the client.
 * @return the session, borrowed: it tells what was negotiated and, after
 *         D_SMTP_ERROR_TLS, why it failed; NULL before one was made, after
 *         close, and for NULL.
 */
const struct dj_tls_session*
d_smtp_client_tls_session(
    const struct dj_smtp_client* _client
);

/**
 * @brief Appends this end's identity for EHLO: the machine's fully
 *        qualified name, or failing that an address literal of the
 *        connection's local address (RFC 5321 section 4.1.4).
 *
 * @param[in]     _connection  the session's connection.
 * @param[in,out] _buffer      receives the identity.
 * @return D_SMTP_OK; D_SMTP_ERROR_INVALID_ARGUMENT for a NULL argument;
 *         D_SMTP_ERROR_UNSUPPORTED when the name is not fully qualified and
 *         the connection knows no local address; or
 *         D_SMTP_ERROR_LINE_TOO_LONG.
 */
enum dj_smtp_error
d_smtp_client_identity(
    const struct dj_net_connection* _connection,
    struct dj_smtp_buffer*          _buffer
);

D_EXTERN_C_END

#elif (D_INTERNAL_NET_REQUIRE_BACKENDS == 1)
    #error "smtp_client.h: no 64-bit integer type (D_INTERNAL_NET_HAS_INT64)"
#endif  // D_INTERNAL_NET_HAS_INT64


#endif  // DJINTERP_C_NET_SMTP_CLIENT_H
