/*******************************************************************************
* djinterp [net]                                              net_tests_main.cpp
*
* Entry point for the net foundation C++ tests.
*   Runs the suite and reports its tally. Exits 0 only if every test passed.
*
*
* requires:  C++98 <--> C++20
* path:      /tests/djinterp/modules/net/cpp/net_tests_main.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.27
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./net_tests.hpp"  // the suite


/*
main
  Runs the suite through DTest, which reports each test and the tally.
*/
int
main(
    int   _argc,
    char* _argv[]
)
{
    const struct dj_test_module_spec* modules[1] =
    {
        ::djinterp::testing::tests_net_spec()
    };

    return d_test_run_modules(_argc,
                              _argv,
                              "djinterp [net] C++ layer tests",
                              modules,
                              1u);
}
