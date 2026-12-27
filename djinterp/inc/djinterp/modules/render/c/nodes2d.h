/*******************************************************************************
* djinterp [render]                                                    nodes2d.h
*
* Nodes with sockets: boxes with a header and a row for each thing they take,
* hold and give, and links that go from a socket of one to a socket of another.
* A shader's nodes, a pipeline's stages and a circuit's parts are drawn so, and
* a program edits them so.
*   A node, a row, a socket, a link and a frame are the program's own rows,
* which outlive the nodes: it fills what is given in them, and finds what is
* found in them when they are laid out - how high each node is, where each
* socket stands, and where a node goes that nobody has placed. Drawing them is
* nodes2d_draw.h's.
*   Things with no sockets, and lines from one to another, are a diagram
* (diagram2d.h).
*
* HOW TO USE
* ----------
*     struct dj_nodes2d_row    rows[2];
*     struct dj_nodes2d_socket sockets[2];
*     struct dj_nodes2d_node   nodes[2];
*     struct dj_nodes2d_link   link;
*     struct dj_nodes2d        graph;
*
*     rows[0]       = d_nodes2d_row_of(D_NODES2D_FORM_OUTPUT, "Mesh");
*     rows[1]       = d_nodes2d_row_of(D_NODES2D_FORM_NUMBER, "Size");
*     rows[1].value = "1.00 m";
*     sockets[0]    = d_nodes2d_socket_of(0u, true, green);
*     sockets[1]    = d_nodes2d_socket_of(1u, false, grey);
*     nodes[0]      = d_nodes2d_node_of("Cube", green);
*     nodes[0].rows = rows;
*     ...
*     link = d_nodes2d_link_of(0u, 0u, 1u, 0u, green);
*     d_nodes2d_init(&graph, nodes, 2u, &link, 1u, NULL, 0u, NULL);
*
*     if (d_nodes2d_lay(&graph))
*     {
*         d_nodes2d_draw(&graph, &look, &scene);  // nodes2d_draw.h
*     }
*
* OPTIONS
* -------
*   dj_nodes2d_options, in nodes2d_options.h.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/render/c/nodes2d.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  NODES
    -----
    1.  What one is made of
         1.  D_NODES2D_NONE
         2.  dj_nodes2d_form
         3.  dj_nodes2d_row
         4.  dj_nodes2d_shape
         5.  dj_nodes2d_socket
         6.  dj_nodes2d_node
         7.  dj_nodes2d_link
         8.  dj_nodes2d_frame
         9.  dj_nodes2d
    2.  Making them
         1.  d_nodes2d_row_of
         2.  d_nodes2d_socket_of
         3.  d_nodes2d_node_of
         4.  d_nodes2d_link_of
2.  LAYING THEM OUT
    ---------------
    1.  All of it
         1.  d_nodes2d_init
         2.  d_nodes2d_measure
         3.  d_nodes2d_lay
    2.  Where things are
         1.  d_nodes2d_node_box
         2.  d_nodes2d_frame_box
         3.  d_nodes2d_socket_at
         4.  d_nodes2d_point
         5.  d_nodes2d_ends
         6.  d_nodes2d_add_link
*/

#ifndef DJINTERP_C_RENDER_NODES2D_H
#define DJINTERP_C_RENDER_NODES2D_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // NULL
// djinterp
#include "../../../c/djinterp.h"              // framework root
#include "../../../c/util/color/color_mix.h"  // d_color_rgba_u8_from_rgb_hex
#include "./affine2d.h"                       // dj_point2d
#include "./nodes2d_options.h"                // dj_nodes2d_options
#include "./path2d.h"                         // dj_path2d
#include "./scene2d.h"                        // dj_scene2d_paint
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  NODES
//==============================================================================

// 1.1    What one is made of
//------------------------------------------------------------------------------
// 1.1.1
// D_NODES2D_NONE
//   constant: no frame, or no such socket.
#define D_NODES2D_NONE 0xFFFFFFFFu

// 1.1.2
// dj_nodes2d_form
//   enum: what a row of a node shows.
enum dj_nodes2d_form
{
    D_NODES2D_FORM_OUTPUT = 0,  // an output's name, at the right
    D_NODES2D_FORM_MENU   = 1,  // one thing of a list
    D_NODES2D_FORM_LABEL  = 2,  // a name alone
    D_NODES2D_FORM_NUMBER = 3,  // a name and a number
    D_NODES2D_FORM_SLIDER = 4,  // a number, and a bar as full as it is large
    D_NODES2D_FORM_CHECK  = 5,  // a truth
    D_NODES2D_FORM_COLOR  = 6,
    D_NODES2D_FORM_TEXT   = 7,  // a name and words
    D_NODES2D_FORM_GROUP  = 8,  // the name of the parts under it
    D_NODES2D_FORM_PART   = 9   // one number of some that share a box
};

// 1.1.3
// dj_nodes2d_row
//   struct: a row of a node. What is under "found" is written when the nodes
// are laid out.
struct dj_nodes2d_row
{
    enum dj_nodes2d_form    form;
    const char*             label;   // its name, terminated; "" for nothing. A
                                     // menu's is not shown
    const char*             value;   // a number, words or a menu's choice, as
                                     // they are written; "" for nothing
    double                  share;   // how full a slider is, 0 to 1
    bool                    on;      // a truth's
    struct dj_color_rgba_u8 color;   // a colour's own
    uint32_t                ref;     // what its value is called in a scene; 0
                                     // for nothing
    uint32_t                bar;     // what a slider's bar is; likewise
    uint32_t                key;     // where what it is called came from, or a
                                     // menu's choice; likewise
    double                  y;       // found: how far down the node it is, and
    double                  height;  // how high
};

// 1.1.4
// dj_nodes2d_shape
//   enum: what a socket looks like, by what it takes.
enum dj_nodes2d_shape
{
    D_NODES2D_SHAPE_CIRCLE  = 0,  // one value
    D_NODES2D_SHAPE_DIAMOND = 1,  // one for each of many things
    D_NODES2D_SHAPE_DOTTED  = 2,  // either: a diamond with a dot
    D_NODES2D_SHAPE_PILL    = 3   // any number of links, one under another
};

// 1.1.5
// dj_nodes2d_socket
//   struct: a socket: where links end, at a node's left, or begin, at its
// right.
struct dj_nodes2d_socket
{
    uint32_t                row;     // which of its node's rows it stands at
    bool                    output;  // it is at the right
    enum dj_nodes2d_shape   shape;
    struct dj_scene2d_paint paint;   // what goes through it
    uint32_t                ref;     // what it is called in a scene; 0 for
                                     // nothing
    uint32_t                links;   // found: how many end or begin at it, and
    struct dj_point2d       at;      // where on its node it is
};

// 1.1.6
// dj_nodes2d_node
//   struct: a node. One with neither rows nor sockets is its header alone.
struct dj_nodes2d_node
{
    const char*               label;    // terminated
    struct dj_scene2d_paint   paint;    // its header's; a pill's line and its
                                        // dot
    struct dj_nodes2d_row*    rows;     // the program's, from the top
    uint32_t                  row_count;
    struct dj_nodes2d_socket* sockets;  // the program's, drawn in their order
    uint32_t                  socket_count;
    uint32_t                  frame;    // the one it is in, or D_NODES2D_NONE
    double                    width;    // its own; 0 for the sizes'
    bool                      shut;     // its header alone is shown, its
                                        // sockets at that
    bool                      placed;   // somebody put it where it is
    bool                      picked;
    bool                      active;   // it is the one picked last
    struct dj_point2d         at;       // its near corner: given for one that
                                        // is placed, found for the rest
    struct dj_point2d         size;     // found
    uint32_t                  ref;      // what it is called in a scene; 0 for
                                        // nothing. Likewise
    uint32_t                  head;     // its header,
    uint32_t                  title;    // its name,
    uint32_t                  key;      // and where that came from
};

// 1.1.7
// dj_nodes2d_link
//   struct: a link from an output to an input.
struct dj_nodes2d_link
{
    uint32_t                from;         // the node it leaves, and which of
    uint32_t                from_socket;  // its sockets; D_NODES2D_NONE for one
                                          // that is not there, and the link is
                                          // at the node's corner
    uint32_t                to;           // the node it reaches; likewise
    uint32_t                to_socket;
    struct dj_scene2d_paint paint;
    struct dj_scene2d_paint end;          // the colour it turns into on its
                                          // way; none for one all the way
    bool                    dashed;       // it carries one for each of many
                                          // things
    uint32_t                ref;          // what it is called in a scene; 0 for
                                          // nothing. Likewise
    uint32_t                under;        // the wider line under it
    uint32_t                before;       // found: how many others reach its
                                          // socket that come before it
};

// 1.1.8
// dj_nodes2d_frame
//   struct: a frame about the nodes that say they are in it, with its name over
// them; one about none is not drawn.
struct dj_nodes2d_frame
{
    const char*             label;  // terminated
    struct dj_color_rgba_u8 color;
    uint32_t                ref;    // what it is called in a scene; 0 for
                                    // nothing
    uint32_t                key;    // where its name came from; likewise
};

// 1.1.9
// dj_nodes2d
//   struct: nodes and what goes between them.
struct dj_nodes2d
{
    struct dj_nodes2d_options how;
    struct dj_nodes2d_node*   nodes;  // the program's rows
    uint32_t                  node_count;
    struct dj_nodes2d_link*   links;
    uint32_t                  link_count;
    struct dj_nodes2d_frame*  frames;
    uint32_t                  frame_count;
    struct dj_rect2d          box;    // found: what all of it is in, links too
};

// 1.2    Making them
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief A row with a name and no value.
 *
 * @param[in] _form   what it shows.
 * @param[in] _label  its name, terminated.
 * @return it.
 */
D_STATIC_INLINE
struct dj_nodes2d_row
d_nodes2d_row_of(
    enum dj_nodes2d_form _form,
    const char*          _label
)
{
    struct dj_nodes2d_row row;  // filled before it is read

    row.form   = _form;
    row.label  = _label;
    row.value  = "";
    row.share  = 0.0;
    row.on     = false;
    row.color  = d_color_rgba_u8_from_rgb_hex(0u);
    row.ref    = 0u;
    row.bar    = 0u;
    row.key    = 0u;
    row.y      = 0.0;
    row.height = 0.0;

    return row;
}

// 1.2.2
/**
 * @brief A socket for one value.
 *
 * @param[in] _row     which of its node's rows it stands at.
 * @param[in] _output  whether it is at the right, and links leave it.
 * @param[in] _paint   what goes through it.
 * @return it.
 */
D_STATIC_INLINE
struct dj_nodes2d_socket
d_nodes2d_socket_of(
    uint32_t                _row,
    bool                    _output,
    struct dj_scene2d_paint _paint
)
{
    struct dj_nodes2d_socket socket;  // filled before it is read

    socket.row    = _row;
    socket.output = _output;
    socket.shape  = D_NODES2D_SHAPE_CIRCLE;
    socket.paint  = _paint;
    socket.ref    = 0u;
    socket.links  = 0u;
    socket.at.x   = 0.0;
    socket.at.y   = 0.0;

    return socket;
}

// 1.2.3
/**
 * @brief A node with no rows and no sockets, which nobody has placed.
 *
 * @param[in] _label  its name, terminated.
 * @param[in] _paint  its header's colour.
 * @return it.
 */
D_STATIC_INLINE
struct dj_nodes2d_node
d_nodes2d_node_of(
    const char*             _label,
    struct dj_scene2d_paint _paint
)
{
    struct dj_nodes2d_node node;  // filled before it is read

    node.label        = _label;
    node.paint        = _paint;
    node.rows         = NULL;
    node.row_count    = 0u;
    node.sockets      = NULL;
    node.socket_count = 0u;
    node.frame        = D_NODES2D_NONE;
    node.width        = 0.0;
    node.shut         = false;
    node.placed       = false;
    node.picked       = false;
    node.active       = false;
    node.at.x         = 0.0;
    node.at.y         = 0.0;
    node.size         = node.at;
    node.ref          = 0u;
    node.head         = 0u;
    node.title        = 0u;
    node.key          = 0u;

    return node;
}

// 1.2.4
/**
 * @brief A link.
 *
 * @param[in] _from         the node it leaves.
 * @param[in] _from_socket  which of its sockets.
 * @param[in] _to           the node it reaches.
 * @param[in] _to_socket    which of its sockets.
 * @param[in] _paint        its colour.
 * @return it.
 */
D_STATIC_INLINE
struct dj_nodes2d_link
d_nodes2d_link_of(
    uint32_t                _from,
    uint32_t                _from_socket,
    uint32_t                _to,
    uint32_t                _to_socket,
    struct dj_scene2d_paint _paint
)
{
    struct dj_nodes2d_link link;  // filled before it is read

    link.from        = _from;
    link.from_socket = _from_socket;
    link.to          = _to;
    link.to_socket   = _to_socket;
    link.paint       = _paint;
    link.end         = d_scene2d_paint_none();
    link.dashed      = false;
    link.ref         = 0u;
    link.under       = 0u;
    link.before      = 0u;

    return link;
}


//==============================================================================
// 2.  LAYING THEM OUT
//==============================================================================

// 2.1    All of it
//------------------------------------------------------------------------------
// 2.1.1
/**
 * @brief Begins nodes.
 *
 * @param[out] _out          the nodes, which hold no memory.
 * @param[in]  _nodes        the rows of them, which outlive them.
 * @param[in]  _node_count   how many.
 * @param[in]  _links        the links, likewise; each one's nodes are there.
 * @param[in]  _link_count   how many.
 * @param[in]  _frames       the frames, likewise; may be NULL for none.
 * @param[in]  _frame_count  how many.
 * @param[in]  _options      how they are laid out and shown; NULL for the
 *                           defaults.
 */
void
d_nodes2d_init(
    struct dj_nodes2d*               _out,
    struct dj_nodes2d_node*          _nodes,
    uint32_t                         _node_count,
    struct dj_nodes2d_link*          _links,
    uint32_t                         _link_count,
    struct dj_nodes2d_frame*         _frames,
    uint32_t                         _frame_count,
    const struct dj_nodes2d_options* _options
);

// 2.1.2
/**
 * @brief Says how large every node is, and where its rows and its sockets are
 *        on it.
 *
 * @param[in,out] _nodes  the nodes.
 */
void
d_nodes2d_measure(
    struct dj_nodes2d* _nodes
);

// 2.1.3
/**
 * @brief Measures the nodes, gives those a place that nobody has placed, and
 *        says what all of it is in, its links too.
 *
 * @param[in,out] _nodes  the nodes.
 * @return true, or false without memory: they are measured, but where they go
 *         and what they are in is not to be used.
 */
bool
d_nodes2d_lay(
    struct dj_nodes2d* _nodes
);

// 2.2    Where things are
//------------------------------------------------------------------------------
// 2.2.1
/**
 * @brief The box a node is in.
 *
 * @param[in] _node  the node, laid out.
 * @return it.
 */
D_STATIC_INLINE
struct dj_rect2d
d_nodes2d_node_box(
    const struct dj_nodes2d_node* _node
)
{
    return d_rect2d_make(_node->at.x,
                         _node->at.y,
                         _node->size.x,
                         _node->size.y);
}

// 2.2.2
/**
 * @brief The box about the nodes of a frame, with room about them and for its
 *        name.
 *
 * @param[in] _nodes  the nodes.
 * @param[in] _frame  which frame.
 * @return it; one that holds nothing for a frame of no nodes.
 */
struct dj_rect2d
d_nodes2d_frame_box(
    const struct dj_nodes2d* _nodes,
    uint32_t                 _frame
);

// 2.2.3
/**
 * @brief A socket of a node.
 *
 * @param[in] _nodes   the nodes.
 * @param[in] _node    which node.
 * @param[in] _socket  which of its sockets.
 * @return it; NULL where the node has no such.
 */
D_STATIC_INLINE
struct dj_nodes2d_socket*
d_nodes2d_socket_at(
    const struct dj_nodes2d* _nodes,
    uint32_t                 _node,
    uint32_t                 _socket
)
{
    const struct dj_nodes2d_node* node = &_nodes->nodes[_node];

    return (_socket < node->socket_count) ? &node->sockets[_socket] : NULL;
}

// 2.2.4
/**
 * @brief Where a socket is.
 *
 * @param[in] _nodes   the nodes.
 * @param[in] _node    which node.
 * @param[in] _socket  which of its sockets.
 * @return it; the node's near corner where it has no such.
 */
struct dj_point2d
d_nodes2d_point(
    const struct dj_nodes2d* _nodes,
    uint32_t                 _node,
    uint32_t                 _socket
);

// 2.2.5
/**
 * @brief Where a link begins and ends. Those that end at one socket for any
 *        number of them are spread down it, in their order, where its node is
 *        open.
 *
 * @param[in]  _nodes  the nodes.
 * @param[in]  _link   which link.
 * @param[out] _from   receives where it leaves.
 * @param[out] _to     receives where it arrives.
 */
void
d_nodes2d_ends(
    const struct dj_nodes2d* _nodes,
    uint32_t                 _link,
    struct dj_point2d*       _from,
    struct dj_point2d*       _to
);

// 2.2.6
/**
 * @brief Adds the line of a link to a path: one that leaves and arrives level,
 *        or a straight one.
 *
 * @param[in]     _options  how links run.
 * @param[in]     _from     where it leaves.
 * @param[in]     _to       where it arrives.
 * @param[in,out] _path     the path.
 */
void
d_nodes2d_add_link(
    const struct dj_nodes2d_options* _options,
    struct dj_point2d                _from,
    struct dj_point2d                _to,
    struct dj_path2d*                _path
);

D_EXTERN_C_END


#endif  // DJINTERP_C_RENDER_NODES2D_H
