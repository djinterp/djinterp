/*******************************************************************************
* djinterp [dynload]                                             dynload_tests.c
*
*   The suite's section: opens module dynload, then its four blocks in the
* order run. Under the path method, a private directory whose parents the
* method would refuse makes every load refused; the suite then says so and
* skips, rather than fail for the machine's sake.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/dynload/c/dynload_tests.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.04
*                                                            revised: 2026.12.21
*******************************************************************************/
// djinterp
#include "./dynload_tests.h"  // the suite's tests


/*
d_tests_dynload_run_all
  Opens the module and runs every block; returns whether every check held.
*/
bool
d_tests_dynload_run_all(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_dynload_env env;
    bool                        result;
    bool                        usable;

    (void)d_test_suite_module(_suite, "dynload");
    (void)d_test_suite_describe(_suite,
                                "signed modules loaded, used and unloaded");

    usable = d_tests_dynload_env_open(&env);

    if ( (usable)                                                   &&
         (d_tests_dynload_method() == D_TESTS_DYNLOAD_METHOD_PATH)  &&
         (!d_tests_dynload_ancestors_safe(&env)) )
    {
        (void)d_test_suite_test(_suite, "ancestors");
        (void)d_test_suite_skip(_suite, "a directory above the work "
                                "directory is writable by others; the path "
                                "method refuses every module there");
        d_tests_dynload_env_close(&env);

        return true;
    }

    d_tests_dynload_env_close(&env);

    result = true;

    result = d_tests_dynload_sig_all(_suite)    && result;
    result = d_tests_dynload_load_all(_suite)   && result;
    result = d_tests_dynload_refuse_all(_suite) && result;
    result = d_tests_dynload_files_all(_suite)  && result;

    return result;
}
