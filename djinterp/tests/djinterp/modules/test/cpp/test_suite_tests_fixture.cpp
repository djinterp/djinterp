/*******************************************************************************
* djinterp [test]                                   test_suite_tests_fixture.cpp
*
* test_suite.h from C++, section 16: test_fixture.h's fixtures under the C++
* face's runner, as the C face's suite has them: set up when first asked for
* in their scopes, torn down as the scopes end, and a test unresolved when
* its fixture could not be up.
*
*
* requires:  C++20
* path:      /tests/djinterp/modules/test/cpp/test_suite_tests_fixture.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.24
*******************************************************************************/
#include "./test_suite_tests.hpp"  // corresponding header

// djinterp
#include "djinterp/modules/test/cpp/test_defaults.hpp"  // run_module_tests


// suite_inner_fixture_counts
//   variable: the fixtures' setups and teardowns: a test's, then a block's.
static unsigned suite_inner_fixture_counts[4] = {0u, 0u, 0u, 0u};

static bool
suite_inner_fixture_each_up(
    void** _value,
    void*  _context
)
{
    ++suite_inner_fixture_counts[0];
    *_value = _context;

    return true;
}

static void
suite_inner_fixture_each_down(
    void* _value,
    void* _context
)
{
    (void)_value;
    (void)_context;
    ++suite_inner_fixture_counts[1];
}

static bool
suite_inner_fixture_shared_up(
    void** _value,
    void*  _context
)
{
    (void)_value;
    (void)_context;
    ++suite_inner_fixture_counts[2];

    return true;
}

static void
suite_inner_fixture_shared_down(
    void* _value,
    void* _context
)
{
    (void)_value;
    (void)_context;
    ++suite_inner_fixture_counts[3];
}

D_TEST_FIXTURE(tests_suite_fixture_each, D_TEST_FIXTURE_TEST,
               suite_inner_fixture_each_up, suite_inner_fixture_each_down,
               const_cast<char*>("each"))
D_TEST_FIXTURE(tests_suite_fixture_shared, D_TEST_FIXTURE_BLOCK,
               suite_inner_fixture_shared_up,
               suite_inner_fixture_shared_down, nullptr)

NS_DJINTERP
NS_TESTING

static bool
suite_inner_fixture_uses()
{
    D_TEST_USE(tests_suite_fixture_each);
    D_TEST_USE(tests_suite_fixture_shared);
    D_TEST_EXPECT(D_TEST_FIXTURE_VALUE(tests_suite_fixture_each) != nullptr);

    return true;
}

static bool
suite_inner_fixture_missing()
{
    D_TEST_USE(tests_suite_fixture_nothing);
    D_TEST_EXPECT(false);

    return true;
}

/*
tests_suite_fixture_cpp_scopes
  Fixtures under the C++ face's runner.
  Tests the following:
  - a test's fixture is set up for each test that asks and torn down as it
    ends; a block's, once, and torn down as the block ends
  - a test whose fixture could not be up is skipped as unresolved
    (DTestStatus::unresolved), its reason the fixture's, its later checks
    never run
*/
bool
tests_suite_fixture_cpp_scopes()
{
    ::djinterp::test::DTestSpec       one;
    ::djinterp::test::DTestSpec       two;
    ::djinterp::test::DTestSpec       missing;
    ::djinterp::test::DBlockSpec      block;
    ::djinterp::test::DModuleSpec     module;
    ::djinterp::test::DTestRunControl control;

    for (unsigned& count : suite_inner_fixture_counts)
    {
        count = 0u;
    }

    one.name      = "one";
    one.fn        = &suite_inner_fixture_uses;
    two.name      = "two";
    two.fn        = &suite_inner_fixture_uses;
    missing.name  = "missing";
    missing.fn    = &suite_inner_fixture_missing;
    block.name    = "b";
    block.tests   = { one, two, missing };
    module.name   = "m";
    module.blocks = { block };

    const ::djinterp::test::DModuleRun run =
        ::djinterp::test::run_module_tests(
            module,
            ::djinterp::test::default_test_options(),
            control);

    D_TEST_REQUIRE(run.blocks.size() == 1u);
    D_TEST_REQUIRE(run.blocks[0].size() == 3u);
    D_TEST_EXPECT(run.blocks[0][0].status ==
                  ::djinterp::test::DTestStatus::passed);
    D_TEST_EXPECT( (suite_inner_fixture_counts[0] == 2u) &&
                   (suite_inner_fixture_counts[1] == 2u) );
    D_TEST_EXPECT( (suite_inner_fixture_counts[2] == 1u) &&
                   (suite_inner_fixture_counts[3] == 1u) );
    D_TEST_EXPECT(run.blocks[0][2].status ==
                  ::djinterp::test::DTestStatus::unresolved);
    D_TEST_EXPECT(run.blocks[0][2].outcome == D_TEST_OUTCOME_UNRESOLVED);
    D_TEST_EXPECT(run.blocks[0][2].skip_reason ==
                  "unresolved: no fixture named tests_suite_fixture_nothing");
    D_TEST_EXPECT(run.blocks[0][2].checks_failed == 0u);

    return true;
}

NS_END  // testing
NS_END  // djinterp
