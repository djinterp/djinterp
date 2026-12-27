/*******************************************************************************
* djinterp [render]                                            nodes2d_options.h
*
* How nodes with sockets are laid out and shown, and the sizes they are made in:
* the options of nodes2d.h, in a header of their own.
*
* HOW TO USE
* ----------
*     struct dj_nodes2d_options options;
*
*     d_nodes2d_options_init(&options);
*     options.layout    = D_NODES2D_LAYOUT_LAYERED;
*     options.sizes.row = 24.0;
*
* OPTIONS
* -------
*   dj_nodes2d_options:
*     layout      how nodes that nobody has placed are given a place:
*                 D_NODES2D_LAYOUT_COLUMNS, as a person lays a dozen of them
*                 out, or _LAYERED, by graph_layout.h's layers, for more; in
*                 columns
*     column_gap  how far apart columns are; 70
*     node_gap    how far apart the nodes of one are; 36
*     grid        what the places in columns are rounded to, 0 for nothing; 10
*     afresh      whether nodes that are placed are given another place; false
*     pills       whether each node is its name alone, with its sockets at the
*                 middles of its sides; false
*     values      whether numbers and words are shown, and not their names
*                 alone; true
*     shadows     whether nodes cast shadows; true
*     straight    whether links are straight; if not, they leave and arrive
*                 level; false
*     sizes       what a node is made in
*   dj_nodes2d_sizes:
*     width       how wide a node is that has no width of its own; 150
*     radius      how round its corners are; 6
*     header      how high its header is; 26
*     row         and a row; 22
*     pad_top     the room over the first row; 5
*     pad_bottom  and under the last; 8
*     socket      how large a socket is; 5
*     text        the size of the words in the rows; 12
*     title       and of the node's name; 13
*     inset       how far in from its sides its fields are; 10
*     link_width  how wide a link is; 2
*     curving     how far across a link's handles reach, 0 to 1; 0.5
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/render/c/nodes2d_options.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  OPTIONS
    -------
    1.  What a node is made in
         1.  dj_nodes2d_sizes
    2.  How nodes are laid out and shown
         1.  dj_nodes2d_layout
         2.  dj_nodes2d_options
         3.  d_nodes2d_options_init
*/

#ifndef DJINTERP_C_RENDER_NODES2D_OPTIONS_H
#define DJINTERP_C_RENDER_NODES2D_OPTIONS_H 1

// std
#include <stdbool.h>  // bool
// djinterp
#include "../../../c/djinterp.h"  // framework root


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  OPTIONS
//==============================================================================

// 1.1    What a node is made in
//------------------------------------------------------------------------------
// 1.1.1
// dj_nodes2d_sizes
//   struct: the sizes nodes are made in; what each is, is under OPTIONS above.
struct dj_nodes2d_sizes
{
    double width;
    double radius;
    double header;
    double row;
    double pad_top;
    double pad_bottom;
    double socket;
    double text;
    double title;
    double inset;
    double link_width;
    double curving;
};

// 1.2    How nodes are laid out and shown
//------------------------------------------------------------------------------
// 1.2.1
// dj_nodes2d_layout
//   enum: how nodes that nobody has placed are given a place.
enum dj_nodes2d_layout
{
    D_NODES2D_LAYOUT_COLUMNS = 0,
    D_NODES2D_LAYOUT_LAYERED = 1
};

// 1.2.2
// dj_nodes2d_options
//   struct: how nodes are laid out and shown; what each does is under OPTIONS
// above.
struct dj_nodes2d_options
{
    enum dj_nodes2d_layout  layout;
    double                  column_gap;
    double                  node_gap;
    double                  grid;
    bool                    afresh;
    bool                    pills;
    bool                    values;
    bool                    shadows;
    bool                    straight;
    struct dj_nodes2d_sizes sizes;
};

// 1.2.3
/**
 * @brief Sets the options to their defaults.
 *
 * @param[out] _options  the options.
 */
void
d_nodes2d_options_init(
    struct dj_nodes2d_options* _options
);

D_EXTERN_C_END


#endif  // DJINTERP_C_RENDER_NODES2D_OPTIONS_H
