/*******************************************************************************
* djinterp [render]                                                     heat2d.h
*
* A heat map: a cell for each pair of two things, as dark as there is much.
* Colour says roughly how much and at once where; for exactly how much there is
* the number in the cell. Where the numbers go below nothing, or the program
* says where their middle is, two hues go out from a grey.
*   The runs of the chart are the rows, one under another, and its places the
* columns.
*
* HOW TO USE
* ----------
*     struct dj_heat2d heat;
*
*     if (d_heat2d_lay(&heat, &chart, NULL))
*     {
*         d_heat2d_draw(&heat, &scene);
*     }
*
*     d_heat2d_release(&heat);
*
* OPTIONS
* -------
*   dj_heat2d_options, in heat2d_options.h; and the chart's own, in
* chart2d_options.h.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/render/c/heat2d.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  A HEAT MAP
    ----------
    1.  The type
         1.  dj_heat2d
         2.  d_heat2d_color
    2.  Laying it out
         1.  d_heat2d_lay
         2.  d_heat2d_release
         3.  d_heat2d_box
2.  DRAWING IT
    ----------
    1.  All of it
         1.  d_heat2d_draw
*/

#ifndef DJINTERP_C_RENDER_HEAT2D_H
#define DJINTERP_C_RENDER_HEAT2D_H 1

// std
#include <stdbool.h>  // bool
// djinterp
#include "../../../c/djinterp.h"              // framework root
#include "../../../c/util/color/color_rgb.h"  // dj_color_rgba_u8
#include "./affine2d.h"                       // dj_rect2d
#include "./chart2d.h"                        // dj_chart2d
#include "./heat2d_options.h"                 // dj_heat2d_options
#include "./scene2d.h"                        // dj_scene2d
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  A HEAT MAP
//==============================================================================

// 1.1    The type
//------------------------------------------------------------------------------
// 1.1.1
// dj_heat2d
//   struct: a heat map, laid out.
struct dj_heat2d
{
    struct dj_chart2d*       chart;
    struct dj_heat2d_options how;
    double                   least;  // the number of the first colour, and
    double                   most;   // of the last
    double                   middle;
    bool                     two;    // two hues, from the middle out
    bool                     keyed;  // it says what its colours are
    const char**             names;  // the rows'
};

// 1.1.2
/**
 * @brief The colour of a number.
 *
 * @param[in] _heat   the heat map.
 * @param[in] _value  the number.
 * @return it.
 */
struct dj_color_rgba_u8
d_heat2d_color(
    const struct dj_heat2d* _heat,
    double                  _value
);

// 1.2    Laying it out
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief Lays the runs of a chart out as the rows of a heat map, its axes with
 *        them.
 *
 * @param[out]    _out      the heat map, which d_heat2d_release frees.
 * @param[in,out] _chart    the chart, which has the names of its places, and
 *                          outlives it.
 * @param[in]     _options  how it is drawn; NULL for the defaults.
 * @return true, or false without memory; released either way.
 */
bool
d_heat2d_lay(
    struct dj_heat2d*               _out,
    struct dj_chart2d*              _chart,
    const struct dj_heat2d_options* _options
);

// 1.2.2
/**
 * @brief Frees what a heat map holds: the names of its rows, which the axis of
 *        the chart has too.
 *
 * @param[in,out] _heat  the heat map.
 */
void
d_heat2d_release(
    struct dj_heat2d* _heat
);

// 1.2.3
/**
 * @brief The box of a cell.
 *
 * @param[in] _heat   the heat map.
 * @param[in] _run    which row it is in.
 * @param[in] _place  which column.
 * @return it.
 */
struct dj_rect2d
d_heat2d_box(
    const struct dj_heat2d* _heat,
    uint32_t                _run,
    uint32_t                _place
);


//==============================================================================
// 2.  DRAWING IT
//==============================================================================

// 2.1    All of it
//------------------------------------------------------------------------------
// 2.1.1
/**
 * @brief Draws a heat map: its title, the key of its colours, its cells, those
 *        of each run in a group, and the names along its sides.
 *
 * @param[in]     _heat   the heat map.
 * @param[in,out] _scene  the scene.
 */
void
d_heat2d_draw(
    const struct dj_heat2d* _heat,
    struct dj_scene2d*      _scene
);

D_EXTERN_C_END


#endif  // DJINTERP_C_RENDER_HEAT2D_H
