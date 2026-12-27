/*******************************************************************************
* djinterp [render]                                                     axes2d.h
*
* The two axes about a picture of numbers: what is written along each, how that
* fits, and where the marks go between them.
*   An axis is a scale (scale2d.h) with words: numbers all written in one way,
* thousands as K where they are large; or names, which stand side by side where
* there is room, in two lines or aslant where there is not, or some of them left
* out where a reader knows what is between, as with days.
*   The words are measured first, and what they leave is the plot. Its scales
* then say where every mark goes; what is behind the marks is drawn before them,
* and what is before them after.
*
* HOW TO USE
* ----------
*     struct dj_axes2d axes;
*
*     d_axes2d_init(&axes, &look, d_rect2d_make(0.0, 0.0, 640.0, 400.0));
*     d_axis2d_names(&axes.x, months, 12u, false, &axes);
*     d_axis2d_numbers(&axes.y, d_scale2d_linear(0.0, most, 6u, true), &axes);
*     axes.y.label = "Sales";
*     d_axes2d_lay(&axes, 0.0, 0.0);
*     d_axes2d_draw_behind(&axes, scene);
*
*     for (uint32_t at = 0u; at < 12u; ++at)
*     {
*         const double x = d_scale2d_place(&axes.x.scale, (double)at);
*         const double y = d_scale2d_place(&axes.y.scale, sales[at]);
*
*         d_scene2d_rect(scene, x - 9.0, y, 18.0, axes.plot.y1 - y, 3.0)->fill =
*             d_scene2d_paint_solid(d_palette2d_series(&look.palette, 0u), 0u);
*     }
*
*     d_axes2d_draw_before(&axes, scene);
*
* OPTIONS
* -------
*   A dj_axis2d's fields, set once its scale is: how its numbers are written,
* its label, whether lines go across at its numbers. And a dj_axes2d's past, set
* before the axes are laid: how far a number under the plot may stand out of the
* room there is, where there is paper about it.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/render/c/axes2d.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  AXES
    ----
    1.  The types
         1.  dj_axis2d
         2.  dj_axes2d
    2.  Making them
         1.  d_axes2d_init
    3.  What is along one
         1.  d_axis2d_write
         2.  d_axis2d_numbers
         3.  d_axis2d_percent
         4.  d_axis2d_in_full
         5.  d_axis2d_names
         6.  d_axis2d_ticks
2.  THEIR ROOM
    ----------
    1.  Where the plot is
         1.  d_axes2d_left
         2.  d_axes2d_lay
3.  DRAWING THEM
    ------------
    1.  Behind the marks
         1.  d_axes2d_draw_behind
    2.  Before the marks
         1.  d_axes2d_draw_before
    3.  At a number
         1.  d_axes2d_draw_rule
*/

#ifndef DJINTERP_C_RENDER_AXES2D_H
#define DJINTERP_C_RENDER_AXES2D_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../../../c/djinterp.h"                  // framework root
#include "../../../c/text/numeric/number_text.h"  // dj_number_text
#include "./affine2d.h"                           // dj_rect2d
#include "./look2d.h"                             // dj_look2d
#include "./scale2d.h"                            // dj_scale2d
#include "./scene2d.h"                            // dj_scene2d
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  AXES
//==============================================================================

// 1.1    The types
//------------------------------------------------------------------------------
// 1.1.1
// dj_axis2d
//   struct: a scale with what is written along it.
struct dj_axis2d
{
    struct dj_scale2d     scale;    // where everything along it is
    struct dj_number_text format;   // how its numbers are written; their
                                    // decimals are the scale's
    const char*           label;    // what it is of; "" for nothing
    const char* const*    names;    // a band's, or what is written at ticks of
                                    // a program's own
    const double*         ticks;    // those, as parts of the way; NULL where
                                    // the scale has its own
    uint32_t              count;    // how many of them
    double                ground;   // where the marks stand, for the same
    double                divide;   // what its numbers are counted in, and
    const char*           suffix;   // what says so
    bool                  shown;    // there are words along it
    bool                  ruled;    // a line goes across at each number
    bool                  skips;    // a band's names may be left out
    bool                  slanted;  // they are written aslant
    bool                  folded;   // they are in two lines
    uint32_t              every;    // which of its words are written
    double                widest;   // the widest of them
    uint32_t              ref;      // what the group of its words is called
};

// 1.1.2
// dj_axes2d
//   struct: two axes about a plot. What they are given to write outlives them.
struct dj_axes2d
{
    struct dj_look2d       look;
    struct dj_number_large large;  // the words for a large number
    struct dj_rect2d       whole;  // all there is for the picture
    double                 past;   // how far out of it a number under the plot
                                   // may stand at an end; 0, not at all
    struct dj_rect2d       plot;   // where its marks go
    struct dj_axis2d       x;      // across
    struct dj_axis2d       y;      // up; or down, for names
};

// 1.2    Making them
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief Begins with two axes that have nothing along them.
 *
 * @param[out] _axes   the axes, which hold no memory.
 * @param[in]  _look   what they look like, which is copied.
 * @param[in]  _whole  all the room there is for the picture.
 */
void
d_axes2d_init(
    struct dj_axes2d*       _axes,
    const struct dj_look2d* _look,
    struct dj_rect2d        _whole
);

// 1.3    What is along one
//------------------------------------------------------------------------------
// 1.3.1
/**
 * @brief Writes the number at one of an axis's ticks. A band's names are
 *        written whole, and not by this.
 *
 * @param[in]  _axis  the axis.
 * @param[in]  _tick  which.
 * @param[in]  _axes  the axes it is one of.
 * @param[out] _out   receives the text, terminated.
 * @return its length.
 */
size_t
d_axis2d_write(
    const struct dj_axis2d* _axis,
    uint32_t                _tick,
    const struct dj_axes2d* _axes,
    char                    _out[D_NUMBER_TEXT_MAX]
);

// 1.3.2
/**
 * @brief Gives an axis numbers to stand along it.
 *
 * @param[in,out] _axis   the axis.
 * @param[in]     _scale  where they are: d_scale2d_linear, which begins and
 *                        ends where a person would, or d_scale2d_log.
 * @param[in]     _axes   the axes it is one of.
 */
void
d_axis2d_numbers(
    struct dj_axis2d*       _axis,
    struct dj_scale2d       _scale,
    const struct dj_axes2d* _axes
);

// 1.3.3
/**
 * @brief Writes the numbers of an axis as parts of a hundred: 0.25 as 25%.
 *
 * @param[in,out] _axis  the axis.
 * @param[in]     _axes  the axes it is one of.
 */
void
d_axis2d_percent(
    struct dj_axis2d*       _axis,
    const struct dj_axes2d* _axes
);

// 1.3.4
/**
 * @brief Writes the numbers of an axis in full, for years and the like, which
 *        nobody counts in thousands.
 *
 * @param[in,out] _axis  the axis.
 * @param[in]     _axes  the axes it is one of.
 */
void
d_axis2d_in_full(
    struct dj_axis2d*       _axis,
    const struct dj_axes2d* _axes
);

// 1.3.5
/**
 * @brief Gives an axis a row of names, each with as much room as the next.
 *
 * @param[in,out] _axis   the axis.
 * @param[in]     _names  the names, terminated, which outlive the axis; NULL
 *                        for places that have none, and nothing is written.
 * @param[in]     _count  how many.
 * @param[in]     _skips  whether some may be left out where there is no room,
 *                        as for days.
 * @param[in]     _axes   the axes it is one of.
 */
void
d_axis2d_names(
    struct dj_axis2d*       _axis,
    const char* const*      _names,
    uint32_t                _count,
    bool                    _skips,
    const struct dj_axes2d* _axes
);

// 1.3.6
/**
 * @brief Gives an axis ticks where a program says, and what is written at each:
 *        dates, or the numbers of a scale of its own. A value of the axis is
 *        then a part of its way, from 0 to 1.
 *
 * @param[in,out] _axis    the axis.
 * @param[in]     _parts   where they are, as parts of the way, the least first,
 *                         which outlive the axis.
 * @param[in]     _words   what is written at each, terminated, which outlive
 *                         the axis; NULL for nothing, and lines alone.
 * @param[in]     _count   how many.
 * @param[in]     _ground  which part of the way the marks stand at; not a
 *                         number for no line there.
 * @param[in]     _axes    the axes it is one of.
 */
void
d_axis2d_ticks(
    struct dj_axis2d*       _axis,
    const double*           _parts,
    const char* const*      _words,
    uint32_t                _count,
    double                  _ground,
    const struct dj_axes2d* _axes
);


//==============================================================================
// 2.  THEIR ROOM
//==============================================================================

// 2.1    Where the plot is
//------------------------------------------------------------------------------
// 2.1.1
/**
 * @brief How wide the words left of a plot are.
 *
 * @param[in] _axes  the axes.
 * @return it, with the paper between them and the plot; 0 for none.
 */
double
d_axes2d_left(
    const struct dj_axes2d* _axes
);

// 2.1.2
/**
 * @brief Says where the plot is, between the words about it, and where each
 *        scale begins and ends in it.
 *
 * @param[in,out] _axes   the axes.
 * @param[in]     _head   how high what is over it is, its title and its keys.
 * @param[in]     _right  what is kept free at the right.
 */
void
d_axes2d_lay(
    struct dj_axes2d* _axes,
    double            _head,
    double            _right
);


//==============================================================================
// 3.  DRAWING THEM
//==============================================================================

// 3.1    Behind the marks
//------------------------------------------------------------------------------
// 3.1.1
/**
 * @brief Draws what is behind the marks: a line across at each number of an
 *        axis that is ruled.
 *
 * @param[in]     _axes   the axes.
 * @param[in,out] _scene  the scene.
 */
void
d_axes2d_draw_behind(
    const struct dj_axes2d* _axes,
    struct dj_scene2d*      _scene
);

// 3.2    Before the marks
//------------------------------------------------------------------------------
// 3.2.1
/**
 * @brief Draws what is before the marks: the line they stand on, and the words
 *        of both axes, those of each in a group.
 *
 * @param[in]     _axes   the axes.
 * @param[in,out] _scene  the scene.
 */
void
d_axes2d_draw_before(
    const struct dj_axes2d* _axes,
    struct dj_scene2d*      _scene
);

// 3.3    At a number
//------------------------------------------------------------------------------
// 3.3.1
/**
 * @brief Draws a line at a number of an axis, for a target or a limit, and its
 *        name over its end, on a little paper of its own.
 *
 * @param[in]     _axes   the axes.
 * @param[in]     _up     whether the number is on the axis that goes up the
 *                        picture.
 * @param[in]     _value  the number.
 * @param[in]     _text   what the line is called, UTF-8.
 * @param[in]     _size   how long that is, in bytes.
 * @param[in]     _ref    what the line is called in the scene; 0 for nothing.
 * @param[in,out] _scene  the scene.
 */
void
d_axes2d_draw_rule(
    const struct dj_axes2d* _axes,
    bool                    _up,
    double                  _value,
    const char*             _text,
    size_t                  _size,
    uint32_t                _ref,
    struct dj_scene2d*      _scene
);

D_EXTERN_C_END


#endif  // DJINTERP_C_RENDER_AXES2D_H
