/*******************************************************************************
* djinterp [net]                                             lmtp_live_tests.hpp
*
* The test of the LMTP C++ facade, net/lmtp/lmtp.hpp, against a real LMTP
* server, a program of its own, cpp_net_lmtp_live_tests, so that it can
* carry the label needs-server: a run without servers leaves it out
* (ctest -LE needs-server), and CI's server job runs it. It is empty
* without a 64-bit integer type, as lmtp.hpp is.
*
*
* requires:  C++98 <--> C++20
* path:      /tests/djinterp/modules/net/cpp/lmtp/lmtp_live_tests.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.27
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_NET_LMTP_LIVE_TESTS_HPP
#define DJINTERP_NET_LMTP_LIVE_TESTS_HPP 1

// djinterp
#include "../../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // dj_test_module_spec
#include "../../../../../../inc/djinterp/modules/net/cpp/lmtp/lmtp.hpp"  // the layer under test

#if (D_INTERNAL_NET_HAS_INT64 == 1)


NS_DJINTERP
NS_TESTING

// net/lmtp/lmtp.hpp against a real server - each returns true when every
// check held
bool
tests_lmtp_live();

/**
 * @brief The suite's module, as DTest's C face runs it: every test of the
 *        suite, in its blocks.
 *
 * @return the module; static, never NULL.
 */
const struct dj_test_module_spec*
tests_lmtp_live_spec();

NS_END  // testing
NS_END  // djinterp

#endif  // D_INTERNAL_NET_HAS_INT64


#endif  // DJINTERP_NET_LMTP_LIVE_TESTS_HPP
