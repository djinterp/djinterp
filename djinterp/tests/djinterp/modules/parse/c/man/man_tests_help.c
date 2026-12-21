/*******************************************************************************
* djinterp [parse.man]                                          man_tests_help.c
*
* The man suite's description block: djinterp's two descriptions read, and a
* description refused for its format, its version, and its members' types,
* each with its code at its place.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/parse/c/man/man_tests_help.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.20
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./man_tests.h"  // corresponding header


/**
 * @brief Whether a description is refused with the diagnostics wanted.
 *
 * @param[in] _description  the description, NUL-terminated.
 * @param[in] _diags        the diagnostics wanted.
 * @return true where it is.
 */
static
bool
d_internal_refused(
    const char* _description,
    const char* _diags
)
{
    static struct dj_tests_man_run run;
    bool                           ok = false;

    d_tests_man_make(&run,
                     _description,
                     NULL,
                     D_PARSE_MAN_SPANS_FORMS);
    ok = ( (!run.read) &&
           (d_tests_man_diags_are(&run,
                                  _diags)) );
    d_tests_man_close(&run);

    return ok;
}

/*
d_tests_man_help_reads
  djinterp's descriptions.
  Tests the following:
  - djinterp.help.json and djinterp-set.help.json read with nothing said
  - each is version 1.0
*/
bool
d_tests_man_help_reads(void)
{
    static struct dj_tests_man_run   run;
    const struct dj_tests_man_datum* set =
        d_tests_man_datum("djinterp-set.help.json");

    // djinterp's
    d_tests_man_djinterp(&run,
                         NULL,
                         D_PARSE_MAN_SPANS_FORMS);
    D_TEST_REQUIRE(run.read);
    D_TEST_REQUIRE(d_tests_man_diags_are(&run,
                                         ""));
    D_TEST_REQUIRE( (run.help.major == 1u) &&
                    (run.help.minor == 0u) );
    d_tests_man_close(&run);

    // its set command's
    D_TEST_REQUIRE(set != NULL);
    d_tests_man_make(&run,
                     (const char*)set->bytes,
                     NULL,
                     D_PARSE_MAN_SPANS_FORMS);
    D_TEST_REQUIRE(run.read);
    D_TEST_REQUIRE(d_tests_man_diags_are(&run,
                                         ""));
    d_tests_man_close(&run);

    return true;
}

/*
d_tests_man_help_format
  A description's format and version.
  Tests the following:
  - no format, and another's, refused as format
  - a major after 1 refused as major
  - a minor after 1.0 refused as minor
  - an array, not an object, refused as shape
*/
bool
d_tests_man_help_format(void)
{
    D_TEST_REQUIRE(d_internal_refused("{\"program\": \"x\"}",
                                      "1:1:format"));
    D_TEST_REQUIRE(d_internal_refused("{\"format\": \"djinterp.describe/1.0\"}",
                                      "1:12:format"));
    D_TEST_REQUIRE(d_internal_refused("{\"format\": \"djinterp.help/2.0\"}",
                                      "1:12:major"));
    D_TEST_REQUIRE(d_internal_refused("{\"format\": \"djinterp.help/1.1\"}",
                                      "1:12:minor"));
    D_TEST_REQUIRE(d_internal_refused("[1, 2]",
                                      "1:1:shape"));

    return true;
}

/*
d_tests_man_help_shape
  The top members' types.
  Tests the following:
  - a program that is no string, and a command that is no object, refused
  - a program or a command that is not there, refused
  - every wrong member said, not only the first
*/
bool
d_tests_man_help_shape(void)
{
    D_TEST_REQUIRE(d_internal_refused(
        "{\"format\": \"djinterp.help/1.0\", \"program\": 1,\n"
        " \"command\": {\"name\": \"x\"}}",
        "1:44:shape"));
    D_TEST_REQUIRE(d_internal_refused(
        "{\"format\": \"djinterp.help/1.0\", \"program\": \"x\",\n"
        " \"command\": []}",
        "2:13:shape"));
    D_TEST_REQUIRE(d_internal_refused(
        "{\"format\": \"djinterp.help/1.0\"}",
        "1:1:shape 1:1:shape"));
    D_TEST_REQUIRE(d_internal_refused(
        "{\"format\": \"djinterp.help/1.0\", \"program\": \"x\",\n"
        " \"command\": {}, \"settings\": {}, \"variables\": 3}",
        "2:29:shape 2:46:shape"));

    return true;
}
