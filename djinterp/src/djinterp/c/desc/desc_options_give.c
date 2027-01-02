/*******************************************************************************
* djinterp [desc]                                            desc_options_give.c
*
*   desc's djin given to a session (DS159 A): every setting the djin holds
* for one, in one call. A unit of its own, apart from desc_options.c, which a
* program of the djin without a session links alone (the log's); a program
* that links desc's sessions too links this.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/desc/desc_options_give.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2027.01.01
*******************************************************************************/
#include "../../../../inc/djinterp/c/desc/desc_options.h"  // its header
// std
#include <stddef.h>  // NULL, size_t
#include <string.h>  // strlen
// djinterp
#include "../../../../inc/djinterp/c/desc/desc_pack.h"     // check_all's setter
#include "../../../../inc/djinterp/c/desc/desc_session.h"  // the session's
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t


//==============================================================================
// 1.  A SESSION GIVEN THEM
//==============================================================================

/*
d_desc_option_give
  Each setting given, the budget where it differs; the first a session
refused is said, the rest given still.
*/
int
d_desc_option_give(
    struct dj_desc* _session
)
{
    const char* const rules  = d_desc_option_tie_rules();
    const uint32_t    budget = d_desc_option_lr_budget();
    const unsigned    strict = (unsigned)d_desc_option_grammar_strict();
    int               each[10];  // filled before it is read
    int               given  = D_DESC_OK;
    size_t            i      = 0u;

    // no session, nothing given
    if (_session == NULL)
    {
        return D_DESC_BAD_ARGUMENT;
    }

    each[0] = d_desc_set_ties_text(_session,
                                   (unsigned)d_desc_option_ties(),
                                   (unsigned)d_desc_option_tie_offer(),
                                   rules,
                                   strlen(rules));
    each[1] = d_desc_set_clarify(_session,
                                 (unsigned)d_desc_option_clarify());
    each[2] = d_desc_set_clarify_list(_session,
                                      (unsigned)d_desc_option_clarify_list());
    each[3] = d_desc_set_fold(_session,
                              (unsigned)d_desc_option_fold());
    each[4] = d_desc_set_noun_is(_session,
                                 (unsigned)d_desc_option_noun_is());
    each[5] = d_desc_set_check_all(_session,
                                   (unsigned)d_desc_option_check_all());
    each[6] = d_desc_set_lr_exact(_session,
                                  (unsigned)d_desc_option_lr_exact());
    each[7] = d_desc_set_grammar_strict(_session,
                                        strict);
    each[8] = (d_desc_lr_budget(_session) == budget)
                  ? D_DESC_OK
                  : d_desc_set_lr_budget(_session,
                                         budget);
    each[9] = d_desc_set_meant(_session,
                               (unsigned)d_desc_option_meant());

    // the first a session refused
    for (i = 0u;
         ( (given == D_DESC_OK) &&
           (i < (sizeof(each) / sizeof(each[0]))) );
         ++i)
    {
        given = each[i];
    }

    return given;
}
