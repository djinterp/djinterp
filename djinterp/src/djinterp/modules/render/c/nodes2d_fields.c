/*******************************************************************************
* djinterp [render]                                             nodes2d_fields.c
*
*   The rows of a node (nodes2d_fields.h).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/render/c/nodes2d_fields.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "./nodes2d_fields.h"  // corresponding header
// std
#include <math.h>     // fmax, fmin
#include <stdbool.h>  // bool
#include <stddef.h>   // NULL, size_t
#include <string.h>   // strlen
// djinterp
#include "../../../../../inc/djinterp/modules/render/c/path2d.h"  // d_path2d_init
#include "../../../../../inc/djinterp/modules/render/c/text2d.h"  // d_text2d_width


//==============================================================================
// 1.  ROWS
//==============================================================================

// ROUND
//   constant: how round a field's corners are.
#define ROUND 4.0

// dj_internal_nodes2d_field
//   struct: a row being drawn: whose it is, and all that is read for it.
struct dj_internal_nodes2d_field
{
    const struct dj_nodes2d*       nodes;
    const struct dj_nodes2d_node*  node;
    const struct dj_nodes2d_row*   row;
    const struct dj_nodes2d_sizes* sizes;
    const struct dj_nodes2d_look*  look;
    struct dj_scene2d*             scene;
    double                         base;  // its text's baseline
};

/**
 * @brief Adds words, cut to the room they have.
 *
 * @param[in,out] _field   the row.
 * @param[in]     _x       where they are, across.
 * @param[in]     _text    the words.
 * @param[in]     _weight  their weight.
 * @param[in]     _anchor  which end of them is there.
 * @param[in]     _room    the widest they may be.
 * @return the item; NULL where not a letter has room.
 */
static
struct dj_scene2d_item*
d_internal_nodes2d_say(
    struct dj_internal_nodes2d_field* _field,
    double                            _x,
    const char*                       _text,
    int                               _weight,
    enum dj_scene2d_anchor            _anchor,
    double                            _room
)
{
    const double size   = _field->sizes->text;
    const size_t length = strlen(_text);
    bool         cut    = false;
    const size_t kept   = d_text2d_fit(_text,
                                       length,
                                       size,
                                       _room,
                                       _weight,
                                       &cut);

    // the mark that more was there says nothing by itself
    if ( (cut) &&
         (kept == 0u) )
    {
        return NULL;
    }

    return d_scene2d_text_within(_field->scene,
                                 _x,
                                 _field->base,
                                 _text,
                                 length,
                                 size,
                                 _weight,
                                 _anchor,
                                 _room);
}

/**
 * @brief Adds a name, which says where it came from.
 *
 * @param[in,out] _field   the row.
 * @param[in]     _x       where it is, across.
 * @param[in]     _text    the name.
 * @param[in]     _paint   its colour.
 * @param[in]     _anchor  which end of it is there.
 * @param[in]     _room    the widest it may be.
 */
static
void
d_internal_nodes2d_label(
    struct dj_internal_nodes2d_field* _field,
    double                            _x,
    const char*                       _text,
    struct dj_scene2d_paint           _paint,
    enum dj_scene2d_anchor            _anchor,
    double                            _room
)
{
    struct dj_scene2d_item* item = d_internal_nodes2d_say(_field,
                                                          _x,
                                                          _text,
                                                          400,
                                                          _anchor,
                                                          _room);

    if (item)
    {
        item->fill = _paint;
        item->role = _field->look->roles.text;
        item->key  = _field->row->key;
    }

    return;
}

/**
 * @brief Adds the name of a value and the value, at the two ends of their
 *        field: a long name gives way to the value, which is read first.
 *
 * @param[in,out] _field  the row.
 * @param[in]     _most   the widest the value may be.
 */
static
void
d_internal_nodes2d_pair(
    struct dj_internal_nodes2d_field* _field,
    double                            _most
)
{
    const struct dj_nodes2d_row* row   = _field->row;
    const double                 size  = _field->sizes->text;
    const double                 inset = _field->sizes->inset;
    const double                 full  =
        (_field->node->size.x - (inset * 2.0)) - 14.0;
    const double                 most  = fmin(_most,
                                              full);
    bool                         cut   = false;
    const size_t                 kept  = d_text2d_fit(row->value,
                                                      strlen(row->value),
                                                      size,
                                                      most,
                                                      500,
                                                      &cut);
    const double                 mark  = (cut) ? d_text2d_width(
                                                     D_TEXT2D_ELLIPSIS,
                                                     3u,
                                                     size,
                                                     500) : 0.0;
    const double                 wide  = d_text2d_width(row->value,
                                                        kept,
                                                        size,
                                                        500) + mark;

    d_internal_nodes2d_label(_field,
                             inset + 7.0,
                             row->label,
                             _field->look->paints.field_label,
                             D_SCENE2D_ANCHOR_START,
                             full - 8.0 - wide);

    struct dj_scene2d_item* value = d_internal_nodes2d_say(
                                        _field,
                                        (_field->node->size.x - inset) - 7.0,
                                        row->value,
                                        500,
                                        D_SCENE2D_ANCHOR_END,
                                        most);

    if (value)
    {
        value->fill = _field->look->paints.field_text;
        value->ref  = row->ref;
        value->role = _field->look->roles.value;
        value->hit  = (row->ref != 0u);
    }

    return;
}

/**
 * @brief Draws a field's box, in from the node's sides.
 *
 * @param[in,out] _field  the row.
 * @param[in]     _paint  its colour.
 * @return the item.
 */
static
struct dj_scene2d_item*
d_internal_nodes2d_box(
    struct dj_internal_nodes2d_field* _field,
    struct dj_scene2d_paint           _paint
)
{
    const double            inset = _field->sizes->inset;
    struct dj_scene2d_item* box   = d_scene2d_rect(
                                        _field->scene,
                                        inset,
                                        _field->row->y + 2.0,
                                        _field->node->size.x - (inset * 2.0),
                                        _field->row->height - 4.0,
                                        ROUND);

    box->fill   = _paint;
    box->stroke = d_scene2d_stroke_of(_field->look->paints.field_line,
                                      1.0);

    return box;
}

/**
 * @brief Draws a row that is a name alone: an output's at the right, any other
 *        at the left.
 *
 * @param[in,out] _field  the row.
 */
static
void
d_internal_nodes2d_bare(
    struct dj_internal_nodes2d_field* _field
)
{
    const bool   output = (_field->row->form == D_NODES2D_FORM_OUTPUT);
    const double in     = _field->sizes->inset + 4.0;

    d_internal_nodes2d_label(
        _field,
        (output) ? (_field->node->size.x - in) : in,
        _field->row->label,
        _field->look->paints.text,
        (output) ? D_SCENE2D_ANCHOR_END : D_SCENE2D_ANCHOR_START,
        _field->node->size.x - (in * 2.0));

    return;
}

/**
 * @brief Draws a number: its name and its value, and under them a bar as full
 *        as it is large, where it has a range.
 *
 * @param[in,out] _field  the row.
 */
static
void
d_internal_nodes2d_number(
    struct dj_internal_nodes2d_field* _field
)
{
    const struct dj_nodes2d_row* row   = _field->row;
    const double                 inset = _field->sizes->inset;
    const double                 full  = _field->node->size.x - (inset * 2.0);

    d_internal_nodes2d_box(_field,
                           _field->look->paints.field);

    if (row->form == D_NODES2D_FORM_SLIDER)
    {
        const double            share = fmin(fmax(row->share,
                                                  0.0),
                                             1.0);
        const double            end   = (share > 0.97) ? ROUND : 0.0;
        struct dj_scene2d_item* bar   = d_scene2d_rect(_field->scene,
                                                       inset,
                                                       row->y + 2.0,
                                                       full * share,
                                                       row->height - 4.0,
                                                       ROUND);

        d_scene2d_corners(_field->scene,
                          bar,
                          ROUND,
                          end,
                          end,
                          ROUND);
        bar->fill = _field->look->paints.slider;
        bar->ref  = row->bar;
        bar->role = _field->look->roles.bar;
    }

    d_internal_nodes2d_pair(_field,
                            full);

    return;
}

/**
 * @brief Draws one number of some that share a box.
 *
 * @param[in,out] _field  the row.
 * @param[in]     _first  whether it is the first of them.
 * @param[in]     _last   whether it is the last.
 */
static
void
d_internal_nodes2d_part(
    struct dj_internal_nodes2d_field* _field,
    bool                              _first,
    bool                              _last
)
{
    const double            top    = (_first) ? 1.0 : 0.0;
    const double            bottom = (_last) ? 1.0 : 0.0;
    struct dj_scene2d_item* box    = d_internal_nodes2d_box(
                                         _field,
                                         _field->look->paints.field);

    d_scene2d_corners(_field->scene,
                      box,
                      ROUND * top,
                      ROUND * top,
                      ROUND * bottom,
                      ROUND * bottom);
    box->y      = _field->row->y + top;
    box->height = _field->row->height - top - bottom;
    d_internal_nodes2d_pair(_field,
                            _field->node->size.x);

    return;
}

/**
 * @brief Draws a truth: a box, ticked or not, and its name.
 *
 * @param[in,out] _field  the row.
 */
static
void
d_internal_nodes2d_check(
    struct dj_internal_nodes2d_field* _field
)
{
    const struct dj_nodes2d_row*    row    = _field->row;
    const struct dj_nodes2d_paints* paints = &_field->look->paints;
    const double                    x      = _field->sizes->inset + 2.0;
    const double                    y      =
        row->y + ((row->height - 14.0) / 2.0);
    struct dj_scene2d_item*         box    = d_scene2d_rect(_field->scene,
                                                            x,
                                                            y,
                                                            14.0,
                                                            14.0,
                                                            3.0);

    box->fill   = (row->on) ? paints->check : paints->field;
    box->stroke = d_scene2d_stroke_of(paints->field_line,
                                      1.0);
    box->ref    = row->ref;
    box->role   = _field->look->roles.check;
    box->hit    = (row->ref != 0u);

    if (row->on)
    {
        const struct dj_point2d corners[3] =
            { { x + 3.2, y + 7.4 }, { x + 6.0, y + 10.2 },
              { x + 11.0, y + 4.2 } };
        struct dj_path2d        tick;  // filled before it is read

        d_path2d_init(&tick);
        d_path2d_add_polyline(&tick,
                              corners,
                              3u,
                              false);
        d_scene2d_path(_field->scene,
                       &tick)->stroke = d_scene2d_stroke_round(paints->tick,
                                                               1.8);
        d_path2d_release(&tick);
    }

    d_internal_nodes2d_label(
        _field,
        _field->sizes->inset + 23.0,
        row->label,
        paints->text,
        D_SCENE2D_ANCHOR_START,
        _field->node->size.x - (_field->sizes->inset * 2.0) - 27.0);

    return;
}

/**
 * @brief Draws a colour: its name, and a swatch of it.
 *
 * @param[in,out] _field  the row.
 */
static
void
d_internal_nodes2d_swatch(
    struct dj_internal_nodes2d_field* _field
)
{
    const struct dj_nodes2d_row* row   = _field->row;
    const double                 inset = _field->sizes->inset;
    const double                 width =
        (_field->node->size.x - (inset * 2.0)) * 0.46;

    d_internal_nodes2d_label(
        _field,
        inset + 4.0,
        row->label,
        _field->look->paints.text,
        D_SCENE2D_ANCHOR_START,
        _field->node->size.x - (inset * 2.0) - width - 10.0);

    struct dj_scene2d_item* swatch = d_scene2d_rect(
                                         _field->scene,
                                         _field->node->size.x - inset - width,
                                         row->y + 3.0,
                                         width,
                                         row->height - 6.0,
                                         ROUND);

    swatch->fill   = d_scene2d_paint_solid(row->color,
                                           0u);
    swatch->stroke = d_scene2d_stroke_of(_field->look->paints.field_line,
                                         1.0);
    swatch->ref    = row->ref;
    swatch->role   = _field->look->roles.swatch;
    swatch->hit    = (row->ref != 0u);

    return;
}

/**
 * @brief Draws one thing of a list: what is chosen, and a mark that there are
 *        others.
 *
 * @param[in,out] _field  the row.
 */
static
void
d_internal_nodes2d_menu(
    struct dj_internal_nodes2d_field* _field
)
{
    const double            x          =
        (_field->node->size.x - _field->sizes->inset) - 12.0;
    const double            y          =
        _field->row->y + (_field->row->height / 2.0);
    const struct dj_point2d corners[3] =
        { { x - 3.5, y - 1.8 }, { x, y + 1.8 }, { x + 3.5, y - 1.8 } };
    struct dj_path2d        mark;  // filled before it is read

    d_internal_nodes2d_box(_field,
                           _field->look->paints.menu);
    d_internal_nodes2d_label(_field,
                             _field->sizes->inset + 8.0,
                             _field->row->value,
                             _field->look->paints.field_text,
                             D_SCENE2D_ANCHOR_START,
                             x - 8.0 - (_field->sizes->inset + 8.0));
    d_path2d_init(&mark);
    d_path2d_add_polyline(&mark,
                          corners,
                          3u,
                          false);
    d_scene2d_path(_field->scene,
                   &mark)->stroke = d_scene2d_stroke_round(
                                        _field->look->paints.field_label,
                                        1.4);
    d_path2d_release(&mark);

    return;
}

/**
 * @brief Draws words: their name, and as much of them as half the node holds.
 *
 * @param[in,out] _field  the row.
 */
static
void
d_internal_nodes2d_words(
    struct dj_internal_nodes2d_field* _field
)
{
    d_internal_nodes2d_box(_field,
                           _field->look->paints.field);
    d_internal_nodes2d_pair(_field,
                            _field->node->size.x * 0.5);

    return;
}

/*
d_nodes2d_internal_row
  What is typed only where the nodes show it.
*/
void
d_nodes2d_internal_row(
    const struct dj_nodes2d*      _nodes,
    const struct dj_nodes2d_node* _node,
    uint32_t                      _at,
    const struct dj_nodes2d_look* _look,
    struct dj_scene2d*            _scene
)
{
    const struct dj_nodes2d_row*     row    = &_node->rows[_at];
    const bool                       first  =
        ( (_at == 0u) ||
          (_node->rows[_at - 1u].form != D_NODES2D_FORM_PART) );
    const bool                       last   =
        ( ((_at + 1u) == _node->row_count) ||
          (row[1].form != D_NODES2D_FORM_PART) );
    const bool                       values = _nodes->how.values;
    struct dj_internal_nodes2d_field field;  // filled before it is read

    field.nodes = _nodes;
    field.node  = _node;
    field.row   = row;
    field.sizes = &_nodes->how.sizes;
    field.look  = _look;
    field.scene = _scene;
    field.base  = row->y + (row->height / 2.0) + (field.sizes->text * 0.36);

    switch (row->form)
    {
        case D_NODES2D_FORM_MENU:
            d_internal_nodes2d_menu(&field);

            break;

        case D_NODES2D_FORM_CHECK:
            d_internal_nodes2d_check(&field);

            break;

        case D_NODES2D_FORM_COLOR:
            d_internal_nodes2d_swatch(&field);

            break;

        case D_NODES2D_FORM_PART:
            if (values)
            {
                d_internal_nodes2d_part(&field,
                                        first,
                                        last);
            }

            break;

        case D_NODES2D_FORM_NUMBER:
        case D_NODES2D_FORM_SLIDER:
        case D_NODES2D_FORM_TEXT:
            if (!values)
            {
                d_internal_nodes2d_bare(&field);
            }
            else if (row->form == D_NODES2D_FORM_TEXT)
            {
                d_internal_nodes2d_words(&field);
            }
            else
            {
                d_internal_nodes2d_number(&field);
            }

            break;

        case D_NODES2D_FORM_OUTPUT:
        case D_NODES2D_FORM_LABEL:
        case D_NODES2D_FORM_GROUP:
            d_internal_nodes2d_bare(&field);

            break;
    }

    return;
}
