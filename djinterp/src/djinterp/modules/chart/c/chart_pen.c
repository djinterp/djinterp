/*******************************************************************************
* djinterp [chart]                                                   chart_pen.c
*
*   What the rows of a chart are drawn as, asked one by one (chart_pen.h).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/chart/c/chart_pen.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.26
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/chart/c/chart_pen.h"  // its header
// std
#include <math.h>    // fabs, fmax, fmin, sqrt
#include <string.h>  // memcpy, strlen


//==============================================================================
// 1.  PENS
//==============================================================================

/*
d_chart_pen_value
  From the column, or what is the same in all of them.
*/
double
d_chart_pen_value(
    const struct dj_chart_pen* _pen,
    enum dj_chart_channel      _channel,
    uint32_t                   _row
)
{
    const struct dj_chart_bound* bound = &_pen->bound[_channel];

    switch (bound->kind)
    {
        case D_CHART_BIND_COLUMN:
            if (bound->places)
            {
                return (bound->places[_row] != D_CHART_NO_NAME)
                       ? (double)bound->places[_row]
                       : d_chart_missing();
            }

            return d_chart_column_value(bound->column,
                                        _row);

        case D_CHART_BIND_NUMBER:
        case D_CHART_BIND_TEXT:
            return bound->number;

        case D_CHART_BIND_NONE:
        case D_CHART_BIND_COLOR:
        default:
            return d_chart_missing();
    }
}

/*
d_chart_pen_share
  The scale's.
*/
double
d_chart_pen_share(
    const struct dj_chart_pen* _pen,
    enum dj_chart_channel      _channel,
    uint32_t                   _row
)
{
    const enum dj_chart_scale_at at = d_chart_channel_scale(_channel);

    if (at == D_CHART_SCALE_NONE)
    {
        return d_chart_missing();
    }

    return d_chart_scale_share(_pen->scales[at],
                               d_chart_pen_value(_pen,
                                                 _channel,
                                                 _row));
}

/*
d_chart_pen_text
  A name as it is, and a number as the mark has it written.
*/
size_t
d_chart_pen_text(
    const struct dj_chart_mark* _mark,
    const struct dj_chart_pen*  _pen,
    uint32_t                    _row,
    char                        _out[D_CHART_WORD]
)
{
    const struct dj_chart_bound*  bound  = &_pen->bound[D_CHART_TEXT];
    const struct dj_chart_column* column =
        (bound->kind == D_CHART_BIND_COLUMN) ? bound->column : NULL;
    const char*                   text   =
        (bound->kind == D_CHART_BIND_TEXT) ? bound->text : ( (column) &&
                                                             (column->type ==
                                                              D_CHART_NAME) )
        ? d_chart_column_name(
            column,
            column->codes[_row]) : NULL;

    _out[0] = 0;

    if (text)
    {
        size_t size = strlen(text);

        size = (size < D_CHART_WORD) ? size : (D_CHART_WORD - 1u);
        memcpy(_out,
               text,
               size);
        _out[size] = 0;

        return size;
    }

    const double value = d_chart_pen_value(_pen,
                                           D_CHART_TEXT,
                                           _row);

    if (!d_chart_is_number(value))
    {
        return 0u;
    }

    if ( (column) &&
         (column->type == D_CHART_TIME) )
    {
        return d_chart_time_write(value,
                                  D_CHART_MINUTES,
                                  NULL,
                                  _out);
    }

    if (_mark->percent)
    {
        return d_number_text_write_in(&_mark->format,
                                      value,
                                      0.01,
                                      "%",
                                      _out);
    }

    return d_number_text_write(&_mark->format,
                               value,
                               _out);
}

/*
d_chart_pen_lies
  By what was said of its two channels.
*/
enum dj_chart_lies
d_chart_pen_lies(
    const struct dj_chart_pen* _pen,
    enum dj_chart_way          _way
)
{
    const enum dj_chart_channel channel =
        (_way == D_CHART_WAY_X) ? D_CHART_X : D_CHART_Y;
    const bool                  one     = d_chart_pen_has(_pen,
                                                          channel);
    const bool                  two     = d_chart_pen_has(
        _pen,
        (_way == D_CHART_WAY_X) ? D_CHART_X2 : D_CHART_Y2);

    if (!one)
    {
        return D_CHART_LIES_ALL;
    }

    return (two)
           ? D_CHART_LIES_SPAN
           : (_pen->scales[(_way == D_CHART_WAY_X)
                           ? D_CHART_SCALE_X
                           : D_CHART_SCALE_Y]->type == D_CHART_NAME)
           ? D_CHART_LIES_NAMED
           : D_CHART_LIES_AT;
}

/*
d_chart_pen_out
  Up, unless something says otherwise.
*/
enum dj_chart_way
d_chart_pen_out(
    const struct dj_chart_pen* _pen
)
{
    if (d_chart_pen_lies(_pen,
                         D_CHART_WAY_Y) == D_CHART_LIES_SPAN)
    {
        return D_CHART_WAY_Y;
    }

    return ( (d_chart_pen_lies(_pen,
                               D_CHART_WAY_X) == D_CHART_LIES_SPAN) ||
             (_pen->amount == 0) ) ? D_CHART_WAY_X : D_CHART_WAY_Y;
}

/*
d_chart_pen_stands
  Where it is at a number, with no other end.
*/
bool
d_chart_pen_stands(
    const struct dj_chart_mark* _mark,
    const struct dj_chart_pen*  _pen,
    enum dj_chart_way           _way
)
{
    const enum dj_chart_lies other = d_chart_pen_lies(
        _pen,
        (_way == D_CHART_WAY_X) ? D_CHART_WAY_Y : D_CHART_WAY_X);

    if ( (!_mark->stands)             ||
         (_pen->amount != (int)_way)  ||
         (d_chart_pen_lies(_pen,
                           _way) != D_CHART_LIES_AT) )
    {
        return false;
    }

    return ( (!_mark->thin)                 ||
             (other == D_CHART_LIES_NAMED)  ||
             (other == D_CHART_LIES_AT) );
}

/**
 * @brief What a row has of the room of one name, for what stands side by side
 *        in it.
 *
 * @param[in]     _pen   the pen.
 * @param[in]     _row   the row.
 * @param[in,out] _from  where the room begins.
 * @param[in,out] _to    where it ends.
 */
static
void
d_internal_chart_beside(
    const struct dj_chart_pen* _pen,
    uint32_t                   _row,
    double*                    _from,
    double*                    _to
)
{
    const struct dj_chart_scale* scale = _pen->scales[D_CHART_SCALE_BESIDE];
    const double                 at    = d_chart_pen_value(_pen,
                                                           D_CHART_BESIDE,
                                                           _row);
    const double                 wide  =
        (*_to - *_from) / (double)((scale->count > 0u) ? scale->count : 1u);

    if ( (d_chart_pen_has(_pen,
                          D_CHART_BESIDE)) &&
         (d_chart_is_number(at)) )
    {
        *_from += at * wide;
        *_to    = *_from + wide;
    }

    return;
}

/*
d_chart_pen_reach
  By how the layer lies along it.
*/
bool
d_chart_pen_reach(
    const struct dj_chart_mark* _mark,
    const struct dj_chart_pen*  _pen,
    enum dj_chart_way           _way,
    uint32_t                    _row,
    double*                     _from,
    double*                     _to
)
{
    const bool                   x     = (_way == D_CHART_WAY_X);
    const struct dj_chart_scale* scale =
        _pen->scales[(x) ? D_CHART_SCALE_X : D_CHART_SCALE_Y];
    const enum dj_chart_lies     lies  = d_chart_pen_lies(_pen,
                                                          _way);
    const double                 at    = d_chart_pen_share(
                                             _pen,
                                             (x) ? D_CHART_X : D_CHART_Y,
                                             _row);

    if (lies == D_CHART_LIES_ALL)
    {
        *_from = 0.0;
        *_to   = 1.0;

        return true;
    }

    if (lies == D_CHART_LIES_SPAN)
    {
        *_from = at;
        *_to   = d_chart_pen_share(_pen,
                                   (x) ? D_CHART_X2 : D_CHART_Y2,
                                   _row);
    }
    else if (d_chart_pen_stands(_mark,
                                _pen,
                                _way))
    {
        *_from = d_chart_scale_ground(scale);
        *_to   = at;
    }
    else
    {
        const double room =
            (lies == D_CHART_LIES_NAMED)
            ? d_chart_scale_room(scale)
            : _pen->gap[_way];
        const double half = (room * ((_mark->whole) ? 1.0 : _pen->used)) / 2.0;

        *_from = at - half;
        *_to   = at + half;
        d_internal_chart_beside(_pen,
                                _row,
                                _from,
                                _to);

        const double narrow = ((*_to - *_from) * (1.0 - _mark->wide)) / 2.0;

        *_from += narrow;
        *_to   -= narrow;
    }

    return ( (d_chart_is_number(*_from)) &&
             (d_chart_is_number(*_to)) );
}

/*
d_chart_pen_part
  Between its two ends, where it has two; in the middle of all, where nothing
is said.
*/
double
d_chart_pen_part(
    const struct dj_chart_pen* _pen,
    enum dj_chart_way          _way,
    uint32_t                   _row
)
{
    const bool               x    = (_way == D_CHART_WAY_X);
    const double             at   = d_chart_pen_share(
                                        _pen,
                                        (x) ? D_CHART_X : D_CHART_Y,
                                        _row);
    const enum dj_chart_lies lies = d_chart_pen_lies(_pen,
                                                     _way);

    if (lies == D_CHART_LIES_ALL)
    {
        return 0.5;
    }

    if (lies == D_CHART_LIES_SPAN)
    {
        return (at + d_chart_pen_share(_pen,
                                       (x) ? D_CHART_X2 : D_CHART_Y2,
                                       _row)) / 2.0;
    }

    if (_pen->amount == (int)_way)
    {
        return at;
    }

    const struct dj_chart_scale* scale =
        _pen->scales[(x) ? D_CHART_SCALE_X : D_CHART_SCALE_Y];
    const double                 room  =
        (lies == D_CHART_LIES_NAMED)
        ? d_chart_scale_room(scale)
        : _pen->gap[_way];
    double                       from  = at - ((room * _pen->used) / 2.0);
    double                       to    = at + ((room * _pen->used) / 2.0);

    d_internal_chart_beside(_pen,
                            _row,
                            &from,
                            &to);

    return (from + to) / 2.0;
}

/*
d_chart_pen_place
  The space's.
*/
struct dj_point2d
d_chart_pen_place(
    const struct dj_chart_pen* _pen,
    double                     _x,
    double                     _y
)
{
    return _pen->space->place(_pen->space,
                              _pen->plot,
                              _x,
                              _y);
}

/*
d_chart_pen_point
  By both its parts.
*/
bool
d_chart_pen_point(
    const struct dj_chart_pen* _pen,
    uint32_t                   _row,
    struct dj_point2d*         _out
)
{
    const double x = d_chart_pen_part(_pen,
                                      D_CHART_WAY_X,
                                      _row);
    const double y = d_chart_pen_part(_pen,
                                      D_CHART_WAY_Y,
                                      _row);

    if (!((d_chart_is_number(x)) && (d_chart_is_number(y))))
    {
        return false;
    }

    *_out = d_chart_pen_place(_pen,
                              x,
                              y);

    return true;
}

/*
d_chart_pen_paint
  A name by its place among them, and a number by how much it is.
*/
struct dj_scene2d_paint
d_chart_pen_paint(
    const struct dj_chart_mark* _mark,
    const struct dj_chart_pen*  _pen,
    uint32_t                    _row
)
{
    const struct dj_chart_bound* bound = &_pen->bound[D_CHART_COLOR];
    const struct dj_chart_scale* scale = _pen->scales[D_CHART_SCALE_COLOR];

    if (bound->kind == D_CHART_BIND_COLOR)
    {
        return d_scene2d_paint_solid(bound->color,
                                     0u);
    }

    if (bound->kind == D_CHART_BIND_NONE)
    {
        switch (_mark->ink)
        {
            case D_CHART_INK_FIRST:
                return _pen->look->ink;

            case D_CHART_INK_QUIET:
                return _pen->look->quiet;

            case D_CHART_INK_SERIES:
            default:
                return d_look2d_series(_pen->look,
                                       0u);
        }
    }

    return d_chart_scale_paint(scale,
                               _pen->look,
                               d_chart_pen_value(_pen,
                                                 D_CHART_COLOR,
                                                 _row));
}

/*
d_chart_pen_much
  A size by its area, for twice as much to look like it.
*/
double
d_chart_pen_much(
    const struct dj_chart_pen* _pen,
    enum dj_chart_channel      _channel,
    uint32_t                   _row,
    double                     _otherwise
)
{
    const struct dj_chart_bound* bound = &_pen->bound[_channel];
    const enum dj_chart_scale_at at    = d_chart_channel_scale(_channel);

    if (bound->kind == D_CHART_BIND_NUMBER)
    {
        // one that is said is as it is drawn
        return bound->number;
    }

    if ( (bound->kind != D_CHART_BIND_COLUMN) ||
         (at == D_CHART_SCALE_NONE) )
    {
        return _otherwise;
    }

    return d_chart_scale_drawn(_pen->scales[at],
                               at,
                               d_chart_pen_value(_pen,
                                                 _channel,
                                                 _row));
}

/*
d_chart_scale_paint
  A series' for a name; from little to much for a number, or two ways from the
middle.
*/
struct dj_scene2d_paint
d_chart_scale_paint(
    const struct dj_chart_scale* _scale,
    const struct dj_look2d*      _look,
    double                       _value
)
{
    if (!d_chart_scale_holds(_scale,
                             _value))
    {
        return _look->other;
    }

    if (_scale->type == D_CHART_NAME)
    {
        return d_look2d_series(_look,
                               (uint32_t)_value);
    }

    if (d_chart_is_number(_scale->middle))
    {
        return d_scene2d_paint_solid(d_palette2d_diverging(&_look->palette,
                                                           fmax(-1.0,
                                                                fmin(
            1.0,
            d_chart_scale_side(_scale,
                               _value)))),
                                     0u);
    }

    return d_scene2d_paint_solid(d_palette2d_ramp(&_look->palette,
                                                  fmax(0.0,
                                                       fmin(1.0,
                                                            d_chart_scale_share(
                                                                _scale,
                                                                _value)))),
                                 0u);
}

/*
d_chart_scale_drawn
  From what the least is drawn as to what the most is.
*/
double
d_chart_scale_drawn(
    const struct dj_chart_scale* _scale,
    enum dj_chart_scale_at       _at,
    double                       _value
)
{
    static const double LEAST[3] = { 0.0, 1.0, 0.2 };
    static const double MOST[3]  = { 18.0, 8.0, 1.0 };
    const uint32_t      of       =
        (_at == D_CHART_SCALE_WIDTH)
        ? 1u
        : (_at == D_CHART_SCALE_OPACITY)
        ? 2u
        : 0u;
    const bool          common   = ( (_scale->least_drawn == 0.0) &&
                                     (_scale->most_drawn == 0.0) );
    const double        least    = (common) ? LEAST[of] : _scale->least_drawn;
    const double        most     = (common) ? MOST[of] : _scale->most_drawn;
    const double        share    = fmax(0.0,
                                        fmin(1.0,
                                             d_chart_scale_share(_scale,
                                                                 _value)));

    if (!d_chart_scale_holds(_scale,
                             _value))
    {
        return 0.0;
    }

    if (of == 0u)
    {
        // by area
        return sqrt((least * least) +
                    (share * ((most * most) - (least * least))));
    }

    return least + (share * (most - least));
}

/*
d_chart_pen_shape
  A name by its place among them.
*/
uint32_t
d_chart_pen_shape(
    const struct dj_chart_pen* _pen,
    uint32_t                   _row
)
{
    const double at = d_chart_pen_value(_pen,
                                        D_CHART_SHAPE,
                                        _row);

    return ( (d_chart_is_number(at)) &&
             (at >= 0.0) ) ? d_chart_symbol((uint32_t)at) : 0u;
}

/*
d_chart_pen_done
  For a pointer to find it by.
*/
void
d_chart_pen_done(
    const struct dj_chart_mark* _mark,
    const struct dj_chart_pen*  _pen,
    uint32_t                    _row,
    struct dj_scene2d_item*     _item
)
{
    _item->ref     = (_pen->first > 0u) ? (_pen->first + _row) : 0u;
    _item->role    = _pen->look->roles.mark;
    _item->opacity = _mark->opacity * fmax(0.0,
                                           fmin(1.0,
                                                d_chart_pen_much(
                                                    _pen,
                                                    D_CHART_OPACITY,
                                                    _row,
                                                    1.0)));

    return;
}

/*
d_chart_pen_box
  The outline is the space's.
*/
struct dj_scene2d_item*
d_chart_pen_box(
    const struct dj_chart_pen* _pen,
    struct dj_rect2d           _box,
    double                     _apart
)
{
    struct dj_path2d path;

    if (!_pen->space->bends)
    {
        const struct dj_point2d a    = d_chart_pen_place(_pen,
                                                         _box.x0,
                                                         _box.y0);
        const struct dj_point2d b    = d_chart_pen_place(_pen,
                                                         _box.x1,
                                                         _box.y1);
        const double            wide = fabs(b.x - a.x);
        const double            high = fabs(b.y - a.y);
        const double            x    = fmin(_apart / 2.0,
                                            wide / 4.0);
        const double            y    = fmin(_apart / 2.0,
                                            high / 4.0);

        return d_scene2d_rect(_pen->scene,
                              fmin(a.x,
                                   b.x) + x,
                              fmin(a.y,
                                   b.y) + y,
                              wide - (x * 2.0),
                              high - (y * 2.0),
                              0.0);
    }

    d_path2d_init(&path);
    d_chart_space_box(_pen->space,
                      _pen->plot,
                      _box,
                      _apart,
                      &path);

    return d_chart_pen_path(_pen,
                            &path);
}

/*
d_chart_pen_path
  One that lacked memory leaves the scene lost.
*/
struct dj_scene2d_item*
d_chart_pen_path(
    const struct dj_chart_pen* _pen,
    struct dj_path2d*          _path
)
{
    struct dj_scene2d_item* item = d_scene2d_path(_pen->scene,
                                                  _path);

    d_path2d_release(_path);

    return item;
}

/*
d_chart_pen_stroke
  By the row's colour and width.
*/
struct dj_scene2d_stroke
d_chart_pen_stroke(
    const struct dj_chart_mark* _mark,
    const struct dj_chart_pen*  _pen,
    uint32_t                    _row
)
{
    struct dj_scene2d_stroke stroke = d_scene2d_stroke_round(d_chart_pen_paint(
                                                                 _mark,
                                                                 _pen,
                                                                 _row),
                                                             d_chart_pen_much(
                                                                 _pen,
                                                                 D_CHART_WIDTH,
                                                                 _row,
                                                                 _mark->width));

    if (_mark->dashes[0] > 0.0)
    {
        d_scene2d_dash(_pen->scene,
                       &stroke,
                       _mark->dashes,
                       2u);
        stroke.cap = D_PATH2D_CAP_BUTT;
    }

    return stroke;
}
