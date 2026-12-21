/*******************************************************************************
* djinterp [net]                                           server_tests_main.cpp
*
* Runs net/server.hpp's tests.
*
*
* requires:  C++98 <--> C++20
* path:      /tests/djinterp/modules/net/cpp/server_tests_main.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.05
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./server_tests.hpp"  // the suite
// std
#include <csignal>  // std::signal, SIGPIPE
// posix
#include <unistd.h>  // alarm


/*
main
  Arms the watchdog, ignores SIGPIPE for the sockets, and runs the suite
through DTest, which reports each test and the tally.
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

    modules[0] = ::djinterp::testing::tests_server_spec();

    return d_test_run_modules(_argc,
                              _argv,
                              "djinterp [net] server.hpp tests",
                              modules,
                              1u);
}
