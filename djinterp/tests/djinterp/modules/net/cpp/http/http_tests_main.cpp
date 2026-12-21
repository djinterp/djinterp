/*******************************************************************************
* djinterp [net]                                             http_tests_main.cpp
*
* The runner for net/http/http.hpp's tests.
*   Runs the suite through DTest, which reports each test and the tally.
*
*
* requires:  C++98 <--> C++20
* path:      /tests/djinterp/modules/net/cpp/http/http_tests_main.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.28
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./http_tests.hpp"  // the suite


/*
main
  Runs the suite through DTest, which reports each test and the tally.
Nothing here blocks, so unlike tcp's runner there is no watchdog.
*/
int
main(
    int   _argc,
    char* _argv[]
)
{
    const struct dj_test_module_spec* modules[1] =
    {
        ::djinterp::testing::tests_http_spec()
    };

    return d_test_run_modules(_argc,
                              _argv,
                              "djinterp [net] http C++ layer tests",
                              modules,
                              1u);
}
