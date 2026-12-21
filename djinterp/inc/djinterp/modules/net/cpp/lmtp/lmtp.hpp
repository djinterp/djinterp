/*******************************************************************************
* djinterp [net]                                                        lmtp.hpp
*
* djinterp LMTP - C++ facade.
*   LMTP (RFC 2033) in C++: the SMTP face, net/smtp/smtp.hpp, held to LMTP's
* dialect, as the C module lmtp.h holds the SMTP kernel to it. A client
* greets with LHLO and never falls back to HELO; it is refused over TCP on
* port 25, which RFC 2033 forbids, and on no port at all, since LMTP has no
* standard one; and a send's report gives each recipient's own final reply,
* in `deliveries`. A server greets as LMTP, refuses EHLO and HELO, and
* answers the data once for each recipient, through the handler's
* on_deliver where there is one. Unix-domain sockets are LMTP's usual home:
* DClientOptions' `local` makes `host` a socket's path, and a server's
* listen_local() listens on one.
*   The vocabulary - errors, statuses, replies, envelopes, reports, handlers
* and the results - is smtp.hpp's, named here as well, so the two faces'
* values are one type. The client and server hold an smtp::DClient and
* smtp::DServer privately, so no session of theirs can be opened in SMTP's
* dialect; every other member is the SMTP face's, unchanged. Options
* derive from SMTP's with LMTP's defaults: no port, so one must be given
* for TCP, and STARTTLS where the server offers it.
*   C++98 and later, as smtp.hpp is; from C++11 connect() and attach() also
* return a client, which only C++11 can move. Link lmtp.cpp with what
* smtp.hpp names; the C module lmtp.h is not needed, as the dialect is the
* SMTP kernel's.
*
* HOW TO USE
* ----------
*     lmtp::DClientOptions o;
*     o.host  = "/run/dovecot/lmtp";
*     o.local = true;
*     lmtp::DClient client;
*     lmtp::void_result opened = client.open(o);
*     lmtp::report_result sent = client.send(envelope, message);
*     // sent->deliveries[i]: recipient i's own final reply; after a
*     // failure, client.last_report() still says which were delivered
*     client.quit();
*
* OPTIONS
* -------
*   smtp::DClientOptions, smtp::DAttachOptions and smtp::DServerOptions,
* derived with LMTP's defaults: the dialect LMTP's, whatever is set in it;
* for a client no port, so TCP needs one, never 25, and STARTTLS where the
* server offers it, not attempted over a socket with no name to verify; a
* server's limits and TLS as SMTP's.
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
* path:      /inc/djinterp/modules/net/cpp/lmtp/lmtp.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.24
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  VOCABULARY
    ----------
    1.  smtp.hpp's names
2.  CLIENT
    ------
    1.  Options
         1.  DClientOptions
         2.  DAttachOptions
    2.  Client
         1.  DClient
         2.  send
3.  SERVER
    ------
    1.  Options
         1.  DServerOptions
    2.  Server
         1.  DServer
*/

#ifndef DJINTERP_NET_LMTP_HPP
#define DJINTERP_NET_LMTP_HPP 1

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
// djinterp
#include "../../../../cpp/djinterp.hpp"  // framework root
#include "../net_common.hpp"             // net::DConnection
#include "../smtp/smtp.hpp"  // the SMTP face, which this holds to LMTP
#if (D_MOVE_ENABLED == 1)
    // std
    #include <memory>  // std::unique_ptr, for attach
#endif  // D_MOVE_ENABLED

// 64-bit floor: smtp.hpp's, whose client this holds
#if (D_INTERNAL_NET_HAS_INT64 == 1)


NS_DJINTERP
NS_NET
D_NAMESPACE(lmtp)


//==============================================================================
// 1.  VOCABULARY
//==============================================================================
// LMTP's vocabulary is SMTP's: the same types, named here too.

// 1.1    smtp.hpp's names
//------------------------------------------------------------------------------
using smtp::DError;
using smtp::DSecurity;
using smtp::DMechanism;
using smtp::DExtension;
using smtp::DDialect;
using smtp::DStatus;
using smtp::DCapabilities;
using smtp::DReply;
using smtp::DFailure;
using smtp::DReplyResult;
using smtp::DReportResult;
using smtp::DPortResult;
using smtp::DVoidResult;
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
using smtp::DResult;
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER
using smtp::DTlsOptions;
using smtp::DCredentials;
using smtp::DEnvelope;
using smtp::DRecipientResult;
using smtp::DSendReport;
using smtp::DSession;
using smtp::DServerHandler;


//==============================================================================
// 2.  CLIENT
//==============================================================================

// 2.1    Options
//------------------------------------------------------------------------------
// 2.1.1
// DClientOptions
//   struct: smtp::DClientOptions with LMTP's defaults: LMTP's dialect, no
// port, and STARTTLS where the server offers it. A port must be given for
// TCP; for a unix-domain socket, `local` and its path in `host`.
struct DClientOptions : public smtp::DClientOptions
{
    /**
     * @brief Makes SMTP's client options in LMTP's dialect: no port of its own,
     *        STARTTLS where the server offers it.
     */
    DClientOptions()
        : smtp::DClientOptions()
    {
        dialect = smtp::DDialect::lmtp;
        port    = 0u;
        mode    = smtp::DSecurity::starttls_optional;
    }
};

// 2.1.2
// DAttachOptions
//   struct: smtp::DAttachOptions in LMTP's dialect.
struct DAttachOptions : public smtp::DAttachOptions
{
    /**
     * @brief Makes SMTP's attach options in LMTP's dialect.
     */
    DAttachOptions()
        : smtp::DAttachOptions()
    {
        dialect = smtp::DDialect::lmtp;
    }
};

// 2.2    Client
//------------------------------------------------------------------------------
// 2.2.1
// DClient
//   class: one LMTP client session: smtp::DClient, held to LMTP's dialect.
// Not copyable, movable from C++11; the session closes, without QUIT, when
// the client is destroyed.
class DClient : private smtp::DClient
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
     * @brief Connects and opens an LMTP session - the greeting, LHLO, and
     *        the options' STARTTLS policy - closing any session this
     *        client held first. The options' dialect is LMTP's, whatever
     *        it was set to.
     *
     * @param[in] _options  where and how to connect.
     * @return nothing, or the failure with the server's reply:
     *         error::invalid_argument for TCP on port 0 or 25, or a server
     *         that refuses LHLO, error::rejected; the rest as
     *         smtp::DClient::open() gives them.
     */
    D_NODISCARD
    DVoidResult open(
        const DClientOptions& _options
    );

    /**
     * @brief Runs an LMTP session over a caller's connection: reads the
     *        greeting and says LHLO, closing any session this client held
     *        first.
     *
     * @param[in] _connection  the stream, which new allocated; the client
     *                         owns it from here, whatever the outcome, and
     *                         closes and deletes it.
     * @param[in] _options     whether the stream is encrypted, the identity
     *                         to announce, and whether AUTH may run without
     *                         TLS; the dialect is LMTP's.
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

    // the SMTP face's members, unchanged: send()'s report gives each
    // recipient's final reply in `deliveries`, and succeeds when any
    // recipient was delivered to; error::rejected when none was, with the
    // last refusal; and after a connection closed partway through the
    // replies, last_report() says which came
    using smtp::DClient::is_open;
    using smtp::DClient::is_secure;
    using smtp::DClient::is_authenticated;
    using smtp::DClient::features;
    using smtp::DClient::last_reply;
    using smtp::DClient::last_report;
    using smtp::DClient::starttls;
    using smtp::DClient::authenticate;
    using smtp::DClient::send;
    using smtp::DClient::reset;
    using smtp::DClient::noop;
    using smtp::DClient::quit;
    using smtp::DClient::close;

private:
    D_DELETED_FN(DClient(const DClient&))
    D_DELETED_FN(DClient& operator=(const DClient&))
};

// 2.2.2
// send
/**
 * @brief Delivers one message over LMTP: connect, authenticate when a user
 *        is given, send, and quit.
 *
 * @param[in] _options      where and how to connect.
 * @param[in] _credentials  used when `user` is not empty.
 * @param[in] _envelope     sender and recipients.
 * @param[in] _message      the message, headers included.
 * @return the report, with each recipient's final reply, or the first
 *         failure.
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

// 3.1    Options
//------------------------------------------------------------------------------
// 3.1.1
// DServerOptions
//   struct: smtp::DServerOptions in LMTP's dialect.
struct DServerOptions : public smtp::DServerOptions
{
    /**
     * @brief Makes SMTP's server options in LMTP's dialect.
     */
    DServerOptions()
        : smtp::DServerOptions()
    {
        dialect = smtp::DDialect::lmtp;
    }
};

// 3.2    Server
//------------------------------------------------------------------------------
// 3.2.1
// DServer
//   class: smtp::DServer, held to LMTP's dialect: a listener, over TCP or a
// unix-domain socket, whose sessions each run on a thread of their own.
// Each accepted recipient's final reply is the handler's on_deliver's, or
// on_message's for all of them where on_deliver is empty. Not copyable.
class DServer : private smtp::DServer
{
public:
    /**
     * @brief Makes a server that speaks LMTP, whatever dialect the options were
     *        set to.
     *
     * @param[in] _options  the server's options; their dialect becomes LMTP's.
     * @param[in] _handler  the handler each session's transactions go to.
     */
    DServer(
        const DServerOptions& _options,
        const DServerHandler& _handler
    );

    // the SMTP face's members, unchanged
    using smtp::DServer::listen;
    using smtp::DServer::listen_local;
    using smtp::DServer::run;
    using smtp::DServer::stop;
    using smtp::DServer::port;
    using smtp::DServer::active_sessions;

private:
    D_DELETED_FN(DServer(const DServer&))
    D_DELETED_FN(DServer& operator=(const DServer&))
};

NS_END  // lmtp
NS_END  // net
NS_END  // djinterp

#elif (D_INTERNAL_NET_REQUIRE_BACKENDS == 1)
    #error "lmtp.hpp: no 64-bit integer type (D_INTERNAL_NET_HAS_INT64)"
#endif  // D_INTERNAL_NET_HAS_INT64


#endif  // DJINTERP_NET_LMTP_HPP
