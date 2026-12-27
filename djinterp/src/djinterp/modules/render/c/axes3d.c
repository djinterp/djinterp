/*******************************************************************************
* djinterp [render]                                                     axes3d.c
*
*   Lines of a floor and two walls, and words along three sides (axes3d.h).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/render/c/axes3d.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/render/c/axes3d.h"  // its header
// std
#include <math.h>    // ceil, fabs, fmax, fmin, hypot
#include <stddef.h>  // size_t, NULL
#include <string.h>  // strlen
// djinterp
#include "../../../../../inc/djinterp/modules/render/c/text2d.h"  // d_text2d_width


//==============================================================================
// 1.  AN AXIS
//==============================================================================

/*
d_axis3d_numbers
  With no label.
*/
struct dj_axis3d
d_axis3d_numbers(
    struct dj_scale2d _scale
)
{
    struct dj_axis3d axis;  // filled before it is read

    axis.scale  = _scale;
    axis.format = d_number_text_plain();
    axis.label  = "";
    axis.name   = NULL;
    axis.state  = NULL;
    axis.count  = 0u;

    return axis;
}

/**
 * @brief A name of a row of them.
 *
 * @param[in]  _state  the names.
 * @param[in]  _at     which.
 * @param[out] _room   which is not needed.
 * @return it.
 */
static
const char*
d_internal_axis3d_name(
    const void* _state,
    uint32_t    _at,
    char        _room[D_NUMBER_TEXT_MAX]
)
{
    const char* const* names = (const char* const*)_state;

    (void)_room;

    return names[_at];
}

/*
d_axis3d_names
  Its scale is of their numbers.
*/
struct dj_axis3d
d_axis3d_names(
    const char* const* _names,
    uint32_t           _count
)
{
    struct dj_axis3d axis = d_axis3d_numbers(d_scale2d_linear(0.0,
                                                              1.0,
                                                              1u,
                                                              false));

    axis.scale.to = (_count > 1u) ? (double)(_count - 1u) : 1.0;
    axis.name     = &d_internal_axis3d_name;
    axis.state    = (const void*)_names;
    axis.count    = _count;

    return axis;
}

/*
d_axis3d_over
  A scale over them.
*/
struct dj_axis3d
d_axis3d_over(
    double   _least,
    double   _most,
    uint32_t _ticks,
    bool     _whole,
    bool     _held
)
{
    struct dj_scale2d scale = d_scale2d_linear(_least,
                                               _most,
                                               _ticks,
                                               false);

    if (_whole)
    {
        d_scale2d_whole(&scale);
    }

    if (_held)
    {
        d_scale2d_hold(&scale,
                       _least,
                       _most);
    }

    return d_axis3d_numbers(scale);
}

/*
d_axis3d_text
  A name, or a number with as many decimals as they all need.
*/
const char*
d_axis3d_text(
    const struct dj_axis3d* _axis,
    uint32_t                _at,
    char                    _room[D_NUMBER_TEXT_MAX]
)
{
    struct dj_number_text how = _axis->format;

    if (_axis->name)
    {
        return _axis->name(_axis->state,
                           _at,
                           _room);
    }

    how.unit      = "";
    how.trim      = false;
    how.precision = _axis->scale.precision;
    (void)d_number_text_write(&how,
                              d_scale2d_tick(&_axis->scale,
                                             _at),
                              _room);

    return _room;
}


//==============================================================================
// 2.  ABOUT A SPACE
//==============================================================================

// dj_internal_axes3d
//   struct: what the axes are drawn with.
struct dj_internal_axes3d
{
    const struct dj_look2d*  look;
    const struct dj_stage3d* stage;
    struct dj_point2d        corner;  // where the stage's picture is
    struct dj_labels2d*      labels;
    struct dj_scene2d*       scene;
};

/**
 * @brief Where a point of a space is in the scene.
 *
 * @param[in] _on     what it is drawn with.
 * @param[in] _point  the point.
 * @return it.
 */
static
struct dj_point2d
d_internal_axes3d_place(
    const struct dj_internal_axes3d* _on,
    struct dj_vec3d                  _point
)
{
    struct dj_point2d place = d_stage3d_place(_on->stage,
                                              _point);

    place.x += _on->corner.x;
    place.y += _on->corner.y;

    return place;
}

/**
 * @brief Draws a line of the floor or of a wall.
 *
 * @param[in] _on      what it is drawn with.
 * @param[in] _a       where it begins.
 * @param[in] _b       where it ends.
 * @param[in] _strong  whether it is an axis.
 */
static
void
d_internal_axes3d_line(
    const struct dj_internal_axes3d* _on,
    struct dj_vec3d                  _a,
    struct dj_vec3d                  _b,
    bool                             _strong
)
{
    const struct dj_point2d a    = d_internal_axes3d_place(_on,
                                                           _a);
    const struct dj_point2d b    = d_internal_axes3d_place(_on,
                                                           _b);
    struct dj_scene2d_item* line = d_scene2d_line(_on->scene,
                                                  a.x,
                                                  a.y,
                                                  b.x,
                                                  b.y);

    line->stroke = d_scene2d_stroke_of(
                       (_strong) ? _on->look->axis : _on->look->grid,
                       1.0);
    line->role   = _on->look->roles.grid;

    return;
}

/**
 * @brief Writes a word beside a side of a space, where there is room.
 *
 * @param[in] _on      what it is drawn with.
 * @param[in] _anchor  which end of it is at _at.
 * @param[in] _at      where the middle of its height is.
 * @param[in] _text    the word, terminated.
 */
static
void
d_internal_axes3d_word(
    const struct dj_internal_axes3d* _on,
    enum dj_scene2d_anchor           _anchor,
    struct dj_point2d                _at,
    const char*                      _text
)
{
    const size_t           size = strlen(_text);
    const double           em   = _on->look->text;
    const double           wide = d_text2d_width(_text,
                                                 size,
                                                 em,
                                                 400);
    const double           from =
        (_anchor == D_SCENE2D_ANCHOR_START)
        ? _at.x
        : (_anchor == D_SCENE2D_ANCHOR_END)
        ? (_at.x - wide)
        : (_at.x - (wide / 2.0));
    const struct dj_rect2d box  = d_rect2d_make(from,
                                                _at.y - (em * 0.5),
                                                wide,
                                                em);

    if (d_labels2d_try(_on->labels,
                       box,
                       0.0))
    {
        struct dj_scene2d_item* text = d_scene2d_text(_on->scene,
                                                      _at.x,
                                                      _at.y + (em * 0.35),
                                                      _text,
                                                      size,
                                                      em,
                                                      400,
                                                      _anchor);

        text->fill = _on->look->quiet;
        text->role = _on->look->roles.tick;
    }

    return;
}

/**
 * @brief How many of the things an axis says are passed over for those that are
 *        written to be clear of one another.
 *
 * @param[in] _axis  the axis.
 * @param[in] _wide  how wide the widest of them is.
 * @param[in] _em    how high one is.
 * @param[in] _way   from one end of its side to the other.
 * @return 1 for none.
 */
static
uint32_t
d_internal_axes3d_every(
    const struct dj_axis3d* _axis,
    double                  _wide,
    double                  _em,
    struct dj_point2d       _way
)
{
    const double steps = fmax(1.0,
                              (double)d_axis3d_count(_axis) - 1.0);

    // two words are clear of each other side by side, or one over the other:
    // whichever comes first along a side that slants
    const double beside = ceil((_wide + 6.0) * steps / fmax(1.0,
                                                            fabs(_way.x)));
    const double over   = ceil(_em * 1.2 * steps / fmax(1.0,
                                                        fabs(_way.y)));

    return (uint32_t)fmax(1.0,
                          fmin(fmin(beside,
                                    over),
                               steps + 1.0));
}

/**
 * @brief Writes what an axis says along a side of a space, as much of it as
 *        there is room for.
 *
 * @param[in] _on      what it is drawn with.
 * @param[in] _axis    the axis.
 * @param[in] _from    where its side begins.
 * @param[in] _to      where it ends.
 * @param[in] _middle  what its words are away from.
 */
static
void
d_internal_axes3d_side(
    const struct dj_internal_axes3d* _on,
    const struct dj_axis3d*          _axis,
    struct dj_vec3d                  _from,
    struct dj_vec3d                  _to,
    struct dj_vec3d                  _middle
)
{
    const struct dj_point2d      a                       =
        d_internal_axes3d_place(_on,
                                _from);
    const struct dj_point2d      b                       =
        d_internal_axes3d_place(_on,
                                _to);
    const struct dj_point2d      c                       =
        d_internal_axes3d_place(_on,
                                _middle);
    const struct dj_point2d      half =
        { (a.x + b.x) * 0.5, (a.y + b.y) * 0.5 };
    const struct dj_point2d      along =
        { b.x - a.x, b.y - a.y };
    const double                 away                    = hypot(half.x - c.x,
                                                                 half.y - c.y);
    const double                 x                       =
        (away > 1.0) ? ((half.x - c.x) * (1.0 / away)) : 0.0;
    const double                 y                       =
        (away > 1.0) ? ((half.y - c.y) * (1.0 / away)) : 1.0;
    const enum dj_scene2d_anchor anchor                  =
        (x > 0.35)
        ? D_SCENE2D_ANCHOR_START
        : (x < -0.35)
        ? D_SCENE2D_ANCHOR_END
        : D_SCENE2D_ANCHOR_MIDDLE;
    const double                 em                      = _on->look->text;
    char                         room[D_NUMBER_TEXT_MAX] = "";
    double                       wide                    = 0.0;

    for (uint32_t at = 0u; at < d_axis3d_count(_axis); ++at)
    {
        const char* text = d_axis3d_text(_axis,
                                         at,
                                         room);

        wide = fmax(wide,
                    d_text2d_width(text,
                                   strlen(text),
                                   em,
                                   400));
    }

    const uint32_t every = d_internal_axes3d_every(_axis,
                                                   wide,
                                                   em,
                                                   along);

    for (uint32_t at = 0u; at < d_axis3d_count(_axis); at += every)
    {
        const struct dj_vec3d point = d_vec3d_add(_from,
                                                  d_vec3d_scale(d_vec3d_sub(
                                                                    _to,
                                                                    _from),
                                                                d_axis3d_place(
                                                                    _axis,
                                                                    at)));
        struct dj_point2d     place = d_internal_axes3d_place(_on,
                                                              point);

        place.x += x * 12.0;
        place.y += y * 12.0;
        d_internal_axes3d_word(_on,
                               anchor,
                               place,
                               d_axis3d_text(_axis,
                                             at,
                                             room));
    }

    if (_axis->label[0] != 0)
    {
        const double            past  =
            24.0 + ((anchor == D_SCENE2D_ANCHOR_MIDDLE) ? 4.0 : wide);
        const struct dj_point2d place =
            { half.x + (x * past), half.y + (y * past) };

        d_internal_axes3d_word(_on,
                               anchor,
                               place,
                               _axis->label);
    }

    return;
}

/**
 * @brief Draws the lines of the floor and of the two walls the reader looks at
 *        from within.
 *
 * @param[in] _on    what it is drawn with.
 * @param[in] _axes  what runs along, up and nearer.
 * @param[in] _low   the low corner of the space.
 * @param[in] _high  its high corner.
 */
static
void
d_internal_axes3d_walls(
    const struct dj_internal_axes3d* _on,
    const struct dj_axis3d           _axes[3],
    struct dj_vec3d                  _low,
    struct dj_vec3d                  _high
)
{
    const struct dj_vec3d to   = d_stage3d_toward(_on->stage);
    const struct dj_vec3d size = d_vec3d_sub(_high,
                                             _low);
    const double          back = (to.z > 0.0) ? _low.z : _high.z;
    const double          far  = (to.x > 0.0) ? _low.x : _high.x;

    for (uint32_t at = 0u; at < d_axis3d_count(&_axes[0]); ++at)
    {
        const double x = _low.x + (size.x * d_axis3d_place(&_axes[0],
                                                           at));

        d_internal_axes3d_line(_on,
                               d_vec3d_make(x,
                                            _low.y,
                                            _low.z),
                               d_vec3d_make(x,
                                            _low.y,
                                            _high.z),
                               false);
        d_internal_axes3d_line(_on,
                               d_vec3d_make(x,
                                            _low.y,
                                            back),
                               d_vec3d_make(x,
                                            _high.y,
                                            back),
                               false);
    }

    for (uint32_t at = 0u; at < d_axis3d_count(&_axes[2]); ++at)
    {
        const double z = _low.z + (size.z * d_axis3d_place(&_axes[2],
                                                           at));

        d_internal_axes3d_line(_on,
                               d_vec3d_make(_low.x,
                                            _low.y,
                                            z),
                               d_vec3d_make(_high.x,
                                            _low.y,
                                            z),
                               false);
        d_internal_axes3d_line(_on,
                               d_vec3d_make(far,
                                            _low.y,
                                            z),
                               d_vec3d_make(far,
                                            _high.y,
                                            z),
                               false);
    }

    for (uint32_t at = 0u; at < d_axis3d_count(&_axes[1]); ++at)
    {
        const double y = _low.y + (size.y * d_axis3d_place(&_axes[1],
                                                           at));

        d_internal_axes3d_line(_on,
                               d_vec3d_make(_low.x,
                                            y,
                                            back),
                               d_vec3d_make(_high.x,
                                            y,
                                            back),
                               (at == 0u));
        d_internal_axes3d_line(_on,
                               d_vec3d_make(far,
                                            y,
                                            _low.z),
                               d_vec3d_make(far,
                                            y,
                                            _high.z),
                               (at == 0u));
    }

    return;
}

/*
d_axes3d_draw
  The walls, the two sides that are nearest, and their words.
*/
void
d_axes3d_draw(
    const struct dj_axis3d   _axes[3],
    const struct dj_look2d*  _look,
    const struct dj_stage3d* _stage,
    struct dj_point2d        _corner,
    struct dj_vec3d          _low,
    struct dj_vec3d          _high,
    struct dj_labels2d*      _labels,
    struct dj_scene2d*       _scene
)
{
    const struct dj_internal_axes3d on =
        { _look, _stage, _corner, _labels, _scene };
    const struct dj_vec3d           to     = d_stage3d_toward(_stage);
    const double                    front  = (to.z > 0.0) ? _high.z : _low.z;
    const double                    back   = (to.z > 0.0) ? _low.z : _high.z;
    const double                    nigh   = (to.x > 0.0) ? _high.x : _low.x;
    const double                    far    = (to.x > 0.0) ? _low.x : _high.x;
    const struct dj_vec3d           middle = d_vec3d_scale(d_vec3d_add(_low,
                                                                       _high),
                                                           0.5);
    const struct dj_vec3d           ground = d_vec3d_make(middle.x,
                                                          _low.y,
                                                          middle.z);

    d_internal_axes3d_walls(&on,
                            _axes,
                            _low,
                            _high);
    d_internal_axes3d_line(&on,
                           d_vec3d_make(_low.x,
                                        _low.y,
                                        front),
                           d_vec3d_make(_high.x,
                                        _low.y,
                                        front),
                           true);
    d_internal_axes3d_line(&on,
                           d_vec3d_make(nigh,
                                        _low.y,
                                        _low.z),
                           d_vec3d_make(nigh,
                                        _low.y,
                                        _high.z),
                           true);
    d_internal_axes3d_side(&on,
                           &_axes[0],
                           d_vec3d_make(_low.x,
                                        _low.y,
                                        front),
                           d_vec3d_make(_high.x,
                                        _low.y,
                                        front),
                           ground);
    d_internal_axes3d_side(&on,
                           &_axes[2],
                           d_vec3d_make(nigh,
                                        _low.y,
                                        _low.z),
                           d_vec3d_make(nigh,
                                        _low.y,
                                        _high.z),
                           ground);

    // the numbers that go up are at whichever side of it is left
    const struct dj_vec3d one   = d_vec3d_make(far,
                                               _low.y,
                                               front);
    const struct dj_vec3d other = d_vec3d_make(nigh,
                                               _low.y,
                                               back);
    const bool            left  = (d_stage3d_place(_stage,
                                                   one).x < d_stage3d_place(
                                                                _stage,
                                                                other).x);
    const struct dj_vec3d foot  = (left) ? one : other;

    d_internal_axes3d_side(&on,
                           &_axes[1],
                           foot,
                           d_vec3d_make(foot.x,
                                        _high.y,
                                        foot.z),
                           middle);

    return;
}
