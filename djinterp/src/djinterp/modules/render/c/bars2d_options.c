/*******************************************************************************
* djinterp [render]                                             bars2d_options.c
*
*   The options' defaults (bars2d_options.h).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/render/c/bars2d_options.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/render/c/bars2d_options.h"  // its header
// std
#include <stddef.h>  // NULL


//==============================================================================
// 1.  OPTIONS
//==============================================================================

/*
d_bars2d_options_init
  Each as its description says.
*/
void
d_bars2d_options_init(
    struct dj_bars2d_options* _options
)
{
    _options->way       = D_BARS2D_WAY_FITTING;
    _options->stack     = D_CHART2D_STACK_NONE;
    _options->words     = D_CHART2D_WORDS_FITTING;
    _options->thickness = 24.0;
    _options->bins      = NULL;

    return;
}
