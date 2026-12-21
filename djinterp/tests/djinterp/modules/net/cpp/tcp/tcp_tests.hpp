/*******************************************************************************
* djinterp [net]                                                   tcp_tests.hpp
*
* Tests of the TCP transport's C++ layer.
*   socket_connection, tcp_connector, and tcp_acceptor over real loopback
* sockets, net.hpp's stream templates over them, and at compile time the
* shapes the consumers rely on: connect and accept return open_result, the
* native handle is an int under BSD sockets, and the moves are noexcept.
*
*
* requires:  C++98 <--> C++20
* path:      /tests/djinterp/modules/net/cpp/tcp/tcp_tests.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.28
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_NET_TCP_TCP_TESTS_HPP
#define DJINTERP_NET_TCP_TCP_TESTS_HPP 1

// djinterp
#include "../../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // dj_test_module_spec
#include "../../../../../../inc/djinterp/modules/net/cpp/tcp/tcp.hpp"  // the layer under test


NS_DJINTERP
NS_TESTING

// net/tcp/tcp.hpp tests - each returns true when every check held
bool
tests_tcp_options();

bool
tests_tcp_loopback();

bool
tests_tcp_streams();
#if (D_MOVE_ENABLED == 1)
bool
tests_tcp_moves();
#endif  // D_MOVE_ENABLED
bool
tests_tcp_results();

bool
tests_tcp_adopt();

bool
tests_tcp_accept_wake();

bool
tests_tcp_unix();

bool
tests_tcp_errors();

bool
tests_tcp_timeouts();

/**
 * @brief The suite's module, as DTest's C face runs it: every test of the
 *        suite, in its blocks.
 *
 * @return the module; static, never NULL.
 */
const struct dj_test_module_spec*
tests_tcp_spec();

NS_END  // testing
NS_END  // djinterp


#endif  // DJINTERP_NET_TCP_TCP_TESTS_HPP
