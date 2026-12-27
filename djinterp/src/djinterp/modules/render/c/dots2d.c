/*******************************************************************************
* djinterp [render]                                                     dots2d.c
*
*   Dots of a chart, their names, and the line through them (dots2d.h).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/render/c/dots2d.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/render/c/dots2d.h"  // its header
// std
#include <math.h>    // HUGE_VAL, fmax, fmin, isnan, sqrt
#include <stddef.h>  // NULL, size_t
#include <stdlib.h>  // calloc, free
#include <string.h>  // strlen
// djinterp
#include "../../../../../inc/djinterp/c/util/color/color_mix.h"  // d_color_rgba_u8_with_alpha
#include "../../../../../inc/djinterp/modules/render/c/axes2d.h"  // d_axes2d_lay
#include "../../../../../inc/djinterp/modules/render/c/labels2d.h"  // dj_labels2d
#include "../../../../../inc/djinterp/modules/render/c/text2d.h"  // d_text2d_width


//==============================================================================
// 1.  DOTS
//==============================================================================

// DOT, LARGE, MANY, NAMED_MOST
//   constants: how large a dot is that says no size, how large the largest is
// that does, from how many on dots are small and are not found, and up to how
// many are named where nobody says so.
#define DOT        4.5
#define LARGE      22.0
#define MANY       3000u
#define NAMED_MOST 24u

/**
 * @brief Whether a dot is of a run, and has both its numbers.
 *
 * @param[in] _dot  the dot.
 * @param[in] _run  the run.
 * @return true if so.
 */
static
bool
d_internal_dots2d_is(
    const struct dj_dots2d_dot* _dot,
    uint32_t                    _run
)
{
    return ( (_dot->run == _run)  &&
             (!isnan(_dot->x))    &&
             (!isnan(_dot->y)) );
}

/**
 * @brief Finds where the plot is, with room beside it for a large dot at its
 *        end.
 *
 * @param[in,out] _dots  the dots, their scales known.
 */
static
void
d_internal_dots2d_room(
    struct dj_dots2d* _dots
)
{
    struct dj_axes2d* axes = &_dots->chart->axes;
    const double      head = d_chart2d_head(_dots->chart,
                                            _dots->keyed,
                                            D_KEY2D_DOT,
                                            NULL);
    double            past = 0.0;

    d_axes2d_lay(axes,
                 head,
                 0.0);

    for (uint32_t at = 0u; ( (_dots->how.sized) &&
                             (at < _dots->dot_count) ); ++at)
    {
        const double end = d_dots2d_box(_dots,
                                        at).x1 + D_DOTS2D_RING;

        past = fmax(past,
                    (d_dots2d_shows(_dots,
                                    at)) ? (end - axes->whole.x1) : 0.0);
    }

    if (past > 0.0)
    {
        d_axes2d_lay(axes,
                     head,
                     past);
    }

    return;
}

/*
d_dots2d_lay
  Both scales go as far as the dots do.
*/
void
d_dots2d_lay(
    struct dj_dots2d*               _out,
    struct dj_chart2d*              _chart,
    const struct dj_dots2d_dot*     _dots,
    uint32_t                        _count,
    const struct dj_dots2d_options* _options
)
{
    const struct dj_rect2d     whole = _chart->axes.whole;
    const enum dj_chart2d_keys keys  = _chart->how.keys;
    struct dj_rect2d           reach = d_rect2d_none();

    if (_options)
    {
        _out->how = *_options;
    }
    else
    {
        d_dots2d_options_init(&_out->how);
    }

    _out->chart     = _chart;
    _out->dots      = _dots;
    _out->dot_count = _count;
    _out->count     = 0u;
    _out->most      = 0.0;
    _out->keyed     = ( (keys == D_CHART2D_KEYS_ALWAYS) ||
                        ( (keys == D_CHART2D_KEYS_FITTING) &&
                          (_chart->run_count > 1u) ) );

    for (uint32_t at = 0u; at < _count; ++at)
    {
        if (d_internal_dots2d_is(&_dots[at],
                                 _dots[at].run))
        {
            reach        = d_rect2d_add(reach,
                                        _dots[at].x,
                                        _dots[at].y);
            _out->most   = fmax(_out->most,
                                _dots[at].much);
            _out->count += 1u;
        }
    }

    _out->many = (_out->count > MANY);

    if (_out->count == 0u)
    {
        return;
    }

    d_chart2d_reach_rules(_chart,
                          &reach.y0,
                          &reach.y1);
    d_chart2d_measure(_chart,
                      &_chart->axes.y,
                      reach.y0,
                      reach.y1,
                      _chart->how.zero,
                      (whole.y1 - whole.y0) / 56.0);

    const double      room   = (whole.x1 - whole.x0) / 96.0;
    struct dj_scale2d across = d_scale2d_linear(reach.x0,
                                                reach.x1,
                                                (uint32_t)fmax(2.0,
                                                               room),
                                                false);

    if (_chart->along.whole)
    {
        d_scale2d_whole(&across);
    }

    _chart->axes.x.label  = _chart->along.label;
    _chart->axes.x.format = _chart->along.format;
    d_axis2d_numbers(&_chart->axes.x,
                     across,
                     &_chart->axes);
    _chart->axes.x.ruled = _chart->axes.y.ruled;

    d_internal_dots2d_room(_out);

    return;
}

/*
d_dots2d_shows
  One that is missing is not on them.
*/
bool
d_dots2d_shows(
    const struct dj_dots2d* _dots,
    uint32_t                _at
)
{
    const struct dj_dots2d_dot* dot    = &_dots->dots[_at];
    const struct dj_scale2d*    across = &_dots->chart->axes.x.scale;
    const struct dj_scale2d*    up     = &_dots->chart->axes.y.scale;

    return ( (dot->run < _dots->chart->run_count)  &&
             (dot->x >= across->from)              &&
             (dot->x <= across->to)                &&
             (dot->y >= up->from)                  &&
             (dot->y <= up->to) );
}

/*
d_dots2d_box
  By the root of it.
*/
struct dj_rect2d
d_dots2d_box(
    const struct dj_dots2d* _dots,
    uint32_t                _at
)
{
    const struct dj_dots2d_dot* dot    = &_dots->dots[_at];
    const double                x      = d_scale2d_place(
                                             &_dots->chart->axes.x.scale,
                                             dot->x);
    const double                y      = d_scale2d_place(
                                             &_dots->chart->axes.y.scale,
                                             dot->y);
    double                      radius = (_dots->many) ? 2.0 : DOT;

    if ( (_dots->how.sized) &&
         (_dots->most > 0.0) )
    {
        const double part = fmax(0.0,
                                 dot->much / _dots->most);

        radius = (isnan(part)) ? 2.0 : fmax(2.0,
                                            sqrt(part) * LARGE);
    }

    return d_rect2d_make(x - radius,
                         y - radius,
                         radius * 2.0,
                         radius * 2.0);
}


//==============================================================================
// 2.  DRAWING THEM
//==============================================================================

/**
 * @brief Draws the straight line that is least far from the dots of a run.
 *
 * @param[in]     _dots   the dots.
 * @param[in]     _run    the run.
 * @param[out]    _ends   receives where it begins and ends.
 * @param[in,out] _scene  the scene.
 * @return true if there is one: of three dots or more that are not over one
 *         another.
 */
static
bool
d_internal_dots2d_trend(
    const struct dj_dots2d* _dots,
    uint32_t                _run,
    struct dj_point2d       _ends[2],
    struct dj_scene2d*      _scene
)
{
    static const double      DASHES[2] = { 6.0, 4.0 };
    const struct dj_chart2d* chart     = _dots->chart;
    const struct dj_axes2d*  axes      = &chart->axes;
    double                   count     = 0.0;
    double                   mean_x    = 0.0;
    double                   mean_y    = 0.0;
    double                   together  = 0.0;
    double                   alone     = 0.0;
    double                   least     = HUGE_VAL;
    double                   most      = -HUGE_VAL;

    for (uint32_t at = 0u; at < _dots->dot_count; ++at)
    {
        if (d_internal_dots2d_is(&_dots->dots[at],
                                 _run))
        {
            const double x    = _dots->dots[at].x;
            const double y    = _dots->dots[at].y;
            const double from = x - mean_x;

            // one number at a time, so that large ones lose nothing
            count    += 1.0;
            mean_x   += from / count;
            mean_y   += (y - mean_y) / count;
            together += from * (y - mean_y);
            alone    += from * (x - mean_x);
            least     = fmin(least,
                             x);
            most      = fmax(most,
                             x);
        }
    }

    if ( (count < 3.0) ||
         (alone <= 0.0) )
    {
        return false;
    }

    const double                  slope  = together / alone;
    const struct dj_scene2d_paint paint  =
        (chart->run_count > 1u) ? chart->runs[_run].paint : axes->look.quiet;
    struct dj_scene2d_stroke      stroke = d_scene2d_stroke_of(paint,
                                                               1.5);

    d_scene2d_dash(_scene,
                   &stroke,
                   DASHES,
                   2u);
    _ends[0].x = d_scale2d_place(&axes->x.scale,
                                 least);
    _ends[0].y = d_scale2d_place(&axes->y.scale,
                                 mean_y + (slope * (least - mean_x)));
    _ends[1].x = d_scale2d_place(&axes->x.scale,
                                 most);
    _ends[1].y = d_scale2d_place(&axes->y.scale,
                                 mean_y + (slope * (most - mean_x)));

    struct dj_scene2d_item* group = d_scene2d_begin(_scene,
                                                    0u,
                                                    axes->plot.x0,
                                                    axes->plot.y0);

    d_scene2d_clip(group,
                   axes->plot.x1 - axes->plot.x0,
                   axes->plot.y1 - axes->plot.y0,
                   0.0);

    struct dj_scene2d_item* line = d_scene2d_line(_scene,
                                                  _ends[0].x - axes->plot.x0,
                                                  _ends[0].y - axes->plot.y0,
                                                  _ends[1].x - axes->plot.x0,
                                                  _ends[1].y - axes->plot.y0);

    line->stroke = stroke;
    line->role   = axes->look.roles.trend;
    d_scene2d_end(_scene);

    return true;
}

/**
 * @brief Draws a dot.
 *
 * @param[in]     _dots    the dots.
 * @param[in]     _at      which.
 * @param[in,out] _labels  where there are dots and words.
 * @param[in,out] _scene   the scene.
 */
static
void
d_internal_dots2d_dot(
    const struct dj_dots2d* _dots,
    uint32_t                _at,
    struct dj_labels2d*     _labels,
    struct dj_scene2d*      _scene
)
{
    const struct dj_look2d*       look   = &_dots->chart->axes.look;
    const struct dj_dots2d_dot*   dot    = &_dots->dots[_at];
    const struct dj_scene2d_paint paint  = _dots->chart->runs[dot->run].paint;
    const struct dj_rect2d        box    = d_dots2d_box(_dots,
                                                        _at);
    const double                  radius = (box.x1 - box.x0) / 2.0;
    const double                  x      = (box.x0 + box.x1) / 2.0;
    const double                  y      = (box.y0 + box.y1) / 2.0;
    struct dj_scene2d_item*       drawn  = NULL;

    if (_dots->many)
    {
        drawn          = d_scene2d_circle(_scene,
                                          x,
                                          y,
                                          radius);
        drawn->fill    = paint;
        drawn->opacity = 0.5;
        drawn->role    = look->roles.point;

        return;
    }

    d_scene2d_begin(_scene,
                    dot->ref,
                    x,
                    y)->hit = (dot->ref != 0u);
    drawn                                        = d_scene2d_circle(
        _scene,
        0.0,
        0.0,
        radius + (D_DOTS2D_RING / 2.0));
    drawn->fill                                  = paint;
    drawn->fill.color                            =
        (_dots->how.sized) ? d_color_rgba_u8_with_alpha(paint.color,
                                                        0.62) : paint.color;
    drawn->stroke                                = d_scene2d_stroke_of(
        (dot->picked) ? look->ink : look->paper,
        D_DOTS2D_RING);
    drawn->role                                  = look->roles.mark;
    drawn->hit                                   = (dot->ref != 0u);
    d_scene2d_end(_scene);
    d_labels2d_take(_labels,
                    box);

    return;
}

/**
 * @brief Writes the name of a dot beside it, on a little paper, where there is
 *        room.
 *
 * @param[in]     _dots        the dots.
 * @param[in]     _at          which.
 * @param[in]     _lines       the ends of the lines through dots, two for each.
 * @param[in]     _line_count  how many lines.
 * @param[in,out] _labels      where there are dots and words.
 * @param[in,out] _scene       the scene.
 */
static
void
d_internal_dots2d_name(
    const struct dj_dots2d*  _dots,
    uint32_t                 _at,
    const struct dj_point2d* _lines,
    uint32_t                 _line_count,
    struct dj_labels2d*      _labels,
    struct dj_scene2d*       _scene
)
{
    const struct dj_look2d* look   = &_dots->chart->axes.look;
    const char*             name   = _dots->dots[_at].label;
    const size_t            length = strlen(name);
    const struct dj_point2d size =
        { d_text2d_width(name, length, look->text, 400), look->text };
    struct dj_rect2d        box;  // filled before it is read

    if ( (length == 0u) ||
         (!d_labels2d_beside(_labels,
                             d_dots2d_box(_dots,
                                          _at),
                             size,
                             4.0,
                             _lines,
                             _line_count,
                             &box)) )
    {
        return;
    }

    struct dj_scene2d_item* paper = d_scene2d_rect(_scene,
                                                   box.x0 - 1.0,
                                                   box.y0,
                                                   size.x + 2.0,
                                                   size.y + 1.0,
                                                   2.0);

    // a line may run under it
    paper->fill    = look->paper;
    paper->opacity = 0.72;

    struct dj_scene2d_item* label = d_scene2d_text(_scene,
                                                   box.x0,
                                                   box.y0 + (size.y * 0.85),
                                                   name,
                                                   length,
                                                   look->text,
                                                   400,
                                                   D_SCENE2D_ANCHOR_START);

    label->fill = look->quiet;
    label->role = look->roles.label;

    return;
}

/**
 * @brief Draws the dots, those of each run in a group, and then the names of
 *        those that have room.
 *
 * @param[in]     _dots        the dots.
 * @param[in]     _lines       the ends of the lines through dots, two for each.
 * @param[in]     _line_count  how many lines.
 * @param[in,out] _scene       the scene.
 */
static
void
d_internal_dots2d_marks(
    const struct dj_dots2d*  _dots,
    const struct dj_point2d* _lines,
    uint32_t                 _line_count,
    struct dj_scene2d*       _scene
)
{
    const struct dj_chart2d*    chart = _dots->chart;
    const enum dj_chart2d_words words = _dots->how.words;
    const bool                  few   = ( (words == D_CHART2D_WORDS_FITTING) &&
                                          (_dots->count <= NAMED_MOST) );
    const bool                  named = ( (!_dots->many) &&
                                          ( (few) ||
                                            (words == D_CHART2D_WORDS_ALL) ) );
    struct dj_labels2d          labels;  // filled before it is read

    // a name may stand past the plot to the right, where the picture goes on
    d_labels2d_init(&labels,
                    chart->axes.plot);
    labels.within.x1 = chart->axes.whole.x1;

    for (uint32_t run = 0u; run < chart->run_count; ++run)
    {
        d_scene2d_begin(_scene,
                        chart->runs[run].ref,
                        0.0,
                        0.0)->role = chart->axes.look.roles.series;

        for (uint32_t at = 0u; at < _dots->dot_count; ++at)
        {
            if ( (_dots->dots[at].run == run) &&
                 (d_dots2d_shows(_dots,
                                 at)) )
            {
                d_internal_dots2d_dot(_dots,
                                      at,
                                      &labels,
                                      _scene);
            }
        }

        d_scene2d_end(_scene);
    }

    for (uint32_t run = 0u; ( (named) &&
                              (run < chart->run_count) ); ++run)
    {
        for (uint32_t at = 0u; at < _dots->dot_count; ++at)
        {
            if ( (_dots->dots[at].run == run) &&
                 (d_dots2d_shows(_dots,
                                 at)) )
            {
                d_internal_dots2d_name(_dots,
                                       at,
                                       _lines,
                                       _line_count,
                                       &labels,
                                       _scene);
            }
        }
    }

    d_labels2d_release(&labels);

    return;
}

/*
d_dots2d_draw
  What is before what: the names on all of it.
*/
void
d_dots2d_draw(
    const struct dj_dots2d* _dots,
    struct dj_scene2d*      _scene
)
{
    const struct dj_chart2d* chart = _dots->chart;
    const bool               some  = (_dots->count > 0u);

    (void)d_chart2d_head(chart,
                         ( (some) &&
                           (_dots->keyed) ),
                         D_KEY2D_DOT,
                         _scene);

    if (!some)
    {
        return;
    }

    struct dj_point2d* lines = (struct dj_point2d*)calloc(
        ((size_t)chart->run_count * 2u) + 1u,
        sizeof(struct dj_point2d));
    uint32_t           count = 0u;

    d_axes2d_draw_behind(&chart->axes,
                         _scene);
    d_axes2d_draw_before(&chart->axes,
                         _scene);
    d_chart2d_draw_rules(chart,
                         true,
                         _scene);

    for (uint32_t run = 0u; ( (lines)             &&
                              (_dots->how.trend)  &&
                              (run < chart->run_count) ); ++run)
    {
        count += (d_internal_dots2d_trend(_dots,
                                          run,
                                          lines + (count * 2u),
                                          _scene)) ? 1u : 0u;
    }

    _scene->lost = ( (_scene->lost) ||
                     (lines == NULL) );
    d_internal_dots2d_marks(_dots,
                            lines,
                            count,
                            _scene);
    free(lines);

    return;
}
