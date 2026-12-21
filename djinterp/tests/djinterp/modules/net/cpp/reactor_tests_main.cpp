/*******************************************************************************
* djinterp [net]                                          reactor_tests_main.cpp
*
* Runs net/reactor.hpp's tests; without epoll there are none.
*
*
* requires:  C++98 <--> C++20
* path:      /tests/djinterp/modules/net/cpp/reactor_tests_main.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.04
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./reactor_tests.hpp"  // the suite
// std
#include <csignal>  // std::signal, SIGPIPE
// posix
#include <unistd.h>  // alarm

#if !(D_ENV_NET_HAS_EPOLL)


/*
tests_reactor_without_epoll
  Without epoll: nothing to test.
  Tests the following:
  - one test, skipped, saying why
*/
static
bool
tests_reactor_without_epoll()
{
    D_TEST_SKIP("no epoll: nothing to test");
}

/**
 * @brief The module of the one test a build without epoll runs, which says
 *        there is nothing to test.
 *
 * @return the module; static, never NULL.
 */
static
const struct dj_test_module_spec*
tests_reactor_without_epoll_spec()
{
    static const struct dj_test_case_spec   ROWS[]   =
    {
        D_TEST_CASE(tests_reactor_without_epoll,
                    "epoll")
    };
    static const struct dj_test_block_spec  BLOCKS[] =
    {
        { "reactor", "net/reactor.hpp", ROWS, 1u }
    };
    static const struct dj_test_module_spec MODULE   =
    {
        "cpp_net_reactor", "net/reactor.hpp, without epoll", BLOCKS, 1u
    };

    return &MODULE;
}

#endif  // D_ENV_NET_HAS_EPOLL

/*
main
  Arms the watchdog, ignores SIGPIPE for the sockets, and runs the suite
through DTest, which reports each test and the tally; without epoll there is
nothing to test, and the run says so as a skipped test.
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

#if D_ENV_NET_HAS_EPOLL
    modules[0] = ::djinterp::testing::tests_reactor_spec();
#else
    modules[0] = tests_reactor_without_epoll_spec();
#endif  // D_ENV_NET_HAS_EPOLL

    return d_test_run_modules(_argc,
                              _argv,
                              "djinterp [net] reactor tests",
                              modules,
                              1u);
}
