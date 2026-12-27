/*******************************************************************************
* djinterp [render]                                          diagram2d_options.c
*
*   The options' defaults, and what goes well with a layout
* (diagram2d_options.h).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/render/c/diagram2d_options.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/render/c/diagram2d_options.h"  // its header


//==============================================================================
// 1.  OPTIONS
//==============================================================================

/*
d_diagram2d_options_init
  Each as its description says.
*/
void
d_diagram2d_options_init(
    struct dj_diagram2d_options* _options
)
{
    d_graph_layout_options_init(&_options->layout);
    _options->words  = D_DIAGRAM2D_WORDS_FITTING;
    _options->arrows = true;
    _options->text   = 12.0;
    _options->ring   = 2.0;
    d_diagram2d_options_of_layout(_options,
                                  D_GRAPH_LAYOUT_LAYERED,
                                  D_GRAPH_LAYOUT_RIGHT);

    return;
}

/*
d_diagram2d_options_of_layout
  Words are wider than they are high, so layers to one side go farther apart.
*/
void
d_diagram2d_options_of_layout(
    struct dj_diagram2d_options*   _options,
    enum dj_graph_layout_kind      _kind,
    enum dj_graph_layout_direction _direction
)
{
    const bool flows = ( (_kind == D_GRAPH_LAYOUT_LAYERED) ||
                         (_kind == D_GRAPH_LAYOUT_TREE) );
    const bool level = ( (_direction == D_GRAPH_LAYOUT_RIGHT) ||
                         (_direction == D_GRAPH_LAYOUT_LEFT) );

    _options->layout.kind      = _kind;
    _options->layout.direction = _direction;
    _options->dots             = ( (!flows) &&
                                   (_kind != D_GRAPH_LAYOUT_GRID) );
    _options->lines            =
        (flows) ? D_DIAGRAM2D_LINES_CURVED : D_DIAGRAM2D_LINES_STRAIGHT;
    _options->layout.gap       =
        (_options->dots) ? D_DIAGRAM2D_GAP_DOTS : D_DIAGRAM2D_GAP_BOXES;
    _options->layout.layer_gap =
        (_kind == D_GRAPH_LAYOUT_SPRING) ? 58.0 : (level) ? 64.0 : 46.0;

    return;
}
