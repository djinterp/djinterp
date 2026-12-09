/*******************************************************************************
* djinterp [cpp][net]                                           client_tests.hpp
*
* Tests of net/client.hpp: the connector contract, connect_with_retry, and the
* client facade.
*
*
* path:      /tests/djinterp/modules/net/cpp/client_tests.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.04
*                                                            revised: 2026.12.04
*******************************************************************************/

#ifndef DJINTERP_NET_CLIENT_TESTS_HPP
#define DJINTERP_NET_CLIENT_TESTS_HPP 1

// djinterp
#include "../../../../../inc/djinterp/cpp/djinterp.hpp"     // framework root
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // dj_test_module_spec
#include "../../../../../inc/djinterp/modules/net/cpp/client.hpp"   // the layer under test


NS_DJINTERP
NS_TESTING

// net/client.hpp tests - each returns true when every check held
bool
tests_client_retryable();

bool
tests_client_retry();

bool
tests_client_facade();

const struct dj_test_module_spec*
tests_client_spec();

NS_END  // testing
NS_END  // djinterp


#endif  // DJINTERP_NET_CLIENT_TESTS_HPP
