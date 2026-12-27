/*******************************************************************************
* djinterp [render]                                                     arcs2d.c
*
*   Dots in a row, their names, and arcs (arcs2d.h).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/render/c/arcs2d.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/render/c/arcs2d.h"  // its header
// std
#include <math.h>    // fabs, fmax, fmin, sqrt
#include <stddef.h>  // NULL, size_t
#include <stdlib.h>  // calloc, free
#include <string.h>  // strlen
// djinterp
#include "../../../../../inc/djinterp/modules/render/c/path2d.h"  // dj_path2d
#include "../../../../../inc/djinterp/modules/render/c/text2d.h"  // d_text2d_width


//==============================================================================
// 1.  A ROW
//==============================================================================

// REACH_MOST, BARBS, NAME_MOST
//   constants: how far out an arc goes at the most, how long an arrow's barbs
// are, and how wide a name may be.
#define REACH_MOST 340.0
#define BARBS      7.0
#define NAME_MOST  180.0

/**
 * @brief A place in the picture. Everything is reckoned for a row that goes
 *        down, its arcs to the right; one that goes right is it turned over.
 *
 * @param[in] _row    the row.
 * @param[in] _along  how far along the row.
 * @param[in] _out    how far out from it, to where the arcs are.
 * @return it.
 */
static
struct dj_point2d
d_internal_arcs2d_point(
    const struct dj_arcs2d* _row,
    double                  _along,
    double                  _out
)
{
    const struct dj_point2d down  = { _out, _along };
    const struct dj_point2d right = { _along, -_out };

    return (_row->how.across) ? right : down;
}

/**
 * @brief Says how large each thing is, how far apart they stand, and where.
 *
 * @param[in,out] _row   the row, its order known.
 * @param[in]     _text  how large the names are.
 */
static
void
d_internal_arcs2d_place(
    struct dj_arcs2d* _row,
    double            _text
)
{
    double heaviest = 0.0;

    for (uint32_t at = 0u; at < _row->node_count; ++at)
    {
        heaviest = fmax(heaviest,
                        _row->nodes[at].weight);
    }

    _row->step = _text + 10.0;

    for (uint32_t at = 0u; at < _row->node_count; ++at)
    {
        struct dj_diagram2d_node* node  = &_row->nodes[at];
        const double              share =
            (heaviest > 0.0) ? (sqrt(node->weight / heaviest) * 7.0) : 0.0;

        node->half.x = 4.5 + share;
        node->half.y = node->half.x;
        _row->step   = fmax(_row->step,
                            (node->half.x * 2.0) + 4.0);
    }

    for (uint32_t place = 0u; place < _row->node_count; ++place)
    {
        _row->places[_row->order[place]]   = place;
        _row->nodes[_row->order[place]].at = d_internal_arcs2d_point(
                                                 _row,
                                                 (double)place * _row->step,
                                                 0.0);
    }

    return;
}

/**
 * @brief Says what all of a row is in: its names, its things and its arcs.
 *
 * @param[in] _row   the row.
 * @param[in] _text  how large the names are.
 * @return it.
 */
static
struct dj_rect2d
d_internal_arcs2d_box(
    const struct dj_arcs2d* _row,
    double                  _text
)
{
    const double along =
        (double)((_row->node_count > 0u)
                 ? (_row->node_count - 1u)
                 : 0u) * _row->step;
    double       names = 0.0;
    double       reach = 24.0;

    for (uint32_t at = 0u; at < _row->node_count; ++at)
    {
        const struct dj_diagram2d_node* node = &_row->nodes[at];
        const double                    wide = fmin(d_text2d_width(
                                                        node->label,
                                                        strlen(node->label),
                                                        _text,
                                                        400),
                                                    NAME_MOST);

        names = fmax(names,
                     wide + node->half.x + 9.0);
    }

    for (uint32_t at = 0u; at < _row->link_count; ++at)
    {
        const double from = (double)_row->places[_row->links[at].from];
        const double to   = (double)_row->places[_row->links[at].to];

        reach = fmax(reach,
                     fmin(fabs(to - from) * _row->step / 2.0,
                          REACH_MOST) + 16.0);
    }

    if (_row->how.across)
    {
        // names aslant, up to the thing each is of
        return d_rect2d_make(-names * 0.6,
                             -reach,
                             (names * 0.6) + along + 16.0,
                             reach + (names * 0.84) + 8.0);
    }

    return d_rect2d_make(-names,
                         -12.0,
                         names + reach,
                         along + 24.0);
}

/*
d_arcs2d_lay
  Places first, for an arc is from one to another.
*/
bool
d_arcs2d_lay(
    struct dj_arcs2d*               _out,
    struct dj_diagram2d_node*       _nodes,
    uint32_t                        _node_count,
    const struct dj_diagram2d_link* _links,
    uint32_t                        _link_count,
    const uint32_t*                 _order,
    const struct dj_look2d*         _look,
    const struct dj_arcs2d_options* _options
)
{
    if (_options)
    {
        _out->how = *_options;
    }
    else
    {
        d_arcs2d_options_init(&_out->how);
    }

    _out->nodes      = _nodes;
    _out->node_count = _node_count;
    _out->links      = _links;
    _out->link_count = _link_count;
    _out->step       = 0.0;
    _out->box        = d_rect2d_none();
    _out->places     = (uint32_t*)calloc(((size_t)_node_count * 2u) + 1u,
                                         sizeof(uint32_t));
    _out->order      = NULL;

    if (!_out->places)
    {
        return false;
    }

    _out->order = _out->places + _node_count;

    for (uint32_t at = 0u; at < _node_count; ++at)
    {
        _out->order[at] = (_order) ? _order[at] : at;
    }

    d_internal_arcs2d_place(_out,
                            _look->text);
    _out->box = d_internal_arcs2d_box(_out,
                                      _look->text);

    return true;
}

/*
d_arcs2d_release
  One block.
*/
void
d_arcs2d_release(
    struct dj_arcs2d* _row
)
{
    free(_row->places);
    _row->places = NULL;
    _row->order  = NULL;

    return;
}


//==============================================================================
// 2.  DRAWING IT
//==============================================================================

/**
 * @brief Makes an arc's line, and its arrow.
 *
 * @param[in]     _row   the row.
 * @param[in]     _link  the line.
 * @param[in,out] _path  the path.
 */
static
void
d_internal_arcs2d_path(
    const struct dj_arcs2d*         _row,
    const struct dj_diagram2d_link* _link,
    struct dj_path2d*               _path
)
{
    // two cubics that are an arc of an ellipse to a thousandth
    const double            lean   = 0.5522847498;
    const double            from   =
        (double)_row->places[_link->from] * _row->step;
    const double            to     =
        (double)_row->places[_link->to] * _row->step;
    const double            start  = _row->nodes[_link->from].half.x + 2.0;
    const double            end    = _row->nodes[_link->to].half.x + 2.0;
    const double            half   = fabs(to - from) / 2.0;
    const double            reach  = fmin(half,
                                          REACH_MOST);
    const double            middle = (from + to) / 2.0;
    const double            way    = (to > from) ? 1.0 : -1.0;
    const struct dj_point2d a      = d_internal_arcs2d_point(_row,
                                                             from,
                                                             start);
    const struct dj_point2d c1     = d_internal_arcs2d_point(
                                         _row,
                                         from,
                                         start + (reach * lean));
    const struct dj_point2d c2     = d_internal_arcs2d_point(
                                         _row,
                                         middle - (way * half * lean),
                                         start + reach);
    const struct dj_point2d top    = d_internal_arcs2d_point(_row,
                                                             middle,
                                                             start + reach);
    const struct dj_point2d c3     = d_internal_arcs2d_point(
                                         _row,
                                         middle + (way * half * lean),
                                         start + reach);
    const struct dj_point2d c4     = d_internal_arcs2d_point(
                                         _row,
                                         to,
                                         end + (reach * lean));
    const struct dj_point2d b      = d_internal_arcs2d_point(_row,
                                                             to,
                                                             end);

    d_path2d_move_to(_path,
                     a.x,
                     a.y);
    d_path2d_cubic_to(_path,
                      c1.x,
                      c1.y,
                      c2.x,
                      c2.y,
                      top.x,
                      top.y);
    d_path2d_cubic_to(_path,
                      c3.x,
                      c3.y,
                      c4.x,
                      c4.y,
                      b.x,
                      b.y);

    if (_row->how.arrows)
    {
        const struct dj_point2d left  = d_internal_arcs2d_point(
                                            _row,
                                            to - (BARBS * 0.46),
                                            end + (BARBS * 0.89));
        const struct dj_point2d right = d_internal_arcs2d_point(
                                            _row,
                                            to + (BARBS * 0.46),
                                            end + (BARBS * 0.89));

        d_path2d_move_to(_path,
                         left.x,
                         left.y);
        d_path2d_line_to(_path,
                         b.x,
                         b.y);
        d_path2d_line_to(_path,
                         right.x,
                         right.y);
    }

    return;
}

/**
 * @brief Draws a thing and its name.
 *
 * @param[in]     _row    the row.
 * @param[in]     _node   the thing.
 * @param[in]     _look   what it looks like.
 * @param[in,out] _scene  the scene.
 */
static
void
d_internal_arcs2d_node(
    const struct dj_arcs2d*         _row,
    const struct dj_diagram2d_node* _node,
    const struct dj_look2d*         _look,
    struct dj_scene2d*              _scene
)
{
    const double radius = _node->half.x;
    const bool   own    = (_node->paint.kind != D_SCENE2D_PAINT_NONE);
    const double x      = (_row->how.across) ? 0.0 : (-radius - 7.0);

    struct dj_scene2d_item* group = d_scene2d_begin(_scene,
                                                    _node->ref,
                                                    _node->at.x,
                                                    _node->at.y);

    group->role = _look->roles.node;
    group->hit  = (_node->ref != 0u);

    struct dj_scene2d_item* dot = d_scene2d_circle(_scene,
                                                   0.0,
                                                   0.0,
                                                   radius);

    dot->fill   = (own) ? _node->paint : d_look2d_series(_look,
                                                         0u);
    dot->stroke = d_scene2d_stroke_of(_look->paper,
                                      2.0);
    dot->role   = _look->roles.mark;

    if (_row->how.across)
    {
        d_scene2d_transform(_scene,
                            d_scene2d_begin(_scene,
                                            0u,
                                            2.0,
                                            radius + 6.0),
                            d_affine2d_make_rotate(-0.95));
    }

    struct dj_scene2d_item* name = d_scene2d_text_within(_scene,
                                                         x,
                                                         _look->text * 0.36,
                                                         _node->label,
                                                         strlen(_node->label),
                                                         _look->text,
                                                         400,
                                                         D_SCENE2D_ANCHOR_END,
                                                         NAME_MOST);

    name->fill = _look->ink;
    name->role = _look->roles.label;

    if (_row->how.across)
    {
        d_scene2d_end(_scene);
    }

    d_scene2d_end(_scene);

    return;
}

/*
d_arcs2d_draw
  In the order of the row.
*/
void
d_arcs2d_draw(
    const struct dj_arcs2d* _row,
    const struct dj_look2d* _look,
    struct dj_scene2d*      _scene
)
{
    for (uint32_t at = 0u; at < _row->link_count; ++at)
    {
        const struct dj_diagram2d_link* link = &_row->links[at];
        struct dj_path2d                path;  // filled before it is read

        // one that goes nowhere is no arc
        if (link->from == link->to)
        {
            continue;
        }

        d_path2d_init(&path);
        d_internal_arcs2d_path(_row,
                               link,
                               &path);

        struct dj_scene2d_item* line = d_scene2d_path(_scene,
                                                      &path);

        d_path2d_release(&path);
        line->stroke  = link->stroke;
        line->opacity = 0.6;
        line->role    = _look->roles.link;
        line->ref     = link->ref;
        line->hit     = (link->ref != 0u);
    }

    for (uint32_t place = 0u; place < _row->node_count; ++place)
    {
        d_internal_arcs2d_node(_row,
                               &_row->nodes[_row->order[place]],
                               _look,
                               _scene);
    }

    return;
}
