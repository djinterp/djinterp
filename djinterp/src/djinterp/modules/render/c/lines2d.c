/*******************************************************************************
* djinterp [render]                                                    lines2d.c
*
*   Lines of a chart, and what is written at their ends (lines2d.h).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/render/c/lines2d.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/render/c/lines2d.h"  // its header
// std
#include <math.h>    // HUGE_VAL, fabs, fmax, fmin, isnan
#include <stddef.h>  // NULL, size_t
#include <stdlib.h>  // calloc, free
#include <string.h>  // strlen
// djinterp
#include "../../../../../inc/djinterp/modules/render/c/axes2d.h"  // d_axes2d_lay
#include "../../../../../inc/djinterp/modules/render/c/path2d.h"  // dj_path2d
#include "../../../../../inc/djinterp/modules/render/c/path2d_shapes.h"  // d_path2d_add_course
#include "../../../../../inc/djinterp/modules/render/c/text2d.h"  // d_text2d_width
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t


//==============================================================================
// 1.  LINES
//==============================================================================

// LINE_WIDTH, DOT, RING, WASH, INSET, ENDS_MOST
//   constants: how wide a line is, how large a dot at its end, the paper about
// it, how much of its colour is in the area under it, how far in from the sides
// the first and the last name stand, and how many lines are named at their
// ends.
#define LINE_WIDTH 2.0
#define DOT        4.0
#define RING       2.0
#define WASH       0.12
#define INSET      14.0
#define ENDS_MOST  4u

/**
 * @brief Finds the last number of a run.
 *
 * @param[in] _chart  the chart.
 * @param[in] _run    which run it is.
 * @return its place; how many there are for none.
 */
static
uint32_t
d_internal_lines2d_last(
    const struct dj_chart2d* _chart,
    uint32_t                 _run
)
{
    for (uint32_t back = _chart->place_count; back > 0u; --back)
    {
        if (!isnan(_chart->runs[_run].values[back - 1u]))
        {
            return back - 1u;
        }
    }

    return _chart->place_count;
}

/**
 * @brief Where a place is, across.
 *
 * @param[in] _chart  the chart.
 * @param[in] _place  the place.
 * @return it.
 */
static
double
d_internal_lines2d_across(
    const struct dj_chart2d* _chart,
    uint32_t                 _place
)
{
    const double at =
        (_chart->places) ? _chart->places[_place] : (double)_place;

    return d_scale2d_place(&_chart->axes.x.scale,
                           at);
}

/**
 * @brief Where a run's name goes: at its line's end, or in the middle of its
 *        area there.
 *
 * @param[in] _lines  the lines.
 * @param[in] _run    which run it is.
 * @param[in] _place  its last place.
 * @return how far down.
 */
static
double
d_internal_lines2d_end(
    const struct dj_lines2d* _lines,
    uint32_t                 _run,
    uint32_t                 _place
)
{
    const struct dj_chart2d_run* run = &_lines->chart->runs[_run];
    const struct dj_scale2d*     up  = &_lines->chart->axes.y.scale;

    // one that ends past the scale has its name where it leaves the plot
    const double top  = d_scale2d_place(up,
                                        fmax(up->from,
                                             fmin(up->to,
                                                  run->tops[_place])));
    const double base = d_scale2d_place(up,
                                        fmax(up->from,
                                             fmin(up->to,
                                                  run->bases[_place])));

    return (_lines->stacked) ? ((top + base) / 2.0) : top;
}

/**
 * @brief Whether the ends of the lines are far enough apart for each to have
 *        its name beside it.
 *
 * @param[in] _lines  the lines.
 * @return true if so.
 */
static
bool
d_internal_lines2d_apart(
    const struct dj_lines2d* _lines
)
{
    const struct dj_chart2d* chart = _lines->chart;

    for (uint32_t a = 0u; a < chart->run_count; ++a)
    {
        const uint32_t last = d_internal_lines2d_last(chart,
                                                      a);

        // one that ends before the others has no paper beside it
        if ((last + 1u) != chart->place_count)
        {
            return false;
        }

        for (uint32_t b = 0u; b < a; ++b)
        {
            const double one   = d_internal_lines2d_end(_lines,
                                                        a,
                                                        last);
            const double other = d_internal_lines2d_end(_lines,
                                                        b,
                                                        last);

            if (fabs(one - other) < (chart->axes.look.text + 2.0))
            {
                return false;
            }
        }
    }

    return true;
}

/**
 * @brief Writes the name of a run at its end, and what it has there.
 *
 * @param[in]     _lines  the lines.
 * @param[in]     _run    which run it is.
 * @param[in,out] _scene  the scene; NULL to measure it alone.
 * @return how much room it needs beside the end.
 */
static
double
d_internal_lines2d_name(
    const struct dj_lines2d* _lines,
    uint32_t                 _run,
    struct dj_scene2d*       _scene
)
{
    const struct dj_chart2d*     chart = _lines->chart;
    const struct dj_chart2d_run* run   = &chart->runs[_run];
    const uint32_t               place = d_internal_lines2d_last(chart,
                                                                 _run);
    const double                 text  = chart->axes.look.text;
    const char*                  name  =
        (chart->run_count > 1u) ? run->label : "";
    const double                 wide  = d_text2d_width(name,
                                                        strlen(name),
                                                        text,
                                                        400);
    const double                 gap   = (name[0] != 0) ? 6.0 : 0.0;
    // filled before it is read
    char                         shown[D_NUMBER_TEXT_MAX];

    if (place >= chart->place_count)
    {
        return 0.0;
    }

    const double value =
        (chart->share)
        ? (run->tops[place] - run->bases[place])
        : run->values[place];
    const size_t size  = d_chart2d_write(chart,
                                         d_chart2d_format(chart,
                                                          _run),
                                         value,
                                         shown);

    if (_scene)
    {
        const double            x     =
            d_internal_lines2d_across(chart,
                                      place) + DOT + RING + 5.0;
        const double            y     =
            d_internal_lines2d_end(_lines,
                                   _run,
                                   place) + (text * 0.35);
        struct dj_scene2d_item* label = d_scene2d_text(_scene,
                                                       x,
                                                       y,
                                                       name,
                                                       strlen(name),
                                                       text,
                                                       400,
                                                       D_SCENE2D_ANCHOR_START);

        label->fill = chart->axes.look.ink;
        label->role = chart->axes.look.roles.label;

        struct dj_scene2d_item* number = d_scene2d_text(_scene,
                                                        x + wide + gap,
                                                        y,
                                                        shown,
                                                        size,
                                                        text,
                                                        400,
                                                        D_SCENE2D_ANCHOR_START);

        number->fill = chart->axes.look.quiet;
        number->role = chart->axes.look.roles.label;
    }

    return DOT + RING + 5.0 + wide + gap + d_text2d_width(shown,
                                                          size,
                                                          text,
                                                          400);
}

/**
 * @brief Says what the places are along: their numbers, or their names.
 *
 * @param[in,out] _chart  the chart.
 */
static
void
d_internal_lines2d_along(
    struct dj_chart2d* _chart
)
{
    struct dj_axis2d* axis  = &_chart->axes.x;
    double            least = HUGE_VAL;
    double            most  = -HUGE_VAL;

    axis->label = _chart->along.label;

    if (!_chart->places)
    {
        d_axis2d_names(axis,
                       _chart->names,
                       _chart->place_count,
                       true,
                       &_chart->axes);

        return;
    }

    for (uint32_t place = 0u; place < _chart->place_count; ++place)
    {
        least = fmin(least,
                     _chart->places[place]);
        most  = fmax(most,
                     _chart->places[place]);
    }

    const double      room  =
        (_chart->axes.whole.x1 - _chart->axes.whole.x0) / 96.0;
    const bool        years = ( (_chart->along.whole)  &&
                                (least >= 1000.0)      &&
                                (most < 3000.0) );
    struct dj_scale2d scale = d_scale2d_linear(least,
                                               most,
                                               (uint32_t)fmax(2.0,
                                                              room),
                                               false);

    axis->format = _chart->along.format;

    // years are not thousands
    axis->format.group = (years) ? "" : axis->format.group;

    if (_chart->along.whole)
    {
        d_scale2d_whole(&scale);
    }

    d_scale2d_hold(&scale,
                   least,
                   most);
    d_axis2d_numbers(axis,
                     scale,
                     &_chart->axes);
    d_axis2d_in_full(axis,
                     &_chart->axes);

    return;
}

/**
 * @brief Stands the first and the last of a row of names at the ends of the
 *        plot, for a line to go from one side to the other.
 *
 * @param[in,out] _chart  the chart, laid out.
 * @param[in]     _after  how far in from the right the last is.
 */
static
void
d_internal_lines2d_spread(
    struct dj_chart2d* _chart,
    double             _after
)
{
    struct dj_scale2d* scale = &_chart->axes.x.scale;
    const double       count = scale->to;

    if ( (scale->kind == D_SCALE2D_BAND) &&
         (scale->count > 1u) )
    {
        const double first = _chart->axes.plot.x0 + INSET;
        const double last  = _chart->axes.plot.x1 - _after;
        const double all   = (last - first) * count / (count - 1.0);

        scale->start = first - (all / (count * 2.0));
        scale->end   = scale->start + all;
    }

    return;
}

/**
 * @brief Finds where everything goes: the names at the ends of the lines where
 *        they can be, and keys where they can not.
 *
 * @param[in,out] _lines  the lines.
 */
static
void
d_internal_lines2d_room(
    struct dj_lines2d* _lines
)
{
    struct dj_chart2d*         chart   = _lines->chart;
    const enum dj_chart2d_keys keys    = chart->how.keys;
    const enum dj_key2d_mark   mark    =
        (_lines->how.area) ? D_KEY2D_BOX : D_KEY2D_LINE;
    const bool                 several = (chart->run_count > 1u);
    const bool                 named   =
        ( (_lines->how.words != D_CHART2D_WORDS_NONE)  &&
          (chart->run_count <= ENDS_MOST)              &&
          (chart->run_count > 0u) );
    double                     right   = 0.0;

    for (uint32_t at = 0u; ( (named) &&
                             (at < chart->run_count) ); ++at)
    {
        right = fmax(right,
                     d_internal_lines2d_name(_lines,
                                             at,
                                             NULL));
    }

    _lines->keyed = ( (keys == D_CHART2D_KEYS_ALWAYS) ||
                      ( (keys == D_CHART2D_KEYS_FITTING)  &&
                        (!named)                          &&
                        (several) ) );
    d_axes2d_lay(&chart->axes,
                 d_chart2d_head(chart,
                                _lines->keyed,
                                mark,
                                NULL),
                 right);
    d_internal_lines2d_spread(chart,
                              (named) ? 0.0 : INSET);
    _lines->ended = ( (named) &&
                      (d_internal_lines2d_apart(_lines)) );

    if ( (named) &&
         (!_lines->ended) )
    {
        _lines->keyed = ( (keys != D_CHART2D_KEYS_NEVER) &&
                          (several) );
        d_axes2d_lay(&chart->axes,
                     d_chart2d_head(chart,
                                    _lines->keyed,
                                    mark,
                                    NULL),
                     0.0);
        d_internal_lines2d_spread(chart,
                                  INSET);
    }

    return;
}

/*
d_lines2d_lay
  The numbers, then the scales, then the room for names.
*/
bool
d_lines2d_lay(
    struct dj_lines2d*               _out,
    struct dj_chart2d*               _chart,
    const struct dj_lines2d_options* _options
)
{
    if (_options)
    {
        _out->how = *_options;
    }
    else
    {
        d_lines2d_options_init(&_out->how);
    }

    const enum dj_chart2d_stack stack  = _out->how.stack;
    const double                height =
        _chart->axes.whole.y1 - _chart->axes.whole.y0;
    double                      least  = 0.0;
    double                      most   = 0.0;

    _out->chart   = _chart;
    _out->stacked = ( (_out->how.area)          &&
                      (_chart->run_count > 1u)  &&
                      (stack != D_CHART2D_STACK_NONE) );
    _out->ended   = false;
    _out->cut     = false;
    _out->keyed   = false;
    _out->tops    = (struct dj_point2d*)calloc(
        ((size_t)_chart->place_count * 2u) + 1u,
        sizeof(struct dj_point2d));
    _out->lows    = (_out->tops) ? (_out->tops + _chart->place_count) : NULL;

    if ( (!_out->tops) ||
         (!d_chart2d_stand(_chart,
                           (_out->stacked) ? stack : D_CHART2D_STACK_NONE)) )
    {
        return false;
    }

    d_chart2d_reach(_chart,
                    &least,
                    &most);

    const double lowest  = (_out->stacked) ? fmin(0.0,
                                                  least) : least;
    const double highest = (_out->stacked) ? fmax(0.0,
                                                  most) : most;

    d_chart2d_reach_rules(_chart,
                          &least,
                          &most);
    d_chart2d_measure(_chart,
                      &_chart->axes.y,
                      least,
                      most,
                      ( (_out->how.area) ||
                        (_chart->how.zero) ),
                      height / 56.0);
    _out->cut = ( (lowest < _chart->axes.y.scale.from) ||
                  (highest > _chart->axes.y.scale.to) );
    d_internal_lines2d_along(_chart);
    d_internal_lines2d_room(_out);

    return true;
}

/*
d_lines2d_release
  The room for a part of one.
*/
void
d_lines2d_release(
    struct dj_lines2d* _lines
)
{
    free(_lines->tops);
    _lines->tops = NULL;
    _lines->lows = NULL;

    return;
}


//==============================================================================
// 2.  DRAWING THEM
//==============================================================================

/**
 * @brief Draws a part of a run that nothing is missing from: the area under it,
 *        or the line.
 *
 * @param[in]     _lines  the lines.
 * @param[in]     _run    which run it is.
 * @param[in]     _count  how many points the part has.
 * @param[in]     _under  whether the area under it is what is drawn.
 * @param[in,out] _scene  the scene.
 */
static
void
d_internal_lines2d_part(
    const struct dj_lines2d* _lines,
    uint32_t                 _run,
    uint32_t                 _count,
    bool                     _under,
    struct dj_scene2d*       _scene
)
{
    const struct dj_look2d*       look  = &_lines->chart->axes.look;
    const struct dj_scene2d_paint paint = _lines->chart->runs[_run].paint;
    struct dj_path2d              path;  // filled before it is read

    if (_count == 0u)
    {
        return;
    }

    if ( (_count == 1u) &&
         (!_under) )
    {
        // nothing beside it to be joined to
        d_scene2d_circle(_scene,
                         _lines->tops[0].x,
                         _lines->tops[0].y,
                         DOT - 1.0)->fill = paint;

        return;
    }

    d_path2d_init(&path);
    d_path2d_move_to(&path,
                     _lines->tops[0].x,
                     _lines->tops[0].y);
    d_path2d_add_course(&path,
                        _lines->tops,
                        _count,
                        _lines->how.course);

    if (_under)
    {
        // and back along what it stands on
        for (uint32_t at = 0u; at < (_count / 2u); ++at)
        {
            const uint32_t          back = (_count - 1u) - at;
            const struct dj_point2d kept = _lines->lows[at];

            _lines->lows[at]   = _lines->lows[back];
            _lines->lows[back] = kept;
        }

        d_path2d_line_to(&path,
                         _lines->lows[0].x,
                         _lines->lows[0].y);
        d_path2d_add_course(&path,
                            _lines->lows,
                            _count,
                            _lines->how.course);
        d_path2d_close(&path);
    }

    struct dj_scene2d_item* item = d_scene2d_path(_scene,
                                                  &path);

    if (_under)
    {
        item->fill    = paint;
        item->opacity = (_lines->stacked) ? (WASH * 3.0) : WASH;
        item->role    = look->roles.under;
    }
    else
    {
        item->stroke = d_scene2d_stroke_round(paint,
                                              LINE_WIDTH);
        item->role   = look->roles.mark;
    }

    d_path2d_release(&path);

    return;
}

/**
 * @brief Begins a group that ends at the plot, for lines that go past it.
 *
 * @param[in]     _lines  the lines.
 * @param[in,out] _scene  the scene.
 */
static
void
d_internal_lines2d_begin(
    const struct dj_lines2d* _lines,
    struct dj_scene2d*       _scene
)
{
    const struct dj_rect2d plot = _lines->chart->axes.plot;
    const double           x    = plot.x0 - DOT;
    const double           y    = plot.y0 - LINE_WIDTH;

    if (_lines->cut)
    {
        // what is in it has its places in the scene
        d_scene2d_clip(d_scene2d_begin(_scene,
                                       0u,
                                       x,
                                       y),
                       (plot.x1 + DOT) - x,
                       (plot.y1 + LINE_WIDTH) - y,
                       0.0);
        d_scene2d_begin(_scene,
                        0u,
                        -x,
                        -y);
    }

    return;
}

/**
 * @brief Ends it.
 *
 * @param[in]     _lines  the lines.
 * @param[in,out] _scene  the scene.
 */
static
void
d_internal_lines2d_end_cut(
    const struct dj_lines2d* _lines,
    struct dj_scene2d*       _scene
)
{
    if (_lines->cut)
    {
        d_scene2d_end(_scene);
        d_scene2d_end(_scene);
    }

    return;
}

/**
 * @brief Draws a run, part by part.
 *
 * @param[in]     _lines  the lines.
 * @param[in]     _run    which run it is.
 * @param[in]     _under  whether its area is what is drawn.
 * @param[in,out] _scene  the scene.
 */
static
void
d_internal_lines2d_run(
    const struct dj_lines2d* _lines,
    uint32_t                 _run,
    bool                     _under,
    struct dj_scene2d*       _scene
)
{
    const struct dj_chart2d*     chart = _lines->chart;
    const struct dj_chart2d_run* run   = &chart->runs[_run];
    const struct dj_scale2d*     up    = &chart->axes.y.scale;
    const double                 low   = fmax(up->from,
                                              fmin(up->to,
                                                   0.0));
    uint32_t                     count = 0u;

    for (uint32_t place = 0u; place < chart->place_count; ++place)
    {
        if (!isnan(run->tops[place]))
        {
            const double base = (_lines->stacked) ? run->bases[place] : low;

            _lines->tops[count].x = d_internal_lines2d_across(chart,
                                                              place);
            _lines->tops[count].y = d_scale2d_place(up,
                                                    run->tops[place]);
            _lines->lows[count].x = _lines->tops[count].x;
            _lines->lows[count].y = d_scale2d_place(up,
                                                    base);
            count                += 1u;
        }
        else if ( (!run->there) ||
                  (run->there[place]) )
        {
            // a place that has no number: the line stops here
            d_internal_lines2d_part(_lines,
                                    _run,
                                    count,
                                    _under,
                                    _scene);
            count = 0u;
        }
    }

    d_internal_lines2d_part(_lines,
                            _run,
                            count,
                            _under,
                            _scene);

    return;
}

/**
 * @brief Draws dots on paper of their own: at every number of a run, or at its
 *        last.
 *
 * @param[in]     _lines  the lines.
 * @param[in]     _run    which run it is.
 * @param[in,out] _scene  the scene.
 */
static
void
d_internal_lines2d_dots(
    const struct dj_lines2d* _lines,
    uint32_t                 _run,
    struct dj_scene2d*       _scene
)
{
    const struct dj_chart2d*     chart = _lines->chart;
    const struct dj_chart2d_run* run   = &chart->runs[_run];
    const struct dj_scale2d*     up    = &chart->axes.y.scale;
    const uint32_t               last  = d_internal_lines2d_last(chart,
                                                                 _run);

    for (uint32_t place = (_lines->how.markers) ? 0u : last;
         place < chart->place_count;
         ++place)
    {
        const double top = run->tops[place];

        // what is missing is neither above nor below, and is not on the scale
        if ( (!( (top >= up->from) &&
                 (top <= up->to) ))       ||
             (isnan(run->values[place]))  ||
             ( (!_lines->how.markers) &&
               (place != last) ) )
        {
            continue;
        }

        const double            x   = d_internal_lines2d_across(chart,
                                                                place);
        const double            y   = d_scale2d_place(up,
                                                      top);
        struct dj_scene2d_item* dot = d_scene2d_circle(_scene,
                                                       x,
                                                       y,
                                                       DOT + (RING / 2.0));

        dot->fill   = run->paint;
        dot->stroke = d_scene2d_stroke_of(chart->axes.look.paper,
                                          RING);
        dot->role   = chart->axes.look.roles.point;
    }

    return;
}

/*
d_lines2d_draw
  What is before what: the words of the axes on all of it.
*/
void
d_lines2d_draw(
    const struct dj_lines2d* _lines,
    struct dj_scene2d*       _scene
)
{
    const struct dj_chart2d* chart  = _lines->chart;
    const bool               dotted = ( (_lines->how.markers) ||
                                        ( (_lines->ended) &&
                                          (!_lines->stacked) ) );

    (void)d_chart2d_head(chart,
                         _lines->keyed,
                         (_lines->how.area) ? D_KEY2D_BOX : D_KEY2D_LINE,
                         _scene);
    d_axes2d_draw_behind(&chart->axes,
                         _scene);

    d_internal_lines2d_begin(_lines,
                             _scene);

    for (uint32_t at = 0u; ( (_lines->how.area) &&
                             (at < chart->run_count) ); ++at)
    {
        d_internal_lines2d_run(_lines,
                               at,
                               true,
                               _scene);
    }

    d_internal_lines2d_end_cut(_lines,
                               _scene);
    d_chart2d_draw_rules(chart,
                         true,
                         _scene);

    // the first is what a reader is shown first, and lies over the others
    for (uint32_t back = chart->run_count; back > 0u; --back)
    {
        const uint32_t at = back - 1u;

        d_scene2d_begin(_scene,
                        chart->runs[at].ref,
                        0.0,
                        0.0)->role = chart->axes.look.roles.series;
        d_internal_lines2d_begin(_lines,
                                 _scene);
        d_internal_lines2d_run(_lines,
                               at,
                               false,
                               _scene);
        d_internal_lines2d_end_cut(_lines,
                                   _scene);

        if (dotted)
        {
            d_internal_lines2d_dots(_lines,
                                    at,
                                    _scene);
        }

        if (_lines->ended)
        {
            d_internal_lines2d_name(_lines,
                                    at,
                                    _scene);
        }

        d_scene2d_end(_scene);
    }

    d_axes2d_draw_before(&chart->axes,
                         _scene);

    return;
}
