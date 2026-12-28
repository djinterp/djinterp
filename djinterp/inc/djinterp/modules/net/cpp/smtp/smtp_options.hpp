/*******************************************************************************
* djinterp [net]                                                smtp_options.hpp
*
* How a C++ SMTP client connects and a server listens.
*   The options of smtp.hpp's clients and servers, in a header of their own,
* the C++ twin of smtp_client_options.h: DClientOptions, DAttachOptions and
* DServerOptions, with owned strings and the kernel's defaults, the
* DTlsOptions they hold, and the scoped enums they take, DSecurity and
* DDialect. smtp.hpp includes this header, and lmtp.hpp's options derive from
* its.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/net/cpp/smtp/smtp_options.hpp"
*     djinterp::net::smtp::DClientOptions o;
*     o.host = "mail.example";
*     o.tls.ca_file = "/etc/ssl/ca.pem";
*   then hand them to smtp.hpp's DClient::open.
*
* OPTIONS
* -------
*   DClientOptions: host and port, mode (DSecurity::starttls by default), tls,
* helo_domain, the two timeouts, allow_insecure_auth, dialect and local;
* DAttachOptions; DServerOptions; and DTlsOptions, the TLS each holds.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. The defaults are the SMTP kernel's.
* Where D_INTERNAL_NET_HAS_INT64 is 0, with no 64-bit integer type, it
* compiles to nothing, as smtp.hpp does.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/modules/net/cpp/smtp/smtp_options.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  VOCABULARY
    ----------
    1.  Enumerations
         1.  DSecurity
         2.  DDialect
2.  OPTIONS
    -------
    1.  TLS
         1.  DTlsOptions
    2.  Client
         1.  DClientOptions
         2.  DAttachOptions
    3.  Server
         1.  DServerOptions
*/

#ifndef DJINTERP_NET_SMTP_OPTIONS_HPP
#define DJINTERP_NET_SMTP_OPTIONS_HPP 1

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
// djinterp
#include "../../../../cpp/djinterp.hpp"  // framework root
#include "../tls/tls.hpp"                // DTlsLease
// the C kernel comes after tls.hpp, as in smtp.hpp: GCC's <stdbool.h> must
// not be seen before the C++ headers it would break
#include "../../c/net_common.h"                // D_INTERNAL_NET_HAS_INT64
#include "../../c/smtp/smtp_common.h"          // D_SMTP_DIALECT_*, AUTH_*
#include "../../c/smtp/smtp_client_options.h"  // D_SMTP_SECURITY_*
#include "../../c/smtp/smtp_server.h"          // D_SMTP_SERVER_*_MAX
#include "../../c/tls/tls.h"                   // dj_tls_context

// 64-bit floor: smtp.hpp's, whose options these are
#if (D_INTERNAL_NET_HAS_INT64 == 1)

NS_DJINTERP
NS_NET
D_NAMESPACE(smtp)


//==============================================================================
// 1.  VOCABULARY
//==============================================================================

// 1.1    Enumerations
//------------------------------------------------------------------------------
// 1.1.1
// DSecurity
//   enum: dj_smtp_security, scoped; `starttls` fails closed.
struct DSecurity
{
    enum value
    {
        none              = D_SMTP_SECURITY_NONE,
        starttls_optional = D_SMTP_SECURITY_STARTTLS_OPTIONAL,
        starttls          = D_SMTP_SECURITY_STARTTLS,
        tls               = D_SMTP_SECURITY_TLS
    };
};

// 1.1.2
// DDialect
//   enum: dj_smtp_dialect, scoped: SMTP, or LMTP (RFC 2033), which greets
// with LHLO and gives a final reply to the data for each recipient.
struct DDialect
{
    enum value
    {
        smtp = D_SMTP_DIALECT_SMTP,
        lmtp = D_SMTP_DIALECT_LMTP
    };
};


//==============================================================================
// 2.  OPTIONS
//==============================================================================

// 2.1    TLS
//------------------------------------------------------------------------------
// 2.1.1
// DTlsOptions
//   struct: how TLS is made. By default the facade makes a context of the
// TLS kernel from these fields with the OpenSSL-family engine - a client
// checks the server against `ca_file`, or the system's trust store when it
// is empty, unless `verify_peer` is false; a server presents its
// certificate and key. `context` opts out of all that: a context of the
// caller's own, of any engine, borrowed for as long as any session made
// with it lasts, stands in for every field but `server_name`. `lease` does
// the same with a DTlsContext's live context (tls_context::lease()), which
// each session made with it holds, so a C++ program configures TLS once;
// `context` is used before it. Empty strings mean "not set".
struct DTlsOptions
{
    /**
     * @brief Makes the defaults: the peer verified against the system's trust,
     *        with no files, no name of its own, and no context or lease.
     */
    DTlsOptions()
        : server_name(),
          ca_file(),
          certificate_file(),
          private_key_file(),
          verify_peer(true),
          context(D_NULLPTR),
          lease()
    {}

    std::string             server_name;       // client: defaults to the host
    std::string             ca_file;           // client: empty for the system
    std::string             certificate_file;  // server
    std::string             private_key_file;  // server
    bool                    verify_peer;       // client
    const ::dj_tls_context* context;           // the caller's own, or null
    DTlsLease               lease;             // a DTlsContext's, or empty
};

// 2.2    Client
//------------------------------------------------------------------------------
// 2.2.1
// DClientOptions
//   struct: dj_smtp_client_options with owned strings and the same defaults.
// With `local`, `host` is a unix-domain socket's path and `port` is unused,
// as LMTP's servers are commonly offered; there the name for TLS to check
// is `tls.server_name`'s alone, and without one an optional upgrade to a
// server the context would verify is not attempted.
struct DClientOptions
{
    /**
     * @brief Makes the defaults: STARTTLS required, the dialect SMTP, no host
     *        and the default port, the default timeouts, insecure AUTH refused,
     *        over TCP.
     */
    DClientOptions()
        : host(),
          port(0u),
          mode(smtp::DSecurity::starttls),
          tls(),
          helo_domain(),
          connect_timeout_ms(D_SMTP_CLIENT_CONNECT_TIMEOUT_MS),
          io_timeout_ms(D_SMTP_CLIENT_IO_TIMEOUT_MS),
          allow_insecure_auth(false),
          dialect(smtp::DDialect::smtp),
          local(false)
    {}

    std::string            host;
    unsigned int           port;
    smtp::DSecurity::value mode;
    DTlsOptions            tls;
    std::string            helo_domain;
    long                   connect_timeout_ms;
    long                   io_timeout_ms;
    bool                   allow_insecure_auth;
    smtp::DDialect::value  dialect;
    bool                   local;
};

// 2.2.2
// DAttachOptions
//   struct: what open() and attach() take with a caller's stream: whether it
// is already encrypted, the identity to announce, whether AUTH may run
// without TLS (decision 107 of the register), and the dialect.
struct DAttachOptions
{
    /**
     * @brief Makes the defaults: a plain connection, SMTP's dialect, insecure
     *        AUTH refused.
     */
    DAttachOptions()
        : secure(false),
          helo_domain(),
          allow_insecure_auth(false),
          dialect(smtp::DDialect::smtp)
    {}

    bool                  secure;
    std::string           helo_domain;
    bool                  allow_insecure_auth;
    smtp::DDialect::value dialect;
};

// 2.3    Server
//------------------------------------------------------------------------------
// 2.3.1
// DServerOptions
//   struct: dj_smtp_server_config with owned strings, plus implicit TLS and
// the I/O limit for accepted connections. With a certificate and key in
// `tls`, or a context of the caller's, the server offers STARTTLS, or
// speaks TLS from the first byte when `implicit_tls`; with neither, it
// offers no TLS at all. `dialect` is the one its sessions speak.
struct DServerOptions
{
    /**
     * @brief Makes the defaults: the domain "localhost", the default message
     *        and recipient caps, no TLS, PLAIN and LOGIN offered, neither TLS
     *        nor AUTH required, insecure AUTH refused, the default timeout,
     *        SMTP's dialect.
     */
    DServerOptions()
        : domain("localhost"),
          max_message_size(D_SMTP_SERVER_MESSAGE_MAX),
          max_recipients(D_SMTP_SERVER_RECIPIENTS_MAX),
          tls(),
          implicit_tls(false),
          auth_mechanisms(D_SMTP_AUTH_PLAIN | D_SMTP_AUTH_LOGIN),
          require_tls(false),
          require_auth(false),
          allow_insecure_auth(false),
          io_timeout_ms(D_SMTP_CLIENT_IO_TIMEOUT_MS),
          dialect(smtp::DDialect::smtp)
    {}

    std::string           domain;
    std::size_t           max_message_size;
    std::size_t           max_recipients;
    DTlsOptions           tls;
    bool                  implicit_tls;
    unsigned int          auth_mechanisms;
    bool                  require_tls;
    bool                  require_auth;
    bool                  allow_insecure_auth;
    long                  io_timeout_ms;
    smtp::DDialect::value dialect;
};

NS_END  // smtp
NS_END  // net
NS_END  // djinterp

#endif  // D_INTERNAL_NET_HAS_INT64


#endif  // DJINTERP_NET_SMTP_OPTIONS_HPP
