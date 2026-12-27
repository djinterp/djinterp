/*******************************************************************************
* djinterp [render]                                            chart2d_options.c
*
*   The options' defaults (chart2d_options.h).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/render/c/chart2d_options.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/render/c/chart2d_options.h"  // its header
// std
#include <math.h>  // NAN, log


//==============================================================================
// 1.  OPTIONS
//==============================================================================

/*
d_chart2d_options_init
  Each as its description says.
*/
void
d_chart2d_options_init(
    struct dj_chart2d_options* _options
)
{
    _options->from  = NAN;
    _options->to    = NAN;
    _options->zero  = false;
    _options->log   = false;
    _options->ruled = true;
    _options->keys  = D_CHART2D_KEYS_FITTING;

    return;
}
