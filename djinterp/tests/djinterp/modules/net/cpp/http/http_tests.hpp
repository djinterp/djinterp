/*******************************************************************************
* djinterp [net]                                                  http_tests.hpp
*
* Tests of net/http/http.hpp, HTTP's C++ layer.
*   Each test returns true when every check held; the suite reports each test
* and the tally.
*
*
* requires:  C++98 <--> C++20
* path:      /tests/djinterp/modules/net/cpp/http/http_tests.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.28
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_NET_HTTP_HTTP_TESTS_HPP
#define DJINTERP_NET_HTTP_HTTP_TESTS_HPP 1

// djinterp
#include "../../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // dj_test_module_spec
#include "../../../../../../inc/djinterp/modules/net/cpp/http/http.hpp"  // the layer under test


NS_DJINTERP
NS_TESTING

// net/http/http.hpp tests - each returns true when every check held
bool
tests_http_vocabulary();

bool
tests_http_methods();

bool
tests_http_versions();

bool
tests_http_status();

bool
tests_http_syntax();

bool
tests_http_names();

/**
 * @brief The suite's module, as DTest's C face runs it: every test of the
 *        suite, in its blocks.
 *
 * @return the module; static, never NULL.
 */
const struct dj_test_module_spec*
tests_http_spec();

NS_END  // testing
NS_END  // djinterp


#endif  // DJINTERP_NET_HTTP_HTTP_TESTS_HPP
