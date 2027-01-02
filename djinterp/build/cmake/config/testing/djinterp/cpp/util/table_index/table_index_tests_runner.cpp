/*******************************************************************************
* djinterp [utility]                                table_index_tests_runner.cpp
*
* The runner for table_index.hpp's suite: one module spec, the suite's own, run
* through DTest's C face.
*
*
* requires:  C++17 <--> C++26
* path:      /build/cmake/config/testing/djinterp/cpp/util/table_index/table_index_tests_runner.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2027.01.01
*                                                            revised: 2027.01.01
*******************************************************************************/
// djinterp
#include "./table_index_tests.hpp"  // tests_table_index_spec


/*
main
  The runner: one module spec, the suite's own.
*/
int
main(
    int   _argc,
    char* _argv[]
)
{
    const struct dj_test_module_spec* modules[1] =
        { ::djinterp::testing::tests_table_index_spec() };

    return d_test_run_modules(_argc,
                              _argv,
                              "table_index unit tests",
                              modules,
                              1);
}
