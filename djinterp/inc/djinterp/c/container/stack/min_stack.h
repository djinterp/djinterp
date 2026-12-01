/*******************************************************************************
* djinterp [c][container]                                            min_stack.h
*
*   A (minimal stack) is a LIFO (last-in, first-out) data structure optimized
* to consume minimal space.
*   This operation only supports peek (check), pop (add), and push (remove)
* operations, and is in essence implemented as a singly linked-link without
* compare, search or traversal operations.
*
*
* path:      /inc/djinterp/c/container/stack/min_stack.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2023.04.26
*                                                            revised: 2026.09.20
*******************************************************************************/

#ifndef DJINTERP_C_CONTAINER_STACK_MIN_STACK_H
#define DJINTERP_C_CONTAINER_STACK_MIN_STACK_H 1

// std
#include <stdlib.h>
// djinterp
#include "../../djinterp.h"
#include "../container.h"
#include "../node/linked_node.h"
#include "../container_codes.h"  // dj_container_status_t


// dj_min_stack
//   struct: a bare-bones stack LIFO (last-in, first-out) data structure
// optimized to consume minimal space in memory.
struct dj_min_stack
{
    struct dj_linked_node* top;
};

// creation function
// I.    creation and initialization
// I.    creation and initialization
dj_container_status_t d_min_stack_new(
    struct dj_min_stack** _out
);

// II.   element access
dj_container_status_t d_min_stack_peek(
    struct dj_min_stack* _min_stack,
    void**               _out
);

// III.  insertion and removal
dj_container_status_t d_min_stack_pop(
    struct dj_min_stack* _min_stack,
    void**               _out
);
dj_container_status_t d_min_stack_push(
    struct dj_min_stack* _min_stack,
    void*                _value,
    void**               _out
);

// IV.   mutation and reordering
void d_min_stack_clear(
    struct dj_min_stack* _min_stack
);

// V.    destruction
void d_min_stack_free(
    struct dj_min_stack* _min_stack
);

#endif  // DJINTERP_C_CONTAINER_STACK_MIN_STACK_H
