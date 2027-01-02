/*******************************************************************************
* djinterp [test]                                      test_transcript_options.h
*
* DTest's transcripts for the C face: their options.
*   How one check runs its transcript (test_transcript.h): struct
* dj_test_transcript_options, with D_TEST_TRANSCRIPT_OPTIONS_INIT and
* d_test_transcript_options_init, which give the run's shell and nothing
* more to export. test_transcript.h includes this header.
*
* HOW TO USE
* ----------
*     static const char* const tool[] = { "TOOL=" TOOL_PATH, NULL };
*
*     struct dj_test_transcript_options options =
*         D_TEST_TRANSCRIPT_OPTIONS_INIT;
*
*     options.env = tool;
*     D_TEST_EXPECT_TRANSCRIPT_WITH("cli/help.t", &options);
*
* OPTIONS
* -------
*   struct dj_test_transcript_options: the shell, the run's unless one is
* named; and the variables exported to the commands, NAME=VALUE texts, none
* unless given.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. The run's shell is the option
* transcript_shell's, whose default is D_CFG_TEST_TRANSCRIPT_SHELL
* (cfg_test_suite.h).
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/test/c/test_transcript_options.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE OPTIONS
    -----------
2.  FUNCTIONS
    ---------
*/

#ifndef DJINTERP_C_TEST_TRANSCRIPT_OPTIONS_H
#define DJINTERP_C_TEST_TRANSCRIPT_OPTIONS_H 1

// std
#include <stddef.h>  // NULL
// djinterp
#include "../../../c/djinterp.h"  // framework root


//==============================================================================
// 1.  THE OPTIONS
//==============================================================================

// dj_test_transcript_options
//   struct: how one check runs its transcript. d_test_transcript_options_init
// fills it with the run's shell and no variables; a NULL options is that.
struct dj_test_transcript_options
{
    const char*        shell;  // the shell; NULL or "" is the run's
    const char* const* env;    // NAME=VALUE texts exported to the commands,
                               // a NULL after the last; NULL for none
};

// D_TEST_TRANSCRIPT_OPTIONS_INIT
//   macro: an initializer of dj_test_transcript_options: the run's shell, and
// no variables.
#define D_TEST_TRANSCRIPT_OPTIONS_INIT                                         \
    { NULL, NULL }

D_EXTERN_C_BEGIN


//==============================================================================
// 2.  FUNCTIONS
//==============================================================================

/**
 * @brief Fills options with the run's shell and no variables.
 *
 * @param[out] _options  the options; `NULL` does nothing.
 */
void
d_test_transcript_options_init(
    struct dj_test_transcript_options* _options
);

D_EXTERN_C_END


#endif  // DJINTERP_C_TEST_TRANSCRIPT_OPTIONS_H
