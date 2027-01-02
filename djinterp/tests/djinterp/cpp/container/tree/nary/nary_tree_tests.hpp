/*******************************************************************************
* djinterp [container]                                       nary_tree_tests.hpp
*
*   Unit-test suite header for nary_tree.hpp. Two faces, selected by
* DTEST_SPEC_MODE:
*     - default: the declarations of every tests_* predicate, which the
*       nary_tree_tests_<section>.cpp files define;
*     - DTEST_SPEC_MODE: the same, and nary_tree_spec(), which the runner hands
*       to run_module.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/container/tree/nary/nary_tree_tests.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.30
*******************************************************************************/

#ifndef DJINTERP_TEST_NARY_TREE_TESTS_
#define DJINTERP_TEST_NARY_TREE_TESTS_ 1

// std
#include <vector>  // std::vector
// djinterp
#include "../../../../../../inc/djinterp/cpp/container/tree/nary/nary_tree.hpp"  // the header under test
#ifdef DTEST_SPEC_MODE
#include "../../../../../../inc/djinterp/modules/test/cpp/test_defaults.hpp"  // DModuleSpec, run_module
#endif  // DTEST_SPEC_MODE


NS_DJINTERP
NS_TESTING

// - section: model (nary_tree_tests_model.cpp)
bool
tests_nary_tree_model();

bool
tests_nary_tree_empty();

// - section: shape (nary_tree_tests_shape.cpp)
bool
tests_nary_tree_addresses();

bool
tests_nary_tree_relations();

bool
tests_nary_tree_separation();

// - section: ownership (nary_tree_tests_ownership.cpp)
bool
tests_nary_tree_moves();

bool
tests_nary_tree_detach();

bool
tests_nary_tree_shared();

bool
tests_nary_tree_throwing_value();

bool
tests_nary_tree_deep();

#ifdef DTEST_SPEC_MODE

// nary_tree_spec
//   function: the suite as data, for run_module.
inline
::djinterp::test::DModuleSpec
nary_tree_spec()
{
    namespace dt = ::djinterp::test;

    dt::DModuleSpec m;

    m.name       = "nary_tree";
    m.descriptor = "An owning tree of any number of children a node.";
    m.blocks     =
    {
        dt::DBlockSpec{
            "model",
            "The tree against a plain one, after each of many random calls.",
            std::vector<dt::DTestSpec>{
                { "model",
                  "inserts, removals, moves, selections and maps",
                  &tests_nary_tree_model },
                { "empty",
                  "every read of a tree with nothing in it",
                  &tests_nary_tree_empty } } },
        dt::DBlockSpec{
            "shape",
            "What a node's place in the tree is.",
            std::vector<dt::DTestSpec>{
                { "addresses",
                  "paths, addresses and what they resolve to",
                  &tests_nary_tree_addresses },
                { "relations",
                  "level, height, ancestors and the lowest common one",
                  &tests_nary_tree_relations },
                { "separation",
                  "when a map keeps every address",
                  &tests_nary_tree_separation } } },
        dt::DBlockSpec{
            "ownership",
            "Who ends the nodes, and when.",
            std::vector<dt::DTestSpec>{
                { "moves",
                  "a tree moved from is empty",
                  &tests_nary_tree_moves },
                { "detach",
                  "what a detached node takes with it",
                  &tests_nary_tree_detach },
                { "shared",
                  "a shared root ends its subtree with its last owner",
                  &tests_nary_tree_shared },
                { "throwing value",
                  "a value that throws leaves the tree as it was",
                  &tests_nary_tree_throwing_value },
                { "deep",
                  "a tree as deep as it is large",
                  &tests_nary_tree_deep } } }
    };

    return m;
}

#endif  // DTEST_SPEC_MODE

NS_END  // testing
NS_END  // djinterp


#endif  // DJINTERP_TEST_NARY_TREE_TESTS_
