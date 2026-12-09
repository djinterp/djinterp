/*******************************************************************************
* djinterp [cpp][net]                                          reactor_tests.cpp
*
* Tests of net/reactor.hpp.
*   The reactor dispatches over a pipe; then an event_server echoes on a
* loopback port, its loop on a thread of dmutex.h's, while blocking clients of
* tcp.hpp's talk to it: a short exchange, a megabyte that must queue behind a
* full socket, and a goodbye the server answers before it closes. The suite
* runs from C++98. Link net_common.c, tcp.c and dmutex.c.
*
*
* path:      /tests/djinterp/modules/net/cpp/reactor_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.04
*                                                            revised: 2026.12.05
*******************************************************************************/
#include "./reactor_tests.hpp"  // corresponding header

#if D_ENV_NET_HAS_EPOLL

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
#include <vector>   // std::vector
// posix
#include <unistd.h>  // pipe, write, close
// djinterp
#include "../../../../../inc/djinterp/c/sync/dmutex.h"  // d_thread_create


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

NS_INTERNAL

    // remover
    //   struct: a reactor callback that counts its calls, records the mask,
    // and removes its own descriptor - a removal the reactor must defer.
    struct remover
    {
        remover(
            net::reactor*           _reactor,
            int*                    _calls,
            net::event_mask::value* _seen
        )
            : owner(_reactor),
              calls(_calls),
              seen(_seen)
        {}

        void operator()(
            int                    _fd,
            net::event_mask::value _ready
        ) const
        {
            *calls += 1;
            *seen   = _ready;
            (void)owner->remove(_fd);

            return;
        }

        net::reactor*           owner;
        int*                    calls;
        net::event_mask::value* seen;
    };

    // echo_counts
    //   struct: what the echo server's callbacks counted: connections, closes,
    // and the bytes received.
    struct echo_counts
    {
        echo_counts()
            : connects(0),
              closes(0),
              received(0u)
        {}

        int         connects;
        int         closes;
        std::size_t received;
    };

    // on_connect
    //   struct: the echo server's on_connect: counts the connection.
    struct on_connect
    {
        void operator()(
            net::event_connection& _connection
        ) const
        {
            (void)_connection;
            tallied->connects += 1;

            return;
        }

        echo_counts* tallied;
    };

    // on_data
    //   struct: the echo server's on_data: counts the bytes and sends them
    // straight back; "bye" is answered with "farewell", and the connection
    // closes.
    struct on_data
    {
        void operator()(
            net::event_connection& _connection,
            const net::byte*       _data,
            std::size_t            _size
        ) const
        {
            const std::string chunk(reinterpret_cast<const char*>(_data),
                                    _size);

            tallied->received += _size;

            // a goodbye is answered, then the connection closes gracefully
            if (chunk == "bye")
            {
                (void)_connection.send(std::string("farewell"));
                _connection.close();

                return;
            }

            (void)_connection.send(_data,
                                   _size);

            return;
        }

        echo_counts* tallied;
    };

    // on_close
    //   struct: the echo server's on_close: counts the close.
    struct on_close
    {
        void operator()(
            net::event_connection& _connection
        ) const
        {
            (void)_connection;
            tallied->closes += 1;

            return;
        }

        echo_counts* tallied;
    };

    // running
    //   struct: an event_server and its loop's thread.
    struct running
    {
        running()
            : server(),
              tallied(),
              outcome(net::io_error::unknown),
              thread(),
              started(false)
        {}

        net::event_server    server;
        echo_counts          tallied;
        net::io_error::value outcome;
        dj_thread_t           thread;
        bool                 started;
    };

    /*
    run_main
      The server loop's thread.
    */
    static
    dj_thread_result_t
    run_main(
        void* _running
    )
    {
        running* const                   work = static_cast<running*>(_running);
        net::event_server::callbacks     calls;
        const on_connect                 connected = { &work->tallied };
        const on_data                    data      = { &work->tallied };
        const on_close                   closed    = { &work->tallied };

        calls.on_connect = connected;
        calls.on_data    = data;
        calls.on_close   = closed;
        work->outcome    = work->server.run(calls);

        return D_THREAD_SUCCESS;
    }

    /*
    pause_ms
      Sleeps the calling thread.
    */
    static
    void
    pause_ms(
        long _milliseconds
    )
    {
        struct timespec span = {};

        span.tv_sec  = static_cast<time_t>(_milliseconds / 1000L);
        span.tv_nsec = (_milliseconds % 1000L) * 1000000L;
        (void)::d_thread_sleep(&span,
                               D_NULLPTR);

        return;
    }

NS_END  // internal

/*
tests_reactor_mask
  Tests the following:
  - event masks combine, intersect, and are tested by flag
*/
bool
tests_reactor_mask()
{
    net::event_mask::value mask   = net::event_mask::readable;
    bool                   result = true;

    mask |= net::event_mask::hangup;
    result = D_TESTS_NET_CHECK( (net::has_event(mask,
                                                net::event_mask::readable))  &&
                                (net::has_event(mask,
                                                net::event_mask::hangup))    &&
                                (!net::has_event(mask,
                                                 net::event_mask::writable)) &&
                                (net::any_event(mask))                       &&
                                (!net::any_event(net::event_mask::none))     &&
                                ((mask & net::event_mask::readable) ==
                                 net::event_mask::readable),
                                "masks combine and test") && result;

    return result;
}

/*
tests_reactor_dispatch
  Tests the following:
  - a readable pipe's callback runs once, sees it readable, and can remove
    its own descriptor during the dispatch; the removal then takes effect
  - with nothing ready, run_once returns at its timeout
  - a descriptor that is not registered cannot be modified or removed
*/
bool
tests_reactor_dispatch()
{
    net::reactor           loop;
    int                    ends[2] = { -1, -1 };
    int                    calls   = 0;
    net::event_mask::value seen    = net::event_mask::none;
    bool                   result  = true;

    const bool piped = (::pipe(ends) == 0);
    const bool added =
        ( (piped) &&
          (loop.add(ends[0],
                    net::event_mask::readable,
                    net::reactor::callback(internal::remover(&loop,
                                                             &calls,
                                                             &seen))) ==
           net::io_error::none) );
    const ssize_t written = (piped) ? ::write(ends[1],
                                              "x",
                                              1u)
                                    : -1;
    const bool    first   = (loop.run_once(1000) == net::io_error::none);
    const bool    quiet   = (loop.run_once(20) == net::io_error::none);

    result = D_TESTS_NET_CHECK( (loop.is_valid()) &&
                                (added)           &&
                                (written == 1)    &&
                                (first)           &&
                                (calls == 1)      &&
                                (net::has_event(seen,
                                                net::event_mask::readable)),
                                "a ready descriptor's callback runs") && result;
    result = D_TESTS_NET_CHECK( (quiet)      &&
                                (calls == 1) &&
                                (loop.handle_count() == 0u),
                                "removing itself took effect after dispatch") &&
             result;
    result = D_TESTS_NET_CHECK( (loop.modify(ends[0],
                                             net::event_mask::writable) ==
                                 net::io_error::invalid_argument) &&
                                (loop.remove(ends[0]) ==
                                 net::io_error::invalid_argument),
                                "unknown descriptors are refused") && result;

    // the pipe's ends, if made
    if (piped)
    {
        (void)::close(ends[0]);
        (void)::close(ends[1]);
    }

    return result;
}

/*
tests_reactor_echo
  Tests the following:
  - an event_server echoes a short message back
  - a megabyte, more than a socket holds, queues and still comes back whole
  - "bye" is answered with "farewell" before the server closes; the
    client then sees the end of the stream
  - connects and closes are counted, and stop() ends run() cleanly
  It runs past 75 lines because one running reactor and its connections
serve every check.
*/
bool
tests_reactor_echo()
{
    internal::running  live;
    net::tcp_connector connector;
    bool               result = true;

    const bool bound = (live.server.bind(net::endpoint("127.0.0.1",
                                                       0u)) ==
                        net::io_error::none);

    live.started = ( (bound) &&
                     (::d_thread_create(&live.thread,
                                        &internal::run_main,
                                        &live) == 0) );

    const net::endpoint where = live.server.local_endpoint();
    net::open_result    first;
    std::string         reply(4u,
                              '\0');

    const bool short_ok =
        ( (live.started)                                           &&
          (connector.connect(where,
                             first) == net::io_error::none)        &&
          (net::write_all(*first,
                          "ping",
                          4u) == net::io_error::none)              &&
          (net::read_exactly(*first,
                             &reply[0],
                             reply.size()) == net::io_error::none) &&
          (reply == "ping") );

    first.reset();

    net::open_result  bulk;
    const std::size_t size = 1024u * 1024u;
    std::string       sent(size,
                           'q');
    std::string       back(size,
                           '\0');

    // a varied payload, so a reordering would show
    for (std::size_t i = 0u; i < size; ++i)
    {
        sent[i] = static_cast<char>('a' + (i % 23u));
    }

    const bool bulk_ok =
        ( (live.started)                                          &&
          (connector.connect(where,
                             bulk) == net::io_error::none)        &&
          (net::write_all(*bulk,
                          sent.data(),
                          sent.size()) == net::io_error::none)    &&
          (net::read_exactly(*bulk,
                             &back[0],
                             back.size()) == net::io_error::none) &&
          (back == sent) );

    bulk.reset();

    net::open_result last;
    std::string      farewell(8u,
                              '\0');
    char             after = 0;

    const bool bye_ok =
        ( (live.started)                                              &&
          (connector.connect(where,
                             last) == net::io_error::none)            &&
          (net::write_all(*last,
                          "bye",
                          3u) == net::io_error::none)                 &&
          (net::read_exactly(*last,
                             &farewell[0],
                             farewell.size()) == net::io_error::none) &&
          (farewell == "farewell") );
    const net::io_result end =
        (bye_ok) ? last->read(&after,
                              1u)
                 : net::io_result(0u,
                                  net::io_error::unknown);

    last.reset();

    // the server's closes of the three are counted before it stops
    for (int i = 0; ( (i < 100) &&
                      (live.tallied.closes < 3) ); ++i)
    {
        internal::pause_ms(10);
    }

    live.server.stop();

    // only a started loop is joined
    if (live.started)
    {
        (void)::d_thread_join(live.thread,
                              D_NULLPTR);
    }

    result = D_TESTS_NET_CHECK(short_ok,
                               "a short message echoes") && result;
    result = D_TESTS_NET_CHECK(bulk_ok,
                               "a megabyte queues and comes back whole") &&
             result;
    result = D_TESTS_NET_CHECK( (bye_ok)                           &&
                                (end.error == net::io_error::none) &&
                                (end.count == 0u),
                                "a goodbye is answered before the close") &&
             result;
    result = D_TESTS_NET_CHECK( (live.tallied.connects == 3)          &&
                                (live.tallied.closes == 3)            &&
                                (live.outcome == net::io_error::none) &&
                                (live.server.connection_count() == 0u),
                                "three connects, three closes, a clean "
                                "stop") && result;

    return result;
}

/*
tests_reactor_spec
  The suite as DTest runs it: one block, a row for each test, in the order
they ran in.
*/
const struct dj_test_module_spec*
tests_reactor_spec()
{
    static const struct dj_test_case_spec ROWS[] =
    {
        D_TEST_CASE(tests_reactor_mask,
                    "event masks"),
        D_TEST_CASE(tests_reactor_dispatch,
                    "dispatch"),
        D_TEST_CASE(tests_reactor_echo,
                    "echo server")
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "reactor",
          "the reactor's masks, dispatch and an echo server",
          ROWS,
          sizeof(ROWS) / sizeof(ROWS[0]) }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "cpp_net_reactor",
        "net/reactor.hpp: the event reactor",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0])
    };

    return &MODULE;
}

NS_END  // testing
NS_END  // djinterp

#endif  // D_ENV_NET_HAS_EPOLL
