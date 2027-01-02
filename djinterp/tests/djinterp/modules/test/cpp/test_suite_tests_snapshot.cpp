/*******************************************************************************
* djinterp [test]                                  test_suite_tests_snapshot.cpp
*
* test_suite.h from C++, section 12: test_snapshot.h under the C++ face's
* runner, through its check sink, which names a snapshot after the test it
* runs.
*
*
* requires:  C++20
* path:      /tests/djinterp/modules/test/cpp/test_suite_tests_snapshot.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/
#include "./test_suite_tests.hpp"  // corresponding header

// std
#include <cstdio>  // std::FILE, std::fopen
#include <string>  // std::string
// djinterp
#include "djinterp/modules/test/cpp/test_defaults.hpp"  // run_test


NS_DJINTERP
NS_TESTING

// the inner test
//------------------------------------------------------------------------------

// suite_inner_snapshot_text
//   variable: the text the inner test checks.
static const char* suite_inner_snapshot_text = "cpp text 42\n";

static bool
suite_inner_snapshot()
{
    D_TEST_EXPECT_SNAPSHOT(suite_inner_snapshot_text);
    D_TEST_EXPECT_SNAPSHOT_NAMED("fixed\n", "fixed");

    return true;
}

/**
 * @brief Whether a file is there.
 */
static bool
suite_inner_snapshot_exists(
    const std::string& _path
)
{
#if defined(_MSC_VER)
    std::FILE* file = nullptr;

    if (fopen_s(&file,
                _path.c_str(),
                "rb") != 0)
    {
        return false;
    }
#else
    std::FILE* const file = std::fopen(_path.c_str(),
                                       "rb");

    if (file == nullptr)
    {
        return false;
    }
#endif  // _MSC_VER

    std::fclose(file);

    return true;
}

/*
tests_suite_snapshot_cpp_run
  Snapshots under run_test.
  Tests the following:
  - the sink names a snapshot after the test run, its named ones apart
  - new writes them and passes; check then passes them, redacted
  - pending fails one that differs, and writes NAME.new beside it
*/
bool
tests_suite_snapshot_cpp_run()
{
    const char* const dir = d_test_temp_dir();

    D_TEST_REQUIRE(dir != nullptr);

    const std::string template_path = std::string(dir) + "/{test}.{name}.snap";
    const int         mode          = d_test_suite_snapshot_default();
    const char* const path          = d_test_suite_snapshot_path_default();
    const char* const rules         = d_test_suite_snapshot_redact_default();

    ::djinterp::test::DTestSpec spec;

    spec.name = "shot";
    spec.fn   = &suite_inner_snapshot;

    d_test_suite_set_snapshot_default(D_TEST_SNAPSHOT_NEW,
                                      template_path.c_str(),
                                      "#=N");

    const ::djinterp::test::DTestRun written =
        ::djinterp::test::run_test(spec);

    d_test_suite_set_snapshot_default(D_TEST_SNAPSHOT_CHECK,
                                      template_path.c_str(),
                                      "#=N");
    suite_inner_snapshot_text = "cpp text 43\n";

    const ::djinterp::test::DTestRun again =
        ::djinterp::test::run_test(spec);

    d_test_suite_set_snapshot_default(D_TEST_SNAPSHOT_PENDING,
                                      template_path.c_str(),
                                      "#=N");
    suite_inner_snapshot_text = "cpp words\n";

    const ::djinterp::test::DTestRun pending =
        ::djinterp::test::run_test(spec);

    d_test_suite_set_snapshot_default(mode,
                                      path,
                                      rules);
    suite_inner_snapshot_text = "cpp text 42\n";

    D_TEST_EXPECT(written.status == ::djinterp::test::DTestStatus::passed);
    D_TEST_EXPECT(suite_inner_snapshot_exists(std::string(dir) +
                                              "/shot.shot.snap"));
    D_TEST_EXPECT(suite_inner_snapshot_exists(std::string(dir) +
                                              "/shot.fixed.snap"));
    D_TEST_EXPECT(again.status == ::djinterp::test::DTestStatus::passed);
    D_TEST_EXPECT( (pending.status ==
                    ::djinterp::test::DTestStatus::failed) &&
                   (pending.checks_failed == 1) );
    D_TEST_EXPECT(suite_inner_snapshot_exists(std::string(dir) +
                                              "/shot.shot.snap.new"));

    return true;
}

NS_END  // testing
NS_END  // djinterp
