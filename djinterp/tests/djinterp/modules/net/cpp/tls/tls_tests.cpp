/*******************************************************************************
* djinterp [net]                                                   tls_tests.cpp
*
* Tests of the TLS layer, net/tls/tls.hpp.
*   A server thread of dmutex.h's accepts on a loopback port with the
* certificate below, self-signed for localhost and 127.0.0.1 and valid until
* 2126, and answers one message; the test connects as the client. Another
* takes a plaintext connection that asks for TLS, and runs it over the same
* connection. A copy of the OpenSSL-family engine with its context and
* session creation watched shows when a context is made live, and refuses
* sessions where a test asks it to; adopt's refusals are tested over a
* connection that carries nothing. The suite runs from C++98: connect and
* accept fill a DOpenResult in place at every level, and the by-value forms
* and the moves are checked from C++11. Link the TLS kernel (tls.c,
* tls_openssl.c), tcp.c, net_common.c, dmutex.c, sink_common.c and the
* codec, and -lssl -lcrypto.
*
*
* requires:  C++98 <--> C++20
* path:      /tests/djinterp/modules/net/cpp/tls/tls_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.04
*                                                            revised: 2026.12.27
*******************************************************************************/
#include "./tls_tests.hpp"  // corresponding header

#if (D_INTERNAL_NET_HAS_INT64 == 1)

// std
#include <cstddef>  // std::size_t
#include <cstdio>   // std::FILE, std::fopen, std::remove
#include <cstring>  // std::memcmp, std::strlen
#include <new>      // std::nothrow
#include <string>   // std::string
// posix
#include <fcntl.h>   // open, O_RDONLY
#include <unistd.h>  // close, getpid
// djinterp
#include "../../../../../../inc/djinterp/c/sync/dmutex.h"  // d_thread_create
#include "./tls_test_certificate.hpp"                      // the certificate
#if (D_MOVE_ENABLED == 1)
    // std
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

namespace net = ::djinterp::net;

NS_INTERNAL

    // CERTIFICATE, KEY
    //   constant: the shared test certificate and its key
    // (tls_test_certificate.hpp).
    static const char* const CERTIFICATE = tls_certificate_pem();
    static const char* const KEY         = tls_key_pem();

    // DFiles
    //   struct: the certificate and the key, written where OpenSSL can load
    // them, and removed with the struct.
    struct DFiles
    {
        /**
         * @brief Writes the suite's certificate and key to files of their own,
         *        named for the process; `written` says whether both were
         *        written.
         */
        DFiles()
            : certificate(),
              key(),
              written(false)
        {
            char      pid[32] = {};
            const int length  = std::sprintf(pid,
                                             "%ld",
                                             static_cast<long>(::getpid()));
            const std::string stem("/tmp/djinterp_tls_cpp_" +
                                   std::string(pid,
                                               static_cast<std::size_t>(
                                                   length)));

            certificate = stem + "_cert.pem";
            key         = stem + "_key.pem";
            written     = ( (write(certificate,
                                   CERTIFICATE)) &&
                            (write(key,
                                   KEY)) );
        }

        /**
         * @brief Removes both files.
         */
        ~DFiles()
        {
            (void)std::remove(certificate.c_str());
            (void)std::remove(key.c_str());
        }

        /**
         * @brief Writes a text, whole, to a new file.
         *
         * @param[in] _path  the path.
         * @param[in] _text  the text.
         * @return true when it was written and closed; false otherwise.
         */
        static
        bool write(
            const std::string& _path,
            const char*        _text
        )
        {
            std::FILE* const  out    = std::fopen(_path.c_str(),
                                                  "wb");
            const std::size_t length = std::strlen(_text);

            // a file that cannot be made holds nothing
            if (!out)
            {
                return false;
            }

            const bool whole = (std::fwrite(_text,
                                            1u,
                                            length,
                                            out) == length);

            return ( (std::fclose(out) == 0) &&
                     (whole) );
        }

        std::string certificate;
        std::string key;
        bool        written;
    };

    /**
     * @brief The suite's certificate and key files: one instance, made on first
     *        use.
     *
     * @return the files.
     */
    static
    DFiles&
    pem()
    {
        static DFiles instance;

        return instance;
    }

    // DServer
    //   struct: an acceptor with the suite's certificate, and what its one
    // connection reported: the bytes it read, how the exchange ended, and
    // whether the client then ended the stream with close_notify. With
    // `abrupt`, it drops the connection after its answer, without
    // close_notify.
    struct DServer
    {
        /**
         * @brief Makes a server that has not run: nothing received, its outcome
         *        unknown.
         */
        DServer()
            : acceptor(),
              received(),
              outcome(net::DIoError::unknown),
              ended(false),
              abrupt(false),
              thread(),
              running(false)
        {}

        net::DTlsAcceptor<>  acceptor;
        std::string          received;
        net::DIoError::value outcome;
        bool                 ended;
        bool                 abrupt;
        dj_thread_t          thread;
        bool                 running;
    };

    /**
     * @brief The server thread: accepts one connection, reads a short message,
     *        answers it with "world", and reads on for the end.
     *
     * @param[in,out] _server  the server, a DServer.
     * @return D_THREAD_SUCCESS.
     */
    static
    dj_thread_result_t
    serve(
        void* _server
    )
    {
        DServer* const   work       = static_cast<DServer*>(_server);
        net::DOpenResult accepted;
        char             buffer[64] = {};

        work->outcome = work->acceptor.accept(accepted);

        // a refused accept ends the exchange
        if (work->outcome != net::DIoError::none)
        {
            return D_THREAD_SUCCESS;
        }

        const net::DIoResult got = accepted->read(buffer,
                                                  sizeof(buffer));

        work->outcome = got.error;

        // a refused handshake or read ends the exchange
        if (work->outcome != net::DIoError::none)
        {
            return D_THREAD_SUCCESS;
        }

        work->received.assign(buffer,
                              got.count);
        work->outcome = net::write_all(*accepted,
                                       "world",
                                       5u);

        // an abrupt server drops the connection here, saying nothing
        if (work->abrupt)
        {
            return D_THREAD_SUCCESS;
        }

        work->ended = accepted->read(buffer,
                                     sizeof(buffer)).eof();
        accepted->close();

        return D_THREAD_SUCCESS;
    }

    /**
     * @brief Loads the certificate, binds to loopback, and starts the server
     *        thread.
     *
     * @param[in,out] _server  the server.
     * @return true when its thread is running.
     */
    static
    bool
    start(
        DServer& _server
    )
    {
        net::DTlsContext& context = _server.acceptor.context();

        _server.running =
            ( (pem().written)        &&
              (context.use_certificate_file(pem().certificate) ==
               net::DIoError::none)  &&
              (context.use_private_key_file(pem().key) ==
               net::DIoError::none)  &&
              (_server.acceptor.bind(net::DEndpoint("127.0.0.1",
                                                    0u)) ==
               net::DIoError::none)  &&
              (::d_thread_create(&_server.thread,
                                 &serve,
                                 &_server) == 0) );

        return _server.running;
    }

    /**
     * @brief Waits for the server thread, if it ran.
     *
     * @param[in,out] _server  the server.
     */
    static
    void
    finish(
        DServer& _server
    )
    {
        // only a started thread is waited for
        if (_server.running)
        {
            (void)::d_thread_join(_server.thread,
                                  D_NULLPTR);
            _server.running = false;
        }

        _server.acceptor.close();

        return;
    }

    /**
     * @brief Sends "hello" on a client connection and reads the answer.
     *
     * @param[in,out] _client  the client connection.
     * @return true when "hello" went out and "world" came back.
     */
    static
    bool
    exchange(
        net::DConnection& _client
    )
    {
        std::string answer(5u,
                           '\0');

        return ( (net::write_all(_client,
                                 "hello",
                                 5u) == net::DIoError::none)                &&
                 (net::read_exactly(_client,
                                    &answer[0],
                                    answer.size()) == net::DIoError::none)  &&
                 (answer == "world") );
    }

    /**
     * @brief Points a connector's trust at the suite's certificate.
     *
     * @param[in,out] _connector  the connector.
     * @return true when the certificate was taken as its trust.
     */
    static
    bool
    trusting(
        net::DTlsConnector<>& _connector
    )
    {
        return (_connector.context().use_verify_file(pem().certificate) ==
                net::DIoError::none);
    }

    // DCounted
    //   class: a connection over another, which it owns, counting the
    // closes asked of it.
    class DCounted : public net::DConnection
    {
    public:
        /**
         * @brief Makes a counting connection over another, which it owns.
         *
         * @param[in,out] _inner   the connection, now owned here.
         * @param[in,out] _closes  the count of closes asked, borrowed.
         */
        DCounted(
            net::DConnection* _inner,
            int*              _closes
        )
            : DConnection(),
              m_inner(_inner),
              m_closes(_closes)
        {}

        /**
         * @brief Deletes the connection it owns.
         */
        ~DCounted() D_OVERRIDE
        {
            delete m_inner;
        }

        /**
         * @brief Reads from the connection beneath.
         *
         * @param[out] _buffer  receives the bytes.
         * @param[in]  _size    the buffer's size, in bytes.
         * @return the connection's result.
         */
        net::DIoResult read(
            void*       _buffer,
            std::size_t _size
        ) D_OVERRIDE
        {
            return m_inner->read(_buffer,
                                 _size);
        }

        /**
         * @brief Writes to the connection beneath.
         *
         * @param[in] _data  the bytes.
         * @param[in] _size  how many.
         * @return the connection's result.
         */
        net::DIoResult write(
            const void* _data,
            std::size_t _size
        ) D_OVERRIDE
        {
            return m_inner->write(_data,
                                  _size);
        }

        /**
         * @brief Whether the connection beneath is open.
         *
         * @return true while it is.
         */
        bool is_open() const D_OVERRIDE
        {
            return m_inner->is_open();
        }

        /**
         * @brief Counts the close asked, then closes the connection beneath.
         */
        void close() D_OVERRIDE
        {
            *m_closes += 1;
            m_inner->close();

            return;
        }

    private:
        D_DELETED_FN(DCounted(const DCounted&))
        D_DELETED_FN(DCounted& operator=(const DCounted&))

        net::DConnection* m_inner;
        int*              m_closes;
    };

    // DCountingConnector
    //   class: a transport connector whose connections are TCP ones that
    // count their closes into `closes`.
    class DCountingConnector
    {
    public:
        /**
         * @brief Makes a connector whose connections count their closes.
         *
         * @param[in,out] _closes  the count, borrowed.
         */
        explicit
        DCountingConnector(
            int* _closes
        )
            : m_tcp(),
              m_closes(_closes)
        {}

        /**
         * @brief Connects over TCP and hands the connection to a counter that
         *        owns it.
         *
         * @param[in]  _endpoint  where to connect.
         * @param[out] _out       receives the counting connection.
         * @return DIoError::none; the error of a failed connect; out_of_memory
         *         without a counter.
         */
        net::DIoError::value connect(
            const net::DEndpoint& _endpoint,
            net::DOpenResult&     _out
        )
        {
            const net::DIoError::value opened = m_tcp.connect(_endpoint,
                                                              _out);

            // a failed connect has nothing to count
            if (opened != net::DIoError::none)
            {
                return opened;
            }

            DCounted* const made = new (std::nothrow) DCounted(_out.get(),
                                                               m_closes);

            // without a counter, the connection goes
            if (!made)
            {
                _out.fail(net::DIoError::out_of_memory);

                return net::DIoError::out_of_memory;
            }

            // the TCP connection passes into the counter that owns it
            (void)_out.release();
            _out.reset(made);

            return net::DIoError::none;
        }

    private:
        net::DTcpConnector m_tcp;
        int*               m_closes;
    };

    // DIdle
    //   class: a connection that carries nothing, and counts its deletions:
    // what adopt is handed where it must refuse before a byte moves.
    class DIdle : public net::DConnection
    {
    public:
        /**
         * @brief Makes an idle connection that counts its deletions.
         *
         * @param[in,out] _deletes  the count, borrowed.
         */
        explicit
        DIdle(
            int* _deletes
        )
            : DConnection(),
              m_deletes(_deletes)
        {}

        /**
         * @brief Counts its deletion.
         */
        ~DIdle() D_OVERRIDE
        {
            *m_deletes += 1;
        }

        /**
         * @brief Reads nothing.
         *
         * @param[out] _buffer  unused.
         * @param[in]  _size    unused.
         * @return no bytes, and DIoError::closed.
         */
        net::DIoResult read(
            void*       _buffer,
            std::size_t _size
        ) D_OVERRIDE
        {
            (void)_buffer;
            (void)_size;

            return net::DIoResult(0u,
                                  net::DIoError::closed);
        }

        /**
         * @brief Writes nothing.
         *
         * @param[in] _data  unused.
         * @param[in] _size  unused.
         * @return no bytes, and DIoError::closed.
         */
        net::DIoResult write(
            const void* _data,
            std::size_t _size
        ) D_OVERRIDE
        {
            (void)_data;
            (void)_size;

            return net::DIoResult(0u,
                                  net::DIoError::closed);
        }

        /**
         * @brief Whether it is open.
         *
         * @return false: never.
         */
        bool is_open() const D_OVERRIDE
        {
            return false;
        }

        /**
         * @brief Does nothing: there is nothing to close.
         */
        void close() D_OVERRIDE
        {
            return;
        }

    private:
        D_DELETED_FN(DIdle(const DIdle&))
        D_DELETED_FN(DIdle& operator=(const DIdle&))

        int* m_deletes;
    };

    /**
     * @brief The lowest file descriptor not in use, which the next one opened
     *        takes; -1 if none can be opened.
     *
     * @return the descriptor; -1 when none can be opened.
     */
    static
    int
    free_descriptor()
    {
        const int opened = ::open("/dev/null",
                                  O_RDONLY);

        // a descriptor opened to look is closed again at once
        if (opened >= 0)
        {
            (void)::close(opened);
        }

        return opened;
    }

    // DWatcher
    //   struct: the OpenSSL-family engine with its context and session
    // creation watched: `contexts` counts the contexts made in it, and
    // `refuses` makes it refuse sessions, as a backend might.
    struct DWatcher
    {
        ::dj_tls_engine engine;
        int             contexts;
        bool            refuses;
    };

    /**
     * @brief The suite's one watcher, which the engine's callbacks report to.
     *
     * @return the watcher.
     */
    static
    DWatcher&
    watching() D_NOEXCEPT
    {
        static DWatcher instance;

        return instance;
    }

    extern "C"
    {
        /**
         * @brief Counts a context, then makes it as the engine would.
         *
         * @param[in]  _config       the configuration.
         * @param[in]  _plan         the plan the engine made from it.
         * @param[out] _out_context  receives the context.
         * @return the engine's answer.
         */
        static
        enum dj_tls_error
        watch_context(
            const struct dj_tls_config* _config,
            const struct dj_tls_plan*   _plan,
            void**                      _out_context
        )
        {
            watching().contexts += 1;

            return ::d_tls_engine_openssl()->context_create(_config,
                                                            _plan,
                                                            _out_context);
        }

        /**
         * @brief Refuses a session, as a backend might, when told to; otherwise
         *        makes it as the engine would.
         *
         * @param[in,out] _context      the context.
         * @param[in]     _host         the host.
         * @param[in]     _sni          the name sent as SNI.
         * @param[out]    _out_session  receives the session.
         * @return the refusal asked for; the engine's answer otherwise.
         */
        static
        enum dj_tls_error
        watch_session(
            void*       _context,
            const char* _host,
            const char* _sni,
            void**      _out_session
        )
        {
            const struct dj_tls_engine* const engine = ::d_tls_engine_openssl();

            return (watching().refuses)
                       ? D_TLS_ERROR_BACKEND
                       : engine->session_create(_context,
                                                _host,
                                                _sni,
                                                _out_session);
        }
    }

    /**
     * @brief The watcher's engine, with its counts cleared.
     *
     * @return the engine.
     */
    static
    const ::dj_tls_engine*
    watched_engine()
    {
        DWatcher& watch = watching();

        watch.engine                = *::d_tls_engine_openssl();
        watch.engine.context_create = &watch_context;
        watch.engine.session_create = &watch_session;
        watch.contexts              = 0;
        watch.refuses               = false;

        return &watch.engine;
    }

    /**
     * @brief Whether adopt, given an idle transport and `_context` for `_host`,
     *        refused with `_error`, recorded it in the result, and deleted the
     *        transport.
     *
     * @param[in,out] _context  the context.
     * @param[in]     _host     the host.
     * @param[in]     _error    the error expected.
     * @return true when all three held.
     */
    static
    bool
    refuses(
        net::DTlsContext&    _context,
        const std::string&   _host,
        net::DIoError::value _error
    )
    {
        int                        deletes = 0;
        net::DOpenResult           out;
        const net::DIoError::value adopted =
            net::DTlsConnection::adopt(new (std::nothrow) DIdle(&deletes),
                                       _context,
                                       _host,
                                       out);

        return ( (adopted == _error)    &&
                 (out.error == _error)  &&
                 (!out.ok())            &&
                 (deletes == 1) );
    }

    /**
     * @brief Whether a result moved nothing and found the connection closed.
     *
     * @param[in] _result  the result.
     * @return true when it did.
     */
    static
    bool
    shut(
        const net::DIoResult& _result
    )
    {
        return ( (_result.count == 0u) &&
                 (_result.error == net::DIoError::closed) );
    }

    // DUpgrader
    //   struct: a plaintext acceptor whose one connection asks for TLS before
    // it says anything else, the server context it is answered with, and
    // what the connection reported.
    struct DUpgrader
    {
        /**
         * @brief Makes an upgrader that has not run, with a server's context.
         */
        DUpgrader()
            : acceptor(),
              context(net::DTlsContext::DRole::server),
              received(),
              outcome(net::DIoError::unknown),
              thread(),
              running(false)
        {}

        net::DTcpAcceptor    acceptor;
        net::DTlsContext     context;
        std::string          received;
        net::DIoError::value outcome;
        dj_thread_t          thread;
        bool                 running;
    };

    /**
     * @brief Reads a plaintext request for TLS from `_plain` and grants it, as
     *        a STARTTLS-style protocol would.
     *
     * @param[in,out] _plain  the plaintext connection.
     * @return DIoError::none once the grant is written; protocol for anything
     *         but the request; the error a read or write ended with.
     */
    static
    net::DIoError::value
    asks_for_tls(
        net::DConnection& _plain
    )
    {
        char                       request[10] = { 0 };
        const net::DIoError::value read        =
            net::read_exactly(_plain,
                              request,
                              sizeof(request));

        // anything but the request is refused
        if ( (read != net::DIoError::none) ||
             (std::memcmp(request,
                          "STARTTLS\r\n",
                          sizeof(request)) != 0) )
        {
            return net::DIoError::protocol;
        }

        return net::write_all(_plain,
                              "GO\r\n",
                              4u);
    }

    /**
     * @brief The upgrader's thread: accepts a plaintext connection, grants its
     *        request for TLS, runs TLS as a server over the same connection,
     *        and answers a short message with "world".
     *
     * @param[in,out] _upgrader  the upgrader, a DUpgrader.
     * @return D_THREAD_SUCCESS.
     */
    static
    dj_thread_result_t
    upgrade(
        void* _upgrader
    )
    {
        DUpgrader* const work       = static_cast<DUpgrader*>(_upgrader);
        net::DOpenResult plain;
        net::DOpenResult secure;
        char             buffer[64] = {};

        work->outcome = work->acceptor.accept(plain);

        // the plaintext exchange first, then TLS over the same connection
        if (work->outcome == net::DIoError::none)
        {
            work->outcome = asks_for_tls(*plain);
        }

        if (work->outcome == net::DIoError::none)
        {
            work->outcome = net::DTlsConnection::adopt(plain.release(),
                                                       work->context,
                                                       std::string(),
                                                       secure);
        }

        const net::DIoResult got =
            (work->outcome == net::DIoError::none)
                ? secure->read(buffer,
                               sizeof(buffer))
                : net::DIoResult(0u,
                                 work->outcome);

        work->outcome = got.error;

        // a refused handshake or read ends the exchange
        if (work->outcome == net::DIoError::none)
        {
            work->received.assign(buffer,
                                  got.count);
            work->outcome = net::write_all(*secure,
                                           "world",
                                           5u);
            secure->close();
        }

        return D_THREAD_SUCCESS;
    }

    /**
     * @brief Loads the certificate, binds to loopback, and starts the
     *        upgrader's thread.
     *
     * @param[in,out] _server  the upgrader.
     * @return true when its thread is running.
     */
    static
    bool
    start_upgrader(
        DUpgrader& _server
    )
    {
        _server.running = false;

        // the PEM files the suite writes, for the certificate and its key
        if (!pem().written)
        {
            return false;
        }

        const net::DIoError::value certified =
            _server.context.use_certificate_file(pem().certificate);

        if (certified != net::DIoError::none)
        {
            return false;
        }

        const net::DIoError::value keyed =
            _server.context.use_private_key_file(pem().key);

        if (keyed != net::DIoError::none)
        {
            return false;
        }

        // loopback, then the upgrader's thread
        const net::DIoError::value bound =
            _server.acceptor.bind(net::DEndpoint("127.0.0.1",
                                                 0u));

        if (bound != net::DIoError::none)
        {
            return false;
        }

        _server.running = (::d_thread_create(&_server.thread,
                                             &upgrade,
                                             &_server) == 0);

        return _server.running;
    }

    /**
     * @brief Waits for the upgrader's thread, if it ran.
     *
     * @param[in,out] _server  the upgrader.
     */
    static
    void
    finish_upgrader(
        DUpgrader& _server
    )
    {
        // only a started thread is waited for
        if (_server.running)
        {
            (void)::d_thread_join(_server.thread,
                                  D_NULLPTR);
            _server.running = false;
        }

        _server.acceptor.close();

        return;
    }

NS_END  // internal

/*
tests_tls_engine
  Whether the build has the engine every other test runs in.
*/
bool
tests_tls_engine()
{
    return net::DTlsContext(net::DTlsContext::DRole::client).is_valid();
}

/*
tests_tls_context
  Tests the following:
  - a context is valid in either role
  - the suite's certificate and key load into a server context
  - a missing file is refused as an invalid argument
*/
bool
tests_tls_context()
{
    const net::DTlsContext client(net::DTlsContext::DRole::client);
    net::DTlsContext       server(net::DTlsContext::DRole::server);
    bool                   result = true;

    result = D_TESTS_NET_CHECK( (client.is_valid()) &&
                                (server.is_valid()),
                                "a context is valid in either role") && result;
    result = D_TESTS_NET_CHECK( (internal::pem().written)  &&
                                (server.use_certificate_file(
                                            internal::pem().certificate) ==
                                 net::DIoError::none)      &&
                                (server.use_private_key_file(
                                            internal::pem().key) ==
                                 net::DIoError::none),
                                "the certificate and key load") && result;
    result = D_TESTS_NET_CHECK(server.use_certificate_file(
                                          "/nonexistent/djinterp.pem") ==
                               net::DIoError::invalid_argument,
                               "a missing file is refused") && result;

    return result;
}

/*
tests_tls_prepare
  Tests the following:
  - a server context without a certificate cannot be made live, the
    kernel's reason kept, and an acceptor with one refuses before it takes
    a client
  - a key that is no key is refused once the pair is named
  - a context without an engine is not valid, and cannot be made live
*/
bool
tests_tls_prepare()
{
    net::DTlsContext    bare(net::DTlsContext::DRole::server);
    net::DTlsContext    wrong(net::DTlsContext::DRole::server);
    net::DTlsContext    none(net::DTlsContext::DRole::client,
                             D_NULLPTR);
    net::DTlsAcceptor<> acceptor;
    net::DOpenResult    refused;
    bool                result = true;

    result = D_TESTS_NET_CHECK( (bare.prepare() ==
                                 net::DIoError::invalid_argument)       &&
                                (bare.failure() == D_TLS_ERROR_CONFIG)  &&
                                (acceptor.accept(refused) ==
                                 net::DIoError::invalid_argument)       &&
                                (!refused.ok())                         &&
                                (refused.error ==
                                 net::DIoError::invalid_argument),
                                "a server without a certificate is refused")  &&
             result;
    result = D_TESTS_NET_CHECK( (internal::pem().written)          &&
                                (wrong.use_certificate_file(
                                           internal::pem().certificate) ==
                                 net::DIoError::none)              &&
                                (wrong.use_private_key_file(
                                           internal::pem().certificate) ==
                                 net::DIoError::invalid_argument)  &&
                                (wrong.failure() == D_TLS_ERROR_CONFIG),
                                "a key that is no key is refused") && result;
    result = D_TESTS_NET_CHECK( (!none.is_valid())                 &&
                                (none.prepare() ==
                                 net::DIoError::invalid_argument)  &&
                                (none.failure() == D_TLS_ERROR_UNSUPPORTED),
                                "without an engine nothing is made live")     &&
             result;

    return result;
}

/*
tests_tls_settings
  Tests the following:
  - a client verifies its peer and the peer's name until told not to, and
    again when told to; a server verifies nothing until told to, and then
    asks for a client's certificate, and checks no name
  - use_default_verify_paths trusts the system's anchors again
  - a change forgets why the last prepare failed
  - naming a file leaves it closed
*/
bool
tests_tls_settings()
{
    net::DTlsContext      client(net::DTlsContext::DRole::client);
    net::DTlsContext      server(net::DTlsContext::DRole::server);
    const ::dj_tls_config& mine   =
        static_cast<const net::DTlsContext&>(client).config();
    const ::dj_tls_config& theirs =
        static_cast<const net::DTlsContext&>(server).config();
    bool                  result = true;

    const bool defaults = ( (mine.verify == D_TLS_VERIFY_REQUIRED)  &&
                            (mine.verify_hostname)                  &&
                            (theirs.verify == D_TLS_VERIFY_NONE) );

    client.set_verify_peer(false);

    const bool off = ( (mine.verify == D_TLS_VERIFY_NONE) &&
                       (!mine.verify_hostname) );

    client.set_verify_peer(true);
    server.set_verify_peer(true);
    result = D_TESTS_NET_CHECK( (defaults)                                &&
                                (off)                                     &&
                                (mine.verify == D_TLS_VERIFY_REQUIRED)    &&
                                (mine.verify_hostname)                    &&
                                (theirs.verify == D_TLS_VERIFY_OPTIONAL)  &&
                                (!theirs.verify_hostname),
                                "set_verify_peer, in either role") && result;
    client.config().use_system_trust = false;
    result = D_TESTS_NET_CHECK( (client.use_default_verify_paths() ==
                                 net::DIoError::none) &&
                                (mine.use_system_trust),
                                "the system's anchors are trusted again") &&
             result;

    const bool failed = ( (server.prepare() ==
                           net::DIoError::invalid_argument) &&
                          (server.failure() == D_TLS_ERROR_CONFIG) );

    server.set_min_version(net::DTlsContext::DVersion::tls1_2);
    result = D_TESTS_NET_CHECK( (failed) &&
                                (server.failure() == D_TLS_OK),
                                "a change forgets the last failure") && result;

    const int  before = internal::free_descriptor();
    const bool named  = ( (internal::pem().written) &&
                          (server.use_certificate_file(
                                      internal::pem().certificate) ==
                           net::DIoError::none) );

    result = D_TESTS_NET_CHECK( (named)        &&
                                (before >= 0)  &&
                                (internal::free_descriptor() == before),
                                "naming a file leaves it closed") && result;

    return result;
}

/*
tests_tls_naming
  Tests the following:
  - a client naming a trust bundle that does not load is refused at once;
    the bundle stays named, and the context goes on refusing until one that
    loads replaces it
  - a server's certificate waits for its key: one replaced before its key is
    not refused when named, but when the context is next made live
  - a server without its identity takes a bundle without being made live
*/
bool
tests_tls_naming()
{
    net::DTlsContext   client(net::DTlsContext::DRole::client);
    net::DTlsContext   server(net::DTlsContext::DRole::server);
    net::DTlsContext   waiting(net::DTlsContext::DRole::server);
    const std::string& certificate = internal::pem().certificate;
    const std::string& key         = internal::pem().key;
    bool               result      = true;

    result = D_TESTS_NET_CHECK( (internal::pem().written)                 &&
                                (client.use_verify_file(key) ==
                                 net::DIoError::invalid_argument)         &&
                                (client.failure() == D_TLS_ERROR_CONFIG)  &&
                                (client.prepare() ==
                                 net::DIoError::invalid_argument)         &&
                                (client.use_verify_file(certificate) ==
                                 net::DIoError::none),
                                "a bundle that does not load is refused when "
                                "named") && result;
    result = D_TESTS_NET_CHECK( (server.use_certificate_file(certificate) ==
                                 net::DIoError::none)              &&
                                (server.use_private_key_file(key) ==
                                 net::DIoError::none)              &&
                                (server.use_certificate_file(key) ==
                                 net::DIoError::none)              &&
                                (server.prepare() ==
                                 net::DIoError::invalid_argument)  &&
                                (server.use_certificate_file(certificate) ==
                                 net::DIoError::none)              &&
                                (server.prepare() == net::DIoError::none),
                                "a certificate waits for its key") && result;
    result = D_TESTS_NET_CHECK( (waiting.use_verify_file(key) ==
                                 net::DIoError::none) &&
                                (waiting.failure() == D_TLS_OK),
                                "a server without its identity waits") &&
             result;

    return result;
}

/*
tests_tls_remaking
  Tests the following:
  - a context is made live once however often it is prepared, and again
    after each change: a version, verification, the configuration asked for
    to change it, the system's anchors, a file named
  - looking at the configuration changes nothing
  - a server is made live by its key, not by its certificate
*/
bool
tests_tls_remaking()
{
    const ::dj_tls_engine* const engine = internal::watched_engine();
    const int&                   made   = internal::watching().contexts;
    net::DTlsContext            client(net::DTlsContext::DRole::client,
                                       engine);
    net::DTlsContext            server(net::DTlsContext::DRole::server,
                                       engine);
    int                         seen[7] = { 0 };
    bool                        result  = true;

    (void)client.prepare();
    (void)client.prepare();
    seen[0] = made;
    client.set_min_version(net::DTlsContext::DVersion::tls1_2);
    (void)client.prepare();
    seen[1] = made;
    client.set_verify_peer(true);
    (void)client.prepare();
    seen[2] = made;
    (void)client.config();
    (void)client.prepare();
    seen[3] = made;
    (void)static_cast<const net::DTlsContext&>(client).config();
    (void)client.prepare();
    seen[4] = made;
    (void)client.use_default_verify_paths();
    seen[5] = made;
    (void)client.use_verify_file(internal::pem().certificate);
    seen[6] = made;
    result = D_TESTS_NET_CHECK( (seen[0] == 1)  &&
                                (seen[1] == 2)  &&
                                (seen[2] == 3)  &&
                                (seen[3] == 4)  &&
                                (seen[4] == 4)  &&
                                (seen[5] == 5)  &&
                                (seen[6] == 6),
                                "a context is made again after each change, "
                                "and only then") && result;

    const int before = made;

    result = D_TESTS_NET_CHECK( (server.use_certificate_file(
                                            internal::pem().certificate) ==
                                 net::DIoError::none)  &&
                                (made == before)       &&
                                (server.use_private_key_file(
                                            internal::pem().key) ==
                                 net::DIoError::none)  &&
                                (made == before + 1),
                                "a server is made live by its key") && result;

    return result;
}

/*
tests_tls_identity
  Tests the following:
  - an identity set through config(), in files or in memory, completes a
    server as one named through use_* does: a trust call makes it live
  - half of one, in either form, leaves a client waiting for the rest
  - PEM of any length counts: a server whose certificate and key are one
    byte each is complete, and refused when a trust call makes it live
*/
bool
tests_tls_identity()
{
    const ::dj_tls_engine* const engine = internal::watched_engine();
    const int&                   made   = internal::watching().contexts;
    const std::string&           bundle = internal::pem().certificate;
    const ::dj_pack_text         chain  = { internal::CERTIFICATE,
                                           std::strlen(internal::CERTIFICATE) };
    const ::dj_pack_text         key    = { internal::KEY,
                                           std::strlen(internal::KEY) };
    const ::dj_pack_text         byte   = { "x",
                                           1u };
    net::DTlsContext            files(net::DTlsContext::DRole::server,
                                      engine);
    net::DTlsContext            memory(net::DTlsContext::DRole::server,
                                       engine);
    net::DTlsContext            keyed(net::DTlsContext::DRole::client,
                                      engine);
    net::DTlsContext            chained(net::DTlsContext::DRole::client,
                                        engine);
    net::DTlsContext            tiny(net::DTlsContext::DRole::server,
                                     engine);
    bool                        result = true;

    files.config().certificate_file  = bundle.c_str();
    files.config().private_key_file  = internal::pem().key.c_str();
    memory.config().certificate_pem  = chain;
    memory.config().private_key_pem  = key;
    keyed.config().private_key_file  = internal::pem().key.c_str();
    chained.config().certificate_pem = chain;
    tiny.config().certificate_pem    = byte;
    tiny.config().private_key_pem    = byte;

    const int before = made;

    result = D_TESTS_NET_CHECK( (internal::pem().written)  &&
                                (files.use_verify_file(bundle) ==
                                 net::DIoError::none)      &&
                                (made == before + 1)       &&
                                (memory.use_default_verify_paths() ==
                                 net::DIoError::none)      &&
                                (made == before + 2),
                                "an identity set through config() completes "
                                "a server") && result;
    result = D_TESTS_NET_CHECK( (keyed.use_verify_file(bundle) ==
                                 net::DIoError::none)  &&
                                (chained.use_default_verify_paths() ==
                                 net::DIoError::none)  &&
                                (made == before + 2),
                                "half an identity leaves a client waiting")  &&
             result;
    result = D_TESTS_NET_CHECK( (tiny.use_verify_file(bundle) ==
                                 net::DIoError::invalid_argument) &&
                                (tiny.failure() == D_TLS_ERROR_CONFIG),
                                "a one-byte identity is complete, and "
                                "refused")                                   &&
             result;

    return result;
}

/*
tests_tls_adopt
  Tests the following:
  - adopt refuses no transport, a name it cannot check where the context
    checks names, and a context that cannot be made live, as invalid
    arguments, recording the error in the result
  - a session the engine cannot make is refused for the engine's reason
  - whatever adopt refuses, it deletes the transport it was given
*/
bool
tests_tls_adopt()
{
    net::DTlsContext client(net::DTlsContext::DRole::client);
    net::DTlsContext bare(net::DTlsContext::DRole::server);
    net::DTlsContext refusing(net::DTlsContext::DRole::client,
                              internal::watched_engine());
    net::DOpenResult out;
    bool             result = true;

    const net::DIoError::value nothing =
        net::DTlsConnection::adopt(D_NULLPTR,
                                   client,
                                   "localhost",
                                   out);
    const bool                 unnamed =
        internal::refuses(client,
                          "not a host!",
                          net::DIoError::invalid_argument);
    const bool                 unready =
        internal::refuses(bare,
                          std::string(),
                          net::DIoError::invalid_argument);

    internal::watching().refuses = true;

    const bool unmade = internal::refuses(refusing,
                                          "localhost",
                                          net::DIoError::unknown);

    internal::watching().refuses = false;
    result = D_TESTS_NET_CHECK( (nothing == net::DIoError::invalid_argument) &&
                                (out.error == net::DIoError::invalid_argument),
                                "adopt refuses no transport") && result;
    result = D_TESTS_NET_CHECK(unnamed,
                               "adopt refuses a name it cannot check") &&
             result;
    result = D_TESTS_NET_CHECK(unready,
                               "adopt refuses a context that cannot be made "
                               "live") && result;
    result = D_TESTS_NET_CHECK(unmade,
                               "adopt refuses a session the engine cannot "
                               "make") && result;

    return result;
}

/*
tests_tls_loopback
  Tests the following:
  - a client trusting the certificate connects to 127.0.0.1, verifying it
    against the address, and the handshake completes at connect
  - bytes cross both ways, and the protocol is TLS 1.2 or later
*/
bool
tests_tls_loopback()
{
    internal::DServer    server;
    net::DTlsConnector<> connector;
    net::DOpenResult     client;
    bool                 result = true;

    const bool started = ( (internal::trusting(connector)) &&
                           (internal::start(server)) );
    const bool opened  = ( (started) &&
                           (connector.connect(server.acceptor
                                              .local_endpoint(),
                                              client) ==
                            net::DIoError::none) );
    const bool crossed = ( (opened) &&
                           (internal::exchange(*client)) );
    const int  version = (opened)
                             ? static_cast<net::DTlsConnection*>(
                                   client.get())->info().version
                             : 0;

    client.reset();
    internal::finish(server);
    result = D_TESTS_NET_CHECK(opened,
                               "a verified connect completes its handshake") &&
             result;
    result = D_TESTS_NET_CHECK( (crossed)                     &&
                                (server.received == "hello")  &&
                                (server.outcome == net::DIoError::none),
                                "bytes cross both ways") && result;
    result = D_TESTS_NET_CHECK(version >= D_TLS_VERSION_TLS1_2,
                               "the protocol is TLS 1.2 or later") && result;

    return result;
}

/*
tests_tls_hostname
  Tests the following:
  - a server name the certificate carries verifies
  - a name it does not carry is refused at connect, as access denied
*/
bool
tests_tls_hostname()
{
    internal::DServer    named;
    internal::DServer    wrong;
    net::DTlsConnector<> good;
    net::DTlsConnector<> bad;
    net::DOpenResult     client;
    net::DOpenResult     refused;
    bool                 result = true;

    good.set_server_name("localhost");
    bad.set_server_name("example.com");

    const bool started = ( (internal::trusting(good))  &&
                           (internal::trusting(bad))   &&
                           (internal::start(named))    &&
                           (internal::start(wrong)) );
    const bool matched = ( (started)                                      &&
                           (good.connect(named.acceptor.local_endpoint(),
                                         client) == net::DIoError::none)  &&
                           (internal::exchange(*client)) );
    const net::DIoError::value mismatched =
        (started) ? bad.connect(wrong.acceptor.local_endpoint(),
                                refused)
                  : net::DIoError::unknown;

    client.reset();
    internal::finish(named);
    internal::finish(wrong);
    result = D_TESTS_NET_CHECK(matched,
                               "a name the certificate carries verifies")  &&
             result;
    result = D_TESTS_NET_CHECK( (mismatched == net::DIoError::access_denied)  &&
                                (!refused.ok())                               &&
                                (refused.error == net::DIoError::access_denied),
                                "a name it lacks is refused at connect")   &&
             result;

    return result;
}

/*
tests_tls_untrusted
  Tests the following:
  - with only the system's trust anchors, the self-signed certificate is
    refused at connect, and the server's first read fails
*/
bool
tests_tls_untrusted()
{
    internal::DServer    server;
    net::DTlsConnector<> connector;
    net::DOpenResult     client;
    bool                 result = true;

    const bool                 started = internal::start(server);
    const net::DIoError::value refused =
        (started) ? connector.connect(server.acceptor.local_endpoint(),
                                      client)
                  : net::DIoError::unknown;

    client.reset();
    internal::finish(server);
    result = D_TESTS_NET_CHECK( (refused == net::DIoError::access_denied) &&
                                (client.get() == D_NULLPTR),
                                "an untrusted certificate is refused")        &&
             result;

    // the server's first read fails with the handshake, and reads nothing
    const bool read_failed = ( started                                  &&
                               (server.outcome != net::DIoError::none)  &&
                               server.received.empty() );

    result = D_TESTS_NET_CHECK(read_failed,
                               "the server's read fails with the handshake")  &&
             result;

    return result;
}

/*
tests_tls_verify_off
  Tests the following:
  - with verification off, the self-signed certificate is accepted
  - so is a server name that is neither a host name nor an address, which
    goes unsent, where verified names would refuse it
*/
bool
tests_tls_verify_off()
{
    internal::DServer    server;
    internal::DServer    odd;
    net::DTlsConnector<> connector;
    net::DTlsConnector<> verifying;
    net::DOpenResult     client;
    net::DOpenResult     refused;
    bool                 result = true;

    connector.set_verify(false);

    const bool started = internal::start(server);
    const bool crossed = ( (started)              &&
                           (connector.connect(server.acceptor
                                              .local_endpoint(),
                                              client) ==
                            net::DIoError::none)  &&
                           (internal::exchange(*client)) );

    client.reset();
    internal::finish(server);
    connector.set_server_name("not a host!");
    verifying.set_server_name("not a host!");

    const bool unnamed =
        ( (internal::start(odd))                              &&
          (verifying.connect(odd.acceptor.local_endpoint(),
                             refused) ==
           net::DIoError::invalid_argument)                   &&
          (refused.error == net::DIoError::invalid_argument)  &&
          (connector.connect(odd.acceptor.local_endpoint(),
                             client) == net::DIoError::none)  &&
          (internal::exchange(*client)) );

    client.reset();
    internal::finish(odd);
    result = D_TESTS_NET_CHECK(crossed,
                               "unverified, the connection still carries "
                               "bytes") && result;
    result = D_TESTS_NET_CHECK(unnamed,
                               "a name that is no host goes unsent") &&
             result;

    return result;
}

/*
tests_tls_versions
  Tests the following:
  - a client that settles for TLS 1.2 agrees it with a server that offers
    no more
  - one that will have no less than TLS 1.3 is refused at connect, as a
    protocol error, and the server's first read fails
*/
bool
tests_tls_versions()
{
    internal::DServer    older;
    internal::DServer    oldest;
    net::DTlsConnector<> settling;
    net::DTlsConnector<> demanding;
    net::DOpenResult     client;
    net::DOpenResult     refused;
    bool                 result = true;

    older.acceptor.context().config().max_version  = D_TLS_VERSION_TLS1_2;
    oldest.acceptor.context().config().max_version = D_TLS_VERSION_TLS1_2;
    settling.set_verify(false);
    demanding.set_verify(false);
    demanding.context().set_min_version(net::DTlsContext::DVersion::tls1_3);

    const bool                 started  = ( (internal::start(older)) &&
                                            (internal::start(oldest)) );
    const bool                 settled  =
        ( (started)                                          &&
          (settling.connect(older.acceptor.local_endpoint(),
                            client) == net::DIoError::none)  &&
          (static_cast<net::DTlsConnection*>(client.get())
           ->info().version == D_TLS_VERSION_TLS1_2)         &&
          (internal::exchange(*client)) );
    const net::DIoError::value demanded =
        (started) ? demanding.connect(oldest.acceptor.local_endpoint(),
                                      refused)
                  : net::DIoError::unknown;

    client.reset();
    internal::finish(older);
    internal::finish(oldest);
    result = D_TESTS_NET_CHECK(settled,
                               "TLS 1.2 is agreed where it is all a server "
                               "offers") && result;
    result = D_TESTS_NET_CHECK( (demanded == net::DIoError::protocol)       &&
                                (refused.error == net::DIoError::protocol)  &&
                                (oldest.outcome != net::DIoError::none),
                                "a client that will have TLS 1.3 is refused") &&
             result;

    return result;
}

/*
tests_tls_closing
  Tests the following:
  - shutdown(WRITE) says close_notify, which the server reads as the end of
    the stream, and reading goes on: the answer still arrives
  - close() says close_notify too, which the server reads as the end, then
    closes the transport, after which the connection reads nothing
*/
bool
tests_tls_closing()
{
    typedef net::DTlsConnector<internal::DCountingConnector> counting_tls;

    int                                closes    = 0;
    internal::DServer                  polite;
    internal::DServer                  closing;
    net::DTlsConnector<>               connector;
    const internal::DCountingConnector transport(&closes);
    counting_tls                       counting(transport);
    net::DOpenResult                   client;
    char                               buffer[8] = { 0 };
    bool                               result    = true;

    connector.set_verify(false);
    counting.set_verify(false);

    const bool half =
        ( (internal::start(polite))                           &&
          (connector.connect(polite.acceptor.local_endpoint(),
                             client) == net::DIoError::none)  &&
          (net::write_all(*client,
                          "hello",
                          5u) == net::DIoError::none)         &&
          (client->shutdown(net::DShutdownMode::write) ==
           net::DIoError::none)                               &&
          (net::read_exactly(*client,
                             buffer,
                             5u) == net::DIoError::none)      &&
          (std::memcmp(buffer,
                       "world",
                       5u) == 0) );

    client.reset();
    internal::finish(polite);

    const bool opened =
        ( (internal::start(closing))                         &&
          (counting.connect(closing.acceptor.local_endpoint(),
                            client) == net::DIoError::none)  &&
          (internal::exchange(*client)) );

    // only a connection opened has anything to close
    if (opened)
    {
        client->close();
    }

    const bool closed = ( (opened)                                        &&
                          (closes == 1)                                   &&
                          (internal::shut(client->read(buffer,
                                                       sizeof(buffer))))  &&
                          (!client->is_open()) );

    client.reset();
    internal::finish(closing);
    result = D_TESTS_NET_CHECK( (half) &&
                                (polite.ended),
                                "shutdown(WRITE) ends the stream, and reads go "
                                "on") && result;
    result = D_TESTS_NET_CHECK( (closed) &&
                                (closing.ended),
                                "close() ends the stream, then closes the "
                                "transport") && result;

    return result;
}

/*
tests_tls_truncation
  Tests the following:
  - a server that drops its connection without close_notify has truncated
    it: the client's next read fails as a closed connection, and the
    connection, open until then, is open no longer
*/
bool
tests_tls_truncation()
{
    internal::DServer    rude;
    net::DTlsConnector<> connector;
    net::DOpenResult     client;
    char                 buffer[8] = { 0 };
    bool                 result    = true;

    connector.set_verify(false);
    rude.abrupt = true;

    const bool opened = ( (internal::start(rude))  &&
                          (connector.connect(rude.acceptor.local_endpoint(),
                                             client) ==
                           net::DIoError::none)    &&
                          (client->is_open())      &&
                          (internal::exchange(*client)) );
    const bool cut    = ( (opened)                 &&
                          (client->read(buffer,
                                        sizeof(buffer)).error ==
                           net::DIoError::closed)  &&
                          (!client->is_open()) );

    client.reset();
    internal::finish(rude);
    result = D_TESTS_NET_CHECK(cut,
                               "a dropped connection is truncated") && result;

    return result;
}

/*
tests_tls_outlives
  Tests the following:
  - a connection outlives the connector and the context it was made with,
    carrying bytes after both are gone
  - a context changed after a connection is made leaves the connection as
    it was
*/
bool
tests_tls_outlives()
{
    internal::DServer server;
    net::DOpenResult  client;
    bool              result = true;

    const bool started = internal::start(server);

    // the connector, and its context, end here
    {
        net::DTlsConnector<> connector;

        // a connector trusting the certificate connects, then changes
        if ( (started) &&
             (internal::trusting(connector)) )
        {
            (void)connector.connect(server.acceptor.local_endpoint(),
                                    client);
        }

        connector.context().set_min_version(net::DTlsContext::DVersion::tls1_3);
    }

    const bool crossed = ( (client.ok()) &&
                           (internal::exchange(*client)) );

    client.reset();
    internal::finish(server);
    result = D_TESTS_NET_CHECK(crossed,
                               "a connection outlives its connector") &&
             result;

    return result;
}

/*
tests_tls_alpn
  Tests the following:
  - what no call sets is set through config(): both ends offer ALPN, the
    server chooses, and the client's info() reports the choice, the
    version, and the server's certificate
*/
bool
tests_tls_alpn()
{
    static const unsigned char PROTOCOLS[] =
    {
        2, 'h', '2',
        8, 'h', 't', 't', 'p', '/', '1', '.', '1'
    };
    const ::dj_pack_bytes       alpn        = { PROTOCOLS,
                                               sizeof(PROTOCOLS) };
    internal::DServer    server;
    net::DTlsConnector<> connector;
    net::DOpenResult     client;
    bool                 result = true;

    server.acceptor.context().config().alpn = alpn;
    connector.context().config().alpn       = alpn;

    const bool        started = ( (internal::trusting(connector)) &&
                                  (internal::start(server)) );
    const bool        opened  =
        ( (started) &&
          (connector.connect(server.acceptor.local_endpoint(),
                             client) == net::DIoError::none) );
    const ::dj_tls_info info   =
        (opened) ? static_cast<net::DTlsConnection*>(client.get())->info()
                 : ::dj_tls_info();
    const bool        crossed = ( (opened) &&
                                  (internal::exchange(*client)) );

    client.reset();
    internal::finish(server);
    result = D_TESTS_NET_CHECK( (crossed)                                &&
                                (std::string(info.alpn,
                                             info.alpn_length) == "h2")  &&
                                (info.version >= D_TLS_VERSION_TLS1_2)   &&
                                (info.has_peer_certificate),
                                "ALPN set through config() is agreed") &&
             result;

    return result;
}

/*
tests_tls_upgrade
  Tests the following:
  - a plaintext connection that has asked for TLS runs it in place, each
    end adopting its own connection, and the server's certificate is
    verified against the address
*/
bool
tests_tls_upgrade()
{
    internal::DUpgrader server;
    net::DTcpConnector plain;
    net::DTlsContext   context(net::DTlsContext::DRole::client);
    net::DOpenResult   client;
    char               go[4]  = { 0 };
    bool               result = true;

    const bool started = ( (internal::start_upgrader(server)) &&
                           (context.use_verify_file(
                                        internal::pem().certificate) ==
                            net::DIoError::none) );
    const bool asked   =
        ( (started)                                               &&
          (plain.connect(server.acceptor.local_endpoint(),
                         client) == net::DIoError::none)          &&
          (net::write_all(*client,
                          "STARTTLS\r\n",
                          10u) == net::DIoError::none)            &&
          (net::read_exactly(*client,
                             go,
                             sizeof(go)) == net::DIoError::none)  &&
          (std::memcmp(go,
                       "GO\r\n",
                       sizeof(go)) == 0) );
    const bool secured =
        ( (asked)                                                      &&
          (net::DTlsConnection::adopt(client.release(),
                                      context,
                                      "127.0.0.1",
                                      client) == net::DIoError::none)  &&
          (static_cast<net::DTlsConnection*>(client.get())
           ->handshake() == net::DIoError::none)                       &&
          (internal::exchange(*client)) );

    client.reset();
    internal::finish_upgrader(server);
    result = D_TESTS_NET_CHECK( (secured)                     &&
                                (server.received == "hello")  &&
                                (server.outcome == net::DIoError::none),
                                "a plaintext connection upgrades in place") &&
             result;

    return result;
}

#if (D_MOVE_ENABLED == 1)
/*
tests_tls_moves
  Tests the following:
  - the named constructors return valid contexts, which move
  - a context made live moves with its live context, by construction and
    by assignment, which lets go of the one assigned over; where it goes,
    it runs TLS over a connection it adopts
  - an acceptor takes a configured context by move, and accept returns its
    result by value
*/
bool
tests_tls_moves()
{
    net::DTlsContext client = net::DTlsContext::client();
    net::DTlsContext server = net::DTlsContext::server();
    net::DTlsContext live(net::DTlsContext::DRole::client);
    bool             result = true;

    result = D_TESTS_NET_CHECK( (client.is_valid()) &&
                                (server.is_valid()),
                                "the named constructors make valid contexts") &&
             result;
    live.set_verify_peer(false);

    const bool       made = ( (live.prepare() == net::DIoError::none) &&
                              (client.prepare() == net::DIoError::none) );
    net::DTlsContext carried(std::move(live));

    client = std::move(carried);

    internal::DServer  listening;
    net::DTcpConnector plain;
    net::DOpenResult   opened;
    const bool         crossed =
        ( (made)                                                       &&
          (internal::start(listening))                                 &&
          (plain.connect(listening.acceptor.local_endpoint(),
                         opened) == net::DIoError::none)               &&
          (net::DTlsConnection::adopt(opened.release(),
                                      client,
                                      "127.0.0.1",
                                      opened) == net::DIoError::none)  &&
          (internal::exchange(*opened)) );

    opened.reset();
    internal::finish(listening);
    result = D_TESTS_NET_CHECK( (crossed)           &&
                                (!live.is_valid())  &&
                                (!carried.is_valid()),
                                "a live context moves, and runs TLS where it "
                                "goes") && result;

    const bool             loaded   =
        ( (server.use_certificate_file(internal::pem().certificate) ==
           net::DIoError::none) &&
          (server.use_private_key_file(internal::pem().key) ==
           net::DIoError::none) );
    net::DTlsAcceptor<>    taking(std::move(server));
    const bool             bound    =
        ( (loaded)                                                  &&
          (taking.bind(net::DEndpoint("127.0.0.1",
                                      0u)) == net::DIoError::none)  &&
          (plain.connect(taking.local_endpoint(),
                         opened) == net::DIoError::none) );
    const net::DOpenResult accepted =
        (bound) ? taking.accept()
                : net::DOpenResult(net::DIoError::unknown);

    result = D_TESTS_NET_CHECK( (accepted.ok()) &&
                                (!server.is_valid()),
                                "an acceptor takes a context by move, and "
                                "accepts by value") && result;

    return result;
}

/*
tests_tls_moving
  Tests the following:
  - connect returns its result by value, and a TLS connection moves: the
    one moved to carries the bytes, and the one moved from is closed - it
    reads, writes, handshakes and shuts down nothing, has no session, tells
    nothing, and has no endpoints
  - assigning a connection over another releases the other, whose server
    finds it dropped, and close() reaches the server of the one assigned
*/
bool
tests_tls_moving()
{
    internal::DServer    first;
    internal::DServer    second;
    net::DTlsConnector<> connector;
    char                 byte   = 0;
    bool                 result = true;

    connector.set_verify(false);

    const bool       started = ( (internal::start(first)) &&
                                 (internal::start(second)) );
    net::DOpenResult one     =
        (started) ? connector.connect(first.acceptor.local_endpoint())
                  : net::DOpenResult(net::DIoError::unknown);
    net::DOpenResult two     =
        (started) ? connector.connect(second.acceptor.local_endpoint())
                  : net::DOpenResult(net::DIoError::unknown);

    // without both connections there is nothing to move
    if ( (!one.ok()) ||
         (!two.ok()) )
    {
        one.reset();
        two.reset();
        internal::finish(first);
        internal::finish(second);

        return D_TESTS_NET_CHECK(false,
                                 "two connections to move");
    }

    net::DTlsConnection& from  = *static_cast<net::DTlsConnection*>(one.get());
    net::DTlsConnection& over  = *static_cast<net::DTlsConnection*>(two.get());
    net::DTlsConnection  moved(std::move(from));
    const bool empty   =
        ( (!from.is_open())                            &&
          (internal::shut(from.read(&byte,
                                    1u)))              &&
          (internal::shut(from.write(&byte,
                                     1u)))             &&
          (from.handshake() == net::DIoError::closed)  &&
          (from.shutdown(net::DShutdownMode::write) ==
           net::DIoError::closed)                      &&
          (from.session() == D_NULLPTR)                &&
          (from.info().version == D_TLS_VERSION_NONE)  &&
          (from.remote_endpoint().port == 0u)          &&
          (from.local_endpoint().port == 0u) );
    const bool carried = internal::exchange(moved);

    over = std::move(moved);
    over.close();
    one.reset();
    two.reset();
    internal::finish(first);
    internal::finish(second);
    result = D_TESTS_NET_CHECK(empty,
                               "a connection moved from is closed") && result;
    result = D_TESTS_NET_CHECK( (carried) &&
                                (first.ended),
                                "the connection moved to carries the bytes, "
                                "and closes") && result;
    result = D_TESTS_NET_CHECK(second.outcome != net::DIoError::none,
                               "assigning over a connection releases it") &&
             result;

    return result;
}
#endif  // D_MOVE_ENABLED

/*
tests_tls_spec
  The suite as DTest runs it: one block, a row for each test, in the order
they ran in.
*/
const struct dj_test_module_spec*
tests_tls_spec()
{
    static const struct dj_test_case_spec ROWS[] =
    {
        D_TEST_CASE(tests_tls_context,
                    "contexts"),
        D_TEST_CASE(tests_tls_prepare,
                    "preparing"),
        D_TEST_CASE(tests_tls_settings,
                    "settings"),
        D_TEST_CASE(tests_tls_naming,
                    "naming"),
        D_TEST_CASE(tests_tls_remaking,
                    "remaking"),
        D_TEST_CASE(tests_tls_identity,
                    "identities"),
        D_TEST_CASE(tests_tls_adopt,
                    "adopting"),
        D_TEST_CASE(tests_tls_loopback,
                    "loopback"),
        D_TEST_CASE(tests_tls_hostname,
                    "server names"),
        D_TEST_CASE(tests_tls_untrusted,
                    "untrusted"),
        D_TEST_CASE(tests_tls_verify_off,
                    "verify off"),
        D_TEST_CASE(tests_tls_versions,
                    "versions"),
        D_TEST_CASE(tests_tls_closing,
                    "closing"),
        D_TEST_CASE(tests_tls_truncation,
                    "truncation"),
        D_TEST_CASE(tests_tls_outlives,
                    "outliving"),
        D_TEST_CASE(tests_tls_alpn,
                    "ALPN"),
        D_TEST_CASE(tests_tls_upgrade,
                    "upgrades"),
#if (D_MOVE_ENABLED == 1)
        D_TEST_CASE(tests_tls_moves,
                    "moves"),
        D_TEST_CASE(tests_tls_moving,
                    "moving"),
#endif  // D_MOVE_ENABLED
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "tls",
          "TLS over loopback, in the OpenSSL-family engine",
          ROWS,
          sizeof(ROWS) / sizeof(ROWS[0]) }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "cpp_net_tls",
        "net/tls/tls.hpp: the TLS layer",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0])
    };

    return &MODULE;
}

NS_END  // testing
NS_END  // djinterp


#endif  // D_INTERNAL_NET_HAS_INT64
