/*******************************************************************************
* djinterp [cpp][net]                                             lmtp_tests.cpp
*
* Tests of the LMTP C++ facade, net/lmtp/lmtp.hpp.
*   A server runs on loopback TCP, or on a unix-domain socket, its accept
* loop on a thread of dmutex.h's, its handlers refusing some recipients at
* RCPT and some after the data, and recording the rest under a lock; the
* tests connect as clients and check each recipient's final reply against
* what the handlers did. A scripted connection hangs up partway through the
* final replies, for last_report(). None needs a server: the test against
* a real one is a program of its own, cpp_net_lmtp_live_tests, labelled
* needs-server (lmtp_live_tests.cpp).
*   The suite runs from C++98; connect() and the moves are checked from
* C++11. Link the SMTP kernel's C sources, smtp.cpp, lmtp.cpp,
* net_common.c, tcp.c, the TLS kernel and its OpenSSL-family engine,
* dmutex.c, sink_common.c and net's codec; and -lssl -lcrypto.
*
*
* path:      /tests/djinterp/modules/net/cpp/lmtp/lmtp_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.24
*                                                            revised: 2026.12.07
*******************************************************************************/
#include "./lmtp_tests.hpp"  // corresponding header

#if (D_INTERNAL_NET_HAS_INT64 == 1)

// std
#include <cstddef>  // std::size_t
#include <cstdio>   // std::snprintf
#include <cstring>  // std::memcpy
#include <ctime>    // std::time, std::clock
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../../../../../../inc/djinterp/c/filesys/file_dir.h"  // d_dir_entry_path
#include "../../../../../../inc/djinterp/c/filesys/file_stat.h"  // d_file_exists
#include "../../../../../../inc/djinterp/c/filesys/file_temp.h"  // d_dir_temp
#include "../../../../../../inc/djinterp/c/sync/dmutex.h"  // d_thread_create
#include "../../../../../../inc/djinterp/modules/net/env/tcp/env_tcp.h"  // D_ENV_TCP_HAS_UNIX
#if (D_MOVE_ENABLED == 1)
    // std
    #include <type_traits>  // std::is_same
#endif  // D_MOVE_ENABLED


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
namespace lmtp = ::djinterp::net::lmtp;
namespace smtp = ::djinterp::net::smtp;

NS_INTERNAL

    // DSeen
    //   struct: what on_deliver was shown, under a lock of its own, as the
    // handlers run on the sessions' threads: each recipient and its place,
    // in the order they were asked, and the message and greeting once.
    struct DSeen
    {
        /**
         * @brief Makes an empty record, its lock ready.
         */
        DSeen()
            : recipients(),
              places(),
              message(),
              client_domain()
        {
            (void)::d_mutex_init(&mutex);
        }

        /**
         * @brief Destroys the record's lock.
         */
        ~DSeen()
        {
            (void)::d_mutex_destroy(&mutex);
        }

        std::vector<std::string> recipients;
        std::vector<std::size_t> places;
        std::string              message;
        std::string              client_domain;
        dj_mutex_t               mutex;
    };

    // DRefuseRcpt
    //   struct: the RCPT handler: refuses a local part of "reject" with 550.
    struct DRefuseRcpt
    {
        /**
         * @brief Refuses a recipient whose local part is "reject".
         *
         * @param[in] _session    the session; unused.
         * @param[in] _recipient  the recipient.
         * @return 550 for "reject@..."; 0, to accept, otherwise.
         */
        unsigned int operator()(
            const lmtp::DSession& _session,
            const std::string&   _recipient
        ) const
        {
            (void)_session;

            return (_recipient.compare(0u,
                                       7u,
                                       "reject@") == 0) ? 550u : 0u;
        }
    };

    // DDeliver
    //   struct: the delivery handler: refuses a local part of "full" with 452,
    // as a mailbox over its quota would, and records the rest in its seen.
    struct DDeliver
    {
        /**
         * @brief Makes the delivery handler over a record.
         *
         * @param[in,out] _into  the record, borrowed.
         */
        explicit
        DDeliver(
            DSeen* _into
        )
            : into(_into)
        {}

        /**
         * @brief Refuses a recipient whose local part is "full", as a mailbox
         *        over its quota would, and records the rest.
         *
         * @param[in] _session    the session.
         * @param[in] _place      the recipient's place among the accepted ones.
         * @param[in] _recipient  the recipient.
         * @param[in] _message    the message.
         * @return 452 for "full@..."; 0, to deliver, otherwise.
         */
        unsigned int operator()(
            const lmtp::DSession& _session,
            std::size_t          _place,
            const std::string&   _recipient,
            re_std::string_view  _message
        ) const
        {
            // a full mailbox takes nothing
            if (_recipient.compare(0u,
                                   5u,
                                   "full@") == 0)
            {
                return 452u;
            }

            (void)::d_mutex_lock(&into->mutex);
            into->recipients.push_back(_recipient);
            into->places.push_back(_place);
            into->message       = std::string(_message.data(),
                                              _message.size());
            into->client_domain = _session.client_domain;
            (void)::d_mutex_unlock(&into->mutex);

            return 0u;
        }

        DSeen* into;
    };

    // DRunning
    //   struct: an LMTP server, its loop on a thread, and what the loop
    // returned.
    struct DRunning
    {
        /**
         * @brief Makes a server that has not run: no handlers, host or port.
         */
        DRunning()
            : handled(),
              host(D_NULLPTR),
              port(0u),
              outcome(false),
              thread(),
              started(false)
        {}

        DSeen          handled;
        lmtp::DServer* host;
        unsigned int   port;
        bool           outcome;
        dj_thread_t    thread;
        bool           started;
    };

    /**
     * @brief The accept loop's thread.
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
        DRunning* const         work   = static_cast<DRunning*>(_running);
        const lmtp::DVoidResult result = work->host->run();

        work->outcome = result.has_value();

        return D_THREAD_SUCCESS;
    }

    /**
     * @brief Runs a server with the test handlers, listening on 127.0.0.1 or,
     *        given a path, on a unix-domain socket, on a thread of its own;
     *        says whether it started.
     *
     * @param[in,out] _server  the running server.
     * @param[in]     _path    the socket's path; empty for TCP.
     * @return true when it started.
     */
    static
    bool
    start(
        DRunning&          _server,
        const std::string& _path
    )
    {
        lmtp::DServerOptions options;
        lmtp::DServerHandler handler;

        options.domain     = "lmtp.example";
        handler.on_rcpt    = DRefuseRcpt();
        handler.on_deliver = DDeliver(&_server.handled);
        _server.host       = new lmtp::DServer(options,
                                               handler);

        bool listening = false;

        // a port of the system's, or the socket's path
        if (_path.empty())
        {
            const lmtp::DPortResult bound = _server.host->listen("127.0.0.1",
                                                                 0u);

            _server.port = (bound.has_value()) ? *bound : 0u;
            listening    = bound.has_value();
        }
        else
        {
            listening = _server.host->listen_local(_path).has_value();
        }

        _server.started = ( (listening) &&
                            (::d_thread_create(&_server.thread,
                                               &run_main,
                                               &_server) == 0) );

        return _server.started;
    }

    /**
     * @brief Stops a running loop and joins its thread, then deletes the
     *        server.
     *
     * @param[in,out] _server  the running server.
     */
    static
    void
    finish(
        DRunning& _server
    )
    {
        // only a running loop is stopped and joined
        if (_server.started)
        {
            _server.host->stop();
            (void)::d_thread_join(_server.thread,
                                  D_NULLPTR);
        }

        delete _server.host;
        _server.host = D_NULLPTR;

        return;
    }

    /**
     * @brief An SMTP server's accept loop, on a thread.
     *
     * @param[in,out] _server  the SMTP server.
     * @return D_THREAD_SUCCESS.
     */
    static
    dj_thread_result_t
    smtp_main(
        void* _server
    )
    {
        (void)static_cast<smtp::DServer*>(_server)->run();

        return D_THREAD_SUCCESS;
    }

    /**
     * @brief A plain-text client to the running server, over TCP or, given a
     *        path, its socket.
     *
     * @param[in] _server  the running server.
     * @param[in] _path    the socket's path; empty for TCP.
     * @return the options.
     */
    static
    lmtp::DClientOptions
    options_for(
        const DRunning&    _server,
        const std::string& _path
    )
    {
        lmtp::DClientOptions options;

        options.host          = (_path.empty()) ? std::string("127.0.0.1")
                                                : _path;
        options.port          = _server.port;
        options.local         = (!_path.empty());
        options.mode          = lmtp::DSecurity::none;
        options.helo_domain   = "client.example";
        options.io_timeout_ms = 5000;

        return options;
    }

    /**
     * @brief An envelope from alice to bob, reject, full and carol.
     *
     * @return the envelope.
     */
    static
    lmtp::DEnvelope
    letter()
    {
        lmtp::DEnvelope envelope;

        envelope.sender = "alice@example.org";
        envelope.recipients.push_back("bob@example.com");
        envelope.recipients.push_back("reject@example.com");
        envelope.recipients.push_back("full@example.com");
        envelope.recipients.push_back("carol@example.com");

        return envelope;
    }

    static const char* const BODY =
        "Subject: lmtp\r\n\r\n.dot\r\nend\r\n";

    /**
     * @brief Whether a send's report and the server's records agree with the
     *        handlers: bob and carol delivered, reject refused at RCPT and
     *        given no final reply, full refused after the data, and each
     *        delivery asked with its place among the accepted recipients.
     *
     * @param[in]     _report  the send's report.
     * @param[in,out] _seen    the server's records.
     * @return true when they agree.
     */
    static
    bool
    delivered(
        const lmtp::DSendReport& _report,
        DSeen&                   _seen
    )
    {
        (void)::d_mutex_lock(&_seen.mutex);

        const bool records = ( (_seen.recipients.size() == 2u)               &&
                               (_seen.recipients[0] == "bob@example.com")    &&
                               (_seen.recipients[1] == "carol@example.com")  &&
                               (_seen.places[0] == 0u)                       &&
                               (_seen.places[1] == 2u)                       &&
                               (_seen.message ==
                                "Subject: lmtp\r\n\r\n.dot\r\nend\r\n")      &&
                               (_seen.client_domain == "client.example") );

        (void)::d_mutex_unlock(&_seen.mutex);

        return ( (records)                                   &&
                 (_report.accepted == 3u)                    &&
                 (_report.delivered == 2u)                   &&
                 (_report.recipients.size() == 4u)           &&
                 (_report.deliveries.size() == 4u)           &&
                 (_report.recipients[1].code == 550u)        &&
                 (_report.deliveries[0].code == 250u)        &&
                 (_report.deliveries[1].code == 0u)          &&
                 (_report.deliveries[2].code == 452u)        &&
                 (_report.deliveries[2].address ==
                  "full@example.com")                        &&
                 (_report.deliveries[3].code == 250u)        &&
                 (_report.deliveries[3].status.to_string() ==
                  "2.0.0") );
    }

    /**
     * @brief One client session against a running server: open, send the
     *        letter, quit; whether every step and the report held.
     *
     * @param[in,out] _server   the running server.
     * @param[in]     _path     the socket's path; empty for TCP.
     * @param[in]     _message  the message sent.
     * @return true when every step and the report held.
     */
    static
    bool
    round(
        DRunning&          _server,
        const std::string& _path,
        const char*        _message
    )
    {
        lmtp::DClient            session;
        const lmtp::DVoidResult opened = session.open(options_for(_server,
                                                                  _path));

        // without a session there is nothing more to check
        if (!opened.has_value())
        {
            return D_TESTS_NET_CHECK(false,
                                     _message);
        }

        const lmtp::DReportResult sent = session.send(letter(),
                                                      BODY);
        const lmtp::DReplyResult  bye  = session.quit();

        return D_TESTS_NET_CHECK( (sent.has_value()) &&
                                  (bye.has_value())  &&
                                  (delivered(*sent,
                                             _server.handled)),
                                  _message);
    }

    /**
     * @brief Whether a path names anything, a socket included.
     *
     * @param[in] _path  the path.
     * @return true when it names anything.
     */
    static
    bool
    exists(
        const std::string& _path
    )
    {
        return (::d_file_exists(_path.c_str()) != 0);
    }

    /**
     * @brief A unix-domain socket's path in the directory c/filesys gives for
     *        temporary files, made unlikely to be another run's; empty when it
     *        does not fit a socket's address.
     *
     * @return the path; empty when it does not fit.
     */
    static
    std::string
    socket_path()
    {
        char base[160] = { 0 };
        char name[48]  = { 0 };
        char path[104] = { 0 };

        (void)std::snprintf(name,
                            sizeof(name),
                            "d_lmtp_cpp_%lx_%lx.sock",
                            static_cast<unsigned long>(std::time(D_NULLPTR)),
                            static_cast<unsigned long>(std::clock()));

        // the temporary directory, then the name in it
        return ( (::d_dir_temp(base,
                               sizeof(base)) != D_NULLPTR) &&
                 (::d_dir_entry_path(path,
                                     sizeof(path),
                                     base,
                                     name) != D_NULLPTR) )
                   ? std::string(path)
                   : std::string();
    }

    // DScriptConnection
    //   class: a net::DConnection that plays a scripted server and records
    // what the client wrote; reading past the script is the end of the
    // stream, as a server that hangs up.
    class DScriptConnection : public net::DConnection
    {
    public:
        /**
         * @brief Makes a connection that plays a script and records what is
         *        written.
         *
         * @param[in]     _script   what the server says, in order.
         * @param[in,out] _written  the string what the client writes goes to,
         *                          borrowed.
         */
        DScriptConnection(
            const std::string& _script,
            std::string*       _written
        )
            : net::DConnection(),
              m_script(_script),
              m_position(0u),
              m_written(_written),
              m_closed(false)
        {}

        /**
         * @brief Reads the next part of the script.
         *
         * @param[out] _buffer  receives the bytes.
         * @param[in]  _size    the buffer's size, in bytes.
         * @return the bytes read; none at the end of the script, the end of the
         *         stream.
         */
        net::DIoResult read(
            void*       _buffer,
            std::size_t _size
        ) D_OVERRIDE
        {
            const std::size_t left  = m_script.size() - m_position;
            const std::size_t count = (left < _size) ? left : _size;

            // the script's end is the stream's, with nothing to copy
            if (count > 0u)
            {
                std::memcpy(_buffer,
                            m_script.data() + m_position,
                            count);
            }

            m_position += count;

            return net::DIoResult(count,
                                  net::DIoError::none);
        }

        /**
         * @brief Records what the client writes.
         *
         * @param[in] _data  the bytes.
         * @param[in] _size  how many.
         * @return all of them written, with no error.
         */
        net::DIoResult write(
            const void* _data,
            std::size_t _size
        ) D_OVERRIDE
        {
            m_written->append(static_cast<const char*>(_data),
                              _size);

            return net::DIoResult(_size,
                                  net::DIoError::none);
        }

        /**
         * @brief Whether the connection is open.
         *
         * @return true until it is closed.
         */
        bool is_open() const D_OVERRIDE
        {
            return !m_closed;
        }

        /**
         * @brief Closes the connection.
         */
        void close() D_OVERRIDE
        {
            m_closed = true;

            return;
        }

    private:
        std::string  m_script;
        std::size_t  m_position;
        std::string* m_written;
        bool         m_closed;
    };

NS_END  // internal

/*
tests_lmtp_vocabulary
  Tests the following:
  - LMTP's options default to its dialect: no port, STARTTLS where
    offered; SMTP's still default to SMTP's
  - attach and server options are LMTP's too
  - the names LMTP shares are SMTP's own types (checked from C++11)
*/
bool
tests_lmtp_vocabulary()
{
    const lmtp::DClientOptions client;
    const lmtp::DAttachOptions attach;
    const lmtp::DServerOptions server;
    const smtp::DClientOptions plain;
    bool                       result = true;

    result = D_TESTS_NET_CHECK( (client.dialect == lmtp::DDialect::lmtp) &&
                                (client.port == 0u)                     &&
                                (client.mode ==
                                 lmtp::DSecurity::starttls_optional)     &&
                                (!client.local),
                                "LMTP's client options default to LMTP's") &&
             result;
    result = D_TESTS_NET_CHECK( (attach.dialect == lmtp::DDialect::lmtp) &&
                                (server.dialect == lmtp::DDialect::lmtp) &&
                                (plain.dialect == smtp::DDialect::smtp),
                                "attach and server options are LMTP's; SMTP's "
                                "stay SMTP's") && result;
    result = D_TESTS_NET_CHECK( (static_cast<int>(lmtp::DDialect::lmtp) ==
                                 static_cast<int>(D_SMTP_DIALECT_LMTP)) &&
                                (static_cast<int>(lmtp::DDialect::smtp) ==
                                 static_cast<int>(D_SMTP_DIALECT_SMTP)),
                                "the dialects are the kernel's") && result;
#if (D_MOVE_ENABLED == 1)
    result = D_TESTS_NET_CHECK( (std::is_same<lmtp::DSendReport,
                                              smtp::DSendReport>::value) &&
                                (std::is_same<lmtp::DFailure,
                                              smtp::DFailure>::value)     &&
                                (std::is_same<lmtp::DResult<int>,
                                              smtp::DResult<int> >::value),
                                "LMTP's vocabulary is SMTP's") && result;
#endif  // D_MOVE_ENABLED

    return result;
}

/*
tests_lmtp_loopback
  Tests the following:
  - an LMTP client and server over loopback TCP: each accepted recipient
    gets its own final reply, in order; one refused at RCPT gets none
  - on_deliver is asked once for each accepted recipient, with its place
    among them, and sees the message unstuffed
  - lmtp::send() delivers in one call, as smtp::send() does
*/
bool
tests_lmtp_loopback()
{
    internal::DRunning server;
    bool              result = D_TESTS_NET_CHECK(internal::start(server,
                                                                 ""),
                                                 "a loopback LMTP server");

    // with no server there is nothing to connect to
    if (!result)
    {
        internal::finish(server);

        return false;
    }

    result = internal::round(server,
                             "",
                             "each recipient's final reply crosses "
                             "loopback") && result;

    lmtp::DEnvelope one;

    one.sender = "alice@example.org";
    one.recipients.push_back("dave@example.com");

    const lmtp::DReportResult once = lmtp::send(
                                         internal::options_for(server,
                                                               ""),
                                         lmtp::DCredentials(),
                                         one,
                                         "Subject: once\r\n\r\nx\r\n");

    result = D_TESTS_NET_CHECK( (once.has_value())                 &&
                                (once->delivered == 1u)            &&
                                (once->deliveries.size() == 1u)    &&
                                (once->deliveries[0].code == 250u),
                                "lmtp::send() delivers in one call") && result;
    internal::finish(server);

    return ( (D_TESTS_NET_CHECK(server.outcome,
                                "the accept loop ends cleanly")) &&
             (result) );
}

/*
tests_lmtp_local
  Tests the following:
  - listen_local() serves LMTP on a unix-domain socket, and a client whose
    options are `local` reaches it by path
  - a server already listening is refused another listener, and an
    empty path is refused; the path is gone once the server is
*/
bool
tests_lmtp_local()
{
#if (D_ENV_TCP_HAS_UNIX == 1)
    const std::string path = internal::socket_path();

    // a path that cannot fit, or no sockets: nothing to test
    if ( (path.empty()) ||
         (!::d_tcp_available()) )
    {
        D_TEST_SKIP("no socket path, or no TCP backend");
    }

    internal::DRunning server;
    bool              result = D_TESTS_NET_CHECK(internal::start(server,
                                                                 path),
                                                 "an LMTP server on a "
                                                 "unix-domain socket");

    // with no server there is nothing to connect to
    if (!result)
    {
        internal::finish(server);

        return false;
    }

    result = internal::round(server,
                             path,
                             "each recipient's final reply crosses the "
                             "socket") && result;

    const lmtp::DServerOptions options;
    lmtp::DServer               other(options,
                                      lmtp::DServerHandler());
    const lmtp::DVoidResult    twice = server.host->listen_local(path);
    const lmtp::DVoidResult    empty = other.listen_local("");

    result = D_TESTS_NET_CHECK( (!twice.has_value())                         &&
                                (twice.error().code == lmtp::DError::state)   &&
                                (!empty.has_value())                         &&
                                (empty.error().code ==
                                 lmtp::DError::invalid_argument),
                                "listening twice, and on no path, are "
                                "refused") && result;
    internal::finish(server);
    result = D_TESTS_NET_CHECK(!internal::exists(path),
                               "the socket's path goes with the server") &&
             result;

    return ( (D_TESTS_NET_CHECK(server.outcome,
                                "the accept loop ends cleanly")) &&
             (result) );
#else
    D_TEST_SKIP("no unix-domain sockets here");
#endif  // D_ENV_TCP_HAS_UNIX
}

/*
tests_lmtp_held
  Tests the following:
  - options whose dialect was set to SMTP's still open an LMTP session:
    the LMTP server, which refuses EHLO, accepts the client's LHLO
  - over TCP, port 25 and no port are refused before connecting
  - an LMTP client against an SMTP server: LHLO refused with 500, and the
    open fails, rejected
*/
bool
tests_lmtp_held()
{
    internal::DRunning server;
    bool              result = D_TESTS_NET_CHECK(internal::start(server,
                                                                 ""),
                                                 "a loopback LMTP server");

    // with no server there is nothing to connect to
    if (!result)
    {
        internal::finish(server);

        return false;
    }

    lmtp::DClientOptions    swapped = internal::options_for(server,
                                                            "");
    lmtp::DClient            session;

    swapped.dialect = smtp::DDialect::smtp;
    swapped.mode    = lmtp::DSecurity::starttls_optional;

    const lmtp::DVoidResult opened = session.open(swapped);
    const lmtp::DReplyResult bye   = session.quit();

    result = D_TESTS_NET_CHECK( (opened.has_value()) &&
                                (bye.has_value()),
                                "the dialect is LMTP's whatever the options "
                                "say") && result;
    internal::finish(server);

    lmtp::DClientOptions    smtp_port = internal::options_for(server,
                                                              "");
    lmtp::DClientOptions    no_port   = internal::options_for(server,
                                                              "");

    smtp_port.port = 25u;
    no_port.port   = 0u;

    lmtp::DClient           refused;
    const lmtp::DVoidResult on_25   = refused.open(smtp_port);
    const lmtp::DVoidResult on_none = refused.open(no_port);

    result = D_TESTS_NET_CHECK( (!on_25.has_value())                         &&
                                (on_25.error().code ==
                                 lmtp::DError::invalid_argument)              &&
                                (!on_none.has_value())                       &&
                                (on_none.error().code ==
                                 lmtp::DError::invalid_argument),
                                "port 25 and no port are refused over TCP") &&
             result;

    // an SMTP server, which knows no LHLO
    const smtp::DServerOptions plain;
    smtp::DServer              smtp_server(plain,
                                           smtp::DServerHandler());
    const smtp::DPortResult    bound   = smtp_server.listen("127.0.0.1",
                                                            0u);
    dj_thread_t                thread  = dj_thread_t();
    const bool                 looping = ( (bound.has_value()) &&
                                           (::d_thread_create(
                                                  &thread,
                                                  &internal::smtp_main,
                                                  &smtp_server) == 0) );

    if (looping)
    {
        lmtp::DClientOptions    to_smtp = internal::options_for(server,
                                                                "");
        lmtp::DClient            stranger;

        to_smtp.port = *bound;

        const lmtp::DVoidResult met = stranger.open(to_smtp);

        result = D_TESTS_NET_CHECK( (!met.has_value())                     &&
                                    (met.error().code ==
                                     lmtp::DError::rejected)                &&
                                    (met.error().server_reply.code == 500u),
                                    "an SMTP server refuses LHLO, and the "
                                    "open fails") && result;
        smtp_server.stop();
        (void)::d_thread_join(thread,
                              D_NULLPTR);
    }

    return ( (D_TESTS_NET_CHECK(looping,
                                "an SMTP server to try")) &&
             (result) );
}

/*
tests_lmtp_hang_up
  Tests the following:
  - over a scripted connection, open() says LHLO, and send pipelines the
    transaction
  - a server that hangs up after the first of two final replies: send()
    fails, closed, and last_report() keeps the reply that came and 0 for
    the other, a temporary failure (RFC 2033 section 5)
  - the report outlives close(), as last_reply() does
*/
bool
tests_lmtp_hang_up()
{
    const std::string script =
        "220 lmtp.example LMTP\r\n"
        "250-lmtp.example\r\n250-PIPELINING\r\n250 ENHANCEDSTATUSCODES\r\n"
        "250 2.1.0 OK\r\n250 2.1.5 OK\r\n250 2.1.5 OK\r\n"
        "354 Go ahead\r\n"
        "250 2.0.0 <bob@example.com> Saved\r\n";
    std::string          written;
    lmtp::DAttachOptions options;
    lmtp::DClient        session;

    options.helo_domain = "c.example";

    const lmtp::DVoidResult opened =
        session.open(new internal::DScriptConnection(script,
                                                     &written),
                     options);

    // without a session there is nothing more to check
    if (!D_TESTS_NET_CHECK(opened.has_value(),
                           "open() reads the greeting and says LHLO"))
    {
        return false;
    }

    lmtp::DEnvelope envelope;

    envelope.sender = "alice@example.org";
    envelope.recipients.push_back("bob@example.com");
    envelope.recipients.push_back("carol@example.com");

    const lmtp::DReportResult sent   = session.send(envelope,
                                                    "x");
    const lmtp::DSendReport   report = session.last_report();
    bool                      result = true;

    result = D_TESTS_NET_CHECK( (written.compare(0u,
                                                 16u,
                                                 "LHLO c.example\r\n") == 0) &&
                                (written.find(
                                             "MAIL FROM:<alice@example.org>\r\n"
                                             "RCPT TO:<bob@example.com>\r\n"
                                             "RCPT TO:<carol@example.com>\r\n"
                                             "DATA\r\n") != std::string::npos),
                                "LHLO, then one pipelined batch") && result;
    result = D_TESTS_NET_CHECK( (!sent.has_value())                        &&
                                (sent.error().code == lmtp::DError::closed) &&
                                (report.accepted == 2u)                    &&
                                (report.delivered == 1u)                   &&
                                (report.deliveries.size() == 2u)           &&
                                (report.deliveries[0].code == 250u)        &&
                                (report.deliveries[0].address ==
                                 "bob@example.com")                        &&
                                (report.deliveries[1].code == 0u)          &&
                                (report.data_code == 250u),
                                "the reply that came is kept, "
                                "the other is 0") &&
             result;
    session.close();

    return ( (D_TESTS_NET_CHECK( (!session.is_open()) &&
                                 (session.last_report().delivered == 1u),
                                 "the report outlives the session, as the last "
                                 "reply does")) &&
             (result) );
}

#if (D_MOVE_ENABLED == 1)
/*
tests_lmtp_moves
  Tests the following:
  - connect() returns an open LMTP client, which moves with its session
  - a moved-from client is closed; the moved-to one delivers
*/
bool
tests_lmtp_moves()
{
    internal::DRunning server;
    bool              result = D_TESTS_NET_CHECK(internal::start(server,
                                                                 ""),
                                                 "a loopback LMTP server");

    // with no server there is nothing to connect to
    if (!result)
    {
        internal::finish(server);

        return false;
    }

    lmtp::DResult<lmtp::DClient> made = lmtp::DClient::connect(
                                            internal::options_for(server,
                                                                  ""));

    result = D_TESTS_NET_CHECK(made.has_value(),
                               "connect() returns an open client") && result;

    // the rest needs the client
    if (made.has_value())
    {
        lmtp::DClient moved(static_cast<lmtp::DClient&&>(*made));
        lmtp::DClient assigned;

        assigned = static_cast<lmtp::DClient&&>(moved);

        const lmtp::DReportResult sent = assigned.send(internal::letter(),
                                                       internal::BODY);

        result = D_TESTS_NET_CHECK( (!made->is_open())   &&
                                    (!moved.is_open())   &&
                                    (sent.has_value())   &&
                                    (sent->delivered == 2u),
                                    "the session moves, and delivers") &&
                 result;
        (void)assigned.quit();
    }

    internal::finish(server);

    return result;
}
#endif  // D_MOVE_ENABLED

/*
tests_lmtp_spec
  The suite as DTest runs it: one block, a row for each test, in the order
they ran in.
*/
const struct dj_test_module_spec*
tests_lmtp_spec()
{
    static const struct dj_test_case_spec ROWS[] =
    {
        D_TEST_CASE(tests_lmtp_vocabulary,
                    "vocabulary"),
        D_TEST_CASE(tests_lmtp_loopback,
                    "loopback"),
        D_TEST_CASE(tests_lmtp_local,
                    "unix-domain"),
        D_TEST_CASE(tests_lmtp_held,
                    "held to LMTP"),
        D_TEST_CASE(tests_lmtp_hang_up,
                    "hung up on"),
#if (D_MOVE_ENABLED == 1)
        D_TEST_CASE(tests_lmtp_moves,
                    "moves"),
#endif  // D_MOVE_ENABLED
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "lmtp",
          "the LMTP facade, over loopback and a unix-domain socket",
          ROWS,
          sizeof(ROWS) / sizeof(ROWS[0]) }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "cpp_net_lmtp",
        "net/lmtp/lmtp.hpp: the LMTP facade",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0])
    };

    return &MODULE;
}

NS_END  // testing
NS_END  // djinterp

#endif  // D_INTERNAL_NET_HAS_INT64
