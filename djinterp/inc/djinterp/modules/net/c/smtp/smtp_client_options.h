/*******************************************************************************
* djinterp [net]                                           smtp_client_options.h
*
* How an SMTP client connects and secures its channel.
*   The options of smtp_client.h's connects and attaches, in a header of their
* own, which smtp_client.h includes and lmtp_client.h and smtp.hpp's
* DClientOptions read: the host and port, the security mode, the TLS context
* and server name, the HELO domain, the timeouts, AUTH without TLS, the
* dialect, and a local socket; an attached client's stream security, identity
* and dialect.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/net/c/smtp/smtp_client_options.h"
*     struct dj_smtp_client_options o;
*     d_smtp_client_options_init(&o);
*     o.host = "mail.example";
*     o.tls  = context;
*   then hand them to smtp_client.h's d_smtp_client_connect.
*
* OPTIONS
* -------
*   dj_smtp_client_options, with enum dj_smtp_security and the
* D_SMTP_CLIENT_*_TIMEOUT_MS defaults, and dj_smtp_client_attach_options;
* d_smtp_client_options_init and d_smtp_client_attach_options_init fill them
* with the defaults.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. The initializers are defined in
* smtp_client.c.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/net/c/smtp/smtp_client_options.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONSTANTS
    ---------
    1.  Defaults
         1.  D_SMTP_CLIENT_CONNECT_TIMEOUT_MS
         2.  D_SMTP_CLIENT_IO_TIMEOUT_MS
2.  TYPES
    -----
    1.  Security modes
         1.  dj_smtp_security
    2.  Options
         1.  dj_smtp_client_options
         2.  dj_smtp_client_attach_options
3.  OPERATIONS
    ----------
    1.  Initialization
         1.  d_smtp_client_options_init
         2.  d_smtp_client_attach_options_init
*/

#ifndef DJINTERP_C_NET_SMTP_CLIENT_OPTIONS_H
#define DJINTERP_C_NET_SMTP_CLIENT_OPTIONS_H 1

// std
#include <stdbool.h>  // bool
// djinterp
#include "../../../../c/djinterp.h"  // framework root
#include "../tls/tls.h"              // dj_tls_context
#include "./smtp_common.h"           // dj_smtp_dialect


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  CONSTANTS
//==============================================================================

// 1.1    Defaults
//------------------------------------------------------------------------------
// 1.1.1
// D_SMTP_CLIENT_CONNECT_TIMEOUT_MS
//   constant: default limit on each connection attempt.
#define D_SMTP_CLIENT_CONNECT_TIMEOUT_MS  30000L

// 1.1.2
// D_SMTP_CLIENT_IO_TIMEOUT_MS
//   constant: default limit on each read and write - the five minutes RFC
// 5321 section 4.5.3.2 recommends for most replies.
#define D_SMTP_CLIENT_IO_TIMEOUT_MS       300000L


//==============================================================================
// 2.  TYPES
//==============================================================================

// 2.1    Security modes
//------------------------------------------------------------------------------
// 2.1.1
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

// 2.2    Options
//------------------------------------------------------------------------------
// 2.2.1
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

// 2.2.2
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
// 3.  OPERATIONS
//==============================================================================

// 3.1    Initialization
//------------------------------------------------------------------------------
// 3.1.1
// d_smtp_client_options_init
//   function: fills a client's options with the defaults: SMTP over TCP,
// STARTTLS, no TLS context, the D_SMTP_CLIENT_*_TIMEOUT_MS limits, and AUTH in
// the clear refused; a NULL argument is ignored.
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

// 3.1.2
// d_smtp_client_attach_options_init
//   function: sets attach options to their defaults: a plaintext stream, no
// identity yet, and no AUTH without TLS; a NULL argument is ignored.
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

D_EXTERN_C_END


#endif  // DJINTERP_C_NET_SMTP_CLIENT_OPTIONS_H
