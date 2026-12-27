/*******************************************************************************
* djinterp [render]                                                    chart2d.c
*
*   What charts have in common (chart2d.h).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/render/c/chart2d.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/render/c/chart2d.h"  // its header
// std
#include <math.h>    // HUGE_VAL, NAN, fabs, fmax, fmin, isnan, log
#include <stdlib.h>  // calloc, free, malloc, qsort
#include <string.h>  // memcpy, strcmp, strlen


//==============================================================================
// 1.  A CHART
//==============================================================================

/*
d_chart2d_init
  Its rows and its words are set after.
*/
void
d_chart2d_init(
    struct dj_chart2d*               _out,
    const struct dj_look2d*          _look,
    struct dj_rect2d                 _whole,
    const struct dj_chart2d_options* _options
)
{
    if (_options)
    {
        _out->how = *_options;
    }
    else
    {
        d_chart2d_options_init(&_out->how);
    }

    d_axes2d_init(&_out->axes,
                  _look,
                  _whole);
    _out->title             = "";
    _out->about             = "";
    _out->runs              = NULL;
    _out->run_count         = 0u;
    _out->names             = NULL;
    _out->places            = NULL;
    _out->place_count       = 0u;
    _out->along.label       = "";
    _out->along.format      = d_number_text_plain();
    _out->along.format.trim = true;
    _out->along.whole       = false;
    _out->out               = _out->along;
    _out->rules             = NULL;
    _out->rule_count        = 0u;
    _out->share             = false;
    _out->room              = NULL;

    return;
}

/*
d_chart2d_release
  The room of its runs' ends.
*/
void
d_chart2d_release(
    struct dj_chart2d* _chart
)
{
    free(_chart->room);
    _chart->room = NULL;

    return;
}


//==============================================================================
// 2.  ITS NUMBERS
//==============================================================================

/**
 * @brief Stands the runs of a place one on another.
 *
 * @param[in,out] _chart  the chart.
 * @param[in]     _place  the place.
 */
static
void
d_internal_chart2d_stack(
    struct dj_chart2d* _chart,
    uint32_t           _place
)
{
    double all  = 0.0;
    double up   = 0.0;
    double down = 0.0;

    for (uint32_t at = 0u; at < _chart->run_count; ++at)
    {
        const double value = _chart->runs[at].values[_place];

        all += (isnan(value)) ? 0.0 : fabs(value);
    }

    const double by = ( (_chart->share) &&
                        (all > 0.0) ) ? all : 1.0;

    for (uint32_t at = 0u; at < _chart->run_count; ++at)
    {
        struct dj_chart2d_run* run   = &_chart->runs[at];
        const double           value =
            (isnan(run->values[_place])) ? 0.0 : (run->values[_place] / by);

        // what is below nothing goes the other way
        run->bases[_place] = (value < 0.0) ? down : up;
        run->tops[_place]  = run->bases[_place] + value;
        up                += (value < 0.0) ? 0.0 : value;
        down              += (value < 0.0) ? value : 0.0;
    }

    return;
}

/*
d_chart2d_stand
  Place by place.
*/
bool
d_chart2d_stand(
    struct dj_chart2d*    _chart,
    enum dj_chart2d_stack _stack
)
{
    const size_t places = _chart->place_count;
    double*      room   = (double*)calloc(
                                       (places * _chart->run_count * 2u) + 1u,
                                       sizeof(double));

    if (!room)
    {
        return false;
    }

    free(_chart->room);
    _chart->room  = room;
    _chart->share = (_stack == D_CHART2D_STACK_SHARE);

    for (uint32_t at = 0u; at < _chart->run_count; ++at)
    {
        struct dj_chart2d_run* run = &_chart->runs[at];

        run->bases = room + (places * at * 2u);
        run->tops  = run->bases + places;

        for (size_t place = 0u; place < places; ++place)
        {
            run->tops[place] = run->values[place];
        }
    }

    for (uint32_t place = 0u; ( (_stack != D_CHART2D_STACK_NONE) &&
                                (place < _chart->place_count) ); ++place)
    {
        d_internal_chart2d_stack(_chart,
                                 place);
    }

    return true;
}

/*
d_chart2d_reach
  Their ends, over all of them; what is missing is neither less nor more.
*/
void
d_chart2d_reach(
    const struct dj_chart2d* _chart,
    double*                  _least,
    double*                  _most
)
{
    *_least = HUGE_VAL;
    *_most  = -HUGE_VAL;

    for (uint32_t at = 0u; at < _chart->run_count; ++at)
    {
        for (uint32_t place = 0u; place < _chart->place_count; ++place)
        {
            const double top = _chart->runs[at].tops[place];

            *_least = (top < *_least) ? top : *_least;
            *_most  = (top > *_most) ? top : *_most;
        }
    }

    return;
}

/*
d_chart2d_reach_rules
  Every one of them.
*/
void
d_chart2d_reach_rules(
    const struct dj_chart2d* _chart,
    double*                  _least,
    double*                  _most
)
{
    for (uint32_t at = 0u; at < _chart->rule_count; ++at)
    {
        const double value = _chart->rules[at].value;

        *_least = (value < *_least) ? value : *_least;
        *_most  = (value > *_most) ? value : *_most;
    }

    return;
}

// dj_internal_chart2d_ranked
//   struct: a place as it is put in an order: by its number, and then its name.
struct dj_internal_chart2d_ranked
{
    double      number;
    const char* name;
    uint32_t    place;
};

/**
 * @brief Which of two places stands first.
 *
 * @param[in] _a  one.
 * @param[in] _b  the other.
 * @return less than 0, or more.
 */
static
int
d_internal_chart2d_ranked_compare(
    const void* _a,
    const void* _b
)
{
    const struct dj_internal_chart2d_ranked* a       =
        (const struct dj_internal_chart2d_ranked*)_a;
    const struct dj_internal_chart2d_ranked* b       =
        (const struct dj_internal_chart2d_ranked*)_b;
    const int                                by_name = strcmp(a->name,
                                                              b->name);

    if (a->number != b->number)
    {
        return (a->number < b->number) ? -1 : 1;
    }

    return (by_name != 0) ? by_name : (a->place < b->place) ? -1 : 1;
}

/*
d_chart2d_rank
  What is alike stays as it was.
*/
bool
d_chart2d_rank(
    const struct dj_chart2d* _chart,
    bool                     _by_name,
    uint32_t*                _out
)
{
    const uint32_t                     count = _chart->place_count;
    struct dj_internal_chart2d_ranked* rows  =
        (struct dj_internal_chart2d_ranked*)calloc(
            (size_t)count + 1u,
            sizeof(struct dj_internal_chart2d_ranked));

    if (!rows)
    {
        return false;
    }

    for (uint32_t place = 0u; place < count; ++place)
    {
        rows[place].name  = ( (_by_name) &&
                              (_chart->names) ) ? _chart->names[place] : "";
        rows[place].place = place;

        for (uint32_t at = 0u; ( (!_by_name) &&
                                 (at < _chart->run_count) ); ++at)
        {
            const double value = _chart->runs[at].values[place];

            rows[place].number -= (isnan(value)) ? 0.0 : value;
        }
    }

    qsort(rows,
          count,
          sizeof(struct dj_internal_chart2d_ranked),
          &d_internal_chart2d_ranked_compare);

    for (uint32_t place = 0u; place < count; ++place)
    {
        _out[place] = rows[place].place;
    }

    free(rows);

    return true;
}

/*
d_chart2d_write
  A chart of shares has those.
*/
size_t
d_chart2d_write(
    const struct dj_chart2d*     _chart,
    const struct dj_number_text* _format,
    double                       _value,
    char                         _out[D_NUMBER_TEXT_MAX]
)
{
    struct dj_number_text format = *_format;

    if (_chart->share)
    {
        format.precision = 0;

        return d_number_text_write_in(&format,
                                      _value * 100.0,
                                      1.0,
                                      "%",
                                      _out);
    }

    return d_number_text_write_short(_format,
                                     &_chart->axes.large,
                                     _value,
                                     _out);
}

/*
d_chart2d_write_rule
  With all the decimals it has.
*/
size_t
d_chart2d_write_rule(
    const struct dj_chart2d* _chart,
    bool                     _up,
    double                   _value,
    char                     _out[D_NUMBER_TEXT_MAX]
)
{
    struct dj_number_text format =
        (_up) ? _chart->axes.y.format : _chart->axes.x.format;

    format.precision = 6;
    format.trim      = true;

    return d_chart2d_write(_chart,
                           &format,
                           _value,
                           _out);
}


//==============================================================================
// 3.  ABOUT ITS MARKS
//==============================================================================

/*
d_chart2d_chosen
  Nothing is less than what is not a number, nor more.
*/
void
d_chart2d_chosen(
    const struct dj_chart2d* _chart,
    double*                  _from,
    double*                  _to
)
{
    *_from = (fabs(_chart->how.from) < HUGE_VAL) ? _chart->how.from : NAN;
    *_to   = (fabs(_chart->how.to) < HUGE_VAL) ? _chart->how.to : NAN;

    if (*_from >= *_to)
    {
        *_from = NAN;
        *_to   = NAN;
    }

    return;
}

/**
 * @brief The numbers a scale shows, by what is chosen and what there is.
 *
 * @param[in] _chart  the chart.
 * @param[in] _least  the least of them.
 * @param[in] _most   the most.
 * @param[in] _zero   whether 0 is to be among them.
 * @param[in] _ticks  about how many there is room for.
 * @return it.
 */
static
struct dj_scale2d
d_internal_chart2d_scale(
    const struct dj_chart2d* _chart,
    double                   _least,
    double                   _most,
    bool                     _zero,
    uint32_t                 _ticks
)
{
    double from;  // filled before they are read
    double to;

    d_chart2d_chosen(_chart,
                     &from,
                     &to);

    const bool begins = !isnan(from);
    const bool ends   = !isnan(to);
    double     least  = (begins) ? from : _least;
    double     most   = (ends) ? to : _most;

    // where no number is on this side of the end that is chosen, or there is
    // none at all, there is a little room by it: the steps are of what is shown
    if ( (begins) &&
         (!(least < most)) )
    {
        most =
            ( (_zero) &&
              (least < 0.0) )
            ? 0.0
            : (least + ((least == 0.0) ? 1.0 : (fabs(least) * 0.1)));
    }
    else if ( (ends) &&
              (!(least < most)) )
    {
        least =
            ( (_zero) &&
              (most > 0.0) )
            ? 0.0
            : (most - ((most == 0.0) ? 1.0 : (fabs(most) * 0.1)));
    }

    struct dj_scale2d scale = d_scale2d_linear(least,
                                               most,
                                               _ticks,
                                               ( (_zero) &&
                                                 (!begins) ));

    if ( (_chart->how.log) &&
         (least > 0.0) )
    {
        return d_scale2d_log(least,
                             most);
    }

    if (_chart->out.whole)
    {
        d_scale2d_whole(&scale);
    }

    // an end that is chosen is where it is, and no further
    d_scale2d_hold(&scale,
                   (begins) ? least : scale.from,
                   (ends) ? most : scale.to);

    return scale;
}

/*
d_chart2d_measure
  What is chosen first, and then what there is.
*/
void
d_chart2d_measure(
    struct dj_chart2d* _chart,
    struct dj_axis2d*  _axis,
    double             _least,
    double             _most,
    bool               _zero,
    double             _room
)
{
    const uint32_t ticks = (uint32_t)fmin(10.0,
                                          fmax(2.0,
                                               _room));

    _axis->label  = _chart->out.label;
    _axis->format = _chart->out.format;

    if (_chart->share)
    {
        d_axis2d_numbers(_axis,
                         d_scale2d_linear(fmin(_least,
                                               0.0),
                                          fmin(_most,
                                               1.0),
                                          (ticks > 5u) ? 5u : ticks,
                                          true),
                         &_chart->axes);
        d_axis2d_percent(_axis,
                         &_chart->axes);
    }
    else
    {
        d_axis2d_numbers(_axis,
                         d_internal_chart2d_scale(_chart,
                                                  _least,
                                                  _most,
                                                  _zero,
                                                  ticks),
                         &_chart->axes);
    }

    _axis->ruled = _chart->how.ruled;

    return;
}

/*
d_chart2d_head
  By captions2d.h.
*/
double
d_chart2d_head(
    const struct dj_chart2d* _chart,
    bool                     _keyed,
    enum dj_key2d_mark       _mark,
    struct dj_scene2d*       _scene
)
{
    const struct dj_rect2d whole = _chart->axes.whole;
    double                 down  = d_captions2d_title(_scene,
                                                      &_chart->axes.look,
                                                      whole.x0,
                                                      whole.y0,
                                                      whole.x1 - whole.x0,
                                                      _chart->title,
                                                      _chart->about);
    struct dj_key2d*       keys  = (_keyed) ? (struct dj_key2d*)calloc(
        (size_t)_chart->run_count + 1u,
        sizeof(struct dj_key2d)) : NULL;

    for (uint32_t at = 0u; ( (keys) &&
                             (at < _chart->run_count) ); ++at)
    {
        keys[at].label = _chart->runs[at].label;
        keys[at].paint = _chart->runs[at].paint;
        keys[at].mark  = _mark;
    }

    if (keys)
    {
        down += d_captions2d_keys(_scene,
                                  &_chart->axes.look,
                                  whole.x0,
                                  whole.y0 + down,
                                  whole.x1 - whole.x0,
                                  keys,
                                  _chart->run_count);
    }

    free(keys);

    return down;
}

/**
 * @brief Draws a rule, and its name and its number over its end.
 *
 * @param[in]     _chart  the chart.
 * @param[in]     _up     whether its axis goes up the picture.
 * @param[in]     _rule   the rule.
 * @param[in,out] _scene  the scene.
 */
static
void
d_internal_chart2d_draw_rule(
    const struct dj_chart2d*      _chart,
    bool                          _up,
    const struct dj_chart2d_rule* _rule,
    struct dj_scene2d*            _scene
)
{
    const size_t name = strlen(_rule->label);
    char         shown[D_NUMBER_TEXT_MAX];  // filled before it is read
    const size_t size = d_chart2d_write_rule(_chart,
                                             _up,
                                             _rule->value,
                                             shown);
    const size_t gap  = ( (name > 0u) &&
                          (size > 0u) ) ? 1u : 0u;
    char*        text = (char*)malloc(name + gap + size + 1u);

    if (!text)
    {
        _scene->lost = true;

        return;
    }

    memcpy(text,
           _rule->label,
           name);
    text[name] = ' ';
    memcpy(text + name + gap,
           shown,
           size);
    d_axes2d_draw_rule(&_chart->axes,
                       _up,
                       _rule->value,
                       text,
                       name + gap + size,
                       _rule->ref,
                       _scene);
    free(text);

    return;
}

/*
d_chart2d_draw_rules
  One after another.
*/
void
d_chart2d_draw_rules(
    const struct dj_chart2d* _chart,
    bool                     _up,
    struct dj_scene2d*       _scene
)
{
    const struct dj_scale2d* scale =
        (_up) ? &_chart->axes.y.scale : &_chart->axes.x.scale;

    for (uint32_t at = 0u; at < _chart->rule_count; ++at)
    {
        const double value = _chart->rules[at].value;

        if ( (value >= scale->from) &&
             (value <= scale->to) )
        {
            d_internal_chart2d_draw_rule(_chart,
                                         _up,
                                         &_chart->rules[at],
                                         _scene);
        }
    }

    return;
}
