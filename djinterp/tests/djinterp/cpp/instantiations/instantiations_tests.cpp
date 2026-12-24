/*******************************************************************************
* djinterp [instantiations]                             instantiations_tests.cpp
*
*   The class templates of the tree, every member of each compiled: a
* template's member that nothing calls is not looked at until someone calls
* it, and more than a dozen had never compiled. The sources beside this one
* name the templates, an area to each; that they compile, and that all they
* call is defined, is the test. The db and net modules' are compiled and not
* linked: what they call is over their vendors' libraries.
*
*
* requires:  C++20 <--> C++26
* path:      /tests/djinterp/cpp/instantiations/instantiations_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/
#include "./instantiations_tests.hpp"
// djinterp
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*


NS_DJINTERP
NS_TESTING

namespace
{
    // the program would not be here to run otherwise
    bool tests_instantiations_linked()
    {
        D_TEST_REQUIRE(true);

        return true;
    }

}  // namespace

NS_END  // testing
NS_END  // djinterp

int main(
    int   _argc,
    char* _argv[]
)
{
    using namespace ::djinterp::testing;

    static const struct dj_test_case_spec ROWS[] =
    {
        D_TEST_CASE(tests_instantiations_linked,
                    "every member of every template named compiles and links")
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "instantiations",
          "the class templates, whole",
          ROWS,
          sizeof(ROWS) / sizeof(ROWS[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "instantiations",
        "class templates made whole",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0]),
        D_NULLPTR,
        D_NULLPTR
    };
    const struct dj_test_module_spec* modules[1] = { &MODULE };

    return d_test_run_modules(_argc,
                              _argv,
                              "class templates",
                              modules,
                              1);
}
