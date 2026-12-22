/*******************************************************************************
* djinterp [net]                                                   tcp_options.h
*
* How TCP connections are opened and listeners bound.
*   The options of tcp.h's connects and listens, in a header of their own, so
* a unit that fills or reads them need not take the transport's whole
* interface: the connect and I/O timeouts, the listen backlog, Nagle, and
* address and port reuse. tcp.h includes this header.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/net/c/tcp/tcp_options.h"
*     struct dj_tcp_options o;
*     d_tcp_options_init(&o);
*     o.io_timeout_ms = 5000;
*   then hand them to d_tcp_connect or d_tcp_listen; NULL there takes
* d_tcp_options_init's defaults.
*
* OPTIONS
* -------
*   dj_tcp_options: the connect and I/O timeouts, the backlog, no_delay,
* reuse_address and reuse_port; d_tcp_options_init fills it with the defaults.
*
* CONFIGURATION
* -------------
*   cfg_tcp.h's D_CFG_TCP_LISTEN_BACKLOG is d_tcp_options_init's backlog; the
* function is defined in tcp.c.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/net/c/tcp/tcp_options.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  Options
         1.  dj_tcp_options
2.  OPERATIONS
    ----------
    1.  Defaults
         1.  d_tcp_options_init
*/

#ifndef DJINTERP_C_NET_TCP_OPTIONS_H
#define DJINTERP_C_NET_TCP_OPTIONS_H 1

// std
#include <stdbool.h>  // bool
// djinterp
#include "../../../../c/djinterp.h"  // framework root


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    Options
//------------------------------------------------------------------------------
// 1.1.1
// dj_tcp_options
//   struct: how connections are opened and listeners bound. Fill it with
// d_tcp_options_init, then change what differs.
struct dj_tcp_options
{
    long connect_timeout_ms;  // per address tried; 0 or less waits as the
                              // system does
    long io_timeout_ms;       // per read and per write of a connection
                              // opened or accepted; 0 or less: no limit
    int  listen_backlog;      // listen()'s backlog
    bool no_delay;            // set TCP_NODELAY, disabling Nagle
    bool reuse_address;       // SO_REUSEADDR on listeners; BSD sockets only
    bool reuse_port;          // set SO_REUSEPORT on listeners, where it exists
};


//==============================================================================
// 2.  OPERATIONS
//==============================================================================

// 2.1    Defaults
//------------------------------------------------------------------------------
// 2.1.1
// d_tcp_options_init
//   function: no connect or I/O timeout, cfg_tcp.h's backlog, Nagle left on,
// SO_REUSEADDR on, SO_REUSEPORT off; a NULL argument is ignored. reuse_address
// does nothing under Winsock: Windows rebinds an address its last listener left
// in TIME_WAIT without it, and Winsock's SO_REUSEADDR would let a second
// listener take a port another holds.
/**
 * @brief Fills TCP options with the defaults.
 *
 * @note The defaults: no connect or I/O timeout, cfg_tcp.h's backlog, Nagle
 *       left on, SO_REUSEADDR on and SO_REUSEPORT off. reuse_address does
 *       nothing under Winsock.
 *
 * @param[out] _options  the options; NULL is ignored.
 */
void
d_tcp_options_init(
    struct dj_tcp_options* _options
);

D_EXTERN_C_END


#endif  // DJINTERP_C_NET_TCP_OPTIONS_H
