/*******************************************************************************
* djinterp [net]                                           claude_tests_main.cpp
*
* Runs the Claude clients' tests; without libcurl there are none to run.
*
*
* requires:  C++98 <--> C++20
* path:      /tests/djinterp/modules/net/cpp/api/claude_tests_main.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.04
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./claude_tests.hpp"  // the suite
// std
#include <csignal>  // std::signal, SIGPIPE
// posix
#include <unistd.h>  // alarm


/*
tests_claude_without_libcurl
  Without libcurl: nothing to test.
  Tests the following:
  - one test, skipped, saying why
*/
static
bool
tests_claude_without_libcurl()
{
    D_TEST_SKIP("no libcurl: nothing to test");
}

/**
 * @brief The module of the one test a build without libcurl runs, which says
 *        there is nothing to test.
 *
 * @return the module; static, never NULL.
 */
static
const struct dj_test_module_spec*
tests_claude_without_libcurl_spec()
{
    static const struct dj_test_case_spec   ROWS[]   =
    {
        D_TEST_CASE(tests_claude_without_libcurl,
                    "libcurl")
    };
    static const struct dj_test_block_spec  BLOCKS[] =
    {
        { "claude", "net/api/claude.hpp", ROWS, 1u }
    };
    static const struct dj_test_module_spec MODULE   =
    {
        "cpp_net_claude", "net/api/claude.hpp, without libcurl", BLOCKS, 1u
    };

    return &MODULE;
}

/*
main
  Arms the watchdog, ignores SIGPIPE for the sockets, and runs the suite
through DTest, which reports each test and the tally; a build without
libcurl makes no calls, and the run says so as a skipped test.
*/
int
main(
    int   _argc,
    char* _argv[]
)
{
    const struct dj_test_module_spec* modules[1] = { NULL };

    (void)::alarm(60u);
    (void)std::signal(SIGPIPE,
                      SIG_IGN);

    modules[0] = (::djinterp::net::curl::available())
               ? ::djinterp::testing::tests_claude_spec()
               : tests_claude_without_libcurl_spec();

    return d_test_run_modules(_argc,
                              _argv,
                              "djinterp [net] claude client tests",
                              modules,
                              1u);
}
