/*******************************************************************************
* djinterp [net]                                                   tcp_tests.cpp
*
* Tests of the TCP transport's C++ layer.
*   Every test opens its own sockets: an ephemeral loopback port, or a
* unix-domain path of its own. A thread of dmutex.h's plays the second party
* where one is needed, at every level. The suite runs from C++98: connect and
* accept fill a DOpenResult in place everywhere, and the moves and the
* by-value forms are checked from C++11. Link tcp.c, net_common.c and dmutex.c.
*
*
* requires:  C++98 <--> C++20
* path:      /tests/djinterp/modules/net/cpp/tcp/tcp_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.28
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./tcp_tests.hpp"  // corresponding header
// std
#include <cerrno>   // errno, EAGAIN, EBADF, ECONNREFUSED
#include <cstddef>  // std::size_t
#include <cstdio>   // std::sprintf
#include <cstring>  // std::memcmp
#include <ctime>    // std::timespec
#include <string>   // std::string
#include <vector>   // std::vector
#if (D_MOVE_ENABLED == 1)
    // std
    #include <type_traits>  // std::is_same, std::is_nothrow_move_constructible
    #include <utility>      // std::declval, std::move
#endif  // D_MOVE_ENABLED
// posix
#include <fcntl.h>     // fcntl, F_GETFD
#include <sys/stat.h>  // stat
#include <unistd.h>    // dup, getpid
// djinterp
#include "../../../../../../inc/djinterp/c/sync/dmutex.h"  // d_thread_create


// D_TESTS_NET_CHECK
//   macro: records one check in the test DTest is running, with what a
// failure means, at the place it was made; its value is the check's.
#define D_TESTS_NET_CHECK(_condition, _message)                                \
    d_test_suite_require(((_condition) ? true : false),                        \
                         (_message),                                           \
                         __FILE__,                                             \
                         __LINE__)

NS_DJINTERP
NS_TESTING

namespace net = ::djinterp::net;

// the shapes the consumers rely on, checked where they are resolved; the
// by-value forms and the moves are C++11's
#if (D_MOVE_ENABLED == 1)
D_STATIC_ASSERT((std::is_same<decltype(std::declval<net::DTcpConnector&>()
                                           .connect(std::declval<
                                                    const net::DEndpoint&>())),
                              net::DOpenResult>::value),
                "DTcpConnector::connect must return DOpenResult, as "
                "client.hpp's connector concept requires");
D_STATIC_ASSERT((std::is_same<decltype(std::declval<net::DTcpAcceptor&>()
                                           .accept()),
                              net::DOpenResult>::value),
                "DTcpAcceptor::accept must return DOpenResult");
D_STATIC_ASSERT((std::is_same<net::DSocketConnection::native_handle_type,
                              int>::value),
                "under BSD sockets the handle is an int, as reactor.hpp "
                "stores it");
D_STATIC_ASSERT((std::is_nothrow_move_constructible<
                     net::DSocketConnection>::value),
                "DSocketConnection must move without throwing");
D_STATIC_ASSERT((std::is_nothrow_move_constructible<net::DTcpAcceptor>::value),
                "DTcpAcceptor must move without throwing");
D_STATIC_ASSERT((!std::is_copy_constructible<net::DSocketConnection>::value),
                "DSocketConnection owns its socket and must not copy");
#endif  // D_MOVE_ENABLED

NS_INTERNAL

    // DPair
    //   struct: an acceptor on a loopback port, and a connection each way.
    struct DPair
    {
        net::DTcpAcceptor acceptor;
        net::DOpenResult  client;
        net::DOpenResult  server;
    };

    /*
    bytes_of
      A vector's first byte, or null when it has none; C++98's std::vector has
    no data().
    */
    inline
    unsigned char*
    bytes_of(
        std::vector<unsigned char>& _bytes
    )
    {
        return (_bytes.empty()) ? D_NULLPTR
                                : &_bytes[0];
    }

    /*
    bytes_of
      A const vector's first byte, or null when it has none.
    */
    inline
    const unsigned char*
    bytes_of(
        const std::vector<unsigned char>& _bytes
    )
    {
        return (_bytes.empty()) ? D_NULLPTR
                                : &_bytes[0];
    }

    /**
     * @brief Sleeps the calling thread, through dmutex.h.
     *
     * @param[in] _milliseconds  how long, in milliseconds.
     */
    static
    void
    pause_ms(
        long _milliseconds
    )
    {
        struct timespec span = {};

        span.tv_sec  = _milliseconds / 1000;
        span.tv_nsec = (_milliseconds % 1000) * 1000000L;
        (void)::d_thread_sleep(&span,
                               D_NULLPTR);

        return;
    }

    /**
     * @brief What connecting to `_where` reports, in place.
     *
     * @param[in,out] _connector  the connector.
     * @param[in]     _where      where to connect.
     * @return the error the connect reports.
     */
    static
    net::DIoError::value
    connect_error(
        net::DTcpConnector&   _connector,
        const net::DEndpoint& _where
    )
    {
        net::DOpenResult attempt;

        return _connector.connect(_where,
                                  attempt);
    }

    /**
     * @brief 127.0.0.1 on an ephemeral port.
     *
     * @return the endpoint.
     */
    static
    net::DEndpoint
    loopback()
    {
        return net::DEndpoint("127.0.0.1",
                              0u);
    }

    /**
     * @brief Binds, connects, and accepts on one thread; the connect completes
     *        into the backlog before accept is called.
     *
     * @param[out] _pair  receives the acceptor and both ends.
     * @return true when all three opened.
     */
    static
    bool
    open_pair(
        DPair& _pair
    )
    {
        net::DTcpConnector connector;

        // the acceptor first, then one connection each way
        if (_pair.acceptor.bind(loopback()) != net::DIoError::none)
        {
            return false;
        }

        (void)connector.connect(_pair.acceptor.local_endpoint(),
                                _pair.client);
        (void)_pair.acceptor.accept(_pair.server);

        return ( (_pair.client.ok()) &&
                 (_pair.server.ok()) );
    }

    /**
     * @brief Writes a text on one connection and reads it whole on the other,
     *        through net.hpp's templates.
     *
     * @param[in,out] _from  the connection written to.
     * @param[in,out] _to    the connection read from.
     * @param[in]     _text  the text.
     * @return true when the text arrived whole.
     */
    static
    bool
    exchange(
        net::DConnection&  _from,
        net::DConnection&  _to,
        const std::string& _text
    )
    {
        std::string arrived(_text.size(),
                            '\0');

        return ( (net::write_all(_from,
                                 _text) == net::DIoError::none)  &&
                 (net::read_exactly(_to,
                                    &arrived[0],
                                    arrived.size()) ==
                  net::DIoError::none)                           &&
                 (arrived == _text) );
    }

    /**
     * @brief Whether fcntl calls a descriptor bad.
     *
     * @param[in] _fd  the descriptor.
     * @return true when it is closed.
     */
    static
    bool
    descriptor_closed(
        int _fd
    )
    {
        return ( (::fcntl(_fd,
                          F_GETFD) < 0) &&
                 (errno == EBADF) );
    }

    // FRAME_SIZES
    //   constant: the frames the stream test sends, the empty one included.
    static const std::size_t FRAME_SIZES[] = { 0u, 5u, 70000u };

    /**
     * @brief The stream test's writer: every byte, then one frame per
     *        FRAME_SIZES entry, each a prefix of the same bytes, then a
     *        shutdown.
     *
     * @param[in,out] _out    the connection.
     * @param[in]     _bytes  the bytes.
     */
    static
    void
    write_streams(
        net::DConnection&                 _out,
        const std::vector<unsigned char>& _bytes
    )
    {
        (void)net::write_all(_out,
                             bytes_of(_bytes),
                             _bytes.size());

        // each frame a prefix of the same bytes
        for (std::size_t i = 0u;
             i < sizeof(FRAME_SIZES) / sizeof(FRAME_SIZES[0]);
             ++i)
        {
            (void)net::write_frame(_out,
                                   bytes_of(_bytes),
                                   FRAME_SIZES[i]);
        }

        (void)_out.shutdown(net::DShutdownMode::write);

        return;
    }

    // DWriter
    //   struct: write_streams' arguments, carried to its thread.
    struct DWriter
    {
        net::DConnection*                 out;
        const std::vector<unsigned char>* bytes;
    };

    /**
     * @brief The writer thread's body.
     *
     * @param[in,out] _writer  the writer, a DWriter.
     * @return D_THREAD_SUCCESS.
     */
    static
    dj_thread_result_t
    writer_main(
        void* _writer
    )
    {
        const DWriter* const work = static_cast<const DWriter*>(_writer);

        write_streams(*work->out,
                      *work->bytes);

        return D_THREAD_SUCCESS;
    }

    // DWaiter
    //   struct: an acceptor to wait on, and what its accept reported.
    struct DWaiter
    {
        net::DTcpAcceptor*   acceptor;
        net::DIoError::value outcome;
    };

    /**
     * @brief The waiting thread's body: one accept, its error kept.
     *
     * @param[in,out] _waiter  the waiter, a DWaiter.
     * @return D_THREAD_SUCCESS.
     */
    static
    dj_thread_result_t
    waiter_main(
        void* _waiter
    )
    {
        DWaiter* const   work = static_cast<DWaiter*>(_waiter);
        net::DOpenResult accepted;

        work->outcome = work->acceptor->accept(accepted);

        return D_THREAD_SUCCESS;
    }

    /**
     * @brief Reads one frame per FRAME_SIZES entry, each checked against the
     *        prefix sent, then expects the stream to have ended.
     *
     * @param[in,out] _in    the connection.
     * @param[in]     _sent  the bytes sent.
     * @return true when every frame matched and the stream ended.
     */
    static
    bool
    read_frames(
        net::DConnection&                 _in,
        const std::vector<unsigned char>& _sent
    )
    {
        std::vector<unsigned char> frame;
        bool                       framed = true;

        // each frame as the writer sent it; an empty one has no bytes
        for (std::size_t i = 0u;
             i < sizeof(FRAME_SIZES) / sizeof(FRAME_SIZES[0]);
             ++i)
        {
            const std::size_t size = FRAME_SIZES[i];

            framed = ( (framed)                                         &&
                       (net::read_frame(_in,
                                        frame) == net::DIoError::none)  &&
                       (frame.size() == size)                           &&
                       ( (size == 0u) ||
                         (std::memcmp(bytes_of(frame),
                                      bytes_of(_sent),
                                      size) == 0) ) );
        }

        return ( (framed) &&
                 (net::read_frame(_in,
                                  frame) == net::DIoError::closed) );
    }

NS_END  // internal

/*
tests_tcp_options
  Tests the following:
  - DSocketOptions has the replaced tcp.hpp's defaults
  - each field reaches the C options unchanged
*/
bool
tests_tcp_options()
{
    const net::DSocketOptions defaults;
    net::DSocketOptions       tuned;
    bool                      result = true;

    tuned.no_delay           = true;
    tuned.reuse_address      = false;
    tuned.reuse_port         = true;
    tuned.connect_timeout_ms = 250;
    tuned.io_timeout_ms      = 500;
    tuned.listen_backlog     = 7;

    const ::dj_tcp_options converted = net::internal::to_c_options(tuned);

    result = D_TESTS_NET_CHECK( (!defaults.no_delay)                &&
                                (defaults.reuse_address)            &&
                                (!defaults.reuse_port)              &&
                                (defaults.connect_timeout_ms == 0)  &&
                                (defaults.io_timeout_ms == 0)       &&
                                (defaults.listen_backlog == 128),
                                "DSocketOptions keeps tcp.hpp's defaults")  &&
             result;
    result = D_TESTS_NET_CHECK( (converted.no_delay)                   &&
                                (!converted.reuse_address)             &&
                                (converted.reuse_port)                 &&
                                (converted.connect_timeout_ms == 250)  &&
                                (converted.io_timeout_ms == 500)       &&
                                (converted.listen_backlog == 7),
                                "every option reaches tcp.h") && result;
    result = D_TESTS_NET_CHECK( (net::internal::from_errno(0) ==
                                 net::DIoError::none)                &&
                                (net::internal::from_errno(ECONNREFUSED) ==
                                 net::DIoError::connection_refused)  &&
                                (net::internal::from_errno(EAGAIN) ==
                                 net::DIoError::would_block),
                                "the kept from_errno maps as tcp.h does")   &&
             result;

    return result;
}

/*
tests_tcp_loopback
  Tests the following:
  - an acceptor bound to port 0 reports its ephemeral port
  - a connector reaches it and the acceptor accepts; both are open
  - the endpoints agree across the connection
  - bytes cross in both directions
*/
bool
tests_tcp_loopback()
{
    internal::DPair pair;
    bool            result = true;

    const bool           opened = internal::open_pair(pair);
    const net::DEndpoint bound  = pair.acceptor.local_endpoint();

    result = D_TESTS_NET_CHECK( (opened)                     &&
                                (bound.host == "127.0.0.1")  &&
                                (bound.port != 0u)           &&
                                (pair.client.get()->remote_endpoint() ==
                                 bound)                      &&
                                (pair.client.get()->local_endpoint() ==
                                 pair.server.get()->remote_endpoint()),
                                "the endpoints agree across the connection") &&
             result;
    result = D_TESTS_NET_CHECK( (opened)                      &&
                                (internal::exchange(*pair.client.get(),
                                                    *pair.server.get(),
                                                    "ping"))  &&
                                (internal::exchange(*pair.server.get(),
                                                    *pair.client.get(),
                                                    "pong")),
                                "bytes cross in both directions") && result;

    return result;
}

/*
tests_tcp_streams
  Tests the following:
  - write_all and read_exactly move 1 MiB, the writer on its own thread
  - write_frame and read_frame carry frames of 0, 5, and 70000 bytes
  - after the writer's shutdown, the next frame reads as closed
*/
bool
tests_tcp_streams()
{
    std::vector<unsigned char> sent(1024u * 1024u);
    std::vector<unsigned char> arrived(sent.size());
    internal::DPair pair;
    bool            result = true;

    // bytes that differ at every short period
    for (std::size_t i = 0u; i < sent.size(); ++i)
    {
        sent[i] = static_cast<unsigned char>((i * 31u + 7u) & 0xFFu);
    }

    // without a connection there is nothing to stream
    if (!internal::open_pair(pair))
    {
        return D_TESTS_NET_CHECK(false,
                                 "a loopback pair opens for streaming");
    }

    internal::DWriter work   = { pair.client.get(),
                                &sent };
    dj_thread_t thread = dj_thread_t();
    const bool  began  = (::d_thread_create(&thread,
                                            &internal::writer_main,
                                            &work) == 0);
    const bool  bulk   = ( (began)                &&
                           (net::read_exactly(*pair.server.get(),
                                              internal::bytes_of(arrived),
                                              arrived.size()) ==
                            net::DIoError::none)  &&
                           (arrived == sent) );
    const bool  framed = ( (began) &&
                           (internal::read_frames(*pair.server.get(),
                                                  sent)) );

    // the writer is waited for, if it ran
    if (began)
    {
        (void)::d_thread_join(thread,
                              D_NULLPTR);
    }

    result = D_TESTS_NET_CHECK(bulk,
                               "1 MiB arrives intact") && result;
    result = D_TESTS_NET_CHECK(framed,
                               "frames arrive whole; then the stream ends") &&
             result;

    return result;
}

#if (D_MOVE_ENABLED == 1)
/*
tests_tcp_moves
  Tests the following:
  - a moved connection keeps the socket; the source is closed, handle -1
  - move assignment closes the target's own socket first
  - moving an acceptor moves its listener, which goes on accepting
*/
bool
tests_tcp_moves()
{
    internal::DPair pair;
    bool            result = true;

    const bool              opened = internal::open_pair(pair);
    net::DSocketConnection& client =
        *static_cast<net::DSocketConnection*>(pair.client.get());
    const int               native = client.native_handle();

    net::DSocketConnection moved(std::move(client));
    net::DSocketConnection target(::dup(native));
    const int              spare = target.native_handle();

    result = D_TESTS_NET_CHECK( (opened)                           &&
                                (client.native_handle() == -1)     &&
                                (!client.is_open())                &&
                                (moved.native_handle() == native)  &&
                                (internal::exchange(moved,
                                                    *pair.server.get(),
                                                    "moved")),
                                "a moved connection keeps its socket")    &&
             result;
    target = std::move(moved);
    result = D_TESTS_NET_CHECK( (internal::descriptor_closed(spare))  &&
                                (target.native_handle() == native)    &&
                                (!moved.is_open()),
                                "move assignment closes the old socket")  &&
             result;

    const int         listening = pair.acceptor.native_handle();
    net::DTcpAcceptor second(std::move(pair.acceptor));
    net::DTcpConnector connector;

    const net::DOpenResult again = connector.connect(second.local_endpoint());

    result = D_TESTS_NET_CHECK( (!pair.acceptor.is_open())             &&
                                (second.native_handle() == listening)  &&
                                (again.ok())                           &&
                                (second.accept().ok()),
                                "a moved acceptor goes on accepting") && result;

    return result;
}
#endif  // D_MOVE_ENABLED

/*
tests_tcp_results
  Tests the following:
  - fail closes the connection a DOpenResult held, and records the error
  - reset adopts a new connection, closing the one it replaces
  - release hands the connection over, which the result then cannot close
  - swap exchanges connections and errors
*/
bool
tests_tcp_results()
{
    internal::DPair pair;
    bool            result = true;

    const bool opened = internal::open_pair(pair);
    const int  client = (opened)
                            ? static_cast<net::DSocketConnection*>(
                                  pair.client.get())->native_handle()
                            : -1;
    const int  server = (opened)
                            ? static_cast<net::DSocketConnection*>(
                                  pair.server.get())->native_handle()
                            : -1;

    pair.client.fail(net::DIoError::timed_out);
    result = D_TESTS_NET_CHECK( (opened)                               &&
                                (internal::descriptor_closed(client))  &&
                                (pair.client.get() == D_NULLPTR)       &&
                                (!pair.client.ok())                    &&
                                (pair.client.error == net::DIoError::timed_out),
                                "fail closes what was held and keeps the "
                                "error")                                  &&
             result;

    net::DSocketConnection* const spare =
        new net::DSocketConnection(::dup(server));
    const int                     copy  = spare->native_handle();

    pair.server.reset(spare);
    result = D_TESTS_NET_CHECK( (opened)                               &&
                                (internal::descriptor_closed(server))  &&
                                (pair.server.get() == spare)           &&
                                (pair.server.ok()),
                                "reset adopts, closing the connection "
                                "replaced")                               &&
             result;

    net::DConnection* const held = pair.server.release();

    result = D_TESTS_NET_CHECK( (held == spare)                   &&
                                (pair.server.get() == D_NULLPTR)  &&
                                (!internal::descriptor_closed(copy)),
                                "release hands the connection over") && result;
    pair.server.reset(held);
    pair.server.swap(pair.client);
    result = D_TESTS_NET_CHECK( (pair.client.get() == spare)      &&
                                (pair.client.ok())                &&
                                (pair.server.get() == D_NULLPTR)  &&
                                (pair.server.error == net::DIoError::timed_out),
                                "swap exchanges connections and errors")  &&
             result;

    return result;
}

/*
tests_tcp_adopt
  Tests the following:
  - DSocketConnection adopts a connected descriptor and records its
    endpoints, as reactor.hpp constructs it
  - an invalid descriptor leaves it closed, and reads report closed
  - the protocol given is recorded on the endpoints, udp included
*/
bool
tests_tcp_adopt()
{
    internal::DPair pair;
    bool            result = true;

    const bool              opened = internal::open_pair(pair);
    net::DSocketConnection& server =
        *static_cast<net::DSocketConnection*>(pair.server.get());
    const int               raw    = static_cast<int>(
                                         ::d_tcp_connection_release(
                                             &server.c_view()));

    net::DSocketConnection       adopted(raw,
                                         net::DProtocol::tcp);
    const net::DSocketConnection tagged(::dup(raw),
                                        net::DProtocol::udp);
    net::DSocketConnection       none(-1);
    char                         byte = '\0';

    result = D_TESTS_NET_CHECK( (opened)                               &&
                                (adopted.is_open())                    &&
                                (adopted.remote_endpoint() ==
                                 pair.client.get()->local_endpoint())  &&
                                (internal::exchange(*pair.client.get(),
                                                    adopted,
                                                    "adopted")),
                                "an adopted descriptor works") && result;
    result = D_TESTS_NET_CHECK( (!none.is_open())        &&
                                (none.read(&byte,
                                           1u).error ==
                                 net::DIoError::closed)  &&
                                (tagged.remote_endpoint().proto ==
                                 net::DProtocol::udp),
                                "invalid handles close; udp is recorded") &&
             result;

    return result;
}

/*
tests_tcp_accept_wake
  Tests the following:
  - an accept blocked on one thread returns DIoError::closed when another
    closes the acceptor
  - accepting afterwards reports closed at once
*/
bool
tests_tcp_accept_wake()
{
    net::DTcpAcceptor acceptor;
    internal::DWaiter  work   = { &acceptor,
                                 net::DIoError::unknown };
    net::DOpenResult  late;
    dj_thread_t       thread  = dj_thread_t();
    bool              result  = true;

    const bool bound = (acceptor.bind(internal::loopback()) ==
                        net::DIoError::none);
    const bool began = (::d_thread_create(&thread,
                                          &internal::waiter_main,
                                          &work) == 0);

    internal::pause_ms(100);
    acceptor.close();

    // the waiter is waited for, if it ran
    if (began)
    {
        (void)::d_thread_join(thread,
                              D_NULLPTR);
    }

    result = D_TESTS_NET_CHECK( (bound)  &&
                                (began)  &&
                                (work.outcome == net::DIoError::closed),
                                "close wakes the blocked accept") && result;
    result = D_TESTS_NET_CHECK(acceptor.accept(late) == net::DIoError::closed,
                               "a closed acceptor refuses at once") && result;

    return result;
}

/*
tests_tcp_unix
  Tests the following:
  - an acceptor binds a unix-domain path, creating it
  - a connector reaches it by path; bytes cross both ways
  - the client records the path as its peer
  - closing the acceptor removes the path
*/
bool
tests_tcp_unix()
{
    char                pid[32] = {};
    const int           written = std::sprintf(pid,
                                               "%ld",
                                               static_cast<long>(::getpid()));
    const std::string   path    =
        "/tmp/djinterp_tcp_cpp_"                         +
        std::string(pid,
                    static_cast<std::size_t>(written)) +
        ".sock";
    const net::DEndpoint where  = net::DEndpoint::local(path);
    struct stat          status = {};
    net::DTcpAcceptor    acceptor;
    net::DTcpConnector   connector;
    bool                 result = true;

    const bool       bound = ( (acceptor.bind(where) == net::DIoError::none) &&
                               (::stat(path.c_str(),
                                       &status) == 0) );
    net::DOpenResult client;
    net::DOpenResult server;

    (void)connector.connect(where,
                            client);
    (void)acceptor.accept(server);

    result = D_TESTS_NET_CHECK( (bound)                                     &&
                                (client.ok())                               &&
                                (server.ok())                               &&
                                (client.get()->remote_endpoint() == where)  &&
                                (internal::exchange(*client.get(),
                                                    *server.get(),
                                                    "by path"))             &&
                                (internal::exchange(*server.get(),
                                                    *client.get(),
                                                    "and back")),
                                "a unix-domain connection carries bytes")  &&
             result;
    acceptor.close();
    result = D_TESTS_NET_CHECK(::stat(path.c_str(),
                                      &status) != 0,
                               "closing the acceptor removes the path")    &&
             result;

    return result;
}

/*
tests_tcp_errors
  Tests the following:
  - a port nothing listens on refuses, blocking or with a timeout
  - an endpoint C cannot hold, and a UDP one, are refused
  - binding a held port reports address_in_use
*/
bool
tests_tcp_errors()
{
    net::DTcpAcceptor  held;
    net::DTcpAcceptor  second;
    net::DTcpConnector connector;
    bool               result = true;

    const bool          bound  = (held.bind(internal::loopback()) ==
                                  net::DIoError::none);
    const net::DEndpoint where = held.local_endpoint();
    const bool          taken  = (second.bind(where) ==
                                  net::DIoError::address_in_use);

    held.close();

    const bool refused = (internal::connect_error(connector,
                                                  where) ==
                          net::DIoError::connection_refused);

    connector.options().connect_timeout_ms = 1500;

    const bool bounded = (internal::connect_error(connector,
                                                  where) ==
                          net::DIoError::connection_refused);
    const net::DEndpoint huge(std::string(300u,
                                          'h'),
                              80u);
    const net::DEndpoint datagram("127.0.0.1",
                                  9u,
                                  net::DProtocol::udp);

    result = D_TESTS_NET_CHECK( (bound)    &&
                                (taken)    &&
                                (refused)  &&
                                (bounded),
                                "refusals and a held port are reported")     &&
             result;
    result = D_TESTS_NET_CHECK( (internal::connect_error(connector,
                                                         huge) ==
                                 net::DIoError::address_invalid)  &&
                                (second.bind(huge) ==
                                 net::DIoError::address_invalid)  &&
                                (internal::connect_error(connector,
                                                         datagram) ==
                                 net::DIoError::invalid_argument),
                                "unholdable and UDP endpoints are refused")  &&
             result;
#if (D_MOVE_ENABLED == 1)
    result = D_TESTS_NET_CHECK( (connector.connect(huge).error ==
                                 net::DIoError::address_invalid) &&
                                (connector.connect(datagram).error ==
                                 net::DIoError::invalid_argument),
                                "the by-value connect reports the same")     &&
             result;
#endif  // D_MOVE_ENABLED

    return result;
}

/*
tests_tcp_timeouts
  Tests the following:
  - io_timeout_ms reaches both the connections a connector opens and those
    an acceptor accepts, and a read with nothing to read then expires
*/
bool
tests_tcp_timeouts()
{
    net::DSocketOptions options;

    options.io_timeout_ms = 100;

    net::DTcpAcceptor  acceptor(options);
    net::DTcpConnector connector(options);
    net::DOpenResult   client;
    net::DOpenResult   server;
    unsigned char      byte = 0u;

    const bool bound = (acceptor.bind(internal::loopback()) ==
                        net::DIoError::none);

    (void)connector.connect(acceptor.local_endpoint(),
                            client);
    (void)acceptor.accept(server);

    const bool opened = ( (bound)        &&
                          (client.ok())  &&
                          (server.ok()) );

    return D_TESTS_NET_CHECK( (opened)                    &&
                              (client.get()->read(&byte,
                                                  1u).error ==
                               net::DIoError::timed_out)  &&
                              (server.get()->read(&byte,
                                                  1u).error ==
                               net::DIoError::timed_out),
                              "reads under io_timeout_ms expire");
}

/*
tests_tcp_spec
  The suite as DTest runs it: one block, a row for each test, in the order
they ran in.
*/
const struct dj_test_module_spec*
tests_tcp_spec()
{
    static const struct dj_test_case_spec ROWS[] =
    {
        D_TEST_CASE(tests_tcp_options,
                    "options"),
        D_TEST_CASE(tests_tcp_loopback,
                    "loopback"),
        D_TEST_CASE(tests_tcp_streams,
                    "streams"),
#if (D_MOVE_ENABLED == 1)
        D_TEST_CASE(tests_tcp_moves,
                    "moves"),
#endif  // D_MOVE_ENABLED
        D_TEST_CASE(tests_tcp_results,
                    "results"),
        D_TEST_CASE(tests_tcp_adopt,
                    "adoption"),
        D_TEST_CASE(tests_tcp_accept_wake,
                    "accept wake"),
        D_TEST_CASE(tests_tcp_unix,
                    "unix-domain"),
        D_TEST_CASE(tests_tcp_errors,
                    "errors"),
        D_TEST_CASE(tests_tcp_timeouts,
                    "timeouts")
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "tcp",
          "the TCP layer: options, loopback, streams, errors, timeouts",
          ROWS,
          sizeof(ROWS) / sizeof(ROWS[0]) }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "cpp_net_tcp",
        "net/tcp/tcp.hpp: the TCP layer",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0])
    };

    return &MODULE;
}

NS_END  // testing
NS_END  // djinterp
