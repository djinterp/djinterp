/*******************************************************************************
* djinterp [c][container]                                            min_stack.h
*
*   A (minimal stack) is a LIFO (last-in, first-out) data structure optimized
* to consume minimal space.
*   This operation only supports peek (check), pop (add), and push (remove)
* operations, and is in essence implemented as a singly linked-link without
* compare, search or traversal operations.
*
* HOW TO USE
* ----------
*   Include min_stack.h for a minimal last-in, first-out stack: d_min_stack_new
* makes one, d_min_stack_push and its pop and peek calls use it, and its free
* call releases it.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no D_CFG_ knob changes it.
*
*
* path:      /inc/djinterp/c/container/stack/min_stack.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2023.04.26
*                                                            revised: 2026.12.06
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  MIN STACK
    ---------
    1.  Types
         1.  dj_min_stack
    2.  Creation and initialization
    3.  Creation and initialization
         1.  d_min_stack_new
    4.  Element access
         1.  d_min_stack_peek
    5.  Insertion and removal
         1.  d_min_stack_pop
         2.  d_min_stack_push
    6.  Mutation and reordering
         1.  d_min_stack_clear
    7.  Destruction
         1.  d_min_stack_free
*/

#ifndef DJINTERP_C_CONTAINER_STACK_MIN_STACK_H
#define DJINTERP_C_CONTAINER_STACK_MIN_STACK_H 1

// std
#include <stdlib.h>  // malloc, NULL, free (the source's)
// djinterp
#include "../../djinterp.h"       // framework root
#include "../container.h"         // dj_merge_conflict_flag, dj_container_batch
#include "../node/linked_node.h"  // dj_linked_node
#include "../container_codes.h"   // dj_container_status_t


//==============================================================================
// 1.  MIN STACK
//==============================================================================


// 1.1    Types
//------------------------------------------------------------------------------
// 1.1.1
// dj_min_stack
//   struct: a bare-bones stack LIFO (last-in, first-out) data structure
// optimized to consume minimal space in memory.
struct dj_min_stack
{
    struct dj_linked_node* top;
};

// creation function

// 1.2    Creation and initialization
//------------------------------------------------------------------------------

// 1.3    Creation and initialization
//------------------------------------------------------------------------------
// 1.3.1
/**
 * @brief Allocates and initializes a new (empty) `dj_min_stack`. A min-stack
 *        (minimal stack) is a LIFO (last in, first out) stack data structure
 *        optimized to occupy minimal space.
 *
 * @param[out] _out  receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out set; NULL_ARGUMENT if _out is NULL.
 *         On a failure, *_out is NULL.
 */
dj_container_status_t
d_min_stack_new(
    struct dj_min_stack** _out
);

// 1.4    Element access
//------------------------------------------------------------------------------
// 1.4.1
/**
 * @brief Views the top element on a stack without removing it. The counterpart
 *        to the pop operation is push; push will insert an element at the top
 *        of the stack. Push and pop operate according to the LIFO (last-in,
 *        first-out) principle.
 *
 * @param[in,out] _min_stack  the stack whose top element is being returned.
 * @param[out]    _out        receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the value on the top of
 *         the stack; NULL_ARGUMENT if _min_stack or _out is NULL; EMPTY if
 *         there is no element to give back. On a failure, *_out is NULL.
 */
dj_container_status_t
d_min_stack_peek(
    struct dj_min_stack* _min_stack,
    void**               _out
);

// 1.5    Insertion and removal
//------------------------------------------------------------------------------
// 1.5.1
/**
 * @brief Removes the element at top of the given `dj_min_stack` and returns its
 *        value.
 *
 * @param[in,out] _min_stack  the `dj_min_stack` being modified by this
 *                            operation by having the top element removed.
 * @param[out]    _out        receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out set; NULL_ARGUMENT if _min_stack or
 *         _out is NULL; EMPTY if there is no element to give back. On a
 *         failure, *_out is NULL.
 */
dj_container_status_t
d_min_stack_pop(
    struct dj_min_stack* _min_stack,
    void**               _out
);

// 1.5.2
/**
 * @brief Adds an element to the top of the given `dj_min_stack`.
 *
 * @param[in,out] _min_stack  the `dj_min_stack` being modified by this
 *                            operation.
 * @param[in,out] _value      a pointer to a value being added to the top of the
 *                            `dj_min_stack`.
 * @param[out]    _out        receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out set; NULL_ARGUMENT if _min_stack or
 *         _out is NULL. On a failure, *_out is NULL.
 */
dj_container_status_t
d_min_stack_push(
    struct dj_min_stack* _min_stack,
    void*                _value,
    void**               _out
);

// 1.6    Mutation and reordering
//------------------------------------------------------------------------------
// 1.6.1
/**
 * @brief Removes all elements from the stack, freeing all associated nodes.
 *        After this operation, the stack will be empty but still valid for use.
 *
 * @param[in,out] _min_stack  the stack to be cleared.
 */
void
d_min_stack_clear(
    struct dj_min_stack* _min_stack
);

// 1.7    Destruction
//------------------------------------------------------------------------------
// 1.7.1
/**
 * @brief Frees the space allocated to the `dj_min_stack` and all of the
 *        `dj_linked_node`(s) associated with it.
 *
 * @param[in,out] _min_stack  the `dj_min_stack` being freed.
 */
void
d_min_stack_free(
    struct dj_min_stack* _min_stack
);

#endif  // DJINTERP_C_CONTAINER_STACK_MIN_STACK_H
