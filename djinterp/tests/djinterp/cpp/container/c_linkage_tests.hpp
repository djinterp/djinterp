/*******************************************************************************
* djinterp [container]                                       c_linkage_tests.hpp
*
* Shared header for the C linkage suite: the D_CK_CHECK macro and its routing
* function, the declaration of its test, and c_linkage_spec().
*
*   The section .cpp file that DEFINES the predicate:
*     c_linkage_tests_headers.cpp - container's C headers, included bare
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/container/c_linkage_tests.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.29
*******************************************************************************/

#ifndef DJINTERP_CONTAINER_C_LINKAGE_TESTS_
#define DJINTERP_CONTAINER_C_LINKAGE_TESTS_ 1

// std
#include <cstdio>  // std::printf
// djinterp
#include <djinterp/cpp/djinterp.hpp>  // framework root
#ifdef DTEST_SPEC_MODE
#include <djinterp/modules/test/cpp/test_defaults.hpp>  // DModuleSpec (spec)
#endif  // DTEST_SPEC_MODE


// the name ::djinterp::test exists in both faces for the dt alias below
NS_DJINTERP
NS_TEST

NS_END  // test
NS_END  // djinterp

NS_DJINTERP
NS_TESTING

// dt names DTest's entities (djinterp::test).
namespace dt = ::djinterp::test;

// c_linkage_check
//   function: routes one D_CK_CHECK evaluation.  Prints the failing
// expression and its location and hands the condition back.
inline
bool
c_linkage_check(
    bool        _condition,
    const char* _expression,
    const char* _file,
    int         _line
)
{
    if (!_condition)
    {
        std::printf("    [FAIL] %s:%d: %s\n",
                    _file,
                    _line,
                    _expression);
    }

    return _condition;
}

// D_CK_CHECK
//   macro: fail the current test - return false from the enclosing predicate -
// unless the condition holds, printing the expression that failed.  Variadic
// so a condition may contain top-level commas.  Unique letters (CK) so
// co-compiled suites never collide on the macro name.
#define D_CK_CHECK(...)                                                       \
    do                                                                        \
    {                                                                         \
        if (!::djinterp::testing::c_linkage_check(                            \
                 (__VA_ARGS__), #__VA_ARGS__, __FILE__, __LINE__))            \
        {                                                                     \
            return false;                                                     \
        }                                                                     \
    }                                                                         \
    while (0)

// ===========================================================================
// Declarations
// ===========================================================================

// headers: c_linkage_tests_headers.cpp
bool
tests_c_linkage_container_headers();

// ===========================================================================
// The spec  (spec mode only)
// ===========================================================================
#ifdef DTEST_SPEC_MODE

// c_linkage_spec
//   function: the authoritative description of this suite.
inline
dt::DModuleSpec
c_linkage_spec()
{
    return dt::DModuleSpec{
        "c_linkage",
        "container's C headers declare C linkage: a C++ unit that includes "
        "them without extern \"C\" links against their C sources.",
        {
            dt::DBlockSpec{
                "headers",
                "One function of each header, taken by address from C++.",
                {
                    { "tests_c_linkage_container_headers",
                      "A function of each of the fifteen headers resolves to "
                      "its C definition; the unit links only if each header "
                      "declares C linkage.",
                      &tests_c_linkage_container_headers },
                }
            },
        }
    };
}

#endif  // DTEST_SPEC_MODE

NS_END  // testing
NS_END  // djinterp


#endif  // DJINTERP_CONTAINER_C_LINKAGE_TESTS_
