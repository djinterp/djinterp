/*******************************************************************************
* djinterp [net]                                               reactor_tests.hpp
*
* Tests of net/reactor.hpp: the reactor, and an event_server echoing over
* loopback.
*
*
* requires:  C++98 <--> C++20
* path:      /tests/djinterp/modules/net/cpp/reactor_tests.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.04
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_NET_REACTOR_TESTS_HPP
#define DJINTERP_NET_REACTOR_TESTS_HPP 1

// djinterp
#include "../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // dj_test_module_spec
#include "../../../../../inc/djinterp/modules/net/cpp/reactor.hpp"  // the layer under test

#if D_ENV_NET_HAS_EPOLL


NS_DJINTERP
NS_TESTING

// net/reactor.hpp tests - each returns true when every check held
bool
tests_reactor_mask();

bool
tests_reactor_dispatch();

bool
tests_reactor_echo();

/**
 * @brief The suite's module, as DTest's C face runs it: every test of the
 *        suite, in its blocks.
 *
 * @return the module; static, never NULL.
 */
const struct dj_test_module_spec*
tests_reactor_spec();

NS_END  // testing
NS_END  // djinterp

#endif  // D_ENV_NET_HAS_EPOLL


#endif  // DJINTERP_NET_REACTOR_TESTS_HPP
