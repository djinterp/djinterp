/*******************************************************************************
* djinterp [desc]                                      desc_options_give_tests.c
*
*   desc's djin given to a session (DS159 A): d_desc_option_give gives a
* session every setting the djin holds for one, the knobs' where the run set
* none, and the session reads them back with its getters.
*   Built and run by the djinterp program's leaf, which links desc's djin and
* its sessions both.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/c/desc/desc_options_give_tests.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.30
*******************************************************************************/

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // NULL, size_t
#include <string.h>   // strlen
// djinterp
#include "../../../../inc/djinterp/c/desc/desc_en.h"             // English
#include "../../../../inc/djinterp/c/desc/desc_options.h"        // under test
#include "../../../../inc/djinterp/c/desc/desc_pack.h"           // check_all's
#include "../../../../inc/djinterp/c/desc/desc_session.h"        // the session
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t


//==============================================================================
// 1.  THE TESTS
//==============================================================================

/*
d_internal_tests_desc_give_knobs
  Whether a session holds the knobs' settings, each of the twelve.
*/
static
bool
d_internal_tests_desc_give_knobs(
    const struct dj_desc* _session
)
{
    const struct dj_desc_ties* const ties = d_desc_ties(_session);

    return ( (ties != NULL)                                              &&
             (ties->accept == (uint8_t)D_CFG_DESC_TIES)                  &&
             (ties->offer == (uint8_t)D_CFG_DESC_TIE_OFFER)              &&
             (d_desc_clarify(_session) == (unsigned)D_CFG_DESC_CLARIFY)  &&
             (d_desc_clarify_list(_session) ==
              (unsigned)D_CFG_DESC_CLARIFY_LIST)                         &&
             (d_desc_fold(_session) == (unsigned)D_CFG_DESC_FOLD)        &&
             (d_desc_noun_is(_session) == (unsigned)D_CFG_DESC_NOUN_IS)  &&
             (d_desc_check_all(_session) ==
              (unsigned)D_CFG_DESC_CHECK_ALL)                            &&
             (d_desc_lr_exact(_session) ==
              (unsigned)D_CFG_DESC_LR_EXACT)                             &&
             (d_desc_lr_budget(_session) ==
              (uint32_t)D_CFG_DESC_LR_BUDGET)                            &&
             (d_desc_grammar_strict(_session) ==
              (unsigned)D_CFG_DESC_GRAMMAR_STRICT)                       &&
             (d_desc_meant(_session) == (unsigned)D_CFG_DESC_MEANT) );
}

/*
d_tests_desc_give_knobs
  A session given the djin's settings where the run set none: each the
knob's, whatever the session held before.
  Tests the following:
  - a session whose twelve settings are each set away from its knob, given
    the djin's: each the knob's again
*/
static
bool
d_tests_desc_give_knobs(void)
{
    struct dj_desc* const session = d_desc_new(&dj_desc_en);
    bool                  given   = false;

#if D_DESC_OPTIONS_BUILT
    d_option_env_clear(d_desc_djin());
#endif
    given = ( (session != NULL)                             &&
              (d_desc_set_ties_text(session,
                                    1u - (unsigned)D_CFG_DESC_TIES,
                                    1u - (unsigned)D_CFG_DESC_TIE_OFFER,
                                    "far",
                                    3u) == D_DESC_OK)       &&
              (d_desc_set_clarify(session,
                                  1u - (unsigned)D_CFG_DESC_CLARIFY) ==
               D_DESC_OK)                                   &&
              (d_desc_set_clarify_list(session,
                                       7u) == D_DESC_OK)    &&
              (d_desc_set_fold(session,
                               1u - (unsigned)D_CFG_DESC_FOLD) ==
               D_DESC_OK)                                   &&
              (d_desc_set_noun_is(session,
                                  1u - (unsigned)D_CFG_DESC_NOUN_IS) ==
               D_DESC_OK)                                   &&
              (d_desc_set_check_all(session,
                                    1u - (unsigned)D_CFG_DESC_CHECK_ALL) ==
               D_DESC_OK)                                   &&
              (d_desc_set_lr_exact(session,
                                   1u - (unsigned)D_CFG_DESC_LR_EXACT) ==
               D_DESC_OK)                                   &&
              (d_desc_set_lr_budget(session,
                                    1234u) == D_DESC_OK)    &&
              (d_desc_set_grammar_strict(
                   session,
                   1u - (unsigned)D_CFG_DESC_GRAMMAR_STRICT) ==
               D_DESC_OK)                                   &&
              (d_desc_set_meant(session,
                                1u - (unsigned)D_CFG_DESC_MEANT) ==
               D_DESC_OK)                                   &&
              (!d_internal_tests_desc_give_knobs(session))  &&
              (d_desc_option_give(session) == D_DESC_OK)    &&
              (d_internal_tests_desc_give_knobs(session)) );
    d_desc_free(session);

    return given;
}

/*
d_tests_desc_give_set
  A session given what a run set in desc's djin (DS159 A).
  Tests the following:
  - each of the twelve set in the djin, given: the session holds each
  - the djin cleared and given again: the knobs' again
*/
static
bool
d_tests_desc_give_set(void)
{
    struct dj_desc* const session = d_desc_new(&dj_desc_en);
    bool                  given   = (session != NULL);

#if D_DESC_OPTIONS_BUILT
    const char* const set[] =
    {
        "ties=refuse",   "tie_offer=chosen", "tie_rules=near,far",
        "clarify=ask",   "clarify_list=4",   "fold=off",
        "noun_is=off",   "check_all=first",  "lr_exact=on",
        "lr_budget=1000", "grammar_strict=on", "meant=on", NULL
    };
    const struct dj_desc_ties* ties = NULL;

    d_option_env_clear(d_desc_djin());

    // each setting, as a run sets it
    for (size_t i = 0u;
         ( (given) &&
           (set[i] != NULL) );
         ++i)
    {
        given = d_option_env_put(d_desc_djin(),
                                 set[i]).is_ok;
    }

    ties  = d_desc_ties(session);
    given = ( (given)                                          &&
              (d_desc_option_give(session) == D_DESC_OK)       &&
              (ties != NULL)                                   &&
              (ties->accept == (uint8_t)D_DESC_TIES_REFUSE)    &&
              (ties->offer == 0u)                              &&
              (ties->count == 2u)                              &&
              (ties->rules[0] == (uint8_t)D_DESC_TIE_NEAR)     &&
              (ties->rules[1] == (uint8_t)D_DESC_TIE_FAR)      &&
              (d_desc_clarify(session) == D_DESC_CLARIFY_ASK)  &&
              (d_desc_clarify_list(session) == 4u)             &&
              (d_desc_fold(session) == 0u)                     &&
              (d_desc_noun_is(session) == 0u)                  &&
              (d_desc_check_all(session) == 0u)                &&
              (d_desc_lr_exact(session) == 1u)                 &&
              (d_desc_lr_budget(session) == 1000u)             &&
              (d_desc_grammar_strict(session) == 1u)           &&
              (d_desc_meant(session) == 1u) );
    d_option_env_clear(d_desc_djin());
    given = ( (given)                                     &&
              (d_desc_option_give(session) == D_DESC_OK)  &&
              (d_internal_tests_desc_give_knobs(session)) );
#endif
    d_desc_free(session);

    return given;
}

/*
d_tests_desc_give_none
  What d_desc_option_give refuses.
  Tests the following:
  - no session: D_DESC_BAD_ARGUMENT; and the getters' 0 with none
*/
static
bool
d_tests_desc_give_none(void)
{
    return ( (d_desc_option_give(NULL) == D_DESC_BAD_ARGUMENT)  &&
             (d_desc_check_all(NULL) == 0u)                     &&
             (d_desc_lr_exact(NULL) == 0u)                      &&
             (d_desc_lr_budget(NULL) == 0u)                     &&
             (d_desc_grammar_strict(NULL) == 0u) );
}


//==============================================================================
// 2.  THE RUN
//==============================================================================

// dj_internal_tests_desc_give_cases
//   constant: the cases, in order.
static const struct dj_test_case_spec dj_internal_tests_desc_give_cases[] =
{
    { "desc_give_knobs",
      "a session given the knobs' settings where the run set none",
      d_tests_desc_give_knobs, 0, NULL, NULL, __FILE__, __LINE__ },
    { "desc_give_set",
      "a session given what a run set in desc's djin (DS159 A)",
      d_tests_desc_give_set, 0, NULL, NULL, __FILE__, __LINE__ },
    { "desc_give_none",
      "what d_desc_option_give refuses",
      d_tests_desc_give_none, 0, NULL, NULL, __FILE__, __LINE__ }
};

/*
main
  The tests, as one module of one block.
*/
int
main(
    int    _argc,
    char** _argv
)
{
    const struct dj_test_block_spec         blocks[]  =
    {
        { "give",
          "desc's djin given to a session (desc_options_give.c)",
          dj_internal_tests_desc_give_cases,
          sizeof(dj_internal_tests_desc_give_cases) /
              sizeof(dj_internal_tests_desc_give_cases[0]),
          NULL,
          NULL,
          NULL,
          NULL,
          NULL }
    };
    const struct dj_test_module_spec        module    =
    {
        "desc_options_give",
        "desc's djin given to a session",
        blocks,
        1u,
        NULL,
        NULL,
        NULL
    };
    const struct dj_test_module_spec* const modules[] = { &module };

    return d_test_run_modules(_argc,
                              _argv,
                              "desc's djin given to a session",
                              modules,
                              1u);
}
