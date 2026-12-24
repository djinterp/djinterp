/*******************************************************************************
* djinterp [parse]                                             cpp_dom_tests.hpp
*
*   Unit-test suite header for parsers/cpp/cpp_dom.hpp and token/token.hpp. Two
* faces, selected by DTEST_SPEC_MODE:
*     - default: the declarations of every tests_* predicate, which the
*       cpp_dom_tests_<section>.cpp files define;
*     - DTEST_SPEC_MODE: the same, and cpp_dom_spec(), which the runner hands to
*       run_module.
*
*
* requires:  C++20
* path:      /tests/djinterp/modules/parse/cpp/parsers/cpp/cpp_dom_tests.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

#ifndef DJINTERP_TEST_CPP_DOM_TESTS_
#define DJINTERP_TEST_CPP_DOM_TESTS_ 1

// djinterp
#include "../../../../../../../inc/djinterp/modules/parse/cpp/parsers/cpp/cpp_dom.hpp"  // the header under test
#include "../../../../../../../inc/djinterp/modules/parse/cpp/token/token.hpp"  // the header under test
#ifdef DTEST_SPEC_MODE
#include "djinterp/modules/test/cpp/test_defaults.hpp"  // DModuleSpec, run_module
#endif  // DTEST_SPEC_MODE


NS_DJINTERP
NS_TESTING

// - section: dom (cpp_dom_tests_dom.cpp)
bool tests_cpp_dom_names();
bool tests_cpp_dom_annotations();
bool tests_cpp_dom_queries();
bool tests_cpp_dom_empty();

// - section: token (cpp_dom_tests_token.cpp)
bool tests_token_equality();

#ifdef DTEST_SPEC_MODE

// cpp_dom_spec
//   function: the suite as data, for run_module.
inline
::djinterp::test::DModuleSpec
cpp_dom_spec()
{
    namespace dt = ::djinterp::test;

    dt::DModuleSpec m;

    m.name       = "cpp_dom";
    m.descriptor = "A translation unit's declarations as a tree.";
    m.blocks     =
    {
        dt::DBlockSpec{
            "dom",
            "The tree, built by hand and read back.",
            std::vector<dt::DTestSpec>{
                { "names",
                  "names and types as they were given",
                  &tests_cpp_dom_names },
                { "annotations",
                  "what is set on a node afterwards",
                  &tests_cpp_dom_annotations },
                { "queries",
                  "the nodes of each kind",
                  &tests_cpp_dom_queries },
                { "empty",
                  "a model with nothing in it, and one cleared",
                  &tests_cpp_dom_empty } } },
        dt::DBlockSpec{
            "token",
            "The generic token.",
            std::vector<dt::DTestSpec>{
                { "equality",
                  "by kind and by value",
                  &tests_token_equality } } }
    };

    return m;
}

#endif  // DTEST_SPEC_MODE

NS_END  // testing
NS_END  // djinterp


#endif  // DJINTERP_TEST_CPP_DOM_TESTS_
