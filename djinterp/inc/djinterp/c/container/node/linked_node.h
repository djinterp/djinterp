/*******************************************************************************
* djinterp [container]                                             linked_node.h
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
* HOW TO USE
* ----------
*   Include linked_node.h for the singly linked node the list containers build
* on: d_linked_node_new makes one holding a value and its next node, and
* d_linked_node_free releases it.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/container/node/linked_node.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2023.04.26
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  LINKED NODE
    -----------
    1.  dj_linked_node
    2.  d_linked_node_new
    3.  d_linked_node_free
*/

#ifndef DJINTERP_C_CONTAINER_NODE_LINKED_NODE_H
#define DJINTERP_C_CONTAINER_NODE_LINKED_NODE_H 1

// std
#include <assert.h>  // assert, static_assert
#include <stdio.h>   // printf, fprintf
#include <stdlib.h>  // malloc, NULL, free (the source's)
// djinterp
#include "../../djinterp.h"      // framework root
#include "../container.h"        // dj_merge_conflict_flag, dj_container_batch
#include "../container_codes.h"  // dj_container_status_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  LINKED NODE
//==============================================================================

// 1.1
// dj_linked_node
//   type: a struct containing only:
// 1. a value pointer, and
// 2. a single pointer to another `dj_linked_node`. `dj_linked_node` is the
// foundation for many abstract data structures.
struct dj_linked_node
{
    void*                  value;
    struct dj_linked_node* next;
};

// 1.2
/**
 * @brief Allocates and initializes a new `dj_linked_node`, a node with a value
 *        and a pointer to the next node.
 *
 * @param[in,out] _value      the value held by this node.
 * @param[in,out] _next_node  the next node in this sequence of
 *                            `dj_linked_node`s.
 * @param[out]    _out        receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the newly-created
 *         dj_linked_node; NULL_ARGUMENT if _out is NULL. On a failure, *_out is
 *         NULL.
 */
dj_container_status_t
d_linked_node_new(
    void*                   _value,
    struct dj_linked_node*  _next_node,
    struct dj_linked_node** _out
);

// 1.3
/**
 * @brief Frees the memory allocated this dj_linked_node.
 *
 * @param[in,out] _node  the dj_linked_node being freed.
 */
void
d_linked_node_free(
    struct dj_linked_node* _node
);

D_EXTERN_C_END


#endif  // DJINTERP_C_CONTAINER_NODE_LINKED_NODE_H
