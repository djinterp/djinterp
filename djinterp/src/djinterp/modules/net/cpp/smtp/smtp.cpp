/*******************************************************************************
* djinterp [net]                                                        smtp.cpp
*
* djinterp SMTP - C++ facade implementation.
*   Lowering and lifting between the facade's owning types and the kernel's
* borrowed ones, the TLS contexts the facade makes and keeps for as long as
* the sessions made from them, and the server's accept loop over a tcp.h
* listener and its session threads. Every function the C kernel calls back
* into is guarded, so no exception reaches C (and from C++11 each is
* noexcept besides).
*   C++98 and later: the guards call named function objects, the server's
* threads, lock and condition are dmutex.h's, and the state the sessions
* share is counted by hand where std::shared_ptr counted it. Empty where the
* header is: without a 64-bit integer type.
*
*
* path:      /src/djinterp/modules/net/cpp/smtp/smtp.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.26
*                                                            revised: 2026.12.07
*******************************************************************************/
#include "../../../../../../inc/djinterp/modules/net/cpp/smtp/smtp.hpp"  // corresponding header

// the header's 64-bit floor
#if (D_INTERNAL_NET_HAS_INT64 == 1)

// std
#include <algorithm>  // std::swap
#include <cstddef>    // std::size_t
#include <cstdio>     // std::sprintf
#include <cstring>    // std::memcpy
#include <new>        // std::nothrow
#include <string>     // std::string
#include <vector>     // std::vector
// djinterp
#include "../../../../../../inc/djinterp/c/sync/dmutex.h"  // threads, lock
#include "../../../../../../inc/djinterp/env/cpp/env_cpp98.h"      // exceptions
#include "../../../../../../inc/djinterp/modules/net/cpp/net_common.hpp"  // connections
#include "../../../../../../inc/djinterp/modules/net/c/smtp/smtp.h"  // the kernel
#include "../../../../../../inc/djinterp/modules/net/c/tls/tls.h"  // TLS
#include "../../../../../../inc/djinterp/modules/net/c/tls/tls_openssl.h"  // the engine
#include "../../../../../../inc/djinterp/modules/net/c/tcp/tcp.h"  // TCP
#include "../../../../../../inc/djinterp/modules/net/env/tcp/env_tcp.h"  // D_ENV_TCP_HAS_UNIX


NS_DJINTERP
NS_NET
D_NAMESPACE(smtp)

NS_INTERNAL

    // DClientState
    //   struct: a kernel client; when attached, the connection it reads
    // through, which it owns, and the adapter that makes a C connection of
    // it; the host open() connected to; the TLS context the facade made
    // for the kernel's TLS session, which must outlive it; and the last
    // send's report. Heap-allocated, so the kernel's pointers into it stay
    // valid however the owning client moves.
    struct DClientState
    {
        /**
         * @brief Makes a closed state: a kernel client initialized, no
         *        connection, host, context or report.
         */
        DClientState()
            : kernel(),
              stream(D_NULLPTR),
              adapter(D_NULLPTR),
              host(),
              context(D_NULLPTR),
              lease(),
              report()
        {
            ::d_smtp_client_init(&kernel);
        }

        /**
         * @brief Closes the kernel's session and an attached client's stream,
         *        and releases what the facade made for it.
         */
        ~DClientState();

        ::dj_smtp_client           kernel;
        net::DConnection*          stream;   // owned; null unless attached
        net::DCConnectionAdapter*  adapter;  // owned; over `stream`
        std::string                host;     // open()'s; empty if attached
        ::dj_tls_context*          context;  // owned; null unless made
        DTlsLease                  lease;    // held while TLS may use it
        DSendReport                report;   // the last send's

    private:
        D_DELETED_FN(DClientState(const DClientState&))
        D_DELETED_FN(DClientState& operator=(const DClientState&))
    };

    // DServerState
    //   struct: everything the accept loop and its sessions share: the
    // TLS context the server's sessions make TLS with - the caller's, or
    // `made`, which the state owns - among it. The server holds one count
    // and each running session one; whoever lets the last go deletes it, so
    // a session finishing after the server is gone still has its lock and
    // condition to signal, and its context.
    struct DServerState
    {
        /**
         * @brief Makes a server's shared state: copies of the options and the
         *        handler, a kernel configuration still to make, a closed
         *        listener, no context, and one count, the server's.
         *
         * @param[in] _options  the options, copied.
         * @param[in] _handler  the handler, copied.
         */
        DServerState(
            const DServerOptions& _options,
            const DServerHandler& _handler
        )
            : options(_options),
              handler(_handler),
              config(),
              listener(),
              made(),
              tls(D_NULLPTR),
              port(0u),
              stopping(false),
              active(0u),
              running(false),
              counts(1u)
        {
            ::d_tcp_listener_init(&listener);
            (void)::d_mutex_init(&mutex);
            (void)::d_cond_init(&changed);
        }

        /**
         * @brief Releases a context the state made, once no session can use it,
         *        and the lock and the condition.
         */
        ~DServerState()
        {
            // the context goes once no session can use it
            if (tls == &made)
            {
                ::d_tls_context_destroy(&made);
            }

            (void)::d_cond_destroy(&changed);
            (void)::d_mutex_destroy(&mutex);
        }

        DServerOptions          options;
        DServerHandler          handler;
        ::dj_smtp_server_config config;
        ::dj_tcp_listener       listener;
        ::dj_tls_context        made;      // the context made from options
        const ::dj_tls_context* tls;       // the context in use, or null
        unsigned int            port;      // bound by listen()
        bool                    stopping;  // under mutex
        std::size_t             active;    // under mutex
        bool                    running;   // under mutex
        std::size_t             counts;    // under mutex
        mutable dj_mutex_t      mutex;
        dj_cond_t               changed;

    private:
        D_DELETED_FN(DServerState(const DServerState&))
        D_DELETED_FN(DServerState& operator=(const DServerState&))
    };

    /**
     * @brief Takes one count on a server state, under its mutex.
     *
     * @param[in,out] _state  the state.
     */
    static
    void
    hold(
        DServerState* _state
    ) D_NOEXCEPT
    {
        (void)::d_mutex_lock(&_state->mutex);
        _state->counts += 1u;
        (void)::d_mutex_unlock(&_state->mutex);

        return;
    }

    /**
     * @brief Gives one count back, under the state's mutex; giving back the
     *        last deletes the state, which no one else can reach by then.
     *
     * @param[in,out] _state  the state; deleted with the last count.
     */
    static
    void
    release(
        DServerState* _state
    ) D_NOEXCEPT
    {
        (void)::d_mutex_lock(&_state->mutex);
        _state->counts -= 1u;

        const bool last = (_state->counts == 0u);

        (void)::d_mutex_unlock(&_state->mutex);

        // the last count deletes; no one else can reach the state now
        if (last)
        {
            delete _state;
        }

        return;
    }

#if D_ENV_CPP98_HAS_EXCEPTION

    /**
     * @brief Calls `_callable` on behalf of the C kernel; an exception must not
     *        cross into C, so one becomes `_fallback`.
     *
     * @param[in] _fallback  what to return when `_callable` throws.
     * @param[in] _callable  the function object to call.
     * @return `_callable`'s result; `_fallback` when it throws.
     */
    template<typename Result,
             typename Callable>
    static
    Result
    guarded(
        Result          _fallback,
        const Callable& _callable
    ) D_NOEXCEPT
    {
        try
        {
            return _callable();
        }
        catch (...)
        {
            return _fallback;
        }
    }

#else

    /**
     * @brief Calls `_callable` on behalf of the C kernel; without exceptions
     *        there is nothing to catch.
     *
     * @param[in] _fallback  unused: nothing can throw.
     * @param[in] _callable  the function object to call.
     * @return `_callable`'s result.
     */
    template<typename Result,
             typename Callable>
    static
    Result
    guarded(
        Result          _fallback,
        const Callable& _callable
    ) D_NOEXCEPT
    {
        (void)_fallback;

        return _callable();
    }

#endif  // D_ENV_CPP98_HAS_EXCEPTION

    /**
     * @brief A string's text, or null when it is empty.
     *
     * @param[in] _text  the string.
     * @return its text; NULL when it is empty.
     */
    static
    const char*
    optional(
        const std::string& _text
    ) D_NOEXCEPT
    {
        return (_text.empty()) ? D_NULLPTR
                               : _text.c_str();
    }

    /**
     * @brief An unsigned number in decimal; std::to_string is C++11's.
     *
     * @param[in] _number  the number.
     * @return the text.
     */
    static
    std::string
    decimal(
        unsigned int _number
    )
    {
        char      digits[24] = {};
        const int length     = std::sprintf(digits,
                                            "%u",
                                            _number);

        return std::string(digits,
                           static_cast<std::size_t>(length));
    }

    /**
     * @brief A kernel error, and the reply that explains it if any, as the
     *        unexpected half of a result.
     *
     * @param[in] _code   the kernel's error.
     * @param[in] _reply  the reply that explains it; NULL for none.
     * @return the failure, as a result's unexpected half.
     */
    static
    ::re_std::unexpected<DFailure>
    fail(
        ::dj_smtp_error        _code,
        const ::dj_smtp_reply* _reply
    )
    {
        DFailure lifted;

        lifted.code = static_cast<smtp::DError::value>(_code);

        // the reply that explains it, when there was one
        if (_reply)
        {
            lifted.server_reply = smtp::DReply(*_reply);
        }

        return ::re_std::unexpected<DFailure>(lifted);
    }

    /**
     * @brief A command's outcome: the reply, or the failure.
     *
     * @param[in] _code   the kernel's outcome.
     * @param[in] _reply  the reply it left.
     * @return the reply when the command succeeded; the failure, with the reply
     *         in it, otherwise.
     */
    static
    DReplyResult
    finish(
        ::dj_smtp_error        _code,
        const ::dj_smtp_reply& _reply
    )
    {
        // a failed command carries its reply in the failure
        if (_code != D_SMTP_OK)
        {
            return fail(_code,
                        &_reply);
        }

        return smtp::DReply(_reply);
    }

    // DStreamClose
    //   struct: an attached connection's close, as a function object the
    // guard can make.
    struct DStreamClose
    {
        /**
         * @brief Closes the attached connection.
         *
         * @return true: always.
         */
        bool operator()() const
        {
            stream->close();

            return true;
        }

        net::DConnection* stream;
    };

    /**
     * @brief Closes the connection a client was attached to, if any; the kernel
     *        leaves an attached connection to its owner, which the facade is.
     *
     * @param[in,out] _state  the state.
     */
    static
    void
    close_stream(
        DClientState* _state
    ) D_NOEXCEPT
    {
        // only an attached client has a stream of its own
        if (_state->stream)
        {
            const DStreamClose call = { _state->stream };

            (void)guarded(false,
                          call);
        }

        return;
    }

    /*
    DClientState::~DClientState
      Closes the kernel's session and an attached client's stream, deletes the
    adapter and the stream, then the context, which goes after the TLS session
    made from it.
    */
    DClientState::~DClientState()
    {
        ::d_smtp_client_close(&kernel);
        close_stream(this);
        delete adapter;
        delete stream;

        // the context goes after the TLS session made from it
        if (context)
        {
            ::d_tls_context_destroy(context);
            delete context;
        }
    }

    /**
     * @brief A context of the TLS kernel for `_role`, made in `_out` from
     *        `_options` with the OpenSSL-family engine: a client checks the
     *        server, unless told not to, against the CA file or else the
     *        system's trust store; a server presents its certificate and key.
     *
     * @param[out] _out      the context to make in.
     * @param[in]  _options  the options it is made from.
     * @param[in]  _role     the role, client or server.
     * @return D_SMTP_OK, or the error that stopped it.
     */
    static
    ::dj_smtp_error
    make_context(
        ::dj_tls_context*  _out,
        const DTlsOptions& _options,
        ::dj_tls_role      _role
    ) D_NOEXCEPT
    {
        const ::dj_tls_engine* const engine = ::d_tls_engine_openssl();
        ::dj_tls_config              config = ::dj_tls_config();

        // a build without the engine has no TLS to make
        if (!engine)
        {
            return D_SMTP_ERROR_UNSUPPORTED;
        }

        ::d_tls_config_init(&config,
                            _role);

        if (_role == D_TLS_ROLE_CLIENT)
        {
            config.verify           = (_options.verify_peer)
                                          ? D_TLS_VERIFY_REQUIRED
                                          : D_TLS_VERIFY_NONE;
            config.verify_hostname  = _options.verify_peer;
            config.use_system_trust = _options.ca_file.empty();
            config.ca_file          = optional(_options.ca_file);
        }
        else
        {
            config.certificate_file = optional(_options.certificate_file);
            config.private_key_file = optional(_options.private_key_file);
        }

        return ::d_smtp_error_from_tls(::d_tls_context_init(_out,
                                                            engine,
                                                            &config),
                                       D_NET_OK);
    }

    /**
     * @brief The context a client's TLS is made with: the caller's own, or one
     *        made now from `_options`, on the heap so it never moves, and
     *        handed back in *_made for keep_context to decide its fate.
     *
     * @param[in]  _options  the options, which may name a context of the
     *                       caller's or lend one.
     * @param[out] _made     receives the context made now, or NULL for none.
     * @param[out] _error    receives why there is none.
     * @return the context to use; NULL when none can be had.
     *
     * Null, with the reason in *_error, when none can be had.
     */
    static
    const ::dj_tls_context*
    client_context(
        const DTlsOptions& _options,
        ::dj_tls_context** _made,
        ::dj_smtp_error*   _error
    ) D_NOEXCEPT
    {
        *_made  = D_NULLPTR;
        *_error = D_SMTP_OK;

        // a context of the caller's own is used as it is
        if (_options.context)
        {
            return _options.context;
        }

        // so is a DTlsContext's, lent; the caller holds the lease
        if (_options.lease.get())
        {
            return _options.lease.get();
        }

        ::dj_tls_context* const made = new (std::nothrow) ::dj_tls_context();

        *_error = (made) ? make_context(made,
                                        _options,
                                        D_TLS_ROLE_CLIENT)
                         : D_SMTP_ERROR_OUT_OF_MEMORY;

        // a context not made holds nothing to release
        if (*_error != D_SMTP_OK)
        {
            delete made;

            return D_NULLPTR;
        }

        *_made = made;

        return made;
    }

    /**
     * @brief The kernel's options for `_options`, all but the context, which
     *        client_context finds.
     *
     * @param[out] _out      receives the kernel's options.
     * @param[in]  _options  the options they come from.
     *
     * The strings stay `_options`'s.
     */
    static
    void
    kernel_options(
        ::dj_smtp_client_options* _out,
        const DClientOptions&     _options
    ) D_NOEXCEPT
    {
        ::d_smtp_client_options_init(_out);
        _out->host                = _options.host.c_str();
        _out->port                = _options.port;
        _out->security            = static_cast< ::dj_smtp_security>(
                                        _options.mode);
        _out->server_name         = optional(_options.tls.server_name);
        _out->helo_domain         = optional(_options.helo_domain);
        _out->connect_timeout_ms  = _options.connect_timeout_ms;
        _out->io_timeout_ms       = _options.io_timeout_ms;
        _out->allow_insecure_auth = _options.allow_insecure_auth;
        _out->dialect             = static_cast< ::dj_smtp_dialect>(
                                        _options.dialect);
        _out->local               = _options.local;

        return;
    }

    /**
     * @brief Releases a context the facade made; null is ignored.
     *
     * @param[in,out] _made  the context; NULL is ignored.
     */
    static
    void
    drop_context(
        ::dj_tls_context* _made
    ) D_NOEXCEPT
    {
        // only a context made has anything to release
        if (_made)
        {
            ::d_tls_context_destroy(_made);
            delete _made;
        }

        return;
    }

    /**
     * @brief What a kernel call that may make TLS leaves of the context the
     *        facade made for it: kept, for as long as the state, when the call
     *        made the kernel's TLS session from it - the client had none
     *        before, and has one now - and released otherwise.
     *
     * @param[in,out] _state    the client state.
     * @param[in,out] _made     the context made for the call; NULL for none.
     * @param[in]     _had_tls  whether the client had TLS before the call.
     *
     * An earlier context goes then, as no session can use it any more.
     */
    static
    void
    keep_context(
        DClientState*     _state,
        ::dj_tls_context* _made,
        bool              _had_tls
    ) D_NOEXCEPT
    {
        // the call made the session from it: it stays, the old one goes
        if ( (_made)     &&
             (!_had_tls) &&
             (_state->kernel.has_tls) )
        {
            std::swap(_state->context,
                      _made);
        }

        drop_context(_made);

        return;
    }

    /**
     * @brief A kernel session view as an owning session.
     *
     * @param[in] _info  the kernel's view of the session.
     * @return the owning session.
     */
    static
    DSession
    lift(
        const ::dj_smtp_session_info& _info
    )
    {
        DSession lifted;

        lifted.client_domain = (_info.client_domain) ? _info.client_domain : "";
        lifted.user          = (_info.user) ? _info.user : "";
        lifted.sender        = (_info.sender) ? _info.sender : "";
        lifted.secure        = _info.secure;
        lifted.eight_bit     = _info.eight_bit;
        lifted.utf8          = _info.utf8;

        // each recipient, owned
        for (std::size_t i = 0; i < _info.recipient_count; ++i)
        {
            lifted.recipients.push_back(std::string(_info.recipients[i]));
        }

        return lifted;
    }

    // DAskMail
    //   struct: the call of the handler's on_mail, as a function object guarded
    // can make.
    struct DAskMail
    {
        /**
         * @brief Calls the handler's on_mail with the session and the sender.
         *
         * @return the handler's reply code.
         */
        unsigned int operator()() const
        {
            return state->handler.on_mail(lift(*info),
                                          std::string(sender));
        }

        const DServerState*           state;
        const ::dj_smtp_session_info* info;
        const char*                   sender;
    };

    // DAskRcpt
    //   struct: the call of the handler's on_rcpt, as a function object guarded
    // can make.
    struct DAskRcpt
    {
        /**
         * @brief Calls the handler's on_rcpt with the session and the
         *        recipient.
         *
         * @return the handler's reply code.
         */
        unsigned int operator()() const
        {
            return state->handler.on_rcpt(lift(*info),
                                          std::string(recipient));
        }

        const DServerState*           state;
        const ::dj_smtp_session_info* info;
        const char*                   recipient;
    };

    // DAskMessage
    //   struct: the call of the handler's on_message, as a function object
    // guarded can make.
    struct DAskMessage
    {
        /**
         * @brief Calls the handler's on_message with the session and the
         *        message.
         *
         * @return the handler's reply code.
         */
        unsigned int operator()() const
        {
            return state->handler.on_message(lift(*info),
                                             re_std::string_view(data,
                                                                 length));
        }

        const DServerState*           state;
        const ::dj_smtp_session_info* info;
        const char*                   data;
        std::size_t                   length;
    };

    // DAskDeliver
    //   struct: the call of the handler's on_deliver, as a function object
    // guarded can make.
    struct DAskDeliver
    {
        /**
         * @brief Calls the handler's on_deliver with the session, the
         *        recipient's index and address, and the message.
         *
         * @return the handler's reply code.
         */
        unsigned int operator()() const
        {
            return state->handler.on_deliver(lift(*info),
                                             index,
                                             std::string(recipient),
                                             re_std::string_view(data,
                                                                 length));
        }

        const DServerState*           state;
        const ::dj_smtp_session_info* info;
        std::size_t                   index;
        const char*                   recipient;
        const char*                   data;
        std::size_t                   length;
    };

    // DAskAuth
    //   struct: the call of the handler's on_auth, as a function object guarded
    // can make.
    struct DAskAuth
    {
        /**
         * @brief Calls the handler's on_auth with the user and the secret.
         *
         * @return the handler's answer: true to accept.
         */
        bool operator()() const
        {
            return state->handler.on_auth(std::string(user),
                                          std::string(secret));
        }

        const DServerState* state;
        const char*         user;
        const char*         secret;
    };

    /**
     * @brief The kernel's MAIL callback, forwarded to the handler's on_mail; a
     *        throwing handler answers 451.
     *
     * @param[in,out] _context  the server state.
     * @param[in]     _info     the kernel's view of the session.
     * @param[in]     _sender   the sender MAIL named.
     * @return the handler's reply code; 451 when it threw.
     */
    static
    unsigned int
    on_mail(
        void*                         _context,
        const ::dj_smtp_session_info* _info,
        const char*                   _sender
    ) D_NOEXCEPT
    {
        const DAskMail call = { static_cast<const DServerState*>(_context),
                                _info,
                                _sender };

        return guarded(451u,
                       call);
    }

    /**
     * @brief The kernel's RCPT callback, forwarded to the handler's on_rcpt; a
     *        throwing handler answers 451.
     *
     * @param[in,out] _context    the server state.
     * @param[in]     _info       the kernel's view of the session.
     * @param[in]     _recipient  the recipient RCPT named.
     * @return the handler's reply code; 451 when it threw.
     */
    static
    unsigned int
    on_rcpt(
        void*                         _context,
        const ::dj_smtp_session_info* _info,
        const char*                   _recipient
    ) D_NOEXCEPT
    {
        const DAskRcpt call = { static_cast<const DServerState*>(_context),
                                _info,
                                _recipient };

        return guarded(451u,
                       call);
    }

    /**
     * @brief The kernel's callback for a message, forwarded to the handler's
     *        on_message; a throwing handler answers 451.
     *
     * @param[in,out] _context  the server state.
     * @param[in]     _info     the kernel's view of the session.
     * @param[in]     _data     the message.
     * @param[in]     _length   the message's length, in bytes.
     * @return the handler's reply code; 451 when it threw.
     */
    static
    unsigned int
    on_message(
        void*                         _context,
        const ::dj_smtp_session_info* _info,
        const char*                   _data,
        std::size_t                   _length
    ) D_NOEXCEPT
    {
        const DAskMessage call = { static_cast<const DServerState*>(
                                       _context),
                                   _info,
                                   _data,
                                   _length };

        return guarded(451u,
                       call);
    }

    /**
     * @brief The kernel's callback for each LMTP recipient's delivery,
     *        forwarded to the handler's on_deliver; a throwing handler answers
     *        451.
     *
     * @param[in,out] _context    the server state.
     * @param[in]     _info       the kernel's view of the session.
     * @param[in]     _index      the recipient's index among the session's.
     * @param[in]     _recipient  the recipient.
     * @param[in]     _data       the message.
     * @param[in]     _length     the message's length, in bytes.
     * @return the handler's reply code; 451 when it threw.
     */
    static
    unsigned int
    on_deliver(
        void*                         _context,
        const ::dj_smtp_session_info* _info,
        std::size_t                   _index,
        const char*                   _recipient,
        const char*                   _data,
        std::size_t                   _length
    ) D_NOEXCEPT
    {
        const DAskDeliver call = { static_cast<const DServerState*>(
                                       _context),
                                   _info,
                                   _index,
                                   _recipient,
                                   _data,
                                   _length };

        return guarded(451u,
                       call);
    }

    /**
     * @brief The kernel's AUTH callback, forwarded to the handler's on_auth; a
     *        throwing handler refuses.
     *
     * @param[in,out] _context  the server state.
     * @param[in]     _user     the user.
     * @param[in]     _secret   the secret.
     * @return the handler's answer; false when it threw.
     */
    static
    bool
    on_auth(
        void*       _context,
        const char* _user,
        const char* _secret
    ) D_NOEXCEPT
    {
        const DAskAuth call = { static_cast<const DServerState*>(_context),
                                _user,
                                _secret };

        return guarded(false,
                       call);
    }

    /**
     * @brief The kernel configuration, pointing into the options the state
     *        owns; its context is set by listen(), which makes it.
     *
     * @param[in,out] _state  the state, whose options the configuration points
     *                        into.
     */
    static
    void
    configure(
        DServerState& _state
    ) D_NOEXCEPT
    {
        ::d_smtp_server_config_init(&_state.config);
        _state.config.domain              = _state.options.domain.c_str();
        _state.config.max_message_size    = _state.options.max_message_size;
        _state.config.max_recipients      = _state.options.max_recipients;
        _state.config.auth_mechanisms     = _state.options.auth_mechanisms;
        _state.config.require_tls         = _state.options.require_tls;
        _state.config.require_auth        = _state.options.require_auth;
        _state.config.allow_insecure_auth = _state.options.allow_insecure_auth;
        _state.config.dialect             = static_cast< ::dj_smtp_dialect>(
                                                _state.options.dialect);

        return;
    }

    /**
     * @brief The context the server's sessions use, settled once: the caller's
     *        own, or one made from the certificate and key, or none.
     *
     * @param[in,out] _state  the state.
     * @return D_SMTP_OK; INVALID_ARGUMENT for implicit TLS with no context; the
     *         error that stopped a context being made.
     *
     * STARTTLS offers it; implicit TLS cannot do without it.
     */
    static
    ::dj_smtp_error
    server_tls(
        DServerState& _state
    ) D_NOEXCEPT
    {
        const DTlsOptions& tls  = _state.options.tls;
        ::dj_smtp_error    code = D_SMTP_OK;

        // a context of the caller's, or one made from files given
        if (tls.context)
        {
            _state.tls = tls.context;
        }
        else if (tls.lease.get())
        {
            // the state's copy of the options holds the lease
            _state.tls = tls.lease.get();
        }
        else if ( (!tls.certificate_file.empty()) ||
                  (!tls.private_key_file.empty()) )
        {
            code       = make_context(&_state.made,
                                      tls,
                                      D_TLS_ROLE_SERVER);
            _state.tls = (code == D_SMTP_OK) ? &_state.made : D_NULLPTR;
        }

        if (code != D_SMTP_OK)
        {
            return code;
        }

        // implicit TLS needs a context; STARTTLS is offered with one
        if ( (_state.options.implicit_tls) &&
             (!_state.tls) )
        {
            return D_SMTP_ERROR_INVALID_ARGUMENT;
        }

        _state.config.tls = (_state.options.implicit_tls) ? D_NULLPTR
                                                          : _state.tls;

        return D_SMTP_OK;
    }

    /**
     * @brief Why a listener would not open, in the kernel's terms: a host that
     *        does not resolve here is RESOLVE; anything else that is not the
     *        caller's or the memory's fault is TRANSPORT.
     *
     * @param[in] _error  the error the listener gave.
     * @return INVALID_ARGUMENT, OUT_OF_MEMORY, RESOLVE or TRANSPORT.
     */
    static
    ::dj_smtp_error
    listen_error(
        ::dj_net_error _error
    ) D_NOEXCEPT
    {
        switch (_error)
        {
            case D_NET_ERROR_INVALID_ARGUMENT:
                return D_SMTP_ERROR_INVALID_ARGUMENT;

            case D_NET_ERROR_OUT_OF_MEMORY:
                return D_SMTP_ERROR_OUT_OF_MEMORY;

            case D_NET_ERROR_ADDRESS_INVALID:
            case D_NET_ERROR_ADDRESS_UNAVAILABLE:
            case D_NET_ERROR_HOST_UNREACHABLE:
            case D_NET_ERROR_HOST_NOT_FOUND:
                return D_SMTP_ERROR_RESOLVE;

            default:
                break;
        }

        return D_SMTP_ERROR_TRANSPORT;
    }

    /**
     * @brief Implicit TLS: the handshake comes before the greeting (RFC 8314),
     *        and the session runs over the TLS session's view, which says
     *        close_notify as the session ends, where it still can.
     *
     * @param[in,out] _state       the server state.
     * @param[in,out] _connection  the accepted connection.
     * @param[in]     _config      the kernel's configuration.
     * @param[in]     _handler     the kernel's handler.
     */
    static
    void
    serve_implicit(
        DServerState*                   _state,
        ::dj_tcp_connection*            _connection,
        const ::dj_smtp_server_config*  _config,
        const ::dj_smtp_server_handler* _handler
    ) D_NOEXCEPT
    {
        const ::dj_pack_text none = { "",
                                     0u };
        ::dj_tls_session     tls  = ::dj_tls_session();

        // a session not made holds nothing to release
        if (::d_tls_session_init(&tls,
                                 _state->tls,
                                 &_connection->base,
                                 none) != D_TLS_OK)
        {
            return;
        }

        // a session only once TLS is up
        if (::d_tls_session_handshake(&tls) == D_TLS_OK)
        {
            (void)::d_smtp_server_session(&tls.base,
                                          _config,
                                          _handler);
        }

        // an orderly end, where TLS can still say it: a failed session
        // cannot, and one the client closed owes nothing more
        (void)::d_tls_session_shutdown(&tls);
        ::d_tls_session_destroy(&tls);

        return;
    }

    /**
     * @brief One session over an accepted connection, which it closes; then the
     *        session's count of active ones goes.
     *
     * @param[in,out] _state       the server state; its count of active
     *                             sessions goes.
     * @param[in,out] _connection  the accepted connection, which it closes.
     */
    static
    void
    serve(
        DServerState*        _state,
        ::dj_tcp_connection* _connection
    ) D_NOEXCEPT
    {
        ::dj_smtp_server_config  config  = _state->config;
        ::dj_smtp_server_handler handler = ::dj_smtp_server_handler();

        config.secure   = _state->options.implicit_tls;
        handler.context = _state;
        handler.mail    = (!_state->handler.on_mail.empty()) ? on_mail
                                                             : D_NULLPTR;
        handler.rcpt    = (!_state->handler.on_rcpt.empty()) ? on_rcpt
                                                             : D_NULLPTR;
        handler.message = (!_state->handler.on_message.empty()) ? on_message
                                                                 : D_NULLPTR;
        handler.auth    = (!_state->handler.on_auth.empty()) ? on_auth
                                                             : D_NULLPTR;
        handler.deliver = (!_state->handler.on_deliver.empty()) ? on_deliver
                                                                 : D_NULLPTR;

        // implicit TLS first, or the session over the connection itself
        if (config.secure)
        {
            serve_implicit(_state,
                           _connection,
                           &config,
                           &handler);
        }
        else
        {
            (void)::d_smtp_server_session(&_connection->base,
                                          &config,
                                          &handler);
        }

        ::d_tcp_connection_close(_connection);

        (void)::d_mutex_lock(&_state->mutex);
        _state->active -= 1u;
        (void)::d_cond_broadcast(&_state->changed);
        (void)::d_mutex_unlock(&_state->mutex);

        return;
    }

    // DSessionWork
    //   struct: what a session thread is started with: its count on the
    // state, and the accepted connection, which it owns.
    struct DSessionWork
    {
        DServerState*       state;
        ::dj_tcp_connection connection;
    };

    /**
     * @brief A session thread's body: the session, then its count back.
     *
     * @param[in,out] _work  the session's work: the state and the connection,
     *                       deleted here.
     * @return D_THREAD_SUCCESS.
     */
    static
    dj_thread_result_t
    session_main(
        void* _work
    )
    {
        DSessionWork* const work  = static_cast<DSessionWork*>(_work);
        DServerState* const state = work->state;

        serve(state,
              &work->connection);
        delete work;
        release(state);

        return D_THREAD_SUCCESS;
    }

    /**
     * @brief Whether stop() has been called, read under the lock.
     *
     * @param[in,out] _state  the state.
     * @return true once stop() was called.
     */
    static
    bool
    stopping(
        DServerState* _state
    ) D_NOEXCEPT
    {
        (void)::d_mutex_lock(&_state->mutex);

        const bool result = _state->stopping;

        (void)::d_mutex_unlock(&_state->mutex);

        return result;
    }

    /**
     * @brief Hands an accepted connection to a detached thread of its own,
     *        which holds a count on the state until its session ends.
     *
     * @param[out] _state     the state.
     * @param[in]  _accepted  the accepted connection, which the session takes.
     *
     * Without the memory or the thread for it, the connection is dropped.
     */
    static
    void
    start_session(
        DServerState*       _state,
        ::dj_tcp_connection _accepted
    ) D_NOEXCEPT
    {
        DSessionWork* const work = new (std::nothrow) DSessionWork();

        // no memory for the session: the connection is dropped
        if (!work)
        {
            ::d_tcp_connection_close(&_accepted);

            return;
        }

        work->state      = _state;
        work->connection = _accepted;
        hold(_state);
        (void)::d_mutex_lock(&_state->mutex);
        _state->active += 1u;
        (void)::d_mutex_unlock(&_state->mutex);

        dj_thread_t thread = dj_thread_t();

        // the session's thread; one that cannot start serves nobody
        if (::d_thread_create(&thread,
                              &session_main,
                              work) == 0)
        {
            (void)::d_thread_detach(thread);
        }
        else
        {
            ::d_tcp_connection_close(&work->connection);
            delete work;
            (void)::d_mutex_lock(&_state->mutex);
            _state->active -= 1u;
            (void)::d_mutex_unlock(&_state->mutex);
            release(_state);
        }

        return;
    }

    /**
     * @brief Whether an accept that failed leaves the loop going: one that
     *        waited its slice out, or was interrupted, or lost a client that
     *        gave up before it was accepted.
     *
     * @param[in] _error  the error the accept gave.
     * @return true for a timeout, an interruption, or a client that aborted or
     *         reset; false for anything else.
     *
     * Anything else is the listener's end.
     */
    static
    bool
    accept_goes_on(
        ::dj_net_error _error
    ) D_NOEXCEPT
    {
        return ( (_error == D_NET_ERROR_TIMED_OUT)          ||
                 (_error == D_NET_ERROR_INTERRUPTED)        ||
                 (_error == D_NET_ERROR_CONNECTION_ABORTED) ||
                 (_error == D_NET_ERROR_CONNECTION_RESET) );
    }

    /**
     * @brief The end of a run: every session finishes before the loop does, and
     *        then the server is no longer running.
     *
     * @param[in,out] _state  the state.
     */
    static
    void
    finish_run(
        DServerState* _state
    ) D_NOEXCEPT
    {
        (void)::d_mutex_lock(&_state->mutex);

        // every session finishes before the loop does
        while (_state->active != 0u)
        {
            (void)::d_cond_wait(&_state->changed,
                                &_state->mutex);
        }

        _state->running = false;
        (void)::d_cond_broadcast(&_state->changed);
        (void)::d_mutex_unlock(&_state->mutex);

        return;
    }

NS_END  // internal

/*
to_string
  The kernel's phrase for the error, through the C enumeration.
*/
const char*
to_string(
    DError::value _error
) D_NOEXCEPT
{
    return ::d_smtp_error_string(static_cast< ::dj_smtp_error>(_error));
}

/*
to_net
  The kernel's net error for the error, as net's own value.
*/
DIoError::value
to_net(
    DError::value _error
) D_NOEXCEPT
{
    return net::from_c(
        ::d_smtp_error_to_net(static_cast< ::dj_smtp_error>(_error)));
}

/*
DStatus::DStatus
  No status: the C structure zeroed.
*/
DStatus::DStatus() D_NOEXCEPT
    : ::dj_smtp_status()
{}

/*
DStatus::DStatus
  The kernel's status, copied.
*/
DStatus::DStatus(
    const ::dj_smtp_status& _status
) D_NOEXCEPT
    : ::dj_smtp_status(_status)
{}

/*
DStatus::present
  A status is present when it has a class.
*/
bool DStatus::present() const D_NOEXCEPT
{
    return (status_class != 0u);
}

/*
DStatus::to_string
  class.subject.detail in decimal, or nothing without a status.
*/
std::string DStatus::to_string() const
{
    // no status, no text
    if (!present())
    {
        return std::string();
    }

    return internal::decimal(status_class) + "." +
           internal::decimal(subject) + "." +
           internal::decimal(detail);
}

/*
DCapabilities::DCapabilities
  No capabilities: the C structure zeroed.
*/
DCapabilities::DCapabilities() D_NOEXCEPT
    : ::dj_smtp_capabilities()
{}

/*
DCapabilities::DCapabilities
  The kernel's capabilities, copied.
*/
DCapabilities::DCapabilities(
    const ::dj_smtp_capabilities& _capabilities
) D_NOEXCEPT
    : ::dj_smtp_capabilities(_capabilities)
{}

/*
DCapabilities::supports
  Tests the extension's bit in the kernel's set.
*/
bool DCapabilities::supports(
    DExtension::value _extension
) const D_NOEXCEPT
{
    return ((extensions & static_cast<unsigned int>(_extension)) != 0u);
}

/*
DCapabilities::offers
  Tests the mechanism's bit in the kernel's AUTH set.
*/
bool DCapabilities::offers(
    DMechanism::value _mechanism
) const D_NOEXCEPT
{
    return ((auth & static_cast<unsigned int>(_mechanism)) != 0u);
}

/*
DReply::DReply
  No reply: code 0, no status, no lines, not truncated.
*/
DReply::DReply()
    : code(0u),
      status(),
      lines(),
      truncated(false)
{}

/*
DReply::DReply
  Walks the kernel's stored text line by line; a line lost to truncation
ends the walk, and `truncated` says so.
*/
DReply::DReply(
    const ::dj_smtp_reply& _reply
)
    : code(_reply.code),
      status(_reply.status),
      lines(),
      truncated(_reply.truncated)
{
    // each stored line, until one is missing
    for (std::size_t i = 0; i < _reply.line_count; ++i)
    {
        std::size_t length = 0;
        const char* line   = ::d_smtp_reply_line(&_reply,
                                                 i,
                                                 &length);

        // a line lost to truncation ends the walk
        if (!line)
        {
            break;
        }

        lines.push_back(std::string(line,
                                    length));
    }
}

/*
DReply::text
  The lines, joined by newlines.
*/
std::string DReply::text() const
{
    std::string joined;

    // the lines, newline-separated
    for (std::size_t i = 0; i < lines.size(); ++i)
    {
        joined += (i > 0) ? "\n" : "";
        joined += lines[i];
    }

    return joined;
}

/*
DReply::positive
  d_smtp_code_is_positive on the code.
*/
bool DReply::positive() const D_NOEXCEPT
{
    return ::d_smtp_code_is_positive(code);
}

/*
DReply::transient
  d_smtp_code_is_transient on the code.
*/
bool DReply::transient() const D_NOEXCEPT
{
    return ::d_smtp_code_is_transient(code);
}

/*
DReply::permanent
  d_smtp_code_is_permanent on the code.
*/
bool DReply::permanent() const D_NOEXCEPT
{
    return ::d_smtp_code_is_permanent(code);
}

/*
DClient::DClient
  A closed client: no state.
*/
DClient::DClient() D_NOEXCEPT
    : m_state(D_NULLPTR)
{}

#if (D_MOVE_ENABLED == 1)
/*
DClient::DClient
  Takes the other's state, leaving it closed.
*/
DClient::DClient(
    DClient&& _other
) D_NOEXCEPT
    : m_state(_other.m_state)
{
    _other.m_state = D_NULLPTR;
}

/*
DClient::operator=
  Deletes this client's state and takes the other's, leaving it closed; a client
assigned to itself keeps its session.
*/
DClient& DClient::operator=(
    DClient&& _other
) D_NOEXCEPT
{
    // assigning a client to itself keeps its session
    if (this != &_other)
    {
        delete m_state;
        m_state        = _other.m_state;
        _other.m_state = D_NULLPTR;
    }

    return *this;
}
#endif  // D_MOVE_ENABLED

/*
DClient::~DClient
  Deletes the state, which closes the session.
*/
DClient::~DClient()
{
    delete m_state;
}

/*
DClient::open
  The state is made first and kept only when the opening succeeds, so a
failed open leaves the client closed. A mode that can use TLS gets a
context; only STARTTLS_OPTIONAL goes on without one when the build has no
engine to make it with, as it would go on without the upgrade - or when it
would have nothing to check the server against: a unix-domain socket, with
no name given, to a server the context would verify.
*/
DVoidResult DClient::open(
    const DClientOptions& _options
)
{
    ::dj_smtp_client_options options = ::dj_smtp_client_options();
    ::dj_tls_context*        made    = D_NULLPTR;
    ::dj_smtp_error          code    = D_SMTP_OK;

    internal::kernel_options(&options,
                             _options);
    close();
    delete m_state;
    m_state = D_NULLPTR;

    // nothing to verify an optional upgrade against: none is attempted
    const bool unchecked = ( (_options.mode ==
                              smtp::DSecurity::starttls_optional) &&
                             (_options.local)                    &&
                             (_options.tls.server_name.empty())  &&
                             (_options.tls.verify_peer)          &&
                             (!_options.tls.context)             &&
                             (!_options.tls.lease.get()) );

    // a context for a mode that can use one
    if ( (_options.mode != smtp::DSecurity::none) &&
         (!unchecked) )
    {
        options.tls = internal::client_context(_options.tls,
                                               &made,
                                               &code);
    }

    // without one, only the optional upgrade goes on, in plaintext
    if ( (code != D_SMTP_OK) &&
         ( (code != D_SMTP_ERROR_UNSUPPORTED) ||
           (_options.mode != smtp::DSecurity::starttls_optional) ) )
    {
        return internal::fail(code,
                              D_NULLPTR);
    }

    internal::DClientState* const state =
        new (std::nothrow) internal::DClientState();

    // no state to open a session in
    if (!state)
    {
        internal::drop_context(made);

        return internal::fail(D_SMTP_ERROR_OUT_OF_MEMORY,
                              D_NULLPTR);
    }

    // a lent context is held for as long as the kernel may use it
    if ( (!_options.tls.context) &&
         (_options.tls.lease.get()) )
    {
        state->lease = _options.tls.lease;
    }

    state->host = _options.host;
    code        = ::d_smtp_client_connect(&state->kernel,
                                          &options);
    internal::keep_context(state,
                           made,
                           false);

    // a failed opening keeps nothing but its reply
    if (code != D_SMTP_OK)
    {
        const ::re_std::unexpected<DFailure> failed =
            internal::fail(code,
                           &state->kernel.reply);

        delete state;

        return failed;
    }

    m_state = state;

    return DVoidResult();
}

/*
DClient::open
  The adapter makes a C connection of the caller's, and lives in the
heap-held state with it, so both survive every move of the client.
*/
DVoidResult DClient::open(
    net::DConnection*     _connection,
    const DAttachOptions& _options
)
{
    close();
    delete m_state;
    m_state = D_NULLPTR;

    // no stream to run a session over
    if (!_connection)
    {
        return internal::fail(D_SMTP_ERROR_INVALID_ARGUMENT,
                              D_NULLPTR);
    }

    internal::DClientState* const state =
        new (std::nothrow) internal::DClientState();

    // no state for the session: the stream, owned here, goes
    if (!state)
    {
        delete _connection;

        return internal::fail(D_SMTP_ERROR_OUT_OF_MEMORY,
                              D_NULLPTR);
    }

    state->stream  = _connection;
    state->adapter = new (std::nothrow) net::DCConnectionAdapter(
                                            *_connection);

    ::dj_smtp_client_attach_options kernel_options =
        ::dj_smtp_client_attach_options();

    ::d_smtp_client_attach_options_init(&kernel_options);
    kernel_options.secure              = _options.secure;
    kernel_options.allow_insecure_auth = _options.allow_insecure_auth;
    kernel_options.dialect             = static_cast< ::dj_smtp_dialect>(
                                             _options.dialect);

    ::dj_smtp_error code = (state->adapter)
                              ? ::d_smtp_client_attach_with(
                                      &state->kernel,
                                      state->adapter->get(),
                                      &kernel_options)
                              : D_SMTP_ERROR_OUT_OF_MEMORY;

    // the greeting, once attached
    if (code == D_SMTP_OK)
    {
        code = ::d_smtp_client_greeting(&state->kernel);
    }

    // then EHLO
    if (code == D_SMTP_OK)
    {
        code = ::d_smtp_client_hello(&state->kernel,
                                     _options.helo_domain.c_str());
    }

    // a failed opening keeps nothing but its reply
    if (code != D_SMTP_OK)
    {
        const ::re_std::unexpected<DFailure> failed =
            internal::fail(code,
                           &state->kernel.reply);

        delete state;

        return failed;
    }

    m_state = state;

    return DVoidResult();
}

/*
DClient::open
  The three-argument form: open() with DAttachOptions of `_secure` and
`_helo_domain`, AUTH without TLS refused.
*/
DVoidResult DClient::open(
    net::DConnection*  _connection,
    bool               _secure,
    const std::string& _helo_domain
)
{
    DAttachOptions options;

    options.secure      = _secure;
    options.helo_domain = _helo_domain;

    return open(_connection,
                options);
}

#if (D_MOVE_ENABLED == 1)
/*
DClient::connect
  Opens a client, and moves it into the result; a failure is the open's.
*/
DResult<DClient> DClient::connect(
    const DClientOptions& _options
)
{
    DClient           opened;
    const DVoidResult outcome = opened.open(_options);

    // the failure, or the open client
    if (!outcome.has_value())
    {
        return ::re_std::unexpected<DFailure>(outcome.error());
    }

    return DResult<DClient>(static_cast<DClient&&>(opened));
}

/*
DClient::attach
  Opens a client over `_connection`, which it takes, and moves it into the
result; a failure is the open's.
*/
DResult<DClient> DClient::attach(
    std::unique_ptr<net::DConnection> _connection,
    const DAttachOptions&             _options
)
{
    DClient           opened;
    const DVoidResult outcome = opened.open(_connection.release(),
                                            _options);

    // the failure, or the open client
    if (!outcome.has_value())
    {
        return ::re_std::unexpected<DFailure>(outcome.error());
    }

    return DResult<DClient>(static_cast<DClient&&>(opened));
}

/*
DClient::attach
  attach with DAttachOptions holding `_secure` and `_helo_domain`.
*/
DResult<DClient> DClient::attach(
    std::unique_ptr<net::DConnection> _connection,
    bool                              _secure,
    const std::string&                _helo_domain
)
{
    DAttachOptions options;

    options.secure      = _secure;
    options.helo_domain = _helo_domain;

    return attach(static_cast<std::unique_ptr<net::DConnection>&&>(
                      _connection),
                  options);
}
#endif  // D_MOVE_ENABLED

/*
DClient::is_open
  Open while it has a state whose kernel is not closed.
*/
bool DClient::is_open() const D_NOEXCEPT
{
    return ( (m_state) &&
             (m_state->kernel.state != D_SMTP_CLIENT_CLOSED) );
}

/*
DClient::is_secure
  Secure when it has a state whose kernel says so.
*/
bool DClient::is_secure() const D_NOEXCEPT
{
    return ( (m_state) &&
             (m_state->kernel.secure) );
}

/*
DClient::is_authenticated
  Authenticated when it has a state whose kernel says so.
*/
bool DClient::is_authenticated() const D_NOEXCEPT
{
    return ( (m_state) &&
             (m_state->kernel.authenticated) );
}

/*
DClient::features
  The kernel's capabilities, or none without a state.
*/
smtp::DCapabilities DClient::features() const D_NOEXCEPT
{
    return (m_state) ? smtp::DCapabilities(m_state->kernel.capabilities)
                     : smtp::DCapabilities();
}

/*
DClient::last_reply
  The kernel's last reply, or none without a state.
*/
smtp::DReply DClient::last_reply() const
{
    return (m_state) ? smtp::DReply(m_state->kernel.reply)
                     : smtp::DReply();
}

/*
DClient::last_report
  The last send's report, or an empty one without a state.
*/
DSendReport DClient::last_report() const
{
    return (m_state) ? m_state->report
                     : DSendReport();
}

/*
DClient::starttls
  The context is made, if the caller gave none, before the kernel is asked;
it is kept only when the kernel made the TLS session from it. The name
checked is the one given, or else the host open() connected to.
*/
DReplyResult DClient::starttls(
    const DTlsOptions& _options
)
{
    ::dj_tls_context* made = D_NULLPTR;
    ::dj_smtp_error   code = D_SMTP_OK;

    // a closed client has no session to secure
    if (!m_state)
    {
        return internal::fail(D_SMTP_ERROR_STATE,
                              D_NULLPTR);
    }

    const ::dj_tls_context* const tls = internal::client_context(_options,
                                                                 &made,
                                                                 &code);

    // a lent context is held for as long as the kernel may use it
    if ( (!_options.context) &&
         (_options.lease.get()) )
    {
        m_state->lease = _options.lease;
    }

    // without a context there is no TLS to make
    if (!tls)
    {
        return internal::fail(code,
                              D_NULLPTR);
    }

    const bool        had  = m_state->kernel.has_tls;
    const std::string name = (_options.server_name.empty())
                                 ? m_state->host
                                 : _options.server_name;

    code = ::d_smtp_client_starttls(&m_state->kernel,
                                    tls,
                                    internal::optional(name));
    internal::keep_context(m_state,
                           made,
                           had);

    return internal::finish(code,
                            m_state->kernel.reply);
}

/*
DClient::authenticate
  Lowers the credentials to the kernel's, which authenticates; a client without
a state fails with STATE.
*/
DReplyResult DClient::authenticate(
    const DCredentials& _credentials
)
{
    // a closed client has no session to authenticate
    if (!m_state)
    {
        return internal::fail(D_SMTP_ERROR_STATE,
                              D_NULLPTR);
    }

    const ::dj_smtp_credentials lowered =
    {
        _credentials.user.c_str(),
        _credentials.secret.c_str(),
        static_cast<unsigned int>(_credentials.method)
    };

    return internal::finish(::d_smtp_client_authenticate(&m_state->kernel,
                                                         &lowered),
                            m_state->kernel.reply);
}

/*
DClient::send
  The recipients are lowered to a pointer array for the kernel, and its
per-recipient report is lifted back alongside the addresses - and kept,
whatever the outcome, for last_report().
*/
DReportResult DClient::send(
    const DEnvelope&    _envelope,
    re_std::string_view _message
)
{
    // a closed client has no session to send in
    if (!m_state)
    {
        return internal::fail(D_SMTP_ERROR_STATE,
                              D_NULLPTR);
    }

    const std::size_t                       count = _envelope.recipients.size();
    std::vector<const char*>                recipients;
    std::vector< ::dj_smtp_recipient_status> statuses(count);
    std::vector< ::dj_smtp_recipient_status> finals(count);

    recipients.reserve(count);

    // each address, borrowed for the kernel
    for (std::size_t i = 0; i < count; ++i)
    {
        recipients.push_back(_envelope.recipients[i].c_str());
    }

    const ::dj_smtp_envelope lowered =
    {
        _envelope.sender.c_str(),
        (count) ? &recipients[0] : D_NULLPTR,
        count,
        _envelope.eight_bit,
        _envelope.utf8
    };
    ::dj_smtp_send_report    report  =
    {
        (count) ? &statuses[0] : D_NULLPTR,
        0u,
        0u,
        (count) ? &finals[0] : D_NULLPTR,
        0u
    };
    const ::dj_smtp_error    code    = ::d_smtp_client_send(&m_state->kernel,
                                                            &lowered,
                                                            _message.data(),
                                                            _message.size(),
                                                            &report);
    DSendReport              lifted;

    lifted.accepted  = report.accepted;
    lifted.data_code = report.data_code;
    lifted.delivered = report.delivered;

    // each recipient's answer to RCPT and to the data, beside its address
    for (std::size_t i = 0; i < count; ++i)
    {
        DRecipientResult entry;
        DRecipientResult delivery;

        entry.address    = _envelope.recipients[i];
        entry.code       = statuses[i].code;
        entry.status     = smtp::DStatus(statuses[i].status);
        delivery.address = _envelope.recipients[i];
        delivery.code    = finals[i].code;
        delivery.status  = smtp::DStatus(finals[i].status);
        lifted.recipients.push_back(entry);
        lifted.deliveries.push_back(delivery);
    }

    m_state->report = lifted;

    // a failed transaction carries the reply that ended it
    if (code != D_SMTP_OK)
    {
        return internal::fail(code,
                              &m_state->kernel.reply);
    }

    return lifted;
}

/*
DClient::reset
  The kernel's RSET; a client without a state fails with STATE.
*/
DReplyResult DClient::reset()
{
    // a closed client has no transaction to reset
    if (!m_state)
    {
        return internal::fail(D_SMTP_ERROR_STATE,
                              D_NULLPTR);
    }

    return internal::finish(::d_smtp_client_reset(&m_state->kernel),
                            m_state->kernel.reply);
}

/*
DClient::noop
  The kernel's NOOP; a client without a state fails with STATE.
*/
DReplyResult DClient::noop()
{
    // a closed client has no one to ask
    if (!m_state)
    {
        return internal::fail(D_SMTP_ERROR_STATE,
                              D_NULLPTR);
    }

    return internal::finish(::d_smtp_client_noop(&m_state->kernel),
                            m_state->kernel.reply);
}

/*
DClient::quit
  The kernel's QUIT; a client without a state fails with STATE.
*/
DReplyResult DClient::quit()
{
    // a closed client has no session to end
    if (!m_state)
    {
        return internal::fail(D_SMTP_ERROR_STATE,
                              D_NULLPTR);
    }

    return internal::finish(::d_smtp_client_quit(&m_state->kernel),
                            m_state->kernel.reply);
}

/*
DClient::close
  The kernel leaves an attached connection to its owner, which the client
is: it closes it here, as it closes what connect() opened.
*/
void DClient::close() D_NOEXCEPT
{
    // only an opened client has anything to release
    if (m_state)
    {
        ::d_smtp_client_close(&m_state->kernel);
        internal::close_stream(m_state);
    }

    return;
}

/*
send
  One session for one message: open, authenticate when the credentials name a
user, send, then quit whatever the send did; a failure to open or authenticate
ends it first. The result is the send's.
*/
DReportResult
send(
    const DClientOptions& _options,
    const DCredentials&   _credentials,
    const DEnvelope&      _envelope,
    re_std::string_view   _message
)
{
    DClient           session;
    const DVoidResult opened = session.open(_options);

    // no session, no delivery
    if (!opened.has_value())
    {
        return ::re_std::unexpected<DFailure>(opened.error());
    }

    // a user means authentication first
    if (!_credentials.user.empty())
    {
        const DReplyResult authenticated = session.authenticate(
                                                       _credentials);

        // refused credentials end the delivery
        if (!authenticated.has_value())
        {
            return ::re_std::unexpected<DFailure>(authenticated.error());
        }
    }

    const DReportResult sent = session.send(_envelope,
                                            _message);

    (void)session.quit();

    return sent;
}

/*
DServer::DServer
  Makes the shared state from the options and the handler, and configures the
kernel's server from it.
*/
DServer::DServer(
    const DServerOptions& _options,
    const DServerHandler& _handler
)
    : m_state(new internal::DServerState(_options,
                                         _handler))
{
    internal::configure(*m_state);
}

/*
DServer::~DServer
  A running accept loop is stopped and allowed to finish - it waits for
its sessions - before the listener is closed beneath it; the server's
count goes last, so a session still unwinding keeps the state alive.
*/
DServer::~DServer()
{
    (void)::d_mutex_lock(&m_state->mutex);
    m_state->stopping = true;

    // the accept loop finishes first
    while (m_state->running)
    {
        (void)::d_cond_wait(&m_state->changed,
                            &m_state->mutex);
    }

    (void)::d_mutex_unlock(&m_state->mutex);
    ::d_tcp_listener_close(&m_state->listener);
    internal::release(m_state);
}

/*
DServer::listen
  The TLS context is settled before anything is bound, so a server that
cannot have the TLS its options ask for never listens.
*/
DPortResult DServer::listen(
    const std::string& _host,
    unsigned int       _port
)
{
    ::dj_net_endpoint endpoint = ::dj_net_endpoint();
    ::dj_tcp_options  options  = ::dj_tcp_options();
    ::dj_smtp_error   code     = D_SMTP_OK;

    // a port that cannot be, a listener already open, or no sockets
    if ( (_port > 65535u) ||
         (_host.size() > D_NET_HOST_MAX) )
    {
        code = D_SMTP_ERROR_INVALID_ARGUMENT;
    }
    else if (::d_tcp_listener_is_open(&m_state->listener))
    {
        code = D_SMTP_ERROR_STATE;
    }
    else if (!::d_tcp_available())
    {
        code = D_SMTP_ERROR_UNSUPPORTED;
    }
    else if (!m_state->tls)
    {
        code = internal::server_tls(*m_state);
    }

    if (code != D_SMTP_OK)
    {
        return internal::fail(code,
                              D_NULLPTR);
    }

    ::d_net_endpoint_init(&endpoint);
    ::d_tcp_options_init(&options);
    std::memcpy(endpoint.host,
                _host.c_str(),
                _host.size() + 1u);
    endpoint.port         = static_cast< ::dj_net_port>(_port);
    endpoint.protocol     = D_NET_PROTOCOL_TCP;
    options.io_timeout_ms = m_state->options.io_timeout_ms;

    const ::dj_net_error opened = ::d_tcp_listen(&m_state->listener,
                                                 &endpoint,
                                                 &options);

    // a listener that will not open, or that cannot say where it is
    if ( (opened != D_NET_OK) ||
         (!::d_tcp_listener_local_endpoint(&m_state->listener,
                                           &endpoint)) )
    {
        ::d_tcp_listener_close(&m_state->listener);

        return internal::fail((opened != D_NET_OK)
                                  ? internal::listen_error(opened)
                                  : D_SMTP_ERROR_TRANSPORT,
                              D_NULLPTR);
    }

    m_state->port = endpoint.port;

    return DPortResult(m_state->port);
}

/*
DServer::listen_local
  listen()'s order on a unix-domain socket: the TLS context first, then the
path, which tcp.h clears of an old socket before binding and removes when
the listener closes.
*/
DVoidResult DServer::listen_local(
    const std::string& _path
)
{
    ::dj_net_endpoint endpoint = ::dj_net_endpoint();
    ::dj_tcp_options  options  = ::dj_tcp_options();
    ::dj_smtp_error   code     = D_SMTP_OK;

    // no path, a listener already open, or no sockets of the kind
    if ( (_path.empty()) ||
         (_path.size() > D_NET_HOST_MAX) )
    {
        code = D_SMTP_ERROR_INVALID_ARGUMENT;
    }
    else if (::d_tcp_listener_is_open(&m_state->listener))
    {
        code = D_SMTP_ERROR_STATE;
    }
    else if ( (!::d_tcp_available()) ||
              (D_ENV_TCP_HAS_UNIX != 1) )
    {
        code = D_SMTP_ERROR_UNSUPPORTED;
    }
    else if (!m_state->tls)
    {
        code = internal::server_tls(*m_state);
    }

    if (code != D_SMTP_OK)
    {
        return internal::fail(code,
                              D_NULLPTR);
    }

    ::d_net_endpoint_init(&endpoint);
    ::d_tcp_options_init(&options);
    std::memcpy(endpoint.host,
                _path.c_str(),
                _path.size() + 1u);
    endpoint.protocol     = D_NET_PROTOCOL_UNIX;
    options.io_timeout_ms = m_state->options.io_timeout_ms;

    const ::dj_net_error opened = ::d_tcp_listen(&m_state->listener,
                                                 &endpoint,
                                                 &options);

    // a path too long for the platform is the caller's; the rest, the
    // socket's
    if (opened != D_NET_OK)
    {
        ::d_tcp_listener_close(&m_state->listener);

        return internal::fail(
                   (opened == D_NET_ERROR_ADDRESS_INVALID)
                       ? D_SMTP_ERROR_INVALID_ARGUMENT
                       : (opened == D_NET_ERROR_UNSUPPORTED)
                             ? D_SMTP_ERROR_UNSUPPORTED
                             : internal::listen_error(opened),
                   D_NULLPTR);
    }

    m_state->port = 0u;

    return DVoidResult();
}

/*
DServer::run
  Accepts in 100 ms slices so that stop() is noticed promptly, starts a
detached thread per session, each holding a count on the state, and on the
way out waits for every session to finish.
*/
DVoidResult DServer::run()
{
    internal::DServerState* const state = m_state;
    ::dj_smtp_error               failed = D_SMTP_OK;

    (void)::d_mutex_lock(&state->mutex);

    const bool refused = ( (state->running) ||
                           (!::d_tcp_listener_is_open(&state->listener)) );

    state->running = ( (state->running) ||
                       (!refused) );
    (void)::d_mutex_unlock(&state->mutex);

    // one loop at a time, and only over a listener
    if (refused)
    {
        return internal::fail(D_SMTP_ERROR_STATE,
                              D_NULLPTR);
    }

    // accept until stopped or broken
    while ( (failed == D_SMTP_OK) &&
            (!internal::stopping(state)) )
    {
        ::dj_tcp_connection accepted = ::dj_tcp_connection();

        ::d_tcp_connection_init(&accepted);

        const ::dj_net_error code = ::d_tcp_accept_wait(&state->listener,
                                                        &accepted,
                                                        100L);

        // a connection gets a session; a quiet slice, a look at the flag;
        // a broken listener, the end
        if (code == D_NET_OK)
        {
            internal::start_session(state,
                                    accepted);
        }
        else if (!internal::accept_goes_on(code))
        {
            failed = ::d_smtp_error_from_net(code);
        }
    }

    internal::finish_run(state);

    // a broken listener is the run's failure
    if (failed != D_SMTP_OK)
    {
        return internal::fail(failed,
                              D_NULLPTR);
    }

    return DVoidResult();
}

/*
DServer::stop
  Marks the state stopping, under its mutex; the loop ends when it sees the
mark.
*/
void DServer::stop() D_NOEXCEPT
{
    (void)::d_mutex_lock(&m_state->mutex);
    m_state->stopping = true;
    (void)::d_mutex_unlock(&m_state->mutex);

    return;
}

/*
DServer::port
  The port listen bound, as the listener reported it.
*/
unsigned int DServer::port() const D_NOEXCEPT
{
    return m_state->port;
}

/*
DServer::active_sessions
  The sessions running, read under the state's mutex.
*/
std::size_t DServer::active_sessions() const D_NOEXCEPT
{
    (void)::d_mutex_lock(&m_state->mutex);

    const std::size_t active = m_state->active;

    (void)::d_mutex_unlock(&m_state->mutex);

    return active;
}

NS_END  // smtp
NS_END  // net
NS_END  // djinterp

#endif  // D_INTERNAL_NET_HAS_INT64
