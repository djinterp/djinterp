/*******************************************************************************
* djinterp [net]                                                     tcp_tests.h
*
* Tests of the TCP transport.
*   Real sockets over loopback: every test listens on an ephemeral port or a
* unix-domain path of its own, so the suite needs no network and no fixed
* port. The support helpers open and close connected pairs; the tests that
* need a second party - a blocked accept, bulk transfers - run it on a
* POSIX thread. Needs the BSD sockets backend. Each test returns true when
* every assertion held.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/net/c/tcp/tcp_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.28
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SUPPORT
    -------
    1.  Types
         1.  dj_tests_tcp_case
         2.  dj_tests_tcp_pair
         3.  dj_tests_tcp_codes
    2.  Helpers
    3.  The platform
2.  TESTS
    -----
    1.  Connections
    2.  Listeners
    3.  Two parties
    4.  Limits and counts
    5.  The section
*/

#ifndef DJINTERP_NET_TCP_TCP_TESTS_H
#define DJINTERP_NET_TCP_TCP_TESTS_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../../../../inc/djinterp/modules/net/c/tcp/tcp.h"  // the module
#include "../net_tests_assert.h"  // asserts
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  SUPPORT
//==============================================================================

// 1.1    Types
//------------------------------------------------------------------------------
// 1.1.1
// dj_tests_tcp_case
//   struct: a named test, as the section's table lists it.
struct dj_tests_tcp_case
{
    const char* name;
    bool        (*run)(struct dj_test_suite* _suite);
};

// 1.1.2
// dj_tests_tcp_pair
//   struct: both ends of one loopback connection, and the listener that
// made it.
struct dj_tests_tcp_pair
{
    struct dj_tcp_listener   listener;
    struct dj_tcp_connection client;
    struct dj_tcp_connection server;
};

// 1.1.3
// dj_tests_tcp_codes
//   struct: the native codes the platform gives a call that would block, a
// refused connection, and a write the connection no longer takes: EAGAIN,
// ECONNREFUSED and EPIPE, or Winsock's counterparts.
struct dj_tests_tcp_codes
{
    int would_block;
    int refused;
    int reset;
};

// 1.2    Helpers
//------------------------------------------------------------------------------
// endpoints and pairs - a pair listens on 127.0.0.1 port 0, connects, and
// accepts; opening reports false, leaving everything closed, on any failure
/**
 * @brief A TCP endpoint of a host and a port.
 *
 * @param[out] _out   receives the endpoint.
 * @param[in]  _host  the host; it must fit a record.
 * @param[in]  _port  the port.
 * @return true when made; false otherwise.
 */
bool
d_tests_tcp_endpoint(
    struct dj_net_endpoint* _out,
    const char*             _host,
    dj_net_port             _port
);

/**
 * @brief Listens on an ephemeral loopback port, connects, and accepts, in one
 *        thread.
 *
 * @param[out] _pair     the pair.
 * @param[in]  _options  the options; NULL for the defaults.
 * @return true when open; false otherwise.
 */
bool
d_tests_tcp_pair_open(
    struct dj_tests_tcp_pair*    _pair,
    const struct dj_tcp_options* _options
);

/**
 * @brief Closes a pair's three sockets; each close tolerates what is closed
 *        already.
 *
 * @param[in,out] _pair  the pair.
 */
void
d_tests_tcp_pair_close(
    struct dj_tests_tcp_pair* _pair
);

/**
 * @brief Writes a short text on one end and reads it whole on the other.
 *
 * @param[in,out] _from  the end that writes.
 * @param[in,out] _to    the end that reads.
 * @param[in]     _text  the text.
 * @return true when it arrived whole; false otherwise.
 */
bool
d_tests_tcp_exchange(
    struct dj_tcp_connection* _from,
    struct dj_tcp_connection* _to,
    const char*               _text
);

// 1.3    The platform
//------------------------------------------------------------------------------
// what the tests ask of the system, written once for BSD sockets and once
// for Winsock (tcp_tests_native.c); the tests call only tcp.h and these
// time - a pause of at least the time given, a monotonic clock in
// milliseconds, and a watchdog that ends the process when time runs out
/**
 * @brief Sleeps for at least a time.
 *
 * @param[in] _milliseconds  the time, in milliseconds.
 */
void
d_tests_tcp_pause_ms(
    long _milliseconds
);

/**
 * @brief Milliseconds since the first reading, by the monotonic clock.
 *
 * @return the milliseconds.
 */
long
d_tests_tcp_now_ms(void);

/**
 * @brief Starts a thread that ends the process after a time, for a run that
 *        hangs.
 *
 * @param[in] _seconds  the time, in seconds.
 */
void
d_tests_tcp_watchdog(
    unsigned _seconds
);

// sockets - whether one is closed; an inheritable copy of one (a dup() of
// a BSD socket, a Winsock socket itself marked inheritable), whether one is
// inherited, and the copy dropped; TCP_NODELAY as read back; non-blocking
// mode set; and a SO_RCVTIMEO or SO_SNDTIMEO limit as read back, in
// milliseconds, or -1 when unreadable
/**
 * @brief Whether a socket is closed.
 *
 * @param[in] _socket  the socket.
 * @return true if so; false otherwise.
 */
bool
d_tests_tcp_descriptor_closed(
    dj_tcp_socket _socket
);

/**
 * @brief A copy of a socket that a child process would inherit.
 *
 * @param[in] _socket  the socket.
 * @return the copy, for d_tests_tcp_drop.
 */
dj_tcp_socket
d_tests_tcp_inheritable(
    dj_tcp_socket _socket
);

/**
 * @brief Whether a child process would inherit a socket.
 *
 * @param[in] _socket  the socket.
 * @return true if so; false otherwise.
 */
bool
d_tests_tcp_inherited(
    dj_tcp_socket _socket
);

/**
 * @brief Lets go of a copy d_tests_tcp_inheritable made.
 *
 * @param[in] _copy  the copy.
 */
void
d_tests_tcp_drop(
    dj_tcp_socket _copy
);

/**
 * @brief TCP_NODELAY as a socket reports it.
 *
 * @param[in]  _socket  the socket.
 * @param[out] _on      receives whether it is on.
 * @return true when read; false otherwise.
 */
bool
d_tests_tcp_no_delay(
    dj_tcp_socket _socket,
    bool*         _on
);

/**
 * @brief Puts a socket in non-blocking mode.
 *
 * @param[in] _socket  the socket.
 * @return true when done; false otherwise.
 */
bool
d_tests_tcp_nonblocking(
    dj_tcp_socket _socket
);

/**
 * @brief A SO_RCVTIMEO or SO_SNDTIMEO limit as a socket reports it.
 *
 * @param[in] _socket   the socket.
 * @param[in] _receive  whether the receive limit is asked for, not the send.
 * @return the limit, in milliseconds; -1 when it cannot be read.
 */
long
d_tests_tcp_timeout_ms(
    dj_tcp_socket _socket,
    bool          _receive
);

// the system - its native error codes, its name for the machine, a
// unix-domain path for this process and tag, and whether a path exists
/**
 * @brief The system's codes for a call that would block, a refused connection,
 *        and a write after the connection's own shutdown.
 *
 * @return the codes.
 */
struct dj_tests_tcp_codes
d_tests_tcp_native_codes(void);

/**
 * @brief The machine's name, as gethostname gives it.
 *
 * @param[out] _buffer    receives the name, terminated.
 * @param[in]  _capacity  the size of `_buffer`.
 * @return true when read; false otherwise.
 */
bool
d_tests_tcp_system_name(
    char*  _buffer,
    size_t _capacity
);

/**
 * @brief A unix-domain path unique to this process and a tag, in the temporary
 *        folder.
 *
 * @param[out] _buffer    receives the path, terminated.
 * @param[in]  _capacity  the size of `_buffer`.
 * @param[in]  _tag       the tag.
 * @return true when it fits; false otherwise.
 */
bool
d_tests_tcp_unix_path(
    char*       _buffer,
    size_t      _capacity,
    const char* _tag
);

/**
 * @brief Whether anything is at a path.
 *
 * @param[in] _path  the path.
 * @return true if so; false otherwise.
 */
bool
d_tests_tcp_path_exists(
    const char* _path
);


//==============================================================================
// 2.  TESTS
//==============================================================================

// 2.1    Connections
//------------------------------------------------------------------------------
bool
d_tests_tcp_options(
    struct dj_test_suite* _suite
);

bool
d_tests_tcp_closed(
    struct dj_test_suite* _suite
);

bool
d_tests_tcp_refusals(
    struct dj_test_suite* _suite
);

bool
d_tests_tcp_loopback(
    struct dj_test_suite* _suite
);

bool
d_tests_tcp_half_close(
    struct dj_test_suite* _suite
);

bool
d_tests_tcp_net_view(
    struct dj_test_suite* _suite
);

bool
d_tests_tcp_refused(
    struct dj_test_suite* _suite
);

bool
d_tests_tcp_names(
    struct dj_test_suite* _suite
);

bool
d_tests_tcp_adopt(
    struct dj_test_suite* _suite
);

bool
d_tests_tcp_adopt_udp(
    struct dj_test_suite* _suite
);

bool
d_tests_tcp_would_block(
    struct dj_test_suite* _suite
);

bool
d_tests_tcp_nagle(
    struct dj_test_suite* _suite
);

bool
d_tests_tcp_native(
    struct dj_test_suite* _suite
);

// 2.2    Listeners
//------------------------------------------------------------------------------
bool
d_tests_tcp_listener_errors(
    struct dj_test_suite* _suite
);

bool
d_tests_tcp_unix(
    struct dj_test_suite* _suite
);

bool
d_tests_tcp_unix_paths(
    struct dj_test_suite* _suite
);

// 2.3    Two parties
//------------------------------------------------------------------------------
bool
d_tests_tcp_accept_wake(
    struct dj_test_suite* _suite
);

bool
d_tests_tcp_accept_race(
    struct dj_test_suite* _suite
);

bool
d_tests_tcp_bulk(
    struct dj_test_suite* _suite
);

bool
d_tests_tcp_frames(
    struct dj_test_suite* _suite
);

bool
d_tests_tcp_pump(
    struct dj_test_suite* _suite
);

// 2.4    Limits and counts
//------------------------------------------------------------------------------
bool
d_tests_tcp_read_timeout(
    struct dj_test_suite* _suite
);

bool
d_tests_tcp_limit_values(
    struct dj_test_suite* _suite
);

bool
d_tests_tcp_write_timeout(
    struct dj_test_suite* _suite
);

bool
d_tests_tcp_accept_wait(
    struct dj_test_suite* _suite
);

bool
d_tests_tcp_available(
    struct dj_test_suite* _suite
);

bool
d_tests_tcp_host_name(
    struct dj_test_suite* _suite
);

// 2.5    The section
//------------------------------------------------------------------------------
bool
d_tests_tcp(
    struct dj_test_suite* _suite
);

D_EXTERN_C_END


#endif  // DJINTERP_NET_TCP_TCP_TESTS_H
