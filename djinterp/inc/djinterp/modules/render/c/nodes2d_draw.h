/*******************************************************************************
* djinterp [render]                                               nodes2d_draw.h
*
* Nodes with sockets (nodes2d.h), drawn: a canvas with its grid, frames, links
* and nodes, all at once or a part at a time. What each part of them is coloured
* with is a look of their own, made from a picture's look (look2d.h) or set
* paint by paint.
*   A node is a group at its near corner, so a program that moves one moves
* that. A value has a field about it as a control would, and the scene says
* which it is by the row's ref.
*
* HOW TO USE
* ----------
*     struct dj_nodes2d_look ink = d_nodes2d_look_of(&look);
*
*     d_scene2d_set_view(&scene, nodes.box.x0 - 40.0, ...);
*     d_nodes2d_draw_canvas(&ink, D_NODES2D_GRID_DOTS, 25.0,
*                           d_scene2d_view(&scene), 0u, &scene);
*     d_nodes2d_draw(&nodes, &ink, &scene);
*
* OPTIONS
* -------
*   D_NODES2D_GRID_LINES, _DOTS or _NONE, for the canvas; and the nodes' own, in
* nodes2d_options.h.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/render/c/nodes2d_draw.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  A LOOK
    ------
    1.  What it is
         1.  dj_nodes2d_paints
         2.  dj_nodes2d_roles
         3.  dj_nodes2d_look
    2.  Making one
         1.  d_nodes2d_look_of
2.  DRAWING THEM
    ------------
    1.  The canvas
         1.  dj_nodes2d_grid
         2.  d_nodes2d_draw_canvas
    2.  Frames and links
         1.  d_nodes2d_draw_frame
         2.  d_nodes2d_draw_link
    3.  A node
         1.  d_nodes2d_draw_socket
         2.  d_nodes2d_draw_node
    4.  All of them
         1.  d_nodes2d_draw
*/

#ifndef DJINTERP_C_RENDER_NODES2D_DRAW_H
#define DJINTERP_C_RENDER_NODES2D_DRAW_H 1

// djinterp
#include "../../../c/djinterp.h"              // framework root
#include "../../../c/util/color/color_rgb.h"  // dj_color_rgba_u8
#include "./affine2d.h"                       // dj_rect2d
#include "./look2d.h"                         // dj_look2d
#include "./nodes2d.h"                        // dj_nodes2d
#include "./scene2d.h"                        // dj_scene2d
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  A LOOK
//==============================================================================

// 1.1    What it is
//------------------------------------------------------------------------------
// 1.1.1
// dj_nodes2d_paints
//   struct: what each part of nodes is coloured with.
struct dj_nodes2d_paints
{
    struct dj_scene2d_paint canvas;       // what is behind them
    struct dj_scene2d_paint grid;         // the lines on it, and
    struct dj_scene2d_paint major;        // every fifth
    struct dj_scene2d_paint body;         // a node's
    struct dj_scene2d_paint outline;      // the line about it;
    struct dj_scene2d_paint picked;       // where it is picked;
    struct dj_scene2d_paint active;       // and picked last
    struct dj_scene2d_paint light;        // a name on a dark header, and
    struct dj_scene2d_paint dark;         // on a light one
    struct dj_scene2d_paint text;         // the name of a row
    struct dj_scene2d_paint field;        // the box of a value
    struct dj_scene2d_paint field_line;   // the line about it
    struct dj_scene2d_paint field_label;  // a name in it
    struct dj_scene2d_paint field_text;   // a value in it
    struct dj_scene2d_paint menu;         // the box of a choice
    struct dj_scene2d_paint slider;       // a slider's bar
    struct dj_scene2d_paint check;        // the box of a truth that is one
    struct dj_scene2d_paint tick;         // and what is in it
    struct dj_scene2d_paint socket_line;  // the line about a socket
    struct dj_scene2d_paint under;        // what sets a link off what it
                                          // crosses
    struct dj_scene2d_paint frame_text;   // the name of a frame
    struct dj_color_rgba_u8 shadow;       // under a node
};

// 1.1.2
// dj_nodes2d_roles
//   struct: what the parts of nodes are, for a program that asks a scene: its
// own numbers; 0 for nothing.
struct dj_nodes2d_roles
{
    uint32_t canvas;
    uint32_t grid;
    uint32_t frame;
    uint32_t link;
    uint32_t under;   // the wider line under one
    uint32_t node;
    uint32_t body;
    uint32_t header;
    uint32_t title;   // a node's name
    uint32_t text;    // any other
    uint32_t socket;
    uint32_t value;   // a number or words
    uint32_t bar;     // a slider's
    uint32_t check;
    uint32_t swatch;  // a colour's
};

// 1.1.3
// dj_nodes2d_look
//   struct: how nodes look.
struct dj_nodes2d_look
{
    struct dj_nodes2d_paints paints;
    struct dj_nodes2d_roles  roles;
};

// 1.2    Making one
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief How nodes look in a picture that looks so, no part of them with a
 *        role.
 *
 * @param[in] _look  the picture's look.
 * @return it.
 */
struct dj_nodes2d_look
d_nodes2d_look_of(
    const struct dj_look2d* _look
);


//==============================================================================
// 2.  DRAWING THEM
//==============================================================================

// 2.1    The canvas
//------------------------------------------------------------------------------
// 2.1.1
// dj_nodes2d_grid
//   enum: what is on a canvas.
enum dj_nodes2d_grid
{
    D_NODES2D_GRID_NONE  = 0,
    D_NODES2D_GRID_LINES = 1,
    D_NODES2D_GRID_DOTS  = 2
};

// 2.1.2
/**
 * @brief Draws a canvas, and a grid on it whose every fifth line is stronger.
 *
 * @param[in]     _look   what they look like.
 * @param[in]     _grid   what is on it.
 * @param[in]     _step   how far apart its lines are, above 0.
 * @param[in]     _box    where it is.
 * @param[in]     _ref    what it is called in a scene; 0 for nothing.
 * @param[in,out] _scene  the scene.
 */
void
d_nodes2d_draw_canvas(
    const struct dj_nodes2d_look* _look,
    enum dj_nodes2d_grid          _grid,
    double                        _step,
    struct dj_rect2d              _box,
    uint32_t                      _ref,
    struct dj_scene2d*            _scene
);

// 2.2    Frames and links
//------------------------------------------------------------------------------
// 2.2.1
/**
 * @brief Draws a frame: a pane under its nodes, and its name over them. One of
 *        no nodes is not drawn.
 *
 * @param[in]     _nodes  the nodes, laid out.
 * @param[in]     _at     which.
 * @param[in]     _look   what they look like.
 * @param[in,out] _scene  the scene.
 */
void
d_nodes2d_draw_frame(
    const struct dj_nodes2d*      _nodes,
    uint32_t                      _at,
    const struct dj_nodes2d_look* _look,
    struct dj_scene2d*            _scene
);

// 2.2.2
/**
 * @brief Draws a link: over a wider line that sets it off what it crosses, in
 *        dashes where it carries one for each of many things. A pill's is one
 *        round line.
 *
 * @param[in]     _nodes  the nodes, laid out.
 * @param[in]     _at     which.
 * @param[in]     _look   what they look like.
 * @param[in,out] _scene  the scene.
 */
void
d_nodes2d_draw_link(
    const struct dj_nodes2d*      _nodes,
    uint32_t                      _at,
    const struct dj_nodes2d_look* _look,
    struct dj_scene2d*            _scene
);

// 2.3    A node
//------------------------------------------------------------------------------
// 2.3.1
/**
 * @brief Draws a socket: a circle, a diamond, a diamond with a dot, or a pill.
 *
 * @param[in]     _shape   what it looks like.
 * @param[in]     _paint   what goes through it.
 * @param[in]     _line    the line about it, and the dot in it.
 * @param[in]     _at      its middle.
 * @param[in]     _radius  how large it is.
 * @param[in]     _height  how high a pill is.
 * @param[in,out] _scene   the scene.
 * @return the item, a group where it is two shapes; for its ref and its role to
 *         be set, before the next is added.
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
);

// 2.3.2
/**
 * @brief Draws a node: its body, its header, its rows and its sockets, in a
 *        group.
 *
 * @param[in]     _nodes  the nodes, laid out.
 * @param[in]     _at     which.
 * @param[in]     _look   what they look like.
 * @param[in,out] _scene  the scene.
 */
void
d_nodes2d_draw_node(
    const struct dj_nodes2d*      _nodes,
    uint32_t                      _at,
    const struct dj_nodes2d_look* _look,
    struct dj_scene2d*            _scene
);

// 2.4    All of them
//------------------------------------------------------------------------------
// 2.4.1
/**
 * @brief Draws nodes: the frames under the links, and those under the nodes,
 *        each kind in a group.
 *
 * @param[in]     _nodes  the nodes, laid out.
 * @param[in]     _look   what they look like.
 * @param[in,out] _scene  the scene.
 */
void
d_nodes2d_draw(
    const struct dj_nodes2d*      _nodes,
    const struct dj_nodes2d_look* _look,
    struct dj_scene2d*            _scene
);

D_EXTERN_C_END


#endif  // DJINTERP_C_RENDER_NODES2D_DRAW_H
