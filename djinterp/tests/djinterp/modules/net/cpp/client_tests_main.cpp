/*******************************************************************************
* djinterp [net]                                           client_tests_main.cpp
*
* Runs net/client.hpp's tests.
*
*
* requires:  C++98 <--> C++20
* path:      /tests/djinterp/modules/net/cpp/client_tests_main.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.04
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./client_tests.hpp"  // the suite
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

    modules[0] = ::djinterp::testing::tests_client_spec();

    return d_test_run_modules(_argc,
                              _argv,
                              "djinterp [net] client.hpp tests",
                              modules,
                              1u);
}
