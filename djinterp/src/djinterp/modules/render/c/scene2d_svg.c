/*******************************************************************************
* djinterp [render]                                                scene2d_svg.c
*
*   A scene written as SVG (scene2d_svg.h). The definitions come first in the
* document, so the items are gone through twice: once for the gradients, shadows
* and boxes they use, each given a number by what it is, and once to be written.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/render/c/scene2d_svg.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/render/c/scene2d_svg.h"  // its header
// std
#include <math.h>    // ceil, fabs, fmax, fmin
#include <stddef.h>  // size_t, NULL
#include <stdlib.h>  // calloc, free
#include <string.h>  // strcmp, strlen
// djinterp
#include "../../../../../inc/djinterp/c/text/float_text.h"  // d_float_text_write_fixed_double
#include "../../../../../inc/djinterp/c/text/text_writer.h"  // dj_text_writer
#include "../../../../../inc/djinterp/c/util/color/color_text.h"  // d_color_rgba_u8_write_text
#include "../../../../../inc/djinterp/modules/render/c/png.h"  // d_png_write
#include "../../../../../inc/djinterp/modules/render/c/surface2d.h"  // dj_surface2d


//==============================================================================
// 1.  WRITING
//==============================================================================

// dj_internal_svg
//   struct: a document being written: the numbers its gradients and shadows
// have, by where they are in the scene, 0 for one not come to.
struct dj_internal_svg
{
    struct dj_text_writer                out;
    const struct dj_scene2d*             scene;
    const struct dj_scene2d_svg_options* options;
    uint32_t*                            gradients;
    uint32_t*                            shadows;
    uint32_t*                            found;   // a table of gradients, by
                                                  // what they are; one more
                                                  // than each
    uint32_t                             places;  // the table's; a power of two
};

/**
 * @brief Writes a number.
 *
 * @param[in,out] _svg    the document.
 * @param[in]     _value  the number.
 */
static
void
d_internal_svg_number(
    struct dj_internal_svg* _svg,
    double                  _value
)
{
    d_text_writer_put_fixed(&_svg->out,
                            _value,
                            _svg->options->places);

    return;
}

/**
 * @brief Writes some text, a number and some more.
 *
 * @param[in,out] _svg     the document.
 * @param[in]     _before  what is written before it.
 * @param[in]     _value   the number.
 */
static
void
d_internal_svg_pair(
    struct dj_internal_svg* _svg,
    const char*             _before,
    double                  _value
)
{
    d_text_writer_put(&_svg->out,
                      _before);
    d_internal_svg_number(_svg,
                          _value);

    return;
}

/**
 * @brief Writes an attribute that is a number.
 *
 * @param[in,out] _svg    the document.
 * @param[in]     _name   its name.
 * @param[in]     _value  the number.
 */
static
void
d_internal_svg_attribute(
    struct dj_internal_svg* _svg,
    const char*             _name,
    double                  _value
)
{
    d_text_writer_put_bytes(&_svg->out,
                            " ",
                            1u);
    d_text_writer_put(&_svg->out,
                      _name);
    d_internal_svg_pair(_svg,
                        "=\"",
                        _value);
    d_text_writer_put_bytes(&_svg->out,
                            "\"",
                            1u);

    return;
}

/**
 * @brief Writes an attribute that is a name, if there is one.
 *
 * @param[in,out] _svg        the document.
 * @param[in]     _attribute  the attribute's name.
 * @param[in]     _name       the number of what it is; 0 for none.
 */
static
void
d_internal_svg_name(
    struct dj_internal_svg* _svg,
    const char*             _attribute,
    uint32_t                _name
)
{
    const char* text = NULL;

    if (_name != 0u)
    {
        text = (_svg->options->name) ? _svg->options->name(_svg->options->names,
                                                           _name) : "n";
    }

    if (text)
    {
        d_text_writer_put_bytes(&_svg->out,
                                " ",
                                1u);
        d_text_writer_put(&_svg->out,
                          _attribute);
        d_text_writer_put_bytes(&_svg->out,
                                "=\"",
                                2u);
        d_text_writer_put_xml(&_svg->out,
                              text,
                              strlen(text));

        if (!_svg->options->name)
        {
            d_text_writer_put_integer(&_svg->out,
                                      (int64_t)_name);
        }

        d_text_writer_put_bytes(&_svg->out,
                                "\"",
                                1u);
    }

    return;
}

/**
 * @brief Writes a colour's alpha as an attribute, where it is not opaque.
 *
 * @param[in,out] _svg    the document.
 * @param[in]     _name   the attribute's name.
 * @param[in]     _color  the colour.
 */
static
void
d_internal_svg_alpha(
    struct dj_internal_svg* _svg,
    const char*             _name,
    struct dj_color_rgba_u8 _color
)
{
    if (_color.a != 255u)
    {
        d_text_writer_put_bytes(&_svg->out,
                                " ",
                                1u);
        d_text_writer_put(&_svg->out,
                          _name);
        d_text_writer_put_bytes(&_svg->out,
                                "=\"",
                                2u);
        d_text_writer_put_fixed(&_svg->out,
                                (double)_color.a / 255.0,
                                3);
        d_text_writer_put_bytes(&_svg->out,
                                "\"",
                                1u);
    }

    return;
}

/**
 * @brief Whether a colour is written as a variable.
 *
 * @param[in] _svg    the document.
 * @param[in] _token  the colour's token.
 * @return true if so.
 */
static
bool
d_internal_svg_is_variable(
    const struct dj_internal_svg* _svg,
    uint32_t                      _token
)
{
    return ( (_svg->options->themable) &&
             (_token != 0u) );
}

/**
 * @brief Writes a token as the name of a CSS variable.
 *
 * @param[in,out] _out      the writer.
 * @param[in]     _options  how names are written.
 * @param[in]     _token    the token; one that has no name is its number.
 */
static
void
d_internal_svg_put_variable(
    struct dj_text_writer*               _out,
    const struct dj_scene2d_svg_options* _options,
    uint32_t                             _token
)
{
    const char* text = (_options->name) ? _options->name(_options->names,
                                                         _token) : "n";

    d_text_writer_put_bytes(_out,
                            "--",
                            2u);
    d_text_writer_put(_out,
                      _options->variables);

    for (size_t at = 0u; ( (text) &&
                           (text[at] != '\0') ); ++at)
    {
        const char ch   = text[at];
        const bool kept = ( ((ch >= 'a') && (ch <= 'z'))  ||
                            ((ch >= 'A') && (ch <= 'Z'))  ||
                            ((ch >= '0') && (ch <= '9'))  ||
                            (ch == '-')                   ||
                            (ch == '_') );

        d_text_writer_put_bytes(_out,
                                (kept) ? &text[at] : "-",
                                1u);
    }

    if ( (!_options->name) ||
         (!text) )
    {
        d_text_writer_put_integer(_out,
                                  (int64_t)_token);
    }

    return;
}

/**
 * @brief Writes the digits of a colour, its alpha left out.
 *
 * @param[in,out] _svg    the document.
 * @param[in]     _color  the colour.
 */
static
void
d_internal_svg_digits(
    struct dj_internal_svg* _svg,
    struct dj_color_rgba_u8 _color
)
{
    char text[D_COLOR_TEXT_MAX];  // filled before it is read

    _color.a = 255u;
    d_text_writer_put_bytes(&_svg->out,
                            text,
                            d_color_rgba_u8_write_text(_color,
                                                       text));

    return;
}

/**
 * @brief Writes a colour, its alpha left out.
 *
 * @param[in,out] _svg    the document.
 * @param[in]     _color  the colour.
 * @param[in]     _token  its token; 0 for none.
 */
static
void
d_internal_svg_color(
    struct dj_internal_svg* _svg,
    struct dj_color_rgba_u8 _color,
    uint32_t                _token
)
{
    if (!d_internal_svg_is_variable(_svg,
                                    _token))
    {
        d_internal_svg_digits(_svg,
                              _color);

        return;
    }

    d_text_writer_put(&_svg->out,
                      "var(");
    d_internal_svg_put_variable(&_svg->out,
                                _svg->options,
                                _token);
    d_text_writer_put(&_svg->out,
                      ", ");
    d_internal_svg_digits(_svg,
                          _color);
    d_text_writer_put_bytes(&_svg->out,
                            ")",
                            1u);

    return;
}

/**
 * @brief Writes the id of a definition.
 *
 * @param[in,out] _svg     the document.
 * @param[in]     _kind    the letter of its kind.
 * @param[in]     _number  its number.
 */
static
void
d_internal_svg_id(
    struct dj_internal_svg* _svg,
    char                    _kind,
    uint32_t                _number
)
{
    d_text_writer_put(&_svg->out,
                      _svg->options->prefix);
    d_text_writer_put_bytes(&_svg->out,
                            &_kind,
                            1u);
    d_text_writer_put_integer(&_svg->out,
                              (int64_t)_number);

    return;
}

/**
 * @brief Writes an attribute that names a definition.
 *
 * @param[in,out] _svg     the document.
 * @param[in]     _name    the attribute's name.
 * @param[in]     _kind    the letter of its kind.
 * @param[in]     _number  its number.
 */
static
void
d_internal_svg_url(
    struct dj_internal_svg* _svg,
    const char*             _name,
    char                    _kind,
    uint32_t                _number
)
{
    d_text_writer_put_bytes(&_svg->out,
                            " ",
                            1u);
    d_text_writer_put(&_svg->out,
                      _name);
    d_text_writer_put(&_svg->out,
                      "=\"url(#");
    d_internal_svg_id(_svg,
                      _kind,
                      _number);
    d_text_writer_put(&_svg->out,
                      ")\"");

    return;
}

/**
 * @brief Whether two numbers are written alike.
 *
 * @param[in] _svg  the document.
 * @param[in] _a    one.
 * @param[in] _b    the other.
 * @return true if so.
 */
static
bool
d_internal_svg_alike(
    const struct dj_internal_svg* _svg,
    double                        _a,
    double                        _b
)
{
    char a[D_FLOAT_TEXT_FIXED_MAX];  // filled before it is read
    char b[D_FLOAT_TEXT_FIXED_MAX];  // likewise

    if (_a == _b)
    {
        return true;
    }

    // a hundredth apart they are not, whatever the decimals
    if (fabs(_a - _b) > 1.0)
    {
        return false;
    }

    (void)d_float_text_write_fixed_double(_a,
                                          _svg->options->places,
                                          true,
                                          a,
                                          sizeof(a));
    (void)d_float_text_write_fixed_double(_b,
                                          _svg->options->places,
                                          true,
                                          b,
                                          sizeof(b));

    return (strcmp(a,
                   b) == 0);
}

/**
 * @brief Whether two gradients are written alike.
 *
 * @param[in] _svg  the document.
 * @param[in] _a    one.
 * @param[in] _b    the other.
 * @return true if so.
 */
static
bool
d_internal_svg_same_gradient(
    const struct dj_internal_svg*     _svg,
    const struct dj_scene2d_gradient* _a,
    const struct dj_scene2d_gradient* _b
)
{
    if ( (_a->radial != _b->radial)      ||
         (_a->in_space != _b->in_space)  ||
         (_a->count != _b->count) )
    {
        return false;
    }

    if ( (!d_internal_svg_alike(_svg,
                                _a->from.x,
                                _b->from.x))  ||
         (!d_internal_svg_alike(_svg,
                                _a->from.y,
                                _b->from.y))  ||
         (!d_internal_svg_alike(_svg,
                                _a->to.x,
                                _b->to.x))    ||
         (!d_internal_svg_alike(_svg,
                                _a->to.y,
                                _b->to.y))    ||
         (!d_internal_svg_alike(_svg,
                                _a->radius,
                                _b->radius)) )
    {
        return false;
    }

    for (uint32_t at = 0u; at < _a->count; ++at)
    {
        const struct dj_scene2d_stop* a = &_svg->scene->stops[_a->first + at];
        const struct dj_scene2d_stop* b = &_svg->scene->stops[_b->first + at];

        if ( (!d_color_rgba_u8_equal(a->color,
                                     b->color))  ||
             (a->token != b->token)              ||
             (!d_internal_svg_alike(_svg,
                                    a->at,
                                    b->at)) )
        {
            return false;
        }
    }

    return true;
}

/**
 * @brief A number to find a gradient by: the same for two that are written
 *        alike, but for a few that lie just apart.
 *
 * @param[in] _svg       the document.
 * @param[in] _gradient  the gradient.
 * @return the number.
 */
static
uint32_t
d_internal_svg_hash(
    const struct dj_internal_svg*     _svg,
    const struct dj_scene2d_gradient* _gradient
)
{
    const double numbers[4] =
        { _gradient->from.x, _gradient->from.y, _gradient->to.x,
          _gradient->to.y };
    uint32_t     hash       = 2166136261u + _gradient->count;

    for (size_t at = 0u; at < 4u; ++at)
    {
        const double held = (fabs(numbers[at]) < 1e15) ? numbers[at] : 0.0;

        hash = (hash ^ (uint32_t)(int64_t)(held * 8.0)) * 16777619u;
    }

    for (uint32_t at = 0u; at < _gradient->count; ++at)
    {
        const struct dj_scene2d_stop* stop  =
            &_svg->scene->stops[_gradient->first + at];
        const uint32_t                color =
            ((uint32_t)stop->color.r << 24) | ((uint32_t)stop->color.g << 16) |
            ((uint32_t)stop->color.b << 8) | (uint32_t)stop->color.a;

        hash = (((hash ^ color) * 16777619u) ^ stop->token) * 16777619u;
    }

    return hash ^ (hash >> 15);
}

/**
 * @brief Writes the definition of a gradient.
 *
 * @param[in,out] _svg       the document.
 * @param[in]     _gradient  the gradient.
 * @param[in]     _number    its number.
 */
static
void
d_internal_svg_define_gradient(
    struct dj_internal_svg*           _svg,
    const struct dj_scene2d_gradient* _gradient,
    uint32_t                          _number
)
{
    d_text_writer_put(
        &_svg->out,
        (_gradient->radial)
                      ? "<radialGradient id=\""
                      : "<linearGradient id=\"");
    d_internal_svg_id(_svg,
                      'g',
                      _number);
    d_text_writer_put_bytes(&_svg->out,
                            "\"",
                            1u);
    d_internal_svg_attribute(_svg,
                             (_gradient->radial) ? "cx" : "x1",
                             _gradient->from.x);
    d_internal_svg_attribute(_svg,
                             (_gradient->radial) ? "cy" : "y1",
                             _gradient->from.y);

    if (_gradient->radial)
    {
        d_internal_svg_attribute(_svg,
                                 "r",
                                 _gradient->radius);
    }
    else
    {
        d_internal_svg_attribute(_svg,
                                 "x2",
                                 _gradient->to.x);
        d_internal_svg_attribute(_svg,
                                 "y2",
                                 _gradient->to.y);
    }

    d_text_writer_put(
        &_svg->out,
        (_gradient->in_space) ? " gradientUnits=\"userSpaceOnUse\">" : ">");

    for (uint32_t at = 0u; at < _gradient->count; ++at)
    {
        const struct dj_scene2d_stop* stop =
            &_svg->scene->stops[_gradient->first + at];

        d_text_writer_put(&_svg->out,
                          "<stop");
        d_internal_svg_attribute(_svg,
                                 "offset",
                                 stop->at);
        d_text_writer_put(
            &_svg->out,
            (d_internal_svg_is_variable(_svg,
                                        stop->token))
                          ? " style=\"stop-color:"
                          : " stop-color=\"");
        d_internal_svg_color(_svg,
                             stop->color,
                             stop->token);
        d_text_writer_put_bytes(&_svg->out,
                                "\"",
                                1u);
        d_internal_svg_alpha(_svg,
                             "stop-opacity",
                             stop->color);
        d_text_writer_put(&_svg->out,
                          "/>");
    }

    d_text_writer_put(
        &_svg->out,
        (_gradient->radial) ? "</radialGradient>\n" : "</linearGradient>\n");

    return;
}

/**
 * @brief Whether two shadows are written alike.
 *
 * @param[in] _svg  the document.
 * @param[in] _a    one.
 * @param[in] _b    the other.
 * @return true if so.
 */
static
bool
d_internal_svg_same_shadow(
    const struct dj_internal_svg*   _svg,
    const struct dj_scene2d_shadow* _a,
    const struct dj_scene2d_shadow* _b
)
{
    return ( (d_color_rgba_u8_equal(_a->color,
                                    _b->color))  &&
             (d_internal_svg_alike(_svg,
                                   _a->dx,
                                   _b->dx))      &&
             (d_internal_svg_alike(_svg,
                                   _a->dy,
                                   _b->dy))      &&
             (d_internal_svg_alike(_svg,
                                   _a->blur,
                                   _b->blur)) );
}

/**
 * @brief How far a shadow reaches past the boxes of the shapes that cast it, in
 *        parts of a box's own size.
 *
 * @param[in] _svg         the document.
 * @param[in] _shadow      the shadow.
 * @param[in] _deviations  how much of its fading edge is counted.
 * @return how far past each side.
 */
static
struct dj_rect2d
d_internal_svg_reach(
    const struct dj_internal_svg*   _svg,
    const struct dj_scene2d_shadow* _shadow,
    double                          _deviations
)
{
    const struct dj_scene2d* scene  = _svg->scene;
    const double             spread = _deviations * (_shadow->blur / 2.0);
    struct dj_rect2d         reach  = { 0.0, 0.0, 0.0, 0.0 };

    for (uint32_t at = 0u; ( (scene->boxes) &&
                             (at < scene->item_count) ); ++at)
    {
        const struct dj_scene2d_item* item   = &scene->items[at];
        const struct dj_rect2d        box    = scene->boxes[at];
        const double                  width  = box.x1 - box.x0;
        const double                  height = box.y1 - box.y0;

        if ( (item->shadow == 0u)  ||
             (!(width > 0.0))      ||
             (!(height > 0.0))     ||
             (!d_internal_svg_same_shadow(_svg,
                                          _shadow,
                                          &scene->shadows[item->shadow - 1u])) )
        {
            continue;
        }

        const double most =
            spread + ( (d_scene2d_stroke_draws(&item->stroke))
                       ? (item->stroke.width / 2.0)
                       : 0.0);

        reach.x0 = fmax(reach.x0,
                        (most - _shadow->dx) / width);
        reach.y0 = fmax(reach.y0,
                        (most - _shadow->dy) / height);
        reach.x1 = fmax(reach.x1,
                        (most + _shadow->dx) / width);
        reach.y1 = fmax(reach.y1,
                        (most + _shadow->dy) / height);
    }

    return reach;
}

/**
 * @brief Writes the part of the page a shadow is drawn on: a fifth more than
 *        the shape on each side, and half as much again below, unless a small
 *        shape casts a wide one.
 *
 * @param[in,out] _svg     the document.
 * @param[in]     _shadow  the shadow.
 */
static
void
d_internal_svg_region(
    struct dj_internal_svg*         _svg,
    const struct dj_scene2d_shadow* _shadow
)
{
    const struct dj_rect2d seen = d_internal_svg_reach(_svg,
                                                       _shadow,
                                                       2.0);

    if ( (seen.x0 <= 0.2)  &&
         (seen.x1 <= 0.2)  &&
         (seen.y0 <= 0.2)  &&
         (seen.y1 <= 0.3) )
    {
        d_text_writer_put(
            &_svg->out,
            "\" x=\"-20%\" y=\"-20%\" width=\"140%\" height=\"150%\"");

        return;
    }

    const struct dj_rect2d all  = d_internal_svg_reach(_svg,
                                                       _shadow,
                                                       3.0);
    const double           left = ceil(100.0 * fmax(all.x0,
                                                    0.2));
    const double           top  = ceil(100.0 * fmax(all.y0,
                                                    0.2));

    d_internal_svg_pair(_svg,
                        "\" x=\"",
                        -left);
    d_internal_svg_pair(_svg,
                        "%\" y=\"",
                        -top);
    d_internal_svg_pair(_svg,
                        "%\" width=\"",
                        100.0 + left + ceil(100.0 * fmax(all.x1,
                                                         0.2)));
    d_internal_svg_pair(_svg,
                        "%\" height=\"",
                        100.0 + top + ceil(100.0 * fmax(all.y1,
                                                        0.3)));
    d_text_writer_put(&_svg->out,
                      "%\"");

    return;
}

/**
 * @brief Writes the definition of a shadow.
 *
 * @param[in,out] _svg     the document.
 * @param[in]     _shadow  the shadow.
 * @param[in]     _number  its number.
 */
static
void
d_internal_svg_define_shadow(
    struct dj_internal_svg*         _svg,
    const struct dj_scene2d_shadow* _shadow,
    uint32_t                        _number
)
{
    d_text_writer_put(&_svg->out,
                      "<filter id=\"");
    d_internal_svg_id(_svg,
                      's',
                      _number);
    d_internal_svg_region(_svg,
                          _shadow);
    d_text_writer_put(&_svg->out,
                      "><feDropShadow");
    d_internal_svg_attribute(_svg,
                             "dx",
                             _shadow->dx);
    d_internal_svg_attribute(_svg,
                             "dy",
                             _shadow->dy);
    d_internal_svg_attribute(_svg,
                             "stdDeviation",
                             _shadow->blur / 2.0);
    d_text_writer_put(&_svg->out,
                      " flood-color=\"");
    d_internal_svg_digits(_svg,
                          _shadow->color);
    d_text_writer_put(&_svg->out,
                      "\" flood-opacity=\"");
    d_text_writer_put_fixed(&_svg->out,
                            (double)_shadow->color.a / 255.0,
                            3);
    d_text_writer_put(&_svg->out,
                      "\"/></filter>\n");

    return;
}

/**
 * @brief Opens the definitions, before the first.
 *
 * @param[in,out] _svg   the document.
 * @param[in,out] _open  whether they are.
 */
static
void
d_internal_svg_open(
    struct dj_internal_svg* _svg,
    bool*                   _open
)
{
    if (!*_open)
    {
        d_text_writer_put(&_svg->out,
                          "<defs>\n");
        *_open = true;
    }

    return;
}

/**
 * @brief Gives a paint's gradient its number, and writes it if it is the first
 *        of its kind.
 *
 * @param[in,out] _svg    the document.
 * @param[in]     _paint  the paint.
 * @param[in,out] _count  how many there are.
 * @param[in,out] _open   whether the definitions are open.
 */
static
void
d_internal_svg_find_gradient(
    struct dj_internal_svg*        _svg,
    const struct dj_scene2d_paint* _paint,
    uint32_t*                      _count,
    bool*                          _open
)
{
    if ( (_paint->kind != D_SCENE2D_PAINT_GRADIENT) ||
         (_svg->gradients[_paint->gradient] != 0u) )
    {
        return;
    }

    const struct dj_scene2d_gradient* gradient =
        &_svg->scene->gradients[_paint->gradient];

    for (uint32_t hash = d_internal_svg_hash(_svg,
                                             gradient);; ++hash)
    {
        uint32_t* place = &_svg->found[hash & (_svg->places - 1u)];

        if (*place == 0u)
        {
            *_count                          += 1u;
            *place                            = _paint->gradient + 1u;
            _svg->gradients[_paint->gradient] = *_count;
            d_internal_svg_open(_svg,
                                _open);
            d_internal_svg_define_gradient(_svg,
                                           gradient,
                                           *_count);

            return;
        }

        if (d_internal_svg_same_gradient(_svg,
                                         gradient,
                                         &_svg->scene->gradients[*place - 1u]))
        {
            _svg->gradients[_paint->gradient] = _svg->gradients[*place - 1u];

            return;
        }
    }
}

/**
 * @brief Gives a shadow its number, and writes it if it is the first of its
 *        kind.
 *
 * @param[in,out] _svg     the document.
 * @param[in]     _shadow  which of the scene's, and one; 0 for none.
 * @param[in,out] _count   how many there are.
 * @param[in,out] _open    whether the definitions are open.
 */
static
void
d_internal_svg_find_shadow(
    struct dj_internal_svg* _svg,
    uint32_t                _shadow,
    uint32_t*               _count,
    bool*                   _open
)
{
    if ( (_shadow == 0u) ||
         (_svg->shadows[_shadow - 1u] != 0u) )
    {
        return;
    }

    const struct dj_scene2d_shadow* shadow =
        &_svg->scene->shadows[_shadow - 1u];

    // a scene has a few at most
    for (uint32_t at = 0u; at < _svg->scene->shadow_count; ++at)
    {
        if ( (_svg->shadows[at] != 0u) &&
             (d_internal_svg_same_shadow(_svg,
                                         shadow,
                                         &_svg->scene->shadows[at])) )
        {
            _svg->shadows[_shadow - 1u] = _svg->shadows[at];

            return;
        }
    }

    *_count                    += 1u;
    _svg->shadows[_shadow - 1u] = *_count;
    d_internal_svg_open(_svg,
                        _open);
    d_internal_svg_define_shadow(_svg,
                                 shadow,
                                 *_count);

    return;
}

/**
 * @brief Writes the definition of a group's box, whose number is the group's
 *        own.
 *
 * @param[in,out] _svg    the document.
 * @param[in]     _group  the group.
 */
static
void
d_internal_svg_define_clip(
    struct dj_internal_svg*       _svg,
    const struct dj_scene2d_item* _group
)
{
    d_text_writer_put(&_svg->out,
                      "<clipPath id=\"");
    d_internal_svg_id(_svg,
                      'c',
                      (uint32_t)(_group - _svg->scene->items));
    d_text_writer_put(&_svg->out,
                      "\"><rect");
    d_internal_svg_attribute(_svg,
                             "width",
                             _group->width);
    d_internal_svg_attribute(_svg,
                             "height",
                             _group->height);

    if (_group->radius > 0.0)
    {
        d_internal_svg_attribute(_svg,
                                 "rx",
                                 _group->radius);
    }

    d_text_writer_put(&_svg->out,
                      "/></clipPath>\n");

    return;
}

/**
 * @brief Writes the definitions the items use.
 *
 * @param[in,out] _svg  the document.
 */
static
void
d_internal_svg_define(
    struct dj_internal_svg* _svg
)
{
    uint32_t gradients = 0u;
    uint32_t shadows   = 0u;
    bool     open      = false;

    for (uint32_t at = 0u; at < _svg->scene->item_count; ++at)
    {
        const struct dj_scene2d_item* item = &_svg->scene->items[at];

        d_internal_svg_find_gradient(_svg,
                                     &item->fill,
                                     &gradients,
                                     &open);
        d_internal_svg_find_gradient(_svg,
                                     &item->stroke.paint,
                                     &gradients,
                                     &open);
        d_internal_svg_find_shadow(_svg,
                                   item->shadow,
                                   &shadows,
                                   &open);

        if ( (item->shape == D_SCENE2D_SHAPE_GROUP) &&
             (item->clip) )
        {
            d_internal_svg_open(_svg,
                                &open);
            d_internal_svg_define_clip(_svg,
                                       item);
        }
    }

    d_text_writer_put(&_svg->out,
                      (open) ? "</defs>\n" : "");

    return;
}

/**
 * @brief Writes a paint as an attribute, or, where it is a variable, keeps it
 *        for the style.
 *
 * @param[in,out] _svg    the document.
 * @param[in]     _name   the attribute's name.
 * @param[in]     _alpha  the name of its alpha's.
 * @param[in]     _paint  the paint.
 */
static
void
d_internal_svg_paint(
    struct dj_internal_svg*        _svg,
    const char*                    _name,
    const char*                    _alpha,
    const struct dj_scene2d_paint* _paint
)
{
    if (_paint->kind == D_SCENE2D_PAINT_GRADIENT)
    {
        d_internal_svg_url(_svg,
                           _name,
                           'g',
                           _svg->gradients[_paint->gradient]);

        return;
    }

    if ( (_paint->kind == D_SCENE2D_PAINT_NONE) ||
         (!d_internal_svg_is_variable(_svg,
                                      _paint->token)) )
    {
        d_text_writer_put_bytes(&_svg->out,
                                " ",
                                1u);
        d_text_writer_put(&_svg->out,
                          _name);
        d_text_writer_put_bytes(&_svg->out,
                                "=\"",
                                2u);

        if (_paint->kind == D_SCENE2D_PAINT_NONE)
        {
            d_text_writer_put(&_svg->out,
                              "none");
        }
        else
        {
            d_internal_svg_color(_svg,
                                 _paint->color,
                                 0u);
        }

        d_text_writer_put_bytes(&_svg->out,
                                "\"",
                                1u);
    }

    if (_paint->kind == D_SCENE2D_PAINT_SOLID)
    {
        d_internal_svg_alpha(_svg,
                             _alpha,
                             _paint->color);
    }

    return;
}

/**
 * @brief Writes a shape's line.
 *
 * @param[in,out] _svg     the document.
 * @param[in]     _stroke  the line.
 */
static
void
d_internal_svg_stroke(
    struct dj_internal_svg*         _svg,
    const struct dj_scene2d_stroke* _stroke
)
{
    static const char* const CAPS[3] =
        { "", " stroke-linecap=\"round\"", " stroke-linecap=\"square\"" };
    static const char* const JOINS[3] =
        { "", " stroke-linejoin=\"round\"", " stroke-linejoin=\"bevel\"" };

    if (!d_scene2d_stroke_draws(_stroke))
    {
        return;
    }

    d_internal_svg_paint(_svg,
                         "stroke",
                         "stroke-opacity",
                         &_stroke->paint);
    d_internal_svg_attribute(_svg,
                             "stroke-width",
                             _stroke->width);

    if (_stroke->dash_count > 0u)
    {
        for (uint32_t at = 0u; at < _stroke->dash_count; ++at)
        {
            d_internal_svg_pair(_svg,
                                (at == 0u) ? " stroke-dasharray=\"" : " ",
                                _svg->scene->numbers[_stroke->dashes + at]);
        }

        d_text_writer_put_bytes(&_svg->out,
                                "\"",
                                1u);
    }

    d_text_writer_put(
        &_svg->out,
        (_stroke->cap == D_PATH2D_CAP_ROUND)
                      ? CAPS[1]
                      : (_stroke->cap == D_PATH2D_CAP_SQUARE)
                      ? CAPS[2]
                      : CAPS[0]);
    d_text_writer_put(
        &_svg->out,
        (_stroke->join == D_PATH2D_JOIN_ROUND)
                      ? JOINS[1]
                      : (_stroke->join == D_PATH2D_JOIN_BEVEL)
                      ? JOINS[2]
                      : JOINS[0]);

    return;
}

/**
 * @brief Writes the paints that are variables, in the one style an element has.
 *
 * @param[in,out] _svg   the document.
 * @param[in]     _item  the item.
 */
static
void
d_internal_svg_style(
    struct dj_internal_svg*       _svg,
    const struct dj_scene2d_item* _item
)
{
    const bool fill = ( (_item->fill.kind == D_SCENE2D_PAINT_SOLID) &&
                        (d_internal_svg_is_variable(_svg,
                                                    _item->fill.token)) );
    const bool line =
        ( (d_scene2d_stroke_draws(&_item->stroke))             &&
          (_item->stroke.paint.kind == D_SCENE2D_PAINT_SOLID)  &&
          (d_internal_svg_is_variable(_svg,
                                      _item->stroke.paint.token)) );

    if ( (!fill) &&
         (!line) )
    {
        return;
    }

    d_text_writer_put(&_svg->out,
                      " style=\"");

    if (fill)
    {
        d_text_writer_put(&_svg->out,
                          "fill:");
        d_internal_svg_color(_svg,
                             _item->fill.color,
                             _item->fill.token);
    }

    if (line)
    {
        d_text_writer_put(&_svg->out,
                          (fill) ? ";stroke:" : "stroke:");
        d_internal_svg_color(_svg,
                             _item->stroke.paint.color,
                             _item->stroke.paint.token);
    }

    d_text_writer_put_bytes(&_svg->out,
                            "\"",
                            1u);

    return;
}

/**
 * @brief Writes what any item may have: its id, its class, what it shows and
 *        how clear it is.
 *
 * @param[in,out] _svg   the document.
 * @param[in]     _item  the item.
 */
static
void
d_internal_svg_common(
    struct dj_internal_svg*       _svg,
    const struct dj_scene2d_item* _item
)
{
    d_internal_svg_name(_svg,
                        "id",
                        _item->id);
    d_internal_svg_name(_svg,
                        "class",
                        _item->cls);

    if (_svg->options->data)
    {
        d_internal_svg_name(_svg,
                            "data-ref",
                            _item->ref);
        d_internal_svg_name(_svg,
                            "data-role",
                            _item->role);
        d_internal_svg_name(_svg,
                            "data-key",
                            _item->key);
        d_text_writer_put(&_svg->out,
                          (_item->hit) ? " data-hit=\"1\"" : "");
    }

    if (_item->opacity < 1.0)
    {
        d_text_writer_put(&_svg->out,
                          " opacity=\"");
        d_text_writer_put_fixed(&_svg->out,
                                _item->opacity,
                                3);
        d_text_writer_put_bytes(&_svg->out,
                                "\"",
                                1u);
    }

    return;
}

/**
 * @brief Writes a path from its verbs.
 *
 * @param[in,out] _svg   the document.
 * @param[in]     _item  the item.
 */
static
void
d_internal_svg_path(
    struct dj_internal_svg*       _svg,
    const struct dj_scene2d_item* _item
)
{
    const struct dj_path2d path  = d_scene2d_path_of(_svg->scene,
                                                     _item);
    size_t                 point = 0u;

    for (size_t at = 0u; at < path.verb_count; ++at)
    {
        const uint8_t verb   = path.verbs[at];
        const bool    curve  = (verb == (uint8_t)D_PATH2D_CUBIC);
        const size_t  points =
            (curve) ? 3u : (verb == (uint8_t)D_PATH2D_CLOSE) ? 0u : 1u;

        d_text_writer_put(&_svg->out,
                          (at > 0u) ? " " : "");
        d_text_writer_put(
            &_svg->out,
            (curve)
                          ? "C"
                          : (points == 0u)
                          ? "Z"
                          : (verb == (uint8_t)D_PATH2D_MOVE)
                          ? "M"
                          : "L");

        for (size_t each = 0u; each < points; ++each, ++point)
        {
            d_internal_svg_pair(_svg,
                                (each > 0u) ? " " : "",
                                path.points[point].x);
            d_internal_svg_pair(_svg,
                                " ",
                                path.points[point].y);
        }
    }

    return;
}

/**
 * @brief Writes a box whose corners are each their own, as a path clockwise
 *        from the near one.
 *
 * @param[in,out] _svg   the document.
 * @param[in]     _item  the box.
 */
static
void
d_internal_svg_corners(
    struct dj_internal_svg*       _svg,
    const struct dj_scene2d_item* _item
)
{
    const double* corners = &_svg->scene->numbers[_item->corners - 1u];
    const double  x       = _item->x;
    const double  y       = _item->y;
    const double  w       = _item->width;
    const double  h       = _item->height;

    // a corner is never rounder than half the side it is on: a bar filled
    // almost not at all is still a bar, not a bow tie
    const double      most       = fmin(w,
                                        h) / 2.0;
    const double      a          = fmin(corners[0],
                                        most);
    const double      b          = fmin(corners[1],
                                        most);
    const double      c          = fmin(corners[2],
                                        most);
    const double      d          = fmin(corners[3],
                                        most);
    const char* const MARKS[21] =
        { "M", " ", " H", " Q", " ", " ", " ", " V", " Q", " ", " ", " ", " H",
          " Q", " ", " ", " ", " V", " Q", " ", " " };
    const double      places[21] =
        { x + a, y, x + w - b, x + w, y, x + w, y + b, y + h - c, x + w, y + h,
          x + w - c, y + h, x + d, x, y + h, x, y + h - d, y + a, x, y, x + a };

    for (size_t at = 0u; at < 21u; ++at)
    {
        d_internal_svg_pair(_svg,
                            MARKS[at],
                            places[at]);
    }

    d_internal_svg_pair(_svg,
                        " ",
                        y);
    d_text_writer_put(&_svg->out,
                      " Z");

    return;
}

// dj_internal_svg_bytes
//   struct: bytes on their way to being letters: up to two that wait for a
// third.
struct dj_internal_svg_bytes
{
    struct dj_text_writer* out;
    uint32_t               held;
    uint32_t               count;
};

/**
 * @brief Writes bytes three at a time as four letters: base 64.
 *
 * @param[in] _context  the bytes that wait, and the writer.
 * @param[in] _data     the bytes.
 * @param[in] _size     how many.
 * @return _size: it takes everything.
 */
static
size_t
d_internal_svg_base64(
    void*       _context,
    const void* _data,
    size_t      _size
)
{
    static const char             LETTERS[] =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    struct dj_internal_svg_bytes* bytes     =
        (struct dj_internal_svg_bytes*)_context;
    const uint8_t*                data      = (const uint8_t*)_data;

    for (size_t at = 0u; at < _size; ++at)
    {
        bytes->held   = (bytes->held << 8) | data[at];
        bytes->count += 1u;

        if (bytes->count == 3u)
        {
            const char four[4] =
                { LETTERS[(bytes->held >> 18) & 63u],
                  LETTERS[(bytes->held >> 12) & 63u],
                  LETTERS[(bytes->held >> 6) & 63u],
                  LETTERS[bytes->held & 63u] };

            d_text_writer_put_bytes(bytes->out,
                                    four,
                                    4u);
            bytes->held  = 0u;
            bytes->count = 0u;
        }
    }

    return _size;
}

/**
 * @brief Writes a picture as an image in the document.
 *
 * @param[in,out] _svg   the document.
 * @param[in]     _item  the item.
 */
static
void
d_internal_svg_picture(
    struct dj_internal_svg*       _svg,
    const struct dj_scene2d_item* _item
)
{
    const struct dj_picture2d*   picture =
        (_item->count > 0u) ? &_svg->scene->pictures[_item->first] : NULL;
    const double                 scale   = _svg->options->picture_scale;
    const size_t                 width   = (size_t)ceil(fmin(fmax(
        1.0,
        _item->width * scale),
                                                             8192.0));
    const size_t                 height  = (size_t)ceil(fmin(fmax(
        1.0,
        _item->height * scale),
                                                             8192.0));
    struct dj_internal_svg_bytes bytes   = { NULL, 0u, 0u };
    struct dj_pack_sink          sink;     // filled before it is read
    struct dj_surface2d          surface;  // likewise

    if ( (!picture)               ||
         (!(_item->width > 0.0))  ||
         (!(_item->height > 0.0)) )
    {
        return;
    }

    const bool made = d_surface2d_init(&surface,
                                       width,
                                       height);

    bytes.out    = &_svg->out;
    sink.write   = &d_internal_svg_base64;
    sink.context = &bytes;
    d_text_writer_put(&_svg->out,
                      "<image");
    d_internal_svg_attribute(_svg,
                             "x",
                             _item->x);
    d_internal_svg_attribute(_svg,
                             "y",
                             _item->y);
    d_internal_svg_attribute(_svg,
                             "width",
                             _item->width);
    d_internal_svg_attribute(_svg,
                             "height",
                             _item->height);
    d_text_writer_put(&_svg->out,
                      " preserveAspectRatio=\"none\"");
    d_internal_svg_common(_svg,
                          _item);
    d_text_writer_put(&_svg->out,
                      " href=\"data:image/png;base64,");

    if ( (!made)                        ||
         (!d_picture2d_draw(picture,
                            &surface))  ||
         (!d_png_write(&surface,
                       1.0,
                       sink)) )
    {
        _svg->out.lost = true;
    }

    // the one or two that are left, and marks for those there are not
    if (bytes.count > 0u)
    {
        static const uint8_t NOTHING[2] = { 0u, 0u };
        const size_t         missing    = 3u - bytes.count;

        (void)d_internal_svg_base64(&bytes,
                                    NOTHING,
                                    missing);
        _svg->out.used -= missing;
        d_text_writer_put_bytes(&_svg->out,
                                "==",
                                missing);
    }

    d_text_writer_put(&_svg->out,
                      "\"/>\n");
    d_surface2d_release(&surface);

    return;
}

/**
 * @brief Writes a line of text.
 *
 * @param[in,out] _svg   the document.
 * @param[in]     _item  the item.
 */
static
void
d_internal_svg_text(
    struct dj_internal_svg*       _svg,
    const struct dj_scene2d_item* _item
)
{
    d_text_writer_put(&_svg->out,
                      "<text");
    d_internal_svg_attribute(_svg,
                             "x",
                             _item->x);
    d_internal_svg_attribute(_svg,
                             "y",
                             _item->y);
    d_internal_svg_attribute(_svg,
                             "font-size",
                             _item->em);

    if (_item->weight != 400)
    {
        d_text_writer_put(&_svg->out,
                          " font-weight=\"");
        d_text_writer_put_integer(&_svg->out,
                                  _item->weight);
        d_text_writer_put_bytes(&_svg->out,
                                "\"",
                                1u);
    }

    d_text_writer_put(
        &_svg->out,
        (_item->anchor == D_SCENE2D_ANCHOR_MIDDLE)
                      ? " text-anchor=\"middle\""
                      : (_item->anchor == D_SCENE2D_ANCHOR_END)
                      ? " text-anchor=\"end\""
                      : "");
    d_internal_svg_common(_svg,
                          _item);
    d_internal_svg_paint(_svg,
                         "fill",
                         "fill-opacity",
                         &_item->fill);
    d_internal_svg_stroke(_svg,
                          &_item->stroke);
    d_internal_svg_style(_svg,
                         _item);
    d_text_writer_put_bytes(&_svg->out,
                            ">",
                            1u);
    d_text_writer_put_xml(&_svg->out,
                          d_scene2d_text_of(_svg->scene,
                                            _item),
                          _item->count);
    d_text_writer_put(&_svg->out,
                      "</text>\n");

    return;
}

/**
 * @brief Writes a box, a circle or a path.
 *
 * @param[in,out] _svg   the document.
 * @param[in]     _item  the item.
 */
static
void
d_internal_svg_shape(
    struct dj_internal_svg*       _svg,
    const struct dj_scene2d_item* _item
)
{
    if (_item->shape == D_SCENE2D_SHAPE_CIRCLE)
    {
        d_text_writer_put(&_svg->out,
                          "<circle");
        d_internal_svg_attribute(_svg,
                                 "cx",
                                 _item->x);
        d_internal_svg_attribute(_svg,
                                 "cy",
                                 _item->y);
        d_internal_svg_attribute(_svg,
                                 "r",
                                 _item->radius);
    }
    else if ( (_item->shape == D_SCENE2D_SHAPE_RECT) &&
              (_item->corners == 0u) )
    {
        d_text_writer_put(&_svg->out,
                          "<rect");
        d_internal_svg_attribute(_svg,
                                 "x",
                                 _item->x);
        d_internal_svg_attribute(_svg,
                                 "y",
                                 _item->y);
        d_internal_svg_attribute(_svg,
                                 "width",
                                 _item->width);
        d_internal_svg_attribute(_svg,
                                 "height",
                                 _item->height);

        if (_item->radius > 0.0)
        {
            d_internal_svg_attribute(_svg,
                                     "rx",
                                     _item->radius);
        }
    }
    else
    {
        d_text_writer_put(&_svg->out,
                          "<path d=\"");

        if (_item->shape == D_SCENE2D_SHAPE_RECT)
        {
            d_internal_svg_corners(_svg,
                                   _item);
        }
        else
        {
            d_internal_svg_path(_svg,
                                _item);
        }

        d_text_writer_put_bytes(&_svg->out,
                                "\"",
                                1u);
    }

    d_internal_svg_common(_svg,
                          _item);
    d_internal_svg_paint(_svg,
                         "fill",
                         "fill-opacity",
                         &_item->fill);
    d_internal_svg_stroke(_svg,
                          &_item->stroke);
    d_internal_svg_style(_svg,
                         _item);

    if (_item->shadow != 0u)
    {
        d_internal_svg_url(_svg,
                           "filter",
                           's',
                           _svg->shadows[_item->shadow - 1u]);
    }

    d_text_writer_put(&_svg->out,
                      "/>\n");

    return;
}

/**
 * @brief Writes the beginning of a group.
 *
 * @param[in,out] _svg    the document.
 * @param[in]     _group  the group.
 */
static
void
d_internal_svg_group(
    struct dj_internal_svg*       _svg,
    const struct dj_scene2d_item* _group
)
{
    const bool moved = ( (_group->x != 0.0) ||
                         (_group->y != 0.0) );

    d_text_writer_put(&_svg->out,
                      "<g");

    if ( (moved) ||
         (_group->transform != 0u) )
    {
        d_text_writer_put(&_svg->out,
                          " transform=\"");
    }

    if (moved)
    {
        d_internal_svg_pair(_svg,
                            "translate(",
                            _group->x);
        d_internal_svg_pair(_svg,
                            " ",
                            _group->y);
        d_text_writer_put(&_svg->out,
                          (_group->transform != 0u) ? ") " : ")");
    }

    if (_group->transform != 0u)
    {
        const struct dj_affine2d* by         =
            &_svg->scene->transforms[_group->transform - 1u];
        const double              numbers[6] =
            { by->a, by->b, by->c, by->d, by->e, by->f };

        // a turn takes more decimals than a place
        for (size_t at = 0u; at < 6u; ++at)
        {
            d_text_writer_put(&_svg->out,
                              (at == 0u) ? "matrix(" : " ");
            d_text_writer_put_fixed(&_svg->out,
                                    numbers[at],
                                    (at < 4u) ? 5 : _svg->options->places);
        }

        d_text_writer_put_bytes(&_svg->out,
                                ")",
                                1u);
    }

    d_text_writer_put(&_svg->out,
                      ( (moved) ||
                        (_group->transform != 0u) ) ? "\"" : "");
    d_internal_svg_common(_svg,
                          _group);

    if (_group->clip)
    {
        d_internal_svg_url(_svg,
                           "clip-path",
                           'c',
                           (uint32_t)(_group - _svg->scene->items));
    }

    d_text_writer_put(&_svg->out,
                      ">\n");

    return;
}

/**
 * @brief Writes every item.
 *
 * @param[in,out] _svg  the document.
 */
static
void
d_internal_svg_items(
    struct dj_internal_svg* _svg
)
{
    struct dj_scene2d_walk walk;  // filled before it is read

    d_scene2d_walk_begin(&walk,
                         _svg->scene,
                         d_affine2d_identity());

    while (d_scene2d_walk_next(&walk))
    {
        if (walk.leaves)
        {
            d_text_writer_put(&_svg->out,
                              "</g>\n");
        }
        else if (walk.item->shape == D_SCENE2D_SHAPE_GROUP)
        {
            d_internal_svg_group(_svg,
                                 walk.item);
        }
        else if (walk.item->shape == D_SCENE2D_SHAPE_TEXT)
        {
            d_internal_svg_text(_svg,
                                walk.item);
        }
        else if (walk.item->shape == D_SCENE2D_SHAPE_PICTURE)
        {
            d_internal_svg_picture(_svg,
                                   walk.item);
        }
        else
        {
            d_internal_svg_shape(_svg,
                                 walk.item);
        }
    }

    return;
}

/**
 * @brief Writes the document's beginning.
 *
 * @param[in,out] _svg  the document.
 */
static
void
d_internal_svg_begin(
    struct dj_internal_svg* _svg
)
{
    const struct dj_scene2d* scene = _svg->scene;

    d_text_writer_put(
        &_svg->out,
        (_svg->options->standalone)
                      ? "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
                      : "");
    d_internal_svg_pair(_svg,
                        "<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"",
                        scene->x);
    d_internal_svg_pair(_svg,
                        " ",
                        scene->y);
    d_internal_svg_pair(_svg,
                        " ",
                        scene->width);
    d_internal_svg_pair(_svg,
                        " ",
                        scene->height);
    d_text_writer_put_bytes(&_svg->out,
                            "\"",
                            1u);
    d_internal_svg_attribute(_svg,
                             "width",
                             scene->width);
    d_internal_svg_attribute(_svg,
                             "height",
                             scene->height);

    if (scene->font != 0u)
    {
        d_text_writer_put(&_svg->out,
                          " font-family=\"");
        d_text_writer_put_xml(&_svg->out,
                              d_scene2d_font(scene),
                              strlen(d_scene2d_font(scene)));
        d_text_writer_put_bytes(&_svg->out,
                                "\"",
                                1u);
    }

    d_text_writer_put_bytes(&_svg->out,
                            ">\n",
                            2u);

    if (scene->title != 0u)
    {
        d_text_writer_put(&_svg->out,
                          "<title>");
        d_text_writer_put_xml(&_svg->out,
                              d_scene2d_title(scene),
                              strlen(d_scene2d_title(scene)));
        d_text_writer_put(&_svg->out,
                          "</title>\n");
    }

    return;
}

/*
d_scene2d_write_svg
  The beginning, the definitions, and the items.
*/
bool
d_scene2d_write_svg(
    const struct dj_scene2d*             _scene,
    const struct dj_scene2d_svg_options* _options,
    struct dj_pack_sink                  _sink
)
{
    struct dj_scene2d_svg_options defaults;  // filled before it is read
    struct dj_internal_svg        svg;       // likewise

    d_scene2d_svg_options_init(&defaults);
    svg.scene   = _scene;
    svg.options = (_options) ? _options : &defaults;
    svg.places  = 16u;

    while (svg.places < (2u * _scene->gradient_count))
    {
        svg.places *= 2u;
    }

    svg.gradients = (uint32_t*)calloc((size_t)_scene->gradient_count + 1u,
                                      sizeof(uint32_t));
    svg.shadows   = (uint32_t*)calloc((size_t)_scene->shadow_count + 1u,
                                      sizeof(uint32_t));
    svg.found     = (uint32_t*)calloc(svg.places,
                                      sizeof(uint32_t));

    const bool ready = ( (svg.gradients != NULL)  &&
                         (svg.shadows != NULL)    &&
                         (svg.found != NULL) );

    d_text_writer_begin(&svg.out,
                        _sink);

    if (ready)
    {
        d_internal_svg_begin(&svg);
        d_internal_svg_define(&svg);
        d_internal_svg_items(&svg);
        d_text_writer_put(&svg.out,
                          "</svg>\n");
    }

    free(svg.gradients);
    free(svg.shadows);
    free(svg.found);

    return ( (d_text_writer_end(&svg.out)) &&
             (ready) );
}

/*
d_scene2d_write_svg_variable
  Every byte a name in CSS may not have is a "-".
*/
bool
d_scene2d_write_svg_variable(
    uint32_t                             _token,
    const struct dj_scene2d_svg_options* _options,
    struct dj_pack_sink                  _sink
)
{
    struct dj_scene2d_svg_options defaults;  // filled before it is read

    d_scene2d_svg_options_init(&defaults);

    const struct dj_scene2d_svg_options* options =
        (_options) ? _options : &defaults;
    struct dj_text_writer                out;  // likewise

    d_text_writer_begin(&out,
                        _sink);
    d_internal_svg_put_variable(&out,
                                options,
                                _token);

    return d_text_writer_end(&out);
}
