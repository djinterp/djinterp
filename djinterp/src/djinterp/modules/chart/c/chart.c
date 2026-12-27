/*******************************************************************************
* djinterp [chart]                                                       chart.c
*
*   What a chart is told, and what is asked of it (chart.h).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/chart/c/chart.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.26
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/chart/c/chart.h"  // its header
// std
#include <math.h>    // fmax, fmin
#include <stddef.h>  // size_t, NULL
#include <stdlib.h>  // free, malloc, realloc
#include <string.h>  // strlen
// djinterp
#include "../../../../../inc/djinterp/modules/render/c/look2d.h"  // d_look2d_open
#include "./chart_draw.h"  // d_internal_chart_draw
#include "./chart_lay.h"  // d_internal_chart_lay


//==============================================================================
// 1.  SAYING WHAT IT IS
//==============================================================================

/**
 * @brief Begins a layer with nothing said.
 *
 * @param[out] _layer  the layer.
 * @param[in]  _frame  its table; NULL for none.
 * @param[in]  _mark   what its rows are drawn as.
 */
static
void
d_internal_chart_layer_init(
    struct dj_chart_layer*       _layer,
    const struct dj_chart_frame* _frame,
    const struct dj_chart_mark*  _mark
)
{
    _layer->frame      = _frame;
    _layer->mark       = *_mark;
    _layer->step_count = 0u;
    _layer->words      = NULL;
    _layer->lost       = false;

    for (uint32_t at = 0u; at < D_CHART_STEPS; ++at)
    {
        _layer->steps[at] = d_chart_step_of(NULL);
    }

    for (uint32_t at = 0u; at < D_CHART_CHANNELS; ++at)
    {
        _layer->binds[at].kind   = D_CHART_BIND_NONE;
        _layer->binds[at].text   = NULL;
        _layer->binds[at].number = 0.0;
        _layer->binds[at].color  = d_color_rgba_u8_from_rgb_hex(0u);
    }

    return;
}

/*
d_chart_init
  The scales are all to be found.
*/
void
d_chart_init(
    struct dj_chart* _chart
)
{
    const struct dj_chart_mark none = d_chart_dots();

    _chart->options = d_chart_options_default();
    _chart->layers  = NULL;
    _chart->count   = 0u;
    _chart->room    = 0u;
    _chart->title   = "";
    _chart->about   = "";
    _chart->columns = NULL;
    _chart->rows    = NULL;
    _chart->words   = NULL;
    _chart->laid    = NULL;
    _chart->lost    = false;
    d_chart_fault_init(&_chart->fault);
    d_internal_chart_layer_init(&_chart->spare,
                                NULL,
                                &none);

    for (uint32_t at = 0u; at < D_CHART_SCALES; ++at)
    {
        d_chart_scale_init(&_chart->scales[at]);
    }

    // how large a thing looks is from nothing on
    _chart->scales[D_CHART_SCALE_SIZE].zero = true;

    return;
}

/*
d_chart_release
  What it was told, and what was found.
*/
void
d_chart_release(
    struct dj_chart* _chart
)
{
    for (uint32_t at = 0u; at < _chart->count; ++at)
    {
        d_text_intern_free(_chart->layers[at]->words);
        free(_chart->layers[at]);
    }

    free(_chart->layers);
    d_text_intern_free(_chart->spare.words);
    d_text_intern_free(_chart->words);
    d_internal_chart_forget(_chart->laid);
    d_chart_init(_chart);

    return;
}

/**
 * @brief Keeps a text that a program says.
 *
 * @param[in,out] _words  those there are; NULL for none yet.
 * @param[in]     _text   the text; may be NULL.
 * @param[out]    _lost   set without memory, and else left.
 * @return the text as it is kept; NULL for NULL, and "" without memory.
 */
static
const char*
d_internal_chart_keep(
    struct dj_text_intern** _words,
    const char*             _text,
    bool*                   _lost
)
{
    if (!_text)
    {
        return NULL;
    }

    *_words = (*_words) ? *_words : d_text_intern_new();

    const uint32_t word =
        (*_words) ? d_text_intern_add(*_words,
                                      _text,
                                      strlen(_text)) : D_TEXT_INTERN_NONE;

    if (word == D_TEXT_INTERN_NONE)
    {
        *_lost = true;

        return "";
    }

    return d_text_intern_text(*_words,
                              word);
}

/*
d_chart_title
  Kept.
*/
void
d_chart_title(
    struct dj_chart* _chart,
    const char*      _title,
    const char*      _about
)
{
    _chart->title = d_internal_chart_keep(&_chart->words,
                                          (_title) ? _title : "",
                                          &_chart->lost);
    _chart->about = d_internal_chart_keep(&_chart->words,
                                          (_about) ? _about : "",
                                          &_chart->lost);

    return;
}

/*
d_chart_panels
  Kept. What a step makes is made for each panel by itself.
*/
void
d_chart_panels(
    struct dj_chart* _chart,
    const char*      _columns,
    const char*      _rows
)
{
    _chart->columns = d_internal_chart_keep(&_chart->words,
                                            _columns,
                                            &_chart->lost);
    _chart->rows    = d_internal_chart_keep(&_chart->words,
                                            _rows,
                                            &_chart->lost);

    return;
}

/*
d_chart_scale
  x and x2 are on one.
*/
struct dj_chart_scale*
d_chart_scale(
    struct dj_chart*      _chart,
    enum dj_chart_channel _channel
)
{
    const enum dj_chart_scale_at at = d_chart_channel_scale(_channel);

    return &_chart->scales[(at != D_CHART_SCALE_NONE) ? at : D_CHART_SCALE_X];
}

/*
d_chart_label
  Kept.
*/
void
d_chart_label(
    struct dj_chart*      _chart,
    enum dj_chart_channel _channel,
    const char*           _label
)
{
    d_chart_scale(_chart,
                  _channel)->label = d_internal_chart_keep(&_chart->words,
                                                           _label,
                                                           &_chart->lost);

    return;
}

/*
d_chart_add
  Each where it stays.
*/
struct dj_chart_layer*
d_chart_add(
    struct dj_chart*             _chart,
    const struct dj_chart_frame* _frame,
    struct dj_chart_mark         _mark
)
{
    struct dj_chart_layer* layer =
        (struct dj_chart_layer*)malloc(sizeof(struct dj_chart_layer));

    if ( (layer) &&
         (_chart->count == _chart->room) )
    {
        const uint32_t          room =
            (_chart->room == 0u) ? 4u : (_chart->room * 2u);
        struct dj_chart_layer** more = (struct dj_chart_layer**)realloc(
            _chart->layers,
            (size_t)room * sizeof(struct dj_chart_layer*));

        if (!more)
        {
            free(layer);
            layer = NULL;
        }
        else
        {
            _chart->layers = more;
            _chart->room   = room;
        }
    }

    if (!layer)
    {
        _chart->lost = true;

        return &_chart->spare;
    }

    d_internal_chart_layer_init(layer,
                                _frame,
                                &_mark);
    _chart->layers[_chart->count++] = layer;

    return layer;
}

/*
d_chart_step
  With what it was told, kept.
*/
void
d_chart_step(
    struct dj_chart_layer* _layer,
    struct dj_chart_step   _step
)
{
    struct dj_text_intern** words = &_layer->words;
    struct dj_chart_step*   step;

    if (_layer->step_count >= D_CHART_STEPS)
    {
        // one too many is counted, for the chart to say so
        _layer->step_count = D_CHART_STEPS + 1u;

        return;
    }

    step        = &_layer->steps[_layer->step_count++];
    *step       = _step;
    step->of    = d_internal_chart_keep(words,
                                        _step.of,
                                        &_layer->lost);
    step->to    = d_internal_chart_keep(words,
                                        _step.to,
                                        &_layer->lost);
    step->along = d_internal_chart_keep(words,
                                        _step.along,
                                        &_layer->lost);
    step->as    = d_internal_chart_keep(words,
                                        _step.as,
                                        &_layer->lost);

    for (uint32_t at = 0u; ( (at < _step.by_count) &&
                             (at < D_CHART_GROUPS_BY) ); ++at)
    {
        step->by[at] = d_internal_chart_keep(words,
                                             _step.by[at],
                                             &_layer->lost);
    }

    return;
}

/*
d_chart_bind
  The last that is said is what it is by.
*/
void
d_chart_bind(
    struct dj_chart_layer* _layer,
    enum dj_chart_channel  _channel,
    const char*            _column
)
{
    _layer->binds[_channel].kind =
        (_column) ? D_CHART_BIND_COLUMN : D_CHART_BIND_NONE;
    _layer->binds[_channel].text = d_internal_chart_keep(&_layer->words,
                                                         _column,
                                                         &_layer->lost);

    return;
}

/*
d_chart_bind_number
  On the scale of the channel.
*/
void
d_chart_bind_number(
    struct dj_chart_layer* _layer,
    enum dj_chart_channel  _channel,
    double                 _number
)
{
    _layer->binds[_channel].kind   = D_CHART_BIND_NUMBER;
    _layer->binds[_channel].number = _number;

    return;
}

/*
d_chart_bind_text
  For a colour it is a name among the others, with a key: "Forecast" for a
layer that is one.
*/
void
d_chart_bind_text(
    struct dj_chart_layer* _layer,
    enum dj_chart_channel  _channel,
    const char*            _text
)
{
    _layer->binds[_channel].kind = D_CHART_BIND_TEXT;
    _layer->binds[_channel].text = d_internal_chart_keep(&_layer->words,
                                                         (_text) ? _text : "",
                                                         &_layer->lost);

    return;
}

/*
d_chart_bind_color
  As it is, with no key.
*/
void
d_chart_bind_color(
    struct dj_chart_layer*  _layer,
    struct dj_color_rgba_u8 _color
)
{
    _layer->binds[D_CHART_COLOR].kind  = D_CHART_BIND_COLOR;
    _layer->binds[D_CHART_COLOR].color = _color;

    return;
}


//==============================================================================
// 2.  DRAWING IT
//==============================================================================

/**
 * @brief Finds all there is to a chart, for it to be drawn.
 *
 * @param[in,out] _chart  the chart.
 * @return true, or false where something it is told can not be, and why in it.
 */
static
bool
d_internal_chart_find_all(
    struct dj_chart* _chart
)
{
    bool lost = ( (_chart->lost) ||
                  (_chart->spare.lost) );

    for (uint32_t at = 0u; at < _chart->count; ++at)
    {
        lost = ( (lost) ||
                 (_chart->layers[at]->lost) );
    }

    d_chart_fault_init(&_chart->fault);
    d_internal_chart_forget(_chart->laid);
    _chart->laid = NULL;

    if (lost)
    {
        return d_chart_fault_memory(&_chart->fault);
    }

    _chart->laid = d_internal_chart_lay(_chart,
                                        &_chart->fault);

    return (_chart->laid != NULL);
}

/*
d_chart_draw
  Everything is found anew, for the tables may have changed.
*/
bool
d_chart_draw(
    struct dj_chart*   _chart,
    struct dj_scene2d* _scene
)
{
    if (!d_internal_chart_find_all(_chart))
    {
        return false;
    }

    return ( (d_internal_chart_draw(_chart,
                                    _chart->laid,
                                    _scene)) ||
             (d_chart_fault_memory(&_chart->fault)) );
}

/*
d_chart_picture
  Begun and ended, and drawn a little within the paper.
*/
bool
d_chart_picture(
    struct dj_chart*   _chart,
    struct dj_scene2d* _scene
)
{
    struct dj_chart_options*      options = &_chart->options;
    const struct dj_chart_options told    = *options;
    const double                  margin  =
        fmax(0.0,
             fmin(told.margin,
                  fmin(told.width,
                       told.height) / 12.0));

    d_scene2d_clear(_scene);
    d_look2d_open(&told.look,
                  _chart->title,
                  _scene);
    d_scene2d_set_view(_scene,
                       told.x,
                       told.y,
                       told.width,
                       told.height);
    options->x      += margin;
    options->y      += margin;
    options->width  -= margin * 2.0;
    options->height -= margin * 2.0;

    const bool drawn = d_chart_draw(_chart,
                                    _scene);

    *options = told;

    return ( (drawn) &&
             ( (d_scene2d_finish(_scene)) ||
               (d_chart_fault_memory(&_chart->fault)) ) );
}


//==============================================================================
// 3.  ASKING IT
//==============================================================================

/*
d_chart_pick
  They are called by numbers one after another, a layer after another.
*/
bool
d_chart_pick(
    const struct dj_chart* _chart,
    uint32_t               _ref,
    uint32_t*              _layer,
    uint32_t*              _row
)
{
    return ( (_chart->laid) &&
             (d_internal_chart_row_of(_chart->laid,
                                      _ref,
                                      _layer,
                                      _row)) );
}

/*
d_chart_rows
  What was found.
*/
const struct dj_chart_frame*
d_chart_rows(
    const struct dj_chart* _chart,
    uint32_t               _layer
)
{
    if ( (!_chart->laid) ||
         (_layer >= _chart->count) )
    {
        return NULL;
    }

    return d_internal_chart_rows_of(_chart->laid,
                                    _layer);
}

/*
d_chart_panel_count
  As it was drawn.
*/
uint32_t
d_chart_panel_count(
    const struct dj_chart* _chart
)
{
    return (_chart->laid) ? d_internal_chart_panels_of(_chart->laid) : 0u;
}

/*
d_chart_plot
  As it was drawn.
*/
struct dj_rect2d
d_chart_plot(
    const struct dj_chart* _chart,
    uint32_t               _panel
)
{
    if (_panel >= d_chart_panel_count(_chart))
    {
        return d_rect2d_none();
    }

    return d_internal_chart_plot_of(_chart->laid,
                                    _panel);
}

/*
d_chart_place
  By the scales of the panel.
*/
bool
d_chart_place(
    const struct dj_chart* _chart,
    struct dj_chart_at     _at,
    struct dj_point2d*     _out
)
{
    return ( (_at.panel < d_chart_panel_count(_chart)) &&
             (d_internal_chart_place_of(_chart->laid,
                                        _at,
                                        _out)) );
}

/*
d_chart_find
  d_chart_place the other way.
*/
bool
d_chart_find(
    const struct dj_chart* _chart,
    struct dj_point2d      _place,
    struct dj_chart_at*    _out
)
{
    return ( (_chart->laid) &&
             (d_internal_chart_at_of(_chart->laid,
                                     _place,
                                     _out)) );
}
