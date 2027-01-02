/*******************************************************************************
* djinterp [test]                                      test_suite_tests_fake.cpp
*
* test_suite.h from C++, section 15: test_fake.h's fakes from C++, made by
* the C macros, and the C++ face's runner, which resets every fake before
* each test as the C face's does.
*
*
* requires:  C++20
* path:      /tests/djinterp/modules/test/cpp/test_suite_tests_fake.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/
#include "./test_suite_tests.hpp"  // corresponding header

// std
#include <cstddef>  // std::size_t
// djinterp
#include "djinterp/modules/test/cpp/test_defaults.hpp"  // run_module_tests


// the fakes, at file scope, as the C macros make them
D_TEST_FAKE_VALUE(int, tests_suite_fake_read, int)
D_TEST_FAKE_VOID(tests_suite_fake_tick)

NS_DJINTERP
NS_TESTING

// the inner tests
//------------------------------------------------------------------------------

// suite_inner_fake_seen
//   variable: what the inner tests found.
static std::size_t suite_inner_fake_seen[2] = {0u, 0u};

static bool
suite_inner_fake_first()
{
    tests_suite_fake_tick();
    tests_suite_fake_tick();
    suite_inner_fake_seen[0] = tests_suite_fake_tick_fake.call_count;
    D_TEST_EXPECT(true);

    return true;
}

static bool
suite_inner_fake_second()
{
    suite_inner_fake_seen[1] = tests_suite_fake_tick_fake.call_count;
    D_TEST_EXPECT(true);

    return true;
}

/*
tests_suite_fake_cpp_calls
  The C macros' fakes from C++.
  Tests the following:
  - a value fake returns return_val and keeps its argument; a void fake
    counts its calls
  - the order of calls across the fakes
*/
bool
tests_suite_fake_cpp_calls()
{
    d_test_fakes_reset();
    tests_suite_fake_read_fake.return_val = 9;
    D_TEST_EXPECT(tests_suite_fake_read(4) == 9);
    tests_suite_fake_tick();
    D_TEST_EXPECT(tests_suite_fake_read_fake.arg0_val == 4);
    D_TEST_EXPECT(tests_suite_fake_tick_fake.call_count == 1u);
    D_TEST_EXPECT(D_TEST_FAKE_CALLED_AT(0, tests_suite_fake_read));
    D_TEST_EXPECT(D_TEST_FAKE_CALLED_AT(1, tests_suite_fake_tick));

    return true;
}

/*
tests_suite_fake_cpp_runner
  The C++ face's runner and the fakes.
  Tests the following:
  - each test finds every fake as new
*/
bool
tests_suite_fake_cpp_runner()
{
    ::djinterp::test::DTestSpec       first;
    ::djinterp::test::DTestSpec       second;
    ::djinterp::test::DBlockSpec      block;
    ::djinterp::test::DModuleSpec     module;
    ::djinterp::test::DTestRunControl control;

    first.name    = "first";
    first.fn      = &suite_inner_fake_first;
    second.name   = "second";
    second.fn     = &suite_inner_fake_second;
    block.name    = "b";
    block.tests   = { first, second };
    module.name   = "m";
    module.blocks = { block };

    const ::djinterp::test::DModuleRun run =
        ::djinterp::test::run_module_tests(
            module,
            ::djinterp::test::default_test_options(),
            control);

    D_TEST_REQUIRE(run.blocks.size() == 1u);
    D_TEST_EXPECT(suite_inner_fake_seen[0] == 2u);
    D_TEST_EXPECT(suite_inner_fake_seen[1] == 0u);

    return true;
}

NS_END  // testing
NS_END  // djinterp
