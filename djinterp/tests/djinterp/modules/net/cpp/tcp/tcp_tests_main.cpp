/*******************************************************************************
* djinterp [net]                                              tcp_tests_main.cpp
*
* Entry point for the TCP transport's C++ tests.
*   A watchdog alarm ends a run that hangs - an accept that never woke -
* rather than letting it wait forever.
*
*
* requires:  C++98 <--> C++20
* path:      /tests/djinterp/modules/net/cpp/tcp/tcp_tests_main.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.28
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./tcp_tests.hpp"  // the suite
// posix
#include <unistd.h>  // alarm


/*
main
  Arms the watchdog and runs the suite through DTest, which reports each
test and the tally.
*/
int
main(
    int   _argc,
    char* _argv[]
)
{
    const struct dj_test_module_spec* modules[1] = { NULL };

    (void)::alarm(60u);

    modules[0] = ::djinterp::testing::tests_tcp_spec();

    return d_test_run_modules(_argc,
                              _argv,
                              "djinterp [net] tcp C++ layer tests",
                              modules,
                              1u);
}
