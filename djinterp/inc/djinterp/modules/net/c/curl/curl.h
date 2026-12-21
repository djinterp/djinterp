/*******************************************************************************
* djinterp [net]                                                          curl.h
*
* The libcurl binding: HTTP and the other URL schemes libcurl speaks, from C.
*   djinterp's HTTP goes through libcurl for now. Someday it will hold a
* native implementation as well, beside this binding.
*   A request - method, URL, header fields, body - and a set of options go
* in; the response's status comes back, and its body and header fields flow
* to callbacks as they arrive. One call performs one transfer on its own easy
* handle, blocking until it ends:
*     - error codes, one per way a transfer can fail                 [2]
*     - library queries: version, features, global state             [3]
*     - requests and options, with libcurl's defaults made explicit  [4]
*     - transfers: the sink callbacks, the result, and the driver    [5]
*   NO LIBCURL TYPE APPEARS HERE. The header compiles everywhere; where the
* build lacks libcurl (cfg_curl.h), every transfer reports
* D_CURL_ERROR_UNSUPPORTED and the queries report nothing, so a caller
* decides at run time instead of by conditional compilation.
*   Text spans are dj_pack_text and byte spans dj_pack_bytes, from
* sink_common.h. Every declaration has C linkage.
*   Include this header by its path from the framework root: a build that
* put inc/djinterp/net on its include path would let this file answer for
* libcurl's own <curl/curl.h>.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/net/c/curl/curl.h"
*     struct dj_curl_request req = { "GET", "https://example.com/" };
*     struct dj_curl_options opt;
*     struct dj_curl_result  res;
*     d_curl_global_init();
*     d_curl_options_init(&opt);
*     d_curl_perform(&req, &opt, &sink, &res);
*     d_curl_global_cleanup();
*   The sink's body and header callbacks receive the response as it arrives.
* Call d_curl_global_init once, before any thread performs a transfer. Link
* curl.c and, where cfg_curl.h builds the binding, libcurl.
*
* OPTIONS
* -------
*   Each transfer's dj_curl_options: timeout_ms and connect_timeout_ms,
* follow_redirects and max_redirects, verify_tls, verbose, accept_encoding,
* user_agent, proxy and http_version. d_curl_options_init sets libcurl's
* defaults, made explicit.
*
* CONFIGURATION
* -------------
*   cfg_curl.h's D_CFG_CURL: 0, or no libcurl, and every transfer reports
* D_CURL_ERROR_UNSUPPORTED while the queries report nothing, so a caller decides
* at run time.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/net/c/curl/curl.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.27
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONSTANTS
    ---------
    1.  Defaults
         1.  D_CURL_USER_AGENT_DEFAULT
         2.  D_CURL_MAX_REDIRECTS_DEFAULT
2.  ERRORS
    ------
    1.  Error codes
         1.  dj_curl_error
    2.  Error queries
3.  LIBRARY
    -------
    1.  Features
         1.  dj_curl_feature
    2.  Library queries
    3.  Global state
4.  REQUESTS
    --------
    1.  Request records
         1.  dj_curl_header
         2.  dj_curl_request
         3.  dj_curl_http_version
         4.  dj_curl_options
    2.  Request operations
5.  TRANSFERS
    ---------
    1.  Sinks and results
         1.  dj_curl_body_fn
         2.  dj_curl_header_fn
         3.  dj_curl_sink
         4.  dj_curl_result
    2.  Performing a transfer
*/

#ifndef DJINTERP_C_NET_CURL_H
#define DJINTERP_C_NET_CURL_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../../../../c/djinterp.h"          // framework root
#include "../../../../c/util/sink_common.h"  // dj_pack_text, dj_pack_bytes
#include "../net_common.h"                   // dj_net_error
#include "../http/http.h"                    // dj_http_version
// re_std
#include "../../../../../re_std/c/cstdint/dstdint.h"  // uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  CONSTANTS
//==============================================================================

// 1.1    Defaults
//------------------------------------------------------------------------------
// 1.1.1
// D_CURL_USER_AGENT_DEFAULT
//   constant: the User-Agent a request sends when its options name none.
#define D_CURL_USER_AGENT_DEFAULT    "djinterp"

// 1.1.2
// D_CURL_MAX_REDIRECTS_DEFAULT
//   constant: how many redirects d_curl_options_init allows a transfer to
// follow.
#define D_CURL_MAX_REDIRECTS_DEFAULT 30


//==============================================================================
// 2.  ERRORS
//==============================================================================
// how a transfer ended, as seen from the transport: OK means a response
// arrived, whatever its HTTP status. The categories are those of the C++
// layer's transport_error, so the two translate one for one; the C binding
// adds INVALID_ARGUMENT and UNSUPPORTED.

// 2.1    Error codes
//------------------------------------------------------------------------------
// 2.1.1
// dj_curl_error
//   enum: the result of a transfer or a library call. Values are pinned. The
// less obvious ones:
//     UNSUPPORTED           the build has no libcurl.
//     UNSUPPORTED_PROTOCOL  libcurl does not speak the URL's scheme, or the
//                           HTTP version the options ask for.
//     URL_MALFORMED         the URL does not parse.
//     TLS                   the TLS handshake failed, or the peer failed
//                           verification.
//     SINK                  a sink refused data, or libcurl could not
//                           deliver it.
//     UNKNOWN               any other libcurl failure; the result's code
//                           holds libcurl's own number.
enum dj_curl_error
{
    D_CURL_OK                         = 0,
    D_CURL_ERROR_INVALID_ARGUMENT     = 0x001,
    D_CURL_ERROR_UNSUPPORTED          = 0x002,
    D_CURL_ERROR_UNSUPPORTED_PROTOCOL = 0x003,
    D_CURL_ERROR_RESOLVE              = 0x004,
    D_CURL_ERROR_CONNECT              = 0x005,
    D_CURL_ERROR_TIMED_OUT            = 0x006,
    D_CURL_ERROR_TLS                  = 0x007,
    D_CURL_ERROR_TOO_MANY_REDIRECTS   = 0x008,
    D_CURL_ERROR_SINK                 = 0x009,
    D_CURL_ERROR_SOURCE               = 0x00A,
    D_CURL_ERROR_CANCELED             = 0x00B,
    D_CURL_ERROR_OUT_OF_MEMORY        = 0x00C,
    D_CURL_ERROR_UNKNOWN              = 0x00D,
    D_CURL_ERROR_URL_MALFORMED        = 0x00E
};

// 2.2    Error queries
//------------------------------------------------------------------------------
// pure lookups; they never fail. d_curl_error_string gives the error's name
// in lower case ("timed out"), or "invalid status" for a value not listed.
// d_curl_code_message gives libcurl's own text for one of its codes, as
// dj_curl_result.code carries them, or NULL without libcurl.
// d_curl_error_to_net gives the dj_net_error an error maps to, by the rules
// net.h gives with it.
/**
 * @brief Names a status in lower case, as "timed out".
 *
 * @param[in] _error  the status.
 * @return the name, static; "invalid status" for a value the enum does not
 *         list.
 */
const char*
d_curl_error_string(
    enum dj_curl_error _error
);

/**
 * @brief Gives libcurl's own text for one of its codes.
 *
 * @param[in] _code  the code, as dj_curl_result.code carries it.
 * @return libcurl's text, static; NULL in a build without libcurl.
 */
const char*
d_curl_code_message(
    int _code
);

/**
 * @brief Maps a status to the dj_net_error net.h's rules give it.
 *
 * @param[in] _error  the status.
 * @return the error; D_NET_ERROR_UNKNOWN for a value outside the enum.
 */
enum dj_net_error
d_curl_error_to_net(
    enum dj_curl_error _error
);


//==============================================================================
// 3.  LIBRARY
//==============================================================================
// what the libcurl this program runs with can do. Whether the build has an
// API is fixed at compile time (env_curl.h); whether the library supports a
// feature - HTTP/2, a TLS backend - is a property of the library found at
// run time, which these report.

// 3.1    Features
//------------------------------------------------------------------------------
// 3.1.1
// dj_curl_feature
//   enum: a capability libcurl reports at run time.
//     SSL         can speak TLS.
//     HTTP2       can speak HTTP/2.
//     HTTP3       can speak HTTP/3.
//     IPV6        can use IPv6.
//     LIBZ        can decode gzip and deflate.
//     BROTLI      can decode Brotli.
//     ZSTD        can decode Zstandard.
//     ASYNCH_DNS  resolves names without blocking the transfer's thread.
//     THREADSAFE  initializes its global state thread-safely.
enum dj_curl_feature
{
    D_CURL_FEATURE_SSL        = 1,
    D_CURL_FEATURE_HTTP2      = 2,
    D_CURL_FEATURE_HTTP3      = 3,
    D_CURL_FEATURE_IPV6       = 4,
    D_CURL_FEATURE_LIBZ       = 5,
    D_CURL_FEATURE_BROTLI     = 6,
    D_CURL_FEATURE_ZSTD       = 7,
    D_CURL_FEATURE_ASYNCH_DNS = 8,
    D_CURL_FEATURE_THREADSAFE = 9
};

// 3.2    Library queries
//------------------------------------------------------------------------------
// pure queries of the libcurl in use; they never fail. d_curl_version gives
// its version text ("8.5.0") and d_curl_version_number its version as
// 0xMMmmpp, or NULL and 0 without libcurl. d_curl_supports reports a
// feature, false for one the build's headers predate and without libcurl.
/**
 * @brief Gives the version text of the libcurl in use.
 *
 * @return the text, as "8.5.0", static; NULL in a build without libcurl. It may
 *         be newer than the headers the build used.
 */
const char*
d_curl_version(void);

/**
 * @brief Gives the version of the libcurl in use.
 *
 * @return the version as 0xMMmmpp; 0 in a build without libcurl.
 */
uint32_t
d_curl_version_number(void);

/**
 * @brief Whether the libcurl in use has a feature.
 *
 * @param[in] _feature  the feature.
 * @return true if it has it; false if not, for a feature the build's headers
 *         predate, and in a build without libcurl.
 */
bool
d_curl_supports(
    enum dj_curl_feature _feature
);

// 3.3    Global state
//------------------------------------------------------------------------------
/**
 * @brief Initializes libcurl's global state: TLS, sockets, and the rest.
 *
 * @note Optional: the first transfer initializes it otherwise. Where
 *       d_curl_supports(D_CURL_FEATURE_THREADSAFE) is false, call this, or
 *       perform a transfer, before starting other threads that use the
 *       binding, as libcurl requires.
 *
 * @post Each successful call is balanced by one d_curl_global_cleanup,
 *       which releases what it acquired; the last frees libcurl's global
 *       state. Without libcurl, d_curl_global_cleanup does nothing.
 * @return D_CURL_OK; D_CURL_ERROR_OUT_OF_MEMORY or
 *         D_CURL_ERROR_UNKNOWN if libcurl fails; or
 *         D_CURL_ERROR_UNSUPPORTED without libcurl.
 */
enum dj_curl_error
d_curl_global_init(void);

/**
 * @brief Balances one successful d_curl_global_init; the last releases
 *        libcurl's global state.
 *
 * @note Without libcurl it does nothing.
 */
void
d_curl_global_cleanup(void);


//==============================================================================
// 4.  REQUESTS
//==============================================================================
// A request and its options are plain records the caller fills and owns,
// borrowed only for the duration of d_curl_perform; libcurl copies what it
// keeps. Options start from d_curl_options_init, which states libcurl's
// defaults explicitly, so weakening one - verify_tls, say - is a visible
// assignment.

// 4.1    Request records
//------------------------------------------------------------------------------
// 4.1.1
// dj_curl_header
//   struct: one request header field. The name is not empty and holds no
// colon, and neither part holds a line break or a NUL, so no field can end
// early and smuggle in another. An empty value removes a header libcurl
// would send itself (Expect, say), which is libcurl's convention.
struct dj_curl_header
{
    struct dj_pack_text name;
    struct dj_pack_text value;
};

// 4.1.2
// dj_curl_request
//   struct: what to send.
//     method        the method token ("GET", "POST", "PATCH", ...), sent as
//                   given; NULL lets libcurl choose: GET, or POST when
//                   there is a body. "HEAD" asks for no body.
//     url           the URL, NUL-terminated.
//     headers       header_count fields, sent in order after libcurl's own.
//     body          the request body, which libcurl copies; empty for none.
struct dj_curl_request
{
    const char*                  method;
    const char*                  url;
    const struct dj_curl_header* headers;
    size_t                       header_count;
    struct dj_pack_bytes         body;
};

// 4.1.3
// dj_curl_http_version
//   enum: which HTTP version a transfer asks for. Values are pinned.
//     DEFAULT                 libcurl's choice: from 7.62, HTTP_2_TLS where
//                             libcurl has HTTP/2 and HTTP_1_1 where it
//                             doesn't; before 7.62, HTTP_1_1.
//     HTTP_1_0                HTTP/1.0.
//     HTTP_1_1                HTTP/1.1, never HTTP/2.
//     HTTP_2                  HTTP/2 where the server agrees: by ALPN over
//                             TLS, and by an Upgrade to h2c in the clear;
//                             HTTP/1.1 where it doesn't.
//     HTTP_2_TLS              HTTP/2 over TLS, as HTTP_2; HTTP/1.1 in the
//                             clear.
//     HTTP_2_PRIOR_KNOWLEDGE  HTTP/2 from the first byte in the clear, with
//                             no Upgrade, for a server known to speak it; a
//                             server that doesn't fails the transfer. Over
//                             TLS, as HTTP_2.
//     HTTP_3                  HTTP/3 over QUIC where the server answers it,
//                             and HTTP/2 or HTTP/1.1 over TLS where QUIC
//                             doesn't connect; from libcurl 7.88. Before
//                             7.88 libcurl has no fallback, and it is
//                             HTTP_3_ONLY.
//     HTTP_3_ONLY             HTTP/3 over QUIC, or the transfer fails.
//   QUIC carries its own TLS, so HTTP/3 is an https URL's alone. In the
// clear, HTTP_3 is HTTP/1.1, and HTTP_3_ONLY fails before connecting
// (libcurl 8.11 reports it as URL_MALFORMED).
//   Any but DEFAULT needs a libcurl that has it. HTTP/2's three need
// d_curl_supports(D_CURL_FEATURE_HTTP2), and headers from 7.33 (HTTP_2), 7.47
// (HTTP_2_TLS) and 7.49 (HTTP_2_PRIOR_KNOWLEDGE); HTTP/3's two need
// d_curl_supports(D_CURL_FEATURE_HTTP3), and headers from 7.66 (HTTP_3) and
// 7.88 (HTTP_3_ONLY). Without them the transfer fails as
// UNSUPPORTED_PROTOCOL before a byte is sent. dj_curl_result says which
// version the response came in.
enum dj_curl_http_version
{
    D_CURL_HTTP_DEFAULT           = 0,
    D_CURL_HTTP_1_0               = 1,
    D_CURL_HTTP_1_1               = 2,
    D_CURL_HTTP_2                 = 3,
    D_CURL_HTTP_2_TLS             = 4,
    D_CURL_HTTP_2_PRIOR_KNOWLEDGE = 5,
    D_CURL_HTTP_3                 = 6,
    D_CURL_HTTP_3_ONLY            = 7
};

// 4.1.4
// dj_curl_options
//   struct: how to send it.
//     timeout_ms          the whole transfer's limit; 0 for none.
//     connect_timeout_ms  the connection phase's limit; 0 for libcurl's.
//     follow_redirects    follow Location, up to max_redirects times.
//     verify_tls          verify the peer's certificate and name. Turning
//                         it off is insecure.
//     verbose             have libcurl describe the transfer on stderr.
//     accept_encoding     the codings to accept and decode: "" for every
//                         one libcurl supports, NULL for none.
//     user_agent          the User-Agent; NULL for
//                         D_CURL_USER_AGENT_DEFAULT.
//     proxy               the proxy URL; NULL for libcurl's default, which
//                         reads the environment's proxy variables, and ""
//                         for none, whatever the environment says.
//     http_version        the HTTP version to ask for; DEFAULT for
//                         libcurl's choice.
struct dj_curl_options
{
    long                      timeout_ms;
    long                      connect_timeout_ms;
    bool                      follow_redirects;
    long                      max_redirects;
    bool                      verify_tls;
    bool                      verbose;
    const char*               accept_encoding;
    const char*               user_agent;
    const char*               proxy;
    enum dj_curl_http_version http_version;
};

// 4.2    Request operations
//------------------------------------------------------------------------------
// d_curl_options_init fills _options with the defaults: no timeouts,
// redirects followed up to D_CURL_MAX_REDIRECTS_DEFAULT, TLS verified, quiet,
// every coding accepted, the default User-Agent, libcurl's default proxy, and
// libcurl's choice of HTTP version.
// A NULL _options is ignored.
/**
 * @brief Fills options with the defaults.
 *
 * @note The defaults: no timeouts, redirects followed up to
 *       D_CURL_MAX_REDIRECTS_DEFAULT, TLS verified, quiet, every coding
 *       accepted, the default User-Agent, libcurl's default proxy and its
 *       choice of HTTP version.
 *
 * @param[out] _options  the options; NULL is ignored.
 */
void
d_curl_options_init(
    struct dj_curl_options* _options
);


//==============================================================================
// 5.  TRANSFERS
//==============================================================================
// A transfer delivers the response as it arrives: body bytes in whatever
// pieces the network yields, and each header field parsed into a name and a
// value. Where redirects are followed, the header fields of every response
// in the chain are delivered, in order, and only the last response's body.
// A callback that returns false ends the transfer with SINK.

// 5.1    Sinks and results
//------------------------------------------------------------------------------
// 5.1.1
// dj_curl_body_fn
//   function pointer: receives _size (at least 1) bytes of response body.
// Returns true to continue the transfer, false to end it.
typedef bool (*dj_curl_body_fn)(void*       _context,
                                const void* _data,
                                size_t      _size);

// 5.1.2
// dj_curl_header_fn
//   function pointer: receives one response header field, its name as sent
// and its value without surrounding blanks, both borrowed for the call.
// Status lines - those beginning "HTTP/" - and the blank line ending a
// header block are not delivered.
// Returns true to continue the transfer, false to end it.
typedef bool (*dj_curl_header_fn)(void*              _context,
                                  struct dj_pack_text _name,
                                  struct dj_pack_text _value);

// 5.1.3
// dj_curl_sink
//   struct: where a response goes. A NULL body or header discards what it
// would have received; context goes to both.
struct dj_curl_sink
{
    dj_curl_body_fn   body;
    dj_curl_header_fn header;
    void*             context;
};

// 5.1.4
// dj_curl_result
//   struct: how a transfer ended.
//     status       the outcome.
//     code         libcurl's own code for it, 0 for success; see
//                  d_curl_code_message.
//     http_status  the last response's status code, 0 if none arrived -
//                  set even when the transfer then failed, as when a sink
//                  ended it.
//     http_version the HTTP version the last response came in;
//                  D_HTTP_VERSION_UNKNOWN if none arrived, or where
//                  libcurl predates 7.50, which first reports it.
struct dj_curl_result
{
    enum dj_curl_error   status;
    int                  code;
    long                 http_status;
    enum dj_http_version http_version;
};

// 5.2    Performing a transfer
//------------------------------------------------------------------------------
/**
 * @brief Performs one transfer, blocking until it ends.
 *
 * @note Each call uses its own easy handle, so calls on different threads
 *       may run at once, subject to the note on d_curl_global_init. The
 *       binding never lets libcurl install signal handlers
 *       (CURLOPT_NOSIGNAL), as multi-threaded programs need.
 *
 * @param[in]  _request  the request; borrowed for the call.
 * @param[in]  _options  the options; NULL for d_curl_options_init's.
 * @param[in]  _sink     where the response goes; NULL discards it.
 * @param[out] _out      receives how the transfer ended; may be NULL.
 * @return the transfer's status, as stored in `_out->status`:
 *         D_CURL_OK once a response has been received, whatever its
 *         HTTP status; D_CURL_ERROR_INVALID_ARGUMENT for a NULL `_request`
 *         or URL, a header field breaking dj_curl_header's rules, a span
 *         with a NULL pointer and a nonzero size, or an http_version
 *         dj_curl_http_version doesn't list, checked before libcurl is
 *         asked anything; D_CURL_ERROR_UNSUPPORTED without libcurl; or the
 *         category of the transfer's failure.
 */
enum dj_curl_error
d_curl_perform(
    const struct dj_curl_request* _request,
    const struct dj_curl_options* _options,
    const struct dj_curl_sink*    _sink,
    struct dj_curl_result*        _out
);

D_EXTERN_C_END


#endif  // DJINTERP_C_NET_CURL_H
