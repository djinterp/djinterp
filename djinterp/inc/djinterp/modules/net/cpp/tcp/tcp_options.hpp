/*******************************************************************************
* djinterp [net]                                                 tcp_options.hpp
*
* How C++ TCP connections are opened and listeners bound.
*   The options of tcp.hpp's connectors and acceptors, in a header of their
* own, the C++ twin of tcp_options.h: DSocketOptions, made with tcp.h's
* defaults, and the conversion to the C options that tcp.hpp hands the
* transport. tcp.hpp includes this header.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/net/cpp/tcp/tcp_options.hpp"
*     djinterp::net::DSocketOptions o;
*     o.io_timeout_ms = 5000;
*   then hand them to tcp.hpp's connect or listen.
*
* OPTIONS
* -------
*   DSocketOptions: no_delay, reuse_address and reuse_port, connect_timeout_ms
* and io_timeout_ms, and listen_backlog.
*
* CONFIGURATION
* -------------
*   cfg_tcp.h's D_CFG_TCP_LISTEN_BACKLOG is the default backlog.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/modules/net/cpp/tcp/tcp_options.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  OPTIONS
    -------
    1.  Tunables
         1.  DSocketOptions
*/

#ifndef DJINTERP_NET_TCP_OPTIONS_HPP
#define DJINTERP_NET_TCP_OPTIONS_HPP 1

// djinterp
#include "../../../../cpp/djinterp.hpp"  // framework root
#include "../net_common.hpp"             // NS_NET
#include "../../config/c/tcp/cfg_tcp.h"  // D_INTERNAL_TCP_LISTEN_BACKLOG
#include "../../c/tcp/tcp_options.h"     // dj_tcp_options


NS_DJINTERP
NS_NET


//==============================================================================
// 1.  OPTIONS
//==============================================================================

// 1.1    Tunables
//------------------------------------------------------------------------------
// 1.1.1
// DSocketOptions
//   struct: how connections are opened and listeners bound, with the
// replaced tcp.hpp's defaults; the backlog comes from cfg_tcp.h.
struct DSocketOptions
{
    /**
     * @brief Makes tcp.h's defaults: Nagle on, the address reused, no port
     *        reuse, no timeouts, and the default listen backlog.
     */
    DSocketOptions()
        : no_delay(false),
          reuse_address(true),
          reuse_port(false),
          connect_timeout_ms(0),
          io_timeout_ms(0),
          listen_backlog(D_INTERNAL_TCP_LISTEN_BACKLOG)
    {}

    bool no_delay;            // set TCP_NODELAY, disabling Nagle
    bool reuse_address;       // set SO_REUSEADDR on listeners
    bool reuse_port;          // set SO_REUSEPORT on listeners, where it exists
    long connect_timeout_ms;  // per address tried; 0 waits as the system does
    long io_timeout_ms;       // per read and write of a connection opened or
                              // accepted; 0: no limit
    int  listen_backlog;      // listen()'s backlog
};

NS_INTERNAL

    /**
     * @brief The dj_tcp_options equal to a DSocketOptions.
     *
     * @param[in] _options  the options.
     * @return the C options, field for field.
     */
    D_NODISCARD inline
    ::dj_tcp_options
    to_c_options(
        const DSocketOptions& _options
    ) D_NOEXCEPT
    {
        ::dj_tcp_options converted = ::dj_tcp_options();

        ::d_tcp_options_init(&converted);
        converted.connect_timeout_ms = _options.connect_timeout_ms;
        converted.io_timeout_ms      = _options.io_timeout_ms;
        converted.listen_backlog     = _options.listen_backlog;
        converted.no_delay           = _options.no_delay;
        converted.reuse_address      = _options.reuse_address;
        converted.reuse_port         = _options.reuse_port;

        return converted;
    }

NS_END  // internal

NS_END  // net
NS_END  // djinterp


#endif  // DJINTERP_NET_TCP_OPTIONS_HPP
