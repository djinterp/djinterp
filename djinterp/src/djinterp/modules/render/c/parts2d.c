/*******************************************************************************
* djinterp [render]                                                    parts2d.c
*
*   A whole in its parts, and the list of them (parts2d.h).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/render/c/parts2d.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/render/c/parts2d.h"  // its header
// std
#include <math.h>     // fmax, fmin
#include <stdbool.h>  // bool
#include <stdlib.h>   // qsort
#include <string.h>   // strlen
// djinterp
#include "../../../../../inc/djinterp/modules/render/c/affine2d.h"  // dj_point2d
#include "../../../../../inc/djinterp/modules/render/c/look2d.h"  // d_look2d_series
#include "../../../../../inc/djinterp/modules/render/c/path2d.h"  // dj_path2d
#include "../../../../../inc/djinterp/modules/render/c/path2d_shapes.h"  // d_path2d_add_sector
#include "../../../../../inc/djinterp/modules/render/c/text2d.h"  // d_text2d_width


//==============================================================================
// 1.  PARTS
//==============================================================================

// TURN, GAP, LEAST, THICK, BAR_HEIGHT, LINE_APART, MOST_OF_ALL
//   constants: a whole turn; the paper between two parts; how wide the least
// part of a bar is; how much of its radius a ring is; how high the bar is; the
// room of a line of the list; and more parts than there may be.
#define TURN        6.28318530717958647692
#define GAP         2.0
#define LEAST       1.0
#define THICK       0.34
#define BAR_HEIGHT  28.0
#define LINE_APART  22.0
#define MOST_OF_ALL 24u

/**
 * @brief Which of two parts comes first: the larger.
 *
 * @param[in] _a  one.
 * @param[in] _b  the other.
 * @return less than 0, or more.
 */
static
int
d_internal_parts2d_compare(
    const void* _a,
    const void* _b
)
{
    const struct dj_parts2d_part* a = (const struct dj_parts2d_part*)_a;
    const struct dj_parts2d_part* b = (const struct dj_parts2d_part*)_b;

    return (a->value > b->value)
           ? -1
           : (a->value < b->value)
           ? 1
           : (a->at < b->at)
           ? -1
           : 1;
}

/**
 * @brief Puts what is past the most there may be together, as the rest.
 *
 * @param[in,out] _parts  the parts, in their order.
 * @param[in]     _most   how many there may be.
 */
static
void
d_internal_parts2d_fold(
    struct dj_parts2d* _parts,
    uint32_t           _most
)
{
    if (_parts->count <= _most)
    {
        return;
    }

    struct dj_parts2d_part* rest  = &_parts->parts[_most - 1u];
    double                  value = 0.0;

    for (uint32_t at = _most - 1u; at < _parts->count; ++at)
    {
        value += _parts->parts[at].value;
    }

    rest->label   = _parts->how.rest;
    rest->value   = value;
    rest->paint   = _parts->chart->axes.look.other;
    rest->ref     = _parts->how.rest_ref;
    rest->at      = UINT32_MAX;
    rest->many    = (_parts->count - _most) + 1u;
    _parts->count = _most;

    return;
}

/*
d_parts2d_lay
  In the rows themselves.
*/
void
d_parts2d_lay(
    struct dj_parts2d*               _out,
    const struct dj_chart2d*         _chart,
    struct dj_parts2d_part*          _parts,
    uint32_t                         _count,
    const struct dj_parts2d_options* _options
)
{
    const struct dj_look2d* look = &_chart->axes.look;

    if (_options)
    {
        _out->how = *_options;
    }
    else
    {
        d_parts2d_options_init(&_out->how);
    }

    _out->chart = _chart;
    _out->parts = _parts;
    _out->count = 0u;
    _out->all   = 0.0;

    for (uint32_t at = 0u; at < _count; ++at)
    {
        if (_parts[at].value > 0.0)
        {
            _parts[_out->count]      = _parts[at];
            _parts[_out->count].at   = at;
            _parts[_out->count].many = 1u;
            _out->all               += _parts[at].value;
            _out->count             += 1u;
        }
    }

    if (_out->how.sorted)
    {
        qsort(_parts,
              _out->count,
              sizeof(struct dj_parts2d_part),
              &d_internal_parts2d_compare);
    }

    for (uint32_t at = 0u; at < _out->count; ++at)
    {
        // a hue goes with the thing, until there are more things than hues
        const uint32_t hue = (_count > D_PALETTE2D_SERIES) ? at : _parts[at].at;
        const bool     own = (_parts[at].paint.kind != D_SCENE2D_PAINT_NONE);

        _parts[at].paint = (own) ? _parts[at].paint : d_look2d_series(look,
                                                                      hue);
    }

    d_internal_parts2d_fold(
        _out,
        (_out->how.most < 2u)
                            ? 2u
                            : (_out->how.most > MOST_OF_ALL)
                            ? MOST_OF_ALL
                            : _out->how.most);

    return;
}

/*
d_parts2d_write_share
  Without a decimal, but for what is less than one.
*/
size_t
d_parts2d_write_share(
    const struct dj_parts2d* _parts,
    double                   _value,
    char                     _out[D_NUMBER_TEXT_MAX]
)
{
    const double          share  =
        (_parts->all > 0.0) ? (_value / _parts->all * 100.0) : 0.0;
    struct dj_number_text format = _parts->chart->out.format;

    // what is there is never none of it
    format.precision = ( (share > 0.0) &&
                         (share < 1.0) ) ? 1 : 0;
    format.trim      = false;

    return d_number_text_write_in(&format,
                                  share,
                                  1.0,
                                  "%",
                                  _out);
}


//==============================================================================
// 2.  DRAWING THEM
//==============================================================================

/**
 * @brief Draws a part of a ring or of a pie.
 *
 * @param[in]     _parts   the parts.
 * @param[in]     _part    the part.
 * @param[in]     _at      the middle.
 * @param[in]     _radius  how far out it goes.
 * @param[in]     _inner   how far out it begins; 0 for a pie.
 * @param[in]     _from    where it begins, clockwise from the right.
 * @param[in,out] _scene   the scene.
 */
static
void
d_internal_parts2d_turn(
    const struct dj_parts2d*      _parts,
    const struct dj_parts2d_part* _part,
    struct dj_point2d             _at,
    double                        _radius,
    double                        _inner,
    double                        _from,
    struct dj_scene2d*            _scene
)
{
    const struct dj_look2d* look    = &_parts->chart->axes.look;
    const double            by      = _part->value / _parts->all * TURN;
    const bool              several = (_parts->count > 1u);
    struct dj_path2d        path;  // filled before it is read

    d_path2d_init(&path);
    d_path2d_add_sector(&path,
                        _at.x,
                        _at.y,
                        _radius,
                        _inner,
                        _from,
                        by,
                        (several) ? GAP : 0.0);

    struct dj_scene2d_item* item = d_scene2d_path(_scene,
                                                  &path);

    item->fill = _part->paint;
    item->role = look->roles.mark;
    item->ref  = _part->ref;
    item->hit  = (_part->ref != 0u);

    if ( (_inner <= 0.0) &&
         (several) )
    {
        item->stroke = d_scene2d_stroke_of(look->paper,
                                           GAP / 2.0);
    }

    d_path2d_release(&path);

    return;
}

/**
 * @brief Writes the whole in the middle of its ring.
 *
 * @param[in]     _parts  the parts.
 * @param[in]     _at     the middle.
 * @param[in]     _inner  how much room there is about it.
 * @param[in,out] _scene  the scene.
 */
static
void
d_internal_parts2d_middle(
    const struct dj_parts2d* _parts,
    struct dj_point2d        _at,
    double                   _inner,
    struct dj_scene2d*       _scene
)
{
    const struct dj_chart2d* chart  = _parts->chart;
    const struct dj_look2d*  look   = &chart->axes.look;
    const char*              unit   = chart->out.format.unit;
    const char*              word   = (unit[0] != 0) ? unit : chart->out.label;
    // filled before it is read
    char                     number[D_NUMBER_TEXT_MAX];
    const size_t             size   = d_chart2d_write(chart,
                                                      &chart->out.format,
                                                      _parts->all,
                                                      number);
    const double             wide   = _inner * 1.5;
    double                   em     = fmin(32.0,
                                           _inner * 0.56);
    const double             needed = d_text2d_width(number,
                                                     size,
                                                     em,
                                                     600);

    em *= (needed > wide) ? (wide / needed) : 1.0;

    const double            base  = _at.y + (em * 0.35);
    struct dj_scene2d_item* total = d_scene2d_text(_scene,
                                                   _at.x,
                                                   base - (look->text * 0.6),
                                                   number,
                                                   size,
                                                   em,
                                                   600,
                                                   D_SCENE2D_ANCHOR_MIDDLE);

    total->fill = look->ink;
    total->role = look->roles.total;

    struct dj_scene2d_item* label = d_scene2d_text_within(
                                        _scene,
                                        _at.x,
                                        base + (look->text * 0.75),
                                        word,
                                        strlen(word),
                                        look->text,
                                        400,
                                        D_SCENE2D_ANCHOR_MIDDLE,
                                        wide);

    label->fill = look->quiet;
    label->role = look->roles.label;

    return;
}

/**
 * @brief Finds how wide a part of 1 is in the bar, where the least of them are
 *        as wide as can be seen, and the rest share what that leaves.
 *
 * @param[in] _parts  the parts.
 * @param[in] _wide   how wide all of them are together.
 * @return it.
 */
static
double
d_internal_parts2d_by(
    const struct dj_parts2d* _parts,
    double                   _wide
)
{
    double by   = 0.0;
    double next = _wide / _parts->all;

    do
    {
        double room = _wide;
        double rest = 0.0;

        by = next;

        for (uint32_t at = 0u; at < _parts->count; ++at)
        {
            const double value = _parts->parts[at].value;
            const bool   least = ((value * by) < LEAST);

            room -= (least) ? LEAST : 0.0;
            rest += (least) ? 0.0 : value;
        }

        // each time around there are more of those, or as many
        next = ( (rest > 0.0) &&
                 (room > 0.0) ) ? fmin(by,
                                       room / rest) : 0.0;
    }
    while (next < by);

    return by;
}

/**
 * @brief Draws the whole as one bar, a block for each part, its share in it
 *        where that fits.
 *
 * @param[in]     _parts  the parts.
 * @param[in]     _y      its top.
 * @param[in,out] _scene  the scene.
 */
static
void
d_internal_parts2d_bar(
    const struct dj_parts2d* _parts,
    double                   _y,
    struct dj_scene2d*       _scene
)
{
    const struct dj_look2d* look  = &_parts->chart->axes.look;
    const struct dj_rect2d  whole = _parts->chart->axes.whole;
    const double            wide  =
        (whole.x1 - whole.x0) - (GAP * (double)(_parts->count - 1u));
    const double            by    = d_internal_parts2d_by(_parts,
                                                          wide);
    const double            text  = look->text;
    double                  x     = whole.x0;

    for (uint32_t at = 0u; at < _parts->count; ++at)
    {
        const struct dj_parts2d_part* part  = &_parts->parts[at];
        const double                  width = fmax(LEAST,
                                                   part->value * by);
        // filled before it is read
        char                          share[D_NUMBER_TEXT_MAX];
        const size_t                  size  = d_parts2d_write_share(_parts,
                                                                    part->value,
                                                                    share);
        struct dj_scene2d_item*       block = d_scene2d_rect(_scene,
                                                             x,
                                                             _y,
                                                             width,
                                                             BAR_HEIGHT,
                                                             fmin(4.0,
                                                                  width / 2.0));

        block->fill = part->paint;
        block->role = look->roles.mark;
        block->ref  = part->ref;
        block->hit  = (part->ref != 0u);

        if ((d_text2d_width(share,
                            size,
                            text,
                            500) + 16.0) <= width)
        {
            struct dj_scene2d_item* label = d_scene2d_text(
                _scene,
                x + 8.0,
                _y + (BAR_HEIGHT / 2.0) + (text * 0.35),
                share,
                size,
                text,
                500,
                D_SCENE2D_ANCHOR_START);

            label->fill = d_look2d_on(part->paint.color);
            label->role = look->roles.label;
        }

        x += width + GAP;
    }

    return;
}

// dj_internal_parts2d_widths
//   struct: how wide the columns of the list are.
struct dj_internal_parts2d_widths
{
    double names;
    double numbers;
    double shares;
};

/**
 * @brief Writes a line of the list: a colour, a name, its number and its share.
 *
 * @param[in]     _parts   the parts.
 * @param[in]     _part    the part.
 * @param[in]     _line    where the line goes.
 * @param[in]     _widths  how wide its columns are.
 * @param[in,out] _scene   the scene.
 */
static
void
d_internal_parts2d_line(
    const struct dj_parts2d*                 _parts,
    const struct dj_parts2d_part*            _part,
    struct dj_rect2d                         _line,
    const struct dj_internal_parts2d_widths* _widths,
    struct dj_scene2d*                       _scene
)
{
    const struct dj_chart2d* chart = _parts->chart;
    const struct dj_look2d*  look  = &chart->axes.look;
    const double             text  = look->text;
    const double             base  =
        ((_line.y0 + _line.y1) / 2.0) + (text * 0.35);
    const double             left  =
        (_line.x1 - _line.x0) - 18.0 - _widths->numbers - _widths->shares -
        16.0;
    // filled before they are read
    char                     number[D_NUMBER_TEXT_MAX];
    char                     share[D_NUMBER_TEXT_MAX];
    const size_t             size  = d_number_text_write(&chart->out.format,
                                                         _part->value,
                                                         number);
    const size_t             part  = d_parts2d_write_share(_parts,
                                                           _part->value,
                                                           share);
    struct dj_scene2d_item*  group = d_scene2d_begin(_scene,
                                                     _part->ref,
                                                     0.0,
                                                     0.0);

    group->hit  = (_part->ref != 0u);
    group->role = look->roles.key;

    struct dj_scene2d_item* room = d_scene2d_rect(_scene,
                                                  _line.x0,
                                                  _line.y0,
                                                  _line.x1 - _line.x0,
                                                  _line.y1 - _line.y0,
                                                  0.0);

    room->hit  = (_part->ref != 0u);
    room->role = look->roles.room;

    struct dj_scene2d_item* color = d_scene2d_rect(_scene,
                                                   _line.x0,
                                                   base - (text * 0.35) - 5.0,
                                                   10.0,
                                                   10.0,
                                                   2.5);

    color->fill = _part->paint;

    struct dj_scene2d_item* name = d_scene2d_text_within(_scene,
                                                         _line.x0 + 18.0,
                                                         base,
                                                         _part->label,
                                                         strlen(_part->label),
                                                         text,
                                                         400,
                                                         D_SCENE2D_ANCHOR_START,
                                                         left);

    name->fill = look->ink;
    name->role = look->roles.label;

    struct dj_scene2d_item* much = d_scene2d_text(
                                       _scene,
                                       _line.x1 - _widths->shares - 12.0,
                                       base,
                                       number,
                                       size,
                                       text,
                                       400,
                                       D_SCENE2D_ANCHOR_END);

    much->fill = look->ink;

    struct dj_scene2d_item* of_all = d_scene2d_text(_scene,
                                                    _line.x1,
                                                    base,
                                                    share,
                                                    part,
                                                    text,
                                                    400,
                                                    D_SCENE2D_ANCHOR_END);

    of_all->fill = look->quiet;
    d_scene2d_end(_scene);

    return;
}

/**
 * @brief Writes the list of the parts.
 *
 * @param[in]     _parts  the parts.
 * @param[in]     _box    the room for it.
 * @param[in,out] _scene  the scene.
 */
static
void
d_internal_parts2d_list(
    const struct dj_parts2d* _parts,
    struct dj_rect2d         _box,
    struct dj_scene2d*       _scene
)
{
    const struct dj_chart2d*          chart  = _parts->chart;
    const double                      text   = chart->axes.look.text;
    const double                      count  = (double)_parts->count;
    struct dj_internal_parts2d_widths widths = { 0.0, 0.0, 0.0 };

    // a picture too low for the list is the whole alone, which says itself what
    // its parts are when it is asked
    if ((_box.y1 - _box.y0) < ((text + 2.0) * count))
    {
        return;
    }

    for (uint32_t at = 0u; at < _parts->count; ++at)
    {
        const struct dj_parts2d_part* part = &_parts->parts[at];
        // filled before it is read
        char                          shown[D_NUMBER_TEXT_MAX];
        size_t                        size = d_number_text_write(
                                                 &chart->out.format,
                                                 part->value,
                                                 shown);

        widths.names   = fmax(widths.names,
                              d_text2d_width(part->label,
                                             strlen(part->label),
                                             text,
                                             400));
        widths.numbers = fmax(widths.numbers,
                              d_text2d_width(shown,
                                             size,
                                             text,
                                             400));
        size           = d_parts2d_write_share(_parts,
                                               part->value,
                                               shown);
        widths.shares  = fmax(widths.shares,
                              d_text2d_width(shown,
                                             size,
                                             text,
                                             400));
    }

    // no wider than it needs, for a number to be near its name
    const double needed =
        widths.names + widths.numbers + widths.shares + 18.0 + 44.0;
    const double width  = fmax(24.0,
                               fmin(_box.x1 - _box.x0,
                                    needed));
    const double apart  = fmin(LINE_APART,
                               (_box.y1 - _box.y0) / count);
    double       y      = fmax(
        _box.y0,
        ((_box.y0 + _box.y1) / 2.0) - (apart * count / 2.0));

    for (uint32_t at = 0u; at < _parts->count; ++at)
    {
        d_internal_parts2d_line(_parts,
                                &_parts->parts[at],
                                d_rect2d_make(_box.x0,
                                              y,
                                              width,
                                              apart),
                                &widths,
                                _scene);
        y += apart;
    }

    return;
}

/*
d_parts2d_draw
  From the top, clockwise.
*/
void
d_parts2d_draw(
    const struct dj_parts2d* _parts,
    struct dj_scene2d*       _scene
)
{
    struct dj_rect2d box = _parts->chart->axes.whole;

    box.y0 += d_chart2d_head(_parts->chart,
                             false,
                             D_KEY2D_BOX,
                             _scene);
    box.y1  = fmax(box.y1,
                   box.y0 + 24.0);

    if (_parts->count == 0u)
    {
        return;
    }

    if (_parts->how.way == D_PARTS2D_WAY_BAR)
    {
        d_internal_parts2d_bar(_parts,
                               box.y0,
                               _scene);
        box.y0 += BAR_HEIGHT + 14.0;
        box.y1  = fmin(box.y1,
                       box.y0 + (LINE_APART * (double)_parts->count));
        d_internal_parts2d_list(_parts,
                                box,
                                _scene);

        return;
    }

    const double            size   = fmin(box.y1 - box.y0,
                                          (box.x1 - box.x0) * 0.5);
    const double            radius = size / 2.0;
    const bool              ring   = (_parts->how.way == D_PARTS2D_WAY_RING);
    const double            inner  = (ring) ? (radius * (1.0 - THICK)) : 0.0;
    const struct dj_point2d at =
        { box.x0 + radius, (box.y0 + box.y1) / 2.0 };
    double                  from   = -TURN / 4.0;

    d_scene2d_begin(_scene,
                    _parts->how.ref,
                    0.0,
                    0.0)->role = _parts->chart->axes.look.roles.series;

    for (uint32_t each = 0u; each < _parts->count; ++each)
    {
        d_internal_parts2d_turn(_parts,
                                &_parts->parts[each],
                                at,
                                radius,
                                inner,
                                from,
                                _scene);
        from += _parts->parts[each].value / _parts->all * TURN;
    }

    d_scene2d_end(_scene);

    if (ring)
    {
        d_internal_parts2d_middle(_parts,
                                  at,
                                  inner,
                                  _scene);
    }

    box.x0 += size + 32.0;
    d_internal_parts2d_list(_parts,
                            box,
                            _scene);

    return;
}
