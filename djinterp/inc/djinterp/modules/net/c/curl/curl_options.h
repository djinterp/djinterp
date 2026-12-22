/*******************************************************************************
* djinterp [net]                                                  curl_options.h
*
* How a libcurl transfer is sent.
*   The options of curl.h's transfers, in a header of their own, which curl.h
* includes and curl.hpp's DOptions mirrors: the timeouts, redirects, TLS
* verification, verbosity, the codings to accept, the User-Agent, the proxy
* and the HTTP version, with the defaults d_curl_options_init states.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/net/c/curl/curl_options.h"
*     struct dj_curl_options o;
*     d_curl_options_init(&o);
*     o.timeout_ms = 30000;
*   then hand them to d_curl_perform with a request.
*
* OPTIONS
* -------
*   dj_curl_options and its enum dj_curl_http_version;
* D_CURL_USER_AGENT_DEFAULT and D_CURL_MAX_REDIRECTS_DEFAULT, and
* d_curl_options_init, which fills the options with them.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. d_curl_options_init is defined in
* curl.c.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/net/c/curl/curl_options.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONSTANTS
    ---------
    1.  Defaults
         1.  D_CURL_USER_AGENT_DEFAULT
         2.  D_CURL_MAX_REDIRECTS_DEFAULT
2.  TYPES
    -----
    1.  Options
         1.  dj_curl_http_version
         2.  dj_curl_options
3.  OPERATIONS
    ----------
    1.  Initialization
         1.  d_curl_options_init
*/

#ifndef DJINTERP_C_NET_CURL_OPTIONS_H
#define DJINTERP_C_NET_CURL_OPTIONS_H 1

// std
#include <stdbool.h>  // bool
// djinterp
#include "../../../../c/djinterp.h"  // framework root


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
// 2.  TYPES
//==============================================================================

// 2.1    Options
//------------------------------------------------------------------------------
// 2.1.1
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

// 2.1.2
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


//==============================================================================
// 3.  OPERATIONS
//==============================================================================

// 3.1    Initialization
//------------------------------------------------------------------------------
// 3.1.1
// d_curl_options_init
//   function: fills _options with the defaults: no timeouts, redirects followed
// up to D_CURL_MAX_REDIRECTS_DEFAULT, TLS verified, quiet, every coding
// accepted, the default User-Agent, libcurl's default proxy, and libcurl's
// choice of HTTP version. A NULL _options is ignored.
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

D_EXTERN_C_END


#endif  // DJINTERP_C_NET_CURL_OPTIONS_H
