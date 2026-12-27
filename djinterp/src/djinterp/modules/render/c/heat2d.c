/*******************************************************************************
* djinterp [render]                                                     heat2d.c
*
*   Cells of a chart, and the key of their colours (heat2d.h).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/render/c/heat2d.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/render/c/heat2d.h"  // its header
// std
#include <math.h>    // HUGE_VAL, fabs, fmax, fmin, isnan, round
#include <stddef.h>  // NULL, size_t
#include <stdlib.h>  // calloc, free
// djinterp
#include "../../../../../inc/djinterp/c/util/color/color_mix.h"  // d_color_rgba_u8_mix
#include "../../../../../inc/djinterp/modules/render/c/axes2d.h"  // d_axes2d_lay
#include "../../../../../inc/djinterp/modules/render/c/captions2d.h"  // d_captions2d_range
#include "../../../../../inc/djinterp/modules/render/c/palette2d.h"  // d_palette2d_ramp
#include "../../../../../inc/djinterp/modules/render/c/text2d.h"  // d_text2d_width


//==============================================================================
// 1.  A HEAT MAP
//==============================================================================

// GAP
//   constant: the paper between two cells.
#define GAP 2.0

/*
d_heat2d_color
  Between the least and the most, or out from the middle.
*/
struct dj_color_rgba_u8
d_heat2d_color(
    const struct dj_heat2d* _heat,
    double                  _value
)
{
    const struct dj_palette2d* palette = &_heat->chart->axes.look.palette;
    const double               reach   = _heat->most - _heat->least;

    if (_heat->two)
    {
        const double far = fmax(fabs(_heat->most - _heat->middle),
                                fabs(_heat->middle - _heat->least));

        return d_palette2d_diverging(
                   palette,
                   (far > 0.0) ? ((_value - _heat->middle) / far) : 0.0);
    }

    return d_palette2d_ramp(
               palette,
               (reach > 0.0) ? ((_value - _heat->least) / reach) : 0.5);
}

/**
 * @brief Draws the key: the colours from the least to the most, and what those
 *        are.
 *
 * @param[in]     _heat   the heat map.
 * @param[in]     _y      its top.
 * @param[in,out] _scene  the scene; NULL to measure it alone.
 * @return how high it is.
 */
static
double
d_internal_heat2d_key(
    const struct dj_heat2d* _heat,
    double                  _y,
    struct dj_scene2d*      _scene
)
{
    const struct dj_chart2d*     chart  = _heat->chart;
    const struct dj_number_text* format = d_chart2d_format(chart,
                                                           0u);
    // filled before read
    struct dj_color_rgba_u8      colors[D_CAPTIONS2D_RANGE];
    char                         least[D_NUMBER_TEXT_MAX];
    char                         most[D_NUMBER_TEXT_MAX];

    for (uint32_t at = 0u; at < D_CAPTIONS2D_RANGE; ++at)
    {
        const double part = (double)at / (double)(D_CAPTIONS2D_RANGE - 1u);

        colors[at] = d_heat2d_color(
                         _heat,
                         _heat->least + (part * (_heat->most - _heat->least)));
    }

    d_chart2d_write(chart,
                    format,
                    _heat->least,
                    least);
    d_chart2d_write(chart,
                    format,
                    _heat->most,
                    most);

    return d_captions2d_range(_scene,
                              &chart->axes.look,
                              chart->axes.whole.x0,
                              _y,
                              colors,
                              least,
                              most);
}

/*
d_heat2d_lay
  What the colours are of, and then the room of the cells.
*/
bool
d_heat2d_lay(
    struct dj_heat2d*               _out,
    struct dj_chart2d*              _chart,
    const struct dj_heat2d_options* _options
)
{
    if (_options)
    {
        _out->how = *_options;
    }
    else
    {
        d_heat2d_options_init(&_out->how);
    }

    _out->chart  = _chart;
    _out->least  = 0.0;
    _out->most   = 0.0;
    _out->middle = 0.0;
    _out->two    = false;
    _out->keyed  = false;
    _out->names  = (const char**)calloc((size_t)_chart->run_count + 1u,
                                        sizeof(const char*));

    if ( (!_out->names) ||
         (!d_chart2d_stand(_chart,
                           D_CHART2D_STACK_NONE)) )
    {
        return false;
    }

    if ( (_chart->run_count == 0u) ||
         (_chart->place_count == 0u) )
    {
        return true;
    }

    for (uint32_t at = 0u; at < _chart->run_count; ++at)
    {
        _out->names[at] = _chart->runs[at].label;
    }

    double     from;  // filled before they are read
    double     to;
    const bool middle = (fabs(_out->how.middle) < HUGE_VAL);

    d_chart2d_reach(_chart,
                    &_out->least,
                    &_out->most);
    d_chart2d_chosen(_chart,
                     &from,
                     &to);
    _out->least  = (isnan(from)) ? _out->least : from;
    _out->most   = (isnan(to)) ? _out->most : to;
    _out->middle = (middle) ? _out->how.middle : 0.0;
    _out->two    = ( (middle) ||
                     ( (_out->least < 0.0) &&
                       (_out->most > 0.0) ) );
    _out->keyed  = ( (_chart->how.keys != D_CHART2D_KEYS_NEVER) &&
                     (_out->most > _out->least) );

    double head = d_chart2d_head(_chart,
                                 false,
                                 D_KEY2D_BOX,
                                 NULL);

    head                += (_out->keyed) ? d_internal_heat2d_key(
                                               _out,
                                               _chart->axes.whole.y0 + head,
                                               NULL) : 0.0;
    _chart->axes.x.label = _chart->along.label;
    d_axis2d_names(&_chart->axes.x,
                   _chart->names,
                   _chart->place_count,
                   true,
                   &_chart->axes);
    d_axis2d_names(&_chart->axes.y,
                   _out->names,
                   _chart->run_count,
                   true,
                   &_chart->axes);
    d_axes2d_lay(&_chart->axes,
                 head,
                 0.0);

    return true;
}

/*
d_heat2d_release
  The rows' names.
*/
void
d_heat2d_release(
    struct dj_heat2d* _heat
)
{
    free((void*)_heat->names);
    _heat->names               = NULL;
    _heat->chart->axes.y.names = NULL;

    return;
}

/*
d_heat2d_box
  The room of its row and its column, with paper about it.
*/
struct dj_rect2d
d_heat2d_box(
    const struct dj_heat2d* _heat,
    uint32_t                _run,
    uint32_t                _place
)
{
    const struct dj_scale2d* across = &_heat->chart->axes.x.scale;
    const struct dj_scale2d* down   = &_heat->chart->axes.y.scale;
    const double             wide   = d_scale2d_room(across);
    const double             high   = d_scale2d_room(down);
    const double             x      =
        d_scale2d_place(across,
                        (double)_place) - (wide / 2.0);
    const double             y      =
        d_scale2d_place(down,
                        (double)_run) - (high / 2.0);
    const double             gap    = fmin(GAP,
                                           fmin(wide,
                                                high) * 0.2);

    return d_rect2d_make(x + (gap / 2.0),
                         y + (gap / 2.0),
                         wide - gap,
                         high - gap);
}


//==============================================================================
// 2.  DRAWING IT
//==============================================================================

/**
 * @brief Draws a cell, and its number in it where that fits.
 *
 * @param[in]     _heat   the heat map.
 * @param[in]     _run    which row it is in.
 * @param[in]     _place  which column.
 * @param[in,out] _scene  the scene.
 */
static
void
d_internal_heat2d_cell(
    const struct dj_heat2d* _heat,
    uint32_t                _run,
    uint32_t                _place,
    struct dj_scene2d*      _scene
)
{
    const struct dj_chart2d*     chart = _heat->chart;
    const struct dj_look2d*      look  = &chart->axes.look;
    const struct dj_chart2d_run* run   = &chart->runs[_run];
    const struct dj_rect2d       box   = d_heat2d_box(_heat,
                                                      _run,
                                                      _place);
    const double                 wide  = box.x1 - box.x0;
    const double                 high  = box.y1 - box.y0;
    const double                 value = run->values[_place];
    const uint32_t               ref   = (run->refs) ? run->refs[_place] : 0u;
    const double                 least = fmin(
        d_scale2d_room(&chart->axes.x.scale),
        d_scale2d_room(&chart->axes.y.scale));
    const double                 round = fmin(3.0,
                                              least * 0.15);

    if (isnan(value))
    {
        // nothing is known of it, which is not that there is nothing
        struct dj_scene2d_item* none = d_scene2d_rect(_scene,
                                                      box.x0,
                                                      box.y0,
                                                      wide,
                                                      high,
                                                      round);

        none->fill = d_scene2d_paint_solid(d_color_rgba_u8_mix(
                                               look->palette.paper,
                                               look->palette.ink,
                                               0.045),
                                           0u);
        none->role = look->roles.mark;

        return;
    }

    const struct dj_color_rgba_u8 color  = d_heat2d_color(_heat,
                                                          value);
    const double                  text   = look->text;
    // filled before it is read
    char                          number[D_NUMBER_TEXT_MAX];
    const size_t                  size   = d_chart2d_write(chart,
                                                           d_chart2d_format(
                                                               chart,
                                                               _run),
                                                           value,
                                                           number);
    const double                  needed = d_text2d_width(number,
                                                          size,
                                                          text * 0.9,
                                                          400) + 6.0;

    // its number is part of it, for a pointer on that is on the cell
    d_scene2d_begin(_scene,
                    ref,
                    box.x0,
                    box.y0)->hit = (ref != 0u);

    struct dj_scene2d_item* cell = d_scene2d_rect(_scene,
                                                  0.0,
                                                  0.0,
                                                  wide,
                                                  high,
                                                  round);

    cell->fill = d_scene2d_paint_solid(color,
                                       0u);
    cell->role = look->roles.mark;

    if ( (_heat->how.words != D_CHART2D_WORDS_NONE)  &&
         (needed <= wide)                            &&
         ((text + 4.0) <= high) )
    {
        struct dj_scene2d_item* label = d_scene2d_text(
                                            _scene,
                                            wide / 2.0,
                                            (high / 2.0) + (text * 0.32),
                                            number,
                                            size,
                                            text * 0.9,
                                            400,
                                            D_SCENE2D_ANCHOR_MIDDLE);

        label->fill = d_look2d_on(color);
        label->role = look->roles.label;
    }

    d_scene2d_end(_scene);

    return;
}

/*
d_heat2d_draw
  Row by row.
*/
void
d_heat2d_draw(
    const struct dj_heat2d* _heat,
    struct dj_scene2d*      _scene
)
{
    const struct dj_chart2d* chart = _heat->chart;
    const double             head  = d_chart2d_head(chart,
                                                    false,
                                                    D_KEY2D_BOX,
                                                    _scene);

    if ( (chart->run_count == 0u) ||
         (chart->place_count == 0u) )
    {
        return;
    }

    if (_heat->keyed)
    {
        (void)d_internal_heat2d_key(_heat,
                                    chart->axes.whole.y0 + head,
                                    _scene);
    }

    for (uint32_t at = 0u; at < chart->run_count; ++at)
    {
        d_scene2d_begin(_scene,
                        chart->runs[at].ref,
                        0.0,
                        0.0)->role = chart->axes.look.roles.series;

        for (uint32_t place = 0u; place < chart->place_count; ++place)
        {
            d_internal_heat2d_cell(_heat,
                                   at,
                                   place,
                                   _scene);
        }

        d_scene2d_end(_scene);
    }

    d_axes2d_draw_before(&chart->axes,
                         _scene);

    return;
}
