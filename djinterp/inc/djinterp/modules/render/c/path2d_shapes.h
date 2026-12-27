/*******************************************************************************
* djinterp [render]                                              path2d_shapes.h
*
* The shapes a picture of data is made of, added to a path: a line through
* points that is straight, smooth or in steps; a part of a ring; the symbols
* that tell one kind of point from another; a link that leaves and arrives along
* a way, or turns twice; the barbs of an arrow; and the outline of some points
* as a band would lie about them.
*   Those that go on from where a path is say so, for one after another to be
* one line; the others begin a part of their own.
*
* HOW TO USE
* ----------
*     d_path2d_move_to(&path, tops[0].x, tops[0].y);
*     d_path2d_add_course(&path, tops, count, D_PATH2D_COURSE_SMOOTH);
*
*     d_path2d_add_sector(&ring, 100.0, 100.0, 80.0, 48.0, 0.0, 1.2, 2.0);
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
* path:      /inc/djinterp/modules/render/c/path2d_shapes.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  LINES
    -----
    1.  Through points
         1.  dj_path2d_course
         2.  d_path2d_add_course
    2.  From one place to another
         1.  d_path2d_add_flow
         2.  d_path2d_add_elbow
2.  OUTLINES
    --------
    1.  Marks
         1.  d_path2d_add_barbs
         2.  d_path2d_add_sector
         3.  dj_path2d_symbol
         4.  d_path2d_add_symbol
    2.  About points
         1.  d_path2d_add_hull
*/

#ifndef DJINTERP_C_RENDER_PATH2D_SHAPES_H
#define DJINTERP_C_RENDER_PATH2D_SHAPES_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../../../c/djinterp.h"  // framework root
#include "./affine2d.h"           // dj_point2d
#include "./path2d.h"             // dj_path2d
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  LINES
//==============================================================================

// 1.1    Through points
//------------------------------------------------------------------------------
// 1.1.1
// dj_path2d_course
//   enum: how a line goes from one point to the next.
enum dj_path2d_course
{
    D_PATH2D_COURSE_STRAIGHT = 0,
    D_PATH2D_COURSE_SMOOTH   = 1,  // in a curve that never goes past them
    D_PATH2D_COURSE_STEPPED  = 2   // level, and half way straight to the next
};

// 1.1.2
/**
 * @brief Goes on through some points, each past the one before to one side.
 *
 * @param[in,out] _path    the path, at where it begins.
 * @param[in]     _points  the points, the first where the path is; may be NULL
 *                         only where _count is 0.
 * @param[in]     _count   how many.
 * @param[in]     _course  how it goes.
 */
void
d_path2d_add_course(
    struct dj_path2d*        _path,
    const struct dj_point2d* _points,
    size_t                   _count,
    enum dj_path2d_course    _course
);

// 1.2    From one place to another
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief Goes on in a curve that leaves along a way and arrives along it.
 *
 * @param[in,out] _path   the path, at where it begins.
 * @param[in]     _a      where it begins.
 * @param[in]     _b      where it ends.
 * @param[in]     _way    the way, as a direction one long: (1, 0) for one that
 *                        leaves to the right, level.
 * @param[in]     _share  how long its handles are, as a part of how far ahead
 *                        its end is; 0.5 is even.
 * @param[in]     _least  how long they are at least.
 */
void
d_path2d_add_flow(
    struct dj_path2d* _path,
    struct dj_point2d _a,
    struct dj_point2d _b,
    struct dj_point2d _way,
    double            _share,
    double            _least
);

// 1.2.2
/**
 * @brief Goes on in a line that turns twice, its corners a little round.
 *
 * @param[in,out] _path    the path, at where it begins.
 * @param[in]     _a       where it begins.
 * @param[in]     _b       where it ends.
 * @param[in]     _across  whether it goes across first, not down.
 * @param[in]     _round   how round its corners are; less where there is less
 *                         room.
 */
void
d_path2d_add_elbow(
    struct dj_path2d* _path,
    struct dj_point2d _a,
    struct dj_point2d _b,
    bool              _across,
    double            _round
);


//==============================================================================
// 2.  OUTLINES
//==============================================================================

// 2.1    Marks
//------------------------------------------------------------------------------
// 2.1.1
/**
 * @brief Adds the barbs of an arrow, to be drawn as a line.
 *
 * @param[in,out] _path    the path.
 * @param[in]     _tip     where it points to.
 * @param[in]     _way     the way it points, of any length but 0.
 * @param[in]     _length  how long they are.
 * @param[in]     _angle   how far each is from the arrow's line, in radians;
 *                         0.5 is common.
 */
void
d_path2d_add_barbs(
    struct dj_path2d* _path,
    struct dj_point2d _tip,
    struct dj_point2d _way,
    double            _length,
    double            _angle
);

// 2.1.2
/**
 * @brief Adds a part of a ring, or of a disc.
 *
 * @param[in,out] _path    the path.
 * @param[in]     _x       the ring's middle.
 * @param[in]     _y       the ring's middle.
 * @param[in]     _radius  how far out it goes.
 * @param[in]     _inner   how far out it begins; 0 for a part of a disc.
 * @param[in]     _from    where it begins: 0 is to the right, and angles grow
 *                         clockwise as they are seen.
 * @param[in]     _by      how far round it goes, above 0, in radians.
 * @param[in]     _apart   how much is between it and the parts beside it; 0 for
 *                         a whole ring.
 */
void
d_path2d_add_sector(
    struct dj_path2d* _path,
    double            _x,
    double            _y,
    double            _radius,
    double            _inner,
    double            _from,
    double            _by,
    double            _apart
);

// 2.1.3
// dj_path2d_symbol
//   enum: what stands at a point, for its kind to be told by its shape. The
// first few are the ones told apart best.
enum dj_path2d_symbol
{
    D_PATH2D_SYMBOL_CIRCLE   = 0,
    D_PATH2D_SYMBOL_SQUARE   = 1,
    D_PATH2D_SYMBOL_TRIANGLE = 2,  // on its side, a corner up
    D_PATH2D_SYMBOL_DIAMOND  = 3,
    D_PATH2D_SYMBOL_PLUS     = 4,
    D_PATH2D_SYMBOL_DOWN     = 5,  // a triangle, a corner down
    D_PATH2D_SYMBOL_CROSS    = 6,
    D_PATH2D_SYMBOL_STAR     = 7
};

// D_PATH2D_SYMBOLS
//   constant: how many there are.
#define D_PATH2D_SYMBOLS 8u

// 2.1.4
/**
 * @brief Adds a symbol about a point.
 *
 * @param[in,out] _path    the path.
 * @param[in]     _symbol  which; one past the last is the first again.
 * @param[in]     _x       the point.
 * @param[in]     _y       the point.
 * @param[in]     _radius  how large: as large as a circle of this radius, for
 *                         no kind to look like more than another.
 */
void
d_path2d_add_symbol(
    struct dj_path2d* _path,
    uint32_t          _symbol,
    double            _x,
    double            _y,
    double            _radius
);

// 2.2    About points
//------------------------------------------------------------------------------
// 2.2.1
/**
 * @brief Adds the outline of some points as a band would lie about them.
 *
 * @param[in,out] _path    the path.
 * @param[in]     _points  the points, in any order; may be NULL only where
 *                         _count is 0.
 * @param[in]     _count   how many.
 * @return true, or false without memory, the path lost.
 */
bool
d_path2d_add_hull(
    struct dj_path2d*        _path,
    const struct dj_point2d* _points,
    size_t                   _count
);

D_EXTERN_C_END


#endif  // DJINTERP_C_RENDER_PATH2D_SHAPES_H
