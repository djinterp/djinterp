/*******************************************************************************
* djinterp [net]                                                server_tests.cpp
*
* Tests of net/server.hpp.
*   A server answers on a loopback port, its run() on a thread of dmutex.h's;
* the tests speak HTTP/1.1 to it over plain TCP connections of tcp.hpp's,
* byte for byte, so nothing between them hides what the server sends; one
* test serves https through DTlsAcceptor, the TLS suite's certificate on its
* context, where the TLS kernel has its OpenSSL-family engine. The suite runs
* from C++98. Link net_common.c, tcp.c and dmutex.c, the kernel (tls.c,
* tls_openssl.c), sink_common.c and the codec, and with OpenSSL -lssl
* -lcrypto.
*
*
* requires:  C++98 <--> C++20
* path:      /tests/djinterp/modules/net/cpp/server_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.05
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "./server_tests.hpp"  // corresponding header
// std
#include <cstddef>  // std::size_t
#include <cstdio>   // std::fputs, std::sprintf
#include <cstdlib>  // std::strtoul
#include <string>   // std::string
// djinterp
#include "../../../../../inc/djinterp/c/sync/dmutex.h"  // d_thread_create
#if (D_INTERNAL_NET_HAS_INT64 == 1)
    // std
    #include <cstdio>    // std::fopen, std::fputs, std::remove
    // posix
    #include <unistd.h>  // getpid
    // djinterp
    #include "../../../../../inc/djinterp/modules/net/cpp/tls/tls.hpp"  // DTlsAcceptor
    #include "./tls/tls_test_certificate.hpp"  // the certificate
#endif  // D_INTERNAL_NET_HAS_INT64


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
namespace http = ::djinterp::net::http;

NS_INTERNAL

    // DSite
    //   struct: the handler: /hello says hello, /echo sends the body back
    // with the method in a field, anything else is not found.
    struct DSite
    {
        /**
         * @brief Answers a request: /hello says hello, /echo sends the body
         *        back with the method in a field, anything else is not found.
         *
         * @param[in] _request  the request.
         * @return the response: 200 for the two paths it knows, 404 otherwise.
         */
        net::DResponse operator()(
            const net::DRequest& _request
        ) const
        {
            net::DResponse answer;

            // the two paths the site knows
            if (_request.url == "/hello")
            {
                answer.status = 200;
                answer.body   = "hello";
            }
            else if (_request.url == "/echo")
            {
                answer.status = 200;
                answer.body   = _request.body;
                answer.headers.push_back(
                    net::DHeaderField("X-Method",
                                      net::to_string(_request.method)));
            }
            else
            {
                answer.status = 404;
            }

            return answer;
        }
    };

    // DRunning
    //   struct: a server, its run()'s thread, and what run() returned.
    struct DRunning
    {
        /**
         * @brief Makes a server that has not run.
         */
        DRunning()
            : host(),
              outcome(net::DIoError::unknown),
              thread(),
              started(false)
        {}

        http::DServer<>      host;
        net::DIoError::value outcome;
        dj_thread_t          thread;
        bool                 started;
    };

    /**
     * @brief The server's thread.
     *
     * @param[in,out] _running  the running server, a DRunning.
     * @return D_THREAD_SUCCESS.
     */
    static
    dj_thread_result_t
    run_main(
        void* _running
    )
    {
        DRunning* const work = static_cast<DRunning*>(_running);

        work->outcome = work->host.run(http::DRequestHandler(DSite()));

        return D_THREAD_SUCCESS;
    }

    /**
     * @brief Runs a server on loopback, with small caps on a request's head and
     *        body, on a thread of its own; says whether it started.
     *
     * @param[in,out] _live  the running server.
     * @return true when it started.
     */
    static
    bool
    start(
        DRunning& _live
    )
    {
        _live.host.options().max_header_bytes = 1024u;
        _live.host.options().max_body_bytes   = 4096u;
        _live.started =
            ( (_live.host.bind(net::DEndpoint("127.0.0.1",
                                              0u)) ==
               net::DIoError::none) &&
              (::d_thread_create(&_live.thread,
                                 &run_main,
                                 &_live) == 0) );

        return _live.started;
    }

    /**
     * @brief Stops the server, and joins its thread when start ran one.
     *
     * @param[in,out] _live  the running server.
     */
    static
    void
    finish(
        DRunning& _live
    )
    {
        _live.host.stop();

        // only a started thread is joined
        if (_live.started)
        {
            (void)::d_thread_join(_live.thread,
                                  D_NULLPTR);
        }

        return;
    }

    /**
     * @brief A TCP connection to the server.
     *
     * @param[in,out] _live  the running server.
     * @param[out]    _out   receives the connection.
     * @return true when it connected.
     */
    static
    bool
    dial(
        DRunning&         _live,
        net::DOpenResult& _out
    )
    {
        net::DTcpConnector connector;

        return (connector.connect(_live.host.local_endpoint(),
                                  _out) == net::DIoError::none);
    }

    // DReply
    //   struct: one response as it came: the status line, the head, the
    // body by its Content-Length.
    struct DReply
    {
        /**
         * @brief Makes an empty reply: no status, head or body.
         */
        DReply()
            : status(),
              head(),
              body(),
              complete(false)
        {}

        std::string status;
        std::string head;
        std::string body;
        bool        complete;
    };

    /**
     * @brief A field's value in a response head, "" when absent.
     *
     * @param[in] _reply  the reply.
     * @param[in] _name   the field's name.
     * @return the value; "" when the field is absent.
     */
    static
    std::string
    field(
        const DReply&      _reply,
        const std::string& _name
    )
    {
        const std::string key = "\r\n" + _name + ": ";
        const std::size_t at  = _reply.head.find(key);

        // absent
        if (at == std::string::npos)
        {
            return std::string();
        }

        const std::size_t from = at + key.size();

        return _reply.head.substr(from,
                                  _reply.head.find("\r\n",
                                                   from) - from);
    }

    /**
     * @brief Reads one response off a connection; a HEAD's body is not read.
     *
     * @param[in,out] _connection  the connection.
     * @param[in,out] _held        bytes read past one response, kept for the
     *                             next.
     * @param[in]     _head        whether the request was HEAD, whose response
     *                             has no body.
     * @return the reply.
     *
     * `_held` keeps bytes read past one response for the next.
     */
    static
    DReply
    receive(
        net::DConnection& _connection,
        std::string&      _held,
        bool              _head
    )
    {
        DReply got;
        char   chunk[2048] = {};

        // the head, to its blank line
        while (_held.find("\r\n\r\n") == std::string::npos)
        {
            const net::DIoResult r = _connection.read(chunk,
                                                      sizeof(chunk));

            // the server closed, or failed, first
            if ( (r.error != net::DIoError::none) ||
                 (r.count == 0u) )
            {
                return got;
            }

            _held.append(chunk,
                         r.count);
        }

        const std::size_t end = _held.find("\r\n\r\n");

        got.head   = _held.substr(0u,
                                  end + 2u);
        got.status = got.head.substr(0u,
                                     got.head.find("\r\n"));
        _held.erase(0u,
                    end + 4u);

        const std::size_t length =
            (_head) ? 0u
                    : std::strtoul(field(got,
                                         "Content-Length").c_str(),
                                   D_NULLPTR,
                                   10);

        // the body, to its length
        while (_held.size() < length)
        {
            const net::DIoResult r = _connection.read(chunk,
                                                      sizeof(chunk));

            // the server closed, or failed, first
            if ( (r.error != net::DIoError::none) ||
                 (r.count == 0u) )
            {
                return got;
            }

            _held.append(chunk,
                         r.count);
        }

        got.body     = _held.substr(0u,
                                    length);
        got.complete = true;
        _held.erase(0u,
                    length);

        return got;
    }

    /**
     * @brief Whether the server closes the connection next.
     *
     * @param[in,out] _connection  the connection.
     * @return true when it does.
     */
    static
    bool
    closed_after(
        net::DConnection& _connection
    )
    {
        char                 one = 0;
        const net::DIoResult r   = _connection.read(&one,
                                                    1u);

        return ( (r.error == net::DIoError::none) &&
                 (r.count == 0u) );
    }

    /**
     * @brief Sends a request's text.
     *
     * @param[in,out] _connection  the connection.
     * @param[in]     _text        the request's text.
     * @return true when all of it was written.
     */
    static
    bool
    ask(
        net::DConnection&  _connection,
        const std::string& _text
    )
    {
        return (net::write_all(_connection,
                               _text) == net::DIoError::none);
    }

    /**
     * @brief Sends a request over a connection of its own, and reads the
     *        response.
     *
     * @param[in,out] _live  the running server.
     * @param[in]     _text  the request's text.
     * @return the reply; an empty one when nothing came.
     */
    static
    DReply
    exchange(
        DRunning&          _live,
        const std::string& _text
    )
    {
        net::DOpenResult connection;
        std::string      held;
        const bool       asked = ( (_live.started)     &&
                                   (dial(_live,
                                         connection))  &&
                                   (ask(*connection,
                                        _text)) );

        return (asked) ? receive(*connection,
                                 held,
                                 false)
                       : DReply();
    }

    /**
     * @brief A line repeated, for a part of a request that goes past its cap.
     *
     * @param[in] _line   the line, its CR LF with it.
     * @param[in] _count  how many of it.
     * @return the lines.
     */
    static
    std::string
    lines(
        const std::string& _line,
        std::size_t        _count
    )
    {
        std::string all;

        // each line
        for (std::size_t at = 0u; at < _count; ++at)
        {
            all += _line;
        }

        return all;
    }

#if (D_INTERNAL_NET_HAS_INT64 == 1)
    // DSecure
    //   struct: an https server with the test certificate, its thread, and
    // what run() returned.
    struct DSecure
    {
        /**
         * @brief Makes an https server that has not run.
         */
        DSecure()
            : host(),
              outcome(net::DIoError::unknown),
              thread(),
              started(false)
        {}

        http::DServer<net::DTlsAcceptor<> > host;
        net::DIoError::value                outcome;
        dj_thread_t                         thread;
        bool                                started;
    };

    /**
     * @brief The https server's thread.
     *
     * @param[in,out] _secure  the https server, a DSecure.
     * @return D_THREAD_SUCCESS.
     */
    static
    dj_thread_result_t
    secure_main(
        void* _secure
    )
    {
        DSecure* const work = static_cast<DSecure*>(_secure);

        work->outcome = work->host.run(http::DRequestHandler(DSite()));

        return D_THREAD_SUCCESS;
    }

    /**
     * @brief Writes PEM text to a new file; whether it all went.
     *
     * @param[in] _path  the path.
     * @param[in] _text  the PEM text.
     * @return true when all of it was written.
     */
    static
    bool
    pem_file(
        const std::string& _path,
        const char*        _text
    )
    {
        std::FILE* const out = std::fopen(_path.c_str(),
                                          "wb");

        // a file that cannot be made holds nothing
        if (!out)
        {
            return false;
        }

        const bool whole = (std::fputs(_text,
                                       out) >= 0);

        return ( (std::fclose(out) == 0) &&
                 (whole) );
    }
#endif  // D_INTERNAL_NET_HAS_INT64

NS_END  // internal

/*
tests_server_requests
  Tests the following:
  - a GET is answered with its status, Server, Content-Length and a kept
    connection, and then, on the same connection, a POST by Content-Length
    and a chunked POST with extensions and a trailer echo their bodies
  - HEAD has the head and no body; a missing path is a 404
  - Connection: close, and an HTTP/1.0 request without keep-alive, are
    answered and then closed
*/
bool
tests_server_requests()
{
    internal::DRunning live;
    net::DOpenResult   kept;
    net::DOpenResult   closing;
    net::DOpenResult   old;
    std::string        held;
    bool               result = true;

    const bool started = internal::start(live);
    const bool dialed  = ( (started) &&
                           (internal::dial(live,
                                           kept)) );

    (void)( (dialed) &&
            (internal::ask(*kept,
                           "GET /hello HTTP/1.1\r\nHost: x\r\n\r\n")) );

    const internal::DReply hello =
        (dialed) ? internal::receive(*kept,
                                     held,
                                     false) : internal::DReply();

    (void)( (dialed) &&
            (internal::ask(*kept,
                           "POST /echo HTTP/1.1\r\nHost: x\r\n"
                           "Content-Length: 3\r\n\r\nabc")) );

    const internal::DReply sized =
        (dialed) ? internal::receive(*kept,
                                     held,
                                     false) : internal::DReply();

    (void)( (dialed) &&
            (internal::ask(*kept,
                           "POST /echo HTTP/1.1\r\nHost: x\r\n"
                           "Transfer-Encoding: chunked\r\n\r\n"
                           "3\r\nabc\r\n2;note=1\r\nde\r\n0\r\n"
                           "X-Trailer: 1\r\n\r\n")) );

    const internal::DReply chunked =
        (dialed) ? internal::receive(*kept,
                                     held,
                                     false) : internal::DReply();

    (void)( (dialed) &&
            (internal::ask(*kept,
                           "HEAD /hello HTTP/1.1\r\nHost: x\r\n\r\n")) );

    const internal::DReply head =
        (dialed) ? internal::receive(*kept,
                                     held,
                                     true) : internal::DReply();

    (void)( (dialed) &&
            (internal::ask(*kept,
                           "GET /nowhere HTTP/1.1\r\nHost: x\r\n\r\n")) );

    const internal::DReply missing =
        (dialed) ? internal::receive(*kept,
                                     held,
                                     false) : internal::DReply();

    kept.reset();
    held.clear();

    const bool             closer = ( (started)                  &&
                                      (internal::dial(live,
                                                      closing))  &&
                                      (internal::ask(*closing,
                                                     "GET /hello HTTP/1.1\r\n"
                                                     "Host: x\r\n"
                                                     "Connection: close\r\n"
                                                     "\r\n")) );
    const internal::DReply last   =
        (closer) ? internal::receive(*closing,
                                     held,
                                     false) : internal::DReply();
    const bool             ended  = ( (closer) &&
                                      (internal::closed_after(*closing)) );

    held.clear();

    const bool             older = ( (started)              &&
                                     (internal::dial(live,
                                                     old))  &&
                                     (internal::ask(*old,
                                                    "GET /hello HTTP/1.0\r\n"
                                                    "\r\n")) );
    const internal::DReply once  =
        (older) ? internal::receive(*old,
                                    held,
                                    false) : internal::DReply();
    const bool             done  = ( (older) &&
                                     (internal::closed_after(*old)) );

    internal::finish(live);
    result = D_TESTS_NET_CHECK(( (hello.complete)                            &&
                                 (hello.status == "HTTP/1.1 200 OK")         &&
                                 (hello.body == "hello")                     &&
                                 (internal::field(hello,
                                                  "Content-Length") == "5")  &&
                                 (internal::field(hello,
                                                  "Connection") ==
                                  "keep-alive")                              &&
                                 (!internal::field(hello,
                                                   "Server").empty()) ),
                               "a GET is answered, the connection kept")   &&
             result;
    result = D_TESTS_NET_CHECK(( (sized.complete)                         &&
                                 (sized.body == "abc")                    &&
                                 (internal::field(sized,
                                                  "X-Method") == "POST")  &&
                                 (chunked.complete)                       &&
                                 (chunked.body == "abcde") ),
                               "bodies by length and chunked echo back")   &&
             result;
    result = D_TESTS_NET_CHECK(( (head.complete)                             &&
                                 (head.status == "HTTP/1.1 200 OK")          &&
                                 (internal::field(head,
                                                  "Content-Length") == "5")  &&
                                 (missing.complete)                          &&
                                 (missing.status.find("404") !=
                                  std::string::npos) ),
                               "HEAD has no body; a missing path is 404")  &&
             result;
    result = D_TESTS_NET_CHECK(( (last.complete)                             &&
                                 (internal::field(last,
                                                  "Connection") == "close")  &&
                                 (ended)                                     &&
                                 (once.complete)                             &&
                                 (once.body == "hello")                      &&
                                 (done) ),
                               "close, and HTTP/1.0, end the connection")  &&
             result;
    result = D_TESTS_NET_CHECK(live.outcome == net::DIoError::none,
                               "stop() ends run() cleanly") && result;

    return result;
}

/*
tests_server_refusals
  Tests the following:
  - a malformed request line is a 400, then the close
  - a header past the cap is a 413, as are short ones past it together, and a
    body past its own
  - a chunked body with a bad size line is a 400
*/
bool
tests_server_refusals()
{
    internal::DRunning live;
    net::DOpenResult   garbled;
    net::DOpenResult   headed;
    net::DOpenResult   crowded;
    net::DOpenResult   heavy;
    net::DOpenResult   broken;
    std::string        held;
    bool               result = true;

    const bool started = internal::start(live);

    const bool sent_garble = ( (started)                  &&
                               (internal::dial(live,
                                               garbled))  &&
                               (internal::ask(*garbled,
                                              "garbage\r\n\r\n")) );
    const internal::DReply bad =
        (sent_garble) ? internal::receive(*garbled,
                                          held,
                                          false)
                      : internal::DReply();
    const bool bad_closed = ( (sent_garble) &&
                              (internal::closed_after(*garbled)) );

    held.clear();

    const bool sent_header = ( (started)                 &&
                               (internal::dial(live,
                                               headed))  &&
                               (internal::ask(*headed,
                                              "GET /hello HTTP/1.1\r\n"
                                              "X-Long: "       +
                                              std::string(2000u,
                                                          'h') +
                                              "\r\n\r\n")) );
    const internal::DReply long_head =
        (sent_header) ? internal::receive(*headed,
                                          held,
                                          false)
                      : internal::DReply();

    held.clear();

    std::string many = "GET /hello HTTP/1.1\r\n";

    // headers of 8 bytes, 1,600 in all
    for (int at = 0; at < 200; ++at)
    {
        many += "a: bcd\r\n";
    }

    const bool sent_many = ( (started)                  &&
                             (internal::dial(live,
                                             crowded))  &&
                             (internal::ask(*crowded,
                                            many + "\r\n")) );
    const internal::DReply many_heads =
        (sent_many) ? internal::receive(*crowded,
                                        held,
                                        false)
                    : internal::DReply();

    held.clear();

    const bool sent_body = ( (started)                &&
                             (internal::dial(live,
                                             heavy))  &&
                             (internal::ask(*heavy,
                                            "POST /echo HTTP/1.1\r\n"
                                            "Content-Length: 9999\r\n\r\n")) );
    const internal::DReply long_body =
        (sent_body) ? internal::receive(*heavy,
                                        held,
                                        false)
                    : internal::DReply();

    held.clear();

    const bool sent_chunks = ( (started)                 &&
                               (internal::dial(live,
                                               broken))  &&
                               (internal::ask(*broken,
                                              "POST /echo HTTP/1.1\r\n"
                                              "Transfer-Encoding: chunked"
                                              "\r\n\r\nzz\r\n")) );
    const internal::DReply bad_chunks =
        (sent_chunks) ? internal::receive(*broken,
                                          held,
                                          false)
                      : internal::DReply();

    internal::finish(live);

    // a malformed request: a 400, then the connection closed
    const bool refused_bad = ( (bad.complete)                                 &&
                               (bad.status.find("400") != std::string::npos)  &&
                               (bad_closed) );

    result = D_TESTS_NET_CHECK(refused_bad,
                               "a malformed request is a 400, then closed") &&
             result;
    result = D_TESTS_NET_CHECK(( (long_head.complete)   &&
                                 (long_head.status.find("413") !=
                                  std::string::npos)    &&
                                 (many_heads.complete)  &&
                                 (many_heads.status.find("413") !=
                                  std::string::npos)    &&
                                 (long_body.complete)   &&
                                 (long_body.status.find("413") !=
                                  std::string::npos) ),
                               "past a cap is a 413") && result;
    result = D_TESTS_NET_CHECK(( (bad_chunks.complete) &&
                                 (bad_chunks.status.find("400") !=
                                  std::string::npos) ),
                               "a bad chunk size is a 400") && result;

    return result;
}

/*
tests_server_chunk_caps
  Tests the following:
  - a chunked body's trailers past the head's cap are a 413, one long or many
    short
  - its chunks' extensions past the cap are a 413, though each is short
  - extensions and trailers within the cap are ignored, and the body echoes
*/
bool
tests_server_chunk_caps()
{
    const std::string  head   = "POST /echo HTTP/1.1\r\n"
                                "Transfer-Encoding: chunked\r\n\r\n";
    internal::DRunning live;
    bool               result = true;

    (void)internal::start(live);

    const internal::DReply one_long   = internal::exchange(live,
                                                           head + "0\r\nX: " +
                                                           std::string(2000u,
                                                                       't') +
                                                           "\r\n\r\n");
    const internal::DReply many_short =
        internal::exchange(live,
                           head + "0\r\n" +
                           internal::lines("a: bcd\r\n",
                                           200u) +
                           "\r\n");
    const internal::DReply extended   =
        internal::exchange(live,
                           head +
                           internal::lines("1;note=1\r\na\r\n",
                                           200u) +
                           "0\r\n\r\n");
    const internal::DReply within     =
        internal::exchange(live,
                           head +
                           internal::lines("1;note=1\r\na\r\n",
                                           50u) +
                           "0\r\n" +
                           internal::lines("a: bcd\r\n",
                                           50u) +
                           "\r\n");

    internal::finish(live);
    result = D_TESTS_NET_CHECK(( (one_long.complete)    &&
                                 (one_long.status.find("413") !=
                                  std::string::npos)    &&
                                 (many_short.complete)  &&
                                 (many_short.status.find("413") !=
                                  std::string::npos) ),
                               "trailers past the head's cap are a 413") &&
             result;
    result = D_TESTS_NET_CHECK(( (extended.complete) &&
                                 (extended.status.find("413") !=
                                  std::string::npos) ),
                               "extensions past the head's cap are a 413") &&
             result;
    result = D_TESTS_NET_CHECK(( (within.complete) &&
                                 (within.body == std::string(50u,
                                                             'a')) ),
                               "extensions and trailers within it are "
                               "ignored") && result;

    return result;
}

/*
tests_server_concurrency
  Tests the following:
  - an idle kept-alive connection does not hold up another client: each
    connection has its own thread
  - stop() ends run() with a connection still open and idle: its reading
    side is shut, the server closes it, and the client sees the end
*/
bool
tests_server_concurrency()
{
    internal::DRunning live;
    net::DOpenResult   idle;
    net::DOpenResult   busy;
    std::string        held;
    bool               result = true;

    const bool             started = internal::start(live);
    const bool             parked  = ( (started) &&
                                       (internal::dial(live,
                                                       idle)) );
    const bool             asked   = ( (started)               &&
                                       (internal::dial(live,
                                                       busy))  &&
                                       (internal::ask(*busy,
                                                      "GET /hello HTTP/1.1\r\n"
                                                      "Host: x\r\n\r\n")) );
    const internal::DReply served  =
        (asked) ? internal::receive(*busy,
                                    held,
                                    false) : internal::DReply();

    busy.reset();
    internal::finish(live);

    const bool ended = ( (parked) &&
                         (internal::closed_after(*idle)) );

    result = D_TESTS_NET_CHECK(( (parked)           &&
                                 (served.complete)  &&
                                 (served.body == "hello") ),
                               "an idle connection holds up nobody") && result;
    result = D_TESTS_NET_CHECK(( (live.outcome == net::DIoError::none) &&
                                 (ended) ),
                               "stop() ends an idle connection, and run()") &&
             result;

    return result;
}

#if (D_INTERNAL_NET_HAS_INT64 == 1)
/*
tests_server_https
  Tests the following:
  - server<DTlsAcceptor<>> with a certificate on its context serves a GET
    to a TLS client, the handshake running on the connection's thread
  Without the OpenSSL-family engine there is nothing to serve, and the
test is skipped.
*/
bool
tests_server_https()
{
    // a build without the engine has no https to serve
    if (!net::DTlsContext(net::DTlsContext::DRole::server).is_valid())
    {
        D_TEST_SKIP("https: no OpenSSL-family engine");
    }

    internal::DSecure live;
    char      pid[32] = {};
    const int length  = std::sprintf(pid,
                                     "%ld",
                                     static_cast<long>(::getpid()));
    const std::string stem    = "/tmp/djinterp_server_https_" +
                              std::string(pid,
                                          static_cast<std::size_t>(length));
    const std::string cert    = stem + "_cert.pem";
    const std::string key     = stem + "_key.pem";
    bool              result  = true;

    net::DTlsContext& context = live.host.acceptor().context();

    live.started =
        ( (internal::pem_file(cert,
                              internal::tls_certificate_pem()))        &&
          (internal::pem_file(key,
                              internal::tls_key_pem()))                &&
          (context.use_certificate_file(cert) == net::DIoError::none)  &&
          (context.use_private_key_file(key) == net::DIoError::none)   &&
          (live.host.bind(net::DEndpoint("127.0.0.1",
                                         0u)) == net::DIoError::none)  &&
          (::d_thread_create(&live.thread,
                             &internal::secure_main,
                             &live) == 0) );

    net::DTlsConnector<> connector;
    net::DOpenResult     opened;
    std::string          held;

    connector.set_verify(false);

    const bool asked = ( (live.started)                                      &&
                         (connector.connect(live.host.local_endpoint(),
                                            opened) == net::DIoError::none)  &&
                         (internal::ask(*opened,
                                        "GET /hello HTTP/1.1\r\n"
                                        "Host: x\r\n\r\n")) );
    const internal::DReply got =
        (asked) ? internal::receive(*opened,
                                    held,
                                    false) : internal::DReply();

    opened.reset();
    live.host.stop();

    // only a started thread is joined
    if (live.started)
    {
        (void)::d_thread_join(live.thread,
                              D_NULLPTR);
    }

    (void)std::remove(cert.c_str());
    (void)std::remove(key.c_str());
    result = D_TESTS_NET_CHECK(( (got.complete)                     &&
                                 (got.status == "HTTP/1.1 200 OK")  &&
                                 (got.body == "hello")              &&
                                 (live.outcome == net::DIoError::none) ),
                               "https: a GET over TLS is served") && result;

    return result;
}
#endif  // D_INTERNAL_NET_HAS_INT64

/*
tests_server_spec
  The suite as DTest runs it: one block, a row for each test, in the order
they ran in.
*/
const struct dj_test_module_spec*
tests_server_spec()
{
    static const struct dj_test_case_spec ROWS[] =
    {
        D_TEST_CASE(tests_server_requests,
                    "requests"),
        D_TEST_CASE(tests_server_refusals,
                    "refusals"),
        D_TEST_CASE(tests_server_chunk_caps,
                    "chunk_caps"),
        D_TEST_CASE(tests_server_concurrency,
                    "concurrency"),
#if (D_INTERNAL_NET_HAS_INT64 == 1)
        D_TEST_CASE(tests_server_https,
                    "https"),
#endif  // D_INTERNAL_NET_HAS_INT64
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "server",
          "the HTTP server: requests, refusals, caps, concurrency, HTTPS",
          ROWS,
          sizeof(ROWS) / sizeof(ROWS[0]) }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "cpp_net_server",
        "net/server.hpp: the HTTP server",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0])
    };

    return &MODULE;
}

NS_END  // testing
NS_END  // djinterp
