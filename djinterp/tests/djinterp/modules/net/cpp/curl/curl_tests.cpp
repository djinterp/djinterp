/*******************************************************************************
* djinterp [net]                                                  curl_tests.cpp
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
* requires:  C++98 <--> C++20
* path:      /tests/djinterp/modules/net/cpp/curl/curl_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.04
*                                                            revised: 2026.12.27
*******************************************************************************/
#include "./curl_tests.hpp"  // corresponding header
// std
#include <cstddef>    // std::size_t
#include <cstdio>     // std::sprintf
#include <stdexcept>  // std::runtime_error
#include <string>     // std::string
// djinterp
#include "../../../../../../inc/djinterp/c/sync/dmutex.h"  // d_thread_create
#include "../../../../../../inc/djinterp/modules/net/cpp/tcp/tcp.hpp"  // DTcpAcceptor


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

    /**
     * @brief The response for a request's first line.
     *
     * @param[in] _request  the request's text.
     * @return the response.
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

    // DHttpServer
    //   struct: an acceptor on loopback, served on a thread for a number of
    // connections.
    struct DHttpServer
    {
        /**
         * @brief Makes a server that has not run.
         */
        DHttpServer()
            : acceptor(),
              serving(0u),
              thread(),
              started(false)
        {}

        net::DTcpAcceptor acceptor;
        std::size_t       serving;
        dj_thread_t       thread;
        bool              started;
    };

    /**
     * @brief The server thread: per connection, reads the request's head and
     *        writes the answer.
     *
     * @param[in,out] _server  the server, a DHttpServer.
     * @return D_THREAD_SUCCESS.
     */
    static
    dj_thread_result_t
    serve_main(
        void* _server
    )
    {
        DHttpServer* const server = static_cast<DHttpServer*>(_server);

        // one connection at a time, as many as asked for
        for (std::size_t i = 0u; i < server->serving; ++i)
        {
            net::DOpenResult accepted;

            // a closed acceptor ends the serving
            if (server->acceptor.accept(accepted) != net::DIoError::none)
            {
                break;
            }

            std::string head;
            char        chunk[512] = {};

            // the request's head, up to its blank line
            while (head.find("\r\n\r\n") == std::string::npos)
            {
                const net::DIoResult got = accepted->read(chunk,
                                                          sizeof(chunk));

                // the client went away
                if ( (got.error != net::DIoError::none) ||
                     (got.count == 0u) )
                {
                    break;
                }

                head.append(chunk,
                            got.count);
            }

            (void)net::write_all(*accepted,
                                 answer(head));
            (void)accepted->shutdown(net::DShutdownMode::write);
        }

        return D_THREAD_SUCCESS;
    }

    /**
     * @brief Binds the server to loopback and serves `_count` connections on a
     *        thread of its own; says whether it started.
     *
     * @param[in,out] _server  the server.
     * @param[in]     _count   how many connections to serve.
     * @return true when it started.
     */
    static
    bool
    start(
        DHttpServer& _server,
        std::size_t  _count
    )
    {
        _server.serving = _count;
        _server.started =
            ( (_server.acceptor.bind(net::DEndpoint("127.0.0.1",
                                                    0u)) ==
               net::DIoError::none) &&
              (::d_thread_create(&_server.thread,
                                 &serve_main,
                                 &_server) == 0) );

        return _server.started;
    }

    /**
     * @brief Closes the acceptor, which ends a loop still waiting, and joins
     *        the thread when start ran one.
     *
     * @param[in,out] _server  the server.
     */
    static
    void
    finish(
        DHttpServer& _server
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

    /**
     * @brief A path on the server.
     *
     * @param[in] _server  the server.
     * @param[in] _path    the path.
     * @return the URL.
     */
    static
    std::string
    url(
        const DHttpServer& _server,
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

    /**
     * @brief Options that take no proxy, so the loopback is reached directly
     *        whatever the environment says.
     *
     * @return the options.
     */
    static
    curl::DOptions
    quiet()
    {
        curl::DOptions options;

        options.bypass_proxy = true;
        options.timeout_ms   = 10000;

        return options;
    }

    // DCounter
    //   struct: a sink that counts the bytes into a total of the caller's.
    struct DCounter
    {
        /**
         * @brief Makes a sink that counts into a total of the caller's.
         *
         * @param[in,out] _total  the total, borrowed.
         */
        explicit
        DCounter(
            std::size_t* _total
        )
            : total(_total)
        {}

        /**
         * @brief Counts the bytes.
         *
         * @param[in] _data  the bytes.
         * @param[in] _size  how many.
         * @return true: always go on.
         */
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

    // DRefuser
    //   struct: a sink that ends the transfer.
    struct DRefuser
    {
        /**
         * @brief Ends the transfer.
         *
         * @param[in] _data  the bytes; unused.
         * @param[in] _size  how many; unused.
         * @return false: always stop.
         */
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

    // DThrower
    //   struct: a sink that throws a std::runtime_error.
    struct DThrower
    {
        /**
         * @brief Throws a std::runtime_error.
         *
         * @param[in] _data  the bytes; unused.
         * @param[in] _size  how many; unused.
         * @return nothing: it always throws.
         */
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

    // DOddThrower
    //   struct: a sink that throws an int.
    struct DOddThrower
    {
        /**
         * @brief Throws an int.
         *
         * @param[in] _data  the bytes; unused.
         * @param[in] _size  how many; unused.
         * @return nothing: it always throws.
         */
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
  - the global state initializes, through ensure_global and DScopedGlobal
*/
bool
tests_curl_library()
{
    const curl::DScopedGlobal global;
    bool                      result = true;

    result = D_TESTS_NET_CHECK( (curl::available())             &&
                                (curl::version_number() != 0u)  &&
                                (curl::version_string()[0] != '\0'),
                                "libcurl is there, with a version") && result;
    result = D_TESTS_NET_CHECK( (curl::ensure_global())  &&
                                (global.ok())            &&
                                (global.error() == net::DTransportError::none),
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
    internal::DHttpServer server;
    net::DRequest         hello;
    net::DRequest         missing;
    bool                  result = true;

    const bool started = internal::start(server,
                                         2u);

    hello.url   = internal::url(server,
                                "/hello");
    missing.url = internal::url(server,
                                "/nowhere");

    const net::DResponse got  = curl::perform(hello,
                                              internal::quiet());
    const net::DResponse lost = curl::perform(missing,
                                              internal::quiet());

    internal::finish(server);
    result = D_TESTS_NET_CHECK( (started)                                  &&
                                (got.error == net::DTransportError::none)  &&
                                (got.status == 200)                        &&
                                (got.body == "hello world")                &&
                                (got.header("x-test") == "yes"),
                                "a 200 with its field and body") && result;
    result = D_TESTS_NET_CHECK( (lost.error == net::DTransportError::none) &&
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
    internal::DHttpServer server;
    net::DRequest         big;
    net::DResponse        meta;
    net::DResponse        cut;
    std::size_t           total  = 0u;
    bool                  result = true;

    const bool started = internal::start(server,
                                         2u);

    big.url = internal::url(server,
                            "/big");

    const curl::DBodySink counting = internal::DCounter(&total);
    const curl::DBodySink refusing = internal::DRefuser();
    const net::DTransportError::value whole =
        curl::perform_stream(big,
                             counting,
                             meta,
                             internal::quiet());
    const net::DTransportError::value ended =
        curl::perform_stream(big,
                             refusing,
                             cut,
                             internal::quiet());

    internal::finish(server);
    result = D_TESTS_NET_CHECK( (started)                              &&
                                (whole == net::DTransportError::none)  &&
                                (meta.status == 200)                   &&
                                (total == internal::BIG),
                                "every byte reaches the sink") && result;
    result = D_TESTS_NET_CHECK(ended == net::DTransportError::write_error,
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
    internal::DHttpServer server;
    net::DRequest         hello;
    net::DResponse        meta;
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
                                   curl::DBodySink(internal::DThrower()),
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
                                   curl::DBodySink(internal::DOddThrower()),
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
    internal::DHttpServer closed;
    net::DRequest         nowhere;
    bool                  result = true;

    // a port taken and released: nothing listens there now
    const bool bound = (closed.acceptor.bind(net::DEndpoint("127.0.0.1",
                                                            0u)) ==
                        net::DIoError::none);

    nowhere.url = internal::url(closed,
                                "/hello");
    closed.acceptor.close();

    const net::DResponse refused = curl::perform(nowhere,
                                                 internal::quiet());

    result = D_TESTS_NET_CHECK( (bound)                                    &&
                                (refused.error ==
                                 net::DTransportError::could_not_connect)  &&
                                (refused.status == 0),
                                "nothing listening is could_not_connect")     &&
             result;

    // two URLs wrong in two ways: a scheme no one speaks, an unclosed [
    net::DRequest odd_scheme;
    net::DRequest unparsed;

    odd_scheme.url = "nosuch://127.0.0.1/hello";
    unparsed.url   = "http://[::1/hello";

    const net::DResponse unspoken  = curl::perform(odd_scheme,
                                                   internal::quiet());
    const net::DResponse malformed = curl::perform(unparsed,
                                                   internal::quiet());

    result = D_TESTS_NET_CHECK( (unspoken.error ==
                                 net::DTransportError::unsupported_protocol) &&
                                (unspoken.status == 0),
                                "an unknown scheme is unsupported_protocol")  &&
             result;
    result = D_TESTS_NET_CHECK( (malformed.error ==
                                 net::DTransportError::malformed_url) &&
                                (malformed.status == 0),
                                "a URL that doesn't parse is malformed_url")  &&
             result;
    result = D_TESTS_NET_CHECK( (net::to_string(
                                     net::DTransportError::could_not_connect)
                                     [0] != '\0') &&
                                (net::to_string(
                                     net::DTransportError::malformed_url)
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
    internal::DHttpServer server;
    net::DRequest         hello;
    curl::DOptions        one_one   = internal::quiet();
    curl::DOptions        prior     = internal::quiet();
    curl::DOptions        quic      = internal::quiet();
    const curl::DOptions  defaulted = internal::quiet();
    const bool            has_h2    = curl::supports(curl::DFeature::http2);
    const bool            has_h3    = curl::supports(curl::DFeature::http3);
    bool                  result    = true;

    const bool started = internal::start(server,
                                         2u + ((has_h2) ? 1u : 0u) +
                                         ((has_h3) ? 1u : 0u));

    hello.url             = internal::url(server,
                                          "/hello");
    one_one.http_version = curl::DVersionChoice::http_1_1;
    prior.http_version   = curl::DVersionChoice::http_2_prior_knowledge;
    quic.http_version    = (has_h3) ? curl::DVersionChoice::http_3
                                    : curl::DVersionChoice::http_3_only;

    const net::DResponse old_one = curl::perform(hello,
                                                 one_one);
    const net::DResponse chosen  = curl::perform(hello,
                                                 defaulted);
    net::DResponse       framed;

    // only a libcurl with HTTP/2 sends its preface
    if (has_h2)
    {
        framed = curl::perform(hello,
                               prior);
    }

    // with HTTP/3, a transfer to this server; without, a refusal
    const net::DResponse quick = curl::perform(hello,
                                               quic);

    internal::finish(server);
    result = D_TESTS_NET_CHECK(defaulted.http_version ==
                               curl::DVersionChoice::libcurl_default,
                               "the default asks for libcurl's choice")       &&
             result;

    // HTTP/1.1, asked for and answered
    const bool said_one_one =
        ( started                                        &&
          (old_one.error == net::DTransportError::none)  &&
          (old_one.status == 200)                        &&
          (old_one.version == net::DHttpVersion::http_1_1) );

    result = D_TESTS_NET_CHECK(said_one_one,
                               "HTTP/1.1 asked for, and said") && result;
    result = D_TESTS_NET_CHECK( (chosen.error == net::DTransportError::none) &&
                                (chosen.version ==
                                 net::DHttpVersion::http_1_1),
                                "libcurl's choice in the clear is HTTP/1.1")  &&
             result;
    result = D_TESTS_NET_CHECK( (!has_h2) ||
                                ( (framed.error !=
                                   net::DTransportError::none) &&
                                  (framed.version ==
                                   net::DHttpVersion::unknown) ),
                                "HTTP/2's preface to HTTP/1.1 fails")         &&
             result;
    result = D_TESTS_NET_CHECK( (has_h3)
                                    ? ( (quick.error ==
                                         net::DTransportError::none) &&
                                        (quick.version ==
                                         net::DHttpVersion::http_1_1) )
                                    : (quick.error ==
                                       net::DTransportError::
                                           unsupported_protocol),
                                (has_h3)
                                    ? "http_3 in the clear is HTTP/1.1"
                                    : "http_3_only needs a libcurl with it")  &&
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
