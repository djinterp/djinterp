/*******************************************************************************
* djinterp [render]                                             diagram2d_draw.c
*
*   Nodes, links and words in a scene (diagram2d_draw.h).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/render/c/diagram2d_draw.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/render/c/diagram2d_draw.h"  // its header
// std
#include <stdbool.h>  // bool
#include <stddef.h>   // NULL
#include <string.h>   // strlen
// djinterp
#include "../../../../../inc/djinterp/c/util/color/color_mix.h"  // d_color_rgba_u8_mix
#include "../../../../../inc/djinterp/modules/render/c/palette2d.h"  // d_palette2d_series
#include "../../../../../inc/djinterp/modules/render/c/path2d.h"  // d_path2d_release


//==============================================================================
// 1.  ONE BY ONE
//==============================================================================

/*
d_diagram2d_outline
  By what it is drawn as.
*/
struct dj_scene2d_stroke
d_diagram2d_outline(
    const struct dj_diagram2d* _diagram,
    uint32_t                   _node,
    const struct dj_look2d*    _look
)
{
    const struct dj_scene2d_paint own = _diagram->nodes[_node].paint;

    if (_diagram->how.dots)
    {
        return d_scene2d_stroke_of(_look->paper,
                                   _diagram->how.ring);
    }

    return d_scene2d_stroke_of(
               (own.kind != D_SCENE2D_PAINT_NONE) ? own : _look->axis,
               1.5);
}

/*
d_diagram2d_draw_body
  A circle, or a box with round corners.
*/
struct dj_scene2d_item*
d_diagram2d_draw_body(
    const struct dj_diagram2d* _diagram,
    uint32_t                   _node,
    const struct dj_look2d*    _look,
    struct dj_scene2d_stroke   _stroke,
    struct dj_scene2d*         _scene
)
{
    const struct dj_diagram2d_node* node    = &_diagram->nodes[_node];
    const struct dj_point2d         half    = node->half;
    const bool                      colored =
        (node->paint.kind != D_SCENE2D_PAINT_NONE);
    struct dj_scene2d_item*         body    = NULL;

    if (_diagram->how.dots)
    {
        body       = d_scene2d_circle(_scene,
                                      0.0,
                                      0.0,
                                      half.x);
        body->fill = (colored) ? node->paint : d_scene2d_paint_solid(
                                                   d_palette2d_series(
                                                       &_look->palette,
                                                       0u),
                                                   0u);
    }
    else
    {
        body       = d_scene2d_rect(_scene,
                                    -half.x,
                                    -half.y,
                                    half.x * 2.0,
                                    half.y * 2.0,
                                    8.0);
        body->fill = d_scene2d_paint_solid(d_color_rgba_u8_mix(
            _look->palette.paper,
            (colored) ? node->paint.color : _look->palette.ink,
            (colored) ? 0.16 : 0.06),
                                           0u);
    }

    body->stroke = _stroke;
    body->role   = _look->roles.mark;

    return body;
}

/*
d_diagram2d_draw_label
  Anchored at the end that is nearer the dot.
*/
struct dj_scene2d_item*
d_diagram2d_draw_label(
    const struct dj_diagram2d* _diagram,
    uint32_t                   _node,
    const struct dj_look2d*    _look,
    struct dj_scene2d*         _scene
)
{
    const struct dj_diagram2d_node* node   = &_diagram->nodes[_node];
    const double                    size   = _diagram->how.text;
    const double                    x0     = node->words.x0 - node->at.x;
    const double                    x1     = node->words.x1 - node->at.x;
    const double                    y1     = node->words.y1 - node->at.y;
    const enum dj_scene2d_anchor    anchor =
        (x0 > 0.0)
        ? D_SCENE2D_ANCHOR_START
        : (x1 < 0.0)
        ? D_SCENE2D_ANCHOR_END
        : D_SCENE2D_ANCHOR_MIDDLE;
    const double                    x      =
        (anchor == D_SCENE2D_ANCHOR_START)
        ? x0
        : (anchor == D_SCENE2D_ANCHOR_END)
        ? x1
        : ((x0 + x1) / 2.0);
    struct dj_scene2d_item*         words  = NULL;

    if (!_diagram->how.dots)
    {
        words = d_scene2d_text(_scene,
                               0.0,
                               size * 0.36,
                               node->label,
                               strlen(node->label),
                               size,
                               600,
                               D_SCENE2D_ANCHOR_MIDDLE);
    }
    else if (x0 < x1)
    {
        struct dj_scene2d_item* paper = d_scene2d_rect(_scene,
                                                       x0 - 2.0,
                                                       y1 - size,
                                                       (x1 - x0) + 4.0,
                                                       size + 1.0,
                                                       3.0);

        paper->fill    = _look->paper;
        paper->opacity = 0.72;
        words          = d_scene2d_text(_scene,
                                        x,
                                        y1 - (size * 0.14),
                                        node->label,
                                        strlen(node->label),
                                        size,
                                        400,
                                        anchor);
    }

    if (words)
    {
        words->fill = _look->ink;
        words->role = _look->roles.label;
    }

    return words;
}

/*
d_diagram2d_draw_words
  On a little paper, for the line runs under them.
*/
struct dj_scene2d_item*
d_diagram2d_draw_words(
    const struct dj_diagram2d* _diagram,
    uint32_t                   _link,
    const struct dj_look2d*    _look,
    uint32_t                   _ref,
    struct dj_scene2d*         _scene
)
{
    const struct dj_diagram2d_spot* spot  = &_diagram->links[_link].words;
    const char*                     label = _diagram->links[_link].label;
    const double                    size  =
        _diagram->how.text * D_DIAGRAM2D_WORDS_SIZE;

    if (!spot->shown)
    {
        return NULL;
    }

    d_scene2d_begin(_scene,
                    _ref,
                    spot->at.x,
                    spot->at.y);

    // with room about them on their own line, and close beside it
    const double            more  = (spot->over) ? 4.0 : 1.0;
    const double            high  = (spot->over) ? (size * 0.75) : spot->half.y;
    struct dj_scene2d_item* paper = d_scene2d_rect(
                                        _scene,
                                        spot->off.x - spot->half.x - more,
                                        spot->off.y - high,
                                        (spot->half.x + more) * 2.0,
                                        high * 2.0,
                                        more);

    paper->fill    = _look->paper;
    paper->opacity = (spot->over) ? 0.86 : 0.72;

    struct dj_scene2d_item* words = d_scene2d_text(_scene,
                                                   spot->off.x,
                                                   spot->off.y + (size * 0.35),
                                                   label,
                                                   strlen(label),
                                                   size,
                                                   400,
                                                   D_SCENE2D_ANCHOR_MIDDLE);

    words->fill = _look->quiet;
    d_scene2d_end(_scene);

    return words;
}


//==============================================================================
// 2.  ALL OF IT
//==============================================================================

/*
d_diagram2d_draw
  What is before what: the words on the links, and the nodes on all.
*/
void
d_diagram2d_draw(
    const struct dj_diagram2d* _diagram,
    const struct dj_look2d*    _look,
    struct dj_scene2d*         _scene
)
{
    for (uint32_t at = 0u; at < _diagram->link_count; ++at)
    {
        struct dj_diagram2d_wire wire;  // filled before it is read

        d_diagram2d_wire(_diagram,
                         at,
                         &wire);

        struct dj_scene2d_item* line = d_scene2d_path(_scene,
                                                      &wire.path);

        line->stroke = _diagram->links[at].stroke;
        line->role   = _look->roles.link;
        line->ref    = _diagram->links[at].ref;
        line->hit    = (line->ref != 0u);
        d_path2d_release(&wire.path);
    }

    for (uint32_t at = 0u; at < _diagram->link_count; ++at)
    {
        (void)d_diagram2d_draw_words(_diagram,
                                     at,
                                     _look,
                                     0u,
                                     _scene);
    }

    for (uint32_t at = 0u; at < _diagram->node_count; ++at)
    {
        const struct dj_diagram2d_node* node = &_diagram->nodes[at];

        struct dj_scene2d_item* group = d_scene2d_begin(_scene,
                                                        node->ref,
                                                        node->at.x,
                                                        node->at.y);

        group->role = _look->roles.node;
        group->hit  = (node->ref != 0u);
        (void)d_diagram2d_draw_body(_diagram,
                                    at,
                                    _look,
                                    d_diagram2d_outline(_diagram,
                                                        at,
                                                        _look),
                                    _scene);
        (void)d_diagram2d_draw_label(_diagram,
                                     at,
                                     _look,
                                     _scene);
        d_scene2d_end(_scene);
    }

    return;
}
