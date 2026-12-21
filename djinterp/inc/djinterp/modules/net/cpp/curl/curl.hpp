/*******************************************************************************
* djinterp [net]                                                        curl.hpp
*
* The C++ face of the libcurl binding: http.hpp's requests, performed through
* net/curl/curl.h.
*   djinterp's HTTP goes through libcurl for now. Someday it will hold a
* native implementation as well, beside this binding.
*   A derived layer. Every transfer runs through d_curl_perform; this header
* translates http.hpp's vocabulary into the binding's records and back, and
* adds what C lacks:
*     - status mapping to net::DTransportError                       [2]
*     - library queries, and RAII over the global state              [3]
*     - options, std::function sinks, and the two drivers            [4]
*   No libcurl type appears here, and the header compiles without libcurl;
* transfers then fail as unsupported_protocol. Define D_CFG_CURL as 1 to make
* a build without libcurl an error instead (cfg_curl.h).
*   A sink may throw. Unwinding through libcurl's C frames is undefined, so
* the exception is caught where libcurl calls back into C++, the transfer
* ends and is cleaned up, and the driver rethrows it: from C++11 the very
* exception, through std::exception_ptr; below C++11, which cannot carry
* one past the C frames, its nearest standard kind - std::bad_alloc as
* itself, any other std::exception as a std::runtime_error with its what(),
* anything else as a std::runtime_error saying so. Builds without
* exceptions compile none of this.
*   C++98 and later. The sink is a re_std::function at every level, and the
* enumeration is scoped in a struct (decision 3.4): DFeature::value. libcurl's
* global state is initialized in a function-local static, which C++11
* promises is initialized once across threads; below it GCC, Clang and MSVC
* guard such statics all the same, and elsewhere a C++98 program calls
* ensure_global() before it starts threads.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/net/cpp/curl/curl.hpp"
*     net::curl::DScopedGlobal g;  // once, before the first transfer
*     net::DResponse r = net::curl::perform(req);
*   or perform_stream, which hands the body to a sink as it arrives. A failure
* is a net::DTransportError, never an exception of its own. Link curl.cpp, where
* a sink's exception is carried past libcurl and thrown again.
*
* OPTIONS
* -------
*   Each transfer's curl::DOptions: timeout_ms and connect_timeout_ms,
* follow_redirects and max_redirects, verify_tls, verbose, accept_encoding,
* user_agent, proxy and bypass_proxy, and http_version.
*
* CONFIGURATION
* -------------
*   cfg_curl.h's, through curl.h: D_CFG_CURL 0, or no libcurl, and every
* transfer fails as unsupported_protocol.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/modules/net/cpp/curl/curl.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.16
*                                                            revised: 2026.12.15
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  NAMESPACE
    ---------
    1.  Keyword
         1.  D_KEYWORD_CURL
2.  ERRORS
    ------
    1.  Status mapping
3.  LIBRARY
    -------
    1.  Features
         1.  DFeature
    2.  Library queries
    3.  Global state
         1.  DScopedGlobal
         2.  ensure_global
4.  TRANSFERS
    ---------
    1.  Sinks and options
         1.  DBodySink
         2.  DVersionChoice
         3.  DOptions
    2.  The bridge to C
         1.  DStreamState
    3.  Drivers
*/

#ifndef DJINTERP_NET_CURL_HPP
#define DJINTERP_NET_CURL_HPP 1

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../../../../cpp/djinterp.hpp"     // framework root
#include "../../../../env/cpp/env_cpp98.h"  // D_ENV_CPP98_HAS_EXCEPTION
#include "../http/http.hpp"  // DRequest, DResponse, DTransportError
#include "../../c/curl/curl.h"              // the C binding
#if ( (D_ENV_CPP98_HAS_EXCEPTION == 1) && \
      (D_ENV_LANG_IS_CPP11_OR_HIGHER) )
    // std
    #include <exception>  // std::exception_ptr
#endif  // D_ENV_CPP98_HAS_EXCEPTION
// re_std
#include "../../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t
#include "../../../../../re_std/cpp/functional/function.hpp"  // re_std::function


//==============================================================================
// 1.  NAMESPACE
//==============================================================================

// 1.1    Keyword
//------------------------------------------------------------------------------
// 1.1.1
// D_KEYWORD_CURL
//   keyword: resolves to `curl`, the name of this layer's namespace inside
// djinterp::net. Guarded, so the core may adopt it without collision.
#ifndef D_KEYWORD_CURL
    #define D_KEYWORD_CURL curl
#endif  // D_KEYWORD_CURL

NS_DJINTERP
NS_NET
D_NAMESPACE(D_KEYWORD_CURL)


//==============================================================================
// 2.  ERRORS
//==============================================================================
// the binding's statuses in http.hpp's vocabulary. The categories match one
// for one; the two the binding adds have no counterpart in http.hpp and map
// to the nearest honest one.

// 2.1    Status mapping
//------------------------------------------------------------------------------
/**
 * @brief A binding status as a DTransportError.
 *
 * @param[in] _status  the binding's status.
 * @return the DTransportError it stands for: UNSUPPORTED, a build without
 *         libcurl, is unsupported_protocol, and INVALID_ARGUMENT, a field the
 *         binding refuses, is unknown.
 */
D_NODISCARD inline
DTransportError::value
to_transport_error(
    ::dj_curl_error _status
) D_NOEXCEPT
{
    switch (_status)
    {
        case D_CURL_OK:
            return DTransportError::none;

        case D_CURL_ERROR_UNSUPPORTED:
        case D_CURL_ERROR_UNSUPPORTED_PROTOCOL:
            return DTransportError::unsupported_protocol;

        case D_CURL_ERROR_URL_MALFORMED:
            return DTransportError::malformed_url;

        case D_CURL_ERROR_RESOLVE:
            return DTransportError::could_not_resolve_host;

        case D_CURL_ERROR_CONNECT:
            return DTransportError::could_not_connect;

        case D_CURL_ERROR_TIMED_OUT:
            return DTransportError::timed_out;

        case D_CURL_ERROR_TLS:
            return DTransportError::tls_error;

        case D_CURL_ERROR_TOO_MANY_REDIRECTS:
            return DTransportError::too_many_redirects;

        case D_CURL_ERROR_SINK:
            return DTransportError::write_error;

        case D_CURL_ERROR_SOURCE:
            return DTransportError::read_error;

        case D_CURL_ERROR_CANCELED:
            return DTransportError::canceled;

        case D_CURL_ERROR_OUT_OF_MEMORY:
            return DTransportError::out_of_memory;

        case D_CURL_ERROR_INVALID_ARGUMENT:
        case D_CURL_ERROR_UNKNOWN:
        default:
            return DTransportError::unknown;
    }
}


//==============================================================================
// 3.  LIBRARY
//==============================================================================
// what the libcurl this program runs with can do, and its global state. All
// of it answers without libcurl: nothing is available, nothing supported.

// 3.1    Features
//------------------------------------------------------------------------------
// 3.1.1
// DFeature
//   enum: a capability libcurl reports at run time, valued as
// dj_curl_feature.
struct DFeature
{
    enum value
    {
        ssl        = D_CURL_FEATURE_SSL,
        http2      = D_CURL_FEATURE_HTTP2,
        http3      = D_CURL_FEATURE_HTTP3,
        ipv6       = D_CURL_FEATURE_IPV6,
        libz       = D_CURL_FEATURE_LIBZ,
        brotli     = D_CURL_FEATURE_BROTLI,
        zstd       = D_CURL_FEATURE_ZSTD,
        asynch_dns = D_CURL_FEATURE_ASYNCH_DNS,
        threadsafe = D_CURL_FEATURE_THREADSAFE
    };
};

// 3.2    Library queries
//------------------------------------------------------------------------------
/**
 * @brief Whether this build performs transfers over libcurl.
 *
 * @return true when a libcurl is loaded.
 */
D_NODISCARD inline
bool
available() D_NOEXCEPT
{
    return (::d_curl_version() != D_NULLPTR);
}

/**
 * @brief The loaded libcurl's version text.
 *
 * @return the text, such as "8.5.0"; "" without libcurl.
 */
D_NODISCARD inline
const char*
version_string() D_NOEXCEPT
{
    const char* const text = ::d_curl_version();

    return (text != D_NULLPTR) ? text : "";
}

/**
 * @brief The loaded libcurl's version as a number.
 *
 * @return 0xMMmmpp: the major, minor and patch versions a byte each; 0 without
 *         libcurl.
 */
D_NODISCARD inline
re_std::uint32_t
version_number() D_NOEXCEPT
{
    return ::d_curl_version_number();
}

/**
 * @brief Whether the loaded libcurl reports a feature.
 *
 * @param[in] _feature  the feature.
 * @return true when it does; false without libcurl, and for a feature the
 *         build's headers predate.
 */
D_NODISCARD inline
bool
supports(
    DFeature::value _feature
) D_NOEXCEPT
{
    return ::d_curl_supports(static_cast< ::dj_curl_feature>(_feature));
}

/**
 * @brief Whether the loaded libcurl speaks TLS.
 *
 * @return true when it does.
 */
D_NODISCARD inline
bool
supports_ssl() D_NOEXCEPT
{
    return supports(DFeature::ssl);
}

/**
 * @brief Whether the loaded libcurl speaks HTTP/2.
 *
 * @return true when it does.
 */
D_NODISCARD inline
bool
supports_http2() D_NOEXCEPT
{
    return supports(DFeature::http2);
}

/**
 * @brief libcurl's text for one of its codes, as dj_curl_result carries them.
 *
 * @param[in] _code  libcurl's code.
 * @return the text; "" without libcurl.
 */
D_NODISCARD inline
const char*
error_message(
    int _code
) D_NOEXCEPT
{
    const char* const text = ::d_curl_code_message(_code);

    return (text != D_NULLPTR) ? text : "";
}

// 3.3    Global state
//------------------------------------------------------------------------------
// 3.3.1
// DScopedGlobal
//   class: one initialization of libcurl's global state, held for the
// object's lifetime and balanced when it ends. Optional: ensure_global
// covers every transfer. Neither copyable nor movable.
class DScopedGlobal
{
public:
    /**
     * @brief Initializes libcurl's global state, for the object's lifetime.
     */
    DScopedGlobal() D_NOEXCEPT
        : m_status(::d_curl_global_init())
    {}

    /**
     * @brief Balances a successful initialization of libcurl's global state; a
     *        failed one leaves nothing to undo.
     */
    ~DScopedGlobal()
    {
        // only a successful initialization is balanced
        if (m_status == D_CURL_OK)
        {
            ::d_curl_global_cleanup();
        }
    }

    /**
     * @brief Whether the initialization succeeded.
     *
     * @return true when it did.
     */
    D_NODISCARD
    bool ok() const D_NOEXCEPT
    {
        return (m_status == D_CURL_OK);
    }

    /**
     * @brief Why the initialization failed.
     *
     * @return the DTransportError it stands for; none when it succeeded.
     */
    D_NODISCARD
    DTransportError::value error() const D_NOEXCEPT
    {
        return to_transport_error(m_status);
    }

private:
    D_DELETED_FN(DScopedGlobal(const DScopedGlobal&))
    D_DELETED_FN(DScopedGlobal& operator=(const DScopedGlobal&))

    ::dj_curl_error m_status;
};

// 3.3.2
// ensure_global
//   function: initializes libcurl's global state once per process, and
// reports whether it is ready. C++11 makes the first call's initialization
// thread-safe, which libcurl's own is not before 7.84; below C++11 the
// compilers named in the banner make it so too. Every transfer calls it;
// the initialization is never balanced, which libcurl permits.
NS_INTERNAL

    /**
     * @brief The outcome of the one initialization of libcurl, made on the
     *        first call, as a DTransportError.
     *
     * @return none when libcurl initialized; the failure otherwise, the same on
     *         every call.
     */
    D_NODISCARD inline
    DTransportError::value
    global_error() D_NOEXCEPT
    {
        static const DTransportError::value s_error =
            to_transport_error(::d_curl_global_init());

        return s_error;
    }

NS_END  // internal

/**
 * @brief Initializes libcurl's global state once, if it is not already, so that
 *        a C++98 program can do it before it starts threads.
 *
 * @return true when the global state is initialized.
 */
D_NODISCARD inline
bool
ensure_global() D_NOEXCEPT
{
    return (internal::global_error() == DTransportError::none);
}


//==============================================================================
// 4.  TRANSFERS
//==============================================================================
// A request goes out through the binding, and its response comes back: the
// status and fields into a net::DResponse, the body into a sink or the
// response itself. Where redirects are followed, the fields of every
// response in the chain arrive, in order, and only the last one's body.

// 4.1    Sinks and options
//------------------------------------------------------------------------------
// 4.1.1
// DBodySink
//   type: receives each piece of a response body as it arrives; returns
// false to end the transfer, which then fails as write_error. It may throw;
// see perform_stream.
typedef re_std::function<bool(const char*,
                              std::size_t)> DBodySink;

// 4.1.2
// DVersionChoice
//   enum: which HTTP version a transfer asks for, valued as
// dj_curl_http_version, whose comment in curl.h says what each asks. The
// version a response came in is the response's own, as http.hpp's
// DHttpVersion.
struct DVersionChoice
{
    enum value
    {
        libcurl_default        = D_CURL_HTTP_DEFAULT,
        http_1_0               = D_CURL_HTTP_1_0,
        http_1_1               = D_CURL_HTTP_1_1,
        http_2                 = D_CURL_HTTP_2,
        http_2_tls             = D_CURL_HTTP_2_TLS,
        http_2_prior_knowledge = D_CURL_HTTP_2_PRIOR_KNOWLEDGE,
        http_3                 = D_CURL_HTTP_3,
        http_3_only            = D_CURL_HTTP_3_ONLY
    };
};

// 4.1.3
// DOptions
//   struct: how a transfer runs. The defaults are d_curl_options_init's,
// but for the User-Agent, which is http.hpp's.
//     timeout_ms          the whole transfer's limit; 0 or less for none.
//     connect_timeout_ms  the connection phase's limit; 0 or less for
//                         libcurl's.
//     follow_redirects    follow Location, up to max_redirects times.
//     verify_tls          verify the peer's certificate and name. Turning
//                         it off is insecure.
//     verbose             have libcurl describe the transfer on stderr.
//     accept_encoding     the codings to accept and decode; "" for every
//                         one libcurl supports.
//     user_agent          the User-Agent; "" for D_NET_HTTP_DEFAULT_USER_AGENT.
//     proxy               the proxy URL; "" for libcurl's default, which
//                         reads the environment's proxy variables.
//     bypass_proxy        use no proxy at all, whatever proxy and the
//                         environment say.
//     http_version        the HTTP version to ask for; libcurl_default for
//                         libcurl's choice.
struct DOptions
{
    /**
     * @brief Makes libcurl's defaults: no timeouts, redirects followed up to
     *        the default, TLS verified, quiet, the default user agent, the
     *        proxy the environment names, and libcurl's own HTTP version.
     */
    DOptions()
        : timeout_ms(0),
          connect_timeout_ms(0),
          follow_redirects(true),
          max_redirects(D_CURL_MAX_REDIRECTS_DEFAULT),
          verify_tls(true),
          verbose(false),
          accept_encoding(),
          user_agent(D_NET_HTTP_DEFAULT_USER_AGENT),
          proxy(),
          bypass_proxy(false),
          http_version(DVersionChoice::libcurl_default)
    {}

    long                  timeout_ms;
    long                  connect_timeout_ms;
    bool                  follow_redirects;
    long                  max_redirects;
    bool                  verify_tls;
    bool                  verbose;
    std::string           accept_encoding;
    std::string           user_agent;
    std::string           proxy;
    bool                  bypass_proxy;
    DVersionChoice::value http_version;
};

// 4.2    The bridge to C
//------------------------------------------------------------------------------
// how a request becomes the binding's records, which borrow from the
// request, the options, and a field list built beside them, all outliving
// the transfer; and how the binding's callbacks reach C++ again.
//
// 4.2.1
// DStreamState
//   struct: what the binding's callbacks reach through their context: the
// caller's sink, the header list being filled, and the exception a callback
// caught, if any.
NS_INTERNAL

#if ( (D_ENV_CPP98_HAS_EXCEPTION == 1) && \
      (D_ENV_LANG_IS_CPP11_OR_HIGHER) )

    // DCaughtException
    //   class: the exception a callback caught, held until libcurl is off
    // the stack: from C++11, the very exception.
    class DCaughtException
    {
    public:
        /**
         * @brief Makes a holder with no exception kept.
         */
        DCaughtException()
            : m_error()
        {}

        /**
         * @brief Holds the exception being handled, the very one.
         *
         * @note Call it only in a handler; curl.cpp defines it.
         */
        void keep() D_NOEXCEPT;

        /**
         * @brief Throws the kept exception again, if there is one.
         *
         * @note With none kept it returns. curl.cpp defines it, as the
         *       guides keep throws out of headers.
         */
        void rethrow() const;

    private:
        std::exception_ptr m_error;
    };

#elif (D_ENV_CPP98_HAS_EXCEPTION == 1)

    // DCaughtException
    //   class: the exception a callback caught, held until libcurl is off
    // the stack. C++98 cannot carry the exception itself past the C frames,
    // so it keeps the nearest standard kind: std::bad_alloc as itself, any
    // other std::exception as its what(), anything else as the fact.
    class DCaughtException
    {
    private:
        // DKind
        //   enum: which of the standard kinds was caught, if any.
        enum DKind
        {
            none,
            out_of_memory,
            standard,
            other
        };

    public:
        /**
         * @brief Makes a holder with nothing kept.
         */
        DCaughtException()
            : m_kind(none),
              m_what()
        {}

        /**
         * @brief Keeps the nearest standard kind of the exception being
         *        handled.
         *
         * @note Call it only in a handler; curl.cpp defines it.
         */
        void keep() D_NOEXCEPT;

        /**
         * @brief Throws the nearest standard kind of what was kept, if
         *        anything was.
         *
         * @note It throws std::bad_alloc, or a std::runtime_error with
         *       the kept what(), or one saying the exception was not a
         *       std::exception; with nothing kept it returns. curl.cpp
         *       defines it, as the guides keep throws out of headers.
         */
        void rethrow() const;

    private:
        DKind       m_kind;
        std::string m_what;
    };

#endif  // D_ENV_CPP98_HAS_EXCEPTION

    // DStreamState
    //   struct: what a transfer's callbacks share: the caller's sink, the
    // header list being filled, and, with exceptions, what a callback caught.
    struct DStreamState
    {
        /**
         * @brief Makes a stream's shared state over the caller's sink and the
         *        header list to fill.
         *
         * @param[in]  _sink     the caller's sink, borrowed for the transfer.
         * @param[out] _headers  the list the response fields go to, borrowed
         *                       for the transfer.
         */
        DStreamState(
            const DBodySink* _sink,
            DHeaderList*     _headers
        )
            : sink(_sink),
              headers(_headers)
        {}

        const DBodySink* sink;
        DHeaderList*     headers;
#if (D_ENV_CPP98_HAS_EXCEPTION == 1)
        DCaughtException error;
#endif  // D_ENV_CPP98_HAS_EXCEPTION
    };

#if (D_ENV_CPP98_HAS_EXCEPTION == 1)

    /**
     * @brief Hands one body piece to the caller's sink, catching what it
     *        throws: the exception waits in `_state`, and the transfer ends.
     *
     * @param[in,out] _state  the stream's state: its sink, and where a caught
     *                        exception waits.
     * @param[in]     _data   the piece.
     * @param[in]     _size   the piece's length, in bytes.
     * @return the sink's answer: true to go on; false when it says stop, or
     *         threw.
     */
    inline
    bool
    guarded_body(
        DStreamState& _state,
        const char*   _data,
        std::size_t   _size
    ) D_NOEXCEPT
    {
        try
        {
            return (*_state.sink)(_data,
                                  _size);
        }
        catch (...)
        {
            _state.error.keep();

            return false;
        }
    }

    /**
     * @brief Appends one response field to the header list, catching what the
     *        allocation throws, as guarded_body does.
     *
     * @param[in,out] _state  the stream's state: its header list, and where a
     *                        caught exception waits.
     * @param[in]     _name   the field's name.
     * @param[in]     _value  the field's value.
     * @return true when the field was appended; false when the allocation
     *         threw.
     */
    inline
    bool
    guarded_field(
        DStreamState&       _state,
        const dj_pack_text& _name,
        const dj_pack_text& _value
    ) D_NOEXCEPT
    {
        try
        {
            _state.headers->push_back(DHeaderField(std::string(_name.data,
                                                               _name.length),
                                                   std::string(_value.data,
                                                               _value.length)));

            return true;
        }
        catch (...)
        {
            _state.error.keep();

            return false;
        }
    }

    /**
     * @brief Resumes the exception a callback caught, now that libcurl is off
     *        the stack.
     *
     * @param[in] _state  the stream's state; with nothing kept this returns.
     */
    inline
    void
    rethrow_caught(
        const DStreamState& _state
    )
    {
        _state.error.rethrow();

        return;
    }

#else

    /**
     * @brief Hands one body piece to the caller's sink; without exceptions
     *        there is nothing to guard against.
     *
     * @param[in,out] _state  the stream's state: its sink.
     * @param[in]     _data   the piece.
     * @param[in]     _size   the piece's length, in bytes.
     * @return the sink's answer: true to go on; false when it says stop.
     */
    inline
    bool
    guarded_body(
        DStreamState& _state,
        const char*   _data,
        std::size_t   _size
    ) D_NOEXCEPT
    {
        return (*_state.sink)(_data,
                              _size);
    }

    /**
     * @brief Appends one response field to the header list.
     *
     * @param[in,out] _state  the stream's state: its header list.
     * @param[in]     _name   the field's name.
     * @param[in]     _value  the field's value.
     * @return true: the field was appended.
     */
    inline
    bool
    guarded_field(
        DStreamState&       _state,
        const dj_pack_text& _name,
        const dj_pack_text& _value
    ) D_NOEXCEPT
    {
        _state.headers->push_back(DHeaderField(std::string(_name.data,
                                                           _name.length),
                                               std::string(_value.data,
                                                           _value.length)));

        return true;
    }

    /**
     * @brief Does nothing: without exceptions, nothing was caught.
     *
     * @param[in] _state  the stream's state; unused.
     */
    inline
    void
    rethrow_caught(
        const DStreamState& _state
    ) D_NOEXCEPT
    {
        (void)_state;

        return;
    }

#endif  // D_ENV_CPP98_HAS_EXCEPTION

    D_EXTERN_C_BEGIN

    /**
     * @brief The binding's body callback. C linkage, as the binding's pointer
     *        type requires.
     *
     * @param[in,out] _state  the stream's state, a DStreamState.
     * @param[in]     _data   the piece.
     * @param[in]     _size   the piece's length, in bytes.
     * @return guarded_body's answer: true to go on; false to stop.
     */
    inline
    bool
    d_internal_curl_hpp_on_body(
        void*       _state,
        const void* _data,
        std::size_t _size
    ) D_NOEXCEPT
    {
        return guarded_body(*static_cast<DStreamState*>(_state),
                            static_cast<const char*>(_data),
                            _size);
    }

    /**
     * @brief The binding's header callback. C linkage, as the binding's pointer
     *        type requires.
     *
     * @param[in,out] _state  the stream's state, a DStreamState.
     * @param[in]     _name   the field's name.
     * @param[in]     _value  the field's value.
     * @return guarded_field's answer: true to go on; false to stop.
     */
    inline
    bool
    d_internal_curl_hpp_on_field(
        void*        _state,
        dj_pack_text _name,
        dj_pack_text _value
    ) D_NOEXCEPT
    {
        return guarded_field(*static_cast<DStreamState*>(_state),
                             _name,
                             _value);
    }

    D_EXTERN_C_END

    /**
     * @brief The request's header fields as the binding's records, each
     *        borrowing its strings.
     *
     * @param[in] _headers  the fields.
     * @return the records, in order, valid while `_headers` is unchanged.
     */
    inline
    std::vector< ::dj_curl_header>
    c_fields(
        const DHeaderList& _headers
    )
    {
        std::vector< ::dj_curl_header> fields;

        fields.reserve(_headers.size());

        // each field in order
        for (std::size_t i = 0; i < _headers.size(); ++i)
        {
            const DHeaderField&   field = _headers[i];
            const ::dj_curl_header entry =
            {
                { field.first.data(), field.first.size() },
                { field.second.data(), field.second.size() }
            };

            fields.push_back(entry);
        }

        return fields;
    }

    /**
     * @brief The request as the binding's record, borrowing from `_request` and
     *        `_fields`.
     *
     * @param[in] _request  the request.
     * @param[in] _fields   its fields, as c_fields made them.
     * @return the record, valid while both are unchanged.
     */
    D_NODISCARD inline
    ::dj_curl_request
    c_request(
        const DRequest&                       _request,
        const std::vector< ::dj_curl_header>& _fields
    ) D_NOEXCEPT
    {
        const ::dj_curl_request record =
        {
            to_string(_request.method),
            _request.url.c_str(),
            (_fields.empty()) ? D_NULLPTR : &_fields[0],
            _fields.size(),
            { _request.body.data(), _request.body.size() }
        };

        return record;
    }

    /**
     * @brief The options as the binding's record, borrowing their strings.
     *
     * @param[in] _options  the options.
     * @return the record, valid while `_options` is unchanged: a timeout of 0
     *         or less is none, an empty user agent the default, an empty proxy
     *         the environment's, and bypass_proxy no proxy at all.
     */
    D_NODISCARD inline
    ::dj_curl_options
    c_options(
        const DOptions& _options
    ) D_NOEXCEPT
    {
        ::dj_curl_options settings = ::dj_curl_options();

        ::d_curl_options_init(&settings);
        settings.timeout_ms         = (_options.timeout_ms > 0)
                                          ? _options.timeout_ms
                                          : 0;
        settings.connect_timeout_ms = (_options.connect_timeout_ms > 0)
                                          ? _options.connect_timeout_ms
                                          : 0;
        settings.follow_redirects   = _options.follow_redirects;
        settings.max_redirects      = _options.max_redirects;
        settings.verify_tls         = _options.verify_tls;
        settings.verbose            = _options.verbose;
        settings.accept_encoding    = _options.accept_encoding.c_str();
        settings.user_agent         = (_options.user_agent.empty())
                                          ? D_NET_HTTP_DEFAULT_USER_AGENT
                                          : _options.user_agent.c_str();
        settings.proxy              = (_options.proxy.empty())
                                          ? D_NULLPTR
                                          : _options.proxy.c_str();
        settings.http_version       =
            static_cast< ::dj_curl_http_version>(_options.http_version);

        // no proxy at all, whatever the environment says
        if (_options.bypass_proxy)
        {
            settings.proxy = "";
        }

        return settings;
    }

    /**
     * @brief The binding's sink for a stream: the header callback always, the
     *        body callback only for a sink that can take a body.
     *
     * @param[in,out] _state  the stream's state, which both callbacks are
     *                        given.
     * @return the sink, valid while `_state` is.
     */
    D_NODISCARD inline
    ::dj_curl_sink
    c_sink(
        DStreamState& _state
    ) D_NOEXCEPT
    {
        const ::dj_curl_sink sink =
        {
            (!_state.sink->empty()) ? d_internal_curl_hpp_on_body
                                    : D_NULLPTR,
            d_internal_curl_hpp_on_field,
            &_state
        };

        return sink;
    }

    // DBodyCollector
    //   struct: perform's sink: appends every piece to a string.
    struct DBodyCollector
    {
        /**
         * @brief Makes a sink that appends every piece to a string.
         *
         * @param[in,out] _body  the string, borrowed for the transfer.
         */
        explicit
        DBodyCollector(
            std::string* _body
        )
            : body(_body)
        {}

        /**
         * @brief Appends one piece to the string.
         *
         * @param[in] _data    the piece.
         * @param[in] _length  the piece's length, in bytes.
         * @return true: always go on.
         */
        bool operator()(
            const char* _data,
            std::size_t _length
        ) const
        {
            body->append(_data,
                         _length);

            return true;
        }

        std::string* body;
    };

NS_END  // internal

// 4.3    Drivers
//------------------------------------------------------------------------------
/**
 * @brief Performs a request, streaming its body to `_sink` as it arrives.
 *
 * @note `_meta` receives the status and the HTTP version, the header fields
 *       of every response in a redirect chain, and the error; the body goes
 *       to the sink alone. The status and version are set only for a
 *       transfer that completed.
 *
 * @param[in]  _request  the request; borrowed for the call.
 * @param[in]  _sink     receives the body; an empty sink discards it.
 * @param[out] _meta     reset, then filled as described above.
 * @param[in]  _options  how the transfer runs.
 * @return the outcome, as stored in `_meta.error`: none once a response
 *         arrived, whatever its HTTP status; unsupported_protocol without
 *         libcurl, or for an HTTP version the libcurl in use lacks; unknown
 *         for a header field the binding refuses - a colon in its name, or
 *         a line break or NUL in either part.
 * @throws whatever `_sink` threw, rethrown once the transfer has ended and
 *         been cleaned up; and std::bad_alloc.
 */
D_NODISCARD inline
DTransportError::value
perform_stream(
    const DRequest&  _request,
    const DBodySink& _sink,
    DResponse&       _meta,
    const DOptions&  _options = DOptions()
)
{
    _meta = DResponse();

    const DTransportError::value global = internal::global_error();

    // libcurl's global state comes first, once per process
    if (global != DTransportError::none)
    {
        _meta.error = global;

        return _meta.error;
    }

    const std::vector< ::dj_curl_header> fields    =
        internal::c_fields(_request.headers);
    const ::dj_curl_request              c_request =
        internal::c_request(_request,
                            fields);
    const ::dj_curl_options              c_options =
        internal::c_options(_options);
    internal::DStreamState              state(&_sink,
                                              &_meta.headers);
    const ::dj_curl_sink                 c_sink    =
        internal::c_sink(state);
    ::dj_curl_result                     result    =
        { D_CURL_OK, 0, 0, D_HTTP_VERSION_UNKNOWN };

    (void)::d_curl_perform(&c_request,
                           &c_options,
                           &c_sink,
                           &result);
    internal::rethrow_caught(state);
    _meta.error = to_transport_error(result.status);

    // the status and version belong to a completed transfer only
    if (_meta.error == DTransportError::none)
    {
        _meta.status  = static_cast<int>(result.http_status);
        _meta.version = from_c(result.http_version);
    }

    return _meta.error;
}

/**
 * @brief Performs a request, collecting the whole response.
 *
 * @param[in] _request  the request; borrowed for the call.
 * @param[in] _options  how the transfer runs.
 * @return the response: status, header fields, and error as
 *         perform_stream fills them, and the body when error is none.
 * @throws whatever perform_stream throws.
 */
D_NODISCARD inline
DResponse
perform(
    const DRequest& _request,
    const DOptions& _options = DOptions()
)
{
    DResponse       result;
    std::string     body;
    const DBodySink sink               = internal::DBodyCollector(&body);
    const DTransportError::value error = perform_stream(_request,
                                                        sink,
                                                        result,
                                                        _options);

    // the body belongs to a completed transfer only
    if (error == DTransportError::none)
    {
        result.body.swap(body);
    }

    return result;
}

NS_END  // curl
NS_END  // net
NS_END  // djinterp


#endif  // DJINTERP_NET_CURL_HPP
