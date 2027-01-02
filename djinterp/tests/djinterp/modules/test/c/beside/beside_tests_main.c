/*******************************************************************************
* djinterp [test]                                            beside_tests_main.c
*
* The leaf's main: the tests beside the code in beside_tests_on.c are the
* run's, and the two of beside_tests_off.c are not; then every registered
* test runs.
*
*
* requires:  C99
* path:      /tests/djinterp/modules/test/c/beside/beside_tests_main.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // d_test_registered

// std
#include <stdio.h>   // fprintf
#include <stdlib.h>  // free
#include <string.h>  // strcmp


int
main(
    int   _argc,
    char* _argv[]
)
{
    size_t                              count   = 0u;
    struct dj_test_registration** const records =
        d_test_registered(D_INTERNAL_TEST_SECTION_BEGIN,
                          D_INTERNAL_TEST_SECTION_END,
                          "beside_tests",
                          &count);
    bool                                good    = (count == 2u);

    // beside_tests_on.c's two, in the run's order, and no other
    for (size_t i = 0u; ( (good) && (i < count) ); i++)
    {
        good = ( (strcmp(records[i]->block,
                         "twice") == 0) &&
                 (strcmp(records[i]->name,
                         (i == 0u) ? "doubles" : "negatives") == 0) );
    }

    free(records);

    if (!good)
    {
        fprintf(stderr,
                "beside_tests: the registered tests are not the two beside "
                "the code (%lu found)\n",
                (unsigned long)count);

        return 1;
    }

    return D_TEST_RUN_REGISTERED(_argc,
                                 _argv);
}
