/*******************************************************************************
* djinterp [render]                                                     axes2d.c
*
*   Words measured, laid and drawn about a plot (axes2d.h).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/render/c/axes2d.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.26
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/render/c/axes2d.h"  // its header
// std
#include <math.h>    // HUGE_VAL, ceil, fabs, floor, fmax, fmin, fmod, isnan
#include <string.h>  // memcpy, strlen
// djinterp
#include "../../../../../inc/djinterp/modules/render/c/text2d.h"  // d_text2d_width


//==============================================================================
// 1.  AXES
//==============================================================================

/**
 * @brief An axis with nothing along it.
 *
 * @return it.
 */
static
struct dj_axis2d
d_internal_axis2d_none(void)
{
    struct dj_axis2d axis;  // filled before it is read

    axis.scale   = d_scale2d_linear(0.0,
                                    1.0,
                                    1u,
                                    false);
    axis.format  = d_number_text_plain();
    axis.label   = "";
    axis.names   = NULL;
    axis.ticks   = NULL;
    axis.count   = 0u;
    axis.ground  = 0.0;
    axis.divide  = 1.0;
    axis.suffix  = "";
    axis.shown   = false;
    axis.ruled   = false;
    axis.skips   = false;
    axis.slanted = false;
    axis.folded  = false;
    axis.every   = 1u;
    axis.widest  = 0.0;
    axis.ref     = 0u;

    return axis;
}

/*
d_axes2d_init
  The plot is all there is until they are laid.
*/
void
d_axes2d_init(
    struct dj_axes2d*       _axes,
    const struct dj_look2d* _look,
    struct dj_rect2d        _whole
)
{
    _axes->look  = *_look;
    _axes->large = d_number_large_plain();
    _axes->whole = _whole;
    _axes->past  = 0.0;
    _axes->plot  = _whole;
    _axes->x     = d_internal_axis2d_none();
    _axes->y     = d_internal_axis2d_none();

    return;
}

/**
 * @brief Settles how the numbers along an axis are written: all of them in one
 *        way, by the largest.
 *
 * @param[in,out] _axis  the axis.
 * @param[in]     _axes  the axes it is one of.
 */
static
void
d_internal_axis2d_settle(
    struct dj_axis2d*       _axis,
    const struct dj_axes2d* _axes
)
{
    const double most = fmax(fabs(_axis->scale.from),
                             fabs(_axis->scale.to));

    _axis->divide           = 1.0;
    _axis->suffix           = "";
    _axis->format.trim      = (_axis->scale.kind == D_SCALE2D_LOG);
    _axis->format.precision = _axis->scale.precision;

    if (_axis->scale.kind == D_SCALE2D_LINEAR)
    {
        _axis->divide = d_number_text_row(&_axis->format,
                                          &_axes->large,
                                          most,
                                          _axis->scale.step,
                                          &_axis->suffix);
    }

    return;
}

/**
 * @brief How many ticks an axis has: its scale's, or a program's own.
 *
 * @param[in] _axis  the axis.
 * @return it.
 */
static
uint32_t
d_internal_axis2d_count(
    const struct dj_axis2d* _axis
)
{
    return (_axis->ticks) ? _axis->count : d_scale2d_tick_count(&_axis->scale);
}

/**
 * @brief The value of one of an axis's ticks, where its scale has it.
 *
 * @param[in] _axis  the axis.
 * @param[in] _tick  which.
 * @return it.
 */
static
double
d_internal_axis2d_value(
    const struct dj_axis2d* _axis,
    uint32_t                _tick
)
{
    return (_axis->ticks) ? _axis->ticks[_tick] : d_scale2d_tick(&_axis->scale,
                                                                 _tick);
}

/*
d_axis2d_write
  All of them are counted in one thing, but for those of a logarithmic scale,
which are far apart. A program's own are written already.
*/
size_t
d_axis2d_write(
    const struct dj_axis2d* _axis,
    uint32_t                _tick,
    const struct dj_axes2d* _axes,
    char                    _out[D_NUMBER_TEXT_MAX]
)
{
    const double value = d_internal_axis2d_value(_axis,
                                                 _tick);

    if (_axis->ticks)
    {
        const char* word = _axis->names[_tick];
        size_t      size = strlen(word);

        size = (size < D_NUMBER_TEXT_MAX) ? size : (D_NUMBER_TEXT_MAX - 1u);

        // not in the middle of a letter
        while ( (size > 0u) &&
                ((word[size] & 0xc0) == 0x80) )
        {
            --size;
        }

        memcpy(_out,
               word,
               size);
        _out[size] = '\0';

        return size;
    }

    if (_axis->scale.kind == D_SCALE2D_LOG)
    {
        return d_number_text_write_short(&_axis->format,
                                         &_axes->large,
                                         value,
                                         _out);
    }

    return d_number_text_write_in(&_axis->format,
                                  value,
                                  _axis->divide,
                                  _axis->suffix,
                                  _out);
}

/**
 * @brief Finds how wide the widest number along an axis is.
 *
 * @param[in] _axis  the axis.
 * @param[in] _axes  the axes it is one of.
 * @return it.
 */
static
double
d_internal_axis2d_widest(
    const struct dj_axis2d* _axis,
    const struct dj_axes2d* _axes
)
{
    const uint32_t count  = d_internal_axis2d_count(_axis);
    double         widest = 0.0;

    for (uint32_t at = 0u; at < count; ++at)
    {
        char         text[D_NUMBER_TEXT_MAX];  // filled before it is read
        const size_t size = d_axis2d_write(_axis,
                                           at,
                                           _axes,
                                           text);

        widest = fmax(widest,
                      d_text2d_width(text,
                                     size,
                                     _axes->look.text,
                                     400));
    }

    return widest;
}

/*
d_axis2d_numbers
  The words for large ones, the look and the marks of the format are used
here: they are set before.
*/
void
d_axis2d_numbers(
    struct dj_axis2d*       _axis,
    struct dj_scale2d       _scale,
    const struct dj_axes2d* _axes
)
{
    _axis->scale = _scale;
    _axis->names = NULL;
    _axis->ticks = NULL;
    _axis->shown = true;
    d_internal_axis2d_settle(_axis,
                             _axes);
    _axis->widest = d_internal_axis2d_widest(_axis,
                                             _axes);

    return;
}

/*
d_axis2d_percent
  After d_axis2d_numbers.
*/
void
d_axis2d_percent(
    struct dj_axis2d*       _axis,
    const struct dj_axes2d* _axes
)
{
    _axis->divide            = 0.01;
    _axis->suffix            = "%";
    _axis->format.precision  = 0;
    _axis->format.scientific = false;
    _axis->widest            = d_internal_axis2d_widest(_axis,
                                                        _axes);

    return;
}

/*
d_axis2d_in_full
  After d_axis2d_numbers. What stands between thousands is the format's.
*/
void
d_axis2d_in_full(
    struct dj_axis2d*       _axis,
    const struct dj_axes2d* _axes
)
{
    _axis->divide            = 1.0;
    _axis->suffix            = "";
    _axis->format.trim       = false;
    _axis->format.precision  = _axis->scale.precision;
    _axis->format.scientific = false;
    _axis->widest            = d_internal_axis2d_widest(_axis,
                                                        _axes);

    return;
}

/*
d_axis2d_ticks
  The scale is of parts of the way: what the numbers are is the program's to
know.
*/
void
d_axis2d_ticks(
    struct dj_axis2d*       _axis,
    const double*           _parts,
    const char* const*      _words,
    uint32_t                _count,
    double                  _ground,
    const struct dj_axes2d* _axes
)
{
    _axis->scale  = d_scale2d_linear(0.0,
                                     1.0,
                                     1u,
                                     false);
    _axis->names  = _words;
    _axis->ticks  = _parts;
    _axis->count  = _count;
    _axis->ground = _ground;
    _axis->divide = 1.0;
    _axis->suffix = "";
    _axis->shown  = (_words != NULL);
    _axis->widest = (_words) ? d_internal_axis2d_widest(_axis,
                                                        _axes) : 0.0;

    return;
}

/*
d_axis2d_names
  A room for each. A label is given after, where the names do not say what
they are.
*/
void
d_axis2d_names(
    struct dj_axis2d*       _axis,
    const char* const*      _names,
    uint32_t                _count,
    bool                    _skips,
    const struct dj_axes2d* _axes
)
{
    _axis->scale   = d_scale2d_band(_count);
    _axis->names   = _names;
    _axis->ticks   = NULL;
    _axis->label   = "";
    _axis->shown   = (_names != NULL);
    _axis->ruled   = false;
    _axis->skips   = _skips;
    _axis->every   = 1u;
    _axis->slanted = false;
    _axis->widest  = 0.0;

    for (uint32_t at = 0u; ( (_names) &&
                             (at < _count) ); ++at)
    {
        _axis->widest = fmax(_axis->widest,
                             d_text2d_width(_names[at],
                                            strlen(_names[at]),
                                            _axes->look.text,
                                            400));
    }

    return;
}


//==============================================================================
// 2.  THEIR ROOM
//==============================================================================

// BESIDE, SLANT, SLANT_SIN, SLANT_COS, SLANT_PAST, NAME_MOST, SIDE_MOST
//   constants: the paper between an axis and its words; how names are slanted
// that do not fit side by side, 40 degrees, and how much farther left than they
// are long that takes them, in parts of their size; how wide a name may be; and
// how much of all there is the words beside a plot may have.
#define BESIDE     8.0
#define SLANT      0.69813170079773184
#define SLANT_SIN  0.64278760968653933
#define SLANT_COS  0.76604444311897804
#define SLANT_PAST 0.34
#define NAME_MOST  150.0
#define SIDE_MOST  0.34

/**
 * @brief How many of the numbers under a plot are passed over for those that
 *        are written to fit.
 *
 * @param[in] _axis   the axis.
 * @param[in] _axes   the axes it is one of.
 * @param[in] _width  how wide the plot is.
 * @return 1 for none, or 2, 5 and so on.
 */
static
uint32_t
d_internal_axis2d_every(
    const struct dj_axis2d* _axis,
    const struct dj_axes2d* _axes,
    double                  _width
)
{
    static const uint32_t EVERY[6] = { 1u, 2u, 5u, 10u, 20u, 50u };
    const double          wide     =
        (d_internal_axis2d_widest(_axis,
                                  _axes) + 12.0) *
        (double)d_internal_axis2d_count(_axis);

    for (uint32_t at = 0u; at < 6u; ++at)
    {
        if (wide <= (_width * (double)EVERY[at]))
        {
            return EVERY[at];
        }
    }

    return 100u;
}

/**
 * @brief Whether the names under a plot fit when they are broken in two.
 *
 * @param[in] _axis  the axis.
 * @param[in] _axes  the axes it is one of.
 * @param[in] _room  the width there is for each.
 * @return true if so.
 */
static
bool
d_internal_axis2d_folds(
    const struct dj_axis2d* _axis,
    const struct dj_axes2d* _axes,
    double                  _room
)
{
    for (uint32_t at = 0u; at < _axis->scale.count; ++at)
    {
        double wide = 0.0;

        (void)d_text2d_break(_axis->names[at],
                             strlen(_axis->names[at]),
                             _axes->look.text,
                             400,
                             &wide);

        if (wide > _room)
        {
            return false;
        }
    }

    return true;
}

/**
 * @brief Finds how what is under a plot fits: side by side, some of it left
 *        out, or names in two lines or aslant.
 *
 * @param[in,out] _axis   the axis.
 * @param[in]     _axes   the axes it is one of.
 * @param[in]     _width  how wide the plot is.
 * @return how high it is.
 */
static
double
d_internal_axis2d_under(
    struct dj_axis2d*       _axis,
    const struct dj_axes2d* _axes,
    double                  _width
)
{
    const double text = _axes->look.text;

    if (!_axis->shown)
    {
        return 0.0;
    }

    if (_axis->scale.kind != D_SCALE2D_BAND)
    {
        _axis->every = d_internal_axis2d_every(_axis,
                                               _axes,
                                               _width);

        return text + BESIDE + ((_axis->label[0] != 0) ? (text + 6.0) : 0.0);
    }

    const double room   = _width / _axis->scale.to;
    const double needed = fmin(_axis->widest,
                               NAME_MOST) + 10.0;

    _axis->folded  = ( (needed > room)  &&
                       (!_axis->skips)  &&
                       (d_internal_axis2d_folds(_axis,
                                                _axes,
                                                room - 8.0)) );
    _axis->slanted = ( (needed > room)  &&
                       (!_axis->skips)  &&
                       (!_axis->folded) );
    _axis->every   = 1u;

    if (_axis->folded)
    {
        return (text * 2.25) + BESIDE;
    }

    if (_axis->skips)
    {
        _axis->every = (uint32_t)ceil(needed / room);
    }
    else if (_axis->slanted)
    {
        // aslant they need the height of a line each
        _axis->every = (uint32_t)ceil((text * 1.35) / room);
    }

    _axis->every = (_axis->every < 1u) ? 1u : _axis->every;

    return (_axis->slanted) ? ((fmin(_axis->widest,
                                     NAME_MOST) * SLANT_SIN) +
                               (text * SLANT_COS) + BESIDE) : (text + BESIDE);
}

/**
 * @brief How far left the plot begins, for the first names that are aslant to
 *        be in the room there is.
 *
 * @param[in] _axes   the axes.
 * @param[in] _left   where it begins already.
 * @param[in] _right  where it ends.
 * @return it; where it does already, where that is enough.
 */
static
double
d_internal_axis2d_aslant(
    const struct dj_axes2d* _axes,
    double                  _left,
    double                  _right
)
{
    const struct dj_axis2d* axis  = &_axes->x;
    const double            text  = _axes->look.text;
    const double            count = (double)axis->scale.count;
    double                  left  = _left;

    for (uint32_t at = 0u; at < axis->scale.count; at += axis->every)
    {
        const char*  name = axis->names[at];
        const double wide = fmin(d_text2d_width(name,
                                                strlen(name),
                                                text,
                                                400),
                                 NAME_MOST);
        const double need =
            _axes->whole.x0 + (wide * SLANT_COS) + (text * SLANT_PAST);
        const double part = ((double)at + 0.5) / count;

        // its place goes along with the side
        left = fmax(left,
                    (need - (_right * part)) / (1.0 - part));
    }

    return fmin(
               left,
               fmax(_left,
                    _axes->whole.x0 +
                    ((_right - _axes->whole.x0) * SIDE_MOST)));
}

/**
 * @brief Whether the number at a tick under a plot is written: every one on a
 *        logarithmic scale, so many of a program's own, and else the round ones
 *        among them.
 *
 * @param[in] _axis  the axis.
 * @param[in] _tick  which.
 * @return true if it is.
 */
static
bool
d_internal_axis2d_writes(
    const struct dj_axis2d* _axis,
    uint32_t                _tick
)
{
    if (_axis->scale.kind == D_SCALE2D_LOG)
    {
        return true;
    }

    if (_axis->ticks)
    {
        return ((_tick % _axis->every) == 0u);
    }

    const double step =
        floor((d_scale2d_tick(&_axis->scale,
                              _tick) / _axis->scale.step) + 0.5);

    return (fmod(step,
                 (double)_axis->every) == 0.0);
}

/**
 * @brief Takes the ends of a plot in, for the numbers at the ends of what is
 *        under it to be in the room there is.
 *
 * @param[in]     _axes   the axes.
 * @param[in,out] _left   where it begins.
 * @param[in,out] _right  where it ends.
 */
static
void
d_internal_axis2d_ends(
    const struct dj_axes2d* _axes,
    double*                 _left,
    double*                 _right
)
{
    const struct dj_axis2d* axis  = &_axes->x;
    const double            least = _axes->whole.x0 - _axes->past;
    const double            most  = _axes->whole.x1 + _axes->past;
    struct dj_scale2d       along = axis->scale;

    // where each is as a part of the way, which stays as the ends move
    along.start = 0.0;
    along.end   = 1.0;

    for (uint32_t at = 0u; at < d_internal_axis2d_count(axis); ++at)
    {
        char shown[D_NUMBER_TEXT_MAX];  // filled before it is read

        if (!d_internal_axis2d_writes(axis,
                                      at))
        {
            continue;
        }

        const size_t size = d_axis2d_write(axis,
                                           at,
                                           _axes,
                                           shown);
        const double half = d_text2d_width(shown,
                                           size,
                                           _axes->look.text,
                                           400) / 2.0;
        const double part = d_scale2d_place(&along,
                                            d_internal_axis2d_value(axis,
                                                                    at));

        if (part < 0.5)
        {
            *_left = fmax(*_left,
                          (least + half - (part * *_right)) / (1.0 - part));
        }
        else
        {
            *_right = fmin(*_right,
                           (most - half - ((1.0 - part) * *_left)) / part);
        }
    }

    return;
}

/*
d_axes2d_left
  The widest of them.
*/
double
d_axes2d_left(
    const struct dj_axes2d* _axes
)
{
    if (!_axes->y.shown)
    {
        return 0.0;
    }

    // names may have a third of all there is
    const double most  = (_axes->whole.x1 - _axes->whole.x0) * SIDE_MOST;
    const bool   bands = (_axes->y.scale.kind == D_SCALE2D_BAND);

    return BESIDE + ((bands) ? fmin(_axes->y.widest,
                                    most) : _axes->y.widest);
}

/*
d_axes2d_lay
  The words are measured, and the rest is the plot.
*/
void
d_axes2d_lay(
    struct dj_axes2d* _axes,
    double            _head,
    double            _right
)
{
    const double text  = _axes->look.text;
    const double above =
        ( (_axes->y.shown) &&
          (_axes->y.label[0] != 0) ) ? (text + 14.0) : (text * 0.5);
    const double top   = _axes->whole.y0 + _head + above;
    double       left  = _axes->whole.x0 + d_axes2d_left(_axes);
    double       right = fmax(left + 24.0,
                              _axes->whole.x1 - _right);
    double       under = d_internal_axis2d_under(&_axes->x,
                                                 _axes,
                                                 right - left);

    if ( (_axes->x.shown) &&
         (_axes->x.slanted) )
    {
        left  = d_internal_axis2d_aslant(_axes,
                                         left,
                                         right);
        under = d_internal_axis2d_under(&_axes->x,
                                        _axes,
                                        right - left);
    }

    // what one end gives up moves the numbers at the other, by a little
    for (uint32_t each = 0u; ( (_axes->x.shown)                         &&
                               (_axes->x.scale.kind != D_SCALE2D_BAND)  &&
                               (each < 3u) ); ++each)
    {
        d_internal_axis2d_ends(_axes,
                               &left,
                               &right);
        right = fmax(left + 24.0,
                     right);
        under = d_internal_axis2d_under(&_axes->x,
                                        _axes,
                                        right - left);
    }

    // the lowest number beside a plot stands half under its end
    if ( (_axes->y.shown) &&
         (_axes->y.scale.kind != D_SCALE2D_BAND) )
    {
        under = fmax(under,
                     text * 0.5);
    }

    _axes->plot.x0       = left;
    _axes->plot.x1       = right;
    _axes->plot.y0       = top;
    _axes->plot.y1       = fmax(top + 24.0,
                                _axes->whole.y1 - under);
    _axes->x.scale.start = left;
    _axes->x.scale.end   = right;

    // numbers grow up the picture, names go down it
    _axes->y.scale.start =
        (_axes->y.scale.kind == D_SCALE2D_BAND) ? top : _axes->plot.y1;
    _axes->y.scale.end   =
        (_axes->y.scale.kind == D_SCALE2D_BAND) ? _axes->plot.y1 : top;

    return;
}


//==============================================================================
// 3.  DRAWING THEM
//==============================================================================

/**
 * @brief Draws a line across the plot at a place of an axis.
 *
 * @param[in]     _axes   the axes.
 * @param[in]     _up     whether it goes up the picture.
 * @param[in]     _place  where.
 * @param[in,out] _scene  the scene.
 * @return the line.
 */
static
struct dj_scene2d_item*
d_internal_axis2d_line(
    const struct dj_axes2d* _axes,
    bool                    _up,
    double                  _place,
    struct dj_scene2d*      _scene
)
{
    const struct dj_rect2d plot = _axes->plot;

    return (_up) ? d_scene2d_line(_scene,
                                  plot.x0,
                                  _place,
                                  plot.x1,
                                  _place) : d_scene2d_line(_scene,
                                                           _place,
                                                           plot.y0,
                                                           _place,
                                                           plot.y1);
}

/**
 * @brief Draws the lines at the numbers of an axis that has them.
 *
 * @param[in]     _axis   the axis.
 * @param[in]     _axes   the axes it is one of.
 * @param[in]     _up     whether it goes up the picture.
 * @param[in,out] _scene  the scene.
 */
static
void
d_internal_axis2d_ruled(
    const struct dj_axis2d* _axis,
    const struct dj_axes2d* _axes,
    bool                    _up,
    struct dj_scene2d*      _scene
)
{
    for (uint32_t at = 0u; ( (_axis->ruled) &&
                             (at < d_internal_axis2d_count(_axis)) ); ++at)
    {
        const double            value = d_internal_axis2d_value(_axis,
                                                                at);
        const double            place = floor(d_scale2d_place(&_axis->scale,
                                                              value)) + 0.5;
        struct dj_scene2d_item* line  = d_internal_axis2d_line(_axes,
                                                               _up,
                                                               place,
                                                               _scene);

        line->stroke = d_scene2d_stroke_of(_axes->look.grid,
                                           1.0);
        line->role   = _axes->look.roles.grid;
    }

    return;
}

/*
d_axes2d_draw_behind
  Those that go across first.
*/
void
d_axes2d_draw_behind(
    const struct dj_axes2d* _axes,
    struct dj_scene2d*      _scene
)
{
    d_internal_axis2d_ruled(&_axes->y,
                            _axes,
                            true,
                            _scene);
    d_internal_axis2d_ruled(&_axes->x,
                            _axes,
                            false,
                            _scene);

    return;
}

/**
 * @brief Draws the line marks stand on: where nothing is, or at the edge; or
 *        where a program that has its own ticks has said.
 *
 * @param[in]     _axis   the axis the numbers stand along.
 * @param[in]     _axes   the axes it is one of.
 * @param[in]     _up     whether it goes up the picture.
 * @param[in,out] _scene  the scene.
 */
static
void
d_internal_axis2d_ground(
    const struct dj_axis2d* _axis,
    const struct dj_axes2d* _axes,
    bool                    _up,
    struct dj_scene2d*      _scene
)
{
    const bool              inside =
        ( (_axis->scale.kind == D_SCALE2D_LINEAR)  &&
          (_axis->scale.from <= 0.0)               &&
          (_axis->scale.to >= 0.0) );
    const double            value  = (_axis->ticks)
                                     ? _axis->ground
                                     : (inside)
                                     ? 0.0
                                     : _axis->scale.from;
    const double            place  = floor(d_scale2d_place(&_axis->scale,
                                                           value)) + 0.5;

    if (isnan(value))
    {
        return;
    }

    struct dj_scene2d_item* line = d_internal_axis2d_line(_axes,
                                                          _up,
                                                          place,
                                                          _scene);

    line->stroke = d_scene2d_stroke_of(_axes->look.axis,
                                       1.0);
    line->role   = _axes->look.roles.axis;

    return;
}

/**
 * @brief Writes a word of an axis.
 *
 * @param[in]     _axes    the axes.
 * @param[in]     _x       where its anchor is.
 * @param[in]     _y       its baseline.
 * @param[in]     _text    the word.
 * @param[in]     _size    its length.
 * @param[in]     _anchor  which end of it is there.
 * @param[in]     _width   how wide it may be.
 * @param[in,out] _scene   the scene.
 */
static
void
d_internal_axis2d_word(
    const struct dj_axes2d* _axes,
    double                  _x,
    double                  _y,
    const char*             _text,
    size_t                  _size,
    enum dj_scene2d_anchor  _anchor,
    double                  _width,
    struct dj_scene2d*      _scene
)
{
    struct dj_scene2d_item* word = d_scene2d_text_within(_scene,
                                                         _x,
                                                         _y,
                                                         _text,
                                                         _size,
                                                         _axes->look.text,
                                                         400,
                                                         _anchor,
                                                         _width);

    word->fill = _axes->look.quiet;
    word->role = _axes->look.roles.tick;

    return;
}

/**
 * @brief Writes a name in two lines.
 *
 * @param[in]     _axes   the axes.
 * @param[in]     _x      their middle.
 * @param[in]     _y      the baseline of the first.
 * @param[in]     _name   the name.
 * @param[in,out] _scene  the scene.
 */
static
void
d_internal_axis2d_two(
    const struct dj_axes2d* _axes,
    double                  _x,
    double                  _y,
    const char*             _name,
    struct dj_scene2d*      _scene
)
{
    const double text  = _axes->look.text;
    const size_t size  = strlen(_name);
    double       wide  = 0.0;
    const size_t first = d_text2d_break(_name,
                                        size,
                                        text,
                                        400,
                                        &wide);

    d_internal_axis2d_word(_axes,
                           _x,
                           _y,
                           _name,
                           first,
                           D_SCENE2D_ANCHOR_MIDDLE,
                           HUGE_VAL,
                           _scene);

    if (first < size)
    {
        d_internal_axis2d_word(_axes,
                               _x,
                               _y + (text * 1.25),
                               _name + first + 1u,
                               (size - first) - 1u,
                               D_SCENE2D_ANCHOR_MIDDLE,
                               HUGE_VAL,
                               _scene);
    }

    return;
}

/**
 * @brief Writes the names of a band under a plot.
 *
 * @param[in]     _axes   the axes.
 * @param[in]     _y      the baseline of the first line under it.
 * @param[in,out] _scene  the scene.
 */
static
void
d_internal_axis2d_band(
    const struct dj_axes2d* _axes,
    double                  _y,
    struct dj_scene2d*      _scene
)
{
    const struct dj_axis2d* axis  = &_axes->x;
    const struct dj_rect2d  whole = _axes->whole;
    const double            text  = _axes->look.text;
    const double            room  = d_scale2d_room(&axis->scale);
    double                  end   = -HUGE_VAL;

    for (uint32_t at = 0u; at < axis->scale.count; at += axis->every)
    {
        const double x    = d_scale2d_place(&axis->scale,
                                            (double)at);
        const char*  name = axis->names[at];

        if (axis->slanted)
        {
            const double            there =
                (x - whole.x0 - (text * SLANT_PAST)) / SLANT_COS;
            struct dj_scene2d_item* group = d_scene2d_begin(
                _scene,
                0u,
                x + (text * 0.3),
                _axes->plot.y1 + BESIDE + (text * 0.6));

            d_scene2d_transform(_scene,
                                group,
                                d_affine2d_make_rotate(-SLANT));
            d_internal_axis2d_word(_axes,
                                   0.0,
                                   0.0,
                                   name,
                                   strlen(name),
                                   D_SCENE2D_ANCHOR_END,
                                   fmin(NAME_MOST,
                                        there),
                                   _scene);
            d_scene2d_end(_scene);
        }
        else if (axis->folded)
        {
            d_internal_axis2d_two(_axes,
                                  x,
                                  _y,
                                  name,
                                  _scene);
        }
        else
        {
            const double most   =
                fmin(whole.x1 - whole.x0,
                     fmax(24.0,
                          (room * (double)axis->every) - 4.0));
            const double half   = fmin(most,
                                       d_text2d_width(name,
                                                      strlen(name),
                                                      text,
                                                      400)) / 2.0;
            const double middle = fmax(whole.x0 + half,
                                       fmin(whole.x1 - half,
                                            x));

            // one at an end stands in from it, and is left out where it would
            // run into the one before it
            if ((middle - half) >= (end + 2.0))
            {
                d_internal_axis2d_word(_axes,
                                       middle,
                                       _y,
                                       name,
                                       strlen(name),
                                       D_SCENE2D_ANCHOR_MIDDLE,
                                       most,
                                       _scene);
                end = middle + half;
            }
        }
    }

    return;
}

/**
 * @brief Writes what is under a plot.
 *
 * @param[in]     _axes   the axes.
 * @param[in,out] _scene  the scene.
 */
static
void
d_internal_axis2d_across(
    const struct dj_axes2d* _axes,
    struct dj_scene2d*      _scene
)
{
    const struct dj_axis2d* axis = &_axes->x;
    const double            text = _axes->look.text;
    const double            y    = _axes->plot.y1 + text + (BESIDE * 0.75);

    if (axis->scale.kind == D_SCALE2D_BAND)
    {
        d_internal_axis2d_band(_axes,
                               y,
                               _scene);

        return;
    }

    for (uint32_t at = 0u; at < d_internal_axis2d_count(axis); ++at)
    {
        char         shown[D_NUMBER_TEXT_MAX];  // filled before it is read
        const size_t size = d_axis2d_write(axis,
                                           at,
                                           _axes,
                                           shown);

        if (d_internal_axis2d_writes(axis,
                                     at))
        {
            d_internal_axis2d_word(_axes,
                                   d_scale2d_place(&axis->scale,
                                                   d_internal_axis2d_value(axis,
                                                                           at)),
                                   y,
                                   shown,
                                   size,
                                   D_SCENE2D_ANCHOR_MIDDLE,
                                   HUGE_VAL,
                                   _scene);
        }
    }

    if (axis->label[0] != 0)
    {
        d_internal_axis2d_word(_axes,
                               _axes->plot.x1,
                               y + text + 6.0,
                               axis->label,
                               strlen(axis->label),
                               D_SCENE2D_ANCHOR_END,
                               _axes->plot.x1 - _axes->plot.x0,
                               _scene);
    }

    return;
}

/**
 * @brief Writes what is left of a plot, and over it.
 *
 * @param[in]     _axes   the axes.
 * @param[in,out] _scene  the scene.
 */
static
void
d_internal_axis2d_upward(
    const struct dj_axes2d* _axes,
    struct dj_scene2d*      _scene
)
{
    const struct dj_axis2d* axis  = &_axes->y;
    const double            text  = _axes->look.text;
    const double            x     = _axes->plot.x0 - BESIDE;
    const bool              band  = (axis->scale.kind == D_SCALE2D_BAND);
    const uint32_t          every = (band) ? (uint32_t)fmax(
        1.0,
        ceil((text * 1.2) / d_scale2d_room(&axis->scale))) : 1u;

    for (uint32_t at = 0u; at < d_internal_axis2d_count(axis); at += every)
    {
        char         shown[D_NUMBER_TEXT_MAX];  // filled before it is read
        const size_t size = (band) ? 0u : d_axis2d_write(axis,
                                                         at,
                                                         _axes,
                                                         shown);
        const char*  word = (band) ? axis->names[at] : shown;
        const double y    =
            d_scale2d_place(&axis->scale,
                            d_internal_axis2d_value(axis,
                                                    at)) + (text * 0.35);

        d_internal_axis2d_word(_axes,
                               x,
                               y,
                               word,
                               (band) ? strlen(word) : size,
                               D_SCENE2D_ANCHOR_END,
                               x - _axes->whole.x0 + 1.0,
                               _scene);
    }

    if (axis->label[0] != 0)
    {
        d_internal_axis2d_word(_axes,
                               _axes->whole.x0,
                               _axes->plot.y0 - 13.0,
                               axis->label,
                               strlen(axis->label),
                               D_SCENE2D_ANCHOR_START,
                               _axes->whole.x1 - _axes->whole.x0,
                               _scene);
    }

    return;
}

/*
d_axes2d_draw_before
  The scale that is of numbers has the line.
*/
void
d_axes2d_draw_before(
    const struct dj_axes2d* _axes,
    struct dj_scene2d*      _scene
)
{
    const bool              up      = (_axes->y.scale.kind != D_SCALE2D_BAND);
    const struct dj_axis2d* numbers = (up) ? &_axes->y : &_axes->x;

    // two rows of names have nothing that stands on a line
    if (numbers->scale.kind != D_SCALE2D_BAND)
    {
        d_internal_axis2d_ground(numbers,
                                 _axes,
                                 up,
                                 _scene);
    }

    d_scene2d_begin(_scene,
                    _axes->x.ref,
                    0.0,
                    0.0)->role = _axes->look.roles.axis;

    if (_axes->x.shown)
    {
        d_internal_axis2d_across(_axes,
                                 _scene);
    }

    d_scene2d_end(_scene);
    d_scene2d_begin(_scene,
                    _axes->y.ref,
                    0.0,
                    0.0)->role = _axes->look.roles.axis;

    if (_axes->y.shown)
    {
        d_internal_axis2d_upward(_axes,
                                 _scene);
    }

    d_scene2d_end(_scene);

    return;
}

/*
d_axes2d_draw_rule
  A dashed line, a box and a word.
*/
void
d_axes2d_draw_rule(
    const struct dj_axes2d* _axes,
    bool                    _up,
    double                  _value,
    const char*             _text,
    size_t                  _size,
    uint32_t                _ref,
    struct dj_scene2d*      _scene
)
{
    static const double      DASHES[2] = { 6.0, 4.0 };
    const struct dj_rect2d   plot      = _axes->plot;
    const double             em        = _axes->look.text;
    const double             place     = d_scale2d_place(
        (_up) ? &_axes->y.scale : &_axes->x.scale,
        _value);
    const double             wide      = d_text2d_width(_text,
                                                        _size,
                                                        em,
                                                        400);
    const double             x         = (_up) ? (plot.x1 - 2.0) : fmin(
        place + 5.0 + wide,
        plot.x1);
    const double             y         = (_up) ? (place - 5.0) : (plot.y0 + em);
    struct dj_scene2d_stroke stroke    = d_scene2d_stroke_of(_axes->look.quiet,
                                                             1.5);

    d_scene2d_dash(_scene,
                   &stroke,
                   DASHES,
                   2u);

    struct dj_scene2d_item* line = d_internal_axis2d_line(_axes,
                                                          _up,
                                                          place,
                                                          _scene);

    line->stroke = stroke;
    line->role   = _axes->look.roles.rule;
    line->ref    = _ref;

    struct dj_scene2d_item* paper = d_scene2d_rect(_scene,
                                                   x - wide - 3.0,
                                                   y - (em * 0.86),
                                                   wide + 6.0,
                                                   em + 2.0,
                                                   3.0);

    paper->fill    = _axes->look.paper;
    paper->opacity = 0.8;

    struct dj_scene2d_item* word = d_scene2d_text(_scene,
                                                  x,
                                                  y,
                                                  _text,
                                                  _size,
                                                  em,
                                                  400,
                                                  D_SCENE2D_ANCHOR_END);

    word->fill = _axes->look.quiet;
    word->role = _axes->look.roles.label;

    return;
}
