/*******************************************************************************
* djinterp [net]                                              server_options.hpp
*
* How the C++ HTTP server takes its connections and requests.
*   The options of server.hpp's HTTP servers, in a header of their own:
* DServerOptions, its limits on heads, bodies, requests and connections,
* keep-alive, and the Server header it sends, with the defaults its
* constructor makes. server.hpp includes this header.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/net/cpp/server_options.hpp"
*     djinterp::net::http::DServerOptions o;
*     o.max_connections = 16u;
*   then hand them to server.hpp's server with a handler.
*
* OPTIONS
* -------
*   DServerOptions: keep_alive, max_header_bytes, max_body_bytes,
* max_requests_per_connection, max_connections and server_name.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/modules/net/cpp/server_options.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  OPTIONS
    -------
    1.  Server
         1.  DServerOptions
*/

#ifndef DJINTERP_NET_SERVER_OPTIONS_HPP
#define DJINTERP_NET_SERVER_OPTIONS_HPP 1

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root
#include "./net_common.hpp"           // NS_NET


NS_DJINTERP
NS_NET
D_NAMESPACE(http)


//==============================================================================
// 1.  OPTIONS
//==============================================================================

// 1.1    Server
//------------------------------------------------------------------------------
// 1.1.1
// DServerOptions
//   struct: tunables for the HTTP server. Defaults: keep-alive on, a 64 KiB
// header cap, a 32 MiB body cap, up to 100 requests per kept-alive connection,
// at most 64 connections served at once, and an identifying Server header. The
// header cap is a request's whole head's, its request line with it, and again a
// chunked body's extensions' and trailers' together.
struct DServerOptions
{
    /**
     * @brief Makes the default options: keep-alive, 64 KiB of head, 32 MiB of
     *        body, 100 requests a connection, 64 connections at once, and the
     *        server name "djinterp-http/1.0".
     */
    DServerOptions()
        : keep_alive(true),
          max_header_bytes(64u * 1024u),
          max_body_bytes(32u * 1024u * 1024u),
          max_requests_per_connection(100),
          max_connections(64u),
          server_name("djinterp-http/1.0")
    {}

    bool        keep_alive;
    std::size_t max_header_bytes;
    std::size_t max_body_bytes;
    int         max_requests_per_connection;
    std::size_t max_connections;
    std::string server_name;
};

NS_END  // http
NS_END  // net
NS_END  // djinterp


#endif  // DJINTERP_NET_SERVER_OPTIONS_HPP
