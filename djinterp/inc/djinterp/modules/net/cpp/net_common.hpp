/*******************************************************************************
* djinterp [net]                                                  net_common.hpp
*
* The C++ layer of the net foundation; net.hpp is the C++ umbrella, and
* includes it.
*   Built on net/net_common.h rather than beside it. The C header supplies the
* error taxonomy, the transport vocabulary, endpoint parsing and formatting,
* and the framing codec; this header gives them C++ spellings that convert to
* and from their C originals at no cost - the enumerations share values, and
* every conversion is a cast or a field copy - and adds what C cannot
* express:
*     - an owning std::string endpoint                                      [3]
*     - the runtime-polymorphic connection, with DOpenResult, and bridges
*       between it and net.h's dj_net_connection in both directions          [4]
*     - from C++11 the is_byte_stream trait, and from C++20 the
*       byte_stream concept, mirroring the connection surface statically    [5]
*     - generic stream algorithms, templates that call a concrete backend
*       directly, never through a table                                     [6]
*   DISPATCH: hold many connections polymorphically through connection&, and
* write hot generic code against is_byte_stream for static dispatch on a
* concrete backend. The abstract connection is itself a byte stream, so one
* algorithm serves both.
*   C++98 or later. Later standards only add: C++11 brings moves (of
* DOpenResult and DCConnection) and is_byte_stream, which needs expression
* SFINAE - below it the algorithms take any byte stream unchecked - C++17
* the DByteBuffer aliases, C++20 the byte_stream concept. The enumerations
* are scoped in structs at every level (decision 3.4), so the type of an
* DIoError is DIoError::value. Errors are returned, never thrown. Link
* net_common.c, which defines what net_common.h declares.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/net/cpp/net_common.hpp"
*     net::DEndpoint e;
*     if (net::DEndpoint::parse("example.com:443", e))
*         ...
*     // over any connection, or any type with read and write
*     net::write_all(connection, data, size);
*     net::read_exactly(connection, buffer, size);
*   A transport derives from net::DConnection; DCConnection and
* DCConnectionAdapter carry a connection across to net.h and back.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. The run-time choices are
* each call's limits, read_frame's ceiling defaulting to D_NET_FRAME_MAX.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. net_common.h's, from cfg_net.h.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/modules/net/cpp/net_common.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.17
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  NAMESPACE
    ---------
    1.  Keywords
         1.  D_KEYWORD_NET
         2.  NS_NET
2.  VOCABULARY
    ----------
    1.  Scalars and buffers
         1.  DByte
         2.  DPortType
         3.  DByteBuffer
         4.  DBytes
    2.  Errors
         1.  DIoError
    3.  Results and modes
         1.  DIoResult
         2.  DShutdownMode
         3.  DProtocol
    4.  Conversions to and from C
3.  ENDPOINTS
    ---------
    1.  The endpoint record
         1.  DEndpoint
    2.  Endpoint conversions
4.  CONNECTIONS
    -----------
    1.  The connection interface
         1.  DConnection
         2.  DOpenResult
    2.  Bridges to C
         1.  DCConnection
         2.  DCConnectionAdapter
5.  BYTE STREAMS
    ------------
    1.  Stream detection
         1.  is_byte_stream
         2.  byte_stream
    2.  Buffers
6.  STREAM ALGORITHMS
    -----------------
    1.  Defaults
         1.  default_io_chunk
         2.  default_max_frame
    2.  Exact transfers
    3.  Bulk transfers
    4.  Framing
*/

#ifndef DJINTERP_NET_COMMON_HPP
#define DJINTERP_NET_COMMON_HPP 1

// std
#include <cstddef>  // std::size_t
#include <cstring>  // std::memcpy
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root
#include "../c/net_common.h"          // the C foundation
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    // std
    #include <type_traits>  // std::integral_constant, std::is_same
    #include <utility>      // std::declval
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER
#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    // djinterp
    #include "../../../cpp/container/buffer/byte_buffer.hpp"  // DByteBuffer
#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t


//==============================================================================
// 1.  NAMESPACE
//==============================================================================
// the version macros live in net.h, which every C++ includer reaches through
// this header.

// 1.1    Keywords
//------------------------------------------------------------------------------
// 1.1.1
// D_KEYWORD_NET
//   keyword: resolves to `net`, for identifiers, macros, and namespaces of the
// networking subframework. Guarded, so the core may adopt it.
#ifndef D_KEYWORD_NET
    #define D_KEYWORD_NET net
#endif  // D_KEYWORD_NET

// 1.1.2
// NS_NET
//   namespace: opens the `net` namespace, the root of networking. Nest it
// inside NS_DJINTERP and close it with NS_END.
#ifndef NS_NET
    #define NS_NET D_NAMESPACE(D_KEYWORD_NET)
#endif  // NS_NET

NS_DJINTERP
NS_NET


//==============================================================================
// 2.  VOCABULARY
//==============================================================================
// the C vocabulary under C++ names. Each enumeration's enumerators are
// defined as their C counterparts, so the two cannot disagree.

// 2.1    Scalars and buffers
//------------------------------------------------------------------------------
// 2.1.1
// DByte
//   type: a single octet of wire data.
typedef unsigned char DByte;

// 2.1.2
// DPortType
//   type: a TCP or UDP port number, in host byte order; net.h's dj_net_port.
typedef ::dj_net_port DPortType;

#if D_ENV_LANG_IS_CPP17_OR_HIGHER
// 2.1.3
// DByteBuffer
//   type: the framework's growable byte buffer, DByteBuffer; C++17 and later,
// its own floor. Below that, the algorithms take a std::vector<byte> or a
// std::string instead.
typedef ::djinterp::DByteBuffer<> DByteBuffer;

// 2.1.4
// DBytes
//   type: shorthand for DByteBuffer; C++17 and later.
typedef DByteBuffer DBytes;
#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER

// 2.2    Errors
//------------------------------------------------------------------------------
// 2.2.1
// DIoError
//   enum: net.h's dj_net_error under C++ names: the transport failure
// taxonomy every backend maps its native codes onto. Scoped in a struct at
// every level (decision 3.4): the enumerators are DIoError::none and so on,
// the type is DIoError::value.
struct DIoError
{
    enum value
    {
        none                = D_NET_OK,
        closed              = D_NET_ERROR_CLOSED,
        would_block         = D_NET_ERROR_WOULD_BLOCK,
        timed_out           = D_NET_ERROR_TIMED_OUT,
        interrupted         = D_NET_ERROR_INTERRUPTED,
        connection_reset    = D_NET_ERROR_CONNECTION_RESET,
        connection_refused  = D_NET_ERROR_CONNECTION_REFUSED,
        connection_aborted  = D_NET_ERROR_CONNECTION_ABORTED,
        address_in_use      = D_NET_ERROR_ADDRESS_IN_USE,
        address_invalid     = D_NET_ERROR_ADDRESS_INVALID,
        host_unreachable    = D_NET_ERROR_HOST_UNREACHABLE,
        network_down        = D_NET_ERROR_NETWORK_DOWN,
        access_denied       = D_NET_ERROR_ACCESS_DENIED,
        invalid_argument    = D_NET_ERROR_INVALID_ARGUMENT,
        message_too_large   = D_NET_ERROR_MESSAGE_TOO_LARGE,
        too_many_open_files = D_NET_ERROR_TOO_MANY_OPEN_FILES,
        out_of_memory       = D_NET_ERROR_OUT_OF_MEMORY,
        unknown             = D_NET_ERROR_UNKNOWN,
        protocol            = D_NET_ERROR_PROTOCOL,
        unsupported         = D_NET_ERROR_UNSUPPORTED,
        address_unavailable = D_NET_ERROR_ADDRESS_UNAVAILABLE,
        host_not_found      = D_NET_ERROR_HOST_NOT_FOUND
    };
};

/**
 * @brief Describes an error in a short, static, English phrase.
 *
 * @param[in] _error  the error.
 * @return the phrase d_net_error_string gives; never NULL.
 */
D_NODISCARD inline
const char*
to_string(
    DIoError::value _error
)
{
    return ::d_net_error_string(static_cast<dj_net_error>(_error));
}

// 2.3    Results and modes
//------------------------------------------------------------------------------
// 2.3.1
// DIoResult
//   struct: the outcome of one read or write: how many bytes moved, and any
// error. A count of 0 with DIoError::none is a clean end of stream.
struct DIoResult
{
    /**
     * @brief Makes the result of nothing done: no bytes, no error.
     */
    DIoResult()
        : count(0),
          error(DIoError::none)
    {}

    /**
     * @brief Makes a result of a count and an error.
     *
     * @param[in] _count  how many bytes moved.
     * @param[in] _error  why the operation stopped; none when it did not.
     */
    DIoResult(
        std::size_t     _count,
        DIoError::value _error
    )
        : count(_count),
          error(_error)
    {}

    /**
     * @brief Whether no error occurred; the end of the stream is not one.
     *
     * @return true when the error is none.
     */
    D_NODISCARD
    bool ok() const
    {
        return (error == DIoError::none);
    }

    /**
     * @brief Whether this is a clean end of the stream.
     *
     * @return true for no bytes and no error.
     */
    D_NODISCARD
    bool eof() const
    {
        return ( (count == 0) &&
                 (error == DIoError::none) );
    }

    std::size_t     count;  // bytes transferred
    DIoError::value error;  // DIoError::none on success
};

// 2.3.2
// DShutdownMode
//   enum: which direction of a duplex connection a shutdown closes; the
// type is DShutdownMode::value (decision 3.4).
struct DShutdownMode
{
    enum value
    {
        read  = D_NET_SHUTDOWN_READ,
        write = D_NET_SHUTDOWN_WRITE,
        both  = D_NET_SHUTDOWN_BOTH
    };
};

// 2.3.3
// DProtocol
//   enum: the transport an endpoint or connection uses; the type is
// DProtocol::value (decision 3.4). `unix_socket`, not `unix`, because `unix`
// is a predefined macro on some platforms.
struct DProtocol
{
    enum value
    {
        tcp         = D_NET_PROTOCOL_TCP,
        udp         = D_NET_PROTOCOL_UDP,
        unix_socket = D_NET_PROTOCOL_UNIX
    };
};

// 2.4    Conversions to and from C
//------------------------------------------------------------------------------
// to_c and from_c cross between each C++ vocabulary type and its net.h
// original. Each is a cast or a field copy, and inlines to nothing.
/**
 * @brief An error under its C name.
 *
 * @param[in] _error  the error.
 * @return the C value of the same number; the enumerators are defined as each
 *         other's, so this is a cast.
 */
D_NODISCARD inline
dj_net_error
to_c(
    DIoError::value _error
)
{
    return static_cast<dj_net_error>(_error);
}

/**
 * @brief A C error under its C++ name.
 *
 * @param[in] _error  the error.
 * @return the C++ value of the same number; the enumerators are defined as each
 *         other's, so this is a cast.
 */
D_NODISCARD inline
DIoError::value
from_c(
    dj_net_error _error
)
{
    return static_cast<DIoError::value>(_error);
}

/**
 * @brief A shutdown mode under its C name.
 *
 * @param[in] _mode  the mode.
 * @return the C value of the same number; the enumerators are defined as each
 *         other's, so this is a cast.
 */
D_NODISCARD inline
dj_net_shutdown
to_c(
    DShutdownMode::value _mode
)
{
    return static_cast<dj_net_shutdown>(_mode);
}

/**
 * @brief A C shutdown mode under its C++ name.
 *
 * @param[in] _mode  the mode.
 * @return the C++ value of the same number; the enumerators are defined as each
 *         other's, so this is a cast.
 */
D_NODISCARD inline
DShutdownMode::value
from_c(
    dj_net_shutdown _mode
)
{
    return static_cast<DShutdownMode::value>(_mode);
}

/**
 * @brief A protocol under its C name.
 *
 * @param[in] _protocol  the protocol.
 * @return the C value of the same number; the enumerators are defined as each
 *         other's, so this is a cast.
 */
D_NODISCARD inline
dj_net_protocol
to_c(
    DProtocol::value _protocol
)
{
    return static_cast<dj_net_protocol>(_protocol);
}

/**
 * @brief A C protocol under its C++ name.
 *
 * @param[in] _protocol  the protocol.
 * @return the C++ value of the same number; the enumerators are defined as each
 *         other's, so this is a cast.
 */
D_NODISCARD inline
DProtocol::value
from_c(
    dj_net_protocol _protocol
)
{
    return static_cast<DProtocol::value>(_protocol);
}

/**
 * @brief A result as net.h's record.
 *
 * @param[in] _result  the result.
 * @return the record, field for field.
 */
D_NODISCARD inline
dj_net_io_result
to_c(
    const DIoResult& _result
)
{
    return ::d_net_io_result_make(_result.count,
                                  to_c(_result.error));
}

/**
 * @brief net.h's record as a result.
 *
 * @param[in] _result  the record.
 * @return the result, field for field.
 */
D_NODISCARD inline
DIoResult
from_c(
    const dj_net_io_result& _result
)
{
    return DIoResult(_result.count,
                     from_c(_result.error));
}


//==============================================================================
// 3.  ENDPOINTS
//==============================================================================
// an endpoint owning its host as a std::string. Parsing and formatting go
// through net.h's span functions, so the C and C++ forms read and write
// exactly the same text.

// 3.1    The endpoint record
//------------------------------------------------------------------------------
// 3.1.1
// DEndpoint
//   struct: a transport address: a host, a port, and a protocol. `host` is a
// name or a numeric literal, resolved by a backend, never here; for
// DProtocol::unix_socket it is a filesystem path and `port` is 0.
struct DEndpoint
{
    /**
     * @brief Makes an empty endpoint: no host, port 0, TCP.
     */
    DEndpoint()
        : host(),
          port(0),
          proto(DProtocol::tcp)
    {}

    /**
     * @brief Makes an endpoint of a host, a port and a protocol.
     *
     * @param[in] _host   a name or a numeric literal, resolved by a backend,
     *                    never here; a path for unix_socket.
     * @param[in] _port   the port; 0 for unix_socket.
     * @param[in] _proto  the protocol.
     */
    DEndpoint(
        const std::string& _host,
        DPortType          _port,
        DProtocol::value   _proto = DProtocol::tcp
    )
        : host(_host),
          port(_port),
          proto(_proto)
    {}

    /**
     * @brief A unix-domain endpoint at a path, so named because `unix` is a
     *        predefined macro on some platforms.
     *
     * @param[in] _path  the socket's path.
     * @return the endpoint, its port 0.
     */
    D_NODISCARD static
    DEndpoint local(
        const std::string& _path
    )
    {
        return DEndpoint(_path,
                         0,
                         DProtocol::unix_socket);
    }

    /**
     * @brief Whether this is a unix-domain endpoint.
     *
     * @return true for unix_socket.
     */
    D_NODISCARD
    bool is_unix() const
    {
        return (proto == DProtocol::unix_socket);
    }

    /**
     * @brief Formats the endpoint as d_net_endpoint_format_parts does.
     *
     * @return "host:port", "[host]:port" for a host containing a colon, or
     *         the path of a unix-domain endpoint.
     */
    D_NODISCARD
    std::string to_string() const
    {
        const ::dj_pack_text text   = { host.data(), host.size() };
        const std::size_t   length = ::d_net_endpoint_format_parts(text,
                                                                   port,
                                                                   to_c(proto),
                                                                   D_NULLPTR,
                                                                   0);

        // measured first, so the second pass always fits
        std::string out(length + 1,
                        '\0');

        (void)::d_net_endpoint_format_parts(text,
                                            port,
                                            to_c(proto),
                                            &out[0],
                                            out.size());
        out.resize(length);

        return out;
    }

    /**
     * @brief Whether two endpoints are equal in all three fields.
     *
     * @param[in] _other  the other endpoint.
     * @return true when host, port and protocol match.
     */
    D_NODISCARD
    bool operator==(
        const DEndpoint& _other
    ) const
    {
        return ( (host == _other.host)  &&
                 (port == _other.port)  &&
                 (proto == _other.proto) );
    }

    /**
     * @brief Whether two endpoints differ in any field.
     *
     * @param[in] _other  the other endpoint.
     * @return true when host, port or protocol differs.
     */
    D_NODISCARD
    bool operator!=(
        const DEndpoint& _other
    ) const
    {
        return (!(*this == _other));
    }

    /**
     * @brief Parses "host:port" or "[host]:port" into an endpoint.
     *
     * The rules are d_net_endpoint_parse_parts's: a host containing a colon
     * must be bracketed, neither the host nor the port may be empty, and
     * the port lies in 1..65535.
     *
     * @param[in]  _text   the text.
     * @param[out] _out    receives the endpoint; unchanged on failure.
     * @param[in]  _proto  the protocol to record; not unix_socket, which has
     *                     no text form - use local().
     * @return true if the text parsed.
     */
    D_NODISCARD static
    bool parse(
        const std::string& _text,
        DEndpoint&         _out,
        DProtocol::value   _proto = DProtocol::tcp
    )
    {
        // unix-domain endpoints have no text form
        if (_proto == DProtocol::unix_socket)
        {
            return false;
        }

        const ::dj_pack_text text       = { _text.data(), _text.size() };
        ::dj_pack_text       host_text  = { D_NULLPTR, 0 };
        DPortType            port_value = 0;

        // the C parser validates, and hands back the host within _text
        if (::d_net_endpoint_parse_parts(text,
                                         &host_text,
                                         &port_value) != D_NET_OK)
        {
            return false;
        }

        _out = DEndpoint(std::string(host_text.data,
                                     host_text.length),
                         port_value,
                         _proto);

        return true;
    }

    std::string      host;   // a name, a numeric literal, or a path
    DPortType        port;   // host byte order; 0 for unix-domain
    DProtocol::value proto;  // the transport
};

// 3.2    Endpoint conversions
//------------------------------------------------------------------------------
/**
 * @brief Copies a dj_net_endpoint into an endpoint; it cannot fail.
 *
 * @param[in] _endpoint  the C endpoint.
 * @return the endpoint.
 */
D_NODISCARD inline
DEndpoint
from_c(
    const dj_net_endpoint& _endpoint
)
{
    const ::dj_pack_text host = ::d_net_endpoint_host(&_endpoint);

    return DEndpoint(std::string(host.data,
                                 host.length),
                     _endpoint.port,
                     from_c(_endpoint.protocol));
}

/**
 * @brief Stores an endpoint in a dj_net_endpoint.
 *
 * @param[in]  _endpoint  the endpoint.
 * @param[out] _out       receives it; unchanged on failure.
 * @return DIoError::none; DIoError::address_invalid for a host longer than
 *         D_NET_HOST_MAX or holding a NUL.
 */
D_NODISCARD inline
DIoError::value
to_c(
    const DEndpoint& _endpoint,
    dj_net_endpoint& _out
)
{
    const ::dj_pack_text host = { _endpoint.host.data(),
                                 _endpoint.host.size() };

    return from_c(::d_net_endpoint_set(&_out,
                                       host,
                                       _endpoint.port,
                                       to_c(_endpoint.proto)));
}


//==============================================================================
// 4.  CONNECTIONS
//==============================================================================
// the runtime-polymorphic I/O object, and the two bridges that let a C
// connection serve C++ callers and a C++ connection serve C ones.

// 4.1    The connection interface
//------------------------------------------------------------------------------
// 4.1.1
// DConnection
//   class: an abstract, bidirectional byte stream. Backends derive from it
// and implement the four pure operations; the other three have defaults a
// backend may override. Every operation reports failure by its return value
// and none throws. The base is neither copyable nor directly constructible.
class DConnection
{
public:
    /**
     * @brief Destroys a connection; a backend releases its resource in its own.
     */
    virtual
    ~DConnection();

    /**
     * @brief Reads up to `_size` bytes into `_buffer`.
     *
     * A blocking connection waits until at least one byte arrives, the
     * stream ends, or an error strikes.
     *
     * @param[out] _buffer  receives the bytes.
     * @param[in]  _size    its size in bytes.
     * @return the bytes read and any error; a count of 0 with DIoError::none
     *         is the end of the stream.
     */
    D_NODISCARD virtual
    DIoResult read(
        void*       _buffer,
        std::size_t _size
    ) = 0;

    /**
     * @brief Writes up to `_size` bytes from `_data`.
     *
     * A short count is not an error; write_all insists on the whole buffer.
     *
     * @param[in] _data  the bytes.
     * @param[in] _size  how many.
     * @return the bytes written and any error.
     */
    D_NODISCARD virtual
    DIoResult write(
        const void* _data,
        std::size_t _size
    ) = 0;

    /**
     * @brief Whether the connection is still usable.
     *
     * @return true while it is.
     */
    D_NODISCARD virtual
    bool is_open() const = 0;

    /**
     * @brief Releases the underlying resource.
     *
     * @note Idempotent.
     */
    virtual
    void close() = 0;

    /**
     * @brief Closes one or both directions, leaving the resource open.
     *
     * The default does nothing and succeeds; stream backends override it.
     *
     * @param[in] _mode  the direction or directions.
     * @return DIoError::none, or the backend's error.
     */
    D_NODISCARD virtual
    DIoError::value shutdown(
        DShutdownMode::value _mode
    )
    {
        (void)_mode;

        return DIoError::none;
    }

    /**
     * @brief The peer's address.
     *
     * @return the address; the default, for a backend that cannot tell, is an
     *         empty endpoint.
     */
    D_NODISCARD virtual
    DEndpoint remote_endpoint() const
    {
        return DEndpoint();
    }

    /**
     * @brief The local address.
     *
     * @return the address; the default, for a backend that cannot tell, is an
     *         empty endpoint.
     */
    D_NODISCARD virtual
    DEndpoint local_endpoint() const
    {
        return DEndpoint();
    }

protected:
    /**
     * @brief Makes the interface part of a connection.
     */
    DConnection()
    {}

private:
    D_DELETED_FN(DConnection(const DConnection&))
    D_DELETED_FN(DConnection& operator=(const DConnection&))
};

// 4.1.2
// DOpenResult
//   class: an owned connection, or the error that prevented producing one;
// what connect and accept produce. Not copyable at any level, and movable
// from C++11. C++98 cannot return such a type by value, so every connect and
// accept fills one in place at every level; from C++11 each also returns one.
class DOpenResult
{
public:
    /**
     * @brief Makes an empty result: no connection, no error.
     */
    DOpenResult()
        : error(DIoError::none),
          m_conn(D_NULLPTR)
    {}

    /**
     * @brief Makes the result of a failure.
     *
     * @param[in] _error  why there is no connection.
     */
    explicit
    DOpenResult(
        DIoError::value _error
    )
        : error(_error),
          m_conn(D_NULLPTR)
    {}

    /**
     * @brief Makes the result of a success, adopting a connection that new
     *        allocated.
     *
     * @param[in,out] _conn  the connection, now owned here.
     */
    explicit
    DOpenResult(
        DConnection* _conn
    )
        : error(DIoError::none),
          m_conn(_conn)
    {}

#if (D_MOVE_ENABLED == 1)
    /**
     * @brief Takes another result's connection and error, leaving it empty.
     *
     * @param[in,out] _other  the result to take from.
     */
    DOpenResult(
        DOpenResult&& _other
    ) D_NOEXCEPT
        : error(_other.error),
          m_conn(_other.m_conn)
    {
        _other.m_conn = D_NULLPTR;
    }

    /**
     * @brief Deletes this result's connection, if any, and takes another's and
     *        its error, leaving the other empty. Assigning a result to itself
     *        keeps it.
     *
     * @param[in,out] _other  the result to take from.
     * @return *this.
     */
    DOpenResult& operator=(
        DOpenResult&& _other
    ) D_NOEXCEPT
    {
        // assigning a result to itself keeps it
        if (this != &_other)
        {
            delete m_conn;
            m_conn        = _other.m_conn;
            error         = _other.error;
            _other.m_conn = D_NULLPTR;
        }

        return *this;
    }
#endif  // D_MOVE_ENABLED

    /**
     * @brief Closes and deletes the connection still owned, if any.
     */
    ~DOpenResult()
    {
        delete m_conn;
    }

    /**
     * @brief Whether a connection was produced, with no error.
     *
     * @return true when there is one and the error is none.
     */
    D_NODISCARD
    bool ok() const
    {
        return ( (m_conn != D_NULLPTR) &&
                 (error == DIoError::none) );
    }

    /**
     * @brief The connection, still owned here.
     *
     * @return the connection; NULL when there is none.
     */
    D_NODISCARD
    DConnection* get() const
    {
        return m_conn;
    }

    /**
     * @brief Hands ownership of the connection to the caller.
     *
     * @return the connection, the caller's to delete; NULL when there was none.
     */
    D_NODISCARD
    DConnection* release()
    {
        DConnection* const released = m_conn;

        m_conn = D_NULLPTR;

        return released;
    }

    /**
     * @brief Adopts a connection, or nothing, with no error, deleting the one
     *        held before; what a producer calls on success. Adopting the
     *        connection already held keeps it.
     *
     * @param[in,out] _conn  the connection, now owned here; NULL for none.
     */
    void reset(
        DConnection* _conn = D_NULLPTR
    )
    {
        // adopting the connection already held keeps it
        if (_conn != m_conn)
        {
            delete m_conn;
            m_conn = _conn;
        }

        error = DIoError::none;

        return;
    }

    /**
     * @brief Records an error and deletes any connection held; what a producer
     *        calls on failure.
     *
     * @param[in] _error  the error.
     */
    void fail(
        DIoError::value _error
    )
    {
        delete m_conn;
        m_conn = D_NULLPTR;
        error  = _error;

        return;
    }

    /**
     * @brief Exchanges the connections and the errors of two results.
     *
     * @param[in,out] _other  the other result.
     */
    void swap(
        DOpenResult& _other
    ) D_NOEXCEPT
    {
        DConnection* const    conn   = m_conn;
        const DIoError::value failed = error;

        m_conn        = _other.m_conn;
        error         = _other.error;
        _other.m_conn = conn;
        _other.error  = failed;

        return;
    }

    /**
     * @brief The owned connection.
     *
     * @return the connection; undefined when there is none.
     */
    D_NODISCARD
    DConnection& operator*() const
    {
        return *m_conn;
    }

    /**
     * @brief The owned connection, for member access.
     *
     * @return the connection; NULL when there is none.
     */
    D_NODISCARD
    DConnection* operator->() const
    {
        return m_conn;
    }

    DIoError::value error;  // why there is no connection, otherwise none

private:
    D_DELETED_FN(DOpenResult(const DOpenResult&))
    D_DELETED_FN(DOpenResult& operator=(const DOpenResult&))

    DConnection* m_conn;  // owned; null when there is none
};

// 4.2    Bridges to C
//------------------------------------------------------------------------------
// 4.2.1
// DCConnection
//   class: a C++ connection over a C one, which it owns. Every operation
// forwards to net.h's dispatch, so a C backend serves C++ callers unchanged.
// Destruction closes the C connection and releases it through its destroy
// operation, as d_net_connection_destroy does.
class DCConnection : public DConnection
{
public:
    /**
     * @brief Adopts a C connection.
     *
     * @param[in,out] _connection  the C connection, now owned here; NULL makes
     *                             an empty one.
     */
    explicit
    DCConnection(
        dj_net_connection* _connection
    ) D_NOEXCEPT
        : DConnection(),
          m_connection(_connection)
    {}

#if (D_MOVE_ENABLED == 1)
    /**
     * @brief Takes another's C connection, leaving it empty.
     *
     * @param[in,out] _other  the connection to take from.
     */
    DCConnection(
        DCConnection&& _other
    ) D_NOEXCEPT
        : DConnection(),
          m_connection(_other.m_connection)
    {
        _other.m_connection = D_NULLPTR;
    }

    /**
     * @brief Destroys this one's C connection, if any, and takes another's,
     *        leaving it empty. Assigning a connection to itself keeps it.
     *
     * @param[in,out] _other  the connection to take from.
     * @return *this.
     */
    DCConnection& operator=(
        DCConnection&& _other
    ) D_NOEXCEPT
    {
        // assigning a connection to itself keeps it
        if (this != &_other)
        {
            ::d_net_connection_destroy(m_connection);
            m_connection        = _other.m_connection;
            _other.m_connection = D_NULLPTR;
        }

        return *this;
    }
#endif  // D_MOVE_ENABLED

    /**
     * @brief Destroys the owned C connection; a moved-from one holds none.
     */
    ~DCConnection() D_OVERRIDE;

    // the connection's operations, each forwarded to net.h's dispatch
    /**
     * @brief Reads what has arrived, through net.h's dispatch.
     *
     * @param[out] _buffer  where the bytes go.
     * @param[in]  _size    the most to read.
     * @return the count read and DIoError::none, none at the stream's end; or
     *         the error.
     */
    D_NODISCARD
    DIoResult read(
        void*       _buffer,
        std::size_t _size
    ) D_OVERRIDE;

    /**
     * @brief Writes what the connection takes, through net.h's dispatch.
     *
     * @param[in] _data  the bytes.
     * @param[in] _size  how many.
     * @return the count taken and DIoError::none, or the error.
     */
    D_NODISCARD
    DIoResult write(
        const void* _data,
        std::size_t _size
    ) D_OVERRIDE;

    /**
     * @brief Whether the C connection is still usable, by net_common.h's
     *        dispatch.
     *
     * @return true while it is.
     */
    D_NODISCARD
    bool is_open() const D_OVERRIDE;

    /**
     * @brief Closes the C connection, by net_common.h's dispatch.
     */
    void close() D_OVERRIDE;

    /**
     * @brief Shuts down a direction, through net.h's dispatch.
     *
     * @param[in] _mode  the direction or directions.
     * @return DIoError::none, or the error.
     */
    D_NODISCARD
    DIoError::value shutdown(
        DShutdownMode::value _mode
    ) D_OVERRIDE;

    /**
     * @brief The peer's address, as the C connection gives it.
     *
     * @return the address; an empty endpoint when it cannot give one.
     */
    D_NODISCARD
    DEndpoint remote_endpoint() const D_OVERRIDE;

    /**
     * @brief The local address, as the C connection gives it.
     *
     * @return the address; an empty endpoint when it cannot give one.
     */
    D_NODISCARD
    DEndpoint local_endpoint() const D_OVERRIDE;

    /**
     * @brief The C connection, still owned here.
     *
     * @return the connection.
     */
    D_NODISCARD
    dj_net_connection* native() const D_NOEXCEPT
    {
        return m_connection;
    }

    /**
     * @brief Hands the C connection back, owned by the caller again.
     *
     * @return the C connection; NULL when there was none.
     */
    D_NODISCARD
    dj_net_connection* release() D_NOEXCEPT
    {
        dj_net_connection* const released = m_connection;

        m_connection = D_NULLPTR;

        return released;
    }

private:
    D_DELETED_FN(DCConnection(const DCConnection&))
    D_DELETED_FN(DCConnection& operator=(const DCConnection&))

    dj_net_connection* m_connection;  // owned; may be NULL
};

// 4.2.2
// DCConnectionAdapter
//   class: a C connection over a C++ one, which it borrows. get() returns a
// dj_net_connection* that C code - net.h's algorithms, or a C protocol
// kernel - drives exactly as it drives a C backend. The adapter must outlive
// every use of that pointer, so it neither copies nor moves. From C++11 its
// operations are noexcept: should the connection throw, the program
// terminates rather than unwinding through C frames, which cannot be
// unwound. C++98 has no such guarantee to give, and net's connections report
// failure by value rather than throw, so none needs it.
class DCConnectionAdapter
{
public:
    /**
     * @brief Makes a C connection that forwards each operation to a borrowed
     *        C++ one.
     *
     * @param[in,out] _target  the connection forwarded to, borrowed for the
     *                         adapter's lifetime.
     */
    explicit
    DCConnectionAdapter(
        DConnection& _target
    ) D_NOEXCEPT
        : m_base(),
          m_target(&_target)
    {
        m_base.vtable = &m_vtable();
    }

    /**
     * @brief The C connection.
     *
     * @return the connection, valid while the adapter lives.
     */
    D_NODISCARD
    dj_net_connection* get() D_NOEXCEPT
    {
        return &m_base;
    }

private:
    /**
     * @brief The adapter whose first member a C connection is.
     *
     * @param[in] _connection  the C connection, an adapter's.
     * @return the adapter.
     */
    static
    DCConnectionAdapter& m_of(
        dj_net_connection* _connection
    ) D_NOEXCEPT
    {
        return *reinterpret_cast<DCConnectionAdapter*>(_connection);
    }

    /**
     * @brief The adapter whose first member a C connection is, read-only.
     *
     * @param[in] _connection  the C connection, an adapter's.
     * @return the adapter.
     */
    static
    const DCConnectionAdapter& m_of(
        const dj_net_connection* _connection
    ) D_NOEXCEPT
    {
        return *reinterpret_cast<const DCConnectionAdapter*>(_connection);
    }

    /**
     * @brief Stores a known address.
     *
     * @param[in]  _address  the address; an empty host means unknown.
     * @param[out] _out      receives the C endpoint.
     * @return true when the address is known; false otherwise.
     */
    static
    bool m_export(
        const DEndpoint& _address,
        dj_net_endpoint* _out
    ) D_NOEXCEPT;

    // the operations, each forwarded to the borrowed connection
    /**
     * @brief Reads through the borrowed connection: the C connection's read.
     *
     * @param[in,out] _connection  the adapter's C connection.
     * @param[out]    _buffer      where the bytes go.
     * @param[in]     _size        the most to read.
     * @return the borrowed connection's result, as C's.
     */
    static
    dj_net_io_result m_read(
        dj_net_connection* _connection,
        void*              _buffer,
        std::size_t        _size
    ) D_NOEXCEPT;

    /**
     * @brief Writes through the borrowed connection: the C connection's write.
     *
     * @param[in,out] _connection  the adapter's C connection.
     * @param[in]     _data        the bytes.
     * @param[in]     _size        how many.
     * @return the borrowed connection's result, as C's.
     */
    static
    dj_net_io_result m_write(
        dj_net_connection* _connection,
        const void*        _data,
        std::size_t        _size
    ) D_NOEXCEPT;

    /**
     * @brief Whether the borrowed connection is open; the table's is_open.
     *
     * @param[in] _connection  the adapter's C connection.
     * @return true while it is.
     */
    static
    bool m_is_open(
        const dj_net_connection* _connection
    ) D_NOEXCEPT;

    /**
     * @brief Closes the borrowed connection: the C connection's close.
     *
     * @param[in,out] _connection  the adapter's C connection.
     */
    static
    void m_close(
        dj_net_connection* _connection
    ) D_NOEXCEPT;

    /**
     * @brief Shuts down a direction of the borrowed connection: the C
     *        connection's shutdown.
     *
     * @param[in,out] _connection  the adapter's C connection.
     * @param[in]     _mode        the direction or directions.
     * @return the borrowed connection's error, as C's.
     */
    static
    dj_net_error m_shutdown(
        dj_net_connection* _connection,
        dj_net_shutdown    _mode
    ) D_NOEXCEPT;

    /**
     * @brief The borrowed connection's peer address; the table's
     *        remote_endpoint.
     *
     * @param[in]  _connection  the adapter's C connection.
     * @param[out] _out         receives the address.
     * @return true when it is known.
     */
    static
    bool m_remote_endpoint(
        const dj_net_connection* _connection,
        dj_net_endpoint*         _out
    ) D_NOEXCEPT;

    /**
     * @brief The borrowed connection's local address; the table's
     *        local_endpoint.
     *
     * @param[in]  _connection  the adapter's C connection.
     * @param[out] _out         receives the address.
     * @return true when it is known.
     */
    static
    bool m_local_endpoint(
        const dj_net_connection* _connection,
        dj_net_endpoint*         _out
    ) D_NOEXCEPT;

    /**
     * @brief The one table every adapter points at: no destroy, since the
     *        adapter's storage belongs to its owner, and no available, since a
     *        C++ connection cannot say how much is waiting.
     *
     * @return the table.
     */
    static
    const dj_net_connection_vtable& m_vtable() D_NOEXCEPT;

    D_DELETED_FN(DCConnectionAdapter(const DCConnectionAdapter&))
    D_DELETED_FN(DCConnectionAdapter& operator=(const DCConnectionAdapter&))

    dj_net_connection m_base;    // the C head; must stay first
    DConnection*      m_target;  // borrowed
};

// the cast from the C head back to the adapter rests on standard layout,
// which C++11 can ask about; C++98's POD rules say less, and every compiler
// lays the class out the same either way
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
D_STATIC_ASSERT((std::is_standard_layout<DCConnectionAdapter>::value),
                "DCConnectionAdapter must be standard-layout, so that its "
                "first member converts to the adapter and back");
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


//==============================================================================
// 5.  BYTE STREAMS
//==============================================================================
// A byte stream is any type offering the connection surface statically: read
// and write returning DIoResult, is_open convertible to bool, and close. The
// abstract connection is one, as is every concrete backend.

// 5.1    Stream detection
//------------------------------------------------------------------------------
// detecting the four operations takes expression SFINAE, which C++11 brought,
// so the trait and the concept exist from C++11 and C++20. Below C++11 the
// algorithms still take any byte stream; they just cannot check it first.
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
NS_INTERNAL

    // is_byte_stream_helper
    //   trait: detects the four operations. m_check's first overload
    // survives substitution only when all four are present with their
    // shapes; the second catches every other type.
    template<typename Type>
    struct is_byte_stream_helper
    {
    private:
        /**
         * @brief Probes a Candidate for a byte stream's four operations; chosen
         *        when every expression is well-formed, and never defined.
         *
         * @param[in] _overload  0, which prefers this overload to the other.
         * @return whether each operation has the type a byte stream gives it.
         */
        template<typename Candidate>
        static
        std::integral_constant<
            bool,
            ( std::is_same<decltype(std::declval<Candidate&>().read(
                                        std::declval<void*>(),
                                        std::declval<std::size_t>())),
                           DIoResult>::value    &&
              std::is_same<decltype(std::declval<Candidate&>().write(
                                        std::declval<const void*>(),
                                        std::declval<std::size_t>())),
                           DIoResult>::value    &&
              std::is_convertible<decltype(
                                      std::declval<Candidate&>().is_open()),
                                  bool>::value  &&
              std::is_void<decltype(static_cast<void>(
                  std::declval<Candidate&>().close()))>::value )> m_check(
            int _overload
        );

        /**
         * @brief The probe chosen when the other is ill-formed; never defined.
         *
         * @return false.
         */
        template<typename Candidate>
        static
        std::false_type m_check(
            ...
        );

    public:
        static constexpr bool value = decltype(m_check<Type>(0))::value;
    };

NS_END  // internal

// 5.1.1
// is_byte_stream
//   trait: whether Type is a byte stream; available from C++11.
template<typename Type>
struct is_byte_stream
    : std::integral_constant<bool,
                             internal::is_byte_stream_helper<Type>::value>
{};

#if D_ENV_LANG_IS_CPP20_OR_HIGHER
// 5.1.2
// byte_stream
//   concept: is_byte_stream as a concept, for constraining templates; C++20
// and later.
template<typename Type>
concept byte_stream = is_byte_stream<Type>::value;
#endif  // D_ENV_LANG_IS_CPP20_OR_HIGHER
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

NS_INTERNAL

    // require_byte_stream
    //   function: what every algorithm asks first: from C++11, a
    // compile-time check that Stream is a byte stream; below C++11, where
    // that check cannot be made, nothing.
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    /**
     * @brief Fails to compile, with a message, unless Stream is a byte stream;
     *        C++11 and later.
     */
    template<typename Stream>
    inline
    void
    require_byte_stream()
    {
        D_STATIC_ASSERT(is_byte_stream<Stream>::value,
                        "net: the stream must be a byte stream -- read and "
                        "write returning DIoResult, is_open, close");

        return;
    }
#else
    /**
     * @brief Checks nothing: below C++11 the check cannot be made.
     */
    template<typename Stream>
    inline
    void
    require_byte_stream()
    {
        return;
    }
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

NS_END  // internal

// 5.2    Buffers
//------------------------------------------------------------------------------
NS_INTERNAL

    /**
     * @brief Appends bytes to a std::vector<DByte>.
     *
     * @note The algorithms accept a std::vector<DByte>, a std::string, or any
     *       buffer with a member append(const DByte*, std::size_t), djinterp's
     *       byte buffer among them. The two library buffers have exact
     *       overloads, which a call prefers to the template; any other buffer
     *       takes the template, and one with no such member fails to compile
     *       there.
     *
     * @param[in,out] _out   the buffer.
     * @param[in]     _data  the bytes.
     * @param[in]     _size  how many.
     */
    inline
    void
    append_bytes(
        std::vector<DByte>& _out,
        const DByte*        _data,
        std::size_t         _size
    )
    {
        _out.insert(_out.end(),
                    _data,
                    _data + _size);

        return;
    }

    /**
     * @brief Appends bytes to a std::string.
     *
     * @param[in,out] _out   the buffer.
     * @param[in]     _data  the bytes.
     * @param[in]     _size  how many.
     */
    inline
    void
    append_bytes(
        std::string& _out,
        const DByte* _data,
        std::size_t  _size
    )
    {
        _out.append(reinterpret_cast<const char*>(_data),
                    _size);

        return;
    }

    /**
     * @brief Appends bytes to any buffer with a member append(const DByte*,
     *        std::size_t), djinterp's byte buffer among them.
     *
     * @param[in,out] _out   the buffer.
     * @param[in]     _data  the bytes.
     * @param[in]     _size  how many.
     */
    template<typename Buffer>
    void
    append_bytes(
        Buffer&      _out,
        const DByte* _data,
        std::size_t  _size
    )
    {
        _out.append(_data,
                    _size);

        return;
    }

NS_END  // internal


//==============================================================================
// 6.  STREAM ALGORITHMS
//==============================================================================
// templates over any byte stream: a concrete backend is called directly, and
// the abstract connection through its virtuals. Each asserts that its stream
// is one. Scratch space is a stack buffer of D_NET_IO_CHUNK bytes, the size
// net.h's algorithms use; results go to a caller's buffer.

// 6.1    Defaults
//------------------------------------------------------------------------------
// 6.1.1
// default_io_chunk
//   constant: the most a bulk algorithm reads at once by default; cfg_net.h's
// D_NET_IO_CHUNK, which also bounds any larger request.
D_CONSTEXPR_VAR std::size_t default_io_chunk = D_NET_IO_CHUNK;

// 6.1.2
// default_max_frame
//   constant: the default ceiling on a frame's payload; cfg_net.h's
// D_NET_FRAME_MAX.
D_CONSTEXPR_VAR std::size_t default_max_frame = D_NET_FRAME_MAX;

// 6.2    Exact transfers
//------------------------------------------------------------------------------
/**
 * @brief Reads exactly `_size` bytes, looping over short reads.
 *
 * @param[in,out] _stream  the stream.
 * @param[out]    _buffer  receives the bytes.
 * @param[in]     _size    how many to read.
 * @return DIoError::none once all are read; DIoError::closed if the stream
 *         ends first; otherwise the stream's error, or
 *         DIoError::invalid_argument for a NULL `_buffer` with a nonzero
 *         `_size`.
 */
template<typename Stream>
D_NODISCARD
DIoError::value
read_exactly(
    Stream&     _stream,
    void*       _buffer,
    std::size_t _size
)
{
    internal::require_byte_stream<Stream>();

    // parameter validation
    if ( (!_buffer) &&
         (_size != 0) )
    {
        return DIoError::invalid_argument;
    }

    DByte* const out = static_cast<DByte*>(_buffer);
    std::size_t done = 0;

    // read until the request is met
    while (done < _size)
    {
        const DIoResult result = _stream.read(out + done,
                                              _size - done);

        done += result.count;

        // a failure ends the read
        if (!result.ok())
        {
            return result.error;
        }

        // so does the end of the stream, before the request was met
        if (result.count == 0)
        {
            return DIoError::closed;
        }
    }

    return DIoError::none;
}

/**
 * @brief Writes all of `_data`, looping over short writes.
 *
 * @param[in,out] _stream  the stream.
 * @param[in]     _data    the bytes.
 * @param[in]     _size    how many.
 * @return DIoError::none once all are written; DIoError::closed if the
 *         stream takes nothing without an error; otherwise the failures of
 *         read_exactly.
 */
template<typename Stream>
D_NODISCARD
DIoError::value
write_all(
    Stream&     _stream,
    const void* _data,
    std::size_t _size
)
{
    internal::require_byte_stream<Stream>();

    // parameter validation
    if ( (!_data) &&
         (_size != 0) )
    {
        return DIoError::invalid_argument;
    }

    const DByte* const in   = static_cast<const DByte*>(_data);
    std::size_t        done = 0;

    // write until everything is taken
    while (done < _size)
    {
        const DIoResult result = _stream.write(in + done,
                                               _size - done);

        done += result.count;

        // a failure ends the write
        if (!result.ok())
        {
            return result.error;
        }

        // so does a stream that takes nothing
        if (result.count == 0)
        {
            return DIoError::closed;
        }
    }

    return DIoError::none;
}

/**
 * @brief Writes a string's bytes, without a terminator, until all have gone.
 *
 * @param[in,out] _stream  the stream.
 * @param[in]     _text    the bytes.
 * @return DIoError::none, or the error that stopped it.
 */
template<typename Stream>
D_NODISCARD
DIoError::value
write_all(
    Stream&            _stream,
    const std::string& _text
)
{
    return write_all(_stream,
                     _text.data(),
                     _text.size());
}

// 6.3    Bulk transfers
//------------------------------------------------------------------------------
/**
 * @brief Reads once, appending what arrives to `_out`.
 *
 * @param[in,out] _stream  the stream.
 * @param[in,out] _out     the buffer appended to.
 * @param[in]     _max     the most to read, capped at D_NET_IO_CHUNK; 0
 *                         reads nothing.
 * @return the read's result; its bytes are appended even alongside an
 *         error.
 */
template<typename Stream,
         typename Buffer>
D_NODISCARD
DIoResult
read_available(
    Stream&     _stream,
    Buffer&     _out,
    std::size_t _max = default_io_chunk
)
{
    internal::require_byte_stream<Stream>();

    // a request for nothing is answered here
    if (_max == 0)
    {
        return DIoResult();
    }

    // the scratch space one read lands in
    DByte chunk[D_NET_IO_CHUNK] = {};

    const std::size_t want   = (_max < sizeof(chunk)) ? _max
                                                      : sizeof(chunk);
    const DIoResult   result = _stream.read(chunk,
                                            want);

    // keep whatever arrived
    if (result.count > 0)
    {
        internal::append_bytes(_out,
                               chunk,
                               result.count);
    }

    return result;
}

/**
 * @brief Reads to the end of the stream, appending everything to `_out`.
 *
 * @param[in,out] _stream  the stream.
 * @param[in,out] _out     the buffer appended to.
 * @param[in]     _chunk   the most each read asks for, capped at
 *                         D_NET_IO_CHUNK.
 * @return DIoError::none at a clean end of stream; the stream's error; or
 *         DIoError::invalid_argument for a `_chunk` of 0.
 */
template<typename Stream,
         typename Buffer>
D_NODISCARD
DIoError::value
read_all(
    Stream&     _stream,
    Buffer&     _out,
    std::size_t _chunk = default_io_chunk
)
{
    internal::require_byte_stream<Stream>();

    // parameter validation: a zero chunk would read nothing, forever
    if (_chunk == 0)
    {
        return DIoError::invalid_argument;
    }

    // read until the stream ends or fails
    for (;;)
    {
        const DIoResult result = read_available(_stream,
                                                _out,
                                                _chunk);

        // a failure, or the end of the stream, ends the read
        if ( (!result.ok()) ||
             (result.count == 0) )
        {
            return result.error;
        }
    }
}

/**
 * @brief Copies one stream into another until the source ends.
 *
 * @param[in,out] _source  the stream read from.
 * @param[in,out] _sink    the stream written to.
 * @param[in]     _chunk   the most each read asks for, capped at
 *                         D_NET_IO_CHUNK.
 * @return DIoError::none when the source ends cleanly; otherwise the first
 *         error from either stream, or DIoError::invalid_argument for a
 *         `_chunk` of 0.
 */
template<typename Source,
         typename Sink>
D_NODISCARD
DIoError::value
pump(
    Source&     _source,
    Sink&       _sink,
    std::size_t _chunk = default_io_chunk
)
{
    internal::require_byte_stream<Source>();
    internal::require_byte_stream<Sink>();

    // parameter validation: a zero chunk would copy nothing, forever
    if (_chunk == 0)
    {
        return DIoError::invalid_argument;
    }

    // the scratch space each chunk passes through
    DByte chunk[D_NET_IO_CHUNK] = {};

    const std::size_t want = (_chunk < sizeof(chunk)) ? _chunk
                                                      : sizeof(chunk);

    // copy until the source ends or either side fails
    for (;;)
    {
        const DIoResult       result = _source.read(chunk,
                                                    want);
        const DIoError::value sent   = write_all(_sink,
                                                 chunk,
                                                 result.count);

        // the sink's failure takes precedence: its bytes are the ones lost
        if (sent != DIoError::none)
        {
            return sent;
        }

        // a failure, or the end of the source, ends the copy
        if ( (!result.ok()) ||
             (result.count == 0) )
        {
            return result.error;
        }
    }
}

// 6.4    Framing
//------------------------------------------------------------------------------
/**
 * @brief Writes one frame: a 4-byte big-endian length, then the payload.
 *
 * The wire form is net.h's, through the same header codec. A frame no larger
 * than D_NET_IO_CHUNK goes out in a single write, so its header and payload
 * never straddle a Nagle delay.
 *
 * @param[in,out] _stream  the stream.
 * @param[in]     _data    the payload; may be NULL when `_size` is 0.
 * @param[in]     _size    its length.
 * @param[in]     _max     the ceiling.
 * @return DIoError::none; DIoError::message_too_large, with nothing
 *         written, above the ceiling or 2^32 - 1; or the failures of
 *         write_all.
 */
template<typename Stream>
D_NODISCARD
DIoError::value
write_frame(
    Stream&     _stream,
    const void* _data,
    std::size_t _size,
    std::size_t _max = default_max_frame
)
{
    internal::require_byte_stream<Stream>();

    // parameter validation
    if ( (!_data) &&
         (_size != 0) )
    {
        return DIoError::invalid_argument;
    }

    const DIoError::value checked = from_c(::d_net_frame_check(_size,
                                                               _max));

    // an oversized frame writes nothing
    if (checked != DIoError::none)
    {
        return checked;
    }

    // the header, and room for a small payload behind it
    DByte frame[D_NET_IO_CHUNK] = {};

    ::d_net_frame_header_encode(static_cast<re_std::uint32_t>(_size),
                                frame);

    // a frame that fits the buffer goes out in one write
    if (_size <= (sizeof(frame) - D_NET_FRAME_HEADER_SIZE))
    {
        // an empty payload has no data to copy
        if (_size != 0)
        {
            std::memcpy(frame + D_NET_FRAME_HEADER_SIZE,
                        _data,
                        _size);
        }

        return write_all(_stream,
                         frame,
                         D_NET_FRAME_HEADER_SIZE + _size);
    }

    const DIoError::value header = write_all(_stream,
                                             frame,
                                             D_NET_FRAME_HEADER_SIZE);

    // the payload follows only a header that went out whole
    if (header != DIoError::none)
    {
        return header;
    }

    return write_all(_stream,
                     _data,
                     _size);
}

/**
 * @brief Writes a string's bytes as one frame's payload.
 *
 * @param[in,out] _stream  the stream.
 * @param[in]     _text    the payload.
 * @param[in]     _max     the largest payload a frame may carry.
 * @return DIoError::none; message_too_large past `_max`; or the error that
 *         stopped it.
 */
template<typename Stream>
D_NODISCARD
DIoError::value
write_frame(
    Stream&            _stream,
    const std::string& _text,
    std::size_t        _max = default_max_frame
)
{
    return write_frame(_stream,
                       _text.data(),
                       _text.size(),
                       _max);
}

/**
 * @brief Reads one frame, replacing `_out` with its payload.
 *
 * A declared length above the ceiling is refused before its payload is read,
 * which leaves the stream mid-frame: close the connection after it.
 *
 * @param[in,out] _stream  the stream.
 * @param[out]    _out     receives the payload; empty after any failure.
 * @param[in]     _max     the ceiling.
 * @return DIoError::none; DIoError::message_too_large above the ceiling;
 *         DIoError::closed if the stream ends within the frame; otherwise
 *         the failures of read_exactly.
 */
template<typename Stream,
         typename Buffer>
D_NODISCARD
DIoError::value
read_frame(
    Stream&     _stream,
    Buffer&     _out,
    std::size_t _max = default_max_frame
)
{
    internal::require_byte_stream<Stream>();

    _out.clear();

    // the header, then the scratch space the payload passes through
    DByte header[D_NET_FRAME_HEADER_SIZE] = {};
    DByte chunk[D_NET_IO_CHUNK]           = {};

    const DIoError::value head = read_exactly(_stream,
                                              header,
                                              sizeof(header));

    // without a whole header there is no frame
    if (head != DIoError::none)
    {
        return head;
    }

    std::size_t remaining = ::d_net_frame_header_decode(header);

    // a length above the ceiling is refused before its payload is read
    if (remaining > _max)
    {
        return DIoError::message_too_large;
    }

    // collect the payload a chunk at a time
    while (remaining > 0)
    {
        const std::size_t want     = (remaining < sizeof(chunk)) ? remaining
                                                             : sizeof(chunk);
        const DIoError::value part = read_exactly(_stream,
                                                  chunk,
                                                  want);

        // a short or failed read leaves no partial payload behind
        if (part != DIoError::none)
        {
            _out.clear();

            return part;
        }

        internal::append_bytes(_out,
                               chunk,
                               want);
        remaining -= want;
    }

    return DIoError::none;
}

NS_END  // net
NS_END  // djinterp


#endif  // DJINTERP_NET_COMMON_HPP
