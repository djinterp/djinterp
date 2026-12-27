/*******************************************************************************
* djinterp [render]                                                 captions2d.c
*
*   Titles, keys and names (captions2d.h).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/render/c/captions2d.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.26
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/render/c/captions2d.h"  // its header
// std
#include <stddef.h>  // size_t
#include <string.h>  // strlen
// djinterp
#include "../../../../../inc/djinterp/modules/render/c/path2d_shapes.h"  // d_path2d_add_symbol
#include "../../../../../inc/djinterp/modules/render/c/text2d.h"         // d_text2d_width


//==============================================================================
// 1.  TITLES
//==============================================================================

/*
d_captions2d_title
  Each a line, cut to the width there is.
*/
double
d_captions2d_title(
    struct dj_scene2d*      _scene,
    const struct dj_look2d* _look,
    double                  _x,
    double                  _y,
    double                  _width,
    const char*             _title,
    const char*             _about
)
{
    double down = 0.0;

    if (_title[0] != 0)
    {
        down += _look->title;

        if (_scene)
        {
            struct dj_scene2d_item* title = d_scene2d_text_within(
                                                _scene,
                                                _x,
                                                _y + (down * 0.86),
                                                _title,
                                                strlen(_title),
                                                _look->title,
                                                600,
                                                D_SCENE2D_ANCHOR_START,
                                                _width);

            title->fill = _look->ink;
            title->role = _look->roles.title;
        }

        down += 4.0;
    }

    if (_about[0] != 0)
    {
        down += _look->text;

        if (_scene)
        {
            struct dj_scene2d_item* about = d_scene2d_text_within(
                                                _scene,
                                                _x,
                                                _y + down - (_look->text * 0.1),
                                                _about,
                                                strlen(_about),
                                                _look->text,
                                                400,
                                                D_SCENE2D_ANCHOR_START,
                                                _width);

            about->fill = _look->quiet;
            about->role = _look->roles.about;
        }

        down += 4.0;
    }

    return (down > 0.0) ? (down + 8.0) : 0.0;
}


//==============================================================================
// 2.  KEYS
//==============================================================================

// KEY_MARK, KEY_APART
//   constants: how wide a key's mark is with the room after it, and the room
// between one key and the next.
#define KEY_MARK  17.0
#define KEY_APART 16.0

/**
 * @brief Draws one key.
 *
 * @param[in,out] _scene  the scene.
 * @param[in]     _look   the look.
 * @param[in]     _key    the key.
 * @param[in]     _x      its near corner, across.
 * @param[in]     _y      the same, down.
 * @param[in]     _width  how wide it may be.
 */
static
void
d_internal_captions2d_key(
    struct dj_scene2d*      _scene,
    const struct dj_look2d* _look,
    const struct dj_key2d*  _key,
    double                  _x,
    double                  _y,
    double                  _width
)
{
    const double middle = _y + (_look->text * 0.62);

    if (_key->mark == D_KEY2D_LINE)
    {
        d_scene2d_line(_scene,
                       _x,
                       middle,
                       _x + 11.0,
                       middle)->stroke = d_scene2d_stroke_round(_key->paint,
                                                                2.5);
    }
    else if (_key->mark >= D_KEY2D_SYMBOL)
    {
        struct dj_path2d path;

        d_path2d_init(&path);
        d_path2d_add_symbol(&path,
                            (uint32_t)_key->mark - (uint32_t)D_KEY2D_SYMBOL,
                            _x + 5.5,
                            middle,
                            4.5);
        d_scene2d_path(_scene,
                       &path)->fill = _key->paint;
        d_path2d_release(&path);
    }
    else if (_key->mark == D_KEY2D_DOT)
    {
        d_scene2d_circle(_scene,
                         _x + 5.5,
                         middle,
                         4.5)->fill = _key->paint;
    }
    else
    {
        d_scene2d_rect(_scene,
                       _x,
                       middle - 5.0,
                       10.0,
                       10.0,
                       2.5)->fill = _key->paint;
    }

    struct dj_scene2d_item* label = d_scene2d_text_within(
                                        _scene,
                                        _x + KEY_MARK,
                                        _y + _look->text,
                                        _key->label,
                                        strlen(_key->label),
                                        _look->text,
                                        400,
                                        D_SCENE2D_ANCHOR_START,
                                        _width - KEY_MARK);

    label->fill = _look->quiet;
    label->role = _look->roles.key;

    return;
}

/*
d_captions2d_keys
  Along, and on to the next row where one would go past the end.
*/
double
d_captions2d_keys(
    struct dj_scene2d*      _scene,
    const struct dj_look2d* _look,
    double                  _x,
    double                  _y,
    double                  _width,
    const struct dj_key2d*  _keys,
    uint32_t                _count
)
{
    const double height = _look->text + 8.0;
    double       x      = 0.0;
    double       down   = 0.0;

    for (uint32_t at = 0u; at < _count; ++at)
    {
        const double width = KEY_MARK + d_text2d_width(_keys[at].label,
                                                       strlen(_keys[at].label),
                                                       _look->text,
                                                       400);

        if ( (x > 0.0) &&
             ((x + width) > _width) )
        {
            x     = 0.0;
            down += height;
        }

        if (_scene)
        {
            d_internal_captions2d_key(_scene,
                                      _look,
                                      &_keys[at],
                                      _x + x,
                                      _y + down,
                                      _width);
        }

        x += width + KEY_APART;
    }

    return (_count > 0u) ? (down + height + 4.0) : 0.0;
}

// RANGE_WIDTH, RANGE_HEIGHT
//   constants: how large the colours of a range are drawn.
#define RANGE_WIDTH  120.0
#define RANGE_HEIGHT 8.0

/*
d_captions2d_range
  A box filled with a gradient, between two words.
*/
double
d_captions2d_range(
    struct dj_scene2d*             _scene,
    const struct dj_look2d*        _look,
    double                         _x,
    double                         _y,
    const struct dj_color_rgba_u8* _colors,
    const char*                    _least,
    const char*                    _most
)
{
    const double               text = _look->text;
    const double               from = _x + d_text2d_width(_least,
                                                          strlen(_least),
                                                          text,
                                                          400) + 6.0;
    // filled before they are read
    struct dj_scene2d_stop     stops[D_CAPTIONS2D_RANGE];
    struct dj_scene2d_gradient across;

    if (!_scene)
    {
        return text + 12.0;
    }

    struct dj_scene2d_item* low = d_scene2d_text(_scene,
                                                 _x,
                                                 _y + text,
                                                 _least,
                                                 strlen(_least),
                                                 text,
                                                 400,
                                                 D_SCENE2D_ANCHOR_START);

    low->fill = _look->quiet;
    low->role = _look->roles.key;

    for (uint32_t at = 0u; at < D_CAPTIONS2D_RANGE; ++at)
    {
        stops[at].at    = (double)at / (double)(D_CAPTIONS2D_RANGE - 1u);
        stops[at].token = 0u;
        stops[at].color = _colors[at];
    }

    across.radial   = false;
    across.in_space = false;
    across.first    = 0u;
    across.count    = 0u;
    across.from.x   = 0.0;
    across.from.y   = 0.0;
    across.to.x     = 1.0;
    across.to.y     = 0.0;
    across.radius   = 0.0;

    struct dj_scene2d_item* bar = d_scene2d_rect(
                                      _scene,
                                      from,
                                      _y + (text * 0.62) - (RANGE_HEIGHT / 2.0),
                                      RANGE_WIDTH,
                                      RANGE_HEIGHT,
                                      2.0);

    bar->fill = d_scene2d_gradient(_scene,
                                   &across,
                                   stops,
                                   D_CAPTIONS2D_RANGE);
    bar->role = _look->roles.key;

    struct dj_scene2d_item* high = d_scene2d_text(_scene,
                                                  from + RANGE_WIDTH + 6.0,
                                                  _y + text,
                                                  _most,
                                                  strlen(_most),
                                                  text,
                                                  400,
                                                  D_SCENE2D_ANCHOR_START);

    high->fill = _look->quiet;
    high->role = _look->roles.key;

    return text + 12.0;
}


//==============================================================================
// 3.  NAMES
//==============================================================================

/*
d_captions2d_name
  In the middle over it.
*/
bool
d_captions2d_name(
    struct dj_scene2d*      _scene,
    const struct dj_look2d* _look,
    struct dj_labels2d*     _labels,
    struct dj_point2d       _at,
    const char*             _text
)
{
    const size_t           size = strlen(_text);
    const double           em   = _look->text;
    const double           wide = d_text2d_width(_text,
                                                 size,
                                                 em,
                                                 500);
    const struct dj_rect2d box  = d_rect2d_make((_at.x - (wide / 2.0)) - 3.0,
                                                (_at.y - em) - 2.0,
                                                wide + 6.0,
                                                em + 5.0);

    if ( (size == 0u) ||
         (!d_labels2d_try(_labels,
                          box,
                          0.0)) )
    {
        return false;
    }

    struct dj_scene2d_item* paper = d_scene2d_rect(_scene,
                                                   box.x0,
                                                   box.y0,
                                                   wide + 6.0,
                                                   em + 5.0,
                                                   4.0);

    paper->fill    = _look->paper;
    paper->opacity = 0.72;

    struct dj_scene2d_item* word = d_scene2d_text(_scene,
                                                  _at.x,
                                                  _at.y - 1.5,
                                                  _text,
                                                  size,
                                                  em,
                                                  500,
                                                  D_SCENE2D_ANCHOR_MIDDLE);

    word->fill = _look->ink;
    word->role = _look->roles.label;

    return true;
}
