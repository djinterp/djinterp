/*******************************************************************************
* djinterp [render]                                            lines2d_options.c
*
*   The options' defaults (lines2d_options.h).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/render/c/lines2d_options.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/render/c/lines2d_options.h"  // its header


//==============================================================================
// 1.  OPTIONS
//==============================================================================

/*
d_lines2d_options_init
  Each as its description says.
*/
void
d_lines2d_options_init(
    struct dj_lines2d_options* _options
)
{
    _options->area    = false;
    _options->stack   = D_CHART2D_STACK_NONE;
    _options->course  = D_PATH2D_COURSE_STRAIGHT;
    _options->markers = false;
    _options->words   = D_CHART2D_WORDS_FITTING;

    return;
}
