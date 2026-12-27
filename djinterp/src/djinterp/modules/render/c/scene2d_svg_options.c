/*******************************************************************************
* djinterp [render]                                        scene2d_svg_options.c
*
*   The options' defaults (scene2d_svg_options.h).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/render/c/scene2d_svg_options.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/render/c/scene2d_svg_options.h"  // its header
// std
#include <stddef.h>  // NULL


//==============================================================================
// 1.  OPTIONS
//==============================================================================

/*
d_scene2d_svg_options_init
  Each as its description says.
*/
void
d_scene2d_svg_options_init(
    struct dj_scene2d_svg_options* _options
)
{
    _options->themable      = false;
    _options->data          = true;
    _options->standalone    = true;
    _options->places        = 2;
    _options->prefix        = "dj";
    _options->variables     = "";
    _options->picture_scale = 2.0;
    _options->name          = NULL;
    _options->names         = NULL;

    return;
}
