/*******************************************************************************
* djinterp [chart]                                                  chart_mark.c
*
*   Dots, lines, areas, boxes, rules and words, by a pen (chart_mark.h).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/chart/c/chart_mark.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.26
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/chart/c/chart_mark.h"  // its header
// std
#include <math.h>     // fabs, fmax, fmin, round
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
#include <stdlib.h>   // free, malloc
// djinterp
#include "../../../../../inc/djinterp/modules/render/c/path2d_shapes.h"  // d_path2d_add_course
#include "../../../../../inc/djinterp/modules/render/c/text2d.h"  // d_text2d_width
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t


//==============================================================================
// 1.  MARKS
//==============================================================================

/**
 * @brief Draws a dot, or another symbol, at each row.
 *
 * @param[in] _mark   the mark.
 * @param[in] _pen    the pen.
 * @param[in] _rows   which rows.
 * @param[in] _count  how many.
 */
static
void
d_internal_chart_draw_dots(
    const struct dj_chart_mark* _mark,
    const struct dj_chart_pen*  _pen,
    const uint32_t*             _rows,
    uint32_t                    _count
)
{
    const double common = (_mark->size > 0.0) ? _mark->size : 4.5;

    for (uint32_t at = 0u; at < _count; ++at)
    {
        const uint32_t          row  = _rows[at];
        const double            size = d_chart_pen_much(_pen,
                                                        D_CHART_SIZE,
                                                        row,
                                                        common);
        struct dj_point2d       place;
        struct dj_scene2d_item* dot;

        if ( (!(size > 0.0)) ||
             (!d_chart_pen_point(_pen,
                                 row,
                                 &place)) )
        {
            continue;
        }

        if (d_chart_pen_shape(_pen,
                              row) == (uint32_t)D_PATH2D_SYMBOL_CIRCLE)
        {
            dot = d_scene2d_circle(_pen->scene,
                                   place.x,
                                   place.y,
                                   fmax(1.0,
                                        size));
        }
        else
        {
            struct dj_path2d path;

            d_path2d_init(&path);
            d_path2d_add_symbol(&path,
                                d_chart_pen_shape(_pen,
                                                  row),
                                place.x,
                                place.y,
                                fmax(1.0,
                                     size));
            dot = d_chart_pen_path(_pen,
                                   &path);
        }

        dot->fill = d_chart_pen_paint(_mark,
                                      _pen,
                                      row);

        // a little paper about one that others may lie on
        if (size >= 4.0)
        {
            dot->stroke = d_scene2d_stroke_of(_pen->look->paper,
                                              1.0);
        }

        d_chart_pen_done(_mark,
                         _pen,
                         row,
                         dot);
    }

    return;
}

/*
d_chart_dots
  What nothing is said of is in the middle.
*/
struct dj_chart_mark
d_chart_dots(void)
{
    struct dj_chart_mark mark = d_chart_mark_of("dots",
                                                &d_internal_chart_draw_dots);

    mark.needs = 0u;

    return mark;
}

/**
 * @brief Where a word goes that is said of a row: over the end of what stands
 *        there, beside it, or in the middle.
 *
 * @param[in]  _mark    the mark.
 * @param[in]  _pen     the pen.
 * @param[in]  _row     the row.
 * @param[in]  _place   where the row is.
 * @param[out] _anchor  which end of the word is there.
 * @return it: its baseline.
 */
static
struct dj_point2d
d_internal_chart_word_at(
    const struct dj_chart_mark* _mark,
    const struct dj_chart_pen*  _pen,
    uint32_t                    _row,
    struct dj_point2d           _place,
    enum dj_scene2d_anchor*     _anchor
)
{
    const double             text =
        (_mark->size > 0.0) ? _mark->size : _pen->look->text;
    const enum dj_chart_lies x    = d_chart_pen_lies(_pen,
                                                     D_CHART_WAY_X);
    const enum dj_chart_lies y    = d_chart_pen_lies(_pen,
                                                     D_CHART_WAY_Y);
    struct dj_point2d        at   = _place;

    *_anchor = D_SCENE2D_ANCHOR_MIDDLE;

    if ( (_pen->amount == 0)     &&
         (x == D_CHART_LIES_AT)  &&
         (!_mark->inside) )
    {
        // out of the far end of a bar that lies
        const bool back =
            (d_chart_pen_share(_pen,
                               D_CHART_X,
                               _row) <
             d_chart_scale_ground(_pen->scales[D_CHART_SCALE_X]));

        *_anchor = (back) ? D_SCENE2D_ANCHOR_END : D_SCENE2D_ANCHOR_START;
        at.x    += (back) ? -6.0 : 6.0;
        at.y    += text * 0.35;
    }
    else if ( (y == D_CHART_LIES_AT) &&
              (!_mark->inside) )
    {
        const bool under =
            ( (_pen->amount == 1) &&
              (d_chart_pen_share(_pen,
                                 D_CHART_Y,
                                 _row) <
               d_chart_scale_ground(_pen->scales[D_CHART_SCALE_Y])) );

        at.y += (under) ? (text + 3.0) : -6.0;
    }
    else
    {
        at.y += text * 0.35;
    }

    at.x += _mark->dx;
    at.y += _mark->dy;

    return at;
}

/**
 * @brief Writes what a row says, at each.
 *
 * @param[in] _mark   the mark.
 * @param[in] _pen    the pen.
 * @param[in] _rows   which rows.
 * @param[in] _count  how many.
 */
static
void
d_internal_chart_draw_words(
    const struct dj_chart_mark* _mark,
    const struct dj_chart_pen*  _pen,
    const uint32_t*             _rows,
    uint32_t                    _count
)
{
    const double text = (_mark->size > 0.0) ? _mark->size : _pen->look->text;

    for (uint32_t at = 0u; at < _count; ++at)
    {
        const uint32_t         row  = _rows[at];
        char                   shown[D_CHART_WORD];
        const size_t           size = d_chart_pen_text(_mark,
                                                       _pen,
                                                       row,
                                                       shown);
        struct dj_point2d      place;
        enum dj_scene2d_anchor anchor;

        if ( (size == 0u) ||
             (!d_chart_pen_point(_pen,
                                 row,
                                 &place)) )
        {
            continue;
        }

        place = d_internal_chart_word_at(_mark,
                                         _pen,
                                         row,
                                         place,
                                         &anchor);

        const double wide = d_text2d_width(shown,
                                           size,
                                           text,
                                           400);
        const double left =
            place.x - ((anchor == D_SCENE2D_ANCHOR_START)
                       ? 0.0
                       : (anchor == D_SCENE2D_ANCHOR_END)
                       ? wide
                       : (wide / 2.0));

        if ( (_mark->sparse)  &&
             (_pen->labels)   &&
             (!d_labels2d_try(_pen->labels,
                              d_rect2d_make(left,
                                            place.y - (text * 0.8),
                                            wide,
                                            text),
                              1.0)) )
        {
            continue;
        }

        struct dj_scene2d_item*       word  = d_scene2d_text(_pen->scene,
                                                             place.x,
                                                             place.y,
                                                             shown,
                                                             size,
                                                             text,
                                                             400,
                                                             anchor);
        const struct dj_scene2d_paint paint = d_chart_pen_paint(_mark,
                                                                _pen,
                                                                row);

        word->fill =
            ( (_mark->inside) &&
              (d_chart_pen_has(_pen,
                               D_CHART_COLOR)) )
            ? d_look2d_on(paint.color)
            : paint;
        d_chart_pen_done(_mark,
                         _pen,
                         row,
                         word);
        word->role = _pen->look->roles.label;
    }

    return;
}

/*
d_chart_words
  In the ink of the look, whatever they are said of.
*/
struct dj_chart_mark
d_chart_words(void)
{
    struct dj_chart_mark mark = d_chart_mark_of("words",
                                                &d_internal_chart_draw_words);

    mark.needs       = 1u << (uint32_t)D_CHART_TEXT;
    mark.spills      = true;
    mark.ink         = D_CHART_INK_FIRST;
    mark.format.trim = true;

    return mark;
}

/**
 * @brief Where along the way that a line goes its rows are, and how far out.
 *
 * @param[in]  _pen  the pen.
 * @param[in]  _row  the row.
 * @param[out] _out  its parts.
 * @return false for a row that has no place, where a line breaks.
 */
static
bool
d_internal_chart_run_at(
    const struct dj_chart_pen* _pen,
    uint32_t                   _row,
    struct dj_point2d*         _out
)
{
    _out->x = d_chart_pen_part(_pen,
                               D_CHART_WAY_X,
                               _row);
    _out->y = d_chart_pen_part(_pen,
                               D_CHART_WAY_Y,
                               _row);

    return ( (d_chart_is_number(_out->x)) &&
             (d_chart_is_number(_out->y)) );
}

// STRIP
//   constant: how wide a strip of the picture is, of which a line shows no more
// than where it comes in, how far it goes each way, and where it leaves.
#define STRIP 0.25

/**
 * @brief Leaves out of a line what is not seen of it: of many points that are
 *        one after another in one narrow strip across its way, all but four.
 *
 * @param[in,out] _places  the points, in the picture.
 * @param[in]     _count   how many.
 * @param[in]     _up      whether the line goes up and down, and not from side
 *                         to side.
 * @return how many are left; the first and the last are the same.
 */
static
uint32_t
d_internal_chart_thin(
    struct dj_point2d* _places,
    uint32_t           _count,
    bool               _up
)
{
    uint32_t kept = 0u;
    uint32_t at   = 0u;

    while (at < _count)
    {
        const double strip =
            floor(((_up) ? _places[at].x : _places[at].y) / STRIP);
        uint32_t     low   = at;
        uint32_t     high  = at;
        uint32_t     end   = at + 1u;

        while ( (end < _count) &&
                (floor(((_up)
                        ? _places[end].x
                        : _places[end].y) / STRIP) == strip) )
        {
            const double out = (_up) ? _places[end].y : _places[end].x;

            low  =
                (out < ((_up) ? _places[low].y : _places[low].x)) ? end : low;
            high =
                (out > ((_up) ? _places[high].y : _places[high].x))
                ? end
                : high;
            ++end;
        }

        const uint32_t seen[4] =
            { at, (low < high) ? low : high, (low < high) ? high : low,
              end - 1u };

        // each once, in the order they had
        for (uint32_t each = 0u; each < 4u; ++each)
        {
            if ( (each == 0u) ||
                 (seen[each] != seen[each - 1u]) )
            {
                _places[kept++] = _places[seen[each]];
            }
        }

        at = end;
    }

    return kept;
}

/**
 * @brief Goes on through some points as a line of a mark does.
 *
 * @param[in]     _mark    the mark.
 * @param[in]     _pen     the pen.
 * @param[in]     _parts   the points, in parts, the first where the path is.
 * @param[out]    _places  as many places.
 * @param[in]     _count   how many.
 * @param[in,out] _path    the path.
 */
static
void
d_internal_chart_go(
    const struct dj_chart_mark* _mark,
    const struct dj_chart_pen*  _pen,
    const struct dj_point2d*    _parts,
    struct dj_point2d*          _places,
    uint32_t                    _count,
    struct dj_path2d*           _path
)
{
    // between two names there is nothing for a line to bend along
    const enum dj_chart_way wide  = _pen->space->wide;
    const bool              named =
        (d_chart_pen_lies(_pen,
                          wide) == D_CHART_LIES_NAMED);

    if ( (_pen->space->bends) &&
         (!named) )
    {
        d_chart_space_run(_pen->space,
                          _pen->plot,
                          _parts,
                          _count,
                          _path);

        return;
    }

    for (uint32_t at = 0u; at < _count; ++at)
    {
        _places[at] = d_chart_pen_place(_pen,
                                        _parts[at].x,
                                        _parts[at].y);
    }

    if (_pen->space->bends)
    {
        for (uint32_t at = 1u; at < _count; ++at)
        {
            d_path2d_line_to(_path,
                             _places[at].x,
                             _places[at].y);
        }

        return;
    }

    const uint32_t count  = d_internal_chart_thin(
        _places,
        _count,
        (d_chart_pen_out(_pen) == D_CHART_WAY_Y));
    // a curve is for points one after another to the right
    bool           onward = (_mark->course != D_PATH2D_COURSE_STRAIGHT);

    for (uint32_t at = 1u; ( (onward) &&
                             (at < count) ); ++at)
    {
        onward =
            ( ((_places[1].x - _places[0].x) *
               (_places[at].x - _places[at - 1u].x)) > 0.0 );
    }

    d_path2d_add_course(_path,
                        _places,
                        count,
                        (onward) ? _mark->course : D_PATH2D_COURSE_STRAIGHT);

    return;
}

/**
 * @brief Whether a line goes back to where it begins: through names that are
 *        all round a plot.
 *
 * @param[in] _pen    the pen.
 * @param[in] _whole  whether every row has a place.
 * @param[in] _count  how many rows there are.
 * @return true if so.
 */
static
bool
d_internal_chart_closes(
    const struct dj_chart_pen* _pen,
    bool                       _whole,
    uint32_t                   _count
)
{
    return ( (_whole)                           &&
             (_count > 2u)                      &&
             (_pen->space->closes)              &&
             (fabs(_pen->space->sweep) >= 1.0)  &&
             (d_chart_pen_lies(_pen,
                               _pen->space->wide) == D_CHART_LIES_NAMED) );
}

/**
 * @brief Draws a line through some rows, broken where one has no place.
 *
 * @param[in] _mark   the mark.
 * @param[in] _pen    the pen.
 * @param[in] _rows   which rows.
 * @param[in] _count  how many.
 */
static
void
d_internal_chart_draw_lines(
    const struct dj_chart_mark* _mark,
    const struct dj_chart_pen*  _pen,
    const uint32_t*             _rows,
    uint32_t                    _count
)
{
    struct dj_point2d* points =
        (struct dj_point2d*)malloc((((size_t)_count * 2u) + 2u) *
                                   sizeof(struct dj_point2d));
    struct dj_path2d   path;
    uint32_t           held   = 0u;
    bool               whole  = true;

    if (!points)
    {
        _pen->scene->lost = true;

        return;
    }

    d_path2d_init(&path);

    for (uint32_t at = 0u; at <= _count; ++at)
    {
        if ( (at < _count) &&
             (d_internal_chart_run_at(_pen,
                                      _rows[at],
                                      &points[held])) )
        {
            ++held;

            continue;
        }

        whole = ( (whole) &&
                  (at == _count) );

        if (held > 0u)
        {
            const struct dj_point2d first = d_chart_pen_place(_pen,
                                                              points[0].x,
                                                              points[0].y);

            d_path2d_move_to(&path,
                             first.x,
                             first.y);
            d_internal_chart_go(_mark,
                                _pen,
                                points,
                                points + held,
                                held,
                                &path);
            held = ( (whole) ? held : 0u );
        }
    }

    if (d_internal_chart_closes(_pen,
                                whole,
                                held))
    {
        d_path2d_close(&path);
    }

    free(points);

    if ( (path.verb_count > 0u) ||
         (!d_path2d_is_whole(&path)) )
    {
        const struct dj_scene2d_stroke stroke = d_chart_pen_stroke(_mark,
                                                                   _pen,
                                                                   _rows[0]);
        struct dj_scene2d_item*        line   = d_chart_pen_path(_pen,
                                                                 &path);

        line->fill   = d_scene2d_paint_none();
        line->stroke = stroke;
        d_chart_pen_done(_mark,
                         _pen,
                         _rows[0],
                         line);
    }

    return;
}

/*
d_chart_lines
  Where nothing is said of order, in the order of what is along the chart.
*/
struct dj_chart_mark
d_chart_lines(void)
{
    struct dj_chart_mark mark = d_chart_mark_of("lines",
                                                &d_internal_chart_draw_lines);

    mark.joins = true;
    mark.key   = D_KEY2D_LINE;

    return mark;
}

/**
 * @brief Adds the outline of an area: along the one line, and back along the
 *        other.
 *
 * @param[in]     _mark    the mark.
 * @param[in]     _pen     the pen.
 * @param[in]     _far     the far line, in parts.
 * @param[in,out] _near    the near one, which is turned about.
 * @param[out]    _places  as many places.
 * @param[in]     _count   how many points each has.
 * @param[in]     _closed  whether each goes back to where it begins.
 * @param[in,out] _path    the path.
 */
static
void
d_internal_chart_area(
    const struct dj_chart_mark* _mark,
    const struct dj_chart_pen*  _pen,
    const struct dj_point2d*    _far,
    struct dj_point2d*          _near,
    struct dj_point2d*          _places,
    uint32_t                    _count,
    bool                        _closed,
    struct dj_path2d*           _path
)
{
    struct dj_point2d       turn[2];
    const struct dj_point2d first = d_chart_pen_place(_pen,
                                                      _far[0].x,
                                                      _far[0].y);

    for (uint32_t at = 0u; at < (_count / 2u); ++at)
    {
        const struct dj_point2d other = _near[at];

        _near[at]                 = _near[(_count - 1u) - at];
        _near[(_count - 1u) - at] = other;
    }

    d_path2d_move_to(_path,
                     first.x,
                     first.y);
    d_internal_chart_go(_mark,
                        _pen,
                        _far,
                        _places,
                        _count,
                        _path);
    turn[0] = _far[_count - 1u];
    turn[1] = _near[0];

    if (_closed)
    {
        // all round a plot the one line is about the other
        const struct dj_point2d inner = d_chart_pen_place(_pen,
                                                          _near[0].x,
                                                          _near[0].y);

        d_path2d_close(_path);
        d_path2d_move_to(_path,
                         inner.x,
                         inner.y);
    }
    else
    {
        d_chart_space_run(_pen->space,
                          _pen->plot,
                          turn,
                          2u,
                          _path);
    }

    d_internal_chart_go(_mark,
                        _pen,
                        _near,
                        _places,
                        _count,
                        _path);
    d_path2d_close(_path);

    return;
}

/**
 * @brief Draws the area between two lines, the one 0 where only one is said.
 *
 * @param[in] _mark   the mark.
 * @param[in] _pen    the pen.
 * @param[in] _rows   which rows.
 * @param[in] _count  how many.
 */
static
void
d_internal_chart_draw_areas(
    const struct dj_chart_mark* _mark,
    const struct dj_chart_pen*  _pen,
    const uint32_t*             _rows,
    uint32_t                    _count
)
{
    const enum dj_chart_way out    = d_chart_pen_out(_pen);
    const enum dj_chart_way along  =
        (out == D_CHART_WAY_X) ? D_CHART_WAY_Y : D_CHART_WAY_X;
    struct dj_chart_mark    reach  = *_mark;
    struct dj_point2d*      points =
        (struct dj_point2d*)malloc((((size_t)_count * 3u) + 3u) *
                                   sizeof(struct dj_point2d));
    struct dj_path2d        path;
    uint32_t                held   = 0u;

    if (!points)
    {
        _pen->scene->lost = true;

        return;
    }

    reach.stands = true;
    d_path2d_init(&path);

    for (uint32_t at = 0u; at <= _count; ++at)
    {
        double       from = 0.0;
        double       to   = 0.0;
        const double part = (at < _count) ? d_chart_pen_part(_pen,
                                                             along,
                                                             _rows[at]) : 0.0;

        if ( (at < _count)              &&
             (d_chart_is_number(part))  &&
             (d_chart_pen_reach(&reach,
                                _pen,
                                out,
                                _rows[at],
                                &from,
                                &to)) )
        {
            // the far line from the first on, and the near one after it
            points[held].x          = (along == D_CHART_WAY_X) ? part : to;
            points[held].y          = (along == D_CHART_WAY_X) ? to : part;
            points[_count + held].x = (along == D_CHART_WAY_X) ? part : from;
            points[_count + held].y = (along == D_CHART_WAY_X) ? from : part;
            ++held;

            continue;
        }

        if (held > 1u)
        {
            d_internal_chart_area(_mark,
                                  _pen,
                                  points,
                                  points + _count,
                                  points + ((size_t)_count * 2u),
                                  held,
                                  d_internal_chart_closes(_pen,
                                                          (held == _count),
                                                          held),
                                  &path);
        }

        held = 0u;
    }

    free(points);

    if ( (path.verb_count > 0u) ||
         (!d_path2d_is_whole(&path)) )
    {
        struct dj_scene2d_item* area = d_chart_pen_path(_pen,
                                                        &path);

        area->fill = d_chart_pen_paint(_mark,
                                       _pen,
                                       _rows[0]);
        d_chart_pen_done(_mark,
                         _pen,
                         _rows[0],
                         area);
        area->role = _pen->look->roles.under;
    }

    return;
}

/*
d_chart_areas
  Stacked, where the ends are those of a stack.
*/
struct dj_chart_mark
d_chart_areas(void)
{
    struct dj_chart_mark mark = d_chart_mark_of("areas",
                                                &d_internal_chart_draw_areas);

    mark.joins  = true;
    mark.stands = true;
    mark.key    = D_KEY2D_BOX;

    return mark;
}

/**
 * @brief Rounds the far corners of a bar that stands.
 *
 * @param[in]     _mark  the mark.
 * @param[in]     _pen   the pen.
 * @param[in]     _box   the box, in parts, from where it stands.
 * @param[in,out] _item  the box as it is drawn.
 */
static
void
d_internal_chart_box_round(
    const struct dj_chart_mark* _mark,
    const struct dj_chart_pen*  _pen,
    struct dj_rect2d            _box,
    struct dj_scene2d_item*     _item
)
{
    const double most  = fmin(_item->width,
                              _item->height) / 2.0;
    const double round = fmin(_mark->round,
                              most);

    if ( (_pen->space->bends) ||
         (!(round > 0.0)) )
    {
        return;
    }

    if (_pen->amount == 1)
    {
        const bool up = (_box.y1 > _box.y0);

        d_scene2d_corners(_pen->scene,
                          _item,
                          (up) ? round : 0.0,
                          (up) ? round : 0.0,
                          (up) ? 0.0 : round,
                          (up) ? 0.0 : round);
    }
    else if (_pen->amount == 0)
    {
        const bool on = (_box.x1 > _box.x0);

        d_scene2d_corners(_pen->scene,
                          _item,
                          (on) ? 0.0 : round,
                          (on) ? round : 0.0,
                          (on) ? round : 0.0,
                          (on) ? 0.0 : round);
    }

    return;
}

/**
 * @brief Draws a box at each row, from where to where it goes both ways.
 *
 * @param[in] _mark   the mark.
 * @param[in] _pen    the pen.
 * @param[in] _rows   which rows.
 * @param[in] _count  how many.
 */
static
void
d_internal_chart_draw_boxes(
    const struct dj_chart_mark* _mark,
    const struct dj_chart_pen*  _pen,
    const uint32_t*             _rows,
    uint32_t                    _count
)
{
    const bool stands =
        ( (_pen->amount >= 0) &&
          (d_chart_pen_stands(_mark,
                              _pen,
                              (enum dj_chart_way)_pen->amount)) );

    for (uint32_t at = 0u; at < _count; ++at)
    {
        const uint32_t          row = _rows[at];
        struct dj_rect2d        box;
        struct dj_scene2d_item* item;

        if ( (!d_chart_pen_reach(_mark,
                                 _pen,
                                 D_CHART_WAY_X,
                                 row,
                                 &box.x0,
                                 &box.x1)) ||
             (!d_chart_pen_reach(_mark,
                                 _pen,
                                 D_CHART_WAY_Y,
                                 row,
                                 &box.y0,
                                 &box.y1)) )
        {
            continue;
        }

        item       = d_chart_pen_box(_pen,
                                     box,
                                     _mark->apart);
        item->fill = d_chart_pen_paint(_mark,
                                       _pen,
                                       row);

        if (stands)
        {
            d_internal_chart_box_round(_mark,
                                       _pen,
                                       box,
                                       item);
        }

        d_chart_pen_done(_mark,
                         _pen,
                         row,
                         item);
    }

    return;
}

/*
d_chart_boxes
  What is a number and has no other end stands on 0.
*/
struct dj_chart_mark
d_chart_boxes(void)
{
    struct dj_chart_mark mark = d_chart_mark_of("boxes",
                                                &d_internal_chart_draw_boxes);

    mark.needs  = 0u;
    mark.stands = true;
    mark.fills  = true;
    mark.key    = D_KEY2D_BOX;

    return mark;
}

/*
d_chart_cells
  None of them stands on anything.
*/
struct dj_chart_mark
d_chart_cells(void)
{
    struct dj_chart_mark mark = d_chart_boxes();

    mark.name   = "cells";
    mark.stands = false;
    mark.whole  = true;

    return mark;
}

/**
 * @brief Whether a rule goes along x: where that has two ends, or nothing is
 *        said of it; where it stands along it; or where it lies across the room
 *        it has there.
 *
 * @param[in] _mark  the mark.
 * @param[in] _pen   the pen.
 * @return true if so, and false where it goes along y.
 */
static
bool
d_internal_chart_rule_across(
    const struct dj_chart_mark* _mark,
    const struct dj_chart_pen*  _pen
)
{
    const enum dj_chart_lies x = d_chart_pen_lies(_pen,
                                                  D_CHART_WAY_X);
    const enum dj_chart_lies y = d_chart_pen_lies(_pen,
                                                  D_CHART_WAY_Y);

    if ( (x == D_CHART_LIES_SPAN) ||
         (y == D_CHART_LIES_SPAN) )
    {
        return (x == D_CHART_LIES_SPAN);
    }

    if ( (x == D_CHART_LIES_ALL) ||
         (y == D_CHART_LIES_ALL) )
    {
        return (x == D_CHART_LIES_ALL);
    }

    return (_mark->stands) ? (_pen->amount == 0) : (_pen->amount != 0);
}

/**
 * @brief Draws a line at each row, from where to where it goes.
 *
 * @param[in] _mark   the mark.
 * @param[in] _pen    the pen.
 * @param[in] _rows   which rows.
 * @param[in] _count  how many.
 */
static
void
d_internal_chart_draw_rules(
    const struct dj_chart_mark* _mark,
    const struct dj_chart_pen*  _pen,
    const uint32_t*             _rows,
    uint32_t                    _count
)
{
    const bool both   =
        ( (d_chart_pen_lies(_pen,
                            D_CHART_WAY_X) == D_CHART_LIES_SPAN) &&
          (d_chart_pen_lies(_pen,
                            D_CHART_WAY_Y) == D_CHART_LIES_SPAN) );
    const bool across = ( (both) ||
                          (d_internal_chart_rule_across(_mark,
                                                        _pen)) );

    for (uint32_t at = 0u; at < _count; ++at)
    {
        const uint32_t    row = _rows[at];
        struct dj_point2d ends[2];
        struct dj_path2d  path;

        ends[0].x = d_chart_pen_part(_pen,
                                     D_CHART_WAY_X,
                                     row);
        ends[1].x = ends[0].x;
        ends[0].y = d_chart_pen_part(_pen,
                                     D_CHART_WAY_Y,
                                     row);
        ends[1].y = ends[0].y;

        if ( (across) &&
             (!d_chart_pen_reach(_mark,
                                 _pen,
                                 D_CHART_WAY_X,
                                 row,
                                 &ends[0].x,
                                 &ends[1].x)) )
        {
            continue;
        }

        if ( ( (!across) ||
               (both) ) &&
             (!d_chart_pen_reach(_mark,
                                 _pen,
                                 D_CHART_WAY_Y,
                                 row,
                                 &ends[0].y,
                                 &ends[1].y)) )
        {
            continue;
        }

        if ( (!d_chart_is_number(ends[0].x)) ||
             (!d_chart_is_number(ends[0].y)) )
        {
            continue;
        }

        const struct dj_point2d first = d_chart_pen_place(_pen,
                                                          ends[0].x,
                                                          ends[0].y);

        d_path2d_init(&path);
        d_path2d_move_to(&path,
                         first.x,
                         first.y);
        d_chart_space_run(_pen->space,
                          _pen->plot,
                          ends,
                          2u,
                          &path);

        const struct dj_scene2d_stroke stroke = d_chart_pen_stroke(_mark,
                                                                   _pen,
                                                                   row);
        struct dj_scene2d_item*        line   = d_chart_pen_path(_pen,
                                                                 &path);

        line->fill       = d_scene2d_paint_none();
        line->stroke     = stroke;
        line->stroke.cap = D_PATH2D_CAP_BUTT;
        d_chart_pen_done(_mark,
                         _pen,
                         row,
                         line);
        line->role = _pen->look->roles.rule;
    }

    return;
}

/*
d_chart_rules
  Along the way that is said to go somewhere.
*/
struct dj_chart_mark
d_chart_rules(void)
{
    struct dj_chart_mark mark = d_chart_mark_of("rules",
                                                &d_internal_chart_draw_rules);

    mark.needs  = 0u;
    mark.stands = true;
    mark.thin   = true;
    mark.width  = 1.5;
    mark.key    = D_KEY2D_LINE;
    mark.ink    = D_CHART_INK_QUIET;

    return mark;
}

/*
d_chart_levels
  Rules that lie, and do not stand.
*/
struct dj_chart_mark
d_chart_levels(void)
{
    struct dj_chart_mark mark = d_chart_rules();

    mark.name   = "levels";
    mark.stands = false;
    mark.fills  = true;
    mark.width  = 2.0;
    mark.ink    = D_CHART_INK_FIRST;

    return mark;
}
