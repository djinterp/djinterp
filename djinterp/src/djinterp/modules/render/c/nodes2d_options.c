/*******************************************************************************
* djinterp [render]                                            nodes2d_options.c
*
*   The options' defaults (nodes2d_options.h).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/render/c/nodes2d_options.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/render/c/nodes2d_options.h"  // its header


//==============================================================================
// 1.  OPTIONS
//==============================================================================

/*
d_nodes2d_options_init
  Each as its description says.
*/
void
d_nodes2d_options_init(
    struct dj_nodes2d_options* _options
)
{
    _options->layout           = D_NODES2D_LAYOUT_COLUMNS;
    _options->column_gap       = 70.0;
    _options->node_gap         = 36.0;
    _options->grid             = 10.0;
    _options->afresh           = false;
    _options->pills            = false;
    _options->values           = true;
    _options->shadows          = true;
    _options->straight         = false;
    _options->sizes.width      = 150.0;
    _options->sizes.radius     = 6.0;
    _options->sizes.header     = 26.0;
    _options->sizes.row        = 22.0;
    _options->sizes.pad_top    = 5.0;
    _options->sizes.pad_bottom = 8.0;
    _options->sizes.socket     = 5.0;
    _options->sizes.text       = 12.0;
    _options->sizes.title      = 13.0;
    _options->sizes.inset      = 10.0;
    _options->sizes.link_width = 2.0;
    _options->sizes.curving    = 0.5;

    return;
}
