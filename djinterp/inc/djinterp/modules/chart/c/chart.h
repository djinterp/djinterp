/*******************************************************************************
* djinterp [chart]                                                       chart.h
*
* A chart of any data: what is shown, by which columns of a table each thing is
* placed, coloured and sized, on which scales, in what space, and in how many
* panels; and what is drawn of it.
*   It is not a list of kinds of chart. A chart is one or more layers, each the
* rows of a table drawn as a mark; bars, lines and a pie are what comes of what
* a program says of them. What it does not say is found from the data: the
* scales, their ends and ticks, what the axes are called, which keys there are.
*   Every part of it is a value that a program may fill in itself: a step that
* makes a table of another (chart_step.h), a measure of a scale (chart_scale.h),
* a space (chart_space.h), a mark (chart_mark.h).
*   What a chart is told it keeps, but for the tables, which outlive it.
*
* HOW TO USE
* ----------
*     struct dj_chart chart;
*
*     d_chart_init(&chart);
*     d_chart_title(&chart, "Sales", "by region, 2026");
*
*     struct dj_chart_layer* bars = d_chart_add(&chart, &sales,
*                                               d_chart_boxes());
*
*     d_chart_bind(bars, D_CHART_X, "region");
*     d_chart_bind(bars, D_CHART_Y, "units");
*     d_chart_bind(bars, D_CHART_COLOR, "year");
*     d_chart_bind(bars, D_CHART_BESIDE, "year");
*
*     if (!d_chart_picture(&chart, &scene))
*     {
*         fprintf(stderr, "%s\n", chart.fault.text);
*     }
*
*     d_chart_release(&chart);
*
*   The same rows as a pie: a stack all along x, in a round space.
*
*     d_chart_step(parts, d_chart_stacked("units", "region",
*                                         D_CHART_STACK_SHARE));
*     d_chart_bind(parts, D_CHART_Y, "units_from");
*     d_chart_bind(parts, D_CHART_Y2, "units_to");
*     d_chart_bind(parts, D_CHART_COLOR, "region");
*     chart.options.space = d_chart_round(D_CHART_WAY_Y);
*
* OPTIONS
* -------
*   A dj_chart's options (chart_options.h). Its scales, by d_chart_scale: their
* measures, ends, ticks and words (chart_scale.h). A layer's mark (chart_pen.h).
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/chart/c/chart.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  WHAT A CHART IS
    ---------------
    1.  Its layers
         1.  dj_chart_bind_one
         2.  D_CHART_STEPS
         3.  dj_chart_layer
    2.  It
         1.  dj_chart
2.  SAYING WHAT IT IS
    -----------------
    1.  Its life
         1.  d_chart_init
         2.  d_chart_release
    2.  What it says
         1.  d_chart_title
         2.  d_chart_panels
         3.  d_chart_scale
         4.  d_chart_label
    3.  What is in it
         1.  d_chart_add
         2.  d_chart_step
    4.  What its rows are drawn by
         1.  d_chart_bind
         2.  d_chart_bind_number
         3.  d_chart_bind_text
         4.  d_chart_bind_color
3.  DRAWING IT
    ----------
    1.  In a scene
         1.  d_chart_draw
         2.  d_chart_picture
4.  ASKING IT
    ---------
    1.  What is where
         1.  dj_chart_at
         2.  d_chart_pick
         3.  d_chart_rows
         4.  d_chart_panel_count
         5.  d_chart_plot
         6.  d_chart_place
         7.  d_chart_find
*/

#ifndef DJINTERP_C_CHART_H
#define DJINTERP_C_CHART_H 1

// std
#include <stdbool.h>  // bool
// djinterp
#include "../../../c/djinterp.h"          // framework root
#include "../../../c/text/text_intern.h"  // dj_text_intern
#include "../../render/c/affine2d.h"      // dj_point2d
#include "../../render/c/scene2d.h"       // dj_scene2d
#include "./chart_fault.h"                // dj_chart_fault
#include "./chart_frame.h"                // dj_chart_frame
#include "./chart_mark.h"                 // the marks there are
#include "./chart_options.h"              // dj_chart_options
#include "./chart_pen.h"                  // dj_chart_mark
#include "./chart_scale.h"                // dj_chart_scale
#include "./chart_step.h"                 // dj_chart_step
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  WHAT A CHART IS
//==============================================================================

// 1.1    Its layers
//------------------------------------------------------------------------------
// 1.1.1
// dj_chart_bind_one
//   struct: what a program said a channel is by.
struct dj_chart_bind_one
{
    enum dj_chart_bind_kind kind;
    const char*             text;    // the column, or the name or text that is
                                     // the same in every row
    double                  number;  // the number that is
    struct dj_color_rgba_u8 color;   // the colour
};

// 1.1.2
// D_CHART_STEPS
//   constant: how many steps a layer has at the most.
#define D_CHART_STEPS 8u

// 1.1.3
// dj_chart_layer
//   struct: a layer: the rows of a table, what is done to them first, and what
// they are drawn as and by.
struct dj_chart_layer
{
    const struct dj_chart_frame* frame;
    struct dj_chart_mark         mark;
    struct dj_chart_step         steps[D_CHART_STEPS];
    uint32_t                     step_count;
    struct dj_chart_bind_one     binds[D_CHART_CHANNELS];
    struct dj_text_intern*       words;  // what it was told
    bool                         lost;   // some of that is not there, for want
                                         // of memory
};

// 1.2    It
//------------------------------------------------------------------------------
// 1.2.1
struct dj_chart_laid;

// dj_chart
//   struct: a chart. Its options, its scales and a layer's mark are a program's
// to set as fields, and the rest by the functions here.
struct dj_chart
{
    struct dj_chart_options options;
    struct dj_chart_scale   scales[D_CHART_SCALES];
    struct dj_chart_layer** layers;   // the first is drawn first
    uint32_t                count;
    uint32_t                room;
    const char*             title;    // "" for none
    const char*             about;    // what is said under it
    const char*             columns;  // the column its panels are side by side
                                      // by; NULL for none
    const char*             rows;     // the one they are over one another by
    struct dj_text_intern*  words;    // what it was told
    struct dj_chart_laid*   laid;     // what was found when it was drawn last
    struct dj_chart_fault   fault;    // why it could not be drawn last
    struct dj_chart_layer   spare;    // given for a layer that is lost
    bool                    lost;
};


//==============================================================================
// 2.  SAYING WHAT IT IS
//==============================================================================

// 2.1    Its life
//------------------------------------------------------------------------------
// 2.1.1
/**
 * @brief Begins with nothing in it, and no memory.
 *
 * @param[out] _chart  the chart.
 */
void
d_chart_init(
    struct dj_chart* _chart
);

// 2.1.2
/**
 * @brief Frees a chart's memory, and leaves it with nothing in it.
 *
 * @param[in,out] _chart  the chart.
 */
void
d_chart_release(
    struct dj_chart* _chart
);

// 2.2    What it says
//------------------------------------------------------------------------------
// 2.2.1
/**
 * @brief Says what a chart is called.
 *
 * @param[in,out] _chart  the chart.
 * @param[in]     _title  its title, UTF-8; "" for none.
 * @param[in]     _about  what is said under that; "" for nothing.
 */
void
d_chart_title(
    struct dj_chart* _chart,
    const char*      _title,
    const char*      _about
);

// 2.2.2
/**
 * @brief Parts a chart into panels, one for each name of a column, or for each
 *        of one by each of another. A layer whose table has not got the column
 *        is in all of them.
 *
 * @param[in,out] _chart    the chart.
 * @param[in]     _columns  the column whose names are side by side, and go on
 *                          in the next row where there are more than fit; NULL
 *                          for none.
 * @param[in]     _rows     the one whose names are over one another; NULL for
 *                          none.
 */
void
d_chart_panels(
    struct dj_chart* _chart,
    const char*      _columns,
    const char*      _rows
);

// 2.2.3
/**
 * @brief The scale of a channel, to say what is wanted of it.
 *
 * @param[in,out] _chart    the chart.
 * @param[in]     _channel  the channel.
 * @return it; x's for a channel that is on none.
 */
struct dj_chart_scale*
d_chart_scale(
    struct dj_chart*      _chart,
    enum dj_chart_channel _channel
);

// 2.2.4
/**
 * @brief Says what a scale is called: beside its axis, or before its keys.
 *
 * @param[in,out] _chart    the chart.
 * @param[in]     _channel  one of its channels.
 * @param[in]     _label    what, with its unit; "" for nothing, and NULL for
 *                          what its column is called.
 */
void
d_chart_label(
    struct dj_chart*      _chart,
    enum dj_chart_channel _channel,
    const char*           _label
);

// 2.3    What is in it
//------------------------------------------------------------------------------
// 2.3.1
/**
 * @brief Adds a layer over those there are.
 *
 * @param[in,out] _chart  the chart.
 * @param[in]     _frame  its table, which outlives the chart.
 * @param[in]     _mark   what each of its rows is drawn as.
 * @return it, for what its rows are drawn by to be said; good as long as the
 *         chart. Without memory one that is not drawn, and the chart says so
 *         when it is.
 */
struct dj_chart_layer*
d_chart_add(
    struct dj_chart*             _chart,
    const struct dj_chart_frame* _frame,
    struct dj_chart_mark         _mark
);

// 2.3.2
/**
 * @brief Does a step to a layer's table before it is drawn, after those there
 *        are.
 *
 * @param[in,out] _layer  the layer.
 * @param[in]     _step   the step.
 */
void
d_chart_step(
    struct dj_chart_layer* _layer,
    struct dj_chart_step   _step
);

// 2.4    What its rows are drawn by
//------------------------------------------------------------------------------
// 2.4.1
/**
 * @brief Says which column a channel of a layer is by.
 *
 * @param[in,out] _layer    the layer.
 * @param[in]     _channel  the channel.
 * @param[in]     _column   the column, of the table as its steps leave it; NULL
 *                          for none.
 */
void
d_chart_bind(
    struct dj_chart_layer* _layer,
    enum dj_chart_channel  _channel,
    const char*            _column
);

// 2.4.2
/**
 * @brief Says what number a channel has in every row of a layer.
 *
 * @param[in,out] _layer    the layer.
 * @param[in]     _channel  the channel.
 * @param[in]     _number   the number, as the data has them; but a size, a
 *                          width and an opacity as it is drawn.
 */
void
d_chart_bind_number(
    struct dj_chart_layer* _layer,
    enum dj_chart_channel  _channel,
    double                 _number
);

// 2.4.3
/**
 * @brief Says what name a channel has in every row of a layer, or what is
 *        written there.
 *
 * @param[in,out] _layer    the layer.
 * @param[in]     _channel  the channel.
 * @param[in]     _text     the name, or the text.
 */
void
d_chart_bind_text(
    struct dj_chart_layer* _layer,
    enum dj_chart_channel  _channel,
    const char*            _text
);

// 2.4.4
/**
 * @brief Says what colour a layer is.
 *
 * @param[in,out] _layer  the layer.
 * @param[in]     _color  the colour.
 */
void
d_chart_bind_color(
    struct dj_chart_layer*  _layer,
    struct dj_color_rgba_u8 _color
);


//==============================================================================
// 3.  DRAWING IT
//==============================================================================

// 3.1    In a scene
//------------------------------------------------------------------------------
// 3.1.1
/**
 * @brief Draws a chart in a scene, in the group that is open there.
 *
 * @param[in,out] _chart  the chart.
 * @param[in,out] _scene  the scene.
 * @return true, or false where something it is told can not be, or without
 *         memory: its fault says which, and the scene is as it was. Where that
 *         runs out in the drawing the scene says so itself, as it does of
 *         anything drawn in it (d_scene2d_finish).
 */
bool
d_chart_draw(
    struct dj_chart*   _chart,
    struct dj_scene2d* _scene
);

// 3.1.2
/**
 * @brief Makes a scene that is a chart and nothing else: its size, its paper
 *        with a margin, its font and what it is called with it.
 *
 * @param[in,out] _chart  the chart.
 * @param[in,out] _scene  the scene, which is cleared first.
 * @return true, or false where it could not be drawn, and the scene empty but
 *         for its paper.
 */
bool
d_chart_picture(
    struct dj_chart*   _chart,
    struct dj_scene2d* _scene
);


//==============================================================================
// 4.  ASKING IT
//==============================================================================

// 4.1    What is where
//------------------------------------------------------------------------------
// 4.1.1
// dj_chart_at
//   struct: a place in a chart, as its data has it.
struct dj_chart_at
{
    uint32_t panel;  // which, from 0, side by side first
    double   x;      // the number that is there, or which name of the scale
    double   y;
};

// 4.1.2
/**
 * @brief Which row of which layer a thing in the scene is.
 *
 * @param[in]  _chart  the chart, drawn.
 * @param[in]  _ref    what the thing is called there.
 * @param[out] _layer  which layer.
 * @param[out] _row    which row of d_chart_rows.
 * @return false for a thing that is none of the chart's.
 */
bool
d_chart_pick(
    const struct dj_chart* _chart,
    uint32_t               _ref,
    uint32_t*              _layer,
    uint32_t*              _row
);

// 4.1.3
/**
 * @brief The rows of a layer as they were drawn: its table, or what its steps
 *        made of it.
 *
 * @param[in] _chart  the chart.
 * @param[in] _layer  which layer.
 * @return them, until the chart is drawn again; NULL for no such layer, or a
 *         chart that is not drawn.
 */
const struct dj_chart_frame*
d_chart_rows(
    const struct dj_chart* _chart,
    uint32_t               _layer
);

// 4.1.4
/**
 * @brief How many panels a chart has.
 *
 * @param[in] _chart  the chart.
 * @return it; 0 for one that is not drawn.
 */
uint32_t
d_chart_panel_count(
    const struct dj_chart* _chart
);

// 4.1.5
/**
 * @brief Where the plot of a panel is.
 *
 * @param[in] _chart  the chart.
 * @param[in] _panel  which, from 0.
 * @return it, in the scene; none for no such panel.
 */
struct dj_rect2d
d_chart_plot(
    const struct dj_chart* _chart,
    uint32_t               _panel
);

// 4.1.6
/**
 * @brief Where a place in the data is in the scene.
 *
 * @param[in]  _chart  the chart, drawn.
 * @param[in]  _at     the place.
 * @param[out] _out    receives where it is.
 * @return false for one that has no place.
 */
bool
d_chart_place(
    const struct dj_chart* _chart,
    struct dj_chart_at     _at,
    struct dj_point2d*     _out
);

// 4.1.7
/**
 * @brief What place in the data a place in the scene is.
 *
 * @param[in]  _chart  the chart, drawn.
 * @param[in]  _place  where, in the scene.
 * @param[out] _out    receives what is there.
 * @return false for one in no plot, or in a space that can not say.
 */
bool
d_chart_find(
    const struct dj_chart* _chart,
    struct dj_point2d      _place,
    struct dj_chart_at*    _out
);

D_EXTERN_C_END


#endif  // DJINTERP_C_CHART_H
