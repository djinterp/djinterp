/*******************************************************************************
* djinterp [net]                                                   smtp_server.h
*
* djinterp SMTP server.
*   The receiving side of RFC 5321 as a session engine: d_smtp_server_session()
* runs one connection, from greeting to QUIT, over any net.h connection, and
* hands each accepted message to the caller's handler. It advertises and
* implements PIPELINING, SIZE, 8BITMIME, ENHANCEDSTATUSCODES and SMTPUTF8,
* plus STARTTLS when a server context of the TLS kernel is configured, and
* AUTH PLAIN and LOGIN when the handler can check credentials.
*   The engine owns no sockets and no threads. A caller accepts connections
* (tcp.h's listeners serve) and decides how sessions run in parallel; the
* C++ facade, smtp.hpp, runs each on a thread of its own.
*   A configuration that names D_SMTP_DIALECT_LMTP serves LMTP (RFC 2033),
* as net/lmtp's server: LHLO in place of EHLO and HELO, which it refuses;
* 503 for DATA with no recipient accepted; and, for the data, one reply for
* each recipient accepted, in the order of their RCPTs, from the handler's
* `deliver` when it has one, and otherwise its `message`'s one verdict for
* all.
*   Hardening: plaintext pipelined behind STARTTLS is discarded (the
* CVE-2011-0411 injection) and the session starts over after the upgrade;
* only CRLF "." CRLF ends message data, closing the SMTP-smuggling ambiguity
* of bare line feeds; AUTH is withheld from plaintext sessions unless allowed;
* message size and recipient count are bounded; and a client that keeps
* erring is dropped.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/net/c/smtp/smtp_server.h"
*     struct dj_smtp_server_config  cfg;
*     struct dj_smtp_server_handler h;
*     d_smtp_server_config_init(&cfg);
*     d_smtp_server_handler_init(&h);
*     h.message = on_message;  h.context = state;
*     d_smtp_server_session(connection, &cfg, &h);
*   once per accepted connection, from greeting to QUIT. The engine owns no
* sockets or threads; the caller accepts and decides how sessions run.
*
* OPTIONS
* -------
*   Each session's dj_smtp_server_config: domain, max_message_size and
* max_recipients, tls, auth_mechanisms, require_tls and require_auth,
* allow_insecure_auth, secure, and dialect (D_SMTP_DIALECT_LMTP serves LMTP);
* and the handler's mail, rcpt, message, auth and deliver callbacks.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/net/c/smtp/smtp_server.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.26
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONFIGURATION
    -------------
    1.  Limits
    2.  Server configuration
         1.  dj_smtp_server_config
2.  HANDLERS
    --------
    1.  Session view
         1.  dj_smtp_session_info
    2.  Callbacks
    3.  Handler table
         1.  dj_smtp_server_handler
3.  SESSIONS
    --------
    1.  Initialization
    2.  Running a session
*/

#ifndef DJINTERP_C_NET_SMTP_SERVER_H
#define DJINTERP_C_NET_SMTP_SERVER_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../../../../c/djinterp.h"  // framework root
#include "../net_common.h"           // dj_net_connection
#include "../tls/tls.h"              // dj_tls_context
#include "./smtp_common.h"           // dj_smtp_error


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  CONFIGURATION
//==============================================================================
// what a server calls itself, what it accepts, and what it demands.

// 1.1    Limits
//------------------------------------------------------------------------------
// D_SMTP_SERVER_MESSAGE_MAX
//   constant: default largest message accepted, advertised as SIZE (10 MiB).
#define D_SMTP_SERVER_MESSAGE_MAX     10485760u

// D_SMTP_SERVER_RECIPIENTS_MAX
//   constant: default recipients per message - the minimum RFC 5321 section
// 4.5.3.1.8 requires a server to accept.
#define D_SMTP_SERVER_RECIPIENTS_MAX  100u

// D_SMTP_SERVER_ERRORS_MAX
//   constant: syntax and sequence errors tolerated before the session is
// dropped with 421.
#define D_SMTP_SERVER_ERRORS_MAX      10u

// 1.2    Server configuration
//------------------------------------------------------------------------------
// 1.2.1
// dj_smtp_server_config
//   struct: one server's settings. Strings, and `tls`, are borrowed and must
// outlive every session that uses them. `tls` is a server context of the
// TLS kernel - its certificate, its key, and what it asks of clients -
// and STARTTLS is offered only with one. `dialect` is the protocol served.
struct dj_smtp_server_config
{
    const char*                  domain;               // name in replies
    size_t                       max_message_size;     // bytes; SIZE
    size_t                       max_recipients;       // per message
    const struct dj_tls_context* tls;                  // NULL: no STARTTLS
    unsigned int                 auth_mechanisms;      // PLAIN and/or LOGIN
    bool                         require_tls;          // MAIL needs TLS first
    bool                         require_auth;         // MAIL needs AUTH first
    bool                         allow_insecure_auth;  // AUTH without TLS
    bool                         secure;               // already encrypted
    enum dj_smtp_dialect         dialect;              // SMTP, or LMTP
};


//==============================================================================
// 2.  HANDLERS
//==============================================================================
// the server decides nothing about mail on its own: senders, recipients and
// messages go to the caller's callbacks, which answer with 0 to accept or a
// 4yz or 5yz reply code to refuse. The server supplies the enhanced status
// and text; a code outside 400-599 is treated as a local error (451).

// 2.1    Session view
//------------------------------------------------------------------------------
// 2.1.1
// dj_smtp_session_info
//   struct: what a callback may know about its session. Every pointer is
// valid only for the duration of the callback.
struct dj_smtp_session_info
{
    const char*        client_domain;    // EHLO, HELO or LHLO argument
    const char*        user;             // authenticated identity, or NULL
    const char*        sender;           // open transaction's reverse-path,
                                         // "" for the null sender, or NULL
    const char* const* recipients;       // forward-paths accepted so far
    size_t             recipient_count;
    bool               secure;           // TLS is active
    bool               eight_bit;        // BODY=8BITMIME was declared
    bool               utf8;             // SMTPUTF8 was declared
};

// 2.2    Callbacks
//------------------------------------------------------------------------------
// dj_smtp_server_mail_fn
//   function type: decides on the sender of a new transaction.
typedef unsigned int (*dj_smtp_server_mail_fn)(
                         void*                             _context,
                         const struct dj_smtp_session_info* _session,
                         const char*                       _sender);

// dj_smtp_server_rcpt_fn
//   function type: decides on one recipient.
typedef unsigned int (*dj_smtp_server_rcpt_fn)(
                         void*                             _context,
                         const struct dj_smtp_session_info* _session,
                         const char*                       _recipient);

// dj_smtp_server_message_fn
//   function type: takes delivery of a complete message - transparency
// removed, every line ending CRLF, and NUL-terminated for convenience.
typedef unsigned int (*dj_smtp_server_message_fn)(
                         void*                             _context,
                         const struct dj_smtp_session_info* _session,
                         const char*                       _data,
                         size_t                            _length);

// dj_smtp_server_deliver_fn
//   function type: takes delivery of a complete message for one recipient,
// as LMTP does: called once for each recipient accepted, in the order of
// their RCPTs, `_index` being the recipient's place among them, and its
// answer is that recipient's reply. The data is as `message` has it.
typedef unsigned int (*dj_smtp_server_deliver_fn)(
                         void*                             _context,
                         const struct dj_smtp_session_info* _session,
                         size_t                            _index,
                         const char*                       _recipient,
                         const char*                       _data,
                         size_t                            _length);

// dj_smtp_server_auth_fn
//   function type: checks a user and password; true accepts.
typedef bool         (*dj_smtp_server_auth_fn)(void*       _context,
                                               const char* _user,
                                               const char* _secret);

// 2.3    Handler table
//------------------------------------------------------------------------------
// 2.3.1
// dj_smtp_server_handler
//   struct: the callbacks and the context passed to each.
struct dj_smtp_server_handler
{
    void*                     context;
    dj_smtp_server_mail_fn    mail;      // NULL: every sender accepted
    dj_smtp_server_rcpt_fn    rcpt;      // NULL: every recipient accepted
    dj_smtp_server_message_fn message;   // NULL: accepted and discarded
    dj_smtp_server_auth_fn    auth;      // NULL: AUTH is not offered
    dj_smtp_server_deliver_fn deliver;   // LMTP's; NULL: `message` for all
};


//==============================================================================
// 3.  SESSIONS
//==============================================================================

// 3.1    Initialization
//------------------------------------------------------------------------------
// defaults - neither fails, NULL is ignored. A configuration starts as
// "localhost" with the D_SMTP_SERVER_* limits, PLAIN and LOGIN, no context,
// no requirements, and SMTP; a handler starts with every callback NULL.
/**
 * @brief Fills a server's configuration with the defaults.
 *
 * @note The defaults: "localhost", the D_SMTP_SERVER_* limits, PLAIN and LOGIN,
 *       no TLS context, nothing required, AUTH in the clear refused, and SMTP's
 *       dialect.
 *
 * @param[out] _config  the configuration; NULL is ignored.
 */
void
d_smtp_server_config_init(
    struct dj_smtp_server_config* _config
);

/**
 * @brief Empties a handler: no context and every callback NULL.
 *
 * @note With it, every sender and recipient is accepted, a message accepted and
 *       discarded, and AUTH not offered.
 *
 * @param[out] _handler  the handler; NULL is ignored.
 */
void
d_smtp_server_handler_init(
    struct dj_smtp_server_handler* _handler
);

// 3.2    Running a session
//------------------------------------------------------------------------------
/**
 * @brief Serves one connection, from the 220 greeting until QUIT or until
 *        the connection fails, in the configuration's dialect.
 *
 * @note STARTTLS makes a TLS session of the TLS kernel over the connection,
 *       from the configuration's context, and the session then runs over
 *       it. That TLS session is the session's own: as the session ends it
 *       sends close_notify, unless it failed or the client closed it
 *       first, and it is released whatever the outcome. The connection is
 *       never closed: the caller that opened it decides its fate.
 *
 * @param[in,out] _connection  the connection, with net.h's four required
 *                             operations; borrowed.
 * @param[in]     _config      the server's settings; `domain` must be
 *                             valid, and `tls`, when set, a server's.
 * @param[in]     _handler     the caller's callbacks.
 * @return D_SMTP_OK when the client said QUIT; D_SMTP_ERROR_INVALID_ARGUMENT
 *         for bad arguments; D_SMTP_ERROR_OUT_OF_MEMORY; D_SMTP_ERROR_PROTOCOL
 *         when the client was dropped for errors; D_SMTP_ERROR_TLS when the
 *         TLS session STARTTLS made failed, in its handshake or after; or
 *         what the connection reported - D_SMTP_ERROR_CLOSED,
 *         D_SMTP_ERROR_TIMED_OUT, D_SMTP_ERROR_TRANSPORT.
 */
enum dj_smtp_error
d_smtp_server_session(
    struct dj_net_connection*            _connection,
    const struct dj_smtp_server_config*  _config,
    const struct dj_smtp_server_handler* _handler
);

D_EXTERN_C_END


#endif  // DJINTERP_C_NET_SMTP_SERVER_H
