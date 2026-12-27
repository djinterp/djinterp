/*******************************************************************************
* djinterp [chart]                                                 chart_scale.c
*
*   Parts of the way, and what is written along it (chart_scale.h).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/chart/c/chart_scale.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.26
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/chart/c/chart_scale.h"  // its header
// std
#include <math.h>    // HUGE_VAL, ceil, fabs, floor, fmax, fmin, log, log10
#include <string.h>  // memcpy, strlen
// djinterp
#include "../../../../../inc/djinterp/modules/render/c/scale2d.h"  // d_scale2d_linear


//==============================================================================
// 1.  SCALES
//==============================================================================

/**
 * @brief Whether a number is one, for a scale that has all of them.
 *
 * @param[in] _scale  the scale.
 * @param[in] _value  the number.
 * @return true if so.
 */
static
bool
d_internal_chart_holds(
    const struct dj_chart_scale* _scale,
    double                       _value
)
{
    (void)_scale;

    return d_chart_is_number(_value);
}

/**
 * @brief Where an end of a scale goes: out, unless its measure has no place
 *        there.
 *
 * @param[in] _scale  the scale.
 * @param[in] _end    the end.
 * @param[in] _out    where it would go.
 * @return the one or the other.
 */
static
double
d_internal_chart_scale_out(
    const struct dj_chart_scale* _scale,
    double                       _end,
    double                       _out
)
{
    return (d_chart_scale_holds(_scale,
                                _out)) ? _out : _end;
}

/**
 * @brief Begins and ends a scale at a tick, and says how far they are apart.
 *
 * @param[in,out] _scale   the scale.
 * @param[in]     _wanted  about how many ticks.
 */
static
void
d_internal_chart_round(
    struct dj_chart_scale* _scale,
    double                 _wanted
)
{
    struct dj_scale2d nice = d_scale2d_linear(_scale->begin,
                                              _scale->end,
                                              (uint32_t)fmax(
        1.0,
        floor(_wanted + 0.5)),
                                              false);

    // what is counted has no halves, but a part of a whole has
    if ( (_scale->whole) &&
         (!_scale->percent) )
    {
        d_scale2d_whole(&nice);
    }

    _scale->step = nice.step;

    // never in from what is on it, by however little a step is not what it says
    if ( (!_scale->exact) &&
         (!d_chart_is_number(_scale->from)) )
    {
        _scale->begin = d_internal_chart_scale_out(_scale,
                                                   _scale->begin,
                                                   fmin(_scale->begin,
                                                        nice.from));
    }

    if ( (!_scale->exact) &&
         (!d_chart_is_number(_scale->to)) )
    {
        _scale->end = d_internal_chart_scale_out(_scale,
                                                 _scale->end,
                                                 fmax(_scale->end,
                                                      nice.to));
    }

    return;
}

/**
 * @brief The ticks of a plain scale: whole steps from 0.
 *
 * @param[in]  _scale  the scale.
 * @param[out] _out    receives them.
 * @param[in]  _room   how many there is room for.
 * @return how many.
 */
static
uint32_t
d_internal_chart_ticks(
    const struct dj_chart_scale* _scale,
    double*                      _out,
    uint32_t                     _room
)
{
    const double first = ceil((_scale->begin / _scale->step) - 1e-6);
    const double count =
        floor((_scale->end / _scale->step) + 1e-6) - first + 1.0;
    uint32_t     made  = 0u;

    while ( (made < _room) &&
            ((double)made < count) )
    {
        _out[made] = (first + (double)made) * _scale->step;
        ++made;
    }

    return made;
}

/**
 * @brief Adds a unit to a number that is written.
 *
 * @param[in]     _scale  the scale.
 * @param[in]     _size   how long it is already.
 * @param[in,out] _out    the number.
 * @return its length.
 */
static
size_t
d_internal_chart_unit(
    const struct dj_chart_scale* _scale,
    size_t                       _size,
    char                         _out[D_CHART_WORD]
)
{
    const size_t unit = strlen(_scale->format.unit);

    if ( (unit == 0u) ||
         ((_size + unit + 2u) > D_CHART_WORD) )
    {
        return _size;
    }

    _out[_size] = ' ';
    memcpy(_out + _size + 1u,
           _scale->format.unit,
           unit + 1u);

    return _size + unit + 1u;
}

/**
 * @brief Writes a number as all of a scale are.
 *
 * @param[in]  _scale  the scale.
 * @param[in]  _value  the number.
 * @param[out] _out    receives it.
 * @return its length.
 */
static
size_t
d_internal_chart_write(
    const struct dj_chart_scale* _scale,
    double                       _value,
    char                         _out[D_CHART_WORD]
)
{
    return d_internal_chart_unit(_scale,
                                 d_number_text_write_in(&_scale->format,
                                                        _value,
                                                        _scale->divide,
                                                        _scale->suffix,
                                                        _out),
                                 _out);
}

// LINEAR
//   constant: a plain scale's functions.
static const struct dj_chart_measure LINEAR =
    { "linear", NULL, NULL, &d_internal_chart_holds, &d_internal_chart_round,
      &d_internal_chart_ticks, &d_internal_chart_write };

/*
d_chart_linear
  Every function as it is.
*/
const struct dj_chart_measure*
d_chart_linear(void)
{
    return &LINEAR;
}

/**
 * @brief What a logarithm is of.
 *
 * @param[in] _scale  the scale.
 * @return it.
 */
static
double
d_internal_chart_base(
    const struct dj_chart_scale* _scale
)
{
    return (_scale->number > 1.0) ? _scale->number : 10.0;
}

/**
 * @brief A number's logarithm.
 *
 * @param[in] _scale  the scale.
 * @param[in] _value  the number, above 0.
 * @return it.
 */
static
double
d_internal_chart_log_bend(
    const struct dj_chart_scale* _scale,
    double                       _value
)
{
    return log(_value) / log(d_internal_chart_base(_scale));
}

/**
 * @brief The number whose logarithm it is.
 *
 * @param[in] _scale  the scale.
 * @param[in] _place  the logarithm.
 * @return it.
 */
static
double
d_internal_chart_log_unbend(
    const struct dj_chart_scale* _scale,
    double                       _place
)
{
    return pow(d_internal_chart_base(_scale),
               _place);
}

/**
 * @brief Whether a number has a logarithm.
 *
 * @param[in] _scale  the scale.
 * @param[in] _value  the number.
 * @return true above 0.
 */
static
bool
d_internal_chart_log_holds(
    const struct dj_chart_scale* _scale,
    double                       _value
)
{
    (void)_scale;

    return ( (d_chart_is_number(_value)) &&
             (_value > 0.0) );
}

/**
 * @brief Begins and ends a logarithmic scale at a whole power, where there are
 *        some between its ends.
 *
 * @param[in,out] _scale   the scale.
 * @param[in]     _wanted  about how many ticks.
 */
static
void
d_internal_chart_log_round(
    struct dj_chart_scale* _scale,
    double                 _wanted
)
{
    const double low  = d_internal_chart_log_bend(_scale,
                                                  _scale->begin);
    const double high = d_internal_chart_log_bend(_scale,
                                                  _scale->end);

    _scale->step = fmax(1.0,
                        ceil((high - low) / fmax(1.0,
                                                 _wanted)));

    if ((high - low) < 1.5)
    {
        // so near one another they are as numbers are
        d_internal_chart_round(_scale,
                               _wanted);
        _scale->begin =
            (_scale->begin > 0.0) ? _scale->begin : d_internal_chart_log_unbend(
                                                        _scale,
                                                        low);
        _scale->step  = -_scale->step;

        return;
    }

    if ( (!_scale->exact) &&
         (!d_chart_is_number(_scale->from)) )
    {
        _scale->begin = fmin(_scale->begin,
                             d_internal_chart_log_unbend(_scale,
                                                         floor(low + 1e-9)));
    }

    if ( (!_scale->exact) &&
         (!d_chart_is_number(_scale->to)) )
    {
        _scale->end = fmax(_scale->end,
                           d_internal_chart_log_unbend(_scale,
                                                       ceil(high - 1e-9)));
    }

    return;
}

/**
 * @brief The whole powers on a logarithmic scale; or, where its ends are near
 *        one another, the numbers a person would count by.
 *
 * @param[in]  _scale  the scale.
 * @param[out] _out    receives them.
 * @param[in]  _room   how many there is room for.
 * @return how many.
 */
static
uint32_t
d_internal_chart_log_ticks(
    const struct dj_chart_scale* _scale,
    double*                      _out,
    uint32_t                     _room
)
{
    struct dj_chart_scale plain = *_scale;
    uint32_t              made  = 0u;

    if (_scale->step < 0.0)
    {
        plain.step = -_scale->step;

        return d_internal_chart_ticks(&plain,
                                      _out,
                                      _room);
    }

    const double step = _scale->step;
    const double high = d_internal_chart_log_bend(_scale,
                                                  _scale->end) + 1e-9;
    double       at   = d_internal_chart_log_bend(_scale,
                                                  _scale->begin);

    at = ceil((at / step) - 1e-9) * step;

    while ( (made < _room) &&
            (at <= high) )
    {
        _out[made++] = d_internal_chart_log_unbend(_scale,
                                                   at);
        at          += step;
    }

    return made;
}

/**
 * @brief Writes a number that is far from its neighbours, by itself.
 *
 * @param[in]  _scale  the scale.
 * @param[in]  _value  the number.
 * @param[out] _out    receives it.
 * @return its length.
 */
static
size_t
d_internal_chart_log_write(
    const struct dj_chart_scale* _scale,
    double                       _value,
    char                         _out[D_CHART_WORD]
)
{
    const double          value = (_scale->percent) ? (_value * 100.0) : _value;
    struct dj_number_text how   = _scale->format;
    size_t                size;

    // two figures of each, whatever the others have
    how.trim      = true;
    how.precision =
        (_scale->places >= 0) ? _scale->places : (value > 0.0) ? (int)fmax(
            0.0,
            1.0 - floor(log10(value) + 1e-9)) : 0;

    if ( (_scale->percent) ||
         (_scale->full) )
    {
        size = d_number_text_write_in(&how,
                                      value,
                                      1.0,
                                      (_scale->percent) ? "%" : "",
                                      _out);
    }
    else
    {
        size = d_number_text_write_short(&how,
                                         &_scale->large,
                                         value,
                                         _out);
    }

    return d_internal_chart_unit(_scale,
                                 size,
                                 _out);
}

// LOG_
//   constant: a logarithmic scale's functions.
static const struct dj_chart_measure LOG_ =
    { "log", &d_internal_chart_log_bend, &d_internal_chart_log_unbend,
      &d_internal_chart_log_holds, &d_internal_chart_log_round,
      &d_internal_chart_log_ticks, &d_internal_chart_log_write };

/*
d_chart_log
  A number that is not above 0 has none, and is not shown.
*/
const struct dj_chart_measure*
d_chart_log(void)
{
    return &LOG_;
}

/**
 * @brief A power of a number, below 0 for one that is.
 *
 * @param[in] _value  the number.
 * @param[in] _power  which power, above 0.
 * @return it.
 */
static
double
d_internal_chart_raise(
    double _value,
    double _power
)
{
    return (_value < 0.0) ? -pow(-_value,
                                 _power) : pow(_value,
                                               _power);
}

/**
 * @brief Where a number is on a scale by a power of it.
 *
 * @param[in] _scale  the scale.
 * @param[in] _value  the number.
 * @return it.
 */
static
double
d_internal_chart_power_bend(
    const struct dj_chart_scale* _scale,
    double                       _value
)
{
    return d_internal_chart_raise(_value,
                                  (_scale->number > 0.0)
                                  ? _scale->number
                                  : 0.5);
}

/**
 * @brief Which number is at a place of one.
 *
 * @param[in] _scale  the scale.
 * @param[in] _place  the place.
 * @return it.
 */
static
double
d_internal_chart_power_unbend(
    const struct dj_chart_scale* _scale,
    double                       _place
)
{
    return d_internal_chart_raise(
               _place,
               1.0 / ((_scale->number > 0.0) ? _scale->number : 0.5));
}

// POWER
//   constant: the functions of a scale by a power.
static const struct dj_chart_measure POWER =
    { "power", &d_internal_chart_power_bend, &d_internal_chart_power_unbend,
      &d_internal_chart_holds, &d_internal_chart_round,
      &d_internal_chart_ticks, &d_internal_chart_write };

/*
d_chart_power
  What is below 0 is as far the other way.
*/
const struct dj_chart_measure*
d_chart_power(void)
{
    return &POWER;
}

/**
 * @brief Says by what period a scale of times has its ticks. Its ends stay: a
 *        day more would be one with nothing in it.
 *
 * @param[in,out] _scale   the scale.
 * @param[in]     _wanted  about how many ticks.
 */
static
void
d_internal_chart_calendar_round(
    struct dj_chart_scale* _scale,
    double                 _wanted
)
{
    _scale->period = d_chart_period_for(_scale->end - _scale->begin,
                                        _wanted);

    return;
}

/**
 * @brief Where years, months, days or hours begin on a scale of times.
 *
 * @param[in]  _scale  the scale.
 * @param[out] _out    receives them.
 * @param[in]  _room   how many there is room for.
 * @return how many.
 */
static
uint32_t
d_internal_chart_calendar_ticks(
    const struct dj_chart_scale* _scale,
    double*                      _out,
    uint32_t                     _room
)
{
    double   at   = d_chart_time_floor(_scale->begin,
                                       _scale->period);
    uint32_t made = 0u;

    // each is after the one before, and the farthest there is comes to no end
    for (uint32_t each = 0u; ( (each <= _room)  &&
                               (made < _room)   &&
                               (at <= _scale->end) ); ++each)
    {
        if (at >= _scale->begin)
        {
            _out[made++] = at;
        }

        const double next = d_chart_time_next(at,
                                              _scale->period);

        if (!(next > at))
        {
            break;
        }

        at = next;
    }

    return made;
}

/**
 * @brief Writes a time.
 *
 * @param[in]  _scale  the scale.
 * @param[in]  _value  the time.
 * @param[out] _out    receives it.
 * @return its length.
 */
static
size_t
d_internal_chart_calendar_write(
    const struct dj_chart_scale* _scale,
    double                       _value,
    char                         _out[D_CHART_WORD]
)
{
    return d_chart_time_write_tick(_value,
                                   _scale->months,
                                   _out);
}

// CALENDAR
//   constant: the functions of a scale of times.
static const struct dj_chart_measure CALENDAR =
    { "calendar", NULL, NULL, &d_internal_chart_holds,
      &d_internal_chart_calendar_round, &d_internal_chart_calendar_ticks,
      &d_internal_chart_calendar_write };

/*
d_chart_calendar
  As far as the time is.
*/
const struct dj_chart_measure*
d_chart_calendar(void)
{
    return &CALENDAR;
}

/**
 * @brief Which room a name has.
 *
 * @param[in] _scale  the scale.
 * @param[in] _value  which name; one that has a room.
 * @return it, from 0.
 */
static
double
d_internal_chart_named_bend(
    const struct dj_chart_scale* _scale,
    double                       _value
)
{
    return (_scale->rooms)
           ? (double)_scale->rooms[(uint32_t)(_value + 0.5)]
           : _value;
}

/**
 * @brief Which name has a room.
 *
 * @param[in] _scale  the scale.
 * @param[in] _place  a place in it.
 * @return which.
 */
static
double
d_internal_chart_named_unbend(
    const struct dj_chart_scale* _scale,
    double                       _place
)
{
    const double   last =
        (double)((_scale->count > 0u) ? (_scale->count - 1u) : 0u);
    const uint32_t room = (uint32_t)fmax(0.0,
                                         fmin(floor(_place + 0.5),
                                              last));

    return ( (_scale->order) &&
             (room < _scale->count) )
           ? (double)_scale->order[room]
           : (double)room;
}

/**
 * @brief Whether a name has a room.
 *
 * @param[in] _scale  the scale.
 * @param[in] _value  which name.
 * @return true if so.
 */
static
bool
d_internal_chart_named_holds(
    const struct dj_chart_scale* _scale,
    double                       _value
)
{
    const uint32_t names =
        (_scale->names)
        ? (uint32_t)d_text_intern_count(_scale->names)
        : _scale->count;

    if (!((_value >= 0.0) && (_value < (double)names)))
    {
        return false;
    }

    return ( (!_scale->rooms) ||
             (_scale->rooms[(uint32_t)_value] != D_CHART_NO_NAME) );
}

/**
 * @brief Leaves a scale of names as it is: a room for each.
 *
 * @param[in,out] _scale   the scale.
 * @param[in]     _wanted  about how many ticks, which is as many as there are
 *                         names.
 */
static
void
d_internal_chart_named_round(
    struct dj_chart_scale* _scale,
    double                 _wanted
)
{
    (void)_wanted;
    _scale->step = 1.0;

    return;
}

/**
 * @brief The names that have a room, in the order of those.
 *
 * @param[in]  _scale  the scale.
 * @param[out] _out    receives which they are.
 * @param[in]  _room   how many there is room for.
 * @return how many.
 */
static
uint32_t
d_internal_chart_named_ticks(
    const struct dj_chart_scale* _scale,
    double*                      _out,
    uint32_t                     _room
)
{
    const uint32_t count = (_scale->count < _room) ? _scale->count : _room;

    for (uint32_t at = 0u; at < count; ++at)
    {
        _out[at] = (double)((_scale->order) ? _scale->order[at] : at);
    }

    return count;
}

/**
 * @brief Writes a name.
 *
 * @param[in]  _scale  the scale.
 * @param[in]  _value  which.
 * @param[out] _out    receives it.
 * @return its length.
 */
static
size_t
d_internal_chart_named_write(
    const struct dj_chart_scale* _scale,
    double                       _value,
    char                         _out[D_CHART_WORD]
)
{
    const char* name = ( (_scale->names) &&
                         (_value >= 0.0) ) ? d_text_intern_text(
                                                 _scale->names,
                                                 (uint32_t)(_value + 0.5)) : "";
    size_t      size = strlen(name);

    size = (size < D_CHART_WORD) ? size : (D_CHART_WORD - 1u);
    memcpy(_out,
           name,
           size);
    _out[size] = 0;

    return size;
}

// NAMED
//   constant: the functions of a scale of names.
static const struct dj_chart_measure NAMED =
    { "named", &d_internal_chart_named_bend, &d_internal_chart_named_unbend,
      &d_internal_chart_named_holds, &d_internal_chart_named_round,
      &d_internal_chart_named_ticks, &d_internal_chart_named_write };

/*
d_chart_named
  A name is in the middle of its room.
*/
const struct dj_chart_measure*
d_chart_named(void)
{
    return &NAMED;
}

/*
d_chart_scale_init
  From 0 to 1 until it is settled.
*/
void
d_chart_scale_init(
    struct dj_chart_scale* _scale
)
{
    _scale->measure     = NULL;
    _scale->from        = d_chart_missing();
    _scale->to          = d_chart_missing();
    _scale->zero        = false;
    _scale->exact       = false;
    _scale->turned      = false;
    _scale->shown       = true;
    _scale->ruled       = true;
    _scale->all         = false;
    _scale->percent     = false;
    _scale->full        = false;
    _scale->places      = -1;
    _scale->pad         = 0.0;
    _scale->number      = 0.0;
    _scale->middle      = d_chart_missing();
    _scale->least_drawn = 0.0;
    _scale->most_drawn  = 0.0;
    _scale->ticks       = 0u;
    _scale->format      = d_number_text_plain();
    _scale->large       = d_number_large_plain();
    _scale->months      = NULL;
    _scale->label       = NULL;
    _scale->how         = NULL;
    _scale->type        = D_CHART_NUMBER;
    _scale->names       = NULL;
    _scale->rooms       = NULL;
    _scale->order       = NULL;
    _scale->count       = 0u;
    _scale->least       = HUGE_VAL;
    _scale->most        = -HUGE_VAL;
    _scale->whole       = true;
    _scale->begin       = 0.0;
    _scale->end         = 1.0;
    _scale->first       = 0.0;
    _scale->last        = 1.0;
    _scale->step        = 1.0;
    _scale->period      = d_chart_period_of(D_CHART_SECONDS,
                                            1.0);
    _scale->divide      = 1.0;
    _scale->suffix      = "";

    return;
}

/*
d_chart_scale_measure
  Never NULL.
*/
const struct dj_chart_measure*
d_chart_scale_measure(
    const struct dj_chart_scale* _scale
)
{
    if (_scale->measure)
    {
        return _scale->measure;
    }

    return (_scale->type == D_CHART_NAME)
           ? &NAMED
           : (_scale->type == D_CHART_TIME)
           ? &CALENDAR
           : &LINEAR;
}

/*
d_chart_scale_bend
  As the measure has it.
*/
double
d_chart_scale_bend(
    const struct dj_chart_scale* _scale,
    double                       _value
)
{
    const struct dj_chart_measure* measure = d_chart_scale_measure(_scale);

    return (measure->bend) ? measure->bend(_scale,
                                           _value) : _value;
}

/*
d_chart_scale_unbend
  d_chart_scale_bend the other way.
*/
double
d_chart_scale_unbend(
    const struct dj_chart_scale* _scale,
    double                       _place
)
{
    const struct dj_chart_measure* measure = d_chart_scale_measure(_scale);

    return (measure->unbend) ? measure->unbend(_scale,
                                               _place) : _place;
}

/*
d_chart_scale_holds
  The measure says.
*/
bool
d_chart_scale_holds(
    const struct dj_chart_scale* _scale,
    double                       _value
)
{
    const struct dj_chart_measure* measure = d_chart_scale_measure(_scale);

    return ( (d_chart_is_number(_value)) &&
             ( (!measure->holds) ||
               (measure->holds(_scale,
                               _value)) ) );
}

/*
d_chart_scale_take
  The least and the most are kept.
*/
void
d_chart_scale_take(
    struct dj_chart_scale* _scale,
    double                 _value
)
{
    if (d_chart_scale_holds(_scale,
                            _value))
    {
        _scale->least = fmin(_scale->least,
                             _value);
        _scale->most  = fmax(_scale->most,
                             _value);
        _scale->whole = ( (_scale->whole) &&
                          (_value == floor(_value)) );
    }

    return;
}

/**
 * @brief Gives a scale that has one number, or none, a little room about it.
 *
 * @param[in,out] _scale  the scale.
 */
static
void
d_internal_chart_scale_open(
    struct dj_chart_scale* _scale
)
{
    const double value = _scale->begin;

    if (_scale->begin < _scale->end)
    {
        return;
    }

    if (d_chart_scale_measure(_scale) == &CALENDAR)
    {
        _scale->begin = value - 43200.0;
        _scale->end   = value + 43200.0;
    }
    else
    {
        const double room = (value == 0.0) ? 1.0 : (fabs(value) * 0.1);

        _scale->begin = d_internal_chart_scale_out(
                            _scale,
                            value,
                            ( (_scale->zero) &&
                              (value >= 0.0) ) ? 0.0 : (value - room));
        _scale->end   = d_internal_chart_scale_out(_scale,
                                                   value,
                                                   value + room);
    }

    return;
}

/**
 * @brief Settles how a scale's numbers are written.
 *
 * @param[in,out] _scale  the scale.
 */
static
void
d_internal_chart_scale_written(
    struct dj_chart_scale* _scale
)
{
    const double most = fmax(fabs(_scale->begin),
                             fabs(_scale->end));
    const double step = fabs(_scale->step);

    _scale->divide = 1.0;
    _scale->suffix = "";

    if ( (_scale->type != D_CHART_NUMBER) ||
         (!(step > 0.0)) )
    {
        return;
    }

    if (_scale->percent)
    {
        _scale->divide           = 0.01;
        _scale->suffix           = "%";
        _scale->format.precision =
            (int)fmax(0.0,
                      -floor(log10(step * 100.0) + 1e-9));
    }
    else if (_scale->full)
    {
        _scale->format.precision = (int)fmax(0.0,
                                             -floor(log10(step) + 1e-9));
    }
    else
    {
        _scale->divide = d_number_text_row(&_scale->format,
                                           &_scale->large,
                                           most,
                                           step,
                                           &_scale->suffix);
    }

    _scale->format.precision =
        (_scale->places >= 0) ? _scale->places : _scale->format.precision;

    return;
}

/*
d_chart_scale_settle
  What is said is kept; what is not is what there is, 0 where it has to be
there, a little room, and then a tick.
*/
void
d_chart_scale_settle(
    struct dj_chart_scale* _scale,
    double                 _wanted
)
{
    const struct dj_chart_measure* measure = d_chart_scale_measure(_scale);
    const bool                     from    = d_chart_scale_holds(_scale,
                                                                 _scale->from);
    const bool                     to      = d_chart_scale_holds(_scale,
                                                                 _scale->to);

    if (_scale->type == D_CHART_NAME)
    {
        _scale->begin = -0.5;
        _scale->end   =
            (double)((_scale->count > 0u) ? _scale->count : 1u) - 0.5;
    }
    else
    {
        const bool some = (_scale->least <= _scale->most);

        _scale->begin =
            (from)
            ? _scale->from
            : (some)
            ? _scale->least
            : (to)
            ? _scale->to
            : 0.0;
        _scale->end   =
            (to)
            ? _scale->to
            : (some)
            ? _scale->most
            : (from)
            ? _scale->begin
            : 1.0;

        if ( (_scale->zero) &&
             (d_chart_scale_holds(_scale,
                                  0.0)) )
        {
            _scale->begin = (from) ? _scale->begin : fmin(0.0,
                                                          _scale->begin);
            _scale->end   = (to) ? _scale->end : fmax(0.0,
                                                      _scale->end);
        }

        d_internal_chart_scale_open(_scale);

        const double low  = d_chart_scale_bend(_scale,
                                               _scale->begin);
        const double high = d_chart_scale_bend(_scale,
                                               _scale->end);
        const double pad  = (high - low) * _scale->pad;

        _scale->begin = ( (from) ||
                          (pad == 0.0) ) ? _scale->begin : d_chart_scale_unbend(
                                                               _scale,
                                                               low - pad);
        _scale->end   = ( (to) ||
                          (pad == 0.0) ) ? _scale->end : d_chart_scale_unbend(
                                                             _scale,
                                                             high + pad);
    }

    if (measure->round)
    {
        measure->round(_scale,
                       _wanted);
    }
    else
    {
        d_internal_chart_round(_scale,
                               _wanted);
    }

    // a room is from half before its middle to half after
    const bool named = (_scale->type == D_CHART_NAME);

    _scale->first = (named) ? _scale->begin : d_chart_scale_bend(_scale,
                                                                 _scale->begin);
    _scale->last  = (named) ? _scale->end : d_chart_scale_bend(_scale,
                                                               _scale->end);
    d_internal_chart_scale_written(_scale);

    return;
}

// FARTHEST
//   constant: how many times as long as a scale the farthest place is from it.
#define FARTHEST 1e4

/*
d_chart_scale_share
  On the straight line, between its ends.
*/
double
d_chart_scale_share(
    const struct dj_chart_scale* _scale,
    double                       _value
)
{
    if (!d_chart_scale_holds(_scale,
                             _value))
    {
        return d_chart_missing();
    }

    const double way  = _scale->last - _scale->first;
    const double part =
        (way != 0.0) ? ((d_chart_scale_bend(_scale,
                                            _value) - _scale->first) /
                        way) : 0.5;
    // farther off nothing is seen of it, and a line to it goes the same way
    const double held = fmax(-FARTHEST,
                             fmin(FARTHEST,
                                  part));

    return (_scale->turned) ? (1.0 - held) : held;
}

/*
d_chart_scale_value
  d_chart_scale_share the other way.
*/
double
d_chart_scale_value(
    const struct dj_chart_scale* _scale,
    double                       _share
)
{
    const double part = (_scale->turned) ? (1.0 - _share) : _share;

    return d_chart_scale_unbend(
               _scale,
               _scale->first + (part * (_scale->last - _scale->first)));
}

/*
d_chart_scale_ground
  What is all below 0 hangs from its end.
*/
double
d_chart_scale_ground(
    const struct dj_chart_scale* _scale
)
{
    const double low  = fmin(_scale->begin,
                             _scale->end);
    const double high = fmax(_scale->begin,
                             _scale->end);

    if ( (_scale->type == D_CHART_NUMBER) &&
         (d_chart_scale_holds(_scale,
                              0.0)) )
    {
        return d_chart_scale_share(_scale,
                                   fmax(low,
                                        fmin(high,
                                             0.0)));
    }

    return (_scale->turned) ? 1.0 : 0.0;
}

/*
d_chart_scale_side
  By the farther of its ends.
*/
double
d_chart_scale_side(
    const struct dj_chart_scale* _scale,
    double                       _value
)
{
    if ( (!d_chart_scale_holds(_scale,
                               _value)) ||
         (!d_chart_scale_holds(_scale,
                               _scale->middle)) )
    {
        return d_chart_missing();
    }

    const double middle = d_chart_scale_bend(_scale,
                                             _scale->middle);
    const double away   = fmax(fabs(_scale->last - middle),
                               fabs(middle - _scale->first));
    const double side   =
        (away > 0.0) ? ((d_chart_scale_bend(_scale,
                                            _value) - middle) / away) : 0.0;

    return (_scale->turned) ? -side : side;
}

/*
d_chart_scale_ticks
  As the measure has it.
*/
uint32_t
d_chart_scale_ticks(
    const struct dj_chart_scale* _scale,
    double*                      _out,
    uint32_t                     _room
)
{
    const struct dj_chart_measure* measure = d_chart_scale_measure(_scale);

    return (measure->ticks) ? measure->ticks(_scale,
                                             _out,
                                             _room) : d_internal_chart_ticks(
                                                          _scale,
                                                          _out,
                                                          _room);
}

/*
d_chart_scale_write
  As the measure has it.
*/
size_t
d_chart_scale_write(
    const struct dj_chart_scale* _scale,
    double                       _value,
    char                         _out[D_CHART_WORD]
)
{
    const struct dj_chart_measure* measure = d_chart_scale_measure(_scale);

    return (measure->write) ? measure->write(_scale,
                                             _value,
                                             _out) : d_internal_chart_write(
                                                         _scale,
                                                         _value,
                                                         _out);
}
