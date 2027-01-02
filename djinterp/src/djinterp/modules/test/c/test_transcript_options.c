/*******************************************************************************
* djinterp [test]                                      test_transcript_options.c
*
* DTest's transcripts' options (test_transcript_options.h): what a check
* made without options gets, the run's shell and no variables.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/test/c/test_transcript_options.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/test/c/test_transcript_options.h"  // corresponding header


/*
d_test_transcript_options_init
  The run's shell and no variables, as D_TEST_TRANSCRIPT_OPTIONS_INIT gives
them.
*/
void
d_test_transcript_options_init(
    struct dj_test_transcript_options* _options
)
{
    // parameter validation
    if (!_options)
    {
        return;
    }

    _options->shell = NULL;
    _options->env   = NULL;

    return;
}
