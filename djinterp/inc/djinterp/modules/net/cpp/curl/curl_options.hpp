/*******************************************************************************
* djinterp [net]                                                curl_options.hpp
*
* How a C++ libcurl transfer runs.
*   The options of curl.hpp's transfers, in a header of their own, the C++
* twin of curl_options.h: DOptions, made with d_curl_options_init's defaults
* but for http.hpp's User-Agent, and DVersionChoice, the HTTP version to ask
* for; with D_KEYWORD_CURL, the name of the namespace they live in. curl.hpp
* includes this header.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/net/cpp/curl/curl_options.hpp"
*     djinterp::net::curl::DOptions o;
*     o.timeout_ms = 30000;
*   then hand them to curl.hpp's perform with a request.
*
* OPTIONS
* -------
*   DOptions: timeout_ms and connect_timeout_ms, follow_redirects and
* max_redirects, verify_tls, verbose, accept_encoding, user_agent, proxy and
* bypass_proxy, and http_version, a DVersionChoice.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/modules/net/cpp/curl/curl_options.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  NAMESPACE
    ---------
    1.  Keyword
         1.  D_KEYWORD_CURL
2.  OPTIONS
    -------
    1.  Transfers
         1.  DVersionChoice
         2.  DOptions
*/

#ifndef DJINTERP_NET_CURL_OPTIONS_HPP
#define DJINTERP_NET_CURL_OPTIONS_HPP 1

// std
#include <string>  // std::string
// djinterp
#include "../../../../cpp/djinterp.hpp"  // framework root
#include "../http/http.hpp"              // D_NET_HTTP_DEFAULT_USER_AGENT
#include "../../c/curl/curl_options.h"   // D_CURL_HTTP_*, D_CURL_*_DEFAULT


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
// 2.  OPTIONS
//==============================================================================

// 2.1    Transfers
//------------------------------------------------------------------------------
// 2.1.1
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

// 2.1.2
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

NS_END  // curl
NS_END  // net
NS_END  // djinterp


#endif  // DJINTERP_NET_CURL_OPTIONS_HPP
