/*******************************************************************************
* djinterp [render]                                       scene2d_draw_options.c
*
*   The options' defaults (scene2d_draw_options.h).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/render/c/scene2d_draw_options.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/render/c/scene2d_draw_options.h"  // its header
// std
#include <stddef.h>  // NULL


//==============================================================================
// 1.  OPTIONS
//==============================================================================

/*
d_scene2d_draw_options_init
  Each as its description says.
*/
void
d_scene2d_draw_options_init(
    struct dj_scene2d_draw_options* _options
)
{
    _options->scale      = 1.0;
    _options->font       = NULL;
    _options->bold       = NULL;
    _options->fit        = true;
    _options->background = true;
    _options->shadows    = true;
    _options->limit      = 16384u;

    return;
}
