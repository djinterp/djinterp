/*******************************************************************************
* djinterp [c][container]                                          linked_node.h
*
*   The module contains common building blocks for various graph data
* structures
* structures that have, at minimum, both a value and one or more edges to
* adjacent vertices.
*   While this module can be certainly be used by itself, it is intentionally
* quite modest to accomodate the widest-possible range of data structures. As
* such, users may find more utility in modules implementing this one, rather
* than this module itself.  This list includes:
*
*
* path:      /inc/djinterp/c/container/node/linked_node.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2023.04.26
*                                                            revised: 2026.09.20
*******************************************************************************/

#ifndef DJINTERP_C_CONTAINER_NODE_LINKED_NODE_H
#define DJINTERP_C_CONTAINER_NODE_LINKED_NODE_H 1

// std
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
// djinterp
#include "../../djinterp.h"
#include "../container.h"
#include "../container_codes.h"  // dj_container_status_t


// dj_linked_node
//   type: a struct containing only:
// 1. a value pointer, and
// 2. a single pointer to another `dj_linked_node`. `dj_linked_node` is the
// foundation for many abstract data structures.
struct dj_linked_node
{
    void*                 value;
    struct dj_linked_node* next;
};

dj_container_status_t d_linked_node_new(
    void*,
    struct dj_linked_node*, struct dj_linked_node** _out);

void d_linked_node_free(
    struct dj_linked_node*
);


#endif  // DJINTERP_C_CONTAINER_NODE_LINKED_NODE_H
