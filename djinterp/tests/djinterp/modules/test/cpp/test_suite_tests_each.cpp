/*******************************************************************************
* djinterp [test]                                      test_suite_tests_each.cpp
*
* test_suite.h from C++, section 11: test_each.h and cpp/test_each.hpp under
* the C++ face: any container or array as a test's cases, each case a test
* of its own (run_specs' made modules) or every case in one test, labelled.
*
*
* requires:  C++20
* path:      /tests/djinterp/modules/test/cpp/test_suite_tests_each.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/
#include "./test_suite_tests.hpp"  // corresponding header

// std
#include <list>    // std::list
#include <string>  // std::string
#include <vector>  // std::vector
// djinterp
#include "djinterp/modules/test/cpp/test_defaults.hpp"  // run_test


NS_DJINTERP
NS_TESTING

// the inner tests' sources
//------------------------------------------------------------------------------

static const std::vector<std::string> suite_inner_each_names = { "alpha",
                                                                 "",
                                                                 "gamma" };
static const std::list<int>           suite_inner_each_odds  = { 1, 3, 4 };
static const int                      suite_inner_each_squares[] = { 0,
                                                                     1,
                                                                     4 };

static const dj_test_each suite_inner_each_of_names =
    ::djinterp::test::test_each_of(suite_inner_each_names);

// the inner tests
//------------------------------------------------------------------------------

static bool
suite_inner_each_nonempty()
{
    D_TEST_EXPECT(!::djinterp::test::test_param<std::string>().empty());

    return true;
}

/*
tests_suite_each_cpp_of
  test_each_of's sources.
  Tests the following:
  - a vector and a list are counted when asked, each case its element in
    place, past the end none
  - an array is a table over it; a dj_test_each is itself
*/
bool
tests_suite_each_cpp_of()
{
    const dj_test_each odds    =
        ::djinterp::test::test_each_of(suite_inner_each_odds);
    const dj_test_each squares =
        ::djinterp::test::test_each_of(suite_inner_each_squares);
    const dj_test_each same    =
        ::djinterp::test::test_each_of(squares);

    D_TEST_EXPECT(d_test_each_count(&suite_inner_each_of_names) == 3u);
    D_TEST_EXPECT(d_test_each_at(&suite_inner_each_of_names,
                                 2u,
                                 nullptr,
                                 0u) == &suite_inner_each_names[2]);
    D_TEST_EXPECT(d_test_each_count(&odds) == 3u);
    D_TEST_EXPECT(*static_cast<const int*>(d_test_each_at(&odds,
                                                          2u,
                                                          nullptr,
                                                          0u)) == 4);
    D_TEST_EXPECT(d_test_each_at(&odds,
                                 3u,
                                 nullptr,
                                 0u) == nullptr);
    D_TEST_EXPECT( (squares.count == 3u)          &&
                   (squares.size == sizeof(int))  &&
                   (squares.at == nullptr) );
    D_TEST_EXPECT(same.source == squares.source);

    return true;
}

/*
tests_suite_each_cpp_run
  run_test on a test with a table.
  Tests the following:
  - with no case chosen, every case runs in one test, a failed check
    labelled "case NAME"
  - with one chosen, each_index, that case alone runs
*/
bool
tests_suite_each_cpp_run()
{
    ::djinterp::test::DTestSpec every;

    every.name = "names";
    every.fn   = &suite_inner_each_nonempty;
    every.each = &suite_inner_each_of_names;

    ::djinterp::test::DTestSpec one = every;

    one.each_index = 2u;

    const ::djinterp::test::DTestRun all  = ::djinterp::test::run_test(every);
    const ::djinterp::test::DTestRun last = ::djinterp::test::run_test(one);
    bool                             said = false;

    // the failed check, labelled with its case
    for (const std::string& line : all.said)
    {
        said = ( (said) ||
                 (line.find("- case 1") != std::string::npos) );
    }

    D_TEST_EXPECT(all.status == ::djinterp::test::DTestStatus::failed);
    D_TEST_EXPECT( (all.checks == 3) &&
                   (all.checks_failed == 1) );
    D_TEST_EXPECT(said);
    D_TEST_EXPECT(last.status == ::djinterp::test::DTestStatus::passed);
    D_TEST_EXPECT(last.checks == 1);

    return true;
}

/*
tests_suite_each_cpp_made
  A run's modules, each case a test of its own.
  Tests the following:
  - a test with a table becomes a test for each case, name[case], in its
    place, each choosing its case
  - a module with no table is run as it is, not copied
  - a run of one test a row copies nothing
*/
bool
tests_suite_each_cpp_made()
{
    using ::djinterp::test::DBlockSpec;
    using ::djinterp::test::DModuleSpec;
    using ::djinterp::test::DTestSpec;

    DTestSpec   tabled;
    DTestSpec   plain;
    DBlockSpec  block;
    DModuleSpec with;
    DModuleSpec without;

    tabled.name = "names";
    tabled.fn   = &suite_inner_each_nonempty;
    tabled.each = &suite_inner_each_of_names;
    plain.name  = "plain";
    plain.fn    = &suite_inner_each_nonempty;
    block.tests = { plain, tabled, plain };
    with.blocks = { block };
    without.blocks.push_back(DBlockSpec{});
    without.blocks.back().tests = { plain };

    const std::vector<const DModuleSpec*> modules = { &with, &without };
    ::djinterp::test::internal::DTestMade made{};
    ::djinterp::test::internal::DTestMade none{};

    ::djinterp::test::internal::test_make_modules(modules,
                                                  true,
                                                  made);
    ::djinterp::test::internal::test_make_modules(modules,
                                                  false,
                                                  none);
    D_TEST_REQUIRE(made.modules.size() == 2u);
    D_TEST_EXPECT(made.modules[1] == &without);
    D_TEST_REQUIRE(made.modules[0]->blocks[0].tests.size() == 5u);
    D_TEST_EXPECT(std::string(made.modules[0]->blocks[0].tests[1].name) ==
                  "names[0]");
    D_TEST_EXPECT(std::string(made.modules[0]->blocks[0].tests[3].name) ==
                  "names[2]");
    D_TEST_EXPECT(made.modules[0]->blocks[0].tests[3].each_index == 2u);
    D_TEST_EXPECT(std::string(made.modules[0]->blocks[0].tests[4].name) ==
                  "plain");
    D_TEST_EXPECT( (none.copies.empty()) &&
                   (none.modules[0] == &with) );

    return true;
}

NS_END  // testing
NS_END  // djinterp
