/*******************************************************************************
* djinterp [chart]                                               chart_options.c
*
*   A chart as it is until a program says more (chart_options.h).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/chart/c/chart_options.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.26
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/chart/c/chart_options.h"  // its header

// djinterp
#include "../../../../../inc/djinterp/modules/render/c/palette2d.h"  // d_palette2d_of_paper


//==============================================================================
// 1.  OPTIONS
//==============================================================================

/*
d_chart_options_default
  The look is the one of white paper.
*/
struct dj_chart_options
d_chart_options_default(void)
{
    const struct dj_palette2d palette =
        d_palette2d_of_paper(d_color_rgba_u8_from_rgb_hex(0xffffffu));
    struct dj_chart_options   options;

    options.x      = 0.0;
    options.y      = 0.0;
    options.width  = 640.0;
    options.height = 400.0;
    options.margin = 16.0;
    options.look   = d_look2d_of(&palette);
    options.space  = d_chart_flat();
    options.keys   = true;
    options.others = NULL;
    options.own_x  = false;
    options.own_y  = false;
    options.wrap   = 0u;
    options.used   = 0.8;
    options.first  = 1u;

    return options;
}
