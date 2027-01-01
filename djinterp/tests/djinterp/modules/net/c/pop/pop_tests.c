/*******************************************************************************
* djinterp [net]                                                     pop_tests.c
*
* The section of net's POP3 suite, in DTest's C face: every test, in the
* order run, each a test of its own in module pop.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/net/c/pop/pop_tests.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.13
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "./pop_tests.h"  // corresponding header
// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest


/*
d_tests_pop
  The suite's section: opens its module, then a test per case, which the case's
  checks land in. Returns whether every case held.
  Tests the following:
  - every case of CASES, in order, each a test of its own: POP3's client
    reading, sending and sessions, and the grammar under it
*/
bool
d_tests_pop(
    struct dj_test_suite* _suite
)
{
    static const struct dj_tests_pop_case CASES[] =
    {
        { "errors from net",        d_tests_pop_from_net },
        { "sending",                d_tests_pop_send },
        { "send failures",          d_tests_pop_send_failures },
        { "lines in pieces",        d_tests_pop_read_pieces },
        { "bodies and long lines",  d_tests_pop_read_body },
        { "strictness",             d_tests_pop_read_strict },
        { "stalls",                 d_tests_pop_read_stalls },
        { "read failures",          d_tests_pop_read_failures },
        { "read refusals",          d_tests_pop_read_refusals },
        { "a session over a pipe",  d_tests_pop_session },
        { "command lines",          d_tests_pop_kernel_commands },
        { "states",                 d_tests_pop_kernel_states },
        { "replies",                d_tests_pop_kernel_replies },
        { "listings",               d_tests_pop_kernel_listings },
        { "dot-stuffing",           d_tests_pop_kernel_stuffing },
        { "APOP",                   d_tests_pop_kernel_apop }
    };
    bool all = true;

    (void)d_test_suite_module(_suite,
                              "pop");
    (void)d_test_suite_describe(_suite,
                                "POP3's client: reading, sending and "
                                "sessions, and the grammar under it");

    // each case in order, in a test of its own
    for (size_t i = 0u; i < (sizeof(CASES) / sizeof(CASES[0])); ++i)
    {
        (void)d_test_suite_test(_suite,
                                CASES[i].name);

        const bool passed = CASES[i].run(_suite);

        all = (passed) && all;
    }

    return all;
}
