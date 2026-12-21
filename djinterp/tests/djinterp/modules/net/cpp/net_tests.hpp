/*******************************************************************************
* djinterp [net]                                                   net_tests.hpp
*
* djinterp net foundation C++ tests.
*   Declarations for the tests of net/net.hpp: the vocabulary's agreement
* with net.h, value by value; endpoint text through the shared C parser and
* formatter; the bridges between C and C++ connections, in both directions;
* frames crossing between the two languages' writers and readers; and the
* generic algorithms over every kind of stream and buffer.
*
*
* requires:  C++98 <--> C++20
* path:      /tests/djinterp/modules/net/cpp/net_tests.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.27
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_NET_NET_TESTS_HPP
#define DJINTERP_NET_NET_TESTS_HPP 1

// djinterp
#include "../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // dj_test_module_spec
#include "../../../../../inc/djinterp/modules/net/cpp/net_common.hpp"  // the layer under test


// D_TESTS_NET_CHECK
//   macro: records one check in the test DTest is running, with what a
// failure means, at the place it was made; its value is the check's.
#define D_TESTS_NET_CHECK(_condition, _message)                                \
    d_test_suite_require(((_condition) ? true : false),                        \
                         (_message),                                           \
                         __FILE__,                                             \
                         __LINE__)

NS_DJINTERP
NS_TESTING

// net/net.hpp tests - each returns true when every check held
bool
tests_net_vocabulary();

bool
tests_net_endpoints();

bool
tests_net_bridge_from_c();

bool
tests_net_bridge_to_c();

bool
tests_net_wire();

bool
tests_net_streams();

// net/net_url.hpp tests
bool
tests_net_url_vocabulary();

bool
tests_net_url_parse();

bool
tests_net_url_ownership();

bool
tests_net_url_resolution();

bool
tests_net_url_encoding();

bool
tests_net_url_endpoints();

// the suite, over every file's tests, as DTest runs it
/**
 * @brief The suite's module, as DTest's C face runs it: every test of the
 *        suite, in its blocks.
 *
 * @return the module; static, never NULL.
 */
const struct dj_test_module_spec*
tests_net_spec();

NS_END  // testing
NS_END  // djinterp


#endif  // DJINTERP_NET_NET_TESTS_HPP
