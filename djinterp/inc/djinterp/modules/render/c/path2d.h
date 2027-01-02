/*******************************************************************************
* djinterp [render]                                                     path2d.h
*
* Paths of the plane: lines and curves, what they enclose, and the shape a pen
* leaves along them.
*   A path is a run of verbs, each taking its points from one array: move, line,
* cubic curve, close. Quadratic curves, arcs, ellipses and rounded boxes are
* put in as cubics, so that whatever reads a path reads four things. A part of
* a path that is not closed is closed when it is filled, and not when it is
* stroked, as in SVG and PDF.
*   The path owns its arrays, which grow as it does. A point it had no memory
* for makes it lost, and it stays lost until it is cleared: a program builds a
* whole path and asks d_path2d_is_whole once.
*   What is approximate takes a tolerance, how far from the true curve a
* straight line may stray, in the path's own unit: a quarter of a pixel's
* length is past seeing.
*
* HOW TO USE
* ----------
*     struct dj_path2d path;
*
*     d_path2d_init(&path);
*     d_path2d_move_to(&path, 10.0, 10.0);
*     d_path2d_cubic_to(&path, 40.0, 10.0, 40.0, 60.0, 70.0, 60.0);
*     ...  // d_path2d_bounds, _contains, _outline; raster2d.h draws it
*     d_path2d_release(&path);
*
* OPTIONS
* -------
*   dj_path2d_stroke, for d_path2d_outline, in path2d_options.h.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/render/c/path2d.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  Paths
         1.  dj_path2d_verb
         2.  D_PATH2D_VERB_POINTS
         3.  dj_path2d
         4.  dj_path2d_rule
2.  A PATH'S LIFE
    -------------
    1.  Its memory
         1.  d_path2d_init
         2.  d_path2d_release
         3.  d_path2d_clear
         4.  d_path2d_is_whole
3.  DRAWING
    -------
    1.  By points
         1.  d_path2d_move_to
         2.  d_path2d_line_to
         3.  d_path2d_quad_to
         4.  d_path2d_cubic_to
         5.  d_path2d_arc_to
         6.  d_path2d_close
    2.  By shapes
         1.  d_path2d_add_rect
         2.  d_path2d_add_round_rect
         3.  d_path2d_add_ellipse
         4.  d_path2d_add_arc
         5.  d_path2d_add_polyline
         6.  d_path2d_add_path
    3.  Moving it
         1.  d_path2d_transform
4.  MEASURING
    ---------
    1.  Extent
         1.  d_path2d_bounds
    2.  Points on it and in it
         1.  d_path2d_contains
         2.  d_path2d_distance
    3.  Along it
         1.  d_path2d_length
         2.  d_path2d_point_at
5.  MAKING ANOTHER
    --------------
    1.  Simpler ones
         1.  d_path2d_flatten
         2.  d_path2d_dash
    2.  The pen's
         1.  d_path2d_outline
6.  AS TEXT
    -------
    1.  SVG path data
         1.  d_path2d_read_svg
         2.  d_path2d_write_svg
*/

#ifndef DJINTERP_C_RENDER_PATH2D_H
#define DJINTERP_C_RENDER_PATH2D_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../../../c/djinterp.h"  // framework root
#include "./affine2d.h"           // dj_point2d, dj_rect2d, dj_affine2d
#include "./path2d_options.h"     // dj_path2d_stroke
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint8_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    Paths
//------------------------------------------------------------------------------
// 1.1.1
// dj_path2d_verb
//   enum: what a path does next, and how many of its points that takes.
enum dj_path2d_verb
{
    D_PATH2D_MOVE  = 0,  // one point: begin there
    D_PATH2D_LINE  = 1,  // one point: straight to it
    D_PATH2D_CUBIC = 2,  // three points: two that draw the curve, and its end
    D_PATH2D_CLOSE = 3   // none: straight back to where the part began
};

// 1.1.2
// D_PATH2D_VERB_POINTS
//   macro: how many points a verb takes.
#define D_PATH2D_VERB_POINTS(_verb)                                           \
    (((_verb) == D_PATH2D_CLOSE) ? 0u                                         \
                                 : ((_verb) == D_PATH2D_CUBIC) ? 3u : 1u)

// 1.1.3
// dj_path2d
//   struct: a path. A reader walks verbs[0] up to verb_count, taking each
// verb's points from points in turn; every part of it begins with a move. What
// writes one goes through the functions below.
struct dj_path2d
{
    uint8_t*           verbs;  // dj_path2d_verb values
    struct dj_point2d* points;
    size_t             verb_count;
    size_t             verb_capacity;
    size_t             point_count;
    size_t             point_capacity;
    struct dj_point2d  start;  // where the part being drawn began
    bool               lost;   // something did not fit in memory
};

// 1.1.4
// dj_path2d_rule
//   enum: which places a path that crosses itself encloses.
enum dj_path2d_rule
{
    D_PATH2D_NONZERO = 0,  // those it goes round, counting one way up and the
                           // other down
    D_PATH2D_EVENODD = 1   // those a line from far away crosses it an odd
                           // number of times to reach
};


//==============================================================================
// 2.  A PATH'S LIFE
//==============================================================================

// 2.1    Its memory
//------------------------------------------------------------------------------
// 2.1.1
/**
 * @brief Makes an empty path. It allocates nothing until it is drawn in.
 *
 * @param[out] _path  the path; not NULL.
 */
void
d_path2d_init(
    struct dj_path2d* _path
);

// 2.1.2
/**
 * @brief Frees a path's memory, and leaves it empty and ready for use.
 *
 * @param[in,out] _path  the path; NULL does nothing.
 */
void
d_path2d_release(
    struct dj_path2d* _path
);

// 2.1.3
/**
 * @brief Empties a path, keeping its memory for what is drawn next. A lost one
 *        is found again.
 *
 * @param[in,out] _path  the path; not NULL.
 */
void
d_path2d_clear(
    struct dj_path2d* _path
);

// 2.1.4
/**
 * @brief Whether a path has everything that was drawn in it.
 *
 * @param[in] _path  the path; not NULL.
 * @return true if so; false where memory ran out since it was last clear.
 */
bool
d_path2d_is_whole(
    const struct dj_path2d* _path
);


//==============================================================================
// 3.  DRAWING
//==============================================================================
//   None of these fails by itself: a path that could not grow is lost, and
// takes no more. One that draws before any move begins at its own first point,
// or after a close where the closed part began.

// 3.1    By points
//------------------------------------------------------------------------------
// 3.1.1
/**
 * @brief Begins a part of a path. A move straight after a move takes its
 *        place.
 *
 * @param[in,out] _path  the path.
 * @param[in]     _x     where.
 * @param[in]     _y     where.
 */
void
d_path2d_move_to(
    struct dj_path2d* _path,
    double            _x,
    double            _y
);

// 3.1.2
/**
 * @brief Draws a straight line.
 *
 * @param[in,out] _path  the path.
 * @param[in]     _x     where it ends.
 * @param[in]     _y     where it ends.
 */
void
d_path2d_line_to(
    struct dj_path2d* _path,
    double            _x,
    double            _y
);

// 3.1.3
/**
 * @brief Draws a quadratic curve, as the cubic that is the same curve.
 *
 * @param[in,out] _path  the path.
 * @param[in]     _x1    the point that draws it.
 * @param[in]     _y1    the point that draws it.
 * @param[in]     _x     where it ends.
 * @param[in]     _y     where it ends.
 */
void
d_path2d_quad_to(
    struct dj_path2d* _path,
    double            _x1,
    double            _y1,
    double            _x,
    double            _y
);

// 3.1.4
/**
 * @brief Draws a cubic curve.
 *
 * @param[in,out] _path  the path.
 * @param[in]     _x1    the point it leaves toward.
 * @param[in]     _y1    the point it leaves toward.
 * @param[in]     _x2    the point it arrives from.
 * @param[in]     _y2    the point it arrives from.
 * @param[in]     _x     where it ends.
 * @param[in]     _y     where it ends.
 */
void
d_path2d_cubic_to(
    struct dj_path2d* _path,
    double            _x1,
    double            _y1,
    double            _x2,
    double            _y2,
    double            _x,
    double            _y
);

// 3.1.5
/**
 * @brief Draws an arc of an ellipse to a point, as SVG's A does: of the four
 *        arcs that join the two points, the one asked for. An ellipse too
 *        small to reach is made as large as does; one with no radius, or so
 *        large that no number says where it lies, is a straight line.
 *
 * @param[in,out] _path      the path.
 * @param[in]     _rx        the ellipse's radius along itself.
 * @param[in]     _ry        its radius across.
 * @param[in]     _rotation  how far it is turned, in radians.
 * @param[in]     _large     the arc longer than half way round.
 * @param[in]     _sweep     the arc that turns clockwise as it is seen.
 * @param[in]     _x         where it ends.
 * @param[in]     _y         where it ends.
 */
void
d_path2d_arc_to(
    struct dj_path2d* _path,
    double            _rx,
    double            _ry,
    double            _rotation,
    bool              _large,
    bool              _sweep,
    double            _x,
    double            _y
);

// 3.1.6
/**
 * @brief Closes the part being drawn. Nothing is closed twice, and nothing
 *        that has not begun.
 *
 * @param[in,out] _path  the path.
 */
void
d_path2d_close(
    struct dj_path2d* _path
);

// 3.2    By shapes
//------------------------------------------------------------------------------
// 3.2.1
/**
 * @brief Adds a box, clockwise from its near corner.
 *
 * @param[in,out] _path  the path.
 * @param[in]     _box   the box; one that holds nothing adds nothing.
 */
void
d_path2d_add_rect(
    struct dj_path2d* _path,
    struct dj_rect2d  _box
);

// 3.2.2
/**
 * @brief Adds a box with round corners, clockwise. Radii that would meet along
 *        a side are all made smaller together, as CSS makes them.
 *
 * @param[in,out] _path   the path.
 * @param[in]     _box    the box; one that holds nothing adds nothing.
 * @param[in]     _radii  the corners' radii: the near one's, then clockwise;
 *                        one below 0 is 0.
 */
void
d_path2d_add_round_rect(
    struct dj_path2d* _path,
    struct dj_rect2d  _box,
    const double      _radii[4]
);

// 3.2.3
/**
 * @brief Adds an ellipse, clockwise from its rightmost point.
 *
 * @param[in,out] _path  the path.
 * @param[in]     _x     its middle.
 * @param[in]     _y     its middle.
 * @param[in]     _rx    its radius across the page; below 0 adds nothing.
 * @param[in]     _ry    its radius down it; below 0 adds nothing.
 */
void
d_path2d_add_ellipse(
    struct dj_path2d* _path,
    double            _x,
    double            _y,
    double            _rx,
    double            _ry
);

// 3.2.4
/**
 * @brief Adds an arc of a circle, from an angle, round by another.
 *
 * @param[in,out] _path    the path.
 * @param[in]     _x       the circle's middle.
 * @param[in]     _y       the circle's middle.
 * @param[in]     _radius  its radius.
 * @param[in]     _from    where the arc begins: 0 is to the right, and angles
 *                         grow clockwise as they are seen; in radians.
 * @param[in]     _by      how far round it goes; below 0, the other way. More
 *                         than a turn is a turn.
 * @param[in]     _joined  true to draw a line to where it begins; false to
 *                         begin a part there.
 */
void
d_path2d_add_arc(
    struct dj_path2d* _path,
    double            _x,
    double            _y,
    double            _radius,
    double            _from,
    double            _by,
    bool              _joined
);

// 3.2.5
/**
 * @brief Adds straight lines through points.
 *
 * @param[in,out] _path    the path.
 * @param[in]     _points  the points; may be NULL only where _count is 0.
 * @param[in]     _count   how many.
 * @param[in]     _closed  true to close it.
 */
void
d_path2d_add_polyline(
    struct dj_path2d*        _path,
    const struct dj_point2d* _points,
    size_t                   _count,
    bool                     _closed
);

// 3.2.6
/**
 * @brief Adds a copy of another path.
 *
 * @param[in,out] _path   the path; not the other.
 * @param[in]     _other  the other path. One that is lost makes this one so.
 * @param[in]     _by     where the copy goes; NULL leaves it where it is.
 */
void
d_path2d_add_path(
    struct dj_path2d*         _path,
    const struct dj_path2d*   _other,
    const struct dj_affine2d* _by
);

// 3.3    Moving it
//------------------------------------------------------------------------------
// 3.3.1
/**
 * @brief Transforms every point of a path. A curve transformed so is the
 *        curve its points draw.
 *
 * @param[in,out] _path  the path.
 * @param[in]     _by    the transform.
 */
void
d_path2d_transform(
    struct dj_path2d*         _path,
    const struct dj_affine2d* _by
);


//==============================================================================
// 4.  MEASURING
//==============================================================================

// 4.1    Extent
//------------------------------------------------------------------------------
// 4.1.1
/**
 * @brief The least box that holds a path: its curves, not the points that
 *        draw them.
 *
 * @param[in] _path  the path.
 * @return the box; d_rect2d_none for a path that draws nothing.
 */
struct dj_rect2d
d_path2d_bounds(
    const struct dj_path2d* _path
);

// 4.2    Points on it and in it
//------------------------------------------------------------------------------
// 4.2.1
/**
 * @brief Whether a path encloses a point, every part of it closed.
 *
 * @param[in] _path       the path.
 * @param[in] _x          the point.
 * @param[in] _y          the point.
 * @param[in] _rule       which places a path that crosses itself encloses.
 * @param[in] _tolerance  how far from a curve its lines may stray; above 0.
 * @return true if it does.
 */
bool
d_path2d_contains(
    const struct dj_path2d* _path,
    double                  _x,
    double                  _y,
    enum dj_path2d_rule     _rule,
    double                  _tolerance
);

// 4.2.2
/**
 * @brief How far a point is from the nearest place on a path.
 *
 * @param[in] _path       the path.
 * @param[in] _x          the point.
 * @param[in] _y          the point.
 * @param[in] _tolerance  how far from a curve its lines may stray; above 0.
 * @return the distance; HUGE_VAL for a path that draws nothing.
 */
double
d_path2d_distance(
    const struct dj_path2d* _path,
    double                  _x,
    double                  _y,
    double                  _tolerance
);

// 4.3    Along it
//------------------------------------------------------------------------------
// 4.3.1
/**
 * @brief How long a path is, the jumps between its parts left out.
 *
 * @param[in] _path       the path.
 * @param[in] _tolerance  how far from a curve its lines may stray; above 0.
 * @return the length.
 */
double
d_path2d_length(
    const struct dj_path2d* _path,
    double                  _tolerance
);

// 4.3.2
/**
 * @brief The place a way along a path, and the way the path runs there.
 *
 * @param[in]  _path       the path.
 * @param[in]  _along      how far along it, as d_path2d_length measures.
 * @param[in]  _tolerance  how far from a curve its lines may stray; above 0.
 * @param[out] _at         receives the place: the path's first or last where
 *                         _along is before or past it.
 * @param[out] _angle      receives the angle it runs at, in radians; may be
 *                         NULL.
 * @return true, or false for a path that draws nothing, with nothing written.
 */
bool
d_path2d_point_at(
    const struct dj_path2d* _path,
    double                  _along,
    double                  _tolerance,
    struct dj_point2d*      _at,
    double*                 _angle
);


//==============================================================================
// 5.  MAKING ANOTHER
//==============================================================================
//   Each adds to the path it makes, which is not the one it reads. It returns
// whether the path made is whole.

// 5.1    Simpler ones
//------------------------------------------------------------------------------
// 5.1.1
/**
 * @brief Adds a path's copy in straight lines.
 *
 * @param[in]     _path       the path.
 * @param[in]     _tolerance  how far from a curve its lines may stray; above
 *                            0.
 * @param[in,out] _out        receives the lines.
 * @return true, or false without memory.
 */
bool
d_path2d_flatten(
    const struct dj_path2d* _path,
    double                  _tolerance,
    struct dj_path2d*       _out
);

// 5.1.2
/**
 * @brief Adds the dashes of a path, each a part of its own, in straight
 *        lines.
 *
 * @param[in]     _path       the path.
 * @param[in]     _stroke     whose dashes and offset are read. With no dashes,
 *                            with one below 0 or not finite, or with all of
 *                            them 0, the path is added whole.
 * @param[in]     _tolerance  how far from a curve its lines may stray; above
 *                            0.
 * @param[in,out] _out        receives the dashes.
 * @return true, or false without memory.
 */
bool
d_path2d_dash(
    const struct dj_path2d*        _path,
    const struct dj_path2d_stroke* _stroke,
    double                         _tolerance,
    struct dj_path2d*              _out
);

// 5.2    The pen's
//------------------------------------------------------------------------------
// 5.2.1
/**
 * @brief Adds the shape a pen leaves along a path, to be filled by the nonzero
 *        rule.
 *
 * @param[in]     _path       the path.
 * @param[in]     _stroke     the pen; one with no width leaves nothing.
 * @param[in]     _tolerance  how far from a curve its lines may stray; above
 *                            0.
 * @param[in,out] _out        receives the shape, in straight lines.
 * @return true, or false without memory.
 */
bool
d_path2d_outline(
    const struct dj_path2d*        _path,
    const struct dj_path2d_stroke* _stroke,
    double                         _tolerance,
    struct dj_path2d*              _out
);


//==============================================================================
// 6.  AS TEXT
//==============================================================================

// 6.1    SVG path data
//------------------------------------------------------------------------------
// 6.1.1
/**
 * @brief Adds what SVG path data draws: every command SVG 2 has, M L H V C S Q
 *        T A and Z, each from the page's corner or, lower case, from the last
 *        point.
 *
 * @param[in]     _text    the data; need not be terminated.
 * @param[in]     _length  its length.
 * @param[in,out] _out     receives the path: all of the data that is good, up
 *                         to the first error, as SVG draws it.
 * @return true; false where the data has an error, or without memory
 *         (d_path2d_is_whole tells which).
 */
bool
d_path2d_read_svg(
    const char*       _text,
    size_t            _length,
    struct dj_path2d* _out
);

// 6.1.2
/**
 * @brief Writes a path as SVG path data, in M, L, C and Z.
 *
 * @param[in]  _path      the path.
 * @param[in]  _places    the most decimals a number has, up to 17; its
 *                        trailing zeros are dropped.
 * @param[out] _out       receives the text, terminated, as much as fits; may
 *                        be NULL only where _capacity is 0.
 * @param[in]  _capacity  the room at _out in bytes.
 * @return the whole text's length, whether or not it fit.
 */
size_t
d_path2d_write_svg(
    const struct dj_path2d* _path,
    int                     _places,
    char*                   _out,
    size_t                  _capacity
);

D_EXTERN_C_END


#endif  // DJINTERP_C_RENDER_PATH2D_H
