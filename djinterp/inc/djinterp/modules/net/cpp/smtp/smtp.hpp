/*******************************************************************************
* djinterp [net]                                                        smtp.hpp
*
* djinterp SMTP - C++ facade.
*   The C++ face of the SMTP kernel in net/smtp. It derives from the kernel
* rather than re-implementing it: statuses and capabilities are the kernel's
* own structs extended with C++ accessors, the enumerations carry the
* kernel's values, and the client and server hold the kernel's session
* state, lowering std::string arguments into it and lifting replies back out
* as owning values. What the facade adds is ownership - RAII over the
* kernel's sessions, the connections it is given, and the TLS contexts it
* makes - failure by value through re_std::expected, a server that runs
* each session on a thread of its own behind a tcp.h listener, and sessions
* over any net::DConnection, through net.hpp's adapter, which STARTTLS can
* secure like any other.
*   TLS is the TLS kernel's. By default the facade makes a context from
* DTlsOptions with the OpenSSL-family engine, where the build has one; a
* caller who wants another engine, pins, ALPN or a version floor makes a
* context of their own and passes it instead.
*   Nothing here throws on the SMTP path. Callbacks the C kernel invokes are
* guarded, so where exceptions are enabled one thrown by a handler becomes a
* 451 reply instead of crossing the C boundary.
*   C++98 and later. A client opens its session in place at every level, and
* from C++11 connect() and attach() also return one, which only C++11 can
* move; results are re_std::expected, named per payload (DReplyResult and
* the rest) at every level and also DResult<T> from C++11. Handlers are
* re_std::function, message bodies re_std::string_view, and the server's
* threads, lock and condition are dmutex.h's. Enumerations are scoped in
* structs (decision 3.4): smtp::DError::value. Link smtp's C sources,
* net_common.c, tcp.c, the TLS kernel and its OpenSSL-family engine, net's
* codec, sink_common.c and dmutex.c, with the TLS library. The client holds
* the kernel's TLS session, so the header needs a 64-bit integer type, and
* compiles to nothing where the build has none, as smtp_client.h does.
*   The kernel speaks LMTP (RFC 2033) as a dialect of its own, and so does
* the facade: options name the dialect, a send's report holds the final
* reply each recipient was given, and a handler can answer each recipient
* after the data. lmtp/lmtp.hpp is LMTP's own face over this one.
*
*   Where D_INTERNAL_NET_HAS_INT64 is 0, with no 64-bit integer type, it
* compiles to nothing, unless D_CFG_NET_REQUIRE_BACKENDS asks for an #error
* (decision 101 of the register).
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/net/cpp/smtp/smtp.hpp"
*     smtp::DClientOptions o;
*     o.host = "smtp.example.com";
*     smtp::DClient c;
*     smtp::DVoidResult opened = c.open(o);
*     smtp::DReplyResult authed = c.authenticate(credentials);
*     smtp::DReportResult sent = c.send(envelope, message);
*     c.quit();
*   A server takes DServerOptions and a DServerHandler, then listen or
* listen_local, and runs each session on a thread of its own.
*
* OPTIONS
* -------
*   A client's DClientOptions: host and port, mode (DSecurity::starttls by
* default, starttls_optional, tls or none), tls, helo_domain, the two timeouts,
* allow_insecure_auth, dialect and local. A server's DServerOptions, and its
* handler's on_mail, on_rcpt, on_message, on_auth and on_deliver.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. The knobs that reach it are the SMTP
* kernel's and the TLS kernel's (cfg_tls.h). Where D_INTERNAL_NET_HAS_INT64 is
* 0, with no 64-bit integer type, it compiles to nothing, unless
* D_CFG_NET_REQUIRE_BACKENDS asks for an #error (decision 101 of the register).
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/modules/net/cpp/smtp/smtp.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.26
*                                                            revised: 2026.12.15
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  VOCABULARY
    ----------
    1.  Enumerations
         1.  DError
         2.  DSecurity
         3.  DMechanism
         4.  DExtension
         5.  DDialect
    2.  Status and capabilities
         1.  DStatus
         2.  DCapabilities
    3.  Replies and failures
         1.  DReply
         2.  DFailure
         3.  DReplyResult
             DReportResult
             DPortResult
             DVoidResult
             DResult
2.  CLIENT
    ------
    1.  Options
         1.  DTlsOptions
         2.  DClientOptions
         3.  DAttachOptions
         4.  DCredentials
    2.  Transactions
         1.  DEnvelope
         2.  DRecipientResult
         3.  DSendReport
    3.  Client
         1.  DClient
         2.  send
3.  SERVER
    ------
    1.  Options and handlers
         1.  DServerOptions
         2.  DSession
         3.  DServerHandler
    2.  Server
         1.  DServer
*/

#ifndef DJINTERP_NET_SMTP_HPP
#define DJINTERP_NET_SMTP_HPP 1

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../../../../cpp/djinterp.hpp"  // framework root
#include "../net_common.hpp"             // net::DConnection
#include "../../config/c/cfg_net.h"      // D_INTERNAL_NET_REQUIRE_BACKENDS
// the C kernel comes after net.hpp: in C++, GCC's <stdbool.h> defines _Bool
// as a macro, which breaks the `_Bool` template parameter of
// core/binary/decode.hpp (reached through net.hpp) if it is seen first
// djinterp
#include "../../c/smtp/smtp.h"   // the C SMTP kernel
#include "../../c/net_common.h"  // D_INTERNAL_NET_HAS_INT64
#include "../../c/tls/tls.h"     // dj_tls_context
#include "../tls/tls.hpp"        // DTlsLease
#if (D_MOVE_ENABLED == 1)
    // std
    #include <memory>  // std::unique_ptr, for attach
#endif  // D_MOVE_ENABLED
// re_std
#include "../../../../../re_std/cpp/expected/expected.hpp"  // re_std::expected
#include "../../../../../re_std/cpp/functional/function.hpp"  // re_std::function
#include "../../../../../re_std/cpp/string_view/string_view_typedefs.hpp"  // string_view

// 64-bit floor: this header needs a 64-bit integer type, and compiles to
// nothing where the build has none - ISO strict C++98 wherever int64_t is
// `long long`: a 32-bit target, 64-bit Windows or macOS (the owner's ruling of
// 2026.10.03 on round 3's question 1, (a)). The answer is net_common.h's, taken
// once per translation unit, so that net's gated headers agree.
#if (D_INTERNAL_NET_HAS_INT64 == 1)

NS_DJINTERP
NS_NET
D_NAMESPACE(smtp)

// forward declarations
struct DSendReport;

NS_INTERNAL

    // DClientState, DServerState
    //   struct: the kernel sessions behind client and server (smtp.cpp).
    struct DClientState;
    struct DServerState;

NS_END  // internal


//==============================================================================
// 1.  VOCABULARY
//==============================================================================
// the kernel's vocabulary in C++ dress. Every enumerator is the kernel's own
// value, so crossing between the two is a cast, never a table. Each
// enumeration is scoped in a struct at every level (decision 3.4): the type
// of an error is DError::value.

// 1.1    Enumerations
//------------------------------------------------------------------------------
// 1.1.1
// DError
//   enum: dj_smtp_error, scoped.
struct DError
{
    enum value
    {
        none             = D_SMTP_OK,
        invalid_argument = D_SMTP_ERROR_INVALID_ARGUMENT,
        state            = D_SMTP_ERROR_STATE,
        out_of_memory    = D_SMTP_ERROR_OUT_OF_MEMORY,
        resolve          = D_SMTP_ERROR_RESOLVE,
        connect          = D_SMTP_ERROR_CONNECT,
        timed_out        = D_SMTP_ERROR_TIMED_OUT,
        transport        = D_SMTP_ERROR_TRANSPORT,
        closed           = D_SMTP_ERROR_CLOSED,
        tls              = D_SMTP_ERROR_TLS,
        protocol         = D_SMTP_ERROR_PROTOCOL,
        line_too_long    = D_SMTP_ERROR_LINE_TOO_LONG,
        rejected         = D_SMTP_ERROR_REJECTED,
        unsupported      = D_SMTP_ERROR_UNSUPPORTED,
        auth             = D_SMTP_ERROR_AUTH,
        insecure         = D_SMTP_ERROR_INSECURE
    };
};

// 1.1.2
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

// 1.1.3
// DMechanism
//   enum: dj_smtp_auth, scoped; `automatic` picks the best password
// mechanism offered.
struct DMechanism
{
    enum value
    {
        automatic = D_SMTP_AUTH_NONE,
        plain     = D_SMTP_AUTH_PLAIN,
        login     = D_SMTP_AUTH_LOGIN,
        cram_md5  = D_SMTP_AUTH_CRAM_MD5,
        xoauth2   = D_SMTP_AUTH_XOAUTH2
    };
};

// 1.1.4
// DExtension
//   enum: dj_smtp_extension, scoped.
struct DExtension
{
    enum value
    {
        pipelining            = D_SMTP_EXTENSION_PIPELINING,
        size                  = D_SMTP_EXTENSION_SIZE,
        eight_bit_mime        = D_SMTP_EXTENSION_8BITMIME,
        starttls              = D_SMTP_EXTENSION_STARTTLS,
        auth                  = D_SMTP_EXTENSION_AUTH,
        enhanced_status_codes = D_SMTP_EXTENSION_ENHANCEDSTATUSCODES,
        smtputf8              = D_SMTP_EXTENSION_SMTPUTF8,
        chunking              = D_SMTP_EXTENSION_CHUNKING,
        dsn                   = D_SMTP_EXTENSION_DSN
    };
};

// 1.1.5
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

/**
 * @brief A short label for an error.
 *
 * @note O(1).
 *
 * @param[in] _error  the error.
 * @return the kernel's phrase for it; never NULL.
 */
D_NODISCARD
const char*
to_string(
    DError::value _error
) D_NOEXCEPT;

/**
 * @brief The DIoError an error maps to, by the rules net.h gives with
 *        dj_net_error.
 *
 * @param[in] _error  the error.
 * @return net's value of the kernel's net error.
 */
D_NODISCARD
DIoError::value
to_net(
    DError::value _error
) D_NOEXCEPT;

// 1.2    Status and capabilities
//------------------------------------------------------------------------------
// 1.2.1
// DStatus
//   struct: an RFC 3463 enhanced status - the kernel's dj_smtp_status.
struct DStatus : public ::dj_smtp_status
{
    /**
     * @brief Makes no status: every field 0.
     */
    DStatus() D_NOEXCEPT;

    /**
     * @brief Copies the kernel's status.
     *
     * @param[in] _status  the status.
     */
    explicit
    DStatus(
        const ::dj_smtp_status& _status
    ) D_NOEXCEPT;

    /**
     * @brief Whether the reply carried an enhanced status.
     *
     * @return true when it has a class.
     */
    D_NODISCARD
    bool present() const D_NOEXCEPT;

    /**
     * @brief The status as text.
     *
     * @return "class.subject.detail" in decimal, such as "5.1.1"; "" when there
     *         is none.
     */
    D_NODISCARD
    std::string to_string() const;
};

// 1.2.2
// DCapabilities
//   struct: what a server offered in EHLO - the kernel's
// dj_smtp_capabilities.
struct DCapabilities : public ::dj_smtp_capabilities
{
    /**
     * @brief Makes no capabilities: every field 0.
     */
    DCapabilities() D_NOEXCEPT;

    /**
     * @brief Copies the kernel's capabilities.
     *
     * @param[in] _capabilities  the capabilities.
     */
    explicit
    DCapabilities(
        const ::dj_smtp_capabilities& _capabilities
    ) D_NOEXCEPT;

    // queries - O(1), never fail
    /**
     * @brief Whether the server announced an extension.
     *
     * @note O(1); never fails.
     *
     * @param[in] _extension  the extension.
     * @return true when its bit is in the server's set.
     */
    D_NODISCARD
    bool supports(
        DExtension::value _extension
    ) const D_NOEXCEPT;

    /**
     * @brief Whether the server offers an AUTH mechanism.
     *
     * @note O(1); never fails.
     *
     * @param[in] _mechanism  the mechanism.
     * @return true when its bit is in the server's AUTH set.
     */
    D_NODISCARD
    bool offers(
        DMechanism::value _mechanism
    ) const D_NOEXCEPT;
};

// 1.3    Replies and failures
//------------------------------------------------------------------------------
// 1.3.1
// DReply
//   struct: an owning copy of a kernel reply, one string per line.
struct DReply
{
    /**
     * @brief Makes no reply: code 0, no status, no lines, not truncated.
     */
    DReply();

    /**
     * @brief Copies the kernel's reply, line by line; a line lost to truncation
     *        ends the copy, and `truncated` says so.
     *
     * @param[in] _reply  the reply.
     */
    explicit
    DReply(
        const ::dj_smtp_reply& _reply
    );

    /**
     * @brief The reply's lines.
     *
     * @return the lines, joined by '\n'.
     */
    D_NODISCARD
    std::string text() const;

    /**
     * @brief Whether the code is positive: 2yz or 3yz.
     *
     * @return true when it is.
     */
    D_NODISCARD
    bool positive() const D_NOEXCEPT;

    /**
     * @brief Whether the code is a transient failure: 4yz.
     *
     * @return true when it is.
     */
    D_NODISCARD
    bool transient() const D_NOEXCEPT;

    /**
     * @brief Whether the code is a permanent failure: 5yz.
     *
     * @return true when it is.
     */
    D_NODISCARD
    bool permanent() const D_NOEXCEPT;

    unsigned int             code;
    smtp::DStatus            status;
    std::vector<std::string> lines;
    bool                     truncated;
};

// 1.3.2
// DFailure
//   struct: why an operation failed, and the server's reply when there was
// one (`server_reply.code` is 0 otherwise).
struct DFailure
{
    /**
     * @brief Makes no failure: DError::none, with no reply.
     */
    DFailure()
        : code(DError::none),
          server_reply()
    {}

    smtp::DError::value code;
    smtp::DReply        server_reply;
};

// 1.3.3
// DReplyResult, DReportResult, DPortResult, DVoidResult, DResult
//   type: the value of an operation, or the failure that prevented it: one name
// for each payload at every level, and from C++11 the alias template DResult<T>
// as well, which names the same types.
typedef ::re_std::expected<smtp::DReply, DFailure> DReplyResult;

// DReportResult
//   type: a send's report, or the failure that prevented the send.
typedef ::re_std::expected<DSendReport, DFailure> DReportResult;

// DPortResult
//   type: the port a server listens on, or the failure that prevented it.
typedef ::re_std::expected<unsigned int, DFailure> DPortResult;

// DVoidResult
//   type: success, or the failure that prevented it.
typedef ::re_std::expected<void, DFailure> DVoidResult;

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
// DResult
//   type: a Type, or the failure that prevented it; from C++11, the alias
// template the four names above spell for their payloads.
template<typename Type>
using DResult = ::re_std::expected<Type, DFailure>;
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


//==============================================================================
// 2.  CLIENT
//==============================================================================
// A client session in owning C++ form. open() runs the kernel's whole
// opening - greeting, EHLO and the STARTTLS policy - or runs a session
// over any net::DConnection, which starttls() can secure too.

// 2.1    Options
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

// 2.1.2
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

// 2.1.3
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

// 2.1.4
// DCredentials
//   struct: an identity, its secret, and the mechanism to use.
struct DCredentials
{
    /**
     * @brief Makes no credentials, the mechanism chosen from what the server
     *        offers.
     */
    DCredentials()
        : user(),
          secret(),
          method(smtp::DMechanism::automatic)
    {}

    std::string             user;
    std::string             secret;
    smtp::DMechanism::value method;
};

// 2.2    Transactions
//------------------------------------------------------------------------------
// 2.2.1
// DEnvelope
//   struct: dj_smtp_envelope with owned strings.
struct DEnvelope
{
    /**
     * @brief Makes an empty envelope: no sender, no recipients, no 8BITMIME or
     *        SMTPUTF8.
     */
    DEnvelope()
        : sender(),
          recipients(),
          eight_bit(false),
          utf8(false)
    {}

    std::string              sender;
    std::vector<std::string> recipients;
    bool                     eight_bit;
    bool                     utf8;
};

// 2.2.2
// DRecipientResult
//   struct: what the server said to one RCPT.
struct DRecipientResult
{
    /**
     * @brief Makes an empty result: no address, code 0, no status.
     */
    DRecipientResult()
        : address(),
          code(0u),
          status()
    {}

    std::string   address;
    unsigned int  code;
    smtp::DStatus status;
};

// 2.2.3
// DSendReport
//   struct: what became of a transaction: each recipient's answer to RCPT,
// and, in `deliveries`, the final reply each was given after the data, in
// the envelope's order - LMTP's own for each, SMTP's one for all; a code of
// 0 where none came, for a recipient refused at RCPT, or one whose reply a
// closed connection kept (RFC 2033 section 5: a temporary failure).
// `delivered` counts the 2yz among them.
struct DSendReport
{
    /**
     * @brief Makes an empty report: no recipients, none accepted, no data
     *        reply, no deliveries.
     */
    DSendReport()
        : recipients(),
          accepted(0u),
          data_code(0u),
          deliveries(),
          delivered(0u)
    {}

    std::vector<DRecipientResult> recipients;
    std::size_t                   accepted;
    unsigned int                  data_code;
    std::vector<DRecipientResult> deliveries;
    std::size_t                   delivered;
};

// 2.3    Client
//------------------------------------------------------------------------------
// 2.3.1
// DClient
//   class: one client session; not copyable, movable from C++11. The
// session closes, without QUIT, when the client is destroyed.
class DClient
{
public:
    /**
     * @brief Makes a closed client, for open() to open in place.
     */
    DClient() D_NOEXCEPT;
#if (D_MOVE_ENABLED == 1)
    /**
     * @brief Takes another client's session; the other is left closed.
     *
     * @param[in,out] _other  the client to take from.
     */
    DClient(
        DClient&& _other
    ) D_NOEXCEPT;

    /**
     * @brief Closes this client's session, if any, and takes another's; the
     *        other is left closed.
     *
     * @param[in,out] _other  the client to take from.
     * @return *this.
     */
    DClient& operator=(
        DClient&& _other
    ) D_NOEXCEPT;
#endif  // D_MOVE_ENABLED

    /**
     * @brief Closes the session, if any, without QUIT.
     */
    ~DClient();

    /**
     * @brief Connects and opens a session per the options' security mode,
     *        closing any session this client held first.
     *
     * @param[in] _options  where and how to connect.
     * @return nothing, or the failure with the server's reply.
     */
    D_NODISCARD
    DVoidResult open(
        const DClientOptions& _options
    );

    /**
     * @brief Runs a session over a caller's connection: reads the greeting
     *        and says EHLO, closing any session this client held first.
     *        starttls() can secure the connection afterwards.
     *
     * @param[in] _connection   the stream, which new allocated; the client
     *                          owns it from here, whatever the outcome, and
     *                          closes and deletes it.
     * @param[in] _secure       whether the stream is already encrypted.
     * @param[in] _helo_domain  the identity to announce.
     * @return nothing, or the failure.
     */
    D_NODISCARD
    DVoidResult open(
        net::DConnection*  _connection,
        bool               _secure,
        const std::string& _helo_domain
    );

    /**
     * @brief open() over a caller's connection with the options that apply
     *        to one, AUTH without TLS among them.
     *
     * @param[in] _connection  the stream, which new allocated; the client
     *                         owns it from here, whatever the outcome, and
     *                         closes and deletes it.
     * @param[in] _options     whether the stream is encrypted, the identity
     *                         to announce, and whether AUTH may run without
     *                         TLS.
     * @return nothing, or the failure.
     */
    D_NODISCARD
    DVoidResult open(
        net::DConnection*     _connection,
        const DAttachOptions& _options
    );

#if (D_MOVE_ENABLED == 1)
    /**
     * @brief open(), returning the opened client, which C++11 can move.
     *
     * @param[in] _options  where and how to connect.
     * @return the open session, or the failure with the server's reply.
     */
    D_NODISCARD static
    DResult<DClient> connect(
        const DClientOptions& _options
    );

    /**
     * @brief open() over a caller's connection, returning the client.
     *
     * @param[in] _connection   the stream; owned and closed by the client.
     * @param[in] _secure       whether the stream is already encrypted.
     * @param[in] _helo_domain  the identity to announce.
     * @return the open session, or the failure.
     */
    D_NODISCARD static
    DResult<DClient> attach(
        std::unique_ptr<net::DConnection> _connection,
        bool                              _secure,
        const std::string&                _helo_domain
    );

    /**
     * @brief open() over a caller's connection with its options, returning
     *        the client.
     *
     * @param[in] _connection  the stream; owned and closed by the client.
     * @param[in] _options     as open() takes them.
     * @return the open session, or the failure.
     */
    D_NODISCARD static
    DResult<DClient> attach(
        std::unique_ptr<net::DConnection> _connection,
        const DAttachOptions&             _options
    );
#endif  // D_MOVE_ENABLED

    // session state - O(1), never fail; a closed client reports closed.
    // last_report is the last send's, whatever its outcome: after a send
    // that failed partway through LMTP's final replies, which recipients
    // the message was delivered to before it did. Like last_reply, it
    // outlives close(), until the next open()
    /**
     * @brief Whether a session is open.
     *
     * @return true until it closes; false for a closed client.
     */
    D_NODISCARD
    bool is_open() const D_NOEXCEPT;

    /**
     * @brief Whether the session runs over TLS.
     *
     * @return true once it does.
     */
    D_NODISCARD
    bool is_secure() const D_NOEXCEPT;

    /**
     * @brief Whether the session has authenticated.
     *
     * @return true once it has.
     */
    D_NODISCARD
    bool is_authenticated() const D_NOEXCEPT;

    /**
     * @brief What the server announced.
     *
     * @return its capabilities; none for a closed client.
     */
    D_NODISCARD
    smtp::DCapabilities features() const D_NOEXCEPT;

    /**
     * @brief The server's last reply.
     *
     * @return the reply; none for a client that never opened.
     */
    D_NODISCARD
    smtp::DReply last_reply() const;

    /**
     * @brief The last send's report, whatever its outcome.
     *
     * @return the report; an empty one for a client that never opened.
     */
    D_NODISCARD
    DSendReport last_report() const;

    // commands - each returns the server's reply, or the failure; errors
    // are those of the d_smtp_client_* function of the same name. starttls
    // also fails with DError::unsupported when it must make a context and
    // the build has no engine to make it with, and DError::tls when the
    // options' files will not load; its name defaults to the host open()
    // connected to
    /**
     * @brief Upgrades the session with STARTTLS.
     *
     * @param[in] _options  the TLS options; the name defaults to the host
     *                      open() connected to.
     * @return the server's reply, or the failure: d_smtp_client_starttls's
     *         errors, and DError::unsupported when a context must be made and
     *         the build has no engine, or DError::tls when the options' files
     *         will not load.
     */
    D_NODISCARD
    DReplyResult starttls(
        const DTlsOptions& _options
    );

    /**
     * @brief Authenticates with AUTH.
     *
     * @param[in] _credentials  the user, the secret, and the mechanism.
     * @return the server's reply, or the failure, as
     *         d_smtp_client_authenticate's errors.
     */
    D_NODISCARD
    DReplyResult authenticate(
        const DCredentials& _credentials
    );

    /**
     * @brief Sends one message: MAIL, every RCPT, DATA and the body.
     *
     * @param[in] _envelope  the sender and the recipients.
     * @param[in] _message   the message, headers and body, with CRLF line ends.
     * @return the report: the recipients accepted and DATA's code, LMTP's reply
     *         for each; or the failure, as d_smtp_client_send's errors.
     */
    D_NODISCARD
    DReportResult send(
        const DEnvelope&    _envelope,
        re_std::string_view _message
    );

    /**
     * @brief Sends RSET, ending the transaction in progress.
     *
     * @return the server's reply, or the failure, as d_smtp_client_reset's
     *         errors.
     */
    D_NODISCARD
    DReplyResult reset();

    /**
     * @brief Sends NOOP.
     *
     * @return the server's reply, or the failure, as d_smtp_client_noop's
     *         errors.
     */
    D_NODISCARD
    DReplyResult noop();

    /**
     * @brief Sends QUIT, ending the session.
     *
     * @return the server's reply, or the failure, as d_smtp_client_quit's
     *         errors.
     */
    D_NODISCARD
    DReplyResult quit();

    /**
     * @brief Releases the connection without QUIT.
     *
     * @note Idempotent.
     */
    void close() D_NOEXCEPT;

private:
    D_DELETED_FN(DClient(const DClient&))
    D_DELETED_FN(DClient& operator=(const DClient&))

    internal::DClientState* m_state;  // owned; null when closed
};

// 2.3.2
// send
/**
 * @brief Delivers one message: connect, authenticate when a user is given,
 *        send, and quit.
 *
 * @param[in] _options      where and how to connect.
 * @param[in] _credentials  used when `user` is not empty.
 * @param[in] _envelope     sender and recipients.
 * @param[in] _message      the message, headers included.
 * @return the report, or the first failure.
 */
D_NODISCARD
DReportResult
send(
    const DClientOptions& _options,
    const DCredentials&   _credentials,
    const DEnvelope&      _envelope,
    re_std::string_view   _message
);


//==============================================================================
// 3.  SERVER
//==============================================================================
// the kernel's server engine behind a listener and a thread per session.

// 3.1    Options and handlers
//------------------------------------------------------------------------------
// 3.1.1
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

// 3.1.2
// DSession
//   struct: dj_smtp_session_info as owned values, for handlers.
struct DSession
{
    /**
     * @brief Makes an empty session: no domain, user, sender or recipients,
     *        plain, no 8BITMIME or SMTPUTF8.
     */
    DSession()
        : client_domain(),
          user(),
          sender(),
          recipients(),
          secure(false),
          eight_bit(false),
          utf8(false)
    {}

    std::string              client_domain;
    std::string              user;
    std::string              sender;
    std::vector<std::string> recipients;
    bool                     secure;
    bool                     eight_bit;
    bool                     utf8;
};

// 3.1.3
// DServerHandler
//   struct: the policy callbacks; each returns 0 to accept or a 4yz/5yz
// code to refuse. An empty function takes the kernel's default: accept,
// or, for `on_auth`, do not offer AUTH. `on_deliver` is LMTP's: it is
// asked once for each accepted recipient, given its place among them, and
// its answer is that recipient's final reply; empty, `on_message` answers
// for all of them.
struct DServerHandler
{
    re_std::function<unsigned int(const DSession&,
                                  const std::string&)>   on_mail;
    re_std::function<unsigned int(const DSession&,
                                  const std::string&)>   on_rcpt;
    re_std::function<unsigned int(const DSession&,
                                  re_std::string_view)>  on_message;
    re_std::function<bool(const std::string&,
                          const std::string&)>           on_auth;
    re_std::function<unsigned int(const DSession&,
                                  std::size_t,
                                  const std::string&,
                                  re_std::string_view)>  on_deliver;
};

// 3.2    Server
//------------------------------------------------------------------------------
// 3.2.1
// DServer
//   class: a listener whose sessions each run on a thread of their own.
// Handlers may be called from several threads at once. Not copyable.
class DServer
{
public:
    /**
     * @brief Makes a server of the options and the handler, configuring the
     *        kernel's server from them.
     *
     * @param[in] _options  the options, copied.
     * @param[in] _handler  the handler each session's transactions go to,
     *                      copied.
     */
    DServer(
        const DServerOptions& _options,
        const DServerHandler& _handler
    );

    /**
     * @brief Stops a running accept loop and lets it finish, its sessions with
     *        it, before the listener is closed.
     */
    ~DServer();

    /**
     * @brief Makes the server's TLS context, when its options ask for one,
     *        then binds and listens.
     *
     * @param[in] _host  address to bind; empty for every interface.
     * @param[in] _port  port; 0 for one the system chooses.
     * @return the bound port, or the failure: DError::invalid_argument for
     *         a port past 65535, or implicit TLS with no certificate or
     *         context; DError::state when already listening;
     *         DError::unsupported without a TCP backend, or without an
     *         engine to make the context with; DError::tls when the
     *         certificate or key will not load; DError::resolve for a host
     *         that is not this machine's; or DError::transport when the
     *         address cannot be bound.
     */
    D_NODISCARD
    DPortResult listen(
        const std::string& _host,
        unsigned int       _port
    );

    /**
     * @brief listen() on a unix-domain socket: a file already at the path
     *        is removed first, and the path is removed when the server
     *        goes. port() is 0.
     *
     * @param[in] _path  the socket's path.
     * @return nothing, or the failure: DError::invalid_argument for an
     *         empty path, or one too long for the platform; DError::state
     *         when already listening; DError::unsupported where there are
     *         no unix-domain sockets, or without an engine to make the
     *         context with; DError::tls when the certificate or key will
     *         not load; or DError::transport when the path cannot be bound.
     */
    D_NODISCARD
    DVoidResult listen_local(
        const std::string& _path
    );

    /**
     * @brief Accepts and serves connections until stop(), then waits for
     *        the sessions still running.
     *
     * @pre listen() succeeded.
     * @return nothing, or the failure that stopped the accept loop.
     */
    D_NODISCARD
    DVoidResult run();

    // control and state - stop() is safe from any thread, including a
    // handler; the queries are O(1)
    /**
     * @brief Stops serving; the accept loop ends when it sees the mark.
     *
     * @note Safe from any thread, a handler's included.
     */
    void stop() D_NOEXCEPT;

    /**
     * @brief The port listen bound.
     *
     * @note O(1).
     *
     * @return the port, as the listener reported it.
     */
    D_NODISCARD
    unsigned int port() const D_NOEXCEPT;

    /**
     * @brief How many sessions are running.
     *
     * @note O(1).
     *
     * @return the count.
     */
    D_NODISCARD
    std::size_t active_sessions() const D_NOEXCEPT;

private:
    D_DELETED_FN(DServer(const DServer&))
    D_DELETED_FN(DServer& operator=(const DServer&))

    // shared with the session threads, which each hold a count on it; the
    // last to let go deletes it
    internal::DServerState* m_state;
};

NS_END  // smtp
NS_END  // net
NS_END  // djinterp

#elif (D_INTERNAL_NET_REQUIRE_BACKENDS == 1)
    #error "smtp.hpp: no 64-bit integer type (D_INTERNAL_NET_HAS_INT64)"
#endif  // D_INTERNAL_NET_HAS_INT64


#endif  // DJINTERP_NET_SMTP_HPP
