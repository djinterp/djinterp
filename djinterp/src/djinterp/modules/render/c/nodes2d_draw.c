/*******************************************************************************
* djinterp [render]                                               nodes2d_draw.c
*
*   Nodes drawn: the canvas, the frames, the links, and the nodes about their
* rows (nodes2d_draw.h). What is in a row is drawn in nodes2d_fields.c.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/render/c/nodes2d_draw.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/render/c/nodes2d_draw.h"  // its header
// std
#include <math.h>     // ceil, fabs, fmod
#include <stdbool.h>  // bool
#include <stddef.h>   // NULL, size_t
#include <string.h>   // strlen
// djinterp
#include "../../../../../inc/djinterp/c/util/color/color_mix.h"  // d_color_rgba_u8_lighten
#include "../../../../../inc/djinterp/modules/render/c/palette2d.h"  // dj_palette2d
#include "../../../../../inc/djinterp/modules/render/c/path2d.h"  // d_path2d_init
#include "./nodes2d_fields.h"  // d_nodes2d_internal_row


//==============================================================================
// 1.  A LOOK
//==============================================================================

/**
 * @brief A colour between the paper of a palette and its ink, as a paint.
 *
 * @param[in] _palette  the palette.
 * @param[in] _part     how much of the ink there is in it, 0 to 1.
 * @return it.
 */
static
struct dj_scene2d_paint
d_internal_nodes2d_between(
    const struct dj_palette2d* _palette,
    double                     _part
)
{
    return d_scene2d_paint_solid(d_color_rgba_u8_mix(_palette->paper,
                                                     _palette->ink,
                                                     _part),
                                 0u);
}

/*
d_nodes2d_look_of
  Between the picture's paper and its ink.
*/
struct dj_nodes2d_look
d_nodes2d_look_of(
    const struct dj_look2d* _look
)
{
    static const struct dj_nodes2d_roles NONE =
        { 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u };
    const struct dj_palette2d*           palette = &_look->palette;
    const struct dj_color_rgba_u8        white   =
        d_color_rgba_u8_from_rgb_hex(0xFFFFFFu);
    const struct dj_color_rgba_u8        hue     = palette->series[0];
    struct dj_nodes2d_look               look;  // filled before it is read

    look.roles              = NONE;
    look.paints.canvas      = _look->paper;
    look.paints.grid        = d_internal_nodes2d_between(palette,
                                                         0.05);
    look.paints.major       = d_internal_nodes2d_between(palette,
                                                         0.10);
    look.paints.body        = d_internal_nodes2d_between(
                                  palette,
                                  (palette->dark) ? 0.10 : 0.02);
    look.paints.outline     = d_internal_nodes2d_between(palette,
                                                         0.24);
    look.paints.picked      = d_internal_nodes2d_between(palette,
                                                         0.62);
    look.paints.active      = _look->ink;
    look.paints.light       = d_scene2d_paint_solid(white,
                                                    0u);
    look.paints.dark        = d_scene2d_paint_solid(
                                  d_color_rgba_u8_from_rgb_hex(0x1A1A1Au),
                                  0u);
    look.paints.text        = _look->ink;
    look.paints.field       = d_internal_nodes2d_between(
                                  palette,
                                  (palette->dark) ? 0.20 : 0.07);
    look.paints.field_line  = d_internal_nodes2d_between(
                                  palette,
                                  (palette->dark) ? 0.28 : 0.16);
    look.paints.field_label = _look->quiet;
    look.paints.field_text  = _look->ink;
    look.paints.menu        = d_internal_nodes2d_between(
                                  palette,
                                  (palette->dark) ? 0.15 : 0.03);
    look.paints.slider      = d_scene2d_paint_solid(d_color_rgba_u8_mix(
                                                        palette->paper,
                                                        hue,
                                                        0.4),
                                                    0u);
    look.paints.check       = d_scene2d_paint_solid(hue,
                                                    0u);
    look.paints.tick        = d_scene2d_paint_solid(d_color_rgba_u8_readable_on(
                                                        hue,
                                                        white,
                                                        look.paints.dark.color),
                                                    0u);
    look.paints.socket_line = d_internal_nodes2d_between(palette,
                                                         0.55);
    look.paints.under       = _look->paper;
    look.paints.frame_text  = _look->quiet;
    look.paints.shadow      = d_color_rgba_u8_with_alpha(
                                  d_color_rgba_u8_from_rgb_hex(0u),
                                  (palette->dark) ? 0.45 : 0.16);

    return look;
}


//==============================================================================
// 2.  DRAWING THEM
//==============================================================================

// TITLE_LEFT, FRAME_ROUND, FRAME_TITLE
//   constants: where a node's name begins, past the mark that says whether it
// is open; how round a frame's corners are; and how large its name.
#define TITLE_LEFT  22.0
#define FRAME_ROUND 9.0
#define FRAME_TITLE 14.0

/**
 * @brief Adds to a grid the lines along one way: those between, and every
 *        fifth, which is stronger.
 *
 * @param[in,out] _lines  the two paths.
 * @param[in]     _box    the canvas.
 * @param[in]     _step   how far apart they are.
 * @param[in]     _down   whether they run down it.
 */
static
void
d_internal_nodes2d_lines(
    struct dj_path2d _lines[2],
    struct dj_rect2d _box,
    double           _step,
    bool             _down
)
{
    const double last = (_down) ? _box.x1 : _box.y1;

    // counted, so that a fifth is one however far out it is
    for (double which = ceil(((_down) ? _box.x0 : _box.y0) / _step);
         (which * _step) <= last;
         which += 1.0)
    {
        struct dj_path2d* line = &_lines[(fmod(fabs(which),
                                               5.0) < 0.5) ? 1 : 0];
        const double      at   = which * _step;

        d_path2d_move_to(line,
                         (_down) ? at : _box.x0,
                         (_down) ? _box.y0 : at);
        d_path2d_line_to(line,
                         (_down) ? at : _box.x1,
                         (_down) ? _box.y1 : at);
    }

    return;
}

/**
 * @brief Adds to a grid a dot where each two of its lines would cross.
 *
 * @param[in,out] _lines  the two paths.
 * @param[in]     _box    the canvas.
 * @param[in]     _step   how far apart they are.
 */
static
void
d_internal_nodes2d_dots(
    struct dj_path2d _lines[2],
    struct dj_rect2d _box,
    double           _step
)
{
    const double first = ceil(_box.y0 / _step);

    for (double across = ceil(_box.x0 / _step);
         (across * _step) <= _box.x1;
         across += 1.0)
    {
        struct dj_path2d* line = &_lines[(fmod(fabs(across),
                                               5.0) < 0.5) ? 1 : 0];

        for (double down = first; (down * _step) <= _box.y1; down += 1.0)
        {
            d_path2d_move_to(line,
                             across * _step,
                             down * _step);
            d_path2d_line_to(line,
                             across * _step,
                             down * _step);
        }
    }

    return;
}

/*
d_nodes2d_draw_canvas
  Two paths, whatever its size.
*/
void
d_nodes2d_draw_canvas(
    const struct dj_nodes2d_look* _look,
    enum dj_nodes2d_grid          _grid,
    double                        _step,
    struct dj_rect2d              _box,
    uint32_t                      _ref,
    struct dj_scene2d*            _scene
)
{
    const bool              dots   = (_grid == D_NODES2D_GRID_DOTS);
    struct dj_path2d        lines[2];  // filled before they are read
    struct dj_scene2d_item* canvas = d_scene2d_rect(_scene,
                                                    _box.x0,
                                                    _box.y0,
                                                    _box.x1 - _box.x0,
                                                    _box.y1 - _box.y0,
                                                    0.0);

    canvas->fill = _look->paints.canvas;
    canvas->role = _look->roles.canvas;
    canvas->ref  = _ref;
    canvas->hit  = (_ref != 0u);

    if (_grid == D_NODES2D_GRID_NONE)
    {
        return;
    }

    d_path2d_init(&lines[0]);
    d_path2d_init(&lines[1]);

    if (dots)
    {
        d_internal_nodes2d_dots(lines,
                                _box,
                                _step);
    }
    else
    {
        d_internal_nodes2d_lines(lines,
                                 _box,
                                 _step,
                                 true);
        d_internal_nodes2d_lines(lines,
                                 _box,
                                 _step,
                                 false);
    }

    for (size_t strong = 0u; strong < 2u; ++strong)
    {
        const struct dj_scene2d_paint paint =
            (strong == 1u) ? _look->paints.major : _look->paints.grid;
        struct dj_scene2d_item*       item  = d_scene2d_path(_scene,
                                                             &lines[strong]);

        item->role       = _look->roles.grid;
        item->stroke     = d_scene2d_stroke_of(
                               paint,
                               (!dots) ? 1.0 : (strong == 1u) ? 2.2 : 1.6);
        item->stroke.cap = (dots) ? D_PATH2D_CAP_ROUND : D_PATH2D_CAP_BUTT;
        d_path2d_release(&lines[strong]);
    }

    return;
}

/*
d_nodes2d_draw_frame
  A box and a name.
*/
void
d_nodes2d_draw_frame(
    const struct dj_nodes2d*      _nodes,
    uint32_t                      _at,
    const struct dj_nodes2d_look* _look,
    struct dj_scene2d*            _scene
)
{
    const struct dj_nodes2d_frame* frame = &_nodes->frames[_at];
    const struct dj_rect2d         box   = d_nodes2d_frame_box(_nodes,
                                                               _at);
    const struct dj_color_rgba_u8  edge  = d_color_rgba_u8_with_alpha(
                                               d_color_rgba_u8_lighten(
                                                   frame->color,
                                                   8.0),
                                               0.55);

    if (d_rect2d_is_none(box))
    {
        return;
    }

    struct dj_scene2d_item* group = d_scene2d_begin(_scene,
                                                    frame->ref,
                                                    box.x0,
                                                    box.y0);

    group->role = _look->roles.frame;
    group->hit  = (frame->ref != 0u);

    struct dj_scene2d_item* body = d_scene2d_rect(_scene,
                                                  0.0,
                                                  0.0,
                                                  box.x1 - box.x0,
                                                  box.y1 - box.y0,
                                                  FRAME_ROUND);

    body->fill   = d_scene2d_paint_solid(d_color_rgba_u8_with_alpha(
                                             frame->color,
                                             0.30),
                                         0u);
    body->stroke = d_scene2d_stroke_of(d_scene2d_paint_solid(edge,
                                                             0u),
                                       1.0);

    struct dj_scene2d_item* title =
        d_scene2d_text_within(_scene,
                              FRAME_TITLE,
                              25.0,
                              frame->label,
                              strlen(frame->label),
                              FRAME_TITLE,
                              600,
                              D_SCENE2D_ANCHOR_START,
                              (box.x1 - box.x0) - (FRAME_TITLE * 2.0));

    title->fill = _look->paints.frame_text;
    title->role = _look->roles.text;
    title->key  = frame->key;
    d_scene2d_end(_scene);

    return;
}

/**
 * @brief The paint of a link: one colour, or from one end to the other.
 *
 * @param[in]     _link   the link.
 * @param[in]     _from   where it leaves.
 * @param[in]     _to     where it arrives.
 * @param[in,out] _scene  the scene.
 * @return it.
 */
static
struct dj_scene2d_paint
d_internal_nodes2d_link_paint(
    const struct dj_nodes2d_link* _link,
    struct dj_point2d             _from,
    struct dj_point2d             _to,
    struct dj_scene2d*            _scene
)
{
    struct dj_scene2d_gradient gradient;  // filled before they are read
    struct dj_scene2d_stop     stops[2];

    if (_link->end.kind == D_SCENE2D_PAINT_NONE)
    {
        return _link->paint;
    }

    stops[0].at       = 0.0;
    stops[0].color    = _link->paint.color;
    stops[0].token    = _link->paint.token;
    stops[1].at       = 1.0;
    stops[1].color    = _link->end.color;
    stops[1].token    = _link->end.token;
    gradient.radial   = false;
    gradient.in_space = true;
    gradient.from     = _from;
    gradient.to       = _to;
    gradient.radius   = 0.0;

    return d_scene2d_gradient(_scene,
                              &gradient,
                              stops,
                              2u);
}

/*
d_nodes2d_draw_link
  One path, drawn twice.
*/
void
d_nodes2d_draw_link(
    const struct dj_nodes2d*      _nodes,
    uint32_t                      _at,
    const struct dj_nodes2d_look* _look,
    struct dj_scene2d*            _scene
)
{
    static const double           DASHES[2] = { 5.0, 3.5 };
    const struct dj_nodes2d_link* link      = &_nodes->links[_at];
    const double                  wide      = _nodes->how.sizes.link_width;
    struct dj_point2d             from;  // filled before they are read
    struct dj_point2d             to;
    struct dj_path2d              path;

    d_nodes2d_ends(_nodes,
                   _at,
                   &from,
                   &to);
    d_path2d_init(&path);
    d_nodes2d_add_link(&_nodes->how,
                       from,
                       to,
                       &path);

    if (!_nodes->how.pills)
    {
        struct dj_scene2d_item* under = d_scene2d_path(_scene,
                                                       &path);

        under->stroke = d_scene2d_stroke_round(_look->paints.under,
                                               wide + 2.0);
        under->role   = _look->roles.under;
        under->ref    = link->under;
    }

    struct dj_scene2d_item* item = d_scene2d_path(_scene,
                                                  &path);

    d_path2d_release(&path);
    item->role = _look->roles.link;
    item->ref  = link->ref;
    item->hit  = (link->ref != 0u);

    if (_nodes->how.pills)
    {
        item->stroke  = d_scene2d_stroke_round(link->paint,
                                               wide + 0.5);
        item->opacity = 0.9;

        return;
    }

    item->stroke     = d_scene2d_stroke_of(
                           d_internal_nodes2d_link_paint(link,
                                                         from,
                                                         to,
                                                         _scene),
                           wide);
    item->stroke.cap = (link->dashed) ? D_PATH2D_CAP_BUTT : D_PATH2D_CAP_ROUND;

    if (link->dashed)
    {
        d_scene2d_dash(_scene,
                       &item->stroke,
                       DASHES,
                       2u);
    }

    return;
}

/*
d_nodes2d_draw_socket
  By what it takes.
*/
struct dj_scene2d_item*
d_nodes2d_draw_socket(
    enum dj_nodes2d_shape   _shape,
    struct dj_scene2d_paint _paint,
    struct dj_scene2d_paint _line,
    struct dj_point2d       _at,
    double                  _radius,
    double                  _height,
    struct dj_scene2d*      _scene
)
{
    const bool              dotted = (_shape == D_NODES2D_SHAPE_DOTTED);
    const uint32_t          group  = _scene->item_count;
    struct dj_scene2d_item* item   = NULL;

    if (dotted)
    {
        d_scene2d_begin(_scene,
                        0u,
                        0.0,
                        0.0);
    }

    if (_shape == D_NODES2D_SHAPE_PILL)
    {
        item = d_scene2d_rect(_scene,
                              _at.x - _radius,
                              _at.y - (_height / 2.0),
                              _radius * 2.0,
                              _height,
                              _radius);
    }
    else if (_shape == D_NODES2D_SHAPE_CIRCLE)
    {
        item = d_scene2d_circle(_scene,
                                _at.x,
                                _at.y,
                                _radius);
    }
    else
    {
        const double            reach      = _radius * 1.3;
        const struct dj_point2d corners[4] =
            { { _at.x, _at.y - reach }, { _at.x + reach, _at.y },
              { _at.x, _at.y + reach }, { _at.x - reach, _at.y } };
        struct dj_path2d        path;  // filled before it is read

        d_path2d_init(&path);
        d_path2d_add_polyline(&path,
                              corners,
                              4u,
                              true);
        item = d_scene2d_path(_scene,
                              &path);
        d_path2d_release(&path);
    }

    item->fill   = _paint;
    item->stroke = d_scene2d_stroke_of(_line,
                                       1.0);

    if (!dotted)
    {
        return item;
    }

    d_scene2d_circle(_scene,
                     _at.x,
                     _at.y,
                     _radius * 0.38)->fill = _line;
    d_scene2d_end(_scene);

    return (group < _scene->item_count)
           ? &_scene->items[group]
           : &_scene->spare;
}

/**
 * @brief Draws the mark that says whether a node is open.
 *
 * @param[in]     _middle  how far down its middle is.
 * @param[in]     _shut    whether only its header is shown.
 * @param[in]     _ink     its colour.
 * @param[in,out] _scene   the scene.
 */
static
void
d_internal_nodes2d_caret(
    double                  _middle,
    bool                    _shut,
    struct dj_color_rgba_u8 _ink,
    struct dj_scene2d*      _scene
)
{
    const struct dj_point2d shut[3] =
        { { 9.0, _middle - 4.0 }, { 13.5, _middle }, { 9.0, _middle + 4.0 } };
    const struct dj_point2d open[3] =
        { { 7.5, _middle - 2.5 }, { 15.5, _middle - 2.5 },
          { 11.5, _middle + 2.5 } };
    struct dj_path2d        caret;  // filled before it is read

    d_path2d_init(&caret);
    d_path2d_add_polyline(&caret,
                          (_shut) ? shut : open,
                          3u,
                          true);
    d_scene2d_path(_scene,
                   &caret)->fill = d_scene2d_paint_solid(_ink,
                                                         0u);
    d_path2d_release(&caret);

    return;
}

/**
 * @brief Draws a node's header: its colour, a mark that says whether it is
 *        open, and its name.
 *
 * @param[in]     _nodes  the nodes, laid out.
 * @param[in]     _node   the node.
 * @param[in]     _look   what they look like.
 * @param[in,out] _scene  the scene.
 */
static
void
d_internal_nodes2d_header(
    const struct dj_nodes2d*      _nodes,
    const struct dj_nodes2d_node* _node,
    const struct dj_nodes2d_look* _look,
    struct dj_scene2d*            _scene
)
{
    const struct dj_nodes2d_sizes* sizes  = &_nodes->how.sizes;
    const struct dj_color_rgba_u8  color  = _node->paint.color;
    const struct dj_color_rgba_u8  ink    = d_color_rgba_u8_readable_on(
                                                color,
                                                _look->paints.light.color,
                                                _look->paints.dark.color);
    const double                   middle = sizes->header / 2.0;
    struct dj_scene2d_item*        head   = d_scene2d_rect(_scene,
                                                           0.0,
                                                           0.0,
                                                           _node->size.x,
                                                           sizes->header,
                                                           sizes->radius);

    if (!_node->shut)
    {
        d_scene2d_corners(_scene,
                          head,
                          sizes->radius,
                          sizes->radius,
                          0.0,
                          0.0);
    }

    head->fill = d_scene2d_shade(_scene,
                                 d_color_rgba_u8_lighten(color,
                                                         3.0),
                                 0u,
                                 color,
                                 _node->paint.token,
                                 false);
    head->role = _look->roles.header;
    head->ref  = _node->head;
    head->hit  = (_node->head != 0u);
    d_internal_nodes2d_caret(middle,
                             _node->shut,
                             d_color_rgba_u8_with_alpha(ink,
                                                        0.75),
                             _scene);

    struct dj_scene2d_item* title = d_scene2d_text_within(
                                        _scene,
                                        TITLE_LEFT,
                                        middle + (sizes->title * 0.36),
                                        _node->label,
                                        strlen(_node->label),
                                        sizes->title,
                                        600,
                                        D_SCENE2D_ANCHOR_START,
                                        _node->size.x - 30.0);

    title->fill = d_scene2d_paint_solid(ink,
                                        0u);
    title->role = _look->roles.title;
    title->ref  = _node->title;
    title->key  = _node->key;

    return;
}

/**
 * @brief Draws a node as a pill: a line about it and a dot in its colour, and
 *        its name.
 *
 * @param[in]     _nodes  the nodes, laid out.
 * @param[in]     _node   the node.
 * @param[in]     _look   what they look like.
 * @param[in,out] _scene  the scene.
 */
static
void
d_internal_nodes2d_pill(
    const struct dj_nodes2d*      _nodes,
    const struct dj_nodes2d_node* _node,
    const struct dj_nodes2d_look* _look,
    struct dj_scene2d*            _scene
)
{
    const double            middle = _node->size.y / 2.0;
    struct dj_scene2d_item* body   = d_scene2d_rect(_scene,
                                                    0.0,
                                                    0.0,
                                                    _node->size.x,
                                                    _node->size.y,
                                                    middle);

    body->fill   = _look->paints.body;
    body->stroke = d_scene2d_stroke_of(_node->paint,
                                       1.5);
    body->role   = _look->roles.body;

    if (_nodes->how.shadows)
    {
        d_scene2d_shadow(_scene,
                         body,
                         0.0,
                         3.0,
                         6.0,
                         _look->paints.shadow);
    }

    d_scene2d_circle(_scene,
                     middle,
                     middle,
                     5.0)->fill = _node->paint;

    struct dj_scene2d_item* title = d_scene2d_text(_scene,
                                                   29.0,
                                                   middle + 4.6,
                                                   _node->label,
                                                   strlen(_node->label),
                                                   13.0,
                                                   600,
                                                   D_SCENE2D_ANCHOR_START);

    title->fill = _look->paints.text;
    title->role = _look->roles.title;
    title->ref  = _node->title;
    title->key  = _node->key;

    return;
}

/*
d_nodes2d_draw_node
  What is over what.
*/
void
d_nodes2d_draw_node(
    const struct dj_nodes2d*      _nodes,
    uint32_t                      _at,
    const struct dj_nodes2d_look* _look,
    struct dj_scene2d*            _scene
)
{
    const struct dj_nodes2d_sizes* sizes = &_nodes->how.sizes;
    const struct dj_nodes2d_node*  node  = &_nodes->nodes[_at];
    const struct dj_scene2d_paint  fill  = _look->paints.body;
    const struct dj_scene2d_paint  line  =
        (node->active)
        ? _look->paints.active
        : (node->picked)
        ? _look->paints.picked
        : _look->paints.outline;
    struct dj_scene2d_item*        group = d_scene2d_begin(_scene,
                                                           node->ref,
                                                           node->at.x,
                                                           node->at.y);

    group->role = _look->roles.node;
    group->hit  = (node->ref != 0u);

    if (_nodes->how.pills)
    {
        d_internal_nodes2d_pill(_nodes,
                                node,
                                _look,
                                _scene);
        d_scene2d_end(_scene);

        return;
    }

    struct dj_scene2d_item* body = d_scene2d_rect(_scene,
                                                  0.0,
                                                  0.0,
                                                  node->size.x,
                                                  node->size.y,
                                                  sizes->radius);

    body->fill   = d_scene2d_shade(_scene,
                                   d_color_rgba_u8_lighten(fill.color,
                                                           2.5),
                                   0u,
                                   fill.color,
                                   fill.token,
                                   false);
    body->stroke = d_scene2d_stroke_of(line,
                                       ( (node->active) ||
                                         (node->picked) ) ? 2.0 : 1.0);
    body->role   = _look->roles.body;

    if (_nodes->how.shadows)
    {
        d_scene2d_shadow(_scene,
                         body,
                         0.0,
                         4.0,
                         7.0,
                         _look->paints.shadow);
    }

    d_internal_nodes2d_header(_nodes,
                              node,
                              _look,
                              _scene);

    for (uint32_t at = 0u; ( (!node->shut) &&
                             (at < node->row_count) ); ++at)
    {
        d_nodes2d_internal_row(_nodes,
                               node,
                               at,
                               _look,
                               _scene);
    }

    for (uint32_t at = 0u; at < node->socket_count; ++at)
    {
        const struct dj_nodes2d_socket* socket = &node->sockets[at];
        struct dj_scene2d_item*         item   = d_nodes2d_draw_socket(
            socket->shape,
            socket->paint,
            _look->paints.socket_line,
            socket->at,
            sizes->socket,
            (node->shut) ? (sizes->socket * 2.0) : (sizes->row + 4.0),
            _scene);

        item->role = _look->roles.socket;
        item->ref  = socket->ref;
        item->hit  = (socket->ref != 0u);
    }

    d_scene2d_end(_scene);

    return;
}

/*
d_nodes2d_draw
  In that order.
*/
void
d_nodes2d_draw(
    const struct dj_nodes2d*      _nodes,
    const struct dj_nodes2d_look* _look,
    struct dj_scene2d*            _scene
)
{
    d_scene2d_begin(_scene,
                    0u,
                    0.0,
                    0.0);

    for (uint32_t at = 0u; at < _nodes->frame_count; ++at)
    {
        d_nodes2d_draw_frame(_nodes,
                             at,
                             _look,
                             _scene);
    }

    d_scene2d_end(_scene);
    d_scene2d_begin(_scene,
                    0u,
                    0.0,
                    0.0);

    for (uint32_t at = 0u; at < _nodes->link_count; ++at)
    {
        d_nodes2d_draw_link(_nodes,
                            at,
                            _look,
                            _scene);
    }

    d_scene2d_end(_scene);
    d_scene2d_begin(_scene,
                    0u,
                    0.0,
                    0.0);

    for (uint32_t at = 0u; at < _nodes->node_count; ++at)
    {
        d_nodes2d_draw_node(_nodes,
                            at,
                            _look,
                            _scene);
    }

    d_scene2d_end(_scene);

    return;
}
