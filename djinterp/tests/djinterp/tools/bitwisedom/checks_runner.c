/*******************************************************************************
* djinterp [tools]                                               checks_runner.c
*
* Entry point for bitwisedom's checks that run its programs: one check a
* run, chosen by its kind - cli, header, bitfield or platform - and given its
* values as KEY=VALUE (checks.h). It is run as one module, `bitwisedom`, of
* one block of one test, named for the kind, through d_test_run_modules;
* every argument that is not the kind or a value is DTest's (--update,
* --failures, --tests, --checks, --output=FILE, --help).
*
*
* requires:  C99
* path:      /tests/djinterp/tools/bitwisedom/checks_runner.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.06
*                                                            revised: 2026.12.26
*******************************************************************************/
// std
#include <stddef.h>  // NULL, size_t
#include <stdio.h>   // fprintf, stderr
#include <string.h>  // strcmp
// djinterp
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest
#include "./checks.h"                                            // the checks


// dj_internal_tests_bitwisedom_checks
//   constant: each kind of check, as a test of its own.
static const struct dj_test_case_spec dj_internal_tests_bitwisedom_checks[] =
{
    { "cli",
      "a transcript of the command line, run and compared",
      d_tests_bitwisedom_cli, 0, NULL, NULL, __FILE__, __LINE__ },
    { "header",
      "a generated header and its self-test, compiled",
      d_tests_bitwisedom_header, 0, NULL, NULL, __FILE__, __LINE__ },
    { "bitfield",
      "a bitfield read and written back",
      d_tests_bitwisedom_bitfield, 0, NULL, NULL, __FILE__, __LINE__ },
    { "platform",
      "a platform example, against the platform's headers",
      d_tests_bitwisedom_platform, 0, NULL, NULL, __FILE__, __LINE__ }
};

/**
 * @brief Runs the check the command line names, as DTest's module of one
 *        test.
 *
 * @param[in] _argc  the argument count.
 * @param[in] _argv  the arguments: the kind, its values, then DTest's.
 * @return DTest's exit code for the run; D_TEST_SUITE_EXIT_ERROR for a
 *         command line with no kind it knows.
 */
int
main(
    int    _argc,
    char** _argv
)
{
    char*             words[D_TESTS_BITWISEDOM_RUNNER_MAX + 1] = {0};
    int               count                                    = 0;
    const char* const kind                                     =
        d_tests_bitwisedom_take(_argc,
                                _argv,
                                words,
                                &count);
    const size_t      kinds                                    =
        sizeof(dj_internal_tests_bitwisedom_checks) /
        sizeof(dj_internal_tests_bitwisedom_checks[0]);

    // the kind's test, the one block of the one module
    for (size_t at = 0u;
         ( (kind != NULL) &&
           (at < kinds) );
         ++at)
    {
        // another kind: not this one
        if (strcmp(kind,
                   dj_internal_tests_bitwisedom_checks[at].name) != 0)
        {
            continue;
        }

        const struct dj_test_block_spec         block     =
        {
            "checks",
            "bitwisedom's programs, run",
            &dj_internal_tests_bitwisedom_checks[at],
            1u,
            NULL,
            NULL,
            NULL,
            NULL,
            NULL
        };
        const struct dj_test_module_spec        module    =
        {
            "bitwisedom",
            "bitwisedom, by its programs",
            &block,
            1u,
            NULL,
            NULL,
            NULL
        };
        const struct dj_test_module_spec* const modules[] = { &module };

        return d_test_run_modules(count,
                                  words,
                                  "bitwisedom: checks",
                                  modules,
                                  1u);
    }

    // no kind it knows
    if (kind != NULL)
    {
        fprintf(stderr,
                "bitwisedom_checks: '%s' is no check: cli, header, bitfield "
                "or platform\n",
                kind);
    }

    return D_TEST_SUITE_EXIT_ERROR;
}
