/*******************************************************************************
* djinterp [render]                                            parts2d_options.c
*
*   The options' defaults (parts2d_options.h).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/render/c/parts2d_options.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/render/c/parts2d_options.h"  // its header


//==============================================================================
// 1.  OPTIONS
//==============================================================================

/*
d_parts2d_options_init
  Each as its description says.
*/
void
d_parts2d_options_init(
    struct dj_parts2d_options* _options
)
{
    _options->way      = D_PARTS2D_WAY_RING;
    _options->sorted   = true;
    _options->most     = 6u;
    _options->rest     = "Other";
    _options->rest_ref = 0u;
    _options->ref      = 0u;

    return;
}
