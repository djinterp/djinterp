/*******************************************************************************
* djinterp [net]                                                  lmtp_tests.hpp
*
* Tests of the LMTP C++ facade, net/lmtp/lmtp.hpp: its options and names,
* its client and server together over loopback TCP and a unix-domain
* socket, its guards, and a scripted server that hangs up partway through
* the final replies; a real LMTP server is lmtp_live_tests.hpp's.
* It is empty without a 64-bit integer type, as lmtp.hpp is.
*
*
* requires:  C++98 <--> C++20
* path:      /tests/djinterp/modules/net/cpp/lmtp/lmtp_tests.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.24
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_NET_LMTP_LMTP_TESTS_HPP
#define DJINTERP_NET_LMTP_LMTP_TESTS_HPP 1

// djinterp
#include "../../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // dj_test_module_spec
#include "../../../../../../inc/djinterp/modules/net/cpp/lmtp/lmtp.hpp"  // the layer under test

#if (D_INTERNAL_NET_HAS_INT64 == 1)


NS_DJINTERP
NS_TESTING

// net/lmtp/lmtp.hpp tests - each returns true when every check held
bool
tests_lmtp_vocabulary();

bool
tests_lmtp_loopback();

bool
tests_lmtp_local();

bool
tests_lmtp_held();

bool
tests_lmtp_hang_up();
#if (D_MOVE_ENABLED == 1)
bool
tests_lmtp_moves();
#endif  // D_MOVE_ENABLED

/**
 * @brief The suite's module, as DTest's C face runs it: every test of the
 *        suite, in its blocks.
 *
 * @return the module; static, never NULL.
 */
const struct dj_test_module_spec*
tests_lmtp_spec();

NS_END  // testing
NS_END  // djinterp

#endif  // D_INTERNAL_NET_HAS_INT64


#endif  // DJINTERP_NET_LMTP_LMTP_TESTS_HPP
