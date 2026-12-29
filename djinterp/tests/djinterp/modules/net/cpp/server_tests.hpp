/*******************************************************************************
* djinterp [net]                                                server_tests.hpp
*
* Tests of net/server.hpp: the HTTP/1.1 server, over loopback.
*
*
* requires:  C++98 <--> C++20
* path:      /tests/djinterp/modules/net/cpp/server_tests.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.05
*                                                            revised: 2026.12.28
*******************************************************************************/

#ifndef DJINTERP_NET_SERVER_TESTS_HPP
#define DJINTERP_NET_SERVER_TESTS_HPP 1

// djinterp
#include "../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // dj_test_module_spec
#include "../../../../../inc/djinterp/modules/net/c/net_common.h"  // D_INTERNAL_NET_HAS_INT64
#include "../../../../../inc/djinterp/modules/net/cpp/server.hpp"  // the layer under test


NS_DJINTERP
NS_TESTING

// net/server.hpp tests - each returns true when every check held
bool
tests_server_requests();

bool
tests_server_refusals();

bool
tests_server_chunk_caps();

bool
tests_server_concurrency();
#if (D_INTERNAL_NET_HAS_INT64 == 1)
bool
tests_server_https();
#endif  // D_INTERNAL_NET_HAS_INT64

/**
 * @brief The suite's module, as DTest's C face runs it: every test of the
 *        suite, in its blocks.
 *
 * @return the module; static, never NULL.
 */
const struct dj_test_module_spec*
tests_server_spec();

NS_END  // testing
NS_END  // djinterp


#endif  // DJINTERP_NET_SERVER_TESTS_HPP
