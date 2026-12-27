/*******************************************************************************
* djinterp [render]                                             arcs2d_options.c
*
*   The options' defaults (arcs2d_options.h).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/render/c/arcs2d_options.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/render/c/arcs2d_options.h"  // its header


//==============================================================================
// 1.  OPTIONS
//==============================================================================

/*
d_arcs2d_options_init
  Each as its description says.
*/
void
d_arcs2d_options_init(
    struct dj_arcs2d_options* _options
)
{
    _options->across = false;
    _options->arrows = false;

    return;
}
