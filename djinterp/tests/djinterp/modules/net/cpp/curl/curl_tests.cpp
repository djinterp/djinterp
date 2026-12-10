/*******************************************************************************
* djinterp [cpp][net]                                             curl_tests.cpp
*
* Tests of the libcurl binding's C++ face, net/curl/curl.hpp.
*   A small HTTP server of net's TCP layer answers on a loopback port, on a
* thread of dmutex.h's: /hello with a short body and a field of its own, /big
* with 100000 bytes, anything else 404, each connection closed after its
* answer. The suite runs from C++98; a throwing sink's exception arrives as
* itself from C++11 and as its nearest standard kind below. Link curl.c,
* net_common.c, tcp.c and dmutex.c, and -lcurl.
*
*
* path:      /tests/djinterp/modules/net/cpp/curl/curl_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.04
*                                                            revised: 2026.12.05
*******************************************************************************/
#include "./curl_tests.hpp"  // corresponding header
// std
#include <cstddef>    // std::size_t
#include <cstdio>     // std::sprintf
#include <stdexcept>  // std::runtime_error
#include <string>     // std::string
// djinterp
#include "../../../../../../inc/djinterp/c/sync/dmutex.h"  // d_thread_create
#include "../../../../../../inc/djinterp/modules/net/cpp/tcp/tcp.hpp"  // tcp_acceptor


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

namespace net  = ::djinterp::net;
namespace curl = ::djinterp::net::curl;

NS_INTERNAL

    // BIG
    //   constant: the size of /big's body.
    static const std::size_t BIG = 100000u;

    /*
    answer
      The response for a request's first line.
    */
    static
    std::string
    answer(
        const std::string& _request
    )
    {
        std::string status = "404 Not Found";
        std::string body   = "missing";
        std::string extra;

        // the two paths the server knows
        if (_request.compare(0u,
                             11u,
                             "GET /hello ") == 0)
        {
            status = "200 OK";
            body   = "hello world";
            extra  = "X-Test: yes\r\n";
        }
        else if (_request.compare(0u,
                                  9u,
                                  "GET /big ") == 0)
        {
            status = "200 OK";
            body.assign(BIG,
                        'b');
        }

        char      length[32] = {};
        const int digits     = std::sprintf(length,
                                            "%lu",
                                            static_cast<unsigned long>(
                                                body.size()));

        return "HTTP/1.1 " + status + "\r\n"                          +
               "Content-Type: text/plain\r\n" + extra                 +
               "Content-Length: "                                     +
               std::string(length,
                           static_cast<std::size_t>(digits)) + "\r\n" +
               "Connection: close\r\n\r\n" + body;
    }

    // http_server
    //   struct: an acceptor on loopback, served on a thread for a number of
    // connections.
    struct http_server
    {
        http_server()
            : acceptor(),
              serving(0u),
              thread(),
              started(false)
        {}

        net::tcp_acceptor acceptor;
        std::size_t       serving;
        dj_thread_t        thread;
        bool              started;
    };

    /*
    serve_main
      The server thread: per connection, reads the request's head and writes the
    answer.
    */
    static
    dj_thread_result_t
    serve_main(
        void* _server
    )
    {
        http_server* const server = static_cast<http_server*>(_server);

        // one connection at a time, as many as asked for
        for (std::size_t i = 0u; i < server->serving; ++i)
        {
            net::open_result accepted;

            // a closed acceptor ends the serving
            if (server->acceptor.accept(accepted) != net::io_error::none)
            {
                break;
            }

            std::string head;
            char        chunk[512] = {};

            // the request's head, up to its blank line
            while (head.find("\r\n\r\n") == std::string::npos)
            {
                const net::io_result got = accepted->read(chunk,
                                                          sizeof(chunk));

                // the client went away
                if ( (got.error != net::io_error::none) ||
                     (got.count == 0u) )
                {
                    break;
                }

                head.append(chunk,
                            got.count);
            }

            (void)net::write_all(*accepted,
                                 answer(head));
            (void)accepted->shutdown(net::shutdown_mode::write);
        }

        return D_THREAD_SUCCESS;
    }

    /*
    start
      Binds the server to loopback and serves `_count` connections on a thread
    of its own; says whether it started.
    */
    static
    bool
    start(
        http_server& _server,
        std::size_t  _count
    )
    {
        _server.serving = _count;
        _server.started =
            ( (_server.acceptor.bind(net::endpoint("127.0.0.1",
                                                   0u)) ==
               net::io_error::none) &&
              (::d_thread_create(&_server.thread,
                                 &serve_main,
                                 &_server) == 0) );

        return _server.started;
    }

    /*
    finish
      Closes the acceptor, which ends a loop still waiting, and joins the thread
    when start ran one.
    */
    static
    void
    finish(
        http_server& _server
    )
    {
        _server.acceptor.close();

        // only a started thread is joined
        if (_server.started)
        {
            (void)::d_thread_join(_server.thread,
                                  D_NULLPTR);
        }

        return;
    }

    /*
    url
      A path on the server.
    */
    static
    std::string
    url(
        const http_server& _server,
        const char*        _path
    )
    {
        char      port[16] = {};
        const int digits   = std::sprintf(port,
                                          "%u",
                                          static_cast<unsigned int>(
                                              _server.acceptor
                                                  .local_endpoint().port));

        return "http://127.0.0.1:" +
               std::string(port,
                           static_cast<std::size_t>(digits)) + _path;
    }

    /*
    quiet
      Options that take no proxy, so the loopback is reached directly whatever
    the environment says.
    */
    static
    curl::options
    quiet()
    {
        curl::options options;

        options.bypass_proxy = true;
        options.timeout_ms   = 10000;

        return options;
    }

    // counter
    //   struct: a sink that counts the bytes into a total of the caller's.
    struct counter
    {
        explicit
        counter(
            std::size_t* _total
        )
            : total(_total)
        {}

        bool operator()(
            const char* _data,
            std::size_t _size
        ) const
        {
            (void)_data;
            *total += _size;

            return true;
        }

        std::size_t* total;
    };

    // refuser
    //   struct: a sink that ends the transfer.
    struct refuser
    {
        bool operator()(
            const char* _data,
            std::size_t _size
        ) const
        {
            (void)_data;
            (void)_size;

            return false;
        }
    };

    // thrower
    //   struct: a sink that throws a std::runtime_error.
    struct thrower
    {
        bool operator()(
            const char* _data,
            std::size_t _size
        ) const
        {
            (void)_data;
            (void)_size;

            throw std::runtime_error("boom");
        }
    };

    // odd_thrower
    //   struct: a sink that throws an int.
    struct odd_thrower
    {
        bool operator()(
            const char* _data,
            std::size_t _size
        ) const
        {
            (void)_data;
            (void)_size;

            throw 7;
        }
    };

NS_END  // internal

/*
tests_curl_library
  Tests the following:
  - libcurl is available, reports a version, and speaks HTTP
  - the global state initializes, through ensure_global and scoped_global
*/
bool
tests_curl_library()
{
    const curl::scoped_global global;
    bool                      result = true;

    result = D_TESTS_NET_CHECK( (curl::available())            &&
                                (curl::version_number() != 0u) &&
                                (curl::version_string()[0] != '\0'),
                                "libcurl is there, with a version") && result;
    result = D_TESTS_NET_CHECK( (curl::ensure_global()) &&
                                (global.ok())           &&
                                (global.error() == net::transport_error::none),
                                "the global state initializes") && result;

    return result;
}

/*
tests_curl_perform
  Tests the following:
  - perform returns a 200, its fields, and the whole body
  - a missing path is a 404, still with no transport error
*/
bool
tests_curl_perform()
{
    internal::http_server server;
    net::request          hello;
    net::request          missing;
    bool                  result = true;

    const bool started = internal::start(server,
                                         2u);

    hello.url   = internal::url(server,
                                "/hello");
    missing.url = internal::url(server,
                                "/nowhere");

    const net::response got  = curl::perform(hello,
                                             internal::quiet());
    const net::response lost = curl::perform(missing,
                                             internal::quiet());

    internal::finish(server);
    result = D_TESTS_NET_CHECK( (started)                                 &&
                                (got.error == net::transport_error::none) &&
                                (got.status == 200)                       &&
                                (got.body == "hello world")               &&
                                (got.header("x-test") == "yes"),
                                "a 200 with its field and body") && result;
    result = D_TESTS_NET_CHECK( (lost.error == net::transport_error::none) &&
                                (lost.status == 404),
                                "a 404 is not a transport error") && result;

    return result;
}

/*
tests_curl_stream
  Tests the following:
  - perform_stream hands every byte of a 100000-byte body to the sink
  - a sink that returns false ends the transfer as a write error
*/
bool
tests_curl_stream()
{
    internal::http_server server;
    net::request          big;
    net::response         meta;
    net::response         cut;
    std::size_t           total  = 0u;
    bool                  result = true;

    const bool started = internal::start(server,
                                         2u);

    big.url = internal::url(server,
                            "/big");

    const curl::body_sink counting  = internal::counter(&total);
    const curl::body_sink refusing  = internal::refuser();
    const net::transport_error::value whole =
        curl::perform_stream(big,
                             counting,
                             meta,
                             internal::quiet());
    const net::transport_error::value ended =
        curl::perform_stream(big,
                             refusing,
                             cut,
                             internal::quiet());

    internal::finish(server);
    result = D_TESTS_NET_CHECK( (started)                             &&
                                (whole == net::transport_error::none) &&
                                (meta.status == 200)                  &&
                                (total == internal::BIG),
                                "every byte reaches the sink") && result;
    result = D_TESTS_NET_CHECK(ended == net::transport_error::write_error,
                               "a refusing sink is a write error") && result;

    return result;
}

/*
tests_curl_throwing_sink
  Tests the following:
  - a std::exception a sink throws reaches the caller once the transfer
    has ended, with its message: from C++11 as itself, below as a
    std::runtime_error
  - one that is no std::exception arrives as itself from C++11, and below
    as a std::runtime_error saying so
*/
bool
tests_curl_throwing_sink()
{
    internal::http_server server;
    net::request          hello;
    net::response         meta;
    bool                  result = true;

    const bool started = internal::start(server,
                                         2u);

    hello.url = internal::url(server,
                              "/hello");

    std::string what;
    bool        odd = false;

    try
    {
        (void)curl::perform_stream(hello,
                                   curl::body_sink(internal::thrower()),
                                   meta,
                                   internal::quiet());
    }
    catch (const std::runtime_error& _error)
    {
        what = _error.what();
    }

    try
    {
        (void)curl::perform_stream(hello,
                                   curl::body_sink(internal::odd_thrower()),
                                   meta,
                                   internal::quiet());
    }
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    catch (int _thrown)
    {
        odd = (_thrown == 7);
    }
#else
    catch (const std::runtime_error& _error)
    {
        odd = (std::string(_error.what()).find("not a std::exception") !=
               std::string::npos);
    }
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

    internal::finish(server);
    result = D_TESTS_NET_CHECK( (started) &&
                                (what == "boom"),
                                "a sink's exception arrives with its "
                                "message") && result;
    result = D_TESTS_NET_CHECK(odd,
                               "an exception of no standard kind arrives as "
                               "the level allows") && result;

    return result;
}

/*
tests_curl_errors
  Tests the following:
  - a port nothing listens on is could_not_connect, with no status
  - a scheme libcurl doesn't speak is unsupported_protocol, and a URL that
    doesn't parse is malformed_url; neither has a status
  - transport errors have names
*/
bool
tests_curl_errors()
{
    internal::http_server closed;
    net::request          nowhere;
    bool                  result = true;

    // a port taken and released: nothing listens there now
    const bool bound = (closed.acceptor.bind(net::endpoint("127.0.0.1",
                                                           0u)) ==
                        net::io_error::none);

    nowhere.url = internal::url(closed,
                                "/hello");
    closed.acceptor.close();

    const net::response refused = curl::perform(nowhere,
                                                internal::quiet());

    result = D_TESTS_NET_CHECK( (bound)                                   &&
                                (refused.error ==
                                 net::transport_error::could_not_connect) &&
                                (refused.status == 0),
                                "nothing listening is could_not_connect") &&
             result;

    // two URLs wrong in two ways: a scheme no one speaks, an unclosed [
    net::request odd_scheme;
    net::request unparsed;

    odd_scheme.url = "nosuch://127.0.0.1/hello";
    unparsed.url   = "http://[::1/hello";

    const net::response unspoken = curl::perform(odd_scheme,
                                                 internal::quiet());
    const net::response malformed = curl::perform(unparsed,
                                                  internal::quiet());

    result = D_TESTS_NET_CHECK( (unspoken.error ==
                                 net::transport_error::unsupported_protocol) &&
                                (unspoken.status == 0),
                                "an unknown scheme is unsupported_protocol") &&
             result;
    result = D_TESTS_NET_CHECK( (malformed.error ==
                                 net::transport_error::malformed_url) &&
                                (malformed.status == 0),
                                "a URL that doesn't parse is malformed_url") &&
             result;
    result = D_TESTS_NET_CHECK( (net::to_string(
                                     net::transport_error::could_not_connect)
                                     [0] != '\0') &&
                                (net::to_string(
                                     net::transport_error::malformed_url)
                                     [0] != '\0'),
                                "transport errors have names") && result;

    return result;
}

/*
tests_curl_errors_to_net
  Tests the following:
  - each of curl.h's errors maps onto the dj_net_error net.h's rules give it
  - a value outside the enum maps to D_NET_ERROR_UNKNOWN
*/
bool
tests_curl_errors_to_net()
{
    struct mapping
    {
        ::dj_curl_error error;
        ::dj_net_error  net;
    };

    static const mapping MAP[] =
    {
        { D_CURL_OK,                         D_NET_OK                       },
        { D_CURL_ERROR_INVALID_ARGUMENT,     D_NET_ERROR_INVALID_ARGUMENT   },
        { D_CURL_ERROR_UNSUPPORTED,          D_NET_ERROR_UNKNOWN            },
        { D_CURL_ERROR_UNSUPPORTED_PROTOCOL, D_NET_ERROR_UNSUPPORTED        },
        { D_CURL_ERROR_RESOLVE,              D_NET_ERROR_HOST_NOT_FOUND     },
        { D_CURL_ERROR_CONNECT,              D_NET_ERROR_CONNECTION_REFUSED },
        { D_CURL_ERROR_TIMED_OUT,            D_NET_ERROR_TIMED_OUT          },
        { D_CURL_ERROR_TLS,                  D_NET_ERROR_PROTOCOL           },
        { D_CURL_ERROR_TOO_MANY_REDIRECTS,   D_NET_ERROR_UNKNOWN            },
        { D_CURL_ERROR_SINK,                 D_NET_ERROR_UNKNOWN            },
        { D_CURL_ERROR_SOURCE,               D_NET_ERROR_UNKNOWN            },
        { D_CURL_ERROR_CANCELED,             D_NET_ERROR_UNKNOWN            },
        { D_CURL_ERROR_OUT_OF_MEMORY,        D_NET_ERROR_OUT_OF_MEMORY      },
        { D_CURL_ERROR_UNKNOWN,              D_NET_ERROR_UNKNOWN            },
        { D_CURL_ERROR_URL_MALFORMED,        D_NET_ERROR_ADDRESS_INVALID    }
    };
    bool mapped = true;
    bool result = true;

    // each error against the table
    for (std::size_t i = 0u; i < sizeof(MAP) / sizeof(MAP[0]); ++i)
    {
        mapped = ( (mapped) &&
                   (::d_curl_error_to_net(MAP[i].error) == MAP[i].net) );
    }

    // 15 lies in the enum's range, and no enumerator has it
    const bool outside =
        (::d_curl_error_to_net(static_cast< ::dj_curl_error>(15)) ==
         D_NET_ERROR_UNKNOWN);

    result = D_TESTS_NET_CHECK(mapped,
                               "each error maps by net.h's rules") && result;
    result = D_TESTS_NET_CHECK(outside,
                               "a value outside the enum is unknown") &&
             result;

    return result;
}

/*
tests_curl_versions
  Tests the following:
  - options ask for libcurl's choice of HTTP version by default
  - asking for HTTP/1.1 gets the 200 over HTTP/1.1, which the response says
  - libcurl's choice, in the clear, is HTTP/1.1 too
  - where libcurl has HTTP/2, prior knowledge to this HTTP/1.1 server fails,
    with no version; modules/net/c/curl's suite tests HTTP/2 itself
  - where libcurl has HTTP/3, http_3 in the clear is HTTP/1.1; where it
    hasn't, http_3_only is an unsupported protocol
*/
bool
tests_curl_versions()
{
    internal::http_server server;
    net::request          hello;
    curl::options         one_one   = internal::quiet();
    curl::options         prior     = internal::quiet();
    curl::options         quic      = internal::quiet();
    const curl::options   defaulted = internal::quiet();
    const bool            has_h2    = curl::supports(curl::feature::http2);
    const bool            has_h3    = curl::supports(curl::feature::http3);
    bool                  result    = true;

    const bool started = internal::start(server,
                                         2u + ((has_h2) ? 1u : 0u) +
                                         ((has_h3) ? 1u : 0u));

    hello.url             = internal::url(server,
                                          "/hello");
    one_one.http_version = curl::version_choice::http_1_1;
    prior.http_version   = curl::version_choice::http_2_prior_knowledge;
    quic.http_version    = (has_h3) ? curl::version_choice::http_3
                                    : curl::version_choice::http_3_only;

    const net::response old_one = curl::perform(hello,
                                                one_one);
    const net::response chosen  = curl::perform(hello,
                                                defaulted);
    net::response       framed;

    // only a libcurl with HTTP/2 sends its preface
    if (has_h2)
    {
        framed = curl::perform(hello,
                               prior);
    }

    // with HTTP/3, a transfer to this server; without, a refusal
    const net::response quick = curl::perform(hello,
                                              quic);

    internal::finish(server);
    result = D_TESTS_NET_CHECK(defaulted.http_version ==
                               curl::version_choice::libcurl_default,
                               "the default asks for libcurl's choice") &&
             result;
    result = D_TESTS_NET_CHECK( (started)                                    &&
                                (old_one.error == net::transport_error::none) &&
                                (old_one.status == 200)                      &&
                                (old_one.version ==
                                 net::http_version::http_1_1),
                                "HTTP/1.1 asked for, and said") && result;
    result = D_TESTS_NET_CHECK( (chosen.error == net::transport_error::none) &&
                                (chosen.version ==
                                 net::http_version::http_1_1),
                                "libcurl's choice in the clear is HTTP/1.1") &&
             result;
    result = D_TESTS_NET_CHECK( (!has_h2) ||
                                ( (framed.error !=
                                   net::transport_error::none) &&
                                  (framed.version ==
                                   net::http_version::unknown) ),
                                "HTTP/2's preface to HTTP/1.1 fails") &&
             result;
    result = D_TESTS_NET_CHECK( (has_h3)
                                    ? ( (quick.error ==
                                         net::transport_error::none) &&
                                        (quick.version ==
                                         net::http_version::http_1_1) )
                                    : (quick.error ==
                                       net::transport_error::
                                           unsupported_protocol),
                                (has_h3)
                                    ? "http_3 in the clear is HTTP/1.1"
                                    : "http_3_only needs a libcurl with it") &&
             result;

    return result;
}

/*
tests_curl_spec
  The suite as DTest runs it: one block, a row for each test, in the order
they ran in.
*/
const struct dj_test_module_spec*
tests_curl_spec()
{
    static const struct dj_test_case_spec ROWS[] =
    {
        D_TEST_CASE(tests_curl_library,
                    "library"),
        D_TEST_CASE(tests_curl_perform,
                    "perform"),
        D_TEST_CASE(tests_curl_stream,
                    "stream"),
        D_TEST_CASE(tests_curl_throwing_sink,
                    "throwing sinks"),
        D_TEST_CASE(tests_curl_errors,
                    "errors"),
        D_TEST_CASE(tests_curl_errors_to_net,
                    "errors to net"),
        D_TEST_CASE(tests_curl_versions,
                    "versions")
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "curl",
          "transfers, streams, sinks and errors, against a local server",
          ROWS,
          sizeof(ROWS) / sizeof(ROWS[0]) }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "cpp_net_curl",
        "net/curl/curl.hpp: the libcurl binding",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0])
    };

    return &MODULE;
}

NS_END  // testing
NS_END  // djinterp
