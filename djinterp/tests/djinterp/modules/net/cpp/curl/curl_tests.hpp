/*******************************************************************************
* djinterp [net]                                                  curl_tests.hpp
*
* Tests of the libcurl binding's C++ face, net/curl/curl.hpp, over a loopback
* HTTP server.
*
*
* requires:  C++98 <--> C++20
* path:      /tests/djinterp/modules/net/cpp/curl/curl_tests.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.04
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_NET_CURL_CURL_TESTS_HPP
#define DJINTERP_NET_CURL_CURL_TESTS_HPP 1

// djinterp
#include "../../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // dj_test_module_spec
#include "../../../../../../inc/djinterp/modules/net/cpp/curl/curl.hpp"  // the layer under test


NS_DJINTERP
NS_TESTING

// net/curl/curl.hpp tests - each returns true when every check held
bool
tests_curl_library();

bool
tests_curl_perform();

bool
tests_curl_stream();

bool
tests_curl_throwing_sink();

bool
tests_curl_errors();

bool
tests_curl_errors_to_net();

bool
tests_curl_versions();

/**
 * @brief The suite's module, as DTest's C face runs it: every test of the
 *        suite, in its blocks.
 *
 * @return the module; static, never NULL.
 */
const struct dj_test_module_spec*
tests_curl_spec();

NS_END  // testing
NS_END  // djinterp


#endif  // DJINTERP_NET_CURL_CURL_TESTS_HPP
