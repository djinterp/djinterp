/*******************************************************************************
* djinterp [text]                                          text_tests_common.cpp
*
*   The check and the run that every suite of text's C++ headers shares:
* the suite checks are recorded against, as bound, and a test run or skipped
* below its header's floor.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/text/text_tests_common.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.13
*                                                            revised: 2026.12.29
*******************************************************************************/
#include "./text_tests_common.hpp"  // corresponding header


// g_suite
//   the suite that checks are recorded against; set by d_tests_text_bind.
static dj_test_suite* g_suite = NULL;

/*
d_tests_text_bind
  Binds the suite that checks are recorded against, or unbinds it.

*/
void
d_tests_text_bind(
    dj_test_suite* _suite
)
{
    g_suite = _suite;

    return;
}

/*
d_tests_text_check
  Records one check against the open test of the bound suite.

*/
void
d_tests_text_check(
    bool        _passed,
    const char* _expression,
    const char* _file,
    int         _line
)
{
    (void)d_test_suite_check(g_suite,
                             _passed,
                             _expression,
                             _file,
                             _line);

    return;
}

/*
d_tests_text_suite
  The suite bound, for a check that DTest's own macros record.
*/
dj_test_suite*
d_tests_text_suite()
{
    return g_suite;
}

/*
d_tests_text_run
  Opens a test and describes it, then runs its group, or skips it with the
reason given when the group is NULL.

*/
void
d_tests_text_run(
    dj_test_suite* _suite,
    const char*    _name,
    const char*    _description,
    void (*        _group)(void),
    const char*    _skip_reason
)
{
    (void)d_test_suite_test(_suite,
                            _name);
    (void)d_test_suite_describe(_suite,
                                _description);

    if (_group != NULL)
    {
        _group();
    }
    else
    {
        (void)d_test_suite_skip(_suite,
                                _skip_reason);
    }

    return;
}
