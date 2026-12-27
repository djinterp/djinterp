/*******************************************************************************
* djinterp [chart]                                                 chart_space.h
*
* Where two parts of the way are in a picture: side by side and up it in one,
* round it and out from its middle in another. A chart's marks speak of parts,
* from 0 to 1 both ways, and the space of the chart puts them somewhere; so a
* stack of bars is a pie in a round one.
*   A space is a handful of functions and what they are told, as a value. The
* one it can not do without is where a point is: a run of points, a box, the
* lines at the ticks and the words about them are found from that one for a
* space of a program's own, which may do any of it better.
*
* HOW TO USE
* ----------
*     struct dj_chart_space round = d_chart_round(D_CHART_WAY_Y);
*
*     round.inner = 0.6;
*     chart.options.space = round;
*
* OPTIONS
* -------
*   The fields of a round space: which way goes round, how much of it is left
* free in the middle, where it begins and how far round it goes.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/chart/c/chart_space.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SPACES
    ------
    1.  What is along each way
         1.  dj_chart_way
         2.  dj_chart_axis
    2.  The type
         1.  dj_chart_place_fn
         2.  dj_chart_find_fn
         3.  dj_chart_box_fn
         4.  dj_chart_long_fn
         5.  dj_chart_lay_fn
         6.  dj_chart_axes_fn
         7.  dj_chart_space
    3.  Flat ones
         1.  d_chart_flat
    4.  Round ones
         1.  d_chart_round
    5.  Your own
         1.  d_chart_space_of
         2.  d_chart_space_run
         3.  d_chart_space_box
         4.  d_chart_space_along
2.  WHAT IS ABOUT THEM
    ------------------
    1.  Axes
         1.  d_chart_space_lay
         2.  d_chart_space_behind
         3.  d_chart_space_before
*/

#ifndef DJINTERP_C_CHART_SPACE_H
#define DJINTERP_C_CHART_SPACE_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // NULL, size_t
// djinterp
#include "../../../c/djinterp.h"      // framework root
#include "../../render/c/affine2d.h"  // dj_point2d
#include "../../render/c/look2d.h"    // dj_look2d
#include "../../render/c/path2d.h"    // dj_path2d
#include "../../render/c/scene2d.h"   // dj_scene2d
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  SPACES
//==============================================================================

// 1.1    What is along each way
//------------------------------------------------------------------------------
// 1.1.1
// dj_chart_way
//   enum: the two ways of a plot.
enum dj_chart_way
{
    D_CHART_WAY_X = 0,
    D_CHART_WAY_Y = 1
};

// 1.1.2
// dj_chart_axis
//   struct: what there is to be drawn along one of them. Every place is a part
// of the way.
struct dj_chart_axis
{
    const double*      parts;   // where its ticks are, the least first
    const char* const* words;   // what is written at each, terminated
    uint32_t           count;   // how many
    double             ground;  // where marks stand; not a number for nowhere
    double             across;  // how far along the other way its words are,
                                // where that goes round a plot; 0 for its
                                // beginning
    const char*        label;   // what it is of; "" for nothing
    bool               banded;  // each tick is the middle of a room, and what
                                // is written there a name
    bool               turned;  // the rooms are from its end on
    bool               ruled;   // a line goes across at each
    bool               shown;   // there are words
    uint32_t           ref;     // what the group of its words is called
};

// 1.2    The type
//------------------------------------------------------------------------------
// 1.2.1
struct dj_chart_space;

// dj_chart_place_fn
//   callback: where a point is, by its two parts.
typedef struct dj_point2d (*dj_chart_place_fn)(
    const struct dj_chart_space* _space,
    struct dj_rect2d             _plot,
    double                       _x,
    double                       _y
);

// 1.2.2
// dj_chart_find_fn
//   callback: the parts of a place, for what a pointer is at; false outside.
typedef bool (*dj_chart_find_fn)(
    const struct dj_chart_space* _space,
    struct dj_rect2d             _plot,
    struct dj_point2d            _at,
    double*                      _x,
    double*                      _y
);

// 1.2.3
// dj_chart_box_fn
//   callback: adds the outline of a box, from two parts to two others, with so
// much paper between it and those beside it.
typedef void (*dj_chart_box_fn)(
    const struct dj_chart_space* _space,
    struct dj_rect2d             _plot,
    struct dj_rect2d             _box,
    double                       _apart,
    struct dj_path2d*            _path
);

// 1.2.4
// dj_chart_long_fn
//   callback: how long one of the ways is, for how many ticks fit along it.
typedef double (*dj_chart_long_fn)(
    const struct dj_chart_space* _space,
    struct dj_rect2d             _plot,
    enum dj_chart_way            _way
);

// 1.2.5
// dj_chart_lay_fn
//   callback: where the plot is in the room there is for it and the words about
// it.
typedef struct dj_rect2d (*dj_chart_lay_fn)(
    const struct dj_chart_space* _space,
    const struct dj_chart_axis   _axes[2],
    const struct dj_look2d*      _look,
    struct dj_rect2d             _whole
);

// 1.2.6
// dj_chart_axes_fn
//   callback: draws what is behind the marks, or what is before them.
typedef void (*dj_chart_axes_fn)(
    const struct dj_chart_space* _space,
    const struct dj_chart_axis   _axes[2],
    const struct dj_look2d*      _look,
    struct dj_rect2d             _whole,
    struct dj_rect2d             _plot,
    struct dj_scene2d*           _scene
);

// 1.2.7
// dj_chart_space
//   struct: a space. A function that is NULL is found from place, but for find,
// without which a pointer is at nothing.
struct dj_chart_space
{
    const char*       name;
    dj_chart_place_fn place;
    dj_chart_find_fn  find;
    dj_chart_box_fn   box;
    dj_chart_long_fn  along;
    dj_chart_lay_fn   lay;
    dj_chart_axes_fn  behind;
    dj_chart_axes_fn  before;
    bool              bends;   // a straight run of parts is not straight in it
    bool              closes;  // the way that is wide ends where it begins
    enum dj_chart_way wide;    // the way whose words are side by side
    double            inner;   // of a round one: how much of the way out is
                               // left free in the middle
    double            begin;   // where round it begins, in turns from the top
    double            sweep;   // how far round it goes, in turns; below 0 for
                               // the other way
    const void*       how;     // a program's own
};

// 1.3    Flat ones
//------------------------------------------------------------------------------
// 1.3.1
/**
 * @brief A flat space: x to the right, and y up.
 *
 * @return it.
 */
struct dj_chart_space
d_chart_flat(void);

// 1.4    Round ones
//------------------------------------------------------------------------------
// 1.4.1
/**
 * @brief A round space: one way goes round it, clockwise from the top, and the
 *        other out from its middle.
 *
 * @param[in] _round  which way goes round: y for a pie, whose parts are as wide
 *                    round as they are much; x for a rose or a radar, whose
 *                    names are round it.
 * @return it, once round and nothing free in its middle.
 */
struct dj_chart_space
d_chart_round(
    enum dj_chart_way _round
);

// 1.5    Your own
//------------------------------------------------------------------------------
// 1.5.1
/**
 * @brief A space that has nothing but where a point is, for a program to fill
 *        in.
 *
 * @param[in] _name   what it is called.
 * @param[in] _place  where a point is.
 * @return it.
 */
D_STATIC_INLINE
struct dj_chart_space
d_chart_space_of(
    const char*       _name,
    dj_chart_place_fn _place
)
{
    struct dj_chart_space space;

    space.name   = _name;
    space.place  = _place;
    space.find   = NULL;
    space.box    = NULL;
    space.along  = NULL;
    space.lay    = NULL;
    space.behind = NULL;
    space.before = NULL;
    space.bends  = true;
    space.closes = false;
    space.wide   = D_CHART_WAY_X;
    space.inner  = 0.0;
    space.begin  = 0.0;
    space.sweep  = 1.0;
    space.how    = NULL;

    return space;
}

// 1.5.2
/**
 * @brief Goes on through some points, straight in the parts they are given in.
 *
 * @param[in]     _space   the space.
 * @param[in]     _plot    where the plot is.
 * @param[in]     _points  the points, in parts, the first where the path is;
 *                         may be NULL only where _count is 0.
 * @param[in]     _count   how many.
 * @param[in,out] _path    the path.
 */
void
d_chart_space_run(
    const struct dj_chart_space* _space,
    struct dj_rect2d             _plot,
    const struct dj_point2d*     _points,
    size_t                       _count,
    struct dj_path2d*            _path
);

// 1.5.3
/**
 * @brief Adds the outline of a box.
 *
 * @param[in]     _space  the space.
 * @param[in]     _plot   where the plot is.
 * @param[in]     _box    the box, in parts.
 * @param[in]     _apart  how much paper is between it and those beside it.
 * @param[in,out] _path   the path.
 */
void
d_chart_space_box(
    const struct dj_chart_space* _space,
    struct dj_rect2d             _plot,
    struct dj_rect2d             _box,
    double                       _apart,
    struct dj_path2d*            _path
);

// 1.5.4
/**
 * @brief How long one of the ways of a plot is.
 *
 * @param[in] _space  the space.
 * @param[in] _plot   where the plot is.
 * @param[in] _way    which.
 * @return it.
 */
double
d_chart_space_along(
    const struct dj_chart_space* _space,
    struct dj_rect2d             _plot,
    enum dj_chart_way            _way
);


//==============================================================================
// 2.  WHAT IS ABOUT THEM
//==============================================================================

// 2.1    Axes
//------------------------------------------------------------------------------
// 2.1.1
/**
 * @brief Where a plot is in the room there is, between the words about it.
 *
 * @param[in] _space  the space.
 * @param[in] _axes   what is along each way.
 * @param[in] _look   what they look like.
 * @param[in] _whole  the room there is.
 * @return it.
 */
struct dj_rect2d
d_chart_space_lay(
    const struct dj_chart_space* _space,
    const struct dj_chart_axis   _axes[2],
    const struct dj_look2d*      _look,
    struct dj_rect2d             _whole
);

// 2.1.2
/**
 * @brief Draws what is behind the marks: a line at each tick.
 *
 * @param[in]     _space  the space.
 * @param[in]     _axes   what is along each way.
 * @param[in]     _look   what they look like.
 * @param[in]     _whole  the room there is.
 * @param[in]     _plot   where the plot is.
 * @param[in,out] _scene  the scene.
 */
void
d_chart_space_behind(
    const struct dj_chart_space* _space,
    const struct dj_chart_axis   _axes[2],
    const struct dj_look2d*      _look,
    struct dj_rect2d             _whole,
    struct dj_rect2d             _plot,
    struct dj_scene2d*           _scene
);

// 2.1.3
/**
 * @brief Draws what is before the marks: the words about them, those of each
 *        way in a group.
 *
 * @param[in]     _space  the space.
 * @param[in]     _axes   what is along each way.
 * @param[in]     _look   what they look like.
 * @param[in]     _whole  the room there is.
 * @param[in]     _plot   where the plot is.
 * @param[in,out] _scene  the scene.
 */
void
d_chart_space_before(
    const struct dj_chart_space* _space,
    const struct dj_chart_axis   _axes[2],
    const struct dj_look2d*      _look,
    struct dj_rect2d             _whole,
    struct dj_rect2d             _plot,
    struct dj_scene2d*           _scene
);

D_EXTERN_C_END


#endif  // DJINTERP_C_CHART_SPACE_H
