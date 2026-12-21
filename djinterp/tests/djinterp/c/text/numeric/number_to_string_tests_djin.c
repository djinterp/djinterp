/*******************************************************************************
* djinterp [text]                                  number_to_string_tests_djin.c
*
* The number_to_string suite's djin block: number_to_string_djin.h's six
* djins, registered in the program's registry, set by full name as a settings
* file or the command line sets them, and applied to the modules.
*
*
* requires:  C17
* path:      /tests/djinterp/c/text/numeric/number_to_string_tests_djin.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.25
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./number_to_string_tests.h"  // corresponding header
// std
#include <stddef.h>  // NULL
// djinterp
#include "../../../../../inc/djinterp/c/text/numeric/number_to_string_djin.h"  // djins
#include "../../../../../inc/djinterp/c/option/option_env_registry.h"  // dj_option_env_registry
#include "../../../../../inc/djinterp/c/text/numeric/number_to_string_la.h"  // dj_nts_la_large
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // d_test_suite_require
#include "../../../../../inc/djinterp/c/text/numeric/number_to_string_en.h"  // d_nts_program_flags
#include "../../../../../inc/djinterp/c/text/numeric/number_to_string_es.h"  // d_nts_es_program_flags
#include "../../../../../inc/djinterp/c/option/option_env.h"  // D_OPTION_ENV_SOURCE_COMMAND_LINE


/*
d_tests_number_to_string_djin
  The djins.
  Tests the following:
  - the six register, named nts_en to nts_la; a second registration is
    refused as a duplicate
  - applied with nothing set, every program choice is the knob's
  - set by full name from the command line and applied: English without
    "and", Spanish with grouping dots, Latin with et, the vinculum and the
    refusing fallback; a name or a value the djin does not accept is refused
  - the djins taken off the registry, and the program's choices back to the
    knobs'
*/
bool
d_tests_number_to_string_djin(void)
{
    struct dj_option_env_registry* const registry = d_option_env_registry();

    bool ok = d_test_suite_require(d_nts_register(registry).is_ok,
                                   "the six register",
                                   __FILE__,
                                   __LINE__);
    ok = ( (d_test_suite_require(!d_nts_register(registry).is_ok,
                                 "twice is a duplicate",
                                 __FILE__,
                                 __LINE__)) &&
           (ok) );
    ok = ( (d_test_suite_require(( (d_nts_djin(D_NTS_DJINS) == NULL) &&
                                   (d_nts_djin(-1) == NULL) ),
                                 "no djin past the six",
                                 __FILE__,
                                 __LINE__)) &&
           (ok) );

    d_nts_apply();
    struct dj_nts_la_large large;  // filled before it is read
    d_nts_la_program_large(&large);
    ok = ( (d_test_suite_require(
        ( (d_nts_program_flags() == D_NTS_FLAGS_DEFAULT)                  &&
          (d_nts_es_program_flags() == (unsigned)D_NTS_ES_FLAGS_DEFAULT)  &&
          (d_nts_la_program_flags() == (unsigned)D_NTS_LA_FLAGS_DEFAULT)  &&
          (large.form == D_NTS_LA_LARGE_DIGITS)                           &&
          (large.m_limit == 4u) ),
        "applied with nothing set: the knobs'",
        __FILE__,
        __LINE__)) &&
           (ok) );

    ok = ( (d_test_suite_require(
                ( (d_option_env_registry_put(
                       registry,
                       "nts_en.and=0",
                       D_OPTION_ENV_SOURCE_COMMAND_LINE).is_ok)  &&
                  (d_option_env_registry_put(
                       registry,
                       "nts_es.group_dots=1",
                       D_OPTION_ENV_SOURCE_COMMAND_LINE).is_ok)  &&
                  (d_option_env_registry_put(
                       registry,
                       "nts_la.and=1",
                       D_OPTION_ENV_SOURCE_COMMAND_LINE).is_ok)  &&
                  (d_option_env_registry_put(
                       registry,
                       "nts_la.large=vinculum",
                       D_OPTION_ENV_SOURCE_COMMAND_LINE).is_ok)  &&
                  (d_option_env_registry_put(
                       registry,
                       "nts_la.large_fallback=refuse",
                       D_OPTION_ENV_SOURCE_COMMAND_LINE).is_ok) ),
                "set by full name",
                __FILE__,
                __LINE__)) &&
           (ok) );
    ok = ( (d_test_suite_require(
                ( (!d_option_env_registry_put(
                        registry,
                        "nts_la.large=octal",
                        D_OPTION_ENV_SOURCE_COMMAND_LINE).is_ok)  &&
                  (!d_option_env_registry_put(
                        registry,
                        "nts_la.m_limit=3",
                        D_OPTION_ENV_SOURCE_COMMAND_LINE).is_ok)  &&
                  (!d_option_env_registry_put(
                        registry,
                        "nts_fr.group_dots=1",
                        D_OPTION_ENV_SOURCE_COMMAND_LINE).is_ok) ),
                "a name or value not accepted is refused",
                __FILE__,
                __LINE__)) &&
           (ok) );

    d_nts_apply();

    char   text[D_TESTS_NUMBER_TO_STRING_CAPACITY];  // filled before it is read
    size_t n = d_nts_cardinal_i64(text,
                                  sizeof(text),
                                  101,
                                  D_NTS_FLAGS_PROGRAM);
    ok = ( (d_tests_number_to_string_text_is("nts_en.and=0",
                                             text,
                                             n,
                                             "one hundred one")) &&
           (ok) );
    n  = d_nts_es_ordinal_abbrev_i64(text,
                                     sizeof(text),
                                     1234,
                                     D_NTS_ES_FLAGS_PROGRAM);
    ok = ( (d_tests_number_to_string_text_is("nts_es.group_dots=1",
                                             text,
                                             n,
                                             "1.234.\xC2\xBA")) &&
           (ok) );
    n  = d_nts_la_cardinal_i64(text,
                               sizeof(text),
                               21,
                               D_NTS_LA_FLAGS_PROGRAM);
    ok = ( (d_tests_number_to_string_text_is("nts_la.and=1",
                                             text,
                                             n,
                                             "viginti et unus")) &&
           (ok) );
    n  = d_nts_la_ordinal_abbrev_i64(text,
                                     sizeof(text),
                                     4000,
                                     0u);
    ok = ( (d_tests_number_to_string_text_is("nts_la.large=vinculum",
                                             text,
                                             n,
                                             "I\xCC\x85V\xCC\x85.")) &&
           (ok) );
    n  = d_nts_la_ordinal_abbrev_i64(text,
                                     sizeof(text),
                                     4000000,
                                     0u);
    ok = ( (d_test_suite_require(n == 0u,
                                 "nts_la.large_fallback=refuse",
                                 __FILE__,
                                 __LINE__)) &&
           (ok) );

    for (int id = 0; id < (int)D_NTS_DJINS; ++id)
    {
        ok = ( (d_test_suite_require(d_option_env_registry_remove(
                                         registry,
                                         d_nts_djin(id)).is_ok,
                                     "taken off the registry",
                                     __FILE__,
                                     __LINE__)) &&
               (ok) );
        d_option_env_clear(d_nts_djin(id));
    }

    d_nts_apply();
    d_nts_la_program_large(&large);
    ok = ( (d_test_suite_require(
        ( (d_nts_program_flags() == D_NTS_FLAGS_DEFAULT)                  &&
          (d_nts_es_program_flags() == (unsigned)D_NTS_ES_FLAGS_DEFAULT)  &&
          (d_nts_la_program_flags() == (unsigned)D_NTS_LA_FLAGS_DEFAULT)  &&
          (large.form == D_NTS_LA_LARGE_DIGITS)                           &&
          (large.fallback == D_NTS_LA_LARGE_DIGITS) ),
        "cleared and applied: the knobs' again",
        __FILE__,
        __LINE__)) &&
           (ok) );

    return ok;
}
