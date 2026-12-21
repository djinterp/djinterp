/*******************************************************************************
* djinterp [net]                                                         tcp.hpp
*
* The TCP transport for net.hpp: tcp.h's sockets as C++ connections.
*   DSocketConnection is a net::DConnection over a dj_tcp_connection it holds
* by value; DTcpConnector opens one, and DTcpAcceptor binds, listens, and
* accepts them, and can be closed from any thread to wake a blocked accept.
* The names and signatures are the replaced C++ tcp.hpp's, so client.hpp,
* server.hpp, reactor.hpp, tls.hpp, and http.hpp compile unchanged, while the
* socket code exists once, in tcp.c.
*   Each member forwards to one tcp.h function, called directly rather than
* through net.h's table. Nothing throws: connect and accept allocate the
* connection DOpenResult owns with nothrow new, and report a failure to as
* DIoError::out_of_memory.
*   C++98 or later. connect and accept fill a DOpenResult in place at every
* level, and from C++11, where it can be moved, also return one; the
* connection and the acceptor move from C++11 and copy at no level. Link
* tcp.c and net_common.c.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/net/cpp/tcp/tcp.hpp"
*     net::DTcpConnector  c;
*     net::DOpenResult    r = c.connect(endpoint);
*     net::DTcpAcceptor   a;
*     a.bind(endpoint);
*     a.accept(r);  // close() from another thread wakes it
*   Each connection is a net::DConnection over tcp.h. Nothing throws; a failed
* allocation is DIoError::out_of_memory.
*
* OPTIONS
* -------
*   Each connector's and acceptor's DSocketOptions: no_delay, reuse_address and
* reuse_port, connect_timeout_ms and io_timeout_ms, and listen_backlog.
*
* CONFIGURATION
* -------------
*   cfg_tcp.h's, through tcp.h: D_CFG_TCP 0, or no socket backend, and every
* connect and accept fails as unsupported.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/modules/net/cpp/tcp/tcp.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.17
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  OPTIONS
    -------
    1.  Tunables
         1.  DSocketOptions
2.  CONNECTIONS
    -----------
    1.  Handles
         1.  DSocketNativeHandle
    2.  Socket connections
         1.  DSocketConnection
3.  OPENING
    -------
    1.  Connecting
         1.  DTcpConnector
    2.  Accepting
         1.  DTcpAcceptor
4.  NATIVE HELPERS
    --------------
    1.  Kept for consumers
         1.  from_errno
         2.  set_cloexec
         3.  suppress_sigpipe
*/

#ifndef DJINTERP_NET_TCP_HPP
#define DJINTERP_NET_TCP_HPP 1

// std
#include <cstddef>  // std::size_t
#include <new>      // std::nothrow
// djinterp
#include "../../../../cpp/djinterp.hpp"  // framework root
#include "../net_common.hpp"  // DConnection, DEndpoint, DOpenResult, to_c
#include "../../c/tcp/tcp.h"             // the C transport


NS_DJINTERP
NS_NET


//==============================================================================
// 1.  OPTIONS
//==============================================================================

// 1.1    Tunables
//------------------------------------------------------------------------------
// 1.1.1
// DSocketOptions
//   struct: how connections are opened and listeners bound, with the
// replaced tcp.hpp's defaults; the backlog comes from cfg_tcp.h.
struct DSocketOptions
{
    /**
     * @brief Makes tcp.h's defaults: Nagle on, the address reused, no port
     *        reuse, no timeouts, and the default listen backlog.
     */
    DSocketOptions()
        : no_delay(false),
          reuse_address(true),
          reuse_port(false),
          connect_timeout_ms(0),
          io_timeout_ms(0),
          listen_backlog(D_INTERNAL_TCP_LISTEN_BACKLOG)
    {}

    bool no_delay;            // set TCP_NODELAY, disabling Nagle
    bool reuse_address;       // set SO_REUSEADDR on listeners
    bool reuse_port;          // set SO_REUSEPORT on listeners, where it exists
    long connect_timeout_ms;  // per address tried; 0 waits as the system does
    long io_timeout_ms;       // per read and write of a connection opened or
                              // accepted; 0: no limit
    int  listen_backlog;      // listen()'s backlog
};

NS_INTERNAL

    /**
     * @brief The dj_tcp_options equal to a DSocketOptions.
     *
     * @param[in] _options  the options.
     * @return the C options, field for field.
     */
    D_NODISCARD inline
    ::dj_tcp_options
    to_c_options(
        const DSocketOptions& _options
    ) D_NOEXCEPT
    {
        ::dj_tcp_options converted = ::dj_tcp_options();

        ::d_tcp_options_init(&converted);
        converted.connect_timeout_ms = _options.connect_timeout_ms;
        converted.io_timeout_ms      = _options.io_timeout_ms;
        converted.listen_backlog     = _options.listen_backlog;
        converted.no_delay           = _options.no_delay;
        converted.reuse_address      = _options.reuse_address;
        converted.reuse_port         = _options.reuse_port;

        return converted;
    }

NS_END  // internal


//==============================================================================
// 2.  CONNECTIONS
//==============================================================================

// 2.1    Handles
//------------------------------------------------------------------------------
// 2.1.1
// DSocketNativeHandle
//   type: a socket's native handle: an int descriptor under BSD sockets, as
// the replaced tcp.hpp returned, and tcp.h's dj_tcp_socket under Winsock.
#if (D_INTERNAL_TCP_BACKEND == D_ENV_TCP_BACKEND_WINSOCK)
    typedef ::dj_tcp_socket DSocketNativeHandle;
#else
    typedef int DSocketNativeHandle;
#endif  // D_INTERNAL_TCP_BACKEND

// 2.2    Socket connections
//------------------------------------------------------------------------------
// 2.2.1
// DSocketConnection
//   class: a connection over a connected socket, which it owns and closes
// on destruction. Both endpoints are recorded when it opens and outlive the
// socket. Not copyable; movable from C++11.
class DSocketConnection : public DConnection
{
public:
    // native_handle_type
    //   type: the socket's native handle, as native_handle() returns it.
    typedef DSocketNativeHandle native_handle_type;

    /**
     * @brief Makes a closed connection, for connect and accept to open in
     *        place.
     */
    DSocketConnection() D_NOEXCEPT
        : DConnection(),
          m_connection()
    {
        ::d_tcp_connection_init(&m_connection);
    }

    /**
     * @brief Adopts a connected socket. Ownership passes even when the socket
     *        is refused, as an invalid handle is, leaving the connection
     *        closed.
     *
     * @param[in] _fd     the socket, which this connection now owns.
     * @param[in] _proto  its protocol: tcp, unix_socket, or an adopted udp.
     */
    explicit
    DSocketConnection(
        native_handle_type _fd,
        DProtocol::value   _proto = DProtocol::tcp
    ) D_NOEXCEPT
        : DConnection(),
          m_connection()
    {
        (void)::d_tcp_connection_adopt(&m_connection,
                                       static_cast<dj_tcp_socket>(_fd),
                                       to_c(_proto));
    }

    /**
     * @brief Closes the socket, if one is open.
     */
    ~DSocketConnection() D_OVERRIDE
    {
        ::d_tcp_connection_close(&m_connection);
    }

#if (D_MOVE_ENABLED == 1)
    /**
     * @brief Takes another connection's socket and endpoints; the other is left
     *        closed.
     *
     * @param[in,out] _other  the connection to take from.
     */
    DSocketConnection(
        DSocketConnection&& _other
    ) D_NOEXCEPT
        : DConnection(),
          m_connection(_other.m_connection)
    {
        (void)::d_tcp_connection_release(&_other.m_connection);
    }

    /**
     * @brief Closes this connection's socket, if any, and takes another's; the
     *        other is left closed. Assigning a connection to itself keeps its
     *        socket.
     *
     * @param[in,out] _other  the connection to take from.
     * @return *this.
     */
    DSocketConnection& operator=(
        DSocketConnection&& _other
    ) D_NOEXCEPT
    {
        // assigning a connection to itself keeps its socket
        if (this != &_other)
        {
            ::d_tcp_connection_close(&m_connection);
            m_connection = _other.m_connection;
            (void)::d_tcp_connection_release(&_other.m_connection);
        }

        return *this;
    }
#endif  // D_MOVE_ENABLED

    // the connection's operations, each forwarded to tcp.h
    /**
     * @brief Reads what has arrived: tcp.h's d_tcp_connection_read.
     *
     * @param[out] _buffer  where the bytes go.
     * @param[in]  _size    the most to read.
     * @return the count read and DIoError::none; none and DIoError::none at the
     *         stream's end; or the error, as d_tcp_connection_read's.
     */
    D_NODISCARD
    DIoResult read(
        void*       _buffer,
        std::size_t _size
    ) D_OVERRIDE
    {
        return from_c(::d_tcp_connection_read(&m_connection,
                                              _buffer,
                                              _size));
    }

    /**
     * @brief Writes what the socket takes: tcp.h's d_tcp_connection_write.
     *
     * @param[in] _data  the bytes.
     * @param[in] _size  how many.
     * @return the count taken and DIoError::none, or the error, as
     *         d_tcp_connection_write's.
     */
    D_NODISCARD
    DIoResult write(
        const void* _data,
        std::size_t _size
    ) D_OVERRIDE
    {
        return from_c(::d_tcp_connection_write(&m_connection,
                                               _data,
                                               _size));
    }

    /**
     * @brief Whether a socket is open.
     *
     * @return true while the connection holds one.
     */
    D_NODISCARD
    bool is_open() const D_OVERRIDE
    {
        return ::d_tcp_connection_is_open(&m_connection);
    }

    /**
     * @brief Closes the socket; a closed connection stays closed.
     */
    void close() D_OVERRIDE
    {
        ::d_tcp_connection_close(&m_connection);

        return;
    }

    /**
     * @brief Shuts down a direction: tcp.h's d_tcp_connection_shutdown.
     *
     * @param[in] _mode  the direction or directions.
     * @return DIoError::none, or the error, as d_tcp_connection_shutdown's.
     */
    D_NODISCARD
    DIoError::value shutdown(
        DShutdownMode::value _mode
    ) D_OVERRIDE
    {
        return from_c(::d_tcp_connection_shutdown(&m_connection,
                                                  to_c(_mode)));
    }

    /**
     * @brief The remote endpoint recorded when the connection opened.
     *
     * @return the endpoint; a default endpoint when it is unknown.
     */
    D_NODISCARD
    DEndpoint remote_endpoint() const D_OVERRIDE
    {
        ::dj_net_endpoint recorded = ::dj_net_endpoint();

        return (::d_tcp_connection_remote_endpoint(&m_connection,
                                                   &recorded))
                   ? from_c(recorded)
                   : DEndpoint();
    }

    /**
     * @brief The local endpoint recorded when the connection opened.
     *
     * @return the endpoint; a default endpoint when it is unknown.
     */
    D_NODISCARD
    DEndpoint local_endpoint() const D_OVERRIDE
    {
        ::dj_net_endpoint recorded = ::dj_net_endpoint();

        return (::d_tcp_connection_local_endpoint(&m_connection,
                                                  &recorded))
                   ? from_c(recorded)
                   : DEndpoint();
    }

    /**
     * @brief The socket.
     *
     * @return the native handle; -1, or INVALID_SOCKET under Winsock, once
     *         closed.
     */
    D_NODISCARD
    native_handle_type native_handle() const D_NOEXCEPT
    {
        return static_cast<native_handle_type>(
                   ::d_tcp_connection_native(&m_connection));
    }

    /**
     * @brief The C connection beneath, still owned here, for tcp.h's and
     *        net.h's C algorithms.
     *
     * @return the C connection, valid as long as this one.
     */
    D_NODISCARD
    ::dj_tcp_connection& c_view() D_NOEXCEPT
    {
        return m_connection;
    }

    /**
     * @brief The C connection beneath, read-only.
     *
     * @return the C connection, valid as long as this one.
     */
    D_NODISCARD
    const ::dj_tcp_connection& c_view() const D_NOEXCEPT
    {
        return m_connection;
    }

private:
    D_DELETED_FN(DSocketConnection(const DSocketConnection&))
    D_DELETED_FN(DSocketConnection& operator=(const DSocketConnection&))

    ::dj_tcp_connection m_connection;
};


//==============================================================================
// 3.  OPENING
//==============================================================================
// A connector and an acceptor in the shapes client.hpp's connector concept,
// server.hpp, and tls.hpp take.

// 3.1    Connecting
//------------------------------------------------------------------------------
// 3.1.1
// DTcpConnector
//   class: opens socket_connections, over TCP or to a unix-domain path by
// the endpoint's protocol, with its DSocketOptions.
class DTcpConnector
{
public:
    /**
     * @brief Makes a connector with the default options.
     */
    DTcpConnector()
        : m_options()
    {}

    /**
     * @brief Makes a connector with the options given.
     *
     * @param[in] _options  the options, copied.
     */
    explicit
    DTcpConnector(
        const DSocketOptions& _options
    )
        : m_options(_options)
    {}

    /**
     * @brief The tunables the next connect uses.
     *
     * @return the options, to read or change.
     */
    D_NODISCARD
    DSocketOptions& options()
    {
        return m_options;
    }

    /**
     * @brief Resolves and connects, trying each address in turn.
     *
     * @param[in]  _endpoint  where to connect: a host and port, or a path.
     * @param[out] _out       on success owns the connection; otherwise
     *                        holds the error, any connection it held before
     *                        closed either way.
     * @return DIoError::none, or the error _out records.
     */
    DIoError::value connect(
        const DEndpoint& _endpoint,
        DOpenResult&     _out
    )
    {
        ::dj_net_endpoint      target = ::dj_net_endpoint();
        const DIoError::value stored = to_c(_endpoint,
                                            target);

        // an endpoint C cannot hold is refused before a socket exists
        if (stored != DIoError::none)
        {
            _out.fail(stored);

            return stored;
        }

        DSocketConnection* const opened =
            new (std::nothrow) DSocketConnection();

        // no connection to open into
        if (!opened)
        {
            _out.fail(DIoError::out_of_memory);

            return DIoError::out_of_memory;
        }

        const ::dj_tcp_options tuned  = internal::to_c_options(m_options);
        const DIoError::value result = from_c(::d_tcp_connect(&opened->c_view(),
                                                              &target,
                                                              &tuned));

        // a failed connect hands back only its error
        if (result != DIoError::none)
        {
            delete opened;
            _out.fail(result);

            return result;
        }

        _out.reset(opened);

        return DIoError::none;
    }

#if (D_MOVE_ENABLED == 1)
    /**
     * @brief Connects, returning the result, which C++11 can move.
     *
     * @param[in] _endpoint  the host and port.
     * @return the open connection, or the error that stopped it.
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
    DSocketOptions m_options;
};

// 3.2    Accepting
//------------------------------------------------------------------------------
// 3.2.1
// DTcpAcceptor
//   class: binds and listens on an endpoint, TCP or a unix-domain path, and
// accepts socket_connections. close may be called from another thread to
// wake an accept blocked in this one. Not copyable; movable from C++11.
class DTcpAcceptor
{
public:
    // native_handle_type
    //   type: the listening socket's native handle, as native_handle()
    // returns it.
    typedef DSocketNativeHandle native_handle_type;

    /**
     * @brief Makes a closed acceptor with the default options.
     */
    DTcpAcceptor()
        : m_listener(),
          m_options()
    {
        ::d_tcp_listener_init(&m_listener);
    }

    /**
     * @brief Makes a closed acceptor with the options given.
     *
     * @param[in] _options  the options, copied.
     */
    explicit
    DTcpAcceptor(
        const DSocketOptions& _options
    )
        : m_listener(),
          m_options(_options)
    {
        ::d_tcp_listener_init(&m_listener);
    }

    /**
     * @brief Stops listening, if it is.
     */
    ~DTcpAcceptor()
    {
        ::d_tcp_listener_close(&m_listener);
    }

#if (D_MOVE_ENABLED == 1)
    /**
     * @brief Takes another acceptor's listener and options; the other is left
     *        closed.
     *
     * @param[in,out] _other  the acceptor to take from.
     */
    DTcpAcceptor(
        DTcpAcceptor&& _other
    ) D_NOEXCEPT
        : m_listener(_other.m_listener),
          m_options(_other.m_options)
    {
        ::d_tcp_listener_init(&_other.m_listener);
    }

    /**
     * @brief Closes this acceptor's listener, if any, and takes another's; the
     *        other is left closed. Assigning an acceptor to itself keeps its
     *        listener.
     *
     * @param[in,out] _other  the acceptor to take from.
     * @return *this.
     */
    DTcpAcceptor& operator=(
        DTcpAcceptor&& _other
    ) D_NOEXCEPT
    {
        // assigning an acceptor to itself keeps its listener
        if (this != &_other)
        {
            ::d_tcp_listener_close(&m_listener);
            m_listener = _other.m_listener;
            m_options  = _other.m_options;
            ::d_tcp_listener_init(&_other.m_listener);
        }

        return *this;
    }
#endif  // D_MOVE_ENABLED

    /**
     * @brief Binds and listens, closing any earlier binding first.
     *
     * @param[in] _endpoint  the address and port; port 0 takes an ephemeral
     *                       one, which local_endpoint then reports.
     * @return DIoError::none, or the error that stopped it.
     */
    D_NODISCARD
    DIoError::value bind(
        const DEndpoint& _endpoint
    )
    {
        ::dj_net_endpoint      target = ::dj_net_endpoint();
        const DIoError::value stored = to_c(_endpoint,
                                            target);

        // an endpoint C cannot hold is refused before a socket exists
        if (stored != DIoError::none)
        {
            return stored;
        }

        const ::dj_tcp_options tuned = internal::to_c_options(m_options);

        return from_c(::d_tcp_listen(&m_listener,
                                     &target,
                                     &tuned));
    }

    /**
     * @brief Waits for a connection and accepts it.
     *
     * @param[out] _out  on success owns the connection; otherwise holds the
     *                   error, any connection it held before closed either
     *                   way.
     * @return DIoError::none, or the error _out records: DIoError::closed
     *         once the acceptor is closed, including by close from another
     *         thread during the wait.
     */
    DIoError::value accept(
        DOpenResult& _out
    )
    {
        DSocketConnection* const accepted =
            new (std::nothrow) DSocketConnection();

        // no connection to accept into
        if (!accepted)
        {
            _out.fail(DIoError::out_of_memory);

            return DIoError::out_of_memory;
        }

        const DIoError::value result =
            from_c(::d_tcp_accept(&m_listener,
                                  &accepted->c_view()));

        // a failed accept hands back only its error
        if (result != DIoError::none)
        {
            delete accepted;
            _out.fail(result);

            return result;
        }

        _out.reset(accepted);

        return DIoError::none;
    }

#if (D_MOVE_ENABLED == 1)
    /**
     * @brief Accepts the next connection, returning the result, which C++11 can
     *        move.
     *
     * @return the accepted connection, or the error, as accept(DOpenResult&)'s.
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
     * @brief Whether the acceptor is listening.
     *
     * @return true while it is.
     */
    D_NODISCARD
    bool is_open() const
    {
        return ::d_tcp_listener_is_open(&m_listener);
    }

    /**
     * @brief Stops listening, waking a blocked accept; a unix-domain path the
     *        acceptor created is removed.
     */
    void close()
    {
        ::d_tcp_listener_close(&m_listener);

        return;
    }

    /**
     * @brief The address bound.
     *
     * @return the endpoint; a default endpoint when nothing is bound.
     */
    D_NODISCARD
    DEndpoint local_endpoint() const
    {
        ::dj_net_endpoint recorded = ::dj_net_endpoint();

        return (::d_tcp_listener_local_endpoint(&m_listener,
                                                &recorded))
                   ? from_c(recorded)
                   : DEndpoint();
    }

    /**
     * @brief The listening socket.
     *
     * @return the native handle; -1, or INVALID_SOCKET under Winsock, when
     *         there is none.
     */
    D_NODISCARD
    native_handle_type native_handle() const D_NOEXCEPT
    {
        return static_cast<native_handle_type>(
                   ::d_tcp_listener_native(&m_listener));
    }

private:
    D_DELETED_FN(DTcpAcceptor(const DTcpAcceptor&))
    D_DELETED_FN(DTcpAcceptor& operator=(const DTcpAcceptor&))

    ::dj_tcp_listener m_listener;
    DSocketOptions    m_options;
};


//==============================================================================
// 4.  NATIVE HELPERS
//==============================================================================
// the replaced tcp.hpp's internal helpers that its consumers call:
// reactor.hpp maps errno and prepares the sockets it accepts itself, as the
// replaced tls.hpp mapped errno. Each now forwards to tcp.h, so the mapping
// and the preparation exist once.

// 4.1    Kept for consumers
//------------------------------------------------------------------------------
NS_INTERNAL

    // 4.1.1
    /**
     * @brief A native socket error as a DIoError, mapped as tcp.h maps its own.
     *
     * @param[in] _errnum  the native error: an errno value, or a
     *                     WSAGetLastError one under Winsock.
     * @return the DIoError it maps to.
     */
    D_NODISCARD inline
    DIoError::value
    from_errno(
        int _errnum
    ) D_NOEXCEPT
    {
        return from_c(::d_tcp_error_from_native(_errnum));
    }

    // 4.1.2
    /**
     * @brief Marks a socket close-on-exec.
     *
     * @param[in] _fd  the socket.
     */
    inline
    void
    set_cloexec(
        DSocketNativeHandle _fd
    ) D_NOEXCEPT
    {
        ::d_tcp_socket_cloexec(static_cast<dj_tcp_socket>(_fd));

        return;
    }

    // 4.1.3
    /**
     * @brief Stops a socket raising SIGPIPE, where the socket itself can say
     *        so; elsewhere tcp.h's sends pass MSG_NOSIGNAL.
     *
     * @param[in] _fd  the socket.
     */
    inline
    void
    suppress_sigpipe(
        DSocketNativeHandle _fd
    ) D_NOEXCEPT
    {
        ::d_tcp_socket_no_sigpipe(static_cast<dj_tcp_socket>(_fd));

        return;
    }

NS_END  // internal

NS_END  // net
NS_END  // djinterp


#endif  // DJINTERP_NET_TCP_HPP
