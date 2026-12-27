/*******************************************************************************
* djinterp [chart]                                                   chart_lay.h
*
* What a chart is found to be before it is drawn: the table each layer shows,
* which column each channel is, which names and numbers are on each scale, which
* rows are in which panel, and which of them belong together.
*   Not the program's: chart.h is.
*
* HOW TO USE
* ----------
*   Include it.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /src/djinterp/modules/chart/c/chart_lay.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  WHAT IS FOUND
    -------------
    1.  The types
         1.  dj_internal_chart_rows
         2.  dj_internal_chart_ticks
         3.  dj_internal_chart_panel
         4.  dj_chart_laid
    2.  Finding it
         1.  d_internal_chart_word
    3.  Where it stands
         1.  d_internal_chart_pen
    4.  What is on each scale
         1.  d_internal_chart_in
2.  ALL OF IT
    ---------
    1.  Its life
         1.  d_internal_chart_forget
         2.  d_internal_chart_lay
    2.  Asking it
         1.  d_internal_chart_row_of
         2.  d_internal_chart_rows_of
         3.  d_internal_chart_panels_of
         4.  d_internal_chart_plot_of
         5.  d_internal_chart_place_of
         6.  d_internal_chart_at_of
*/

#ifndef DJINTERP_C_CHART_LAY_H
#define DJINTERP_C_CHART_LAY_H 1

// std
#include <stdbool.h>  // bool
// djinterp
#include "../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../inc/djinterp/c/text/text_intern.h"  // dj_text_intern
#include "../../../../../inc/djinterp/modules/chart/c/chart.h"  // dj_chart
#include "../../../../../inc/djinterp/modules/chart/c/chart_fault.h"  // dj_chart_fault
#include "../../../../../inc/djinterp/modules/chart/c/chart_frame.h"  // dj_chart_frame
#include "../../../../../inc/djinterp/modules/chart/c/chart_groups.h"  // dj_chart_groups
#include "../../../../../inc/djinterp/modules/chart/c/chart_pen.h"  // dj_chart_pen
#include "../../../../../inc/djinterp/modules/chart/c/chart_scale.h"  // dj_chart_scale
#include "../../../../../inc/djinterp/modules/chart/c/chart_space.h"  // dj_chart_axis
#include "../../../../../inc/djinterp/modules/render/c/affine2d.h"  // dj_rect2d
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  WHAT IS FOUND
//==============================================================================

// 1.1    The types
//------------------------------------------------------------------------------
// 1.1.1
// dj_internal_chart_rows
//   struct: a layer, its data found.
struct dj_internal_chart_rows
{
    struct dj_chart_frame        made;           // what its steps made; nothing
                                                 // where it has none
    const struct dj_chart_frame* frame;          // the rows there are to draw
    struct dj_chart_bound        bound[D_CHART_CHANNELS];
    // the names in each row, where a channel is by names
    uint32_t*                    places[D_CHART_CHANNELS];
    uint32_t*                    split[2];       // the panel each row is in,
                                                 // across and down; NULL for
                                                 // all
    struct dj_chart_groups       runs;           // the rows that are drawn
                                                 // together
    int                          amount;         // the way it stands along
    double                       nearest[2][2];  // along each way, the two
                                                 // places that are nearest one
                                                 // another
    uint32_t                     first;          // what its first row is called
};

// 1.1.2
// dj_internal_chart_ticks
//   struct: what is along one way of a panel.
struct dj_internal_chart_ticks
{
    double*      values;
    double*      parts;
    const char** words;
    uint32_t     count;
    uint32_t     room;
};

// 1.1.3
// dj_internal_chart_panel
//   struct: a panel.
struct dj_internal_chart_panel
{
    uint32_t                       split[2];   // which name across, and down
    uint32_t                       at[2];      // where in the grid it is
    const char*                    title;
    struct dj_chart_scale          scales[2];  // x and y
    uint32_t*                      rooms[2];   // which names have a room there
    uint32_t*                      order[2];
    struct dj_internal_chart_ticks ticks[2];
    struct dj_chart_axis           axes[2];
    struct dj_rect2d               whole;
    struct dj_rect2d               plot;
};

// 1.1.4
// dj_chart_laid
//   struct: all of it.
struct dj_chart_laid
{
    struct dj_internal_chart_rows*  layers;
    uint32_t                        layer_count;
    struct dj_internal_chart_panel* panels;
    uint32_t                        panel_count;
    uint32_t                        grid[2];    // how many side by side, and
                                                // how many over one another
    struct dj_text_intern*          splits[2];  // the names the panels are by
    struct dj_chart_space           space;      // the chart's, as it is drawn
    double                          turned;     // how far round it the first
                                                // name is
    struct dj_chart_scale           scales[D_CHART_SCALES];
    struct dj_text_intern*          names[D_CHART_SCALES];
    uint32_t*                       beside[2];  // rooms and order of what is
                                                // side by side
    struct dj_text_intern*          words;      // what is written
    bool                            lost;       // some of that is not there,
                                                // for want of memory
};

// 1.2    Finding it
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief Keeps a word that is to be written.
 *
 * @param[in,out] _laid  what is found.
 * @param[in]     _word  the word, terminated.
 * @return it, as long as what is found is; "" without memory, which is then
 *         said.
 */
const char*
d_internal_chart_word(
    struct dj_chart_laid* _laid,
    const char*           _word
);

// 1.3    Where it stands
//------------------------------------------------------------------------------
// 1.3.1
/**
 * @brief A pen for a layer, for what does not go by the panel.
 *
 * @param[in] _chart  the chart.
 * @param[in] _laid   what is found.
 * @param[in] _layer  which layer.
 * @return it.
 */
struct dj_chart_pen
d_internal_chart_pen(
    const struct dj_chart*      _chart,
    const struct dj_chart_laid* _laid,
    uint32_t                    _layer
);

// 1.4    What is on each scale
//------------------------------------------------------------------------------
// 1.4.1
/**
 * @brief Whether some rows that are drawn together are in a panel.
 *
 * @param[in] _layer  their layer.
 * @param[in] _row    one of them.
 * @param[in] _panel  the panel.
 * @return true if so.
 */
bool
d_internal_chart_in(
    const struct dj_internal_chart_rows*  _layer,
    uint32_t                              _row,
    const struct dj_internal_chart_panel* _panel
);


//==============================================================================
// 2.  ALL OF IT
//==============================================================================

// 2.1    Its life
//------------------------------------------------------------------------------
// 2.1.1
/**
 * @brief Frees what was found.
 *
 * @param[in,out] _laid  what was found; may be NULL.
 */
void
d_internal_chart_forget(
    struct dj_chart_laid* _laid
);

// 2.1.2
/**
 * @brief Finds everything of a chart that its data says.
 *
 * @param[in]     _chart  the chart.
 * @param[in,out] _fault  receives why, where it could not be done; may be NULL.
 * @return it, for d_internal_chart_forget; NULL where something it is told can
 *         not be, and why.
 */
struct dj_chart_laid*
d_internal_chart_lay(
    const struct dj_chart* _chart,
    struct dj_chart_fault* _fault
);

// 2.2    Asking it
//------------------------------------------------------------------------------
// 2.2.1
/**
 * @brief Which row of which layer a thing in the scene is.
 *
 * @param[in]  _laid   what is found.
 * @param[in]  _ref    what it is called there.
 * @param[out] _layer  which layer.
 * @param[out] _row    which row.
 * @return false for none.
 */
bool
d_internal_chart_row_of(
    const struct dj_chart_laid* _laid,
    uint32_t                    _ref,
    uint32_t*                   _layer,
    uint32_t*                   _row
);

// 2.2.2
/**
 * @brief The rows of a layer.
 *
 * @param[in] _laid   what is found.
 * @param[in] _layer  which layer.
 * @return them.
 */
const struct dj_chart_frame*
d_internal_chart_rows_of(
    const struct dj_chart_laid* _laid,
    uint32_t                    _layer
);

// 2.2.3
/**
 * @brief How many panels there are.
 *
 * @param[in] _laid  what is found.
 * @return it.
 */
uint32_t
d_internal_chart_panels_of(
    const struct dj_chart_laid* _laid
);

// 2.2.4
/**
 * @brief Where the plot of a panel is.
 *
 * @param[in] _laid   what is found.
 * @param[in] _panel  which.
 * @return it.
 */
struct dj_rect2d
d_internal_chart_plot_of(
    const struct dj_chart_laid* _laid,
    uint32_t                    _panel
);

// 2.2.5
/**
 * @brief Where a place in the data is.
 *
 * @param[in]  _laid  what is found.
 * @param[in]  _at    the place.
 * @param[out] _out   receives where it is.
 * @return false for one that has no place.
 */
bool
d_internal_chart_place_of(
    const struct dj_chart_laid* _laid,
    struct dj_chart_at          _at,
    struct dj_point2d*          _out
);

// 2.2.6
/**
 * @brief What place in the data a place in the scene is.
 *
 * @param[in]  _laid   what is found.
 * @param[in]  _place  where.
 * @param[out] _out    receives what is there.
 * @return false for one in no plot.
 */
bool
d_internal_chart_at_of(
    const struct dj_chart_laid* _laid,
    struct dj_point2d           _place,
    struct dj_chart_at*         _out
);

D_EXTERN_C_END


#endif  // DJINTERP_C_CHART_LAY_H
