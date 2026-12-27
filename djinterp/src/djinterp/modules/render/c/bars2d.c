/*******************************************************************************
* djinterp [render]                                                     bars2d.c
*
*   Bars of a chart, and their numbers (bars2d.h).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/render/c/bars2d.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/render/c/bars2d.h"  // its header
// std
#include <math.h>    // HUGE_VAL, fabs, fmax, fmin, isnan, round
#include <stddef.h>  // NULL, size_t
#include <string.h>  // strlen
// djinterp
#include "../../../../../inc/djinterp/modules/render/c/axes2d.h"  // d_axes2d_lay
#include "../../../../../inc/djinterp/modules/render/c/bins2d.h"  // d_bins2d_middle
#include "../../../../../inc/djinterp/modules/render/c/look2d.h"  // d_look2d_on
#include "../../../../../inc/djinterp/modules/render/c/text2d.h"  // d_text2d_width


//==============================================================================
// 1.  BARS
//==============================================================================

// GAP, ROUND, SHARE_OF_ROOM, LABELS_MOST
//   constants: the paper between two bars that would touch; how round the end
// of one is that says a number; how much of a place's room its bars take at the
// most; and up to how many places each is labelled where nobody says so.
#define GAP           2.0
#define ROUND         4.0
#define SHARE_OF_ROOM 0.72
#define LABELS_MOST   16u

/**
 * @brief Whether bars go up or to the right, where nobody has said: to the
 *        right where names would not fit under them.
 *
 * @param[in] _chart  the chart.
 * @param[in] _way    which way they are to go.
 * @return true if up.
 */
static
bool
d_internal_bars2d_go_up(
    const struct dj_chart2d* _chart,
    enum dj_bars2d_way       _way
)
{
    const struct dj_rect2d whole  = _chart->axes.whole;
    const double           text   = _chart->axes.look.text;
    double                 widest = 0.0;

    if (_way != D_BARS2D_WAY_FITTING)
    {
        return (_way == D_BARS2D_WAY_UP);
    }

    for (uint32_t place = 0u; ( (_chart->names) &&
                                (place < _chart->place_count) ); ++place)
    {
        widest = fmax(widest,
                      d_text2d_width(_chart->names[place],
                                     strlen(_chart->names[place]),
                                     text,
                                     400));
    }

    const double room = (whole.x1 - whole.x0 - 40.0) / fmax(
        1.0,
        (double)_chart->place_count);
    const double row  = (whole.y1 - whole.y0 - 60.0) / fmax(
        1.0,
        (double)_chart->place_count);

    return ( ((widest + 10.0) <= room) ||
             (row < (text * 1.2)) );
}

/**
 * @brief How wide the widest of the numbers at the ends of bars is.
 *
 * @param[in] _bars  the bars.
 * @return it.
 */
static
double
d_internal_bars2d_widest(
    const struct dj_bars2d* _bars
)
{
    const struct dj_chart2d* chart  = _bars->chart;
    double                   widest = 0.0;

    for (uint32_t at = 0u; at < chart->run_count; ++at)
    {
        for (uint32_t place = 0u; place < chart->place_count; ++place)
        {
            char         shown[D_NUMBER_TEXT_MAX];  // filled before it is read
            const double value = chart->runs[at].values[place];
            const size_t size  = (isnan(value)) ? 0u : d_chart2d_write(
                                                           chart,
                                                           d_chart2d_format(
                                                               chart,
                                                               at),
                                                           value,
                                                           shown);

            widest = fmax(widest,
                          d_text2d_width(shown,
                                         size,
                                         chart->axes.look.text,
                                         400));
        }
    }

    return widest;
}

/**
 * @brief Says how thick the bars are, and whether each has its number.
 *
 * @param[in,out] _bars  the bars.
 */
static
void
d_internal_bars2d_settle(
    struct dj_bars2d* _bars
)
{
    const struct dj_chart2d* chart    = _bars->chart;
    const struct dj_scale2d* along    = &d_bars2d_along(_bars)->scale;
    const bool               bins     = (_bars->how.bins != NULL);
    const double             from     = d_scale2d_place(along,
                                                        along->from);
    const double             next     = d_scale2d_place(
                                            along,
                                            along->from + along->step);
    const double             room     =
        (bins) ? fabs(next - from) : d_scale2d_room(along);
    const double             side     = fmax(1.0,
                                             (double)chart->run_count);
    const double             count    = (_bars->stacked) ? 1.0 : side;
    const double             each     =
        ((room * SHARE_OF_ROOM) - (GAP * (count - 1.0))) / count;
    const double             touching = room - fmin(GAP,
                                                    room * 0.25);
    const double             apart    = fmin(_bars->how.thickness,
                                             each);

    _bars->thick = fmax(1.0,
                        (bins) ? touching : apart);
    _bars->apart = _bars->thick + ((each > 2.0) ? GAP : 0.0);

    const double needed =
        (_bars->up)
        ? (d_internal_bars2d_widest(_bars) + 4.0)
        : (chart->axes.look.text + 2.0);
    const double there  = (count > 1.0) ? _bars->apart : room;
    const bool   few    = ( (chart->run_count == 1u)             &&
                            (chart->place_count <= LABELS_MOST)  &&
                            (!bins) );
    const bool   all    = (_bars->how.words == D_CHART2D_WORDS_ALL);
    const bool   wanted = ( (all) ||
                            ( (_bars->how.words == D_CHART2D_WORDS_FITTING) &&
                              (few) ) );

    // those that stand on others have theirs in them, where they are asked for
    _bars->labelled = (_bars->stacked) ? all : ( (wanted) &&
                                                 (needed <= there) );

    return;
}

/**
 * @brief Says what is along both axes: the names or the bins, and the numbers.
 *
 * @param[in,out] _bars  the bars.
 */
static
void
d_internal_bars2d_measure(
    struct dj_bars2d* _bars
)
{
    struct dj_chart2d*     chart = _bars->chart;
    struct dj_axis2d*      along = d_bars2d_along(_bars);
    const struct dj_rect2d whole = chart->axes.whole;
    const double           room  =
        (_bars->up)
        ? ((whole.y1 - whole.y0) / 56.0)
        : ((whole.x1 - whole.x0) / 96.0);

    along->label = chart->along.label;

    if (_bars->how.bins)
    {
        along->format = chart->along.format;
        d_axis2d_numbers(along,
                         *_bars->how.bins,
                         &chart->axes);
        d_axis2d_in_full(along,
                         &chart->axes);
    }
    else
    {
        d_axis2d_names(along,
                       chart->names,
                       chart->place_count,
                       false,
                       &chart->axes);
    }

    d_chart2d_reach(chart,
                    &_bars->least,
                    &_bars->most);

    // what a histogram counts is not what a rule is a number of
    if (!_bars->how.bins)
    {
        d_chart2d_reach_rules(chart,
                              &_bars->least,
                              &_bars->most);
    }

    d_chart2d_measure(chart,
                      d_bars2d_out(_bars),
                      _bars->least,
                      _bars->most,
                      true,
                      room);

    return;
}

/**
 * @brief Takes the scale away where each bar has its number, and gives the bars
 *        its room.
 *
 * @param[in,out] _bars  the bars.
 * @param[in]     _head  how high what is over the plot is.
 */
static
void
d_internal_bars2d_free(
    struct dj_bars2d* _bars,
    double            _head
)
{
    struct dj_chart2d* chart  = _bars->chart;
    struct dj_axis2d*  out    = d_bars2d_out(_bars);
    struct dj_scale2d* scale  = &out->scale;
    const double       beyond =
        (_bars->up)
        ? (chart->axes.look.text + 4.0)
        : (d_internal_bars2d_widest(_bars) + 10.0);
    const double       under  = (_bars->least < 0.0) ? beyond : 0.0;
    const char*        label  = out->label;

    out->shown = false;
    out->ruled = false;
    out->label = "";

    // no ticks to end on: the longest bar has all the room there is
    if ( (scale->kind == D_SCALE2D_LINEAR) &&
         (_bars->least <= _bars->most) )
    {
        const double from =
            (isnan(chart->how.from)) ? fmin(0.0,
                                            _bars->least) : chart->how.from;
        const double to   =
            (isnan(chart->how.to)) ? fmax(0.0,
                                          _bars->most) : chart->how.to;

        d_scale2d_hold(scale,
                       from,
                       to);
    }

    d_axes2d_lay(&chart->axes,
                 _head,
                 0.0);
    scale->start += (_bars->up) ? -under : under;
    scale->end   += (_bars->up) ? beyond : -beyond;
    d_internal_bars2d_settle(_bars);
    _bars->labelled = true;
    out->label      = label;

    return;
}

/*
d_bars2d_lay
  The numbers, then the scales, then the room each bar has.
*/
bool
d_bars2d_lay(
    struct dj_bars2d*               _out,
    struct dj_chart2d*              _chart,
    const struct dj_bars2d_options* _options
)
{
    if (_options)
    {
        _out->how = *_options;
    }
    else
    {
        d_bars2d_options_init(&_out->how);
    }

    const bool                 bins = (_out->how.bins != NULL);
    const enum dj_chart2d_keys keys = _chart->how.keys;

    _out->chart         = _chart;
    _out->how.thickness = (bins) ? HUGE_VAL : _out->how.thickness;
    _out->up            = ( (bins) ||
                            (d_internal_bars2d_go_up(_chart,
                                                     _out->how.way)) );
    _out->stacked       = ( (_chart->run_count > 1u) &&
                            (_out->how.stack != D_CHART2D_STACK_NONE) );
    _out->keyed         = ( (keys == D_CHART2D_KEYS_ALWAYS) ||
                            ( (keys == D_CHART2D_KEYS_FITTING) &&
                              (_chart->run_count > 1u) ) );

    if (!d_chart2d_stand(
             _chart,
             (_out->stacked) ? _out->how.stack : D_CHART2D_STACK_NONE))
    {
        return false;
    }

    d_internal_bars2d_measure(_out);

    const double head = d_chart2d_head(_chart,
                                       _out->keyed,
                                       D_KEY2D_BOX,
                                       NULL);

    d_axes2d_lay(&_chart->axes,
                 head,
                 0.0);
    d_internal_bars2d_settle(_out);

    if ( (_out->labelled) &&
         (!_out->stacked) )
    {
        d_internal_bars2d_free(_out,
                               head);
    }

    return true;
}

/*
d_bars2d_box
  Its side along the one axis, its ends along the other.
*/
struct dj_rect2d
d_bars2d_box(
    const struct dj_bars2d* _bars,
    uint32_t                _run,
    uint32_t                _place
)
{
    const struct dj_chart2d*     chart  = _bars->chart;
    const struct dj_chart2d_run* run    = &chart->runs[_run];
    const struct dj_scale2d*     out    = &d_bars2d_out(_bars)->scale;
    const double                 count  =
        (_bars->stacked) ? 1.0 : (double)chart->run_count;
    const double                 all    =
        (_bars->apart * (count - 1.0)) + _bars->thick;
    const double                 at     = (_bars->how.bins) ? d_bins2d_middle(
        _bars->how.bins,
        _place) : (double)_place;
    const double                 middle = d_scale2d_place(
                                              &d_bars2d_along(_bars)->scale,
                                              at);
    const double                 side   =
        (middle - (all / 2.0)) + ((_bars->stacked)
                                  ? 0.0
                                  : (_bars->apart * (double)_run));
    const double                 base   =
        (_bars->stacked) ? run->bases[_place] : 0.0;
    const double                 top    = run->tops[_place];
    const double                 low    = d_scale2d_place(out,
                                                          fmax(out->from,
                                                               fmin(out->to,
                                                                    base)));
    const double                 high   = d_scale2d_place(out,
                                                          fmax(out->from,
                                                               fmin(out->to,
                                                                    top)));
    struct dj_rect2d             box;  // filled before it is read

    box.x0 = (_bars->up) ? side : fmin(low,
                                       high);
    box.x1 = (_bars->up) ? (side + _bars->thick) : fmax(low,
                                                        high);
    box.y0 = (_bars->up) ? fmin(low,
                                high) : side;
    box.y1 = (_bars->up) ? fmax(low,
                                high) : (side + _bars->thick);

    return box;
}


//==============================================================================
// 2.  DRAWING THEM
//==============================================================================

/**
 * @brief Whether nothing stands on a bar: its end is the end of all of them.
 *
 * @param[in] _bars   the bars.
 * @param[in] _run    which run it is of.
 * @param[in] _place  where it stands.
 * @return true if so.
 */
static
bool
d_internal_bars2d_is_last(
    const struct dj_bars2d* _bars,
    uint32_t                _run,
    uint32_t                _place
)
{
    const struct dj_chart2d* chart = _bars->chart;
    const bool               below = (chart->runs[_run].values[_place] < 0.0);

    for (uint32_t at = _run + 1u; ( (_bars->stacked) &&
                                    (at < chart->run_count) ); ++at)
    {
        const double value = chart->runs[at].values[_place];

        if ( (!isnan(value))  &&
             (value != 0.0)   &&
             ((value < 0.0) == below) )
        {
            return false;
        }
    }

    return true;
}

/**
 * @brief Draws a bar: square where it stands, round where it ends.
 *
 * @param[in]     _bars   the bars.
 * @param[in]     _run    which run it is of.
 * @param[in]     _place  where it stands.
 * @param[in]     _box    its box.
 * @param[in,out] _scene  the scene.
 */
static
void
d_internal_bars2d_bar(
    const struct dj_bars2d* _bars,
    uint32_t                _run,
    uint32_t                _place,
    struct dj_rect2d        _box,
    struct dj_scene2d*      _scene
)
{
    const struct dj_chart2d_run* run   = &_bars->chart->runs[_run];
    const bool                   bins  = (_bars->how.bins != NULL);
    const bool                   below = (run->values[_place] < 0.0);
    const bool                   last  = d_internal_bars2d_is_last(_bars,
                                                                   _run,
                                                                   _place);
    struct dj_rect2d             box   = _box;

    if (!last)
    {
        // paper between it and the one that stands on it
        const double length =
            (_bars->up) ? (box.y1 - box.y0) : (box.x1 - box.x0);
        const double gap    = fmin(GAP,
                                   length * 0.5);

        box.y0 += ( (_bars->up) &&
                    (!below) ) ? gap : 0.0;
        box.y1 -= ( (_bars->up) &&
                    (below) ) ? gap : 0.0;
        box.x1 -= ( (!_bars->up) &&
                    (!below) ) ? gap : 0.0;
        box.x0 += ( (!_bars->up) &&
                    (below) ) ? gap : 0.0;
    }

    const double            wide  = box.x1 - box.x0;
    const double            high  = box.y1 - box.y0;
    const double            most  = fmin(ROUND,
                                         fmin(_bars->thick / 2.0,
                                              (_bars->up) ? high : wide));
    const double            round =
        ( (last) &&
          (!bins) ) ? most : (bins) ? fmin(2.0,
                                           most) : 0.0;
    struct dj_scene2d_item* bar   = d_scene2d_rect(_scene,
                                                   box.x0,
                                                   box.y0,
                                                   wide,
                                                   high,
                                                   0.0);

    bar->fill = run->paint;
    bar->role = _bars->chart->axes.look.roles.mark;

    if (round > 0.0)
    {
        const bool far = (_bars->up) ? (!below) : below;

        // near and far of the way it goes: up, down, right, left
        d_scene2d_corners(_scene,
                          bar,
                          (far) ? round : 0.0,
                          (_bars->up == far) ? round : 0.0,
                          (!far) ? round : 0.0,
                          (_bars->up != far) ? round : 0.0);
    }

    return;
}

/**
 * @brief Draws a bar in a group of its own, with the room about it that a
 *        pointer finds it by.
 *
 * @param[in]     _bars   the bars.
 * @param[in]     _run    which run it is of.
 * @param[in]     _place  where it stands.
 * @param[in,out] _scene  the scene.
 */
static
void
d_internal_bars2d_group(
    const struct dj_bars2d* _bars,
    uint32_t                _run,
    uint32_t                _place,
    struct dj_scene2d*      _scene
)
{
    const struct dj_chart2d*     chart = _bars->chart;
    const struct dj_chart2d_run* run   = &chart->runs[_run];
    const struct dj_rect2d       box   = d_bars2d_box(_bars,
                                                      _run,
                                                      _place);
    const struct dj_rect2d       plot  = chart->axes.plot;
    const uint32_t               ref   = (run->refs) ? run->refs[_place] : 0u;
    struct dj_rect2d             room  = box;

    if (!_bars->stacked)
    {
        // all of the plot over it and under it, for a short one to be found
        room.x0 = (_bars->up) ? (box.x0 - (GAP / 2.0)) : plot.x0;
        room.y0 = (_bars->up) ? plot.y0 : (box.y0 - (GAP / 2.0));
        room.x1 = (_bars->up) ? (room.x0 + _bars->thick + GAP) : plot.x1;
        room.y1 = (_bars->up) ? plot.y1 : (room.y0 + _bars->thick + GAP);
    }

    d_scene2d_begin(_scene,
                    ref,
                    0.0,
                    0.0)->hit = (ref != 0u);

    struct dj_scene2d_item* found = d_scene2d_rect(_scene,
                                                   room.x0,
                                                   room.y0,
                                                   room.x1 - room.x0,
                                                   room.y1 - room.y0,
                                                   0.0);

    found->hit  = (ref != 0u);
    found->role = chart->axes.look.roles.room;
    d_internal_bars2d_bar(_bars,
                          _run,
                          _place,
                          box,
                          _scene);
    d_scene2d_end(_scene);

    return;
}

/**
 * @brief Writes the number of a bar at its end, or in it where others stand on
 *        it.
 *
 * @param[in]     _bars   the bars.
 * @param[in]     _run    which run it is of.
 * @param[in]     _place  where it stands.
 * @param[in,out] _scene  the scene.
 */
static
void
d_internal_bars2d_label(
    const struct dj_bars2d* _bars,
    uint32_t                _run,
    uint32_t                _place,
    struct dj_scene2d*      _scene
)
{
    const struct dj_chart2d*     chart  = _bars->chart;
    const struct dj_chart2d_run* run    = &chart->runs[_run];
    const struct dj_rect2d       box    = d_bars2d_box(_bars,
                                                       _run,
                                                       _place);
    const double                 text   = chart->axes.look.text;
    const double                 middle = (box.x0 + box.x1) / 2.0;
    const double                 down   =
        ((box.y0 + box.y1) / 2.0) + (text * 0.35);
    const bool                   below  = (run->values[_place] < 0.0);
    const double                 value  =
        (chart->share)
        ? fabs(run->tops[_place] - run->bases[_place])
        : run->values[_place];
    // filled before it is read
    char                         shown[D_NUMBER_TEXT_MAX];
    const size_t                 size   = d_chart2d_write(chart,
                                                          d_chart2d_format(
                                                              chart,
                                                              _run),
                                                          value,
                                                          shown);
    struct dj_scene2d_item*      label  = NULL;

    if (_bars->stacked)
    {
        const double wide = d_text2d_width(shown,
                                           size,
                                           text * 0.9,
                                           400) + 4.0;

        // one that has no room is left out
        if ( ((box.y1 - box.y0) >= (text + 4.0)) &&
             ((box.x1 - box.x0) >= wide) )
        {
            label       = d_scene2d_text(_scene,
                                         middle,
                                         down,
                                         shown,
                                         size,
                                         text * 0.9,
                                         400,
                                         D_SCENE2D_ANCHOR_MIDDLE);
            label->fill = d_look2d_on(run->paint.color);
            label->role = chart->axes.look.roles.label;
        }

        return;
    }

    const double            wide  = d_text2d_width(shown,
                                                   size,
                                                   text,
                                                   400);
    const double            x     =
        (_bars->up)
        ? (middle - (wide / 2.0))
        : (below)
        ? (box.x0 - 6.0 - wide)
        : (box.x1 + 6.0);
    const double            y     =
        (!_bars->up) ? down : (below) ? (box.y1 + text + 2.0) : (box.y0 - 5.0);
    struct dj_scene2d_item* paper = d_scene2d_rect(_scene,
                                                   x - 2.0,
                                                   y - (text * 0.86),
                                                   wide + 4.0,
                                                   text,
                                                   2.0);

    // a line may run under it
    paper->fill    = chart->axes.look.paper;
    paper->opacity = 0.85;
    label          = d_scene2d_text(_scene,
                                    x,
                                    y,
                                    shown,
                                    size,
                                    text,
                                    400,
                                    D_SCENE2D_ANCHOR_START);
    label->fill    = chart->axes.look.ink;
    label->role    = chart->axes.look.roles.label;

    return;
}

/*
d_bars2d_draw
  What is before what: the words on all of it.
*/
void
d_bars2d_draw(
    const struct dj_bars2d* _bars,
    struct dj_scene2d*      _scene
)
{
    const struct dj_chart2d* chart = _bars->chart;

    (void)d_chart2d_head(chart,
                         _bars->keyed,
                         D_KEY2D_BOX,
                         _scene);
    d_axes2d_draw_behind(&chart->axes,
                         _scene);

    for (uint32_t at = 0u; at < chart->run_count; ++at)
    {
        d_scene2d_begin(_scene,
                        chart->runs[at].ref,
                        0.0,
                        0.0)->role = chart->axes.look.roles.series;

        for (uint32_t place = 0u; place < chart->place_count; ++place)
        {
            if (!isnan(chart->runs[at].values[place]))
            {
                d_internal_bars2d_group(_bars,
                                        at,
                                        place,
                                        _scene);
            }
        }

        d_scene2d_end(_scene);
    }

    d_axes2d_draw_before(&chart->axes,
                         _scene);
    d_chart2d_draw_rules(chart,
                         ( (_bars->up) &&
                           (!_bars->how.bins) ),
                         _scene);

    for (uint32_t at = 0u; ( (_bars->labelled) &&
                             (at < chart->run_count) ); ++at)
    {
        for (uint32_t place = 0u; place < chart->place_count; ++place)
        {
            if (!isnan(chart->runs[at].values[place]))
            {
                d_internal_bars2d_label(_bars,
                                        at,
                                        place,
                                        _scene);
            }
        }
    }

    return;
}
