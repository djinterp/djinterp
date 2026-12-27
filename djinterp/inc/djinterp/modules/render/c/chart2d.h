/*******************************************************************************
* djinterp [render]                                                    chart2d.h
*
* Runs of numbers along the same places, and all that is about them in a
* picture: its title and its keys, its axes, and lines at numbers someone asked
* for. What stands among the axes is a kind of chart's own: bars2d.h, lines2d.h,
* dots2d.h, heat2d.h, parts2d.h.
*   The numbers, the names and the words are the program's own, and outlive the
* chart. A number that is missing is not a number, NAN; a run with no place at
* all somewhere says so in there, and a line goes on over that place. What is
* past an end that was chosen for the scale is not drawn: a bar and a line end
* at the plot, and a dot is left out.
*   A number under the end of an axis stands half past it, and so does a dot at
* the end of a line: leave paper about a chart, 20 units as below.
*
* HOW TO USE
* ----------
*     const double          north[4] = { 3.0, 4.5, NAN, 6.0 };
*     const char* const     names[4] = { "Q1", "Q2", "Q3", "Q4" };
*     struct dj_chart2d_run run;
*     struct dj_chart2d     chart;
*     struct dj_bars2d      bars;
*
*     run = d_chart2d_run_of("North", d_look2d_series(&look, 0u), north);
*     d_chart2d_init(&chart, &look, d_rect2d_make(20.0, 20.0, 600.0, 320.0),
*                    NULL);
*     chart.title       = "Sales";
*     chart.runs        = &run;
*     chart.run_count   = 1u;
*     chart.names       = names;
*     chart.place_count = 4u;
*
*     if (d_bars2d_lay(&bars, &chart, NULL))
*     {
*         d_bars2d_draw(&bars, &scene);
*     }
*
*     d_chart2d_release(&chart);
*
* OPTIONS
* -------
*   dj_chart2d_options, in chart2d_options.h.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/render/c/chart2d.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  A CHART
    -------
    1.  What it is of
         1.  dj_chart2d_run
         2.  dj_chart2d_axis
         3.  dj_chart2d_rule
         4.  dj_chart2d
         5.  d_chart2d_run_of
    2.  Its life
         1.  d_chart2d_init
         2.  d_chart2d_release
2.  ITS NUMBERS
    -----------
    1.  Where they begin and end
         1.  d_chart2d_stand
         2.  d_chart2d_reach
         3.  d_chart2d_reach_rules
    2.  In an order
         1.  d_chart2d_rank
    3.  In a few letters
         1.  d_chart2d_format
         2.  d_chart2d_write
         3.  d_chart2d_write_rule
3.  ABOUT ITS MARKS
    ---------------
    1.  The scale
         1.  d_chart2d_chosen
         2.  d_chart2d_measure
    2.  Words and lines
         1.  d_chart2d_head
         2.  d_chart2d_draw_rules
*/

#ifndef DJINTERP_C_RENDER_CHART2D_H
#define DJINTERP_C_RENDER_CHART2D_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // NULL, size_t
// djinterp
#include "../../../c/djinterp.h"                  // framework root
#include "../../../c/text/numeric/number_text.h"  // dj_number_text
#include "./axes2d.h"                             // dj_axes2d
#include "./captions2d.h"                         // dj_key2d_mark
#include "./chart2d_options.h"                    // dj_chart2d_options
#include "./look2d.h"                             // dj_look2d
#include "./scene2d.h"                            // dj_scene2d
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  A CHART
//==============================================================================

// 1.1    What it is of
//------------------------------------------------------------------------------
// 1.1.1
// dj_chart2d_run
//   struct: a run of numbers, one for each place of the chart. What is under
// "found" is written when it is laid out.
struct dj_chart2d_run
{
    const char*                  label;   // terminated; "" for nothing
    struct dj_scene2d_paint      paint;
    const double*                values;  // not a number where one is missing
    const bool*                  there;   // false where the run has no place;
                                          // NULL for one with all of them
    const struct dj_number_text* format;  // how they are written; NULL for as
                                          // the axis has them
    const uint32_t*              refs;    // what the mark at each place is
                                          // called in a scene; NULL for nothing
    uint32_t                     ref;     // what they are together; 0 for
                                          // nothing
    double*                      bases;   // found: where each begins on the
    double*                      tops;    // scale, and where it ends
};

// 1.1.2
// dj_chart2d_axis
//   struct: what is along an axis, whichever way the axis goes.
struct dj_chart2d_axis
{
    const char*           label;   // what it is; "" for nothing
    struct dj_number_text format;  // how its numbers are written
    bool                  whole;   // none of them has a fraction
};

// 1.1.3
// dj_chart2d_rule
//   struct: a line at a number: a target, or a limit.
struct dj_chart2d_rule
{
    const char* label;  // what is written before its number; "" for nothing
    double      value;
    uint32_t    ref;    // what it is called in a scene; 0 for nothing
};

// 1.1.4
// dj_chart2d
//   struct: a chart. Its rows and its words are the program's.
struct dj_chart2d
{
    struct dj_chart2d_options     how;
    struct dj_axes2d              axes;    // with its look, its room, and where
                                           // its marks are
    const char*                   title;   // "" for none
    const char*                   about;   // what is said under it
    struct dj_chart2d_run*        runs;
    uint32_t                      run_count;
    const char* const*            names;   // what each place is called; NULL
                                           // where they are numbers, or are not
                                           // called anything
    const double*                 places;  // the numbers; NULL for one place
                                           // beside another
    uint32_t                      place_count;
    struct dj_chart2d_axis        along;   // what the places are, which is
                                           // written of numbers and not of
                                           // names, and
    struct dj_chart2d_axis        out;     // what the runs' numbers are
    const struct dj_chart2d_rule* rules;
    uint32_t                      rule_count;
    bool                          share;   // found: its numbers are parts of
                                           // all there is at a place
    double*                       room;    // its runs' bases and tops
};

// 1.1.5
/**
 * @brief A run with nothing but its numbers.
 *
 * @param[in] _label   what it is called, terminated.
 * @param[in] _paint   its colour: d_look2d_series, by its place in the data.
 * @param[in] _values  its numbers, one for each place.
 * @return it.
 */
D_STATIC_INLINE
struct dj_chart2d_run
d_chart2d_run_of(
    const char*             _label,
    struct dj_scene2d_paint _paint,
    const double*           _values
)
{
    struct dj_chart2d_run run;  // filled before it is read

    run.label  = _label;
    run.paint  = _paint;
    run.values = _values;
    run.there  = NULL;
    run.format = NULL;
    run.refs   = NULL;
    run.ref    = 0u;
    run.bases  = NULL;
    run.tops   = NULL;

    return run;
}

// 1.2    Its life
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief Begins a chart with nothing in it.
 *
 * @param[out] _out      the chart, which holds no memory.
 * @param[in]  _look     what it looks like, which is copied.
 * @param[in]  _whole    all the room there is for it, with paper about it: half
 *                       of a mark at an end of the plot, and a word over the
 *                       highest, may stand some 12 out of it.
 * @param[in]  _options  what is chosen; NULL for the defaults.
 */
void
d_chart2d_init(
    struct dj_chart2d*               _out,
    const struct dj_look2d*          _look,
    struct dj_rect2d                 _whole,
    const struct dj_chart2d_options* _options
);

// 1.2.2
/**
 * @brief Frees what a chart holds; its rows are the program's.
 *
 * @param[in,out] _chart  the chart.
 */
void
d_chart2d_release(
    struct dj_chart2d* _chart
);


//==============================================================================
// 2.  ITS NUMBERS
//==============================================================================

// 2.1    Where they begin and end
//------------------------------------------------------------------------------
// 2.1.1
/**
 * @brief Says where each number of the runs begins and where it ends: from
 *        nothing, or one on another in their order. A kind of chart does it
 *        when it is laid out.
 *
 * @param[in,out] _chart  the chart.
 * @param[in]     _stack  whether they stand on one another.
 * @return true, or false without memory, the chart as it was.
 */
bool
d_chart2d_stand(
    struct dj_chart2d*    _chart,
    enum dj_chart2d_stack _stack
);

// 2.1.2
/**
 * @brief How far the runs reach, once they stand.
 *
 * @param[in]  _chart  the chart.
 * @param[out] _least  receives the least.
 * @param[out] _most   receives the most; less than the least for no number.
 */
void
d_chart2d_reach(
    const struct dj_chart2d* _chart,
    double*                  _least,
    double*                  _most
);

// 2.1.3
/**
 * @brief Counts the numbers of the rules, for them to be on the scale: a target
 *        nobody sees is no target.
 *
 * @param[in]     _chart  the chart.
 * @param[in,out] _least  the least.
 * @param[in,out] _most   the most.
 */
void
d_chart2d_reach_rules(
    const struct dj_chart2d* _chart,
    double*                  _least,
    double*                  _most
);

// 2.2    In an order
//------------------------------------------------------------------------------
// 2.2.1
/**
 * @brief Finds an order of the places: by what all the runs have there, the
 *        most first, or by their names. The program puts its rows in it.
 *
 * @param[in]  _chart    the chart.
 * @param[in]  _by_name  whether by their names.
 * @param[out] _out      receives a place for each, the first one's first.
 * @return true, or false without memory.
 */
bool
d_chart2d_rank(
    const struct dj_chart2d* _chart,
    bool                     _by_name,
    uint32_t*                _out
);

// 2.3    In a few letters
//------------------------------------------------------------------------------
// 2.3.1
/**
 * @brief How the numbers of a run are written.
 *
 * @param[in] _chart  the chart.
 * @param[in] _run    which run.
 * @return it.
 */
D_STATIC_INLINE
const struct dj_number_text*
d_chart2d_format(
    const struct dj_chart2d* _chart,
    uint32_t                 _run
)
{
    return (_chart->runs[_run].format)
           ? _chart->runs[_run].format
           : &_chart->out.format;
}

// 2.3.2
/**
 * @brief Writes a number in a few letters, as it is beside a mark: three
 *        figures of a large one; where the chart shows parts of all there is,
 *        how many of a hundred.
 *
 * @param[in]  _chart   the chart.
 * @param[in]  _format  how it is written: d_chart2d_format.
 * @param[in]  _value   the number.
 * @param[out] _out     receives the text, terminated.
 * @return its length.
 */
size_t
d_chart2d_write(
    const struct dj_chart2d*     _chart,
    const struct dj_number_text* _format,
    double                       _value,
    char                         _out[D_NUMBER_TEXT_MAX]
);

// 2.3.3
/**
 * @brief Writes the number of a rule, as it is after its name.
 *
 * @param[in]  _chart  the chart.
 * @param[in]  _up     whether its axis goes up the picture.
 * @param[in]  _value  the number.
 * @param[out] _out    receives the text, terminated.
 * @return its length.
 */
size_t
d_chart2d_write_rule(
    const struct dj_chart2d* _chart,
    bool                     _up,
    double                   _value,
    char                     _out[D_NUMBER_TEXT_MAX]
);


//==============================================================================
// 3.  ABOUT ITS MARKS
//==============================================================================

// 3.1    The scale
//------------------------------------------------------------------------------
// 3.1.1
/**
 * @brief Says which ends of its scale are chosen. One that is no number is not,
 *        and neither is where the first is not less than the second.
 *
 * @param[in]  _chart  the chart.
 * @param[out] _from   receives where it begins; not a number for where a person
 *                     would begin it.
 * @param[out] _to     receives where it ends; the same.
 */
void
d_chart2d_chosen(
    const struct dj_chart2d* _chart,
    double*                  _from,
    double*                  _to
);

// 3.1.2
/**
 * @brief Gives an axis the numbers of the runs, on a scale a person would count
 *        by.
 *
 * @param[in,out] _chart  the chart.
 * @param[in,out] _axis   one of the chart's two axes.
 * @param[in]     _least  the least number there is.
 * @param[in]     _most   the most.
 * @param[in]     _zero   whether 0 is on it.
 * @param[in]     _room   how many ticks it has room for.
 */
void
d_chart2d_measure(
    struct dj_chart2d* _chart,
    struct dj_axis2d*  _axis,
    double             _least,
    double             _most,
    bool               _zero,
    double             _room
);

// 3.2    Words and lines
//------------------------------------------------------------------------------
// 3.2.1
/**
 * @brief Draws the title of a chart, what is said under it, and the keys of its
 *        runs.
 *
 * @param[in]     _chart  the chart.
 * @param[in]     _keyed  whether there are keys.
 * @param[in]     _mark   what is drawn beside their words.
 * @param[in,out] _scene  the scene; NULL to measure them alone.
 * @return how high they are.
 */
double
d_chart2d_head(
    const struct dj_chart2d* _chart,
    bool                     _keyed,
    enum dj_key2d_mark       _mark,
    struct dj_scene2d*       _scene
);

// 3.2.2
/**
 * @brief Draws the rules whose numbers are on an axis.
 *
 * @param[in]     _chart  the chart.
 * @param[in]     _up     whether their numbers go up the picture.
 * @param[in,out] _scene  the scene.
 */
void
d_chart2d_draw_rules(
    const struct dj_chart2d* _chart,
    bool                     _up,
    struct dj_scene2d*       _scene
);

D_EXTERN_C_END


#endif  // DJINTERP_C_RENDER_CHART2D_H
