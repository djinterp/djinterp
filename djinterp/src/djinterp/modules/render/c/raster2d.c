/*******************************************************************************
* djinterp [render]                                                   raster2d.c
*
*   Paths to pixels (raster2d.h).
*   A path is walked as straight lines in the surface's pixels, cut to the
* clip, and each is put with those that begin in its row. Then, row by row,
* every line that crosses the row adds to a run of sums, one a column, the
* change in cover it makes there: the area of the row's strip to its right,
* counted down one way and up the other. Added up from the left, the sums are
* the cover of every pixel, exact to a float's rounding, and a stretch of
* zeros is a run of pixels alike.
*   A line left of the clip still covers what is right of it, so it is kept,
* upright, at the clip's side; one right of it changes nothing and is dropped.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/render/c/raster2d.c
* link(s):   https://nothings.org/gamedev/rasterize/
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.27
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/render/c/raster2d.h"  // corresponding header
// std
#include <math.h>     // ceil, copysign, fabs, floor, isfinite
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t, NULL
#include <stdlib.h>   // realloc, free
#include <string.h>   // memset
// djinterp
#include "../../../../../inc/djinterp/c/dckdint.h"  // d_ckd_mul
#include "../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../inc/djinterp/modules/render/c/affine2d.h"  // affine
#include "../../../../../inc/djinterp/modules/render/c/path2d.h"  // outline
#include "./path2d_internal.h"  // dj_path2d_walk
#include "./raster2d_brush.h"  // dj_raster2d_brush
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint8_t, uint32_t


//==============================================================================
// 1.  FILE-LOCAL DEFINITIONS
//==============================================================================

// STRAY
//   constant: how far a curve's lines may stray from it, in pixels.
static const double STRAY = 0.05;

// FARTHEST
//   constant: how far off a place may be, in pixels, before it is drawn as if
// it were that far: near enough that no sum of two such places is infinite.
static const double FARTHEST = 1e12;

// dj_raster2d_edge
//   struct: a line of a shape, from its upper end to its lower.
struct dj_raster2d_edge
{
    double x0;
    double y0;
    double y1;
    double slope;  // columns a row
    float  sign;   // 1 for a line drawn downward, -1 for one drawn up
};

// dj_internal_raster2d_run_fn
//   type: takes a run of pixels of one row, all covered alike.
typedef void (*dj_internal_raster2d_run_fn)(void*   _context,
                                            long    _x,
                                            long    _y,
                                            size_t  _count,
                                            uint8_t _amount);

/**
 * @brief Room in an array for a count of elements.
 *
 * @param[in,out] _array     the array.
 * @param[in,out] _capacity  how many it has room for.
 * @param[in]     _wanted    how many it is to have room for.
 * @param[in]     _size      an element's size.
 * @return true, or false without memory, the array as it was.
 */
static
bool
d_internal_raster2d_room(
    void**  _array,
    size_t* _capacity,
    size_t  _wanted,
    size_t  _size
)
{
    const size_t capacity = (_wanted < 64u) ? 64u : (_wanted + (_wanted / 2u));
    size_t       bytes;  // filled before it is read

    if (_wanted <= *_capacity)
    {
        return true;
    }

    if (d_ckd_mul(&bytes,
                  capacity,
                  _size))
    {
        return false;
    }

    void* grown = realloc(*_array,
                          bytes);

    if (!grown)
    {
        return false;
    }

    *_array    = grown;
    *_capacity = capacity;

    return true;
}

/**
 * @brief Keeps a line that lies within the clip's rows, on one side of each of
 *        its walls.
 *
 * @param[in,out] _raster  the raster; lost on a failure.
 * @param[in]     _a       its upper end.
 * @param[in]     _b       its lower end.
 * @param[in]     _sign    which way it was drawn.
 */
static
void
d_internal_raster2d_keep(
    struct dj_raster2d* _raster,
    struct dj_point2d   _a,
    struct dj_point2d   _b,
    float               _sign
)
{
    const double wall  = (double)_raster->x0;
    const double slope = ( (_a.x <= wall) &&
                           (_b.x <= wall) ) ? 0.0 : ((_b.x - _a.x) /
                                                     (_b.y - _a.y));
    void*        edges = _raster->edges;

    // no height, or so little that a slope says nothing, or right of
    // everything
    if ( (!(_b.y > _a.y))    ||
         (!isfinite(slope))  ||
         ( (_a.x >= (double)_raster->x1) &&
           (_b.x >= (double)_raster->x1) ) )
    {
        return;
    }

    if (!d_internal_raster2d_room(&edges,
                                  &_raster->edge_capacity,
                                  _raster->edge_count + 1u,
                                  sizeof(struct dj_raster2d_edge)))
    {
        _raster->lost = true;

        return;
    }

    _raster->edges = (struct dj_raster2d_edge*)edges;

    struct dj_raster2d_edge* edge = &_raster->edges[_raster->edge_count++];

    edge->x0    = (_a.x < wall) ? wall : _a.x;
    edge->y0    = _a.y;
    edge->y1    = _b.y;
    edge->slope = slope;
    edge->sign  = _sign;

    return;
}

/**
 * @brief Cuts a line to the clip, and keeps what counts of it.
 *
 * @param[in,out] _raster  the raster.
 * @param[in]     _from    where it is drawn from.
 * @param[in]     _to      where it is drawn to.
 *
 * It is cut to the clip's rows, then at its left wall and its right, so that
 * each piece is on one side of both.
 */
static
void
d_internal_raster2d_line(
    struct dj_raster2d* _raster,
    struct dj_point2d   _from,
    struct dj_point2d   _to
)
{
    const bool        down     = (_to.y > _from.y);
    const float       sign     = (down) ? 1.0f : -1.0f;
    struct dj_point2d a        = (down) ? _from : _to;
    struct dj_point2d b        = (down) ? _to : _from;
    const double      top      = (double)_raster->y0;
    const double      end      = (double)_raster->y1;
    const double      walls[2] = { (double)_raster->x0, (double)_raster->x1 };

    if ( (a.y >= end)  ||
         (b.y <= top)  ||
         (a.y == b.y) )
    {
        return;
    }

    const double slope = (b.x - a.x) / (b.y - a.y);

    if (a.y < top)
    {
        a.x += (top - a.y) * slope;
        a.y  = top;
    }

    if (b.y > end)
    {
        b.x = a.x + ((end - a.y) * slope);
        b.y = end;
    }

    // the walls in the order the line meets them
    for (int each = 0; each < 2; ++each)
    {
        const double wall = walls[(slope > 0.0) ? each : (1 - each)];

        if ( ((a.x < wall) && (b.x > wall)) ||
             ((a.x > wall) && (b.x < wall)) )
        {
            const double y = a.y + ((wall - a.x) / slope);
            const struct dj_point2d cut =
                { wall, (y < a.y) ? a.y : (y > b.y) ? b.y : y };

            d_internal_raster2d_keep(_raster,
                                     a,
                                     cut,
                                     sign);
            a = cut;
        }
    }

    d_internal_raster2d_keep(_raster,
                             a,
                             b,
                             sign);

    return;
}

/**
 * @brief Takes a path's lines, in the surface's pixels.
 *
 * @param[in,out] _raster  the raster; its lines before are forgotten.
 * @param[in]     _path    the path.
 * @param[in]     _by      from its space to the pixels.
 *
 * A point that is no place, by a NaN or an infinity, is left out, and the
 * lines about it are one: a part is closed whatever is in it, for one left
 * open would cover everything to its right.
 */
static
void
d_internal_raster2d_take(
    struct dj_raster2d*       _raster,
    const struct dj_path2d*   _path,
    const struct dj_affine2d* _by
)
{
    const double          scale = d_affine2d_scale_of(_by);
    struct dj_path2d_walk walk;  // filled before it is read
    struct dj_point2d     pen   = { 0.0, 0.0 };
    struct dj_point2d     start = { 0.0, 0.0 };
    bool                  begun = false;

    _raster->edge_count = 0u;

    // a transform that flattens the plane leaves nothing to cover
    if (!(scale > 0.0))
    {
        return;
    }

    d_path2d_internal_walk_begin(&walk,
                                 _path,
                                 STRAY / scale);

    while (d_path2d_internal_walk_next(&walk))
    {
        struct dj_point2d to = d_affine2d_apply(_by,
                                                walk.to.x,
                                                walk.to.y);

        // a part left open is closed
        if (walk.step == D_PATH2D_MOVE)
        {
            d_internal_raster2d_line(_raster,
                                     pen,
                                     start);
            pen   = start;
            begun = false;
        }

        if ( (!isfinite(to.x)) ||
             (!isfinite(to.y)) )
        {
            continue;
        }

        to.x = (fabs(to.x) > FARTHEST) ? copysign(FARTHEST,
                                             to.x) : to.x;
        to.y = (fabs(to.y) > FARTHEST) ? copysign(FARTHEST,
                                             to.y) : to.y;

        if (begun)
        {
            d_internal_raster2d_line(_raster,
                                     pen,
                                     to);
        }
        else
        {
            start = to;
            begun = true;
        }

        pen = to;
    }

    d_internal_raster2d_line(_raster,
                             pen,
                             start);

    return;
}

/**
 * @brief Puts the lines with those that begin in the same row.
 *
 * @param[in,out] _raster  the raster, its lines taken.
 * @param[in]     _rows    the clip's rows.
 * @return true, or false without memory.
 */
static
bool
d_internal_raster2d_sort(
    struct dj_raster2d* _raster,
    size_t              _rows
)
{
    const size_t count = _raster->edge_count;
    size_t       live  = _raster->order_capacity;
    void*        order = _raster->order;
    void*        alive = _raster->live;
    void*        rows  = _raster->rows;
    bool         made  = d_internal_raster2d_room(&order,
                                                  &_raster->order_capacity,
                                                  count,
                                                  sizeof(uint32_t));

    _raster->order = (uint32_t*)order;
    made           = ( (d_internal_raster2d_room(&alive,
                                                 &live,
                                                 count,
                                                 sizeof(uint32_t))) &&
                       (made) );
    _raster->live  = (uint32_t*)alive;
    made           = ( (d_internal_raster2d_room(&rows,
                                                 &_raster->row_capacity,
                                                 _rows + 2u,
                                                 sizeof(uint32_t))) &&
                       (made) );
    _raster->rows  = (uint32_t*)rows;

    if (!made)
    {
        // the two arrays share one count: the shorter one's
        _raster->order_capacity =
            (live < _raster->order_capacity) ? live : _raster->order_capacity;

        return false;
    }

    // counted two places on, summed, and filled one place on
    memset(_raster->rows,
           0,
           (_rows + 2u) * sizeof(uint32_t));

    for (size_t at = 0u; at < count; ++at)
    {
        _raster->rows[(size_t)(floor(_raster->edges[at].y0) -
                               (double)_raster->y0) + 2u] +=
            1u;
    }

    for (size_t row = 2u; row < (_rows + 2u); ++row)
    {
        _raster->rows[row] += _raster->rows[row - 1u];
    }

    for (size_t at = 0u; at < count; ++at)
    {
        const size_t row =
            (size_t)(floor(_raster->edges[at].y0) - (double)_raster->y0);

        _raster->order[_raster->rows[row + 1u]++] = (uint32_t)at;
    }

    return true;
}

/**
 * @brief Adds to a row's sums what one line changes.
 *
 * @param[in,out] _sums  the sums, one a column.
 * @param[in]     _xa    where the line enters the row, in columns.
 * @param[in]     _xb    where it leaves it.
 * @param[in]     _down  how much of the row it goes down, 0 to 1, below 0 for
 *                       a line drawn up.
 *
 * To the right of the line the whole of _down is covered. In the pixels it
 * runs through, the part to its right is: in one pixel, a trapezium; over
 * several, a triangle at each end and an even step in each between.
 */
static
void
d_internal_raster2d_add(
    float* _sums,
    float  _xa,
    float  _xb,
    float  _down
)
{
    const float  x0    = (_xa < _xb) ? _xa : _xb;
    const float  x1    = (_xa < _xb) ? _xb : _xa;
    const size_t first = (size_t)x0;
    const float  from  = x0 - (float)first;
    const float  to    = x1 - (float)first;

    if (to <= 1.0f)
    {
        const float right = 1.0f - (0.5f * (from + to));

        _sums[first]      += _down * right;
        _sums[first + 1u] += _down * (1.0f - right);

        return;
    }

    const float  step = _down / (x1 - x0);  // cover a column
    const size_t last = first + (size_t)ceilf(to) - 1u;
    const float  past = x1 - (float)last;   // how far into the last column
    const float  head = 0.5f * step * (1.0f - from) * (1.0f - from);
    const float  tail = 0.5f * step * past * past;

    _sums[first] += head;

    if (last == (first + 1u))
    {
        _sums[last]      += _down - head - tail;
        _sums[last + 1u] += tail;

        return;
    }

    // what the second column adds makes its cover the even one's
    const float second = step * (1.5f - from);

    _sums[first + 1u] += second - head;

    for (size_t column = first + 2u; column < last; ++column)
    {
        _sums[column] += step;
    }

    const float before = second + (step * (float)(last - first - 2u));

    _sums[last]      += _down - before - tail;
    _sums[last + 1u] += tail;

    return;
}

/**
 * @brief How much a sum covers of its pixel.
 *
 * @param[in] _sum   the sum.
 * @param[in] _rule  what a path that crosses itself encloses.
 * @return 0 to 255.
 */
static
uint8_t
d_internal_raster2d_amount(
    float               _sum,
    enum dj_path2d_rule _rule
)
{
    float part = fabsf(_sum);

    // up to 1 and back down again, and so on
    if (_rule == D_PATH2D_EVENODD)
    {
        part -= 2.0f * floorf(part / 2.0f);
        part  = (part > 1.0f) ? (2.0f - part) : part;
    }

    return (part >= 1.0f) ? (uint8_t)255u : (uint8_t)((part * 255.0f) + 0.5f);
}

/**
 * @brief Gives the runs of one row, and clears its sums.
 *
 * @param[in,out] _raster   the raster.
 * @param[in]     _y        the row.
 * @param[in]     _low      the first column with a sum.
 * @param[in]     _high     the last.
 * @param[in]     _rule     what a path that crosses itself encloses.
 * @param[in]     _run      takes each run that is covered at all.
 * @param[in]     _context  passed to it.
 */
static
void
d_internal_raster2d_row(
    struct dj_raster2d*         _raster,
    long                        _y,
    size_t                      _low,
    size_t                      _high,
    enum dj_path2d_rule         _rule,
    dj_internal_raster2d_run_fn _run,
    void*                       _context
)
{
    const size_t width = (size_t)(_raster->x1 - _raster->x0);
    float        sum   = 0.0f;
    size_t       at    = _low;

    while (at < width)
    {
        size_t next = at + 1u;

        sum              += _raster->sums[at];
        _raster->sums[at] = 0.0f;

        // past the last sum the row goes on as it is
        if (at >= _high)
        {
            next = width;
        }

        while ( (next < width) &&
                (_raster->sums[next] == 0.0f) )
        {
            next += 1u;
        }

        const uint8_t amount = d_internal_raster2d_amount(sum,
                                                          _rule);

        if (amount > 0u)
        {
            _run(_context,
                 _raster->x0 + (long)at,
                 _y,
                 next - at,
                 amount);
        }

        at = next;
    }

    _raster->sums[width]      = 0.0f;
    _raster->sums[width + 1u] = 0.0f;

    return;
}

/**
 * @brief Adds what a row's lines change to its sums.
 *
 * @param[in,out] _raster  the raster; its live lines are those that cross the
 *                         row, and are left as those that go on past it.
 * @param[in]     _live    how many cross the row.
 * @param[in]     _top     where the row begins.
 * @param[out]    _low     receives the first column with a sum.
 * @param[out]    _high    receives the last.
 * @return how many go on into the next row.
 */
static
size_t
d_internal_raster2d_cross(
    struct dj_raster2d* _raster,
    size_t              _live,
    double              _top,
    size_t*             _low,
    size_t*             _high
)
{
    const double left  = (double)_raster->x0;
    const double width = (double)(_raster->x1 - _raster->x0);
    const double end   = _top + 1.0;
    size_t       kept  = 0u;

    *_low  = (size_t)width;
    *_high = 0u;

    for (size_t at = 0u; at < _live; ++at)
    {
        const struct dj_raster2d_edge* edge =
            &_raster->edges[_raster->live[at]];
        const double                   ya   =
            (edge->y0 > _top) ? edge->y0 : _top;
        const double                   yb   = (edge->y1 < end) ? edge->y1 : end;
        const double                   xa   =
            (edge->x0 + ((ya - edge->y0) * edge->slope)) - left;
        const double                   xb   =
            (edge->x0 + ((yb - edge->y0) * edge->slope)) - left;

        // rounding may have put it a hair past a wall
        const float  a     =
            (float)((xa < 0.0) ? 0.0 : (xa > width) ? width : xa);
        const float  b     =
            (float)((xb < 0.0) ? 0.0 : (xb > width) ? width : xb);
        const size_t first = (size_t)((a < b) ? a : b);
        const size_t last  = (size_t)((a < b) ? b : a) + 1u;

        d_internal_raster2d_add(_raster->sums,
                                a,
                                b,
                                (float)(yb - ya) * edge->sign);
        *_low  = (first < *_low) ? first : *_low;
        *_high = (last > *_high) ? last : *_high;

        // one that goes on into the next row
        if (edge->y1 > end)
        {
            _raster->live[kept++] = _raster->live[at];
        }
    }

    return kept;
}

/**
 * @brief Gives every run of pixels the lines taken cover.
 *
 * @param[in,out] _raster   the raster; lost where memory runs out.
 * @param[in]     _rule     what a path that crosses itself encloses.
 * @param[in]     _run      takes each run that is covered at all.
 * @param[in]     _context  passed to it.
 */
static
void
d_internal_raster2d_scan(
    struct dj_raster2d*         _raster,
    enum dj_path2d_rule         _rule,
    dj_internal_raster2d_run_fn _run,
    void*                       _context
)
{
    // a clip of nothing has no lines in it
    if ( (_raster->lost) ||
         (_raster->edge_count == 0u) )
    {
        return;
    }

    const size_t rows   = (size_t)(_raster->y1 - _raster->y0);
    const size_t width  = (size_t)(_raster->x1 - _raster->x0);
    const size_t before = _raster->sum_capacity;
    void*        sums   = _raster->sums;
    size_t       live   = 0u;

    if ( (!d_internal_raster2d_sort(_raster,
                                    rows)) ||
         (!d_internal_raster2d_room(&sums,
                                    &_raster->sum_capacity,
                                    width + 3u,
                                    sizeof(float))) )
    {
        _raster->lost = true;

        return;
    }

    _raster->sums = (float*)sums;

    // the sums are left clear by every row; new ones are cleared here
    if (_raster->sum_capacity > before)
    {
        memset(_raster->sums,
               0,
               _raster->sum_capacity * sizeof(float));
    }

    for (size_t row = 0u; row < rows; ++row)
    {
        size_t low  = 0u;
        size_t high = 0u;

        for (uint32_t at = _raster->rows[row];
             at < _raster->rows[row + 1u];
             ++at)
        {
            _raster->live[live++] = _raster->order[at];
        }

        if (live > 0u)
        {
            live = d_internal_raster2d_cross(_raster,
                                             live,
                                             (double)_raster->y0 + (double)row,
                                             &low,
                                             &high);
            d_internal_raster2d_row(_raster,
                                    _raster->y0 + (long)row,
                                    low,
                                    high,
                                    _rule,
                                    _run,
                                    _context);
        }
    }

    return;
}

/**
 * @brief Paints a run: what d_raster2d_fill gives the scan.
 *
 * @param[in] _context  the brush.
 * @param[in] _x        the first column.
 * @param[in] _y        the row.
 * @param[in] _count    how many pixels.
 * @param[in] _amount   how much of each is covered.
 */
static
void
d_internal_raster2d_paint_run(
    void*   _context,
    long    _x,
    long    _y,
    size_t  _count,
    uint8_t _amount
)
{
    d_raster2d_internal_brush_run((const struct dj_raster2d_brush*)_context,
                                  _x,
                                  _y,
                                  _count,
                                  NULL,
                                  _amount);

    return;
}

/**
 * @brief Notes a run in a mask: what d_raster2d_cover gives the scan.
 *
 * @param[in] _context  the mask.
 * @param[in] _x        the first column.
 * @param[in] _y        the row.
 * @param[in] _count    how many pixels.
 * @param[in] _amount   how much of each is covered.
 */
static
void
d_internal_raster2d_note_run(
    void*   _context,
    long    _x,
    long    _y,
    size_t  _count,
    uint8_t _amount
)
{
    struct dj_mask2d* mask = (struct dj_mask2d*)_context;

    memset(
        mask->cover + ((size_t)(_y - mask->y) * mask->width) +
           (size_t)(_x - mask->x),
        _amount,
        _count);

    return;
}

/**
 * @brief A box's sides at the nearest whole pixels, no farther out than some
 *        others.
 *
 * @param[in]     _box     the box.
 * @param[in]     _out     true to round each side outward, false to the
 *                         nearest.
 * @param[in,out] _raster  the raster, whose clip is the farthest it may be;
 *                         receives it. Where they are apart the clip holds
 *                         nothing.
 */
static
void
d_internal_raster2d_hold(
    struct dj_rect2d    _box,
    bool                _out,
    struct dj_raster2d* _raster
)
{
    const double x0    = (_out) ? floor(_box.x0) : floor(_box.x0 + 0.5);
    const double y0    = (_out) ? floor(_box.y0) : floor(_box.y0 + 0.5);
    const double x1    = (_out) ? ceil(_box.x1) : floor(_box.x1 + 0.5);
    const double y1    = (_out) ? ceil(_box.y1) : floor(_box.y1 + 0.5);
    const long   far_x = _raster->x1;
    const long   far_y = _raster->y1;

    // compared before they are made whole, so that none is past a long
    _raster->x1 =
        (x1 < (double)far_x)
        ? ((x1 > (double)_raster->x0) ? (long)x1 : _raster->x0)
        : far_x;
    _raster->y1 =
        (y1 < (double)far_y)
        ? ((y1 > (double)_raster->y0) ? (long)y1 : _raster->y0)
        : far_y;
    _raster->x0 =
        (x0 > (double)_raster->x0)
        ? ((x0 < (double)_raster->x1) ? (long)x0 : _raster->x1)
        : _raster->x0;
    _raster->y0 =
        (y0 > (double)_raster->y0)
        ? ((y0 < (double)_raster->y1) ? (long)y0 : _raster->y1)
        : _raster->y0;

    return;
}


//==============================================================================
// 2.  RASTERS
//==============================================================================

/*
d_raster2d_init
  No memory until the first shape.
*/
void
d_raster2d_init(
    struct dj_raster2d*  _raster,
    struct dj_surface2d* _surface
)
{
    memset(_raster,
           0,
           sizeof(*_raster));
    _raster->surface = _surface;
    _raster->edges   = NULL;
    _raster->order   = NULL;
    _raster->live    = NULL;
    _raster->rows    = NULL;
    _raster->sums    = NULL;
    d_path2d_init(&_raster->outline);
    d_raster2d_clip(_raster,
                    NULL,
                    NULL);

    return;
}

/*
d_raster2d_release
  Accepts NULL, as free does.
*/
void
d_raster2d_release(
    struct dj_raster2d* _raster
)
{
    if (!_raster)
    {
        return;
    }

    free(_raster->edges);
    free(_raster->order);
    free(_raster->live);
    free(_raster->rows);
    free(_raster->sums);
    d_path2d_release(&_raster->outline);
    d_raster2d_init(_raster,
                    _raster->surface);

    return;
}

/*
d_raster2d_is_whole
  What a failed growth left.
*/
bool
d_raster2d_is_whole(
    const struct dj_raster2d* _raster
)
{
    return (!_raster->lost);
}

/*
d_raster2d_clip
  The surface, held to the box.
*/
void
d_raster2d_clip(
    struct dj_raster2d*     _raster,
    const struct dj_rect2d* _box,
    const struct dj_mask2d* _mask
)
{
    _raster->x0   = 0;
    _raster->y0   = 0;
    _raster->x1   = (long)_raster->surface->width;
    _raster->y1   = (long)_raster->surface->height;
    _raster->mask = _mask;

    if (_box)
    {
        d_internal_raster2d_hold(*_box,
                                 false,
                                 _raster);
    }

    return;
}


//==============================================================================
// 3.  DRAWING
//==============================================================================

/*
d_raster2d_fill
  The path's lines, then their runs, painted. Memory that ran out leaves the
shape out whole, and the raster lost.
*/
void
d_raster2d_fill(
    struct dj_raster2d*       _raster,
    const struct dj_path2d*   _path,
    const struct dj_affine2d* _by,
    enum dj_path2d_rule       _rule,
    const struct dj_paint2d*  _paint,
    double                    _opacity
)
{
    const struct dj_affine2d by   = (_by) ? *_by : d_affine2d_identity();
    const bool               lost = _raster->lost;
    struct dj_raster2d_brush brush;  // filled before it is read

    d_raster2d_internal_brush_make(&brush,
                                   _raster->surface,
                                   _raster->mask,
                                   _paint,
                                   &by,
                                   _opacity);

    if ( (brush.none)                  ||
         (_raster->x0 >= _raster->x1)  ||
         (_raster->y0 >= _raster->y1) )
    {
        return;
    }

    _raster->lost = !d_path2d_is_whole(_path);
    d_internal_raster2d_take(_raster,
                             _path,
                             &by);
    d_internal_raster2d_scan(_raster,
                             _rule,
                             d_internal_raster2d_paint_run,
                             &brush);
    _raster->lost = ( (_raster->lost) ||
                      (lost) );

    return;
}

/*
d_raster2d_stroke
  The pen's shape in the path's own space, then filled.
*/
void
d_raster2d_stroke(
    struct dj_raster2d*            _raster,
    const struct dj_path2d*        _path,
    const struct dj_affine2d*      _by,
    const struct dj_path2d_stroke* _stroke,
    const struct dj_paint2d*       _paint,
    double                         _opacity
)
{
    const double scale = (_by) ? d_affine2d_scale_of(_by) : 1.0;

    if (!(scale > 0.0))
    {
        return;
    }

    d_path2d_clear(&_raster->outline);
    (void)d_path2d_outline(_path,
                           _stroke,
                           STRAY / scale,
                           &_raster->outline);
    d_raster2d_fill(_raster,
                    &_raster->outline,
                    _by,
                    D_PATH2D_NONZERO,
                    _paint,
                    _opacity);

    return;
}

/*
d_raster2d_cover
  The raster's clip, for as long as this takes, is the box of what the path
covers, no farther out than the margin past its own; and the mask that much
larger again.
*/
bool
d_raster2d_cover(
    struct dj_raster2d*       _raster,
    const struct dj_path2d*   _path,
    const struct dj_affine2d* _by,
    enum dj_path2d_rule       _rule,
    size_t                    _margin,
    struct dj_mask2d*         _out
)
{
    const struct dj_affine2d by     = (_by) ? *_by : d_affine2d_identity();
    const struct dj_rect2d   box    = d_affine2d_apply_rect(
                                          &by,
                                          d_path2d_bounds(_path));
    const struct dj_raster2d kept   = *_raster;
    const long               margin = (long)_margin;

    _raster->x0 -= margin;
    _raster->y0 -= margin;
    _raster->x1 += margin;
    _raster->y1 += margin;
    d_internal_raster2d_hold(box,
                             true,
                             _raster);

    const size_t width  = (size_t)(_raster->x1 - _raster->x0);
    const size_t height = (size_t)(_raster->y1 - _raster->y0);
    const bool   none   = ( (width == 0u)   ||
                            (height == 0u)  ||
                            (d_rect2d_is_none(box)) );
    bool         made   = (none) ? d_mask2d_init(_out,
                                                 _raster->x0,
                                                 _raster->y0,
                                                 0u,
                                                 0u) : d_mask2d_init(
        _out,
        _raster->x0 - margin,
        _raster->y0 - margin,
        width + (2u * _margin),
        height + (2u * _margin));

    if ( (made) &&
         (!none) )
    {
        _raster->lost = !d_path2d_is_whole(_path);
        d_internal_raster2d_take(_raster,
                                 _path,
                                 &by);
        d_internal_raster2d_scan(_raster,
                                 _rule,
                                 d_internal_raster2d_note_run,
                                 _out);
        made = !_raster->lost;
    }

    if (!made)
    {
        d_mask2d_release(_out);
    }

    _raster->x0   = kept.x0;
    _raster->y0   = kept.y0;
    _raster->x1   = kept.x1;
    _raster->y1   = kept.y1;
    _raster->lost = kept.lost;

    return made;
}

/*
d_raster2d_paint_mask
  Each of the mask's rows that is within the clip, as a run unevenly covered.
*/
void
d_raster2d_paint_mask(
    struct dj_raster2d*      _raster,
    const struct dj_mask2d*  _mask,
    long                     _dx,
    long                     _dy,
    const struct dj_paint2d* _paint,
    double                   _opacity
)
{
    const long               left  = _mask->x + _dx;
    const long               top   = _mask->y + _dy;
    const long               right = left + (long)_mask->width;
    const long               end   = top + (long)_mask->height;
    const long               x0    = (left > _raster->x0) ? left : _raster->x0;
    const long               y0    = (top > _raster->y0) ? top : _raster->y0;
    const long               x1    =
        (right < _raster->x1) ? right : _raster->x1;
    const long               y1    = (end < _raster->y1) ? end : _raster->y1;
    struct dj_raster2d_brush brush;  // filled before it is read

    d_raster2d_internal_brush_make(&brush,
                                   _raster->surface,
                                   _raster->mask,
                                   _paint,
                                   NULL,
                                   _opacity);

    if ( (brush.none) ||
         (x0 >= x1) )
    {
        return;
    }

    for (long y = y0; y < y1; ++y)
    {
        const uint8_t* cover =
            _mask->cover + ((size_t)(y - top) * _mask->width) +
            (size_t)(x0 - left);

        d_raster2d_internal_brush_run(&brush,
                                      x0,
                                      y,
                                      (size_t)(x1 - x0),
                                      cover,
                                      0u);
    }

    return;
}

/*
d_raster2d_draw_surface
  The other surface's box, filled with it.
*/
void
d_raster2d_draw_surface(
    struct dj_raster2d*        _raster,
    const struct dj_surface2d* _other,
    const struct dj_affine2d*  _place,
    double                     _opacity
)
{
    const struct dj_paint2d paint = d_paint2d_surface(_other,
                                                      d_affine2d_identity());

    d_path2d_clear(&_raster->outline);
    d_path2d_add_rect(&_raster->outline,
                      d_rect2d_make(0.0,
                                    0.0,
                                    (double)_other->width,
                                    (double)_other->height));
    d_raster2d_fill(_raster,
                    &_raster->outline,
                    _place,
                    D_PATH2D_NONZERO,
                    &paint,
                    _opacity);

    return;
}
