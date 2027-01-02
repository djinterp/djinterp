/*******************************************************************************
* djinterp [net]                                                         tls.hpp
*
* TLS for net.hpp: the TLS kernel's contexts and sessions as C++ classes.
*   DTlsContext is a configuration of tls.h's kernel, made live in an engine
* - the OpenSSL family's unless another is given - by prepare(), by the
* first connection that needs it, or as soon as a use_* call completes it.
* DTlsConnection is a net::DConnection running a kernel session over a
* transport connection it owns, which adopt makes of any connection, one a
* protocol opened in plaintext included. DTlsConnector connects a transport
* and handshakes at once, so that a refused certificate is the connect's
* error, and DTlsAcceptor accepts one and leaves the handshake to the
* connection's first read or write, off the accept loop. Both are templated
* on the transport's connector or acceptor, tcp.hpp's by default.
*   The names and signatures are the replaced tls.hpp's, save where it named
* OpenSSL: config() and the engine take native()'s place, session() and
* info() native_ssl()'s, and set_min_version takes a DVersion::value. The
* kernel checks names, versions and pins itself, the same under every
* engine, and this header names no TLS library: without an engine a context
* is not valid, and connects and accepts with it fail.
*   A context's settings apply to the connections made after them. Each
* connection keeps a share of the kernel context it was made with, so a
* context, or its connector or acceptor, may go while its connections live
* on; the shares are counted under a dmutex.h lock, since connections end on
* threads of their own. A context is changed only while no connect or
* accept is using it.
*   C++98 or later, wherever net.h has a 64-bit integer type, as the kernel
* needs; elsewhere the header is empty. connect and accept fill an
* DOpenResult in place at every level, and from C++11 also return one; the
* context and the connection move from C++11 and copy at no level.
* Enumerations are scoped in structs (decision 3.4). Link tls.c,
* tls_openssl.c, net_common.c, tcp.c, dmutex.c, sink_common.c and the codec's
* sources, with the engine's libraries: -lssl -lcrypto for OpenSSL's.
*
*   Where D_INTERNAL_NET_HAS_INT64 is 0, with no 64-bit integer type, it
* compiles to nothing, unless D_CFG_NET_REQUIRE_BACKENDS asks for an #error
* (decision 101 of the register).
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/net/cpp/tls/tls.hpp"
*     net::DTlsConnector<> c;  // over a DTcpConnector
*     c.set_server_name("example.com");
*     net::DOpenResult r = c.connect(endpoint);  // handshake included
*   A server makes a DTlsAcceptor<> and loads its certificate and key on
* context() with use_certificate_file and use_private_key_file;
* DTlsConnection::adopt secures a connection opened in plaintext.
*
* OPTIONS
* -------
*   Each context's: role, set_min_version, set_verify_peer, the use_* files, and
* the engine, the OpenSSL family's unless another is given.
*
* CONFIGURATION
* -------------
*   cfg_tls.h's, through tls.h. Where D_INTERNAL_NET_HAS_INT64 is 0, with no
* 64-bit integer type, it compiles to nothing, unless D_CFG_NET_REQUIRE_BACKENDS
* asks for an #error (decision 101 of the register).
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/modules/net/cpp/tls/tls.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.17
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONTEXTS
    --------
    1.  Shared kernel contexts
         1.  internal::DTlsShare
         2.  internal::tls_share_make
         3.  internal::tls_share_retain
         4.  internal::tls_share_release
    2.  Contexts
         1.  DTlsLease
         2.  DTlsContext
2.  CONNECTIONS
    -----------
    1.  Errors and names
         1.  internal::tls_error
         2.  internal::tls_host
    2.  TLS connections
         1.  DTlsConnection
3.  OPENING
    -------
    1.  Connecting
         1.  DTlsConnector
    2.  Accepting
         1.  DTlsAcceptor
*/

#ifndef DJINTERP_NET_TLS_HPP
#define DJINTERP_NET_TLS_HPP 1

// std
#include <cstddef>  // std::size_t
#include <cstdio>   // std::fopen, std::fclose
#include <new>      // std::nothrow
#include <string>   // std::string
// djinterp
#include "../../../../c/sync/dmutex.h"   // dj_mutex_t
#include "../../../../cpp/djinterp.hpp"  // framework root
#include "../net_common.hpp"             // DConnection, DOpenResult, DIoError
#include "../../c/net_common.h"          // D_INTERNAL_NET_HAS_INT64
#include "../../c/tls/tls.h"             // dj_tls_context, dj_tls_session
#include "../../c/tls/tls_openssl.h"     // d_tls_engine_openssl
#include "../tcp/tcp.hpp"                // DTcpConnector, DTcpAcceptor
#include "../../config/c/cfg_net.h"      // D_INTERNAL_NET_REQUIRE_BACKENDS


// the kernel needs a 64-bit integer type; where there is none (ISO strict C++98
// wherever int64_t is `long long`: a 32-bit target, 64-bit Windows or macOS)
// there is no TLS, and nothing here
#if (D_INTERNAL_NET_HAS_INT64 == 1)

NS_DJINTERP
NS_NET

// forward declarations
class DTlsConnection;
class DTlsContext;


//==============================================================================
// 1.  CONTEXTS
//==============================================================================

// 1.1    Shared kernel contexts
//------------------------------------------------------------------------------
NS_INTERNAL

    // 1.1.1
    // internal::DTlsShare
    //   struct: a kernel context made live, and how many hold it: the
    // DTlsContext that made it, for as long as it keeps it, and each
    // connection made with it. The last to let go destroys it.
    struct DTlsShare
    {
        ::dj_tls_context kernel;
        dj_mutex_t       lock;
        long             holders;
    };

    // 1.1.2
    // internal::tls_share_make
    //   function: a share of `_config` made live in `_engine`, held once;
    // null, with the kernel's reason in *_out_status, when it cannot be.
    /**
     * @brief Makes a configuration live in an engine, held once.
     *
     * @param[in]  _engine      the engine.
     * @param[in]  _config      the configuration.
     * @param[out] _out_status  the kernel's reason, when it cannot be made.
     * @return the share, which tls_share_release lets go; or null.
     */
    D_NODISCARD inline
    DTlsShare*
    tls_share_make(
        const ::dj_tls_engine* _engine,
        const ::dj_tls_config& _config,
        ::dj_tls_error*        _out_status
    ) D_NOEXCEPT
    {
        DTlsShare* const share = new (std::nothrow) DTlsShare();

        // no room for the share, or for its lock
        if ( (!share) ||
             (::d_mutex_init(&share->lock) != D_MUTEX_SUCCESS) )
        {
            delete share;
            *_out_status = D_TLS_ERROR_OUT_OF_MEMORY;

            return D_NULLPTR;
        }

        *_out_status = ::d_tls_context_init(&share->kernel,
                                            _engine,
                                            &_config);

        // a configuration the kernel or the engine refuses
        if (*_out_status != D_TLS_OK)
        {
            (void)::d_mutex_destroy(&share->lock);
            delete share;

            return D_NULLPTR;
        }

        share->holders = 1;

        return share;
    }

    // 1.1.3
    /**
     * @brief Adds one holder to a share, under its lock.
     *
     * @param[in,out] _share  the share.
     * @return `_share`.
     */
    inline
    DTlsShare*
    tls_share_retain(
        DTlsShare* _share
    ) D_NOEXCEPT
    {
        (void)::d_mutex_lock(&_share->lock);
        _share->holders += 1;
        (void)::d_mutex_unlock(&_share->lock);

        return _share;
    }

    // 1.1.4
    // internal::tls_share_release
    //   function: one holder fewer of `_share`, destroying it with the last;
    // null is ignored.
    /**
     * @brief Lets go of one hold on a share, destroying it with the last.
     *
     * @param[in,out] _share  the share; null is ignored.
     */
    inline
    void
    tls_share_release(
        DTlsShare* _share
    ) D_NOEXCEPT
    {
        // nothing held
        if (!_share)
        {
            return;
        }

        (void)::d_mutex_lock(&_share->lock);
        _share->holders -= 1;

        const long left = _share->holders;

        (void)::d_mutex_unlock(&_share->lock);

        // the last holder takes the context with it
        if (left == 0)
        {
            ::d_tls_context_destroy(&_share->kernel);
            (void)::d_mutex_destroy(&_share->lock);
            delete _share;
        }

        return;
    }

NS_END  // internal

// 1.2    Contexts
//------------------------------------------------------------------------------
// 1.2.1
// DTlsLease
//   class: a share of a DTlsContext's live kernel context, for another
// facade's sessions to use - smtp.hpp's DTlsOptions take one - which
// keeps that context alive for as long as the lease lives, whatever becomes
// of the DTlsContext; copies share it. An empty lease holds nothing.
class DTlsLease
{
public:
    /**
     * @brief Makes an empty lease, lending no context.
     */
    DTlsLease() D_NOEXCEPT
        : m_share(D_NULLPTR)
    {}

    /**
     * @brief Makes another holder of a lease's share.
     *
     * @param[in] _other  the lease to share; an empty one makes an empty lease.
     */
    DTlsLease(
        const DTlsLease& _other
    ) D_NOEXCEPT
        : m_share((_other.m_share)
                      ? internal::tls_share_retain(_other.m_share)
                      : D_NULLPTR)
    {}

    /**
     * @brief Lets go of the share, destroying it, and its context, with the
     *        last holder.
     */
    ~DTlsLease()
    {
        internal::tls_share_release(m_share);
    }

    /**
     * @brief Holds another lease's share in place of this one's. Retained
     *        first, so a lease assigned to itself keeps its share.
     *
     * @param[in] _other  the lease to share.
     * @return *this.
     */
    DTlsLease& operator=(
        const DTlsLease& _other
    ) D_NOEXCEPT
    {
        // retained first, so a lease assigned to itself keeps its share
        internal::DTlsShare* const held =
            (_other.m_share) ? internal::tls_share_retain(_other.m_share)
                             : D_NULLPTR;

        internal::tls_share_release(m_share);
        m_share = held;

        return *this;
    }

    /**
     * @brief The lent kernel context.
     *
     * @return the context; NULL for an empty lease.
     */
    D_NODISCARD
    const ::dj_tls_context* get() const D_NOEXCEPT
    {
        return (m_share) ? &m_share->kernel : D_NULLPTR;
    }

private:
    friend class DTlsContext;

    /**
     * @brief Makes a lease of a share, taking a hold the caller already made.
     *
     * @param[in,out] _share  the share; NULL makes an empty lease.
     */
    explicit
    DTlsLease(
        internal::DTlsShare* _share
    ) D_NOEXCEPT
        : m_share(_share)
    {}

    internal::DTlsShare* m_share;
};

// 1.2.2
// DTlsContext
//   class: a TLS configuration for one role, and the kernel context made live
// from it, which it shares with each connection made since. The defaults
// are the kernel's: a client verifies the server's chain against the
// system's trust anchors, and its name; a server presents the certificate
// and key it is given. Each change lets go of the live context, and the next
// prepare, connect or accept makes a new one, so settings apply to the
// connections made after them.
//   The use_* calls name PEM files, which the kernel loads when the context
// is made live; a file that cannot be read is refused at once, and named
// nowhere. All but use_certificate_file then make a complete context live
// - a client's, unless it has half an identity; a server's, once it has a
// certificate and key - so a file that does not load, a key that does not
// match, or any setting the kernel refuses is that call's error, with the
// kernel's reason in failure(). A file refused so stays named, and connects
// and accepts go on failing until one that loads takes its place.
//   The engine is the OpenSSL family's unless one is given; a build without
// it, or a context moved from, is not valid. Not copyable; movable from
// C++11.
class DTlsContext
{
public:
    // DRole
    //   enum: which end of a connection the context serves; the type is
    // DRole::value (decision 3.4).
    struct DRole
    {
        enum value
        {
            client,
            server
        };
    };

    // DVersion
    //   enum: a protocol version, as the kernel numbers it.
    struct DVersion
    {
        enum value
        {
            tls1_2 = D_TLS_VERSION_TLS1_2,
            tls1_3 = D_TLS_VERSION_TLS1_3
        };
    };

#if (D_MOVE_ENABLED == 1)
    // client / server
    //   function: named constructors for the two roles; they return the
    // context by value, which C++11 can move.
    /**
     * @brief Makes a client's context with the kernel's defaults.
     *
     * @return the context, by value, which C++11 can move.
     */
    D_NODISCARD static
    DTlsContext client()
    {
        return DTlsContext(DRole::client);
    }

    /**
     * @brief Makes a server's context with the kernel's defaults.
     *
     * @return the context, by value, which C++11 can move.
     */
    D_NODISCARD static
    DTlsContext server()
    {
        return DTlsContext(DRole::server);
    }
#endif  // D_MOVE_ENABLED

    /**
     * @brief Makes a context for a role with the kernel's defaults, made live
     *        in the engine when it is first needed.
     *
     * @param[in] _role    the role: client or server.
     * @param[in] _engine  the engine; OpenSSL's by default, and NULL where the
     *                     build has none.
     */
    explicit
    DTlsContext(
        DRole::value           _role,
        const ::dj_tls_engine* _engine = ::d_tls_engine_openssl()
    )
        : m_engine(_engine),
          m_config(),
          m_ca_file(),
          m_certificate_file(),
          m_private_key_file(),
          m_share(D_NULLPTR),
          m_failure(D_TLS_OK)
    {
        ::d_tls_config_init(&m_config,
                            (_role == DRole::client) ? D_TLS_ROLE_CLIENT
                                                    : D_TLS_ROLE_SERVER);
    }

    /**
     * @brief Lets go of the live context, which connections made with it keep
     *        for as long as they last.
     */
    ~DTlsContext()
    {
        internal::tls_share_release(m_share);
    }

#if (D_MOVE_ENABLED == 1)
    /**
     * @brief Takes another context's configuration, files and live context; the
     *        other is left with none.
     *
     * @param[in,out] _other  the context to take from.
     */
    DTlsContext(
        DTlsContext&& _other
    ) D_NOEXCEPT
        : m_engine(_other.m_engine),
          m_config(_other.m_config),
          m_ca_file(static_cast<std::string&&>(_other.m_ca_file)),
          m_certificate_file(
              static_cast<std::string&&>(_other.m_certificate_file)),
          m_private_key_file(
              static_cast<std::string&&>(_other.m_private_key_file)),
          m_share(_other.m_share),
          m_failure(_other.m_failure)
    {
        _other.m_engine = D_NULLPTR;
        _other.m_share  = D_NULLPTR;
    }

    /**
     * @brief Lets go of this context's live context and takes another's
     *        configuration, files and live context; the other is left with
     *        none. Assigning a context to itself keeps it.
     *
     * @param[in,out] _other  the context to take from.
     * @return *this.
     */
    DTlsContext& operator=(
        DTlsContext&& _other
    ) D_NOEXCEPT
    {
        // assigning a context to itself keeps it
        if (this != &_other)
        {
            internal::tls_share_release(m_share);

            m_engine           = _other.m_engine;
            m_config           = _other.m_config;
            m_ca_file          = static_cast<std::string&&>(_other.m_ca_file);
            m_certificate_file =
                static_cast<std::string&&>(_other.m_certificate_file);
            m_private_key_file =
                static_cast<std::string&&>(_other.m_private_key_file);
            m_share            = _other.m_share;
            m_failure          = _other.m_failure;
            _other.m_engine    = D_NULLPTR;
            _other.m_share     = D_NULLPTR;
        }

        return *this;
    }
#endif  // D_MOVE_ENABLED

    /**
     * @brief Whether there is an engine to make connections in.
     *
     * @return true when there is.
     */
    D_NODISCARD
    bool is_valid() const
    {
        return (m_engine != D_NULLPTR);
    }

    /**
     * @brief The engine connections are made in.
     *
     * @return the engine; NULL for none.
     */
    D_NODISCARD
    const ::dj_tls_engine* engine() const
    {
        return m_engine;
    }

    /**
     * @brief The kernel configuration the context is made live from, for what
     *        no call here sets: ALPN, pins, cipher strings, PEM held in memory,
     *        a key log. Asking for it lets go of the live context, to be made
     *        again from the configuration.
     *
     * @note Strings it is given must last until the context is next prepared;
     *       the files use_* names are kept here, and take the place of any set
     *       through it.
     *
     * @return the configuration, to change.
     */
    D_NODISCARD
    ::dj_tls_config& config()
    {
        m_drop();

        return m_config;
    }

    /**
     * @brief The kernel configuration the context is made live from, read-only.
     *
     * @return the configuration.
     */
    D_NODISCARD
    const ::dj_tls_config& config() const
    {
        return m_config;
    }

    /**
     * @brief Sets the oldest version connections settle for.
     *
     * @param[in] _version  the version.
     */
    void set_min_version(
        DVersion::value _version
    )
    {
        m_drop();
        m_config.min_version = static_cast<enum dj_tls_version>(_version);

        return;
    }

    /**
     * @brief Sets whether the peer is verified: a client checks the server's
     *        chain and name; a server asks for a client's certificate, and
     *        checks one that is sent.
     *
     * @param[in] _on  true to verify.
     */
    void set_verify_peer(
        bool _on
    )
    {
        const bool                    client = (m_config.role ==
                                                D_TLS_ROLE_CLIENT);
        const enum dj_tls_verify_mode on     = (client)
                                                  ? D_TLS_VERIFY_REQUIRED
                                                  : D_TLS_VERIFY_OPTIONAL;

        m_drop();
        m_config.verify          = (_on) ? on
                                         : D_TLS_VERIFY_NONE;
        m_config.verify_hostname = ( (_on) &&
                                     (client) );

        return;
    }

    /**
     * @brief Trusts the system's trust anchors, as a context does from the
     *        start.
     *
     * @return DIoError::none, or the kernel's error, as net's, a complete
     *         context being made live at once.
     */
    D_NODISCARD
    DIoError::value use_default_verify_paths()
    {
        m_drop();
        m_config.use_system_trust = true;

        return m_settle();
    }

    /**
     * @brief Trusts the certificates of a PEM bundle as well.
     *
     * @note A complete context is made live at once, so a bundle that does not
     *       load is refused here.
     *
     * @param[in] _path  the bundle's path.
     * @return DIoError::none, or the error: DIoError::invalid_argument for a
     *         file that cannot be read, or the kernel's, as net's.
     */
    D_NODISCARD
    DIoError::value use_verify_file(
        const std::string& _path
    )
    {
        return m_name(m_ca_file,
                      _path,
                      true);
    }

    /**
     * @brief Presents the certificate chain of a PEM file, leaf first.
     *
     * @note It waits for its key, and makes nothing live, so a certificate
     *       replaced before its key is not refused for the key it no longer
     *       matches.
     *
     * @param[in] _path  the file's path.
     * @return DIoError::none, or DIoError::invalid_argument for a file that
     *         cannot be read.
     */
    D_NODISCARD
    DIoError::value use_certificate_file(
        const std::string& _path
    )
    {
        return m_name(m_certificate_file,
                      _path,
                      false);
    }

    /**
     * @brief Names the private key of a PEM file, for the certificate.
     *
     * @note With the context complete it is made live at once, so a key that
     *       does not load, or does not match, is refused here.
     *
     * @param[in] _path  the file's path.
     * @return DIoError::none, or the error: DIoError::invalid_argument for a
     *         file that cannot be read, or the kernel's, as net's.
     */
    D_NODISCARD
    DIoError::value use_private_key_file(
        const std::string& _path
    )
    {
        return m_name(m_private_key_file,
                      _path,
                      true);
    }

    /**
     * @brief Makes the context live now, unless it is.
     *
     * Connects and accepts do this themselves; a server can do it early, to
     * learn of a configuration that will not load before it takes clients.
     *
     * @return DIoError::none; DIoError::invalid_argument without an engine,
     *         or for a configuration the kernel or the engine refuses, such
     *         as a file that does not load; or the engine's failure.
     *         failure() gives the kernel's reason.
     */
    D_NODISCARD
    DIoError::value prepare()
    {
        // already live
        if (m_share)
        {
            return DIoError::none;
        }

        // no engine to make it live in
        if (!m_engine)
        {
            m_failure = D_TLS_ERROR_UNSUPPORTED;

            return DIoError::invalid_argument;
        }

        ::dj_tls_config config = m_config;

        config.ca_file          = m_file(m_ca_file,
                                         m_config.ca_file);
        config.certificate_file = m_file(m_certificate_file,
                                         m_config.certificate_file);
        config.private_key_file = m_file(m_private_key_file,
                                         m_config.private_key_file);
        m_share                 = internal::tls_share_make(m_engine,
                                                           config,
                                                           &m_failure);

        return (m_share) ? DIoError::none
                         : from_c(::d_tls_error_to_net(m_failure));
    }

    /**
     * @brief A share of the live context for another facade's sessions, made
     *        live now if need be.
     *
     * @return the lease; an empty one, the reason in failure(), when it cannot
     *         be made.
     */
    D_NODISCARD
    DTlsLease lease()
    {
        DIoError::value error = DIoError::none;

        return DTlsLease(m_take(&error));
    }

    /**
     * @brief The kernel's reason the last prepare failed.
     *
     * @return the reason; D_TLS_OK when it did not, and after a change.
     */
    D_NODISCARD
    ::dj_tls_error failure() const
    {
        return m_failure;
    }

private:
    friend class DTlsConnection;

    /**
     * @brief A share of the live context for a connection, made live now if
     *        need be.
     *
     * @param[out] _out_error  receives DIoError::none, or why there is none.
     * @return the share, one more hold on it; NULL when there is none.
     */
    internal::DTlsShare* m_take(
        DIoError::value* _out_error
    )
    {
        *_out_error = prepare();

        return (*_out_error == DIoError::none)
                   ? internal::tls_share_retain(m_share)
                   : D_NULLPTR;
    }

    /**
     * @brief Lets go of the live context, which connections made with it keep
     *        for as long as they last, and forgets the last failure.
     */
    void m_drop()
    {
        internal::tls_share_release(m_share);
        m_share   = D_NULLPTR;
        m_failure = D_TLS_OK;

        return;
    }

    /**
     * @brief Names a file for a slot, once it can be read.
     *
     * @param[out] _slot    takes the path.
     * @param[in]  _path    the file's path.
     * @param[in]  _settle  whether to make the context live, if it is then
     *                      complete.
     * @return DIoError::none; DIoError::invalid_argument for a file that cannot
     *         be read; or the settling's error.
     */
    DIoError::value m_name(
        std::string&       _slot,
        const std::string& _path,
        bool               _settle
    )
    {
        std::FILE* const file = (_path.empty()) ? D_NULLPTR
                                                : std::fopen(_path.c_str(),
                                                             "rb");

        // a file that cannot be read can name nothing
        if (!file)
        {
            return DIoError::invalid_argument;
        }

        (void)std::fclose(file);
        m_drop();
        _slot = _path;

        return (_settle) ? m_settle()
                         : DIoError::none;
    }

    /**
     * @brief Makes the context live if it is complete: a certificate and its
     *        key together, and a server's at all.
     *
     * @return DIoError::none, for one that waits too; or the kernel's error, as
     *         net's.
     */
    DIoError::value m_settle()
    {
        const bool certificate =
            ( (!m_certificate_file.empty())             ||
              (m_config.certificate_file != D_NULLPTR)  ||
              (m_config.certificate_pem.length > 0u) );
        const bool key         =
            ( (!m_private_key_file.empty())             ||
              (m_config.private_key_file != D_NULLPTR)  ||
              (m_config.private_key_pem.length > 0u) );

        // half an identity, or a server without one, waits for the rest
        if ( (certificate != key) ||
             ( (!certificate) &&
               (m_config.role == D_TLS_ROLE_SERVER) ) )
        {
            return DIoError::none;
        }

        return prepare();
    }

    /**
     * @brief The file a use_* call named, or else the configuration's.
     *
     * @param[in] _named       the file named; empty for none.
     * @param[in] _configured  the configuration's file; NULL for none.
     * @return `_named`'s text; `_configured` when it is empty.
     */
    static
    const char* m_file(
        const std::string& _named,
        const char*        _configured
    )
    {
        return (_named.empty()) ? _configured
                                : _named.c_str();
    }

    D_DELETED_FN(DTlsContext(const DTlsContext&))
    D_DELETED_FN(DTlsContext& operator=(const DTlsContext&))

    const ::dj_tls_engine* m_engine;            // null: not valid
    ::dj_tls_config        m_config;            // all but the use_* files
    std::string            m_ca_file;           // use_verify_file's
    std::string            m_certificate_file;  // use_certificate_file's
    std::string            m_private_key_file;  // use_private_key_file's
    internal::DTlsShare*   m_share;             // the live context, or null
    ::dj_tls_error         m_failure;           // the last prepare's reason
};


//==============================================================================
// 2.  CONNECTIONS
//==============================================================================

// 2.1    Errors and names
//------------------------------------------------------------------------------
NS_INTERNAL

    // 2.1.1
    // internal::tls_error
    //   function: a failed session call in net.hpp's terms: the transport's
    // own error behind a transport failure, d_tls_error_to_net's otherwise,
    // as a session's connection view reports them.
    /**
     * @brief A failed session call, in net's terms.
     *
     * @param[in] _session  the session.
     * @param[in] _status   the call's status.
     * @return the transport's own error behind a transport failure, else
     *         d_tls_error_to_net's, as the session's view reports them.
     */
    D_NODISCARD inline
    DIoError::value
    tls_error(
        const ::dj_tls_session* _session,
        ::dj_tls_error          _status
    ) D_NOEXCEPT
    {
        return from_c( (_status == D_TLS_ERROR_TRANSPORT)
                           ? ::d_tls_session_transport_error(_session)
                           : ::d_tls_error_to_net(_status) );
    }

    // 2.1.2
    /**
     * @brief The host a client's session made from `_config` names: `_host`,
     *        unless it is neither a host name nor an address literal.
     *
     * @param[in]  _config  the configuration, which says whether names are
     *                      checked.
     * @param[in]  _host    the host.
     * @param[out] _out     receives the host to name; empty for none.
     * @return true when there is a session to make: with `_host`, or, for a
     *         session that checks no names, with none and no SNI; false when a
     *         session that checks names has no name to check.
     */
    D_NODISCARD inline
    bool
    tls_host(
        const ::dj_tls_config& _config,
        const std::string&     _host,
        std::string*           _out
    )
    {
        const ::dj_pack_text text   = { _host.c_str(),
                                       _host.size() };
        const bool          usable = ( (::d_tls_hostname_is_valid(text)) ||
                                       (::d_tls_host_is_ip(text)) );

        *_out = (usable) ? _host
                         : std::string();

        return ( (usable) ||
                 (!_config.verify_hostname) );
    }

NS_END  // internal

// 2.2    TLS connections
//------------------------------------------------------------------------------
// 2.2.1
// DTlsConnection
//   class: a net::DConnection running a kernel session over a transport
// connection it owns, through net.hpp's DCConnectionAdapter; reads and
// writes go through the session's connection view, which handshakes first
// where it has not. The session and the adapter live on the heap, as they
// point into each other, so the connection moves from C++11; it copies at
// no level. Destroying it sends nothing: close() says close_notify first.
// Made by adopt, which DTlsConnector and DTlsAcceptor call.
class DTlsConnection : public DConnection
{
private:
    // DState
    //   struct: the adapter that shows the session its transport, and the
    // session; they point into each other, so they never move.
    struct DState
    {
        /**
         * @brief Makes the adapter that shows the session its transport, and a
         *        session not yet made.
         *
         * @param[in,out] _transport  the transport, borrowed.
         */
        explicit
        DState(
            DConnection& _transport
        )
            : adapter(_transport),
              session()
        {}

        DCConnectionAdapter adapter;
        ::dj_tls_session    session;
    };

public:
    /**
     * @brief Runs TLS over a transport connection, which it adopts.
     *
     * The handshake waits for handshake(), or the first read or write, so a
     * protocol that began in plaintext can upgrade the connection it has.
     *
     * @param[in]  _transport  the connection, from new; owned from here, and
     *                         deleted even when this fails.
     * @param[in]  _context    the context the session is made with; it is
     *                         prepared if it is not, and the connection
     *                         keeps a share of it.
     * @param[in]  _host       a client's server: a host name or an address
     *                         literal, which the certificate must carry when
     *                         the context verifies, and the name sent as
     *                         SNI. A server's is not used.
     * @param[out] _out        on success owns the TLS connection; otherwise
     *                         holds the error.
     * @return DIoError::none, or the error _out records:
     *         DIoError::invalid_argument for no transport, a context that
     *         cannot be made live, or a host that is neither a name nor an
     *         address where the context verifies names, which goes unsent
     *         where it does not; or DIoError::out_of_memory.
     */
    static
    DIoError::value adopt(
        DConnection*       _transport,
        DTlsContext&       _context,
        const std::string& _host,
        DOpenResult&       _out
    )
    {
        std::string                host;
        const bool                 named =
            ( (_context.m_config.role == D_TLS_ROLE_SERVER) ||
              (internal::tls_host(_context.m_config,
                                  _host,
                                  &host)) );
        DIoError::value            error = DIoError::invalid_argument;
        internal::DTlsShare* const share =
            ( (_transport) &&
              (named) ) ? _context.m_take(&error)
                        : D_NULLPTR;
        DTlsConnection* const      made  =
            (share) ? m_make(_transport,
                             share,
                             host,
                             &error)
                    : D_NULLPTR;

        // without a share the transport went unused
        if (!share)
        {
            delete _transport;
        }

        // no connection, nothing for the result but the reason
        if (!made)
        {
            _out.fail(error);

            return error;
        }

        _out.reset(made);

        return DIoError::none;
    }

    /**
     * @brief Ends the session, its adapter, and the transport, and lets go of
     *        the share of the context.
     */
    ~DTlsConnection() D_OVERRIDE
    {
        m_release();
    }

#if (D_MOVE_ENABLED == 1)
    /**
     * @brief Takes another connection's transport, session and share; the other
     *        is left closed.
     *
     * @param[in,out] _other  the connection to take from.
     */
    DTlsConnection(
        DTlsConnection&& _other
    ) D_NOEXCEPT
        : DConnection(),
          m_transport(_other.m_transport),
          m_state(_other.m_state),
          m_share(_other.m_share)
    {
        _other.m_transport = D_NULLPTR;
        _other.m_state     = D_NULLPTR;
        _other.m_share     = D_NULLPTR;
    }

    /**
     * @brief Releases this connection's and takes another's transport, session
     *        and share; the other is left closed. Assigning a connection to
     *        itself keeps it.
     *
     * @param[in,out] _other  the connection to take from.
     * @return *this.
     */
    DTlsConnection& operator=(
        DTlsConnection&& _other
    ) D_NOEXCEPT
    {
        // assigning a connection to itself keeps it
        if (this != &_other)
        {
            m_release();
            m_transport        = _other.m_transport;
            m_state            = _other.m_state;
            m_share            = _other.m_share;
            _other.m_transport = D_NULLPTR;
            _other.m_state     = D_NULLPTR;
            _other.m_share     = D_NULLPTR;
        }

        return *this;
    }
#endif  // D_MOVE_ENABLED

    /**
     * @brief Runs the handshake to completion; once done, it only flushes.
     *
     * @note DTlsConnector calls it at connect; otherwise the first read or
     *       write runs it.
     *
     * @return DIoError::none; DIoError::closed without a session; or the
     *         session's error, as net's.
     */
    D_NODISCARD
    DIoError::value handshake()
    {
        // a connection moved from has nothing to shake
        if (!m_state)
        {
            return DIoError::closed;
        }

        const ::dj_tls_error status =
            ::d_tls_session_handshake(&m_state->session);

        return (status == D_TLS_OK) ? DIoError::none
                                    : internal::tls_error(&m_state->session,
                                                          status);
    }

    /**
     * @brief Reads decrypted application data.
     *
     * @param[out] _buffer  where the bytes go.
     * @param[in]  _size    the most to read.
     * @return the count read and DIoError::none, none at the peer's
     *         close_notify; DIoError::closed without a session; or the error.
     */
    D_NODISCARD
    DIoResult read(
        void*       _buffer,
        std::size_t _size
    ) D_OVERRIDE
    {
        return (m_state) ? from_c(
                               ::d_net_connection_read(&m_state->session.base,
                                                       _buffer,
                                                       _size))
                         : DIoResult(0u,
                                     DIoError::closed);
    }

    /**
     * @brief Encrypts and sends application data.
     *
     * @param[in] _data  the bytes.
     * @param[in] _size  how many.
     * @return the count taken and DIoError::none; DIoError::closed without a
     *         session; or the error.
     */
    D_NODISCARD
    DIoResult write(
        const void* _data,
        std::size_t _size
    ) D_OVERRIDE
    {
        return (m_state) ? from_c(
                               ::d_net_connection_write(&m_state->session.base,
                                                        _data,
                                                        _size))
                         : DIoResult(0u,
                                     DIoError::closed);
    }

    /**
     * @brief Whether the session and its transport are both live.
     *
     * @return true while they are.
     */
    D_NODISCARD
    bool is_open() const D_OVERRIDE
    {
        return ( (m_state != D_NULLPTR)                                &&
                 (::d_net_connection_is_open(&m_state->session.base))  &&
                 (m_transport->is_open()) );
    }

    /**
     * @brief Says close_notify where the session can still say it, then closes
     *        the transport; closing again does nothing more.
     */
    void close() D_OVERRIDE
    {
        // the session's view says close_notify, the transport closes after
        if (m_state)
        {
            ::d_net_connection_close(&m_state->session.base);
            m_transport->close();
        }

        return;
    }

    /**
     * @brief Shuts down a direction: WRITE and BOTH send close_notify first.
     *
     * @param[in] _mode  the direction or directions.
     * @return DIoError::none; DIoError::closed without a session; or the error.
     */
    D_NODISCARD
    DIoError::value shutdown(
        DShutdownMode::value _mode
    ) D_OVERRIDE
    {
        return (m_state) ? from_c(
            ::d_net_connection_shutdown(&m_state->session.base,
                                        to_c(_mode)))
                         : DIoError::closed;
    }

    /**
     * @brief The transport's remote address.
     *
     * @return the endpoint; a default endpoint without a transport.
     */
    D_NODISCARD
    DEndpoint remote_endpoint() const D_OVERRIDE
    {
        return (m_transport) ? m_transport->remote_endpoint()
                             : DEndpoint();
    }

    /**
     * @brief The transport's local address.
     *
     * @return the endpoint; a default endpoint without a transport.
     */
    D_NODISCARD
    DEndpoint local_endpoint() const D_OVERRIDE
    {
        return (m_transport) ? m_transport->local_endpoint()
                             : DEndpoint();
    }

    /**
     * @brief The kernel session, for what net.hpp's errors cannot say: its
     *        failure, state and transport error.
     *
     * @return the session; NULL once moved from.
     */
    D_NODISCARD
    const ::dj_tls_session* session() const
    {
        return (m_state) ? &m_state->session
                         : D_NULLPTR;
    }

    /**
     * @brief What the session negotiated and learned: the version, the cipher,
     *        ALPN's protocol, the verification flags, the peer's certificate
     *        fingerprint.
     *
     * @return the information; zeroed before the handshake, and without a
     *         session.
     */
    D_NODISCARD
    ::dj_tls_info info() const
    {
        ::dj_tls_info out = ::dj_tls_info();

        // only a session has anything to tell
        if (m_state)
        {
            (void)::d_tls_session_info(&m_state->session,
                                       &out);
        }

        return out;
    }

private:
    /**
     * @brief Makes a connection of the parts connect and accept made, which it
     *        adopts.
     *
     * @param[in,out] _transport  the transport, now owned here.
     * @param[in,out] _state      the session and its adapter, now owned here.
     * @param[in,out] _share      one hold on the context the session was made
     *                            with, now this one's.
     */
    DTlsConnection(
        DConnection*         _transport,
        DState*              _state,
        internal::DTlsShare* _share
    )
        : DConnection(),
          m_transport(_transport),
          m_state(_state),
          m_share(_share)
    {}

    /**
     * @brief Makes a connection whose session, over a transport, uses a share
     *        and names a host.
     *
     * @param[in]  _transport  the transport, the connection's from here.
     * @param[in]  _share      the share, the connection's from here.
     * @param[in]  _host       the name to verify.
     * @param[out] _out_error  the reason, when it cannot be made.
     * @return the connection; or null, the transport and the share released.
     */
    static
    DTlsConnection* m_make(
        DConnection*         _transport,
        internal::DTlsShare* _share,
        const std::string&   _host,
        DIoError::value*     _out_error
    )
    {
        DState* const          made = new (std::nothrow) DState(*_transport);
        const ::dj_pack_text   host   = { _host.c_str(),
                                         _host.size() };
        const ::dj_tls_error   status =
            (made) ? ::d_tls_session_init(&made->session,
                                          &_share->kernel,
                                          made->adapter.get(),
                                          host)
                   : D_TLS_ERROR_OUT_OF_MEMORY;
        DTlsConnection* const tls    =
            (status == D_TLS_OK) ? new (std::nothrow) DTlsConnection(_transport,
                                                                     made,
                                                                     _share)
                                 : D_NULLPTR;

        // the session, the share and the transport go with a failure
        if (!tls)
        {
            *_out_error = (status == D_TLS_OK)
                              ? DIoError::out_of_memory
                              : from_c(::d_tls_error_to_net(status));

            // a state made holds a session to release
            if (made)
            {
                ::d_tls_session_destroy(&made->session);
                delete made;
            }

            internal::tls_share_release(_share);
            delete _transport;
        }

        return tls;
    }

    /**
     * @brief Ends the session before the context it was made with, and the
     *        adapter before the transport it shows.
     */
    void m_release()
    {
        // a session to end, and its adapter
        if (m_state)
        {
            ::d_tls_session_destroy(&m_state->session);
            delete m_state;
            m_state = D_NULLPTR;
        }

        internal::tls_share_release(m_share);
        delete m_transport;
        m_share     = D_NULLPTR;
        m_transport = D_NULLPTR;

        return;
    }

    D_DELETED_FN(DTlsConnection(const DTlsConnection&))
    D_DELETED_FN(DTlsConnection& operator=(const DTlsConnection&))

    DConnection*         m_transport;  // owned
    DState*              m_state;      // owned
    internal::DTlsShare* m_share;      // the context the session was made with
};


//==============================================================================
// 3.  OPENING
//==============================================================================

// 3.1    Connecting
//------------------------------------------------------------------------------
// 3.1.1
// DTlsConnector
//   class: a net::connector that connects the transport with its own
// connector, then runs TLS over it as a client of its context, which
// verifies by default: the server's chain against the system's trust
// anchors, and the server's name - the endpoint's host, or the name set -
// against its certificate. The handshake runs at connect, so a certificate
// or verification failure is the connect's error. Templated on the
// transport connector (TCP by default).
template<typename TransportConnector = DTcpConnector>
class DTlsConnector
{
public:
    /**
     * @brief Makes a connector with a client's context of the kernel's defaults
     *        and a default transport connector.
     */
    DTlsConnector()
        : m_context(DTlsContext::DRole::client),
          m_transport(),
          m_server_name()
    {}

    /**
     * @brief Makes a connector over a copy of a transport connector, with a
     *        client's context of the kernel's defaults.
     *
     * @param[in] _transport  the transport connector to copy.
     */
    explicit
    DTlsConnector(
        const TransportConnector& _transport
    )
        : m_context(DTlsContext::DRole::client),
          m_transport(_transport),
          m_server_name()
    {}

    /**
     * @brief The TLS context, for further configuration.
     *
     * @return the context.
     */
    D_NODISCARD
    DTlsContext& context()
    {
        return m_context;
    }

    /**
     * @brief The transport connector, for further configuration.
     *
     * @return the connector.
     */
    D_NODISCARD
    TransportConnector& transport()
    {
        return m_transport;
    }

    /**
     * @brief Sets whether connections made from here verify the server.
     *
     * @param[in] _on  true to verify.
     */
    void set_verify(
        bool _on
    )
    {
        m_context.set_verify_peer(_on);

        return;
    }

    /**
     * @brief Sets the name sent as SNI and checked against the certificate, in
     *        place of the endpoint's host.
     *
     * @param[in] _name  the name; empty restores the host.
     */
    void set_server_name(
        const std::string& _name
    )
    {
        m_server_name = _name;

        return;
    }

    /**
     * @brief Connects the transport, runs TLS over it, and handshakes.
     *
     * A context that cannot be made live, or a server name it would check
     * that is neither a host name nor an address, fails before the
     * transport is connected; the handshake runs here, so a certificate or
     * verification failure is the connect's error.
     *
     * @param[in]  _endpoint  where to connect.
     * @param[out] _out       on success owns the TLS connection; otherwise
     *                        holds the error.
     * @return DIoError::none, or the error _out records:
     *         DIoError::access_denied for a certificate that does not
     *         verify, and the transport's error for a connection lost.
     */
    DIoError::value connect(
        const DEndpoint& _endpoint,
        DOpenResult&     _out
    )
    {
        const DTlsContext&    settings = m_context;
        const std::string&    name     = (m_server_name.empty())
                                             ? _endpoint.host
                                             : m_server_name;
        std::string           host;
        const DIoError::value prepared =
            (internal::tls_host(settings.config(),
                                name,
                                &host)) ? m_context.prepare()
                                        : DIoError::invalid_argument;

        // a context that cannot be made live, or a name it cannot check,
        // costs no round trip
        if (prepared != DIoError::none)
        {
            _out.fail(prepared);

            return prepared;
        }

        const DIoError::value opened = m_transport.connect(_endpoint,
                                                           _out);
        const DIoError::value made   =
            (opened == DIoError::none)
                ? DTlsConnection::adopt(_out.release(),
                                        m_context,
                                        name,
                                        _out)
                : opened;

        // a transport that failed, or a session that could not be made
        if (made != DIoError::none)
        {
            return made;
        }

        const DIoError::value shaken =
            static_cast<DTlsConnection*>(_out.get())->handshake();

        // a refused handshake closes the connection and reports why
        if (shaken != DIoError::none)
        {
            _out.fail(shaken);
        }

        return shaken;
    }

#if (D_MOVE_ENABLED == 1)
    /**
     * @brief Connects and secures, returning the result, which C++11 can move.
     *
     * @param[in] _endpoint  the host and port.
     * @return the connection, or the error.
     */
    D_NODISCARD
    DOpenResult connect(
        const DEndpoint& _endpoint
    )
    {
        DOpenResult result;

        (void)connect(_endpoint,
                      result);

        return result;
    }
#endif  // D_MOVE_ENABLED

private:
    DTlsContext        m_context;
    TransportConnector m_transport;
    std::string        m_server_name;
};

// 3.2    Accepting
//------------------------------------------------------------------------------
// 3.2.1
// DTlsAcceptor
//   class: a net::acceptor that accepts a transport connection and runs TLS
// over it as the server of its context, which needs a certificate and key.
// The handshake waits for the accepted connection's first read or write, so
// it runs on whatever thread serves the connection rather than on the accept
// loop: a slow or hostile client cannot stall acceptance. Templated on the
// transport acceptor (TCP by default).
template<typename TransportAcceptor = DTcpAcceptor>
class DTlsAcceptor
{
public:
    /**
     * @brief Makes an acceptor with a server's context of the kernel's defaults
     *        and a default transport acceptor.
     */
    DTlsAcceptor()
        : m_context(DTlsContext::DRole::server),
          m_transport()
    {}

#if (D_MOVE_ENABLED == 1)
    /**
     * @brief Makes an acceptor that takes a configured context, which C++11 can
     *        move in; below C++11 configure the acceptor's own through
     *        context().
     *
     * @param[in,out] _context  the context to take.
     */
    explicit
    DTlsAcceptor(
        DTlsContext&& _context
    )
        : m_context(static_cast<DTlsContext&&>(_context)),
          m_transport()
    {}
#endif  // D_MOVE_ENABLED

    /**
     * @brief The TLS context, to load a certificate and key into.
     *
     * @return the context.
     */
    D_NODISCARD
    DTlsContext& context()
    {
        return m_context;
    }

    /**
     * @brief The transport acceptor.
     *
     * @return the acceptor.
     */
    D_NODISCARD
    TransportAcceptor& transport()
    {
        return m_transport;
    }

    /**
     * @brief Binds the transport acceptor.
     *
     * @param[in] _endpoint  the address and port.
     * @return DIoError::none, or the acceptor's error.
     */
    D_NODISCARD
    DIoError::value bind(
        const DEndpoint& _endpoint
    )
    {
        return m_transport.bind(_endpoint);
    }

    /**
     * @brief Accepts a transport connection and runs TLS over it.
     *
     * A context that cannot be made live fails before a connection is
     * taken. The handshake waits for the connection's first read or write,
     * so it runs on whatever thread serves the connection.
     *
     * @param[out] _out  on success owns the TLS connection; otherwise holds
     *                   the error.
     * @return DIoError::none, or the error _out records.
     */
    DIoError::value accept(
        DOpenResult& _out
    )
    {
        const DIoError::value prepared = m_context.prepare();

        // a context that cannot be made live takes no connection
        if (prepared != DIoError::none)
        {
            _out.fail(prepared);

            return prepared;
        }

        const DIoError::value accepted = m_transport.accept(_out);

        return (accepted == DIoError::none)
                   ? DTlsConnection::adopt(_out.release(),
                                           m_context,
                                           std::string(),
                                           _out)
                   : accepted;
    }

#if (D_MOVE_ENABLED == 1)
    /**
     * @brief Accepts the next connection and secures it, returning the result,
     *        which C++11 can move.
     *
     * @return the connection, or the error.
     */
    D_NODISCARD
    DOpenResult accept()
    {
        DOpenResult result;

        (void)accept(result);

        return result;
    }
#endif  // D_MOVE_ENABLED

    /**
     * @brief Whether the transport acceptor is open.
     *
     * @return true while it is.
     */
    D_NODISCARD
    bool is_open() const
    {
        return m_transport.is_open();
    }

    /**
     * @brief Closes the transport acceptor, which unblocks a pending accept.
     */
    void close()
    {
        m_transport.close();

        return;
    }

    /**
     * @brief The transport acceptor's bound address.
     *
     * @return the endpoint; a default endpoint when nothing is bound.
     */
    D_NODISCARD
    DEndpoint local_endpoint() const
    {
        return m_transport.local_endpoint();
    }

private:
    DTlsContext       m_context;
    TransportAcceptor m_transport;
};

NS_END  // net
NS_END  // djinterp

#elif (D_INTERNAL_NET_REQUIRE_BACKENDS == 1)
    #error "tls.hpp: no 64-bit integer type (D_INTERNAL_NET_HAS_INT64)"
#endif  // D_INTERNAL_NET_HAS_INT64


#endif  // DJINTERP_NET_TLS_HPP
