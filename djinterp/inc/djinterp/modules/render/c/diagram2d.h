/*******************************************************************************
* djinterp [render]                                                  diagram2d.h
*
* Things and the lines between them, laid out: where each node is, how each link
* goes from one to the other without running over a third, and where the words
* go so that nothing is under them. What is drawn of it is diagram2d_draw.h's,
* or the program's own.
*   djinterp's layouts (graph_layout.h) say where a node goes that nobody has
* placed; one that is placed stays where it is. A diagram that runs one way, in
* layers or a tree, has its links leave by one side of a node and come in by the
* other; any other has them go from middle to middle, as far as the shapes let
* them, and aside where another node stands on the way.
*   The nodes and the links are the program's own rows, which outlive the
* diagram: it reads what is given in them and writes what it finds.
*
* HOW TO USE
* ----------
*     struct dj_diagram2d_node nodes[3];
*     struct dj_diagram2d_link links[2];
*     struct dj_diagram2d      diagram;
*
*     nodes[0] = d_diagram2d_node_of("read", paint);
*     ...
*     links[0] = d_diagram2d_link_of(0u, 1u, line);
*     links[1] = d_diagram2d_link_of(1u, 2u, line);
*     d_diagram2d_init(&diagram, nodes, 3u, links, 2u, NULL);
*
*     if (d_diagram2d_lay(&diagram))
*     {
*         d_scene2d_set_view(&scene, diagram.box.x0, diagram.box.y0,
*                            diagram.box.x1 - diagram.box.x0,
*                            diagram.box.y1 - diagram.box.y0);
*         d_diagram2d_draw(&diagram, &look, &scene);
*     }
*
*     d_diagram2d_release(&diagram);
*
* OPTIONS
* -------
*   dj_diagram2d_options, in diagram2d_options.h.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/render/c/diagram2d.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  A DIAGRAM
    ---------
    1.  What it is of
         1.  dj_diagram2d_node
         2.  dj_diagram2d_spot
         3.  dj_diagram2d_link
         4.  dj_diagram2d
    2.  Its rows
         1.  d_diagram2d_node_of
         2.  d_diagram2d_link_of
2.  LAYING IT OUT
    -------------
    1.  Its life
         1.  d_diagram2d_init
         2.  d_diagram2d_release
         3.  d_diagram2d_lay
    2.  How a link goes
         1.  D_DIAGRAM2D_LEAST
         2.  dj_diagram2d_wire
         3.  d_diagram2d_wire
*/

#ifndef DJINTERP_C_RENDER_DIAGRAM2D_H
#define DJINTERP_C_RENDER_DIAGRAM2D_H 1

// std
#include <stdbool.h>  // bool
// djinterp
#include "../../../c/container/graph/graph_layout.h"  // dj_graph_layout
#include "../../../c/djinterp.h"                      // framework root
#include "./affine2d.h"                               // dj_point2d
#include "./diagram2d_options.h"                      // dj_diagram2d_options
#include "./path2d.h"                                 // dj_path2d
#include "./scene2d.h"                                // dj_scene2d_paint
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  A DIAGRAM
//==============================================================================

// 1.1    What it is of
//------------------------------------------------------------------------------
// 1.1.1
// dj_diagram2d_node
//   struct: a thing. What is under "found" is written when the diagram is laid
// out.
struct dj_diagram2d_node
{
    const char*             label;   // terminated; "" for nothing
    double                  weight;  // how large a dot is among the others, and
                                     // whose words go first where not all fit;
                                     // 0 or more
    struct dj_scene2d_paint paint;   // its own colour; none for no such
    uint32_t                ref;     // what it is called in a scene; 0 for
                                     // nothing
    bool                    placed;  // somebody put it where it is
    struct dj_point2d       at;      // its middle: given for one that is
                                     // placed, found for the rest
    struct dj_point2d       half;    // half of how wide and how high it is;
                                     // found where it is given as 0 by 0
    struct dj_rect2d        words;   // found: where a dot's are; an empty box
                                     // for nowhere
};

// 1.1.2
// dj_diagram2d_spot
//   struct: where a link's words are.
struct dj_diagram2d_spot
{
    struct dj_point2d at;     // the middle of the link's line
    struct dj_point2d off;    // how far from it they are
    struct dj_point2d half;   // half of how wide and how high
    bool              shown;  // they are somewhere
    bool              over;   // on the line, and not beside it
};

// 1.1.3
// dj_diagram2d_link
//   struct: a line from one thing to another, or to itself. What is under
// "found" is written when the diagram is laid out.
struct dj_diagram2d_link
{
    uint32_t                 from;    // the nodes' numbers
    uint32_t                 to;
    const char*              label;   // terminated; "" for nothing
    struct dj_scene2d_stroke stroke;  // its line
    uint32_t                 ref;     // what it is called in a scene; 0 for
                                      // nothing
    struct dj_point2d        way;     // found: from the middle of the one to
                                      // that of the other, one long
    double                   length;  // found: how far that is
    double                   bow;     // found: how far to the left of that its
                                      // middle goes
    struct dj_diagram2d_spot words;   // found
};

// 1.1.4
// dj_diagram2d
//   struct: a diagram. It holds what the layout found, and nothing else.
struct dj_diagram2d
{
    struct dj_diagram2d_options how;
    struct dj_diagram2d_node*   nodes;   // the program's
    uint32_t                    node_count;
    struct dj_diagram2d_link*   links;   // likewise
    uint32_t                    link_count;
    struct dj_graph_layout*     layout;  // NULL before it is laid out
    bool                        flows;   // it runs one way
    struct dj_point2d           way;     // which
    struct dj_rect2d            box;     // what all of it is in; one that holds
                                         // nothing for no nodes
};

// 1.2    Its rows
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief A node with a label, to be placed and measured with the rest.
 *
 * @param[in] _label  the label, terminated, which outlives the diagram; "" for
 *                    nothing.
 * @param[in] _paint  its own colour; d_scene2d_paint_none for no such.
 * @return it.
 */
D_STATIC_INLINE
struct dj_diagram2d_node
d_diagram2d_node_of(
    const char*             _label,
    struct dj_scene2d_paint _paint
)
{
    struct dj_diagram2d_node node;  // filled before it is read

    node.label  = _label;
    node.weight = 0.0;
    node.paint  = _paint;
    node.ref    = 0u;
    node.placed = false;
    node.at.x   = 0.0;
    node.at.y   = 0.0;
    node.half   = node.at;
    node.words  = d_rect2d_make(0.0,
                                0.0,
                                0.0,
                                0.0);

    return node;
}

// 1.2.2
/**
 * @brief A link with nothing on it.
 *
 * @param[in] _from    the number of the node it goes from.
 * @param[in] _to      of the one it goes to; the same for one that comes back.
 * @param[in] _stroke  its line.
 * @return it.
 */
D_STATIC_INLINE
struct dj_diagram2d_link
d_diagram2d_link_of(
    uint32_t                 _from,
    uint32_t                 _to,
    struct dj_scene2d_stroke _stroke
)
{
    struct dj_diagram2d_link link;  // filled before it is read

    link.from        = _from;
    link.to          = _to;
    link.label       = "";
    link.stroke      = _stroke;
    link.ref         = 0u;
    link.way.x       = 1.0;
    link.way.y       = 0.0;
    link.length      = 0.0;
    link.bow         = 0.0;
    link.words.at.x  = 0.0;
    link.words.at.y  = 0.0;
    link.words.off   = link.words.at;
    link.words.half  = link.words.at;
    link.words.shown = false;
    link.words.over  = false;

    return link;
}


//==============================================================================
// 2.  LAYING IT OUT
//==============================================================================

// 2.1    Its life
//------------------------------------------------------------------------------
// 2.1.1
/**
 * @brief Begins a diagram of some nodes and links.
 *
 * @param[out] _out         the diagram, which holds no memory.
 * @param[in]  _nodes       the nodes, which outlive it; may be NULL only where
 *                          _node_count is 0.
 * @param[in]  _node_count  how many.
 * @param[in]  _links       the links, likewise; each one's nodes are there.
 * @param[in]  _link_count  how many.
 * @param[in]  _options     how it is laid out; NULL for the defaults.
 */
void
d_diagram2d_init(
    struct dj_diagram2d*               _out,
    struct dj_diagram2d_node*          _nodes,
    uint32_t                           _node_count,
    struct dj_diagram2d_link*          _links,
    uint32_t                           _link_count,
    const struct dj_diagram2d_options* _options
);

// 2.1.2
/**
 * @brief Frees what a diagram holds; its rows are the program's.
 *
 * @param[in,out] _diagram  the diagram.
 */
void
d_diagram2d_release(
    struct dj_diagram2d* _diagram
);

// 2.1.3
/**
 * @brief Lays a diagram out: places the nodes that nobody has placed, says how
 *        every link goes, and finds room for the words.
 *
 * @param[in,out] _diagram  the diagram.
 * @return true, or false without memory.
 */
bool
d_diagram2d_lay(
    struct dj_diagram2d* _diagram
);

// 2.2    How a link goes
//------------------------------------------------------------------------------
// 2.2.1
// D_DIAGRAM2D_LEAST
//   constant: the least a curve goes the diagram's way from a node before it
// turns.
#define D_DIAGRAM2D_LEAST 24.0

// 2.2.2
// dj_diagram2d_wire
//   struct: a link as it is drawn.
struct dj_diagram2d_wire
{
    struct dj_path2d  path;      // its line, with the barbs of its arrow
    double            apart;     // the paper between its end and the node there
    double            barbs;     // how long the arrow's are; 0 for no arrow
    struct dj_point2d a;         // its ends, from the middles of its nodes,
    struct dj_point2d b;         // where it runs the diagram's way; else 0
    double            trims[2];  // how far from the middles it is drawn, where
                                 // it goes from middle to middle; else 0
    double            bow;       // how far aside its middle goes there
    bool              routed;    // it is no line between two places alone: it
                                 // goes round something, or back to its node
};

// 2.2.3
/**
 * @brief Makes the line of a link.
 *
 * @param[in]  _diagram  the diagram, laid out.
 * @param[in]  _link     the link's number.
 * @param[out] _wire     receives the line, whose path d_path2d_release frees.
 */
void
d_diagram2d_wire(
    const struct dj_diagram2d* _diagram,
    uint32_t                   _link,
    struct dj_diagram2d_wire*  _wire
);

D_EXTERN_C_END


#endif  // DJINTERP_C_RENDER_DIAGRAM2D_H
