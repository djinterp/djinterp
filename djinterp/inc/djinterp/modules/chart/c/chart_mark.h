/*******************************************************************************
* djinterp [chart]                                                  chart_mark.h
*
* The marks there are for the rows of a chart: dots, lines, areas, boxes, rules
* and words, and two that are of these: cells, which are boxes that stand on
* nothing, and levels, which are rules that do. There are few, for each is many:
* a box is a bar, a part of a stack, a bin, a cell, a span of time, the body of
* a candle, and in a round space a part of a pie; what it is depends on what it
* is drawn by.
*   Where a mark goes along a way depends on what is said of it. Between two
* numbers, where both are said. In the room of a name. Out from 0 to a number,
* where the other way has a room, two ends or nothing. And all along the way,
* where nothing is said: a rule with a y and no x is a line across the plot.
*   A box whose x is a number and whose y has two ends is a bar that lies, from
* 0 to x: a bin on its side. One that is to float at x is told so: its mark does
* not stand.
*
* HOW TO USE
* ----------
*     struct dj_chart_mark bars = d_chart_boxes();
*
*     bars.wide = 0.6;
*     layer = d_chart_add(&chart, &frame, bars);
*
* OPTIONS
* -------
*   The fields of a dj_chart_mark (chart_pen.h).
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/chart/c/chart_mark.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  MARKS
    -----
    1.  At a place
         1.  d_chart_dots
         2.  d_chart_words
    2.  Through the rows
         1.  d_chart_lines
         2.  d_chart_areas
    3.  From here to there
         1.  d_chart_boxes
         2.  d_chart_cells
         3.  d_chart_rules
         4.  d_chart_levels
*/

#ifndef DJINTERP_C_CHART_MARK_H
#define DJINTERP_C_CHART_MARK_H 1

// djinterp
#include "../../../c/djinterp.h"  // framework root
#include "./chart_pen.h"          // dj_chart_mark


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  MARKS
//==============================================================================

// 1.1    At a place
//------------------------------------------------------------------------------
// 1.1.1
/**
 * @brief Dots, or the symbols of a shape, each at its place.
 *
 * @return the mark: x, y; size, shape, colour, opacity.
 */
struct dj_chart_mark
d_chart_dots(void);

// 1.1.2
/**
 * @brief Words, each over its place: over the end of a bar, beside one that
 *        lies, in the middle of a span or a cell.
 *
 * @return the mark: text, x, y; colour, opacity.
 */
struct dj_chart_mark
d_chart_words(void);

// 1.2    Through the rows
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief Lines, each through the rows that belong together, from the first
 *        along the chart to the last.
 *
 * @return the mark: x, y; colour, group, order, width, opacity.
 */
struct dj_chart_mark
d_chart_lines(void);

// 1.2.2
/**
 * @brief Areas, each from one line to another: from y to y2, or from 0 to y.
 *
 * @return the mark: x, y, y2; colour, group, opacity. Along y where x is the
 *         one that is an amount.
 */
struct dj_chart_mark
d_chart_areas(void);

// 1.3    From here to there
//------------------------------------------------------------------------------
// 1.3.1
/**
 * @brief Boxes: bars, stacks, bins, spans, and the parts of a pie.
 *
 * @return the mark: x, x2, y, y2; colour, beside, opacity.
 */
struct dj_chart_mark
d_chart_boxes(void);

// 1.3.2
/**
 * @brief Cells: boxes that have all the room there is about their place, side
 *        by side with no gap, for how much there is of what is in each to be
 *        its colour.
 *
 * @return the mark: x, x2, y, y2; colour, opacity.
 */
struct dj_chart_mark
d_chart_cells(void);

// 1.3.3
/**
 * @brief Rules: a line at each row, from y to y2 or from x to x2, from 0 to its
 *        number, or all across the plot; and from one point to another, where
 *        both have two ends.
 *
 * @return the mark: x, x2, y, y2; colour, width, beside, opacity.
 */
struct dj_chart_mark
d_chart_rules(void);

// 1.3.4
/**
 * @brief Levels: a line across the room of its place, for what is at one height
 *        all along a bar or a box: a target, a middle.
 *
 * @return the mark: x, y; colour, width, beside, opacity.
 */
struct dj_chart_mark
d_chart_levels(void);

D_EXTERN_C_END


#endif  // DJINTERP_C_CHART_MARK_H
