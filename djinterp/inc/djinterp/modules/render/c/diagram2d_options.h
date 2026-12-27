/*******************************************************************************
* djinterp [render]                                          diagram2d_options.h
*
* How a diagram is laid out: the options of diagram2d.h, in a header of their
* own.
*
* HOW TO USE
* ----------
*     struct dj_diagram2d_options options;
*
*     d_diagram2d_options_init(&options);
*     d_diagram2d_options_of_layout(&options, D_GRAPH_LAYOUT_TREE,
*                                   D_GRAPH_LAYOUT_DOWN);
*     options.arrows = false;
*
* OPTIONS
* -------
*   dj_diagram2d_options:
*     layout  what places the nodes that nobody has placed, which way it runs,
*             and how far apart they go (graph_layout_options.h); in layers, to
*             the right
*     lines   how a link goes: D_DIAGRAM2D_LINES_CURVED, _STRAIGHT or _STEPPED;
*             curved
*     words   which words beside a dot or on a link are shown:
*             D_DIAGRAM2D_WORDS_FITTING for those that have room, _ALL or _NONE;
*             those that have room
*     dots    a node is a dot with its words beside it, and not a box with them
*             in it; false
*     arrows  a link says which way it goes; true
*     text    how large the words are; 12
*     ring    how wide the paper about a dot is, which no link comes into; 2
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/render/c/diagram2d_options.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  OPTIONS
    -------
    1.  How a diagram is laid out
         1.  dj_diagram2d_lines
         2.  dj_diagram2d_words
         3.  D_DIAGRAM2D_GAP_BOXES
         4.  D_DIAGRAM2D_GAP_DOTS
         5.  dj_diagram2d_options
         6.  d_diagram2d_options_init
         7.  d_diagram2d_options_of_layout
*/

#ifndef DJINTERP_C_RENDER_DIAGRAM2D_OPTIONS_H
#define DJINTERP_C_RENDER_DIAGRAM2D_OPTIONS_H 1

// std
#include <stdbool.h>  // bool
// djinterp
#include "../../../c/container/graph/graph_layout_options.h"  // dj_graph_layout_options
#include "../../../c/djinterp.h"  // framework root


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  OPTIONS
//==============================================================================

// 1.1    How a diagram is laid out
//------------------------------------------------------------------------------
// 1.1.1
// dj_diagram2d_lines
//   enum: how a link goes from one node to the other, where the diagram runs
// one way. A straight one is so in any; the others bow in one that does not.
enum dj_diagram2d_lines
{
    D_DIAGRAM2D_LINES_CURVED   = 0,
    D_DIAGRAM2D_LINES_STRAIGHT = 1,
    D_DIAGRAM2D_LINES_STEPPED  = 2
};

// 1.1.2
// dj_diagram2d_words
//   enum: which words are shown, beside the dots and on the links.
enum dj_diagram2d_words
{
    D_DIAGRAM2D_WORDS_NONE    = 0,
    D_DIAGRAM2D_WORDS_FITTING = 1,  // those that have room
    D_DIAGRAM2D_WORDS_ALL     = 2
};

// 1.1.3
// D_DIAGRAM2D_GAP_BOXES
//   constant: how much goes well between a box and the next.
#define D_DIAGRAM2D_GAP_BOXES 18.0

// 1.1.4
// D_DIAGRAM2D_GAP_DOTS
//   constant: how much goes well between dots, whose words are there.
#define D_DIAGRAM2D_GAP_DOTS 26.0

// 1.1.5
// dj_diagram2d_options
//   struct: how a diagram is laid out; what each does is under OPTIONS above.
struct dj_diagram2d_options
{
    struct dj_graph_layout_options layout;
    enum dj_diagram2d_lines        lines;
    enum dj_diagram2d_words        words;
    bool                           dots;
    bool                           arrows;
    double                         text;
    double                         ring;
};

// 1.1.6
/**
 * @brief Sets the options to their defaults.
 *
 * @param[out] _options  the options.
 */
void
d_diagram2d_options_init(
    struct dj_diagram2d_options* _options
);

// 1.1.7
/**
 * @brief Says which layout places the nodes, and sets what goes well with it:
 *        boxes and curved lines for one that runs one way, boxes for a grid,
 *        dots and straight lines for the rest; and how far apart they go.
 *
 * @param[in,out] _options    the options.
 * @param[in]     _kind       what places the nodes.
 * @param[in]     _direction  the way it runs, where it runs one way.
 */
void
d_diagram2d_options_of_layout(
    struct dj_diagram2d_options*   _options,
    enum dj_graph_layout_kind      _kind,
    enum dj_graph_layout_direction _direction
);

D_EXTERN_C_END


#endif  // DJINTERP_C_RENDER_DIAGRAM2D_OPTIONS_H
