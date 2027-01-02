/*******************************************************************************
* djinterp [test]                                       test_suite_tests_kit.cpp
*
* test_suite.h from C++, section 9: test_kit.h's checks under the C++ face's
* runner, through its check sink: an eventually check another thread
* satisfies, a test's plan kept and broken, a value's change, and
* test_static.h's static checks, which the build refuses when false.
*
*
* requires:  C++20
* path:      /tests/djinterp/modules/test/cpp/test_suite_tests_kit.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/
#include "./test_suite_tests.hpp"  // corresponding header

// std
#include <atomic>   // std::atomic
#include <chrono>   // std::chrono::milliseconds
#include <string>   // std::string
#include <thread>   // std::thread, std::this_thread::sleep_for
#include <type_traits>  // std::is_same
#include <vector>   // std::vector
// djinterp
#include "djinterp/modules/test/cpp/test_defaults.hpp"  // run_test


NS_DJINTERP
NS_TESTING

// the inner tests
//------------------------------------------------------------------------------

/*
suite_inner_kit_thread
  An inner test whose eventually check another thread satisfies, and whose
plan counts both of its checks.
*/
static bool
suite_inner_kit_thread()
{
    std::atomic<bool> done(false);
    std::thread       worker([&done]()
                             {
                                 std::this_thread::sleep_for(
                                     std::chrono::milliseconds(30));
                                 done.store(true);
                             });

    D_TEST_PLAN(2);
    D_TEST_EXPECT_EVENTUALLY(done.load(), 5000);
    worker.join();
    D_TEST_EXPECT(done.load());

    return true;
}

/*
suite_inner_kit_broken
  An inner test that plans three checks and makes two, one of them a change
that does not hold.
*/
static bool
suite_inner_kit_broken()
{
    std::vector<int> items;

    D_TEST_PLAN(3);
    D_TEST_EXPECT_CHANGES_BY(items.size(), 1, items.push_back(7));
    D_TEST_EXPECT_UNCHANGED(items.size(), items.push_back(8));

    return true;
}

/*
tests_suite_kit_cpp_run
  The kit under run_test.
  Tests the following:
  - an eventually check another thread satisfies holds, and the plan it
    kept adds no check
  - a broken plan fails the test with a check that says how many it made;
    an UNCHANGED that moved shows the change and both readings
*/
bool
tests_suite_kit_cpp_run()
{
    ::djinterp::test::DTestSpec held;
    ::djinterp::test::DTestSpec lost;

    held.name = "held";
    held.fn   = &suite_inner_kit_thread;
    lost.name = "lost";
    lost.fn   = &suite_inner_kit_broken;

    const ::djinterp::test::DTestRun kept = ::djinterp::test::run_test(held);
    const ::djinterp::test::DTestRun bad  = ::djinterp::test::run_test(lost);
    bool                             plan = false;
    bool                             move = false;

    // what the broken test said
    for (const std::string& line : bad.said)
    {
        if (line.find("the test planned 3 checks - it made 2") !=
            std::string::npos)
        {
            plan = true;
        }

        if (line == "     change: 1, from 1 to 2")
        {
            move = true;
        }
    }

    D_TEST_EXPECT(kept.status == ::djinterp::test::DTestStatus::passed);
    D_TEST_EXPECT(kept.checks == 2);
    D_TEST_EXPECT(bad.status == ::djinterp::test::DTestStatus::failed);
    D_TEST_EXPECT( (bad.checks == 3) &&
                   (bad.checks_failed == 2) );
    D_TEST_EXPECT(plan);
    D_TEST_EXPECT(move);

    return true;
}

/*
suite_inner_static
  An inner test of static checks, the build refusing a false one: template
arguments' commas need no parentheses.
*/
static bool
suite_inner_static()
{
    D_TEST_STATIC_REQUIRE(std::is_same<int, int>::value);
    D_TEST_STATIC_EXPECT(sizeof(char) == 1);

    return true;
}

/*
tests_suite_kit_static
  Static checks under run_test.
  Tests the following:
  - each true one counts one passing check, through the check sink
*/
bool
tests_suite_kit_static()
{
    ::djinterp::test::DTestSpec spec;

    spec.name = "static";
    spec.fn   = &suite_inner_static;

    const ::djinterp::test::DTestRun run = ::djinterp::test::run_test(spec);

    D_TEST_EXPECT(run.status == ::djinterp::test::DTestStatus::passed);
    D_TEST_EXPECT( (run.checks == 2) &&
                   (run.checks_failed == 0) );

    return true;
}

NS_END  // testing
NS_END  // djinterp
