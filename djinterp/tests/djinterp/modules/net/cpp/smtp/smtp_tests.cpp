/*******************************************************************************
* djinterp [net]                                                  smtp_tests.cpp
*
* Tests of the SMTP C++ facade, net/smtp/smtp.hpp.
*   A server runs on a loopback port, its accept loop on a thread of
* dmutex.h's, its handlers recording what they are shown; the tests connect
* as clients, plain, over STARTTLS, in TLS from the first byte, or over a
* net::DConnection of their own, which STARTTLS secures as well, and
* deliver. Two tests need no server: kernel values lifted into the
* facade's, and a session over a scripted connection. Those two and the
* STARTTLS test are the facade's first suite's (2026.09.26), carried to the
* C++98 facade. The TLS tests take their certificates from net_tests_pki.c,
* made once for the run, and are skipped without the OpenSSL-family
* engine.
*   The suite runs from C++98: clients open in place at every level, and the
* static connect and attach, the result alias and the moves are checked from
* C++11. Link the SMTP kernel's C sources, smtp.cpp, net_common.c, tcp.c,
* the TLS kernel and its OpenSSL-family engine, dmutex.c, sink_common.c,
* net's codec, and tests/djinterp/modules/net/c/net_tests_pki.c; and -lssl
* -lcrypto.
*
*
* requires:  C++98 <--> C++20
* path:      /tests/djinterp/modules/net/cpp/smtp/smtp_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.04
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./smtp_tests.hpp"  // corresponding header

#if (D_INTERNAL_NET_HAS_INT64 == 1)

// std
#include <cstddef>  // std::size_t
#include <cstdio>   // std::remove
#include <cstring>  // std::memcpy
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../../../../../../inc/djinterp/c/sync/dmutex.h"  // d_thread_create
#include "../../../../../../inc/djinterp/modules/net/c/tls/tls_openssl.h"  // the engine
#include "../../../../../../inc/djinterp/modules/net/cpp/tcp/tcp.hpp"  // DTcpConnector
#include "../../c/net_tests_pki.h"                         // certificates
#if (D_MOVE_ENABLED == 1)
    // std
    #include <memory>   // std::unique_ptr
    #include <utility>  // std::move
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
namespace smtp = ::djinterp::net::smtp;

NS_INTERNAL

    // DSeen
    //   struct: what the handlers were shown, under a lock of its own, as
    // they run on the sessions' threads.
    struct DSeen
    {
        /**
         * @brief Makes an empty record, its lock ready.
         */
        DSeen()
            : sender(),
              recipients(),
              message(),
              user()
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

        std::string              sender;
        std::vector<std::string> recipients;
        std::string              message;
        std::string              user;
        dj_mutex_t               mutex;
    };

    // DRecordMail
    //   struct: the MAIL handler: records the sender in its seen.
    struct DRecordMail
    {
        /**
         * @brief Records the sender.
         *
         * @param[in] _session  the session; unused.
         * @param[in] _sender   the sender.
         * @return 0, to accept.
         */
        unsigned int operator()(
            const smtp::DSession& _session,
            const std::string&   _sender
        ) const
        {
            (void)_session;
            (void)::d_mutex_lock(&into->mutex);
            into->sender = _sender;
            (void)::d_mutex_unlock(&into->mutex);

            return 0u;
        }

        DSeen* into;
    };

    // DRecordRcpt
    //   struct: the RCPT handler: refuses a recipient at refused.example with
    // 550, and records the rest in its seen.
    struct DRecordRcpt
    {
        /**
         * @brief Refuses a recipient at refused.example, and records the rest.
         *
         * @param[in] _session    the session; unused.
         * @param[in] _recipient  the recipient.
         * @return 550 for refused.example; 0, to accept, otherwise.
         */
        unsigned int operator()(
            const smtp::DSession& _session,
            const std::string&   _recipient
        ) const
        {
            (void)_session;

            // the refused domain is refused
            if (_recipient.find("@refused.example") != std::string::npos)
            {
                return 550u;
            }

            (void)::d_mutex_lock(&into->mutex);
            into->recipients.push_back(_recipient);
            (void)::d_mutex_unlock(&into->mutex);

            return 0u;
        }

        DSeen* into;
    };

    // DRecordMessage
    //   struct: the message handler: records the message, and the session's
    // user, in its seen.
    struct DRecordMessage
    {
        /**
         * @brief Records the message and the session's user.
         *
         * @param[in] _session  the session.
         * @param[in] _message  the message.
         * @return 0, to accept.
         */
        unsigned int operator()(
            const smtp::DSession& _session,
            re_std::string_view  _message
        ) const
        {
            (void)::d_mutex_lock(&into->mutex);
            into->message.assign(_message.data(),
                                 _message.size());
            into->user = _session.user;
            (void)::d_mutex_unlock(&into->mutex);

            return 0u;
        }

        DSeen* into;
    };

    // DRecordAuth
    //   struct: the AUTH handler: only alice's secret authenticates.
    struct DRecordAuth
    {
        /**
         * @brief Authenticates alice's secret alone.
         *
         * @param[in] _user    the user.
         * @param[in] _secret  the secret.
         * @return true for alice's secret; false otherwise.
         */
        bool operator()(
            const std::string& _user,
            const std::string& _secret
        ) const
        {
            return ( (_user == "alice") &&
                     (_secret == "secret") );
        }
    };

    // DRunning
    //   struct: a server on loopback, its loop on a thread, what the loop
    // returned, and the sessions still active once it had.
    struct DRunning
    {
        /**
         * @brief Makes a server that has not run: no handlers, host or port, no
         *        sessions left.
         */
        DRunning()
            : handled(),
              host(D_NULLPTR),
              port(0u),
              outcome(false),
              remaining(0u),
              thread(),
              started(false)
        {}

        DSeen          handled;
        smtp::DServer* host;
        unsigned int   port;
        bool           outcome;
        std::size_t    remaining;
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
        const smtp::DVoidResult result = work->host->run();

        work->outcome = result.has_value();

        return D_THREAD_SUCCESS;
    }

    /**
     * @brief A plain-text client to the running server.
     *
     * @param[in] _server  the running server.
     * @return the options.
     */
    static
    smtp::DClientOptions
    options_for(
        const DRunning& _server
    )
    {
        smtp::DClientOptions options;

        options.host                = "127.0.0.1";
        options.port                = _server.port;
        options.mode                = smtp::DSecurity::none;
        options.helo_domain         = "client.example";
        options.allow_insecure_auth = true;
        options.io_timeout_ms       = 5000;

        return options;
    }

    /**
     * @brief Runs a server with the recording handlers under `_options`,
     *        listening on 127.0.0.1, on a thread of its own; says whether it
     *        started.
     *
     * @param[in,out] _server   the running server.
     * @param[in]     _options  the server's options.
     * @return true when it started.
     */
    static
    bool
    start(
        DRunning&                   _server,
        const smtp::DServerOptions& _options
    )
    {
        smtp::DServerHandler handler;

        handler.on_mail    = DRecordMail();
        handler.on_rcpt    = DRecordRcpt();
        handler.on_message = DRecordMessage();
        handler.on_auth    = DRecordAuth();

        // the handlers record into the server's own `seen`
        handler.on_mail.target<DRecordMail>()->into       = &_server.handled;
        handler.on_rcpt.target<DRecordRcpt>()->into       = &_server.handled;
        handler.on_message.target<DRecordMessage>()->into = &_server.handled;

        _server.host = new smtp::DServer(_options,
                                         handler);

        const smtp::DPortResult bound = _server.host->listen("127.0.0.1",
                                                             0u);

        _server.port    = (bound.has_value()) ? *bound : 0u;
        _server.started = ( (bound.has_value()) &&
                            (::d_thread_create(&_server.thread,
                                               &run_main,
                                               &_server) == 0) );

        return _server.started;
    }

    /**
     * @brief Starts a server under the usual options: the domain
     *        server.example, plain, allowing AUTH in the clear.
     *
     * @param[in,out] _server  the running server.
     * @return true when it started.
     */
    static
    bool
    start(
        DRunning& _server
    )
    {
        smtp::DServerOptions options;

        options.domain              = "server.example";
        options.allow_insecure_auth = true;

        return start(_server,
                     options);
    }

    /**
     * @brief Stops a running loop, joins its thread and counts the sessions it
     *        left active; then deletes the server.
     *
     * @param[in,out] _server  the running server.
     */
    static
    void
    finish(
        DRunning& _server
    )
    {
        // only a running loop is stopped, joined, and asked what it left
        if (_server.started)
        {
            _server.host->stop();
            (void)::d_thread_join(_server.thread,
                                  D_NULLPTR);
            _server.remaining = _server.host->active_sessions();
        }

        delete _server.host;
        _server.host = D_NULLPTR;

        return;
    }

    /**
     * @brief An envelope from alice to two recipients, one of them at the
     *        refused domain when asked.
     *
     * @param[in] _with_refused  whether one recipient is at the refused domain.
     * @return the envelope.
     */
    static
    smtp::DEnvelope
    letter(
        bool _with_refused
    )
    {
        smtp::DEnvelope envelope;

        envelope.sender = "alice@client.example";
        envelope.recipients.push_back("bob@server.example");
        envelope.recipients.push_back((_with_refused)
                                      ? "eve@refused.example"
                                      : "carol@server.example");

        return envelope;
    }

    // BODY
    //   constant: the message the tests send.
    static const char* const BODY =
        "Subject: hello\r\n\r\nA message from the C++ facade.\r\n";

    // DCertificates
    //   struct: the run's certificates, and whether they were made: 0 not
    // yet tried, 1 made, 2 not to be had.
    struct DCertificates
    {
        ::dj_tests_net_pki files;
        int                state;
    };

    /**
     * @brief The one record of the run's certificates.
     *
     * @return the record.
     */
    static
    DCertificates&
    run_certificates() D_NOEXCEPT
    {
        static DCertificates instance;

        return instance;
    }

    /**
     * @brief The run's certificates, made the first time a test asks for them;
     *        null without the engine, or when they cannot be made.
     *
     * @return the certificates; NULL without the engine, or when they cannot be
     *         made.
     */
    static
    const ::dj_tests_net_pki*
    pki() D_NOEXCEPT
    {
        DCertificates& run = run_certificates();

        // the first ask makes them, or finds they cannot be made
        if (run.state == 0)
        {
            run.state = ( (::d_tls_engine_openssl() != D_NULLPTR) &&
                          (::d_tests_net_pki_make(&run.files)) ) ? 1 : 2;
        }

        return (run.state == 1) ? &run.files : D_NULLPTR;
    }

    /**
     * @brief Removes the run's certificates when they were made; pki answers
     *        null from then on.
     */
    static
    void
    drop_pki() D_NOEXCEPT
    {
        DCertificates& run = run_certificates();

        // only certificates made are removed
        if (run.state == 1)
        {
            ::d_tests_net_pki_remove(&run.files);
        }

        run.state = 2;

        return;
    }

    /**
     * @brief Options for a server presenting the run's certificate, requiring
     *        TLS and AUTH, implicitly or by STARTTLS.
     *
     * @param[in] _files     the run's certificates.
     * @param[in] _implicit  true for implicit TLS; false for STARTTLS.
     * @return the options.
     */
    static
    smtp::DServerOptions
    tls_server(
        const ::dj_tests_net_pki* _files,
        bool                      _implicit
    )
    {
        smtp::DServerOptions options;

        options.domain               = "mail.example.com";
        options.tls.certificate_file = _files->server_cert;
        options.tls.private_key_file = _files->server_key;
        options.implicit_tls         = _implicit;
        options.require_tls          = true;
        options.require_auth         = true;
        options.io_timeout_ms        = 10000;

        return options;
    }

    /**
     * @brief Options for a client of `_server` trusting the run's CA alone, by
     *        `_mode`, checking the certificate against `_name` - the host, when
     *        empty.
     *
     * @param[in] _server  the server.
     * @param[in] _files   the run's certificates.
     * @param[in] _mode    the security mode.
     * @param[in] _name    the name the certificate is checked against; the host
     *                     when it is empty.
     * @return the options.
     */
    static
    smtp::DClientOptions
    tls_client(
        const DRunning&           _server,
        const ::dj_tests_net_pki* _files,
        smtp::DSecurity::value    _mode,
        const std::string&        _name
    )
    {
        smtp::DClientOptions options;

        options.host            = "127.0.0.1";
        options.port            = _server.port;
        options.mode            = _mode;
        options.tls.ca_file     = _files->ca;
        options.tls.server_name = _name;
        options.helo_domain     = "client.example";
        options.io_timeout_ms   = 10000;

        return options;
    }

    /**
     * @brief The credentials the handlers accept.
     *
     * @return the credentials.
     */
    static
    smtp::DCredentials
    alice()
    {
        smtp::DCredentials credentials;

        credentials.user   = "alice";
        credentials.secret = "secret";
        credentials.method = smtp::DMechanism::automatic;

        return credentials;
    }

    // DScriptConnection
    //   class: a net::DConnection that plays a scripted server and records
    // what the client wrote, and whether it was closed; reading past the
    // script is the end of the stream.
    class DScriptConnection : public net::DConnection
    {
    public:
        /**
         * @brief Makes a connection that plays a script and records what is
         *        written and whether it was closed.
         *
         * @param[in]     _script   what the server says, in order.
         * @param[in,out] _written  the string what the client writes goes to,
         *                          borrowed.
         * @param[in,out] _closed   set when the connection is closed, borrowed.
         */
        DScriptConnection(
            const std::string& _script,
            std::string*       _written,
            bool*              _closed
        )
            : net::DConnection(),
              m_script(_script),
              m_position(0u),
              m_written(_written),
              m_closed(_closed)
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
            return !*m_closed;
        }

        /**
         * @brief Closes the connection, and says so through the flag it was
         *        given.
         */
        void close() D_OVERRIDE
        {
            *m_closed = true;

            return;
        }

    private:
        std::string  m_script;
        std::size_t  m_position;
        std::string* m_written;
        bool*        m_closed;
    };

NS_END  // internal

/*
tests_smtp_vocabulary
  Tests the following:
  - each enumerator is the kernel's value, and an error has a name
  - a default status is absent, and a kernel status prints as x.y.z
  - a reply's class follows its first digit
  - to_net is d_smtp_error_to_net, error for error
*/
bool
tests_smtp_vocabulary()
{
    ::dj_smtp_status raw    = ::dj_smtp_status();
    bool             mapped = true;
    bool             result = true;

    // each error through the C++ face and the C one
    for (int i = 0; i <= static_cast<int>(D_SMTP_ERROR_INSECURE); ++i)
    {
        const ::dj_smtp_error error = static_cast< ::dj_smtp_error>(i);

        mapped = ( (mapped) &&
                   (net::to_c(smtp::to_net(static_cast<smtp::DError::value>(
                        i))) ==
                    ::d_smtp_error_to_net(error)) );
    }

    raw.status_class = 5u;
    raw.subject      = 1u;
    raw.detail       = 1u;

    smtp::DReply ok;

    ok.code = 250u;
    result  = D_TESTS_NET_CHECK( (static_cast<int>(smtp::DError::timed_out) ==
                                  D_SMTP_ERROR_TIMED_OUT)    &&
                                 (static_cast<int>(smtp::DSecurity::starttls) ==
                                  D_SMTP_SECURITY_STARTTLS)  &&
                                 (smtp::to_string(smtp::DError::none) !=
                                  D_NULLPTR),
                                 "the enumerators are the kernel's") && result;
    result  = D_TESTS_NET_CHECK( (!smtp::DStatus().present()) &&
                                 (smtp::DStatus(raw).to_string() == "5.1.1"),
                                 "statuses print as x.y.z") && result;
    result  = D_TESTS_NET_CHECK( (ok.positive())    &&
                                 (!ok.transient())  &&
                                 (!ok.permanent()),
                                 "a 250 is positive") && result;
    result  = D_TESTS_NET_CHECK(mapped,
                                "errors map onto DIoError as onto dj_net_error")
              && result;

    return result;
}

/*
tests_smtp_lifting
  Tests the following:
  - a kernel reply lifts to owned lines, text, status and class
  - kernel capabilities answer by scoped enumerator
  - an error's name is the kernel's own
*/
bool
tests_smtp_lifting()
{
    ::dj_smtp_reply        raw     = ::dj_smtp_reply();
    ::dj_smtp_capabilities offered = ::dj_smtp_capabilities();
    bool                   result  = true;

    ::d_smtp_reply_clear(&raw);
    (void)::d_smtp_reply_feed(&raw,
                              "250-2.1.0 first",
                              15u);
    (void)::d_smtp_reply_feed(&raw,
                              "250 second",
                              10u);

    const smtp::DReply lifted(raw);

    result = D_TESTS_NET_CHECK( (lifted.code == 250u)                     &&
                                (lifted.lines.size() == 2u)               &&
                                (lifted.text() == "2.1.0 first\nsecond")  &&
                                (lifted.status.to_string() == "2.1.0")    &&
                                (lifted.positive())                       &&
                                (!lifted.permanent()),
                                "a kernel reply lifts line by line") && result;

    offered.extensions = D_SMTP_EXTENSION_PIPELINING;
    offered.auth       = D_SMTP_AUTH_PLAIN;

    const smtp::DCapabilities features(offered);

    result = D_TESTS_NET_CHECK( (features.supports(
        smtp::DExtension::pipelining))                                      &&
                                (!features.supports(
                                    smtp::DExtension::starttls))            &&
                                (features.offers(smtp::DMechanism::plain))  &&
                                (!features.offers(smtp::DMechanism::login)),
                                "capabilities answer by enumerator") && result;
    result = D_TESTS_NET_CHECK( (static_cast<int>(smtp::DError::rejected) ==
                                 D_SMTP_ERROR_REJECTED) &&
                                (std::string(smtp::to_string(
                                                 smtp::DError::tls)) ==
                                 ::d_smtp_error_string(D_SMTP_ERROR_TLS)),
                                "an error's name is the kernel's") && result;

    return result;
}

/*
tests_smtp_delivery
  Tests the following:
  - a client opened in place reaches the server and delivers to two
    recipients; the handlers see the sender, both, and the message
  - a recipient a handler refuses is reported with its code, the rest
    delivered
  - the session quits, and a closed client refuses commands
*/
bool
tests_smtp_delivery()
{
    internal::DRunning server;
    bool               result = true;

    const bool started = internal::start(server);

    smtp::DClient           first;
    const smtp::DVoidResult opened = first.open(internal::options_for(server));
    const smtp::DReportResult sent =
        (opened.has_value())
            ? first.send(internal::letter(false),
                         internal::BODY)
            : smtp::DReportResult(::re_std::unexpected<smtp::DFailure>(
                                      smtp::DFailure()));
    const smtp::DReplyResult  bye = first.quit();

    result = D_TESTS_NET_CHECK( (started)             &&
                                (opened.has_value())  &&
                                (first.features().supports(
                                    smtp::DExtension::eight_bit_mime)),
                                "a client opens in place") && result;
    result = D_TESTS_NET_CHECK( (sent.has_value())         &&
                                (sent->accepted == 2u)     &&
                                (sent->data_code == 250u)  &&
                                (sent->recipients.size() == 2u),
                                "two recipients take the message") && result;
    result = D_TESTS_NET_CHECK( (bye.has_value()) &&
                                (bye->code == 221u),
                                "the session quits") && result;

    smtp::DClient            second;
    const smtp::DVoidResult reopened =
        second.open(internal::options_for(server));
    const smtp::DReportResult partial =
        (reopened.has_value())
            ? second.send(internal::letter(true),
                          internal::BODY)
            : smtp::DReportResult(::re_std::unexpected<smtp::DFailure>(
                                      smtp::DFailure()));

    (void)second.quit();
    second.close();

    const smtp::DReplyResult closed = second.noop();

    internal::finish(server);
    result = D_TESTS_NET_CHECK( (partial.has_value())               &&
                                (partial->accepted == 1u)           &&
                                (partial->recipients.size() == 2u)  &&
                                (partial->recipients[1].code == 550u),
                                "a refused recipient is reported") && result;
    result = D_TESTS_NET_CHECK( (server.handled.sender ==
                                 "alice@client.example")                  &&
                                (server.handled.recipients.size() == 3u)  &&
                                (server.handled.message.find(
                                    "A message from the C++ facade.") !=
                                 std::string::npos),
                                "the handlers saw the sender, recipients and "
                                "message") && result;
    result = D_TESTS_NET_CHECK( (!closed.has_value()) &&
                                (closed.error().code == smtp::DError::state),
                                "a closed client refuses commands") && result;
    result = D_TESTS_NET_CHECK(server.outcome,
                               "the server's loop ends cleanly") && result;

    return result;
}

/*
tests_smtp_attach
  Tests the following:
  - a client opened over a net::DConnection of the caller's (TCP here) runs
    the session through the bridge and delivers
  - over that plain stream AUTH is refused as insecure, the default
  - opened with DAttachOptions allowing it, an attached session
    authenticates over the plain stream (decision 107 of the register)
  - a client opened with insecure AUTH allowed authenticates, and the
    handlers see the user; wrong credentials are refused
*/
bool
tests_smtp_attach()
{
    internal::DRunning server;
    net::DTcpConnector connector;
    net::DOpenResult   stream;
    bool               result = true;

    const bool started = internal::start(server);
    const bool linked  = ( (started) &&
                           (connector.connect(
                               net::DEndpoint("127.0.0.1",
                                              static_cast<net::DPortType>(
                                                  server.port)),
                               stream) == net::DIoError::none) );

    smtp::DClient            bridged;
    const smtp::DVoidResult opened =
        (linked) ? bridged.open(stream.release(),
                                false,
                                "bridge.example")
                 : smtp::DVoidResult(::re_std::unexpected<smtp::DFailure>(
                                         smtp::DFailure()));
    smtp::DCredentials       alice;

    alice.user   = "alice";
    alice.secret = "secret";
    alice.method = smtp::DMechanism::plain;

    const smtp::DReplyResult  plain = bridged.authenticate(alice);
    const smtp::DReportResult sent  = bridged.send(internal::letter(false),
                                                   internal::BODY);

    (void)bridged.quit();
    result = D_TESTS_NET_CHECK( (opened.has_value())  &&
                                (sent.has_value())    &&
                                (sent->accepted == 2u),
                                "over the caller's connection, delivery")  &&
             result;
    result = D_TESTS_NET_CHECK( (!plain.has_value())      &&
                                (plain.error().code ==
                                 smtp::DError::insecure)  &&
                                (!bridged.is_authenticated()),
                                "AUTH over a plain attached stream is "
                                "refused")                                 &&
             result;

    net::DOpenResult     restream;
    smtp::DAttachOptions allowing;

    allowing.helo_domain         = "bridge.example";
    allowing.allow_insecure_auth = true;

    const bool relinked = ( (started) &&
                            (connector.connect(
                                net::DEndpoint("127.0.0.1",
                                               static_cast<net::DPortType>(
                                                   server.port)),
                                restream) == net::DIoError::none) );

    smtp::DClient             allowed;
    const smtp::DVoidResult  reopened =
        (relinked) ? allowed.open(restream.release(),
                                  allowing)
                   : smtp::DVoidResult(::re_std::unexpected<smtp::DFailure>(
                                           smtp::DFailure()));
    const smtp::DReplyResult through = allowed.authenticate(alice);

    (void)allowed.quit();
    result = D_TESTS_NET_CHECK( (reopened.has_value())  &&
                                (through.has_value())   &&
                                (allowed.is_authenticated()),
                                "DAttachOptions allowing it: AUTH over the "
                                "plain attached stream") && result;

    smtp::DClient            trusted;
    smtp::DClient            refused;
    smtp::DCredentials       mallory;
    const smtp::DVoidResult first  =
        trusted.open(internal::options_for(server));
    const smtp::DReplyResult signed_in = trusted.authenticate(alice);
    const smtp::DReportResult again    = trusted.send(internal::letter(false),
                                                      internal::BODY);

    (void)trusted.quit();
    mallory.user   = "mallory";
    mallory.secret = "guess";
    mallory.method = smtp::DMechanism::plain;

    const smtp::DVoidResult  second =
        refused.open(internal::options_for(server));
    const smtp::DReplyResult denied = refused.authenticate(mallory);

    refused.close();
    internal::finish(server);
    result = D_TESTS_NET_CHECK( (first.has_value())      &&
                                (signed_in.has_value())  &&
                                (again.has_value())      &&
                                (server.handled.user == "alice"),
                                "insecure AUTH allowed: alice signs in, and "
                                "the handler sees her") && result;
    result = D_TESTS_NET_CHECK( (second.has_value())   &&
                                (!denied.has_value())  &&
                                (denied.error().code == smtp::DError::auth),
                                "wrong credentials are refused") && result;

    return result;
}

/*
tests_smtp_script
  Tests the following:
  - open() over a scripted, already secure net::DConnection reads the
    greeting and says EHLO
  - AUTH PLAIN, a pipelined send with one refused recipient, and QUIT
  - the report lifts per recipient, its enhanced status too; the features
    stay visible after QUIT, and close() closes the connection
*/
bool
tests_smtp_script()
{
    const std::string script =
        "220 mail.example.com ESMTP\r\n"
        "250-mail.example.com\r\n250-PIPELINING\r\n250 AUTH PLAIN\r\n"
        "235 2.7.0 OK\r\n"
        "250 2.1.0 OK\r\n250 2.1.5 OK\r\n550 5.1.1 No such user\r\n"
        "354 Go ahead\r\n250 2.0.0 Queued\r\n"
        "221 2.0.0 Bye\r\n";
    std::string   written;
    bool          closed = false;
    smtp::DClient session;
    const smtp::DVoidResult opened =
        session.open(new internal::DScriptConnection(script,
                                                     &written,
                                                     &closed),
                     true,
                     "c.example");

    // without a session there is nothing more to check
    if (!D_TESTS_NET_CHECK(opened.has_value(),
                           "open() reads the greeting and says EHLO"))
    {
        return false;
    }

    smtp::DCredentials alice;
    smtp::DEnvelope    envelope;

    alice.user      = "alice";
    alice.secret    = "s3cret";
    alice.method    = smtp::DMechanism::plain;
    envelope.sender = "alice@example.org";
    envelope.recipients.push_back("bob@example.com");
    envelope.recipients.push_back("nobody@example.com");

    const smtp::DReplyResult  signed_in = session.authenticate(alice);
    const smtp::DReportResult sent      =
        session.send(envelope,
                     "Subject: x\r\n\r\nhello\r\n");
    const smtp::DReplyResult  bye       = session.quit();
    bool                      result    = true;

    result = D_TESTS_NET_CHECK( (signed_in.has_value())    &&
                                (signed_in->code == 235u)  &&
                                (session.is_authenticated()),
                                "AUTH PLAIN succeeds") && result;
    result = D_TESTS_NET_CHECK( (sent.has_value())                  &&
                                (sent->accepted == 1u)              &&
                                (sent->recipients.size() == 2u)     &&
                                (sent->recipients[1].code == 550u)  &&
                                (sent->recipients[1].status.to_string() ==
                                 "5.1.1")                           &&
                                (sent->data_code == 250u),
                                "the report lifts per recipient") && result;
    result = D_TESTS_NET_CHECK( (bye.has_value()) &&
                                (session.features().supports(
                                    smtp::DExtension::pipelining)),
                                "QUIT, and the features stay visible") &&
             result;
    session.close();
    result = D_TESTS_NET_CHECK( (closed)              &&
                                (!session.is_open())  &&
                                (written.find(
                                             "MAIL FROM:<alice@example.org>\r\n"
                                             "RCPT TO:<bob@example.com>\r\n"
                                             "RCPT TO:<nobody@example.com>\r\n"
                                             "DATA\r\n") != std::string::npos),
                                "one pipelined batch, then the connection "
                                "closes") && result;

    return result;
}

/*
tests_smtp_send_once
  Tests the following:
  - smtp::send connects, delivers and quits in one call
  - a port nothing listens on is a connect failure
*/
bool
tests_smtp_send_once()
{
    internal::DRunning       server;
    const smtp::DCredentials nobody;
    bool                     result = true;

    const bool                 started = internal::start(server);
    const smtp::DClientOptions options = internal::options_for(server);
    const smtp::DReportResult sent     = smtp::send(options,
                                                    nobody,
                                                    internal::letter(false),
                                                    internal::BODY);

    internal::finish(server);

    const smtp::DReportResult missing = smtp::send(options,
                                                   nobody,
                                                   internal::letter(false),
                                                   internal::BODY);

    result = D_TESTS_NET_CHECK( (started)           &&
                                (sent.has_value())  &&
                                (sent->accepted == 2u),
                                "one call delivers") && result;
    result = D_TESTS_NET_CHECK( (!missing.has_value()) &&
                                (missing.error().code == smtp::DError::connect),
                                "nothing listening is a connect failure") &&
             result;

    return result;
}

/*
tests_smtp_listen
  Tests the following:
  - a port past 65535 is refused, and run() without a listener is out of
    sequence
  - a server listens once, on the port it reports; a second listen is out
    of sequence
  - implicit TLS with neither a certificate nor a context is refused
  - a certificate that will not load is a TLS failure - an unsupported one
    without the engine - before anything is bound
*/
bool
tests_smtp_listen()
{
    const smtp::DServerOptions options;
    smtp::DServerOptions       implicit;
    smtp::DServerOptions       missing;
    const smtp::DServerHandler handler;
    bool                       result = true;

    implicit.implicit_tls        = true;
    missing.tls.certificate_file = "/nonexistent/server.pem";
    missing.tls.private_key_file = "/nonexistent/server.key";

    smtp::DServer            plain(options,
                                   handler);
    smtp::DServer            unready(implicit,
                                     handler);
    smtp::DServer            unloadable(missing,
                                        handler);
    const smtp::DPortResult far    = plain.listen("127.0.0.1",
                                                  70000u);
    const smtp::DVoidResult early  = plain.run();
    const smtp::DPortResult first  = plain.listen("127.0.0.1",
                                                  0u);
    const smtp::DPortResult second = plain.listen("127.0.0.1",
                                                  0u);
    const smtp::DPortResult no_tls = unready.listen("127.0.0.1",
                                                    0u);
    const smtp::DPortResult broken = unloadable.listen("127.0.0.1",
                                                       0u);

    result = D_TESTS_NET_CHECK( (!far.has_value())                &&
                                (far.error().code ==
                                 smtp::DError::invalid_argument)  &&
                                (!early.has_value())              &&
                                (early.error().code == smtp::DError::state),
                                "a port past 65535; run() before listen()")
             && result;
    result = D_TESTS_NET_CHECK( (first.has_value())       &&
                                (*first != 0u)            &&
                                (*first == plain.port())  &&
                                (!second.has_value())     &&
                                (second.error().code == smtp::DError::state),
                                "one listen, on the port reported") && result;
    result = D_TESTS_NET_CHECK( (!no_tls.has_value()) &&
                                (no_tls.error().code ==
                                 smtp::DError::invalid_argument),
                                "implicit TLS needs a certificate") && result;
    result = D_TESTS_NET_CHECK( (!broken.has_value()) &&
                                (broken.error().code ==
                                 ((::d_tls_engine_openssl())
                                  ? smtp::DError::tls
                                  : smtp::DError::unsupported)),
                                "a certificate that will not load") && result;

    return result;
}

/*
tests_smtp_starttls
  Tests the following:
  - smtp::send over STARTTLS, checked against "localhost", with AUTH, to a
    server that requires both
  - the handler sees the message unstuffed, and the authenticated user
  - a certificate for another name fails with DError::tls
  - stop() ends run(), which waits for its sessions
  Skipped without the engine or the certificates.
*/
bool
tests_smtp_starttls()
{
    const ::dj_tests_net_pki* const files = internal::pki();

    // without the engine, or its certificates, there is no TLS to test
    if (!files)
    {
        D_TEST_SKIP("no engine, or no certificates");
    }

    internal::DRunning    server;
    smtp::DEnvelope       envelope;
    const bool           started  = internal::start(
                                        server,
                                        internal::tls_server(files,
                                                             false));
    smtp::DClientOptions settings = internal::tls_client(
                                        server,
                                        files,
                                        smtp::DSecurity::starttls,
                                        "localhost");

    envelope.sender = "alice@example.org";
    envelope.recipients.push_back("bob@example.com");

    const smtp::DReportResult sent = smtp::send(
                                         settings,
                                         internal::alice(),
                                         envelope,
                                         "Subject: facade\r\n\r\n.dot\r\n");

    settings.tls.server_name = "wrong.example";

    const smtp::DReportResult refused = smtp::send(settings,
                                                   internal::alice(),
                                                   envelope,
                                                   "x\r\n");

    internal::finish(server);

    bool result = true;

    result = D_TESTS_NET_CHECK( (started)                            &&
                                (sent.has_value())                   &&
                                (sent->accepted == 1u)               &&
                                (server.handled.message ==
                                 "Subject: facade\r\n\r\n.dot\r\n")  &&
                                (server.handled.user == "alice"),
                                "STARTTLS, AUTH and delivery through the "
                                "facade") && result;
    result = D_TESTS_NET_CHECK( (!refused.has_value()) &&
                                (refused.error().code == smtp::DError::tls),
                                "a certificate for another name is refused") &&
             result;
    result = D_TESTS_NET_CHECK( (server.outcome) &&
                                (server.remaining == 0u),
                                "run() waited for its sessions") && result;

    return result;
}

/**
 * @brief STARTTLS over a TCP net::DConnection the test opened and handed over:
 *        the client checks the certificate against "localhost", then
 *        authenticates, delivers and quits.
 *
 * @param[in,out] _server  the running server.
 * @param[in]     _files   the run's certificates.
 * @return true when every check held.
 */
static
bool
tests_smtp_attached_tls(
    internal::DRunning&       _server,
    const ::dj_tests_net_pki* _files
)
{
    net::DTcpConnector connector;
    net::DOpenResult   stream;
    smtp::DTlsOptions  tls;
    smtp::DClient      session;

    tls.ca_file     = _files->ca;
    tls.server_name = "localhost";

    const bool               linked   =
        (connector.connect(net::DEndpoint("127.0.0.1",
                                          static_cast<net::DPortType>(
                                              _server.port)),
                           stream) == net::DIoError::none);
    const smtp::DVoidResult  opened   =
        (linked) ? session.open(stream.release(),
                                false,
                                "bridge.example")
                 : smtp::DVoidResult(::re_std::unexpected<smtp::DFailure>(
                                         smtp::DFailure()));
    const smtp::DReplyResult upgraded  = session.starttls(tls);
    const bool               secure    = session.is_secure();
    const smtp::DReplyResult signed_in =
        session.authenticate(internal::alice());
    const smtp::DReportResult sent     = session.send(internal::letter(false),
                                                      internal::BODY);

    (void)session.quit();

    return ( (opened.has_value())     &&
             (upgraded.has_value())   &&
             (secure)                 &&
             (signed_in.has_value())  &&
             (sent.has_value())       &&
             (sent->accepted == 2u) );
}

/**
 * @brief A client given a DTlsContext's lease - the context trusting the run's
 *        CA, made in C++ - upgrades with it and signs in, after the DTlsContext
 *        itself has gone: the lease keeps the live context (phase 3's finding).
 *
 * @param[in] _server  the running server.
 * @param[in] _files   the run's certificates.
 * @return true when every check held.
 */
static
bool
tests_smtp_lent_context(
    const internal::DRunning& _server,
    const ::dj_tests_net_pki* _files
)
{
    smtp::DClientOptions options = internal::tls_client(
                                       _server,
                                       _files,
                                       smtp::DSecurity::starttls,
                                       "localhost");

    options.tls.ca_file = "/nonexistent/ca.pem";

    // the context goes first; only the lease is left holding it
    {
        net::DTlsContext context(net::DTlsContext::DRole::client);

        if (context.use_verify_file(_files->ca) != net::DIoError::none)
        {
            return false;
        }

        options.tls.lease = context.lease();
    }

    smtp::DClient           session;
    const smtp::DVoidResult opened = session.open(options);
    const bool              lent   = (options.tls.lease.get() != D_NULLPTR);

    return ( (lent)                                                 &&
             (opened.has_value())                                   &&
             (session.is_secure())                                  &&
             (session.authenticate(internal::alice()).has_value())  &&
             (session.quit().has_value()) );
}

/**
 * @brief A client that brings a context of its own - the OpenSSL-family
 *        engine's, trusting the run's CA, made here - upgrades with it, and
 *        delivers.
 *
 * @param[in] _server  the running server.
 * @param[in] _files   the run's certificates.
 * @return true when every check held.
 */
static
bool
tests_smtp_own_context(
    const internal::DRunning& _server,
    const ::dj_tests_net_pki* _files
)
{
    ::dj_tls_config  config  = ::dj_tls_config();
    ::dj_tls_context context = ::dj_tls_context();

    ::d_tls_config_init(&config,
                        D_TLS_ROLE_CLIENT);
    config.use_system_trust = false;
    config.ca_file          = _files->ca;

    // a context of the test's own, or nothing to test
    if (::d_tls_context_init(&context,
                             ::d_tls_engine_openssl(),
                             &config) != D_TLS_OK)
    {
        return false;
    }

    smtp::DClientOptions options = internal::tls_client(
                                       _server,
                                       _files,
                                       smtp::DSecurity::starttls,
                                       "localhost");
    bool                 secure  = false;

    options.tls.ca_file = "/nonexistent/ca.pem";
    options.tls.context = &context;

    // the client goes before the context its session was made from
    {
        smtp::DClient           session;
        const smtp::DVoidResult opened = session.open(options);

        secure = ( (opened.has_value())                                   &&
                   (session.is_secure())                                  &&
                   (session.authenticate(internal::alice()).has_value())  &&
                   (session.quit().has_value()) );
    }

    ::d_tls_context_destroy(&context);

    return secure;
}

/*
tests_smtp_tls_paths
  Tests the following:
  - STARTTLS over a net::DConnection of the caller's, through net.hpp's
    adapter: checked, then AUTH and delivery
  - a context of the caller's own stands in for the files: one naming a CA
    file that does not exist is not consulted
  - implicit TLS, checked against the address connected to, to a server
    speaking TLS from the first byte
  Skipped without the engine or the certificates.
*/
bool
tests_smtp_tls_paths()
{
    const ::dj_tests_net_pki* const files = internal::pki();

    // without the engine, or its certificates, there is no TLS to test
    if (!files)
    {
        D_TEST_SKIP("no engine, or no certificates");
    }

    internal::DRunning    server;
    internal::DRunning    implicit;
    const smtp::DEnvelope envelope;
    bool                  result  = true;
    const bool            started = internal::start(
                                        server,
                                        internal::tls_server(files,
                                                             false));

    result = D_TESTS_NET_CHECK( (started) &&
                                (tests_smtp_attached_tls(server,
                                                         files)),
                                "STARTTLS over the caller's connection")    &&
             result;
    result = D_TESTS_NET_CHECK(tests_smtp_own_context(server,
                                                      files),
                               "a context of the caller's own") && result;
    result = D_TESTS_NET_CHECK(tests_smtp_lent_context(server,
                                                       files),
                               "a DTlsContext's lease") && result;
    internal::finish(server);

    const bool                started2 = internal::start(
                                             implicit,
                                             internal::tls_server(files,
                                                                  true));
    const smtp::DReportResult sent     = smtp::send(internal::tls_client(
                                                        implicit,
                                                        files,
                                                        smtp::DSecurity::tls,
                                                        ""),
                                                    internal::alice(),
                                                    internal::letter(false),
                                                    internal::BODY);

    internal::finish(implicit);
    result = D_TESTS_NET_CHECK( (started2)              &&
                                (sent.has_value())      &&
                                (sent->accepted == 2u)  &&
                                (implicit.handled.user == "alice"),
                                "implicit TLS, checked against 127.0.0.1")  &&
             result;

    return result;
}

#if (D_MOVE_ENABLED == 1)
/*
tests_smtp_moves
  Tests the following:
  - DClient::connect and DClient::attach return open clients by value
  - a client moves, the source closing
  - result<T> names the same types as the named results
*/
bool
tests_smtp_moves()
{
    D_STATIC_ASSERT((std::is_same<smtp::DResult<smtp::DReply>,
                     smtp::DReplyResult>::value),
                    "DResult<DReply> is DReplyResult");

    internal::DRunning server;
    net::DTcpConnector connector;
    bool               result = true;

    const bool                 started  = internal::start(server);
    smtp::DResult<smtp::DClient> direct   =
        smtp::DClient::connect(internal::options_for(server));
    net::DOpenResult           stream   =
        connector.connect(net::DEndpoint("127.0.0.1",
                                         static_cast<net::DPortType>(
                                             server.port)));
    smtp::DResult<smtp::DClient> attached =
        smtp::DClient::attach(std::unique_ptr<net::DConnection>(
                                 stream.release()),
                              false,
                              "moves.example");

    result = D_TESTS_NET_CHECK( (started)               &&
                                (direct.has_value())    &&
                                (direct->is_open())     &&
                                (attached.has_value())  &&
                                (attached->is_open()),
                                "connect and attach return open clients") &&
             result;

    smtp::DClient moved(std::move(*direct));

    result = D_TESTS_NET_CHECK( (moved.is_open())     &&
                                (!direct->is_open())  &&
                                (moved.quit().has_value()),
                                "a client moves") && result;
    (void)attached->quit();
    internal::finish(server);

    return result;
}
#endif  // D_MOVE_ENABLED

/*
tests_smtp_spec
  The suite as DTest runs it: one block, a row for each test, in the order
they ran in.
*/
const struct dj_test_module_spec*
tests_smtp_spec()
{
    static const struct dj_test_case_spec ROWS[] =
    {
        D_TEST_CASE(tests_smtp_vocabulary,
                    "vocabulary"),
        D_TEST_CASE(tests_smtp_lifting,
                    "lifting"),
        D_TEST_CASE(tests_smtp_delivery,
                    "delivery"),
        D_TEST_CASE(tests_smtp_attach,
                    "attach"),
        D_TEST_CASE(tests_smtp_script,
                    "attach, scripted"),
        D_TEST_CASE(tests_smtp_send_once,
                    "send once"),
        D_TEST_CASE(tests_smtp_listen,
                    "listen"),
        D_TEST_CASE(tests_smtp_starttls,
                    "STARTTLS"),
        D_TEST_CASE(tests_smtp_tls_paths,
                    "TLS paths"),
#if (D_MOVE_ENABLED == 1)
        D_TEST_CASE(tests_smtp_moves,
                    "moves"),
#endif  // D_MOVE_ENABLED
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "smtp",
          "the SMTP facade: delivery, attachments, listening, STARTTLS",
          ROWS,
          sizeof(ROWS) / sizeof(ROWS[0]) }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "cpp_net_smtp",
        "net/smtp/smtp.hpp: the SMTP facade",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0])
    };

    return &MODULE;
}

/*
tests_smtp_finish
  Removes the run's certificates, made the first time a test asked for
them; the runner calls it once DTest has run every test.
*/
void
tests_smtp_finish()
{
    internal::drop_pki();

    return;
}

NS_END  // testing
NS_END  // djinterp


#endif  // D_INTERNAL_NET_HAS_INT64
