/*******************************************************************************
* djinterp [chart]                                                  chart_draw.c
*
*   Titles, keys, panels, axes and marks, in that order (chart_draw.h).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/chart/c/chart_draw.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.26
*******************************************************************************/
#include "./chart_draw.h"  // corresponding header
// std
#include <math.h>    // fabs, floor, fmax, fmin
#include <stddef.h>  // size_t, NULL
#include <stdio.h>   // snprintf
#include <stdlib.h>  // calloc, free, realloc
#include <string.h>  // strcmp, strlen
// djinterp
#include "../../../../../inc/djinterp/modules/render/c/captions2d.h"  // d_captions2d_keys
#include "../../../../../inc/djinterp/modules/render/c/labels2d.h"  // dj_labels2d
#include "../../../../../inc/djinterp/modules/render/c/text2d.h"  // d_text2d_width
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t


//==============================================================================
// 1.  KEYS
//==============================================================================

/**
 * @brief Whether the names of the colours are along an axis already, or are
 *        what the panels are by.
 *
 * @param[in] _chart  the chart.
 * @param[in] _laid   what is found.
 * @return true if every layer's are.
 */
static
bool
d_internal_chart_named_there(
    const struct dj_chart*      _chart,
    const struct dj_chart_laid* _laid
)
{
    bool there = false;

    for (uint32_t at = 0u; at < _laid->layer_count; ++at)
    {
        const struct dj_chart_bound*  bound  = _laid->layers[at].bound;
        const struct dj_chart_column* column = bound[D_CHART_COLOR].column;

        if (bound[D_CHART_COLOR].kind == D_CHART_BIND_TEXT)
        {
            return false;
        }

        if (!column)
        {
            continue;
        }

        const bool x      =
            ( (column == bound[D_CHART_X].column)                    &&
              (_laid->scales[D_CHART_SCALE_X].type == D_CHART_NAME)  &&
              (_laid->scales[D_CHART_SCALE_X].shown) );
        const bool y      =
            ( (column == bound[D_CHART_Y].column)                    &&
              (_laid->scales[D_CHART_SCALE_Y].type == D_CHART_NAME)  &&
              (_laid->scales[D_CHART_SCALE_Y].shown) );
        const bool panels = ( ( (_chart->columns) &&
                                (strcmp(_chart->columns,
                                        column->name) == 0) ) ||
                              ( (_chart->rows) &&
                                (strcmp(_chart->rows,
                                        column->name) == 0) ) );

        if ( (!x)  &&
             (!y)  &&
             (!panels) )
        {
            return false;
        }

        there = true;
    }

    return there;
}

/**
 * @brief Which symbol a name of the colours has.
 *
 * @param[in] _laid   what is found.
 * @param[in] _scale  the scale of colours.
 * @param[in] _name   the name.
 * @return it; the first where it has none.
 */
static
uint32_t
d_internal_chart_same(
    const struct dj_chart_laid*  _laid,
    const struct dj_chart_scale* _scale,
    uint32_t                     _name
)
{
    const struct dj_text_intern* shapes = _laid->names[D_CHART_SCALE_SHAPE];
    const uint32_t               found  = (shapes) ? d_text_intern_find(
                                                         shapes,
                                                         d_text_intern_text(
                                                             _scale->names,
                                                             _name),
                                                         d_text_intern_length(
                                                             _scale->names,
                                                             _name)) : 0u;

    return (found != D_TEXT_INTERN_NONE) ? found : 0u;
}

// WITH_SYMBOL
//   constant: what stands for a name that a layer draws as a symbol.
#define WITH_SYMBOL ((uint32_t)-1)

/**
 * @brief Sees that a layer draws a name: as a symbol, or as what stands for the
 *        layer's mark, the first of box, line and dot that any layer has.
 *
 * @param[in,out] _seen  what stands for each name so far.
 * @param[in]     _name  which name.
 * @param[in]     _as    WITH_SYMBOL, or a dj_key2d_mark and one.
 */
static
void
d_internal_chart_keys_see(
    uint32_t* _seen,
    uint32_t  _name,
    uint32_t  _as
)
{
    const uint32_t before = _seen[_name];

    if ( (before == 0u)        ||
         (_as == WITH_SYMBOL)  ||
         (_as < before) )
    {
        _seen[_name] = (before == WITH_SYMBOL) ? before : _as;
    }

    return;
}

/**
 * @brief Finds which names of a scale are in a layer, and what stands for each.
 *
 * @param[in]     _chart    the chart.
 * @param[in]     _laid     what is found.
 * @param[in]     _channel  D_CHART_COLOR or D_CHART_SHAPE.
 * @param[in,out] _seen     zeroed, one for each name of the scale; receives
 *                          what d_internal_chart_keys_see says, and 0 for a
 *                          name that is in no layer.
 */
static
void
d_internal_chart_keys_seen(
    const struct dj_chart*      _chart,
    const struct dj_chart_laid* _laid,
    enum dj_chart_channel       _channel,
    uint32_t*                   _seen
)
{
    for (uint32_t at = 0u; at < _laid->layer_count; ++at)
    {
        const struct dj_internal_chart_rows* layer   = &_laid->layers[at];
        const struct dj_chart_bound*         bound   = &layer->bound[_channel];
        const struct dj_chart_bound*         shape   =
            &layer->bound[D_CHART_SHAPE];
        const bool                           symbols =
            ( (shape->kind == D_CHART_BIND_COLUMN) &&
              (shape->column == bound->column) );
        const uint32_t                       as      =
            (symbols)
            ? WITH_SYMBOL
            : ((uint32_t)_chart->layers[at]->mark.key + 1u);

        if (bound->kind == D_CHART_BIND_TEXT)
        {
            d_internal_chart_keys_see(_seen,
                                      (uint32_t)bound->number,
                                      as);
        }

        for (uint32_t row = 0u; ( (bound->places) &&
                                  (row < layer->frame->rows) ); ++row)
        {
            if (bound->places[row] != D_CHART_NO_NAME)
            {
                d_internal_chart_keys_see(_seen,
                                          bound->places[row],
                                          as);
            }
        }
    }

    return;
}

// KEYS_MOST
//   constant: how many keys names have: one for each colour or symbol there is,
// and one for all the names that have none of their own.
#define KEYS_MOST (D_PALETTE2D_SERIES + 1u)

/**
 * @brief Finds the keys of the names of a scale: of those that are in a layer
 *        and have a colour or a symbol of their own, and one for the rest.
 *
 * @param[in]     _chart    the chart.
 * @param[in,out] _laid     what is found; keeps how many the rest are.
 * @param[in]     _channel  D_CHART_COLOR or D_CHART_SHAPE.
 * @param[in]     _seen     which names are in a layer, and what stands for
 *                          them.
 * @param[out]    _out      receives the keys.
 * @return how many.
 */
static
uint32_t
d_internal_chart_keys_find(
    const struct dj_chart* _chart,
    struct dj_chart_laid*  _laid,
    enum dj_chart_channel  _channel,
    const uint32_t*        _seen,
    struct dj_key2d        _out[KEYS_MOST]
)
{
    const struct dj_chart_options* options = &_chart->options;
    const struct dj_chart_scale*   scale   =
        &_laid->scales[d_chart_channel_scale(_channel)];
    const bool                     colors  = (_channel == D_CHART_COLOR);
    // where there are more names than symbols the last of these is for the rest
    const uint32_t own   =
        (colors)
        ? D_PALETTE2D_SERIES
        : (scale->count > D_PATH2D_SYMBOLS)
        ? (D_PATH2D_SYMBOLS - 1u)
        : D_PATH2D_SYMBOLS;
    uint32_t       count = 0u;
    uint32_t       rest  = 0u;

    for (uint32_t name = 0u; name < scale->count; ++name)
    {
        if (_seen[name] == 0u)
        {
            continue;
        }

        rest += (name >= own) ? 1u : 0u;

        if (rest > 1u)
        {
            continue;
        }

        const uint32_t   place  = (colors) ? d_internal_chart_same(_laid,
                                                                   scale,
                                                                   name) : name;
        const uint32_t   symbol =
            (uint32_t)D_KEY2D_SYMBOL + d_chart_symbol(place);
        struct dj_key2d* key    = &_out[count++];

        key->label = d_text_intern_text(scale->names,
                                        name);
        key->paint =
            (colors) ? d_chart_scale_paint(scale,
                                           &options->look,
                                           (double)name) : options->look.quiet;
        key->mark  =
            (enum dj_key2d_mark)((_seen[name] == WITH_SYMBOL)
                                 ? symbol
                                 : (_seen[name] - 1u));
    }

    // one of them is called by its name, and more by how many they are
    if (rest > 1u)
    {
        char words[96];

        (void)snprintf(words,
                       sizeof(words),
                       "%u %.72s",
                       (unsigned)rest,
                       (options->others) ? options->others : "others");
        _out[count - 1u].label = d_internal_chart_word(_laid,
                                                       words);
    }

    return count;
}

/**
 * @brief Draws the keys of names: of colours, or of symbols.
 *
 * @param[in]     _chart    the chart.
 * @param[in,out] _laid     what is found.
 * @param[in]     _channel  D_CHART_COLOR or D_CHART_SHAPE.
 * @param[in]     _y        where they begin, down.
 * @param[in,out] _scene    the scene; NULL to measure them alone.
 * @return how high they are.
 */
static
double
d_internal_chart_keys_names(
    const struct dj_chart* _chart,
    struct dj_chart_laid*  _laid,
    enum dj_chart_channel  _channel,
    double                 _y,
    struct dj_scene2d*     _scene
)
{
    const struct dj_chart_scale* scale =
        &_laid->scales[d_chart_channel_scale(_channel)];
    uint32_t*                    seen  = (uint32_t*)calloc(
        (size_t)scale->count + 1u,
        sizeof(uint32_t));
    struct dj_key2d              keys[KEYS_MOST];
    uint32_t                     count = 0u;
    double                       high  = 0.0;

    if (seen)
    {
        d_internal_chart_keys_seen(_chart,
                                   _laid,
                                   _channel,
                                   seen);
        count = d_internal_chart_keys_find(_chart,
                                           _laid,
                                           _channel,
                                           seen,
                                           keys);
    }

    _laid->lost = ( (_laid->lost) ||
                    (!seen) );

    // one alone says nothing that a title does not
    if (count > 1u)
    {
        high = d_captions2d_keys(_scene,
                                 &_chart->options.look,
                                 _chart->options.x,
                                 _y,
                                 _chart->options.width,
                                 keys,
                                 count);
    }

    free(seen);

    return high;
}

/**
 * @brief What a scale is called: what a program says, or what its column is.
 *
 * @param[in] _chart    the chart.
 * @param[in] _laid     what is found.
 * @param[in] _channel  one of its channels.
 * @return it; "" for nothing.
 */
static
const char*
d_internal_chart_called_as(
    const struct dj_chart*      _chart,
    const struct dj_chart_laid* _laid,
    enum dj_chart_channel       _channel
)
{
    const struct dj_chart_scale* scale =
        &_laid->scales[d_chart_channel_scale(_channel)];

    (void)_chart;

    if (scale->label)
    {
        return scale->label;
    }

    for (uint32_t at = 0u; at < _laid->layer_count; ++at)
    {
        if (_laid->layers[at].bound[_channel].column)
        {
            return _laid->layers[at].bound[_channel].column->label;
        }
    }

    return "";
}

/**
 * @brief Writes what a row of keys is of, before them.
 *
 * @param[in]     _chart  the chart.
 * @param[in]     _label  what; "" for nothing.
 * @param[in]     _y      where it is, down.
 * @param[in,out] _scene  the scene; NULL to measure them alone.
 * @return how wide it is, with the room after it.
 */
static
double
d_internal_chart_keys_head(
    const struct dj_chart* _chart,
    const char*            _label,
    double                 _y,
    struct dj_scene2d*     _scene
)
{
    const struct dj_look2d* look = &_chart->options.look;
    const double            wide = d_text2d_width(_label,
                                                  strlen(_label),
                                                  look->text,
                                                  400);

    if ( (_scene) &&
         (_label[0] != 0) )
    {
        struct dj_scene2d_item* word = d_scene2d_text(_scene,
                                                      _chart->options.x,
                                                      _y + look->text,
                                                      _label,
                                                      strlen(_label),
                                                      look->text,
                                                      400,
                                                      D_SCENE2D_ANCHOR_START);

        word->fill = look->quiet;
        word->role = look->roles.key;
    }

    return (_label[0] != 0) ? (wide + 12.0) : 0.0;
}

/**
 * @brief Draws the key of colours that go from little to much.
 *
 * @param[in]     _chart  the chart.
 * @param[in]     _laid   what is found.
 * @param[in]     _y      where they begin, down.
 * @param[in,out] _scene  the scene; NULL to measure them alone.
 * @return how high it is.
 */
static
double
d_internal_chart_keys_range(
    const struct dj_chart*      _chart,
    const struct dj_chart_laid* _laid,
    double                      _y,
    struct dj_scene2d*          _scene
)
{
    const struct dj_chart_scale* scale = &_laid->scales[D_CHART_SCALE_COLOR];
    struct dj_color_rgba_u8      colors[D_CAPTIONS2D_RANGE];
    char                         least[D_CHART_WORD];
    char                         most[D_CHART_WORD];
    const double                 aside = d_internal_chart_keys_head(
                                             _chart,
                                             d_internal_chart_called_as(
                                                 _chart,
                                                 _laid,
                                                 D_CHART_COLOR),
                                             _y,
                                             _scene);

    for (uint32_t at = 0u; at < D_CAPTIONS2D_RANGE; ++at)
    {
        const double share = (double)at / (double)(D_CAPTIONS2D_RANGE - 1u);

        colors[at] = d_chart_scale_paint(scale,
                                         &_chart->options.look,
                                         d_chart_scale_value(scale,
                                                             share)).color;
    }

    (void)d_chart_scale_write(scale,
                              d_chart_scale_value(scale,
                                                  0.0),
                              least);
    (void)d_chart_scale_write(scale,
                              d_chart_scale_value(scale,
                                                  1.0),
                              most);

    return d_captions2d_range(_scene,
                              &_chart->options.look,
                              _chart->options.x + aside,
                              _y,
                              colors,
                              least,
                              most);
}

/**
 * @brief Draws what stands before the words of one of them.
 *
 * @param[in,out] _scene    the scene.
 * @param[in]     _look     the look.
 * @param[in]     _channel  what they are of.
 * @param[in]     _x        where it is, across.
 * @param[in]     _middle   its middle, down.
 * @param[in]     _drawn    how large, wide or solid it is.
 */
static
void
d_internal_chart_key(
    struct dj_scene2d*      _scene,
    const struct dj_look2d* _look,
    enum dj_chart_channel   _channel,
    double                  _x,
    double                  _middle,
    double                  _drawn
)
{
    struct dj_scene2d_item* item;

    if (_channel == D_CHART_SIZE)
    {
        item       = d_scene2d_circle(_scene,
                                      _x + _drawn,
                                      _middle,
                                      _drawn);
        item->fill = _look->other;
    }
    else if (_channel == D_CHART_WIDTH)
    {
        item         = d_scene2d_line(_scene,
                                      _x,
                                      _middle,
                                      _x + 16.0,
                                      _middle);
        item->stroke = d_scene2d_stroke_of(_look->quiet,
                                           _drawn);
    }
    else
    {
        item          = d_scene2d_rect(_scene,
                                       _x,
                                       _middle - 5.0,
                                       16.0,
                                       10.0,
                                       2.0);
        item->fill    = _look->ink;
        item->opacity = _drawn;
    }

    item->role = _look->roles.key;

    return;
}

/**
 * @brief Draws the keys of sizes, of widths or of opacities: a few of the
 *        numbers there are, each as it is drawn.
 *
 * @param[in]     _chart    the chart.
 * @param[in]     _laid     what is found.
 * @param[in]     _channel  D_CHART_SIZE, D_CHART_WIDTH or D_CHART_OPACITY.
 * @param[in]     _y        where they begin, down.
 * @param[in,out] _scene    the scene; NULL to measure them alone.
 * @return how high they are.
 */
static
double
d_internal_chart_keys_much(
    const struct dj_chart*      _chart,
    const struct dj_chart_laid* _laid,
    enum dj_chart_channel       _channel,
    double                      _y,
    struct dj_scene2d*          _scene
)
{
    const enum dj_chart_scale_at of     = d_chart_channel_scale(_channel);
    const struct dj_chart_scale* scale  = &_laid->scales[of];
    const struct dj_look2d*      look   = &_chart->options.look;
    double                       ticks[16];
    const uint32_t               count  = d_chart_scale_ticks(scale,
                                                              ticks,
                                                              16u);
    const double                 most   = d_chart_scale_drawn(
                                              scale,
                                              of,
                                              d_chart_scale_value(scale,
                                                                  1.0));
    const double                 high   = (_channel == D_CHART_SIZE) ? fmax(
        look->text,
        most * 2.0) : look->text;
    const double                 middle = _y + (high / 2.0);
    double                       x      =
        _chart->options.x + d_internal_chart_keys_head(
                                _chart,
                                d_internal_chart_called_as(_chart,
                                                           _laid,
                                                           _channel),
                                middle - (look->text * 0.62),
                                _scene);

    for (uint32_t at = 0u; at < count; ++at)
    {
        const double drawn = d_chart_scale_drawn(scale,
                                                 of,
                                                 ticks[at]);
        const double wide  = (_channel == D_CHART_SIZE) ? (drawn * 2.0) : 16.0;
        char         text[D_CHART_WORD];
        const size_t size  = d_chart_scale_write(scale,
                                                 ticks[at],
                                                 text);

        // no more than four of them, and none that is too small to be seen
        if ( (!(drawn > 0.0)) ||
             ( (count > 5u) &&
               ((at % ((count + 3u) / 4u)) != 0u) ) )
        {
            continue;
        }

        if (_scene)
        {
            d_internal_chart_key(_scene,
                                 look,
                                 _channel,
                                 x,
                                 middle,
                                 drawn);

            struct dj_scene2d_item* word = d_scene2d_text(
                                               _scene,
                                               x + wide + 5.0,
                                               middle + (look->text * 0.35),
                                               text,
                                               size,
                                               look->text,
                                               400,
                                               D_SCENE2D_ANCHOR_START);

            word->fill = look->quiet;
            word->role = look->roles.key;
        }

        x += wide + 5.0 + d_text2d_width(text,
                                         size,
                                         look->text,
                                         400) + 14.0;
    }

    return high + 10.0;
}

/**
 * @brief Whether any layer has a channel by a column.
 *
 * @param[in] _laid     what is found.
 * @param[in] _channel  the channel.
 * @return true if so.
 */
static
bool
d_internal_chart_by(
    const struct dj_chart_laid* _laid,
    enum dj_chart_channel       _channel
)
{
    for (uint32_t at = 0u; at < _laid->layer_count; ++at)
    {
        const enum dj_chart_bind_kind kind =
            _laid->layers[at].bound[_channel].kind;

        if ( (kind == D_CHART_BIND_COLUMN) ||
             ( (kind == D_CHART_BIND_TEXT) &&
               (_channel == D_CHART_COLOR) ) )
        {
            return true;
        }
    }

    return false;
}

/**
 * @brief Whether what has a symbol has a colour by the same column, whose keys
 *        then say both.
 *
 * @param[in] _laid  what is found.
 * @return true if so.
 */
static
bool
d_internal_chart_shaped(
    const struct dj_chart_laid* _laid
)
{
    for (uint32_t at = 0u; at < _laid->layer_count; ++at)
    {
        const struct dj_chart_bound* bound = _laid->layers[at].bound;

        if ( (bound[D_CHART_SHAPE].column) &&
             (bound[D_CHART_SHAPE].column != bound[D_CHART_COLOR].column) )
        {
            return false;
        }
    }

    return true;
}

/**
 * @brief Draws all the keys of a chart, a kind of them under another.
 *
 * @param[in]     _chart  the chart.
 * @param[in,out] _laid   what is found.
 * @param[in]     _y      where they begin, down.
 * @param[in,out] _scene  the scene; NULL to measure them alone.
 * @return how high they are.
 */
static
double
d_internal_chart_keys(
    const struct dj_chart* _chart,
    struct dj_chart_laid*  _laid,
    double                 _y,
    struct dj_scene2d*     _scene
)
{
    static const enum dj_chart_channel MUCH[3] =
        { D_CHART_SIZE, D_CHART_WIDTH, D_CHART_OPACITY };
    const struct dj_chart_scale*       color   =
        &_laid->scales[D_CHART_SCALE_COLOR];
    double                             high    = 0.0;

    if (!_chart->options.keys)
    {
        return 0.0;
    }

    if ( (color->shown) &&
         (d_internal_chart_by(_laid,
                              D_CHART_COLOR)) )
    {
        if (color->type != D_CHART_NAME)
        {
            high += d_internal_chart_keys_range(_chart,
                                                _laid,
                                                _y,
                                                _scene);
        }
        else if (!d_internal_chart_named_there(_chart,
                                               _laid))
        {
            high += d_internal_chart_keys_names(_chart,
                                                _laid,
                                                D_CHART_COLOR,
                                                _y,
                                                _scene);
        }
    }

    if ( (_laid->scales[D_CHART_SCALE_SHAPE].shown)  &&
         (d_internal_chart_by(_laid,
                              D_CHART_SHAPE))        &&
         (!d_internal_chart_shaped(_laid)) )
    {
        high += d_internal_chart_keys_names(_chart,
                                            _laid,
                                            D_CHART_SHAPE,
                                            _y + high,
                                            _scene);
    }

    for (uint32_t at = 0u; at < 3u; ++at)
    {
        if ( (_laid->scales[d_chart_channel_scale(MUCH[at])].shown) &&
             (d_internal_chart_by(_laid,
                                  MUCH[at])) )
        {
            high += d_internal_chart_keys_much(_chart,
                                               _laid,
                                               MUCH[at],
                                               _y + high,
                                               _scene);
        }
    }

    return high;
}


//==============================================================================
// 2.  AXES
//==============================================================================

// TICKS_MOST
//   constant: how many ticks there are at the most, where they are of numbers.
#define TICKS_MOST 128u

/**
 * @brief Whether anything of a chart is on x, or on y.
 *
 * @param[in] _laid  what is found.
 * @param[in] _way   which.
 * @return true if so.
 */
static
bool
d_internal_chart_way_by(
    const struct dj_chart_laid* _laid,
    enum dj_chart_way           _way
)
{
    for (uint32_t at = 0u; at < _laid->layer_count; ++at)
    {
        if (_laid->layers[at].bound[(_way == D_CHART_WAY_X)
                                    ? D_CHART_X
                                    : D_CHART_Y].kind != D_CHART_BIND_NONE)
        {
            return true;
        }
    }

    return false;
}

/**
 * @brief Whether lines go across at the ticks of a way: at those things stand
 *        along, or that lines go up; and both ways, where there are only
 *        places.
 *
 * @param[in] _chart  the chart.
 * @param[in] _laid   what is found.
 * @param[in] _way    which.
 * @return true if so.
 */
static
bool
d_internal_chart_way_ruled(
    const struct dj_chart*      _chart,
    const struct dj_chart_laid* _laid,
    enum dj_chart_way           _way
)
{
    const struct dj_chart_scale* scale    =
        &_laid->scales[(_way == D_CHART_WAY_X)
                       ? D_CHART_SCALE_X
                       : D_CHART_SCALE_Y];
    const bool                   named    = (scale->type == D_CHART_NAME);
    bool                         some     = false;
    bool                         this_way = false;
    bool                         joined   = false;

    for (uint32_t at = 0u; at < _laid->layer_count; ++at)
    {
        const struct dj_chart_mark* mark = &_chart->layers[at]->mark;

        if ( ( (mark->stands) ||
               (mark->joins) ) &&
             (_laid->layers[at].amount >= 0) )
        {
            some     = true;
            joined   = ( (joined) ||
                         (mark->joins) );
            this_way = ( (this_way) ||
                         (_laid->layers[at].amount == (int)_way) );
        }
    }

    if (!scale->ruled)
    {
        return false;
    }

    if (named)
    {
        // spokes for a line that goes from name to name round a plot
        return ( (joined)              &&
                 (_laid->space.bends)  &&
                 (!this_way) );
    }

    return ( (!some) ||
             (this_way) );
}

/**
 * @brief Makes room for the ticks of a way.
 *
 * @param[in,out] _ticks  the ticks.
 * @param[in]     _room   how many.
 * @return false without memory.
 */
static
bool
d_internal_chart_ticks_room(
    struct dj_internal_chart_ticks* _ticks,
    uint32_t                        _room
)
{
    if (_room <= _ticks->room)
    {
        return true;
    }

    double* values = (double*)realloc(_ticks->values,
                                      (size_t)_room * sizeof(double));

    _ticks->values = (values) ? values : _ticks->values;

    double* parts = (double*)realloc(_ticks->parts,
                                     (size_t)_room * sizeof(double));

    _ticks->parts = (parts) ? parts : _ticks->parts;

    const char** words = (const char**)realloc(
                                           (void*)_ticks->words,
                                           (size_t)_room * sizeof(const char*));

    _ticks->words = (words) ? words : _ticks->words;

    if ( (!values)  ||
         (!parts)   ||
         (!words) )
    {
        return false;
    }

    _ticks->room = _room;

    return true;
}

/**
 * @brief Settles a scale of a panel for about so many ticks, and finds them.
 *
 * @param[in,out] _laid    what is found.
 * @param[in,out] _panel   the panel.
 * @param[in]     _way     which way.
 * @param[in]     _wanted  about how many.
 * @return false without memory.
 */
static
bool
d_internal_chart_ticks_make(
    struct dj_chart_laid*           _laid,
    struct dj_internal_chart_panel* _panel,
    enum dj_chart_way               _way,
    double                          _wanted
)
{
    struct dj_chart_scale*          scale = &_panel->scales[_way];
    struct dj_internal_chart_ticks* ticks = &_panel->ticks[_way];
    const bool                      named = (scale->type == D_CHART_NAME);
    uint32_t                        count;

    d_chart_scale_settle(scale,
                         _wanted);

    if (!d_internal_chart_ticks_room(ticks,
                                     (named)
                                     ? (scale->count + 1u)
                                     : TICKS_MOST))
    {
        return false;
    }

    count        = d_chart_scale_ticks(scale,
                                       ticks->values,
                                       ticks->room);
    ticks->count = 0u;

    for (uint32_t at = 0u; at < count; ++at)
    {
        const double part = d_chart_scale_share(scale,
                                                ticks->values[at]);
        char         word[D_CHART_WORD];

        if (!((part >= -1e-6) && (part <= (1.0 + 1e-6))))
        {
            continue;
        }

        (void)d_chart_scale_write(scale,
                                  ticks->values[at],
                                  word);
        ticks->values[ticks->count]  = ticks->values[at];
        ticks->parts[ticks->count]   = part;
        ticks->words[ticks->count++] = d_internal_chart_word(_laid,
                                                             word);
    }

    return true;
}

/**
 * @brief Finds the ticks of a way for a plot so large: as many as leave room
 *        for what is written at them.
 *
 * @param[in]     _chart  the chart.
 * @param[in,out] _laid   what is found.
 * @param[in,out] _panel  the panel.
 * @param[in]     _way    which way.
 * @param[in]     _plot   where its plot is.
 * @return false without memory.
 */
static
bool
d_internal_chart_ticks_fit(
    const struct dj_chart*          _chart,
    struct dj_chart_laid*           _laid,
    struct dj_internal_chart_panel* _panel,
    enum dj_chart_way               _way,
    struct dj_rect2d                _plot
)
{
    const struct dj_chart_space*          space  = &_laid->space;
    const struct dj_internal_chart_ticks* ticks  = &_panel->ticks[_way];
    const double                          along  = d_chart_space_along(space,
                                                                       _plot,
                                                                       _way);
    const bool                            wide   = (_way == space->wide);
    const double                          text   = _chart->options.look.text;
    const uint32_t                        said   = _panel->scales[_way].ticks;
    double                                wanted =
        (said > 0u) ? (double)said : fmax(2.0,
                                          fmin((wide) ? 12.0 : 10.0,
                                               along / ((wide) ? 72.0 : 40.0)));

    for (uint32_t each = 0u; each < 6u; ++each)
    {
        double needed = 0.0;

        if (!d_internal_chart_ticks_make(_laid,
                                         _panel,
                                         _way,
                                         wanted))
        {
            return false;
        }

        for (uint32_t at = 0u; at < ticks->count; ++at)
        {
            needed += (wide) ? (d_text2d_width(ticks->words[at],
                                               strlen(ticks->words[at]),
                                               text,
                                               400) + 14.0) : (text * 1.5);
        }

        // names have as many as there are, whatever is wanted
        if ( (said > 0u)                                  ||
             (_panel->scales[_way].type == D_CHART_NAME)  ||
             (needed <= (along + 14.0))                   ||
             (wanted <= 1.0) )
        {
            break;
        }

        wanted = fmax(1.0,
                      floor(wanted * 0.75));
    }

    return true;
}

/**
 * @brief Where along a way there is a line for things to stand on: at 0, for
 *        what goes out from it; at the edge, for what is only at places; and
 *        nowhere, for cells.
 *
 * @param[in] _chart  the chart.
 * @param[in] _laid   what is found.
 * @param[in] _way    which.
 * @param[in] _scale  its scale, settled.
 * @return which part of the way that is; not a number for nowhere.
 */
static
double
d_internal_chart_ground(
    const struct dj_chart*       _chart,
    const struct dj_chart_laid*  _laid,
    enum dj_chart_way            _way,
    const struct dj_chart_scale* _scale
)
{
    bool places = false;

    for (uint32_t at = 0u; at < _laid->layer_count; ++at)
    {
        const struct dj_chart_mark* mark = &_chart->layers[at]->mark;
        const struct dj_chart_pen   pen  = d_internal_chart_pen(_chart,
                                                                _laid,
                                                                at);

        if ( (d_chart_pen_stands(mark,
                                 &pen,
                                 _way)) ||
             ( (mark->joins) &&
               (_laid->layers[at].amount == (int)_way) ) )
        {
            return d_chart_scale_ground(_scale);
        }

        places = ( (places)        ||
                   (!mark->fills)  ||
                   (mark->stands) );
    }

    return (places) ? 0.0 : d_chart_missing();
}

/**
 * @brief Says what is along each way of a panel, for its space to draw.
 *
 * @param[in]     _chart  the chart.
 * @param[in]     _laid   what is found.
 * @param[in,out] _panel  the panel.
 */
static
void
d_internal_chart_axes_of(
    const struct dj_chart*          _chart,
    const struct dj_chart_laid*     _laid,
    struct dj_internal_chart_panel* _panel
)
{
    const struct dj_chart_options* options  = &_chart->options;
    const uint32_t                 at       =
        (_panel->at[1] * _laid->grid[0]) + _panel->at[0];
    const bool                     shown[2] =
        { ( (options->own_x) || ((at + _laid->grid[0]) >= _laid->panel_count) ),
          ( (options->own_y) || (_panel->at[0] == 0u) ||
            (_laid->space.closes) ) };

    for (uint32_t way = 0u; way < 2u; ++way)
    {
        const struct dj_chart_scale* scale   = &_panel->scales[way];
        struct dj_chart_axis*        axis    = &_panel->axes[way];
        const enum dj_chart_channel  channel =
            (way == 0u) ? D_CHART_X : D_CHART_Y;
        const bool                   named   = (scale->type == D_CHART_NAME);
        const bool                   by      = d_internal_chart_way_by(
                                                   _laid,
                                                   (enum dj_chart_way)way);

        axis->parts  = _panel->ticks[way].parts;
        axis->words  = _panel->ticks[way].words;
        axis->count  = (by) ? _panel->ticks[way].count : 0u;
        axis->ground = ( (scale->shown) ||
                         (scale->ruled) ) ? d_internal_chart_ground(
                                                _chart,
                                                _laid,
                                                (enum dj_chart_way)way,
                                                scale) : d_chart_missing();
        axis->banded = ( (named) &&
                         (by) );
        axis->turned = scale->turned;
        axis->ruled  = ( (by) &&
                         (d_internal_chart_way_ruled(_chart,
                                                     _laid,
                                                     (enum dj_chart_way)way)) );
        axis->shown  = ( (by)            &&
                         (scale->shown)  &&
                         ( (shown[way]) ||
                           ( (way == 0u) &&
                             (_laid->space.closes) ) ) );
        axis->across = _laid->turned;
        axis->ref    = 0u;

        // names and dates say what they are, and the panels share what is said
        axis->label = ( (_laid->panel_count > 1u)  ||
                        (!axis->shown)             ||
                        ( (scale->type != D_CHART_NUMBER) &&
                          (!scale->label) ) ) ? "" : d_internal_chart_called_as(
                                                         _chart,
                                                         _laid,
                                                         channel);
    }

    return;
}


//==============================================================================
// 3.  PANELS
//==============================================================================

// SPILL_MOST
//   constant: how far past a plot there is room made for words.
#define SPILL_MOST 80.0

/**
 * @brief Draws the rows of a layer that are in a panel.
 *
 * @param[in]     _chart   the chart.
 * @param[in]     _laid    what is found.
 * @param[in]     _layer   which layer.
 * @param[in]     _panel   the panel.
 * @param[in]     _plot    where its plot is, in the group that is open.
 * @param[in,out] _labels  where there are words in it.
 * @param[in,out] _scene   the scene.
 */
static
void
d_internal_chart_layer(
    const struct dj_chart*                _chart,
    const struct dj_chart_laid*           _laid,
    uint32_t                              _layer,
    const struct dj_internal_chart_panel* _panel,
    struct dj_rect2d                      _plot,
    struct dj_labels2d*                   _labels,
    struct dj_scene2d*                    _scene
)
{
    const struct dj_internal_chart_rows* layer = &_laid->layers[_layer];
    const struct dj_chart_mark*          mark  = &_chart->layers[_layer]->mark;
    struct dj_chart_pen                  pen   = d_internal_chart_pen(_chart,
                                                                      _laid,
                                                                      _layer);

    pen.scene                   = _scene;
    pen.plot                    = _plot;
    pen.labels                  = _labels;
    pen.scales[D_CHART_SCALE_X] = &_panel->scales[0];
    pen.scales[D_CHART_SCALE_Y] = &_panel->scales[1];

    for (uint32_t way = 0u; way < 2u; ++way)
    {
        const struct dj_chart_scale* scale = &_panel->scales[way];
        const double                 from  = d_chart_scale_share(
                                                 scale,
                                                 d_chart_scale_unbend(
                                                     scale,
                                                     layer->nearest[way][0]));
        const double                 to    = d_chart_scale_share(
                                                 scale,
                                                 d_chart_scale_unbend(
                                                     scale,
                                                     layer->nearest[way][1]));
        const double                 gap   = fabs(to - from);

        // one place alone has a tenth of the way
        pen.gap[way] =
            (!d_chart_is_number(gap)) ? 0.0 : (gap > 0.0) ? gap : 0.1;
    }

    d_scene2d_begin(_scene,
                    0u,
                    0.0,
                    0.0)->role = _chart->options.look.roles.series;

    for (uint32_t run = 0u; run < layer->runs.count; ++run)
    {
        const uint32_t* rows = d_chart_groups_rows(&layer->runs,
                                                   run);

        if (d_internal_chart_in(layer,
                                rows[0],
                                _panel))
        {
            mark->draw(mark,
                       &pen,
                       rows,
                       d_chart_groups_size(&layer->runs,
                                           run));
        }
    }

    d_scene2d_end(_scene);

    return;
}

/**
 * @brief Finds how far words that are said of rows go past the plot of a panel.
 *
 * @param[in]     _chart  the chart.
 * @param[in,out] _laid   what is found.
 * @param[in]     _panel  the panel, its plot where it would be.
 * @return how far to each side.
 */
static
struct dj_rect2d
d_internal_chart_spill(
    const struct dj_chart*                _chart,
    struct dj_chart_laid*                 _laid,
    const struct dj_internal_chart_panel* _panel
)
{
    const struct dj_rect2d plot = _panel->plot;
    struct dj_rect2d       past = d_rect2d_make(0.0,
                                                0.0,
                                                0.0,
                                                0.0);
    struct dj_labels2d     labels;
    struct dj_scene2d      scene;
    bool                   any  = false;

    d_scene2d_init(&scene);
    d_labels2d_init(&labels,
                    d_rect2d_grow(plot,
                                  SPILL_MOST));

    for (uint32_t at = 0u; at < _laid->layer_count; ++at)
    {
        if (_chart->layers[at]->mark.spills)
        {
            d_internal_chart_layer(_chart,
                                   _laid,
                                   at,
                                   _panel,
                                   plot,
                                   &labels,
                                   &scene);
            any = true;
        }
    }

    if (any)
    {
        _laid->lost = ( (!d_scene2d_finish(&scene))  ||
                        (labels.lost)                ||
                        (_laid->lost) );

        const struct dj_rect2d all = d_scene2d_bounds(&scene);

        if (!d_rect2d_is_none(all))
        {
            past.x0 = fmax(0.0,
                           fmin(SPILL_MOST,
                                plot.x0 - all.x0));
            past.x1 = fmax(0.0,
                           fmin(SPILL_MOST,
                                all.x1 - plot.x1));
            past.y0 = fmax(0.0,
                           fmin(SPILL_MOST,
                                plot.y0 - all.y0));
            past.y1 = fmax(0.0,
                           fmin(SPILL_MOST,
                                all.y1 - plot.y1));
        }
    }

    d_labels2d_release(&labels);
    d_scene2d_release(&scene);

    return past;
}

/**
 * @brief Finds how much room the words about the panels need, in each column
 *        and each row of them.
 *
 * @param[in]     _chart   the chart.
 * @param[in,out] _laid    what is found.
 * @param[out]    _across  left and right of the plots of each column.
 * @param[out]    _down    over and under those of each row.
 */
static
void
d_internal_chart_margins(
    const struct dj_chart* _chart,
    struct dj_chart_laid*  _laid,
    double*                _across,
    double*                _down
)
{
    for (uint32_t at = 0u; at < (_laid->grid[0] * 2u); ++at)
    {
        _across[at] = 0.0;
    }

    for (uint32_t at = 0u; at < (_laid->grid[1] * 2u); ++at)
    {
        _down[at] = 0.0;
    }

    for (uint32_t at = 0u; at < _laid->panel_count; ++at)
    {
        const struct dj_internal_chart_panel* panel = &_laid->panels[at];
        const double                          wide  =
            panel->whole.x1 - panel->whole.x0;
        // one that is too low says nothing of how high its words are
        const double           high   = fmax(240.0,
                                             panel->whole.y1 - panel->whole.y0);
        const struct dj_rect2d plot   = d_chart_space_lay(&_laid->space,
                                                          panel->axes,
                                                          &_chart->options.look,
                                                          d_rect2d_make(0.0,
                                                                        0.0,
                                                                        wide,
                                                                        high));
        const struct dj_rect2d past   = d_internal_chart_spill(_chart,
                                                               _laid,
                                                               panel);
        double*                across = &_across[panel->at[0] * 2u];
        double*                down   = &_down[panel->at[1] * 2u];

        across[0] = fmax(across[0],
                         fmax(plot.x0,
                              past.x0));
        across[1] = fmax(across[1],
                         fmax(wide - plot.x1,
                              past.x1));
        down[0]   = fmax(down[0],
                         fmax(plot.y0,
                              past.y0));
        down[1]   = fmax(down[1],
                         fmax(high - plot.y1,
                              past.y1));
    }

    return;
}

/**
 * @brief Puts the panels in the room there is for them, their plots all of a
 *        size.
 *
 * @param[in]     _chart   the chart.
 * @param[in,out] _laid    what is found.
 * @param[in]     _room    the room.
 * @param[in]     _across  left and right of the plots of each column.
 * @param[in]     _down    over and under those of each row.
 */
static
void
d_internal_chart_grid(
    const struct dj_chart* _chart,
    struct dj_chart_laid*  _laid,
    struct dj_rect2d       _room,
    const double*          _across,
    const double*          _down
)
{
    const double apart = (_laid->panel_count > 1u) ? 14.0 : 0.0;
    const double head  =
        (_laid->panel_count > 1u) ? (_chart->options.look.text + 8.0) : 0.0;
    double       wide  =
        _room.x1 - _room.x0 - (apart * (double)(_laid->grid[0] - 1u));
    double       high  =
        _room.y1 - _room.y0 - (apart * (double)(_laid->grid[1] - 1u)) -
        (head * (double)_laid->grid[1]);

    for (uint32_t at = 0u; at < (_laid->grid[0] * 2u); ++at)
    {
        wide -= _across[at];
    }

    for (uint32_t at = 0u; at < (_laid->grid[1] * 2u); ++at)
    {
        high -= _down[at];
    }

    wide = fmax(8.0,
                wide / (double)_laid->grid[0]);
    high = fmax(8.0,
                high / (double)_laid->grid[1]);

    for (uint32_t at = 0u; at < _laid->panel_count; ++at)
    {
        struct dj_internal_chart_panel* panel  = &_laid->panels[at];
        const double*                   across = &_across[panel->at[0] * 2u];
        const double*                   down   = &_down[panel->at[1] * 2u];
        double                          x      =
            _room.x0 + across[0] + ((double)panel->at[0] * (wide + apart));
        double                          y      =
            _room.y0 + head + down[0] +
            ((double)panel->at[1] * (high + apart + head));

        for (uint32_t before = 0u; before < (panel->at[0] * 2u); ++before)
        {
            x += _across[before];
        }

        for (uint32_t before = 0u; before < (panel->at[1] * 2u); ++before)
        {
            y += _down[before];
        }

        panel->plot     = d_rect2d_make(x,
                                        y,
                                        wide,
                                        high);
        panel->whole.x0 = x - across[0];
        panel->whole.x1 = x + wide + across[1];
        panel->whole.y0 = y - down[0];
        panel->whole.y1 = y + high + down[1];
    }

    return;
}

/**
 * @brief Finds where every panel is, and what is along it: the one goes by the
 *        other.
 *
 * @param[in]     _chart  the chart.
 * @param[in,out] _laid   what is found.
 * @param[in]     _room   the room there is for them.
 * @return false without memory.
 */
static
bool
d_internal_chart_place_all(
    const struct dj_chart* _chart,
    struct dj_chart_laid*  _laid,
    struct dj_rect2d       _room
)
{
    double* across = (double*)calloc(((size_t)_laid->grid[0] * 2u) + 1u,
                                     sizeof(double));
    double* down   = (double*)calloc(((size_t)_laid->grid[1] * 2u) + 1u,
                                     sizeof(double));
    bool    made   = ( (across) &&
                       (down) );

    if (made)
    {
        d_internal_chart_grid(_chart,
                              _laid,
                              _room,
                              across,
                              down);
    }

    for (uint32_t each = 0u; ( (made) &&
                               (each < 3u) ); ++each)
    {
        for (uint32_t at = 0u; ( (made) &&
                                 (at < _laid->panel_count) ); ++at)
        {
            struct dj_internal_chart_panel* panel = &_laid->panels[at];

            made = ( (d_internal_chart_ticks_fit(_chart,
                                                 _laid,
                                                 panel,
                                                 D_CHART_WAY_X,
                                                 panel->plot)) &&
                     (d_internal_chart_ticks_fit(_chart,
                                                 _laid,
                                                 panel,
                                                 D_CHART_WAY_Y,
                                                 panel->plot)) );
            d_internal_chart_axes_of(_chart,
                                     _laid,
                                     panel);
        }

        if (made)
        {
            d_internal_chart_margins(_chart,
                                     _laid,
                                     across,
                                     down);
            d_internal_chart_grid(_chart,
                                  _laid,
                                  _room,
                                  across,
                                  down);
        }
    }

    free(across);
    free(down);

    return made;
}

/**
 * @brief Whether some of what is in a panel is past the end of a scale, which
 *        was said.
 *
 * @param[in] _panel  the panel.
 * @return true if so, for it to be cut off there.
 */
static
bool
d_internal_chart_past(
    const struct dj_internal_chart_panel* _panel
)
{
    for (uint32_t way = 0u; way < 2u; ++way)
    {
        const struct dj_chart_scale* scale = &_panel->scales[way];

        if ( (scale->type != D_CHART_NAME)  &&
             (scale->least <= scale->most)  &&
             ( (scale->least < fmin(scale->begin,
                                    scale->end)) ||
               (scale->most > fmax(scale->begin,
                                   scale->end)) ) )
        {
            return true;
        }
    }

    return false;
}

/**
 * @brief Draws a panel: what is behind the marks, the marks, and what is before
 *        them.
 *
 * @param[in]     _chart  the chart.
 * @param[in]     _laid   what is found.
 * @param[in]     _panel  the panel.
 * @param[in,out] _scene  the scene.
 */
static
void
d_internal_chart_panel(
    const struct dj_chart*                _chart,
    const struct dj_chart_laid*           _laid,
    const struct dj_internal_chart_panel* _panel,
    struct dj_scene2d*                    _scene
)
{
    const struct dj_look2d*      look  = &_chart->options.look;
    const struct dj_chart_space* space = &_laid->space;
    const bool                   cut   = ( (!space->bends) &&
                                           (d_internal_chart_past(_panel)) );
    struct dj_rect2d             plot  = _panel->plot;
    struct dj_labels2d           labels;

    if (_panel->title[0] != 0)
    {
        struct dj_scene2d_item* title = d_scene2d_text_within(
                                            _scene,
                                            plot.x0,
                                            _panel->whole.y0 - 5.0,
                                            _panel->title,
                                            strlen(_panel->title),
                                            look->text,
                                            600,
                                            D_SCENE2D_ANCHOR_START,
                                            _panel->whole.x1 - plot.x0);

        title->fill = look->ink;
        title->role = look->roles.label;
    }

    d_chart_space_behind(space,
                         _panel->axes,
                         look,
                         _panel->whole,
                         plot,
                         _scene);

    if (cut)
    {
        d_scene2d_clip(d_scene2d_begin(_scene,
                                       0u,
                                       plot.x0,
                                       plot.y0),
                       plot.x1 - plot.x0,
                       plot.y1 - plot.y0,
                       0.0);
        plot = d_rect2d_make(0.0,
                             0.0,
                             plot.x1 - plot.x0,
                             plot.y1 - plot.y0);
    }

    d_labels2d_init(&labels,
                    d_rect2d_grow(plot,
                                  24.0));

    for (uint32_t at = 0u; at < _laid->layer_count; ++at)
    {
        d_internal_chart_layer(_chart,
                               _laid,
                               at,
                               _panel,
                               plot,
                               &labels,
                               _scene);
    }

    // a word whose box there was no memory for is one that is not there
    _scene->lost = ( (_scene->lost) ||
                     (labels.lost) );
    d_labels2d_release(&labels);

    if (cut)
    {
        d_scene2d_end(_scene);
    }

    d_chart_space_before(space,
                         _panel->axes,
                         look,
                         _panel->whole,
                         _panel->plot,
                         _scene);

    return;
}


//==============================================================================
// 4.  THE CHART
//==============================================================================

/**
 * @brief Writes what the axes of many panels are called, once for all of them.
 *
 * @param[in]     _chart  the chart.
 * @param[in]     _laid   what is found.
 * @param[in]     _room   the room there is.
 * @param[in,out] _scene  the scene; NULL to measure them alone.
 * @return the room that is left between them.
 */
static
struct dj_rect2d
d_internal_chart_labels(
    const struct dj_chart*      _chart,
    const struct dj_chart_laid* _laid,
    struct dj_rect2d            _room,
    struct dj_scene2d*          _scene
)
{
    const struct dj_look2d* look = &_chart->options.look;

    for (uint32_t way = 0u; ( (_laid->panel_count > 1u) &&
                              (way < 2u) ); ++way)
    {
        const struct dj_chart_scale* scale = &_laid->scales[way];
        const char*                  label =
            ( (!d_internal_chart_way_by(_laid,
                                        (enum dj_chart_way)way))  ||
              (!scale->shown)                                     ||
              ( (scale->type != D_CHART_NUMBER) &&
                (!scale->label) ) ) ? "" : d_internal_chart_called_as(
                _chart,
                _laid,
                (way == 0u) ? D_CHART_X : D_CHART_Y);
        struct dj_scene2d_item*      word;

        if (label[0] == 0)
        {
            continue;
        }

        if (_scene)
        {
            word       = d_scene2d_text_within(
                _scene,
                (way == 0u) ? _room.x1 : _room.x0,
                (way == 0u) ? (_room.y1 - 3.0) : (_room.y0 + look->text),
                label,
                strlen(label),
                look->text,
                400,
                (way == 0u) ? D_SCENE2D_ANCHOR_END : D_SCENE2D_ANCHOR_START,
                _room.x1 - _room.x0);
            word->fill = look->quiet;
            word->role = look->roles.tick;
        }

        _room.y1 -= (way == 0u) ? (look->text + 6.0) : 0.0;
        _room.y0 += (way == 0u) ? 0.0 : (look->text + 6.0);
    }

    return _room;
}

/*
d_internal_chart_draw
  Measured first, and then from the top down.
*/
bool
d_internal_chart_draw(
    const struct dj_chart* _chart,
    struct dj_chart_laid*  _laid,
    struct dj_scene2d*     _scene
)
{
    const struct dj_chart_options* options = &_chart->options;
    double                         top     = options->y + d_captions2d_title(
                                                              NULL,
                                                              &options->look,
                                                              options->x,
                                                              options->y,
                                                              options->width,
                                                              _chart->title,
                                                              _chart->about);
    struct dj_rect2d               room;

    room.x0 = options->x;
    room.x1 = options->x + options->width;
    room.y1 = options->y + options->height;

    // a chart whose keys leave it no room says less than one without
    const double high = d_internal_chart_keys(_chart,
                                              _laid,
                                              top,
                                              NULL);
    const bool   keys = (high <= ((room.y1 - top) / 2.0));

    room.y0 = top + ((keys) ? high : 0.0);

    const struct dj_rect2d inner = d_internal_chart_labels(_chart,
                                                           _laid,
                                                           room,
                                                           NULL);

    // where everything is comes first, for the scene to be as it was if it
    // fails
    if ( (!d_internal_chart_place_all(_chart,
                                      _laid,
                                      inner)) ||
         (_laid->lost) )
    {
        return false;
    }

    (void)d_captions2d_title(_scene,
                             &options->look,
                             options->x,
                             options->y,
                             options->width,
                             _chart->title,
                             _chart->about);

    if (keys)
    {
        (void)d_internal_chart_keys(_chart,
                                    _laid,
                                    top,
                                    _scene);
    }

    (void)d_internal_chart_labels(_chart,
                                  _laid,
                                  room,
                                  _scene);

    for (uint32_t at = 0u; at < _laid->panel_count; ++at)
    {
        d_internal_chart_panel(_chart,
                               _laid,
                               &_laid->panels[at],
                               _scene);
    }

    // what is lost from here on is the scene's to say
    _scene->lost = ( (_scene->lost) ||
                     (_laid->lost) );

    return true;
}
