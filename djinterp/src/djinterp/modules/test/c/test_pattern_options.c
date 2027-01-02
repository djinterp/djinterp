/*******************************************************************************
* djinterp [test]                                         test_pattern_options.c
*
* DTest's patterns' options (test_pattern_options.h): what a check made
* without options gets, from the knobs (cfg_test_pattern.h).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/test/c/test_pattern_options.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/test/c/test_pattern_options.h"  // corresponding header


/*
d_test_pattern_options_init
  The knobs' values, as D_TEST_PATTERN_OPTIONS_INIT gives them.
*/
void
d_test_pattern_options_init(
    struct dj_test_pattern_options* _options
)
{
    // parameter validation
    if (!_options)
    {
        return;
    }

    _options->prefix      = D_CFG_TEST_PATTERN_PREFIX;
    _options->strict      = (D_INTERNAL_TEST_PATTERN_STRICT != 0);
    _options->whole_lines = (D_INTERNAL_TEST_PATTERN_WHOLE_LINES != 0);

    return;
}
