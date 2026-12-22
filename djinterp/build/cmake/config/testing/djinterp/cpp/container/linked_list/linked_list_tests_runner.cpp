/*******************************************************************************
* djinterp [container]                              linked_list_tests_runner.cpp
*
* Runner for the linked_list suite (linked_list_tests.hpp): defines
* DTEST_SPEC_MODE, takes the suite's spec and hands it to DTest.
*
*
* requires:  C++20
* path:      /build/cmake/config/testing/djinterp/cpp/container/linked_list/linked_list_tests_runner.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/
// suite exposes its spec provider, not fixtures
#define DTEST_SPEC_MODE

// std
#include <string>  // std::string
// djinterp
#include "linked_list_tests.hpp"  // relative to the tests dir via INCLUDES


int main()
{
    namespace dt = ::djinterp::test;
    namespace tt = ::djinterp::testing;

    dt::DTestOptionSet opts = dt::default_test_options();
    opts.set<dt::DTestOption::document>(dt::test_doc_type::pdf);
    opts.set<dt::DTestOption::output_file>(
        std::string("linked_list_tests.pdf"));

    return dt::run_module(
        tt::linked_list_spec(),
        "container/list/linked_list unit tests",
        "DLinkedList's 47 public members, over the linear, circular and "
        "sentinel shapes, singly-, doubly- and XOR-linked, dynamic, fixed "
        "and intrusive.",
        opts);
}
