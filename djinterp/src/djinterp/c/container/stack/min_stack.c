/*******************************************************************************
* djinterp [c][container]                                            min_stack.c
*
* TBA
*
*
* path:      /src/djinterp/c/container/stack/min_stack.c
* link(s):   TBA
* author(s): TBA                                                    created: TBA
*                                                            revised: 2026.09.29
*******************************************************************************/
#include "../../../../../inc/djinterp/c/container/stack/min_stack.h"


/*
d_min_stack_new
  Allocates and initializes a new (empty) `dj_min_stack`.
  A min-stack (minimal stack) is a LIFO (last in, first out) stack data
structure optimized to occupy minimal space.

Parameter(s):
  none
  _out: receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out set; NULL_ARGUMENT if _out is NULL. On a
  failure, *_out is NULL.
*/
dj_container_status_t d_min_stack_new(
    struct dj_min_stack** _out
)
{
    struct dj_min_stack* new_min_stack = malloc(sizeof(struct dj_min_stack));

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    // ensure that memory allocation was successful
    if (new_min_stack)
    {
        new_min_stack->top = NULL;
    }

    *_out = new_min_stack;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_min_stack_clear
  Removes all elements from the stack, freeing all associated nodes.
  After this operation, the stack will be empty but still valid for use.

Parameter(s):
  _min_stack: the stack to be cleared
Return:
  none.
*/
void d_min_stack_clear(
    struct dj_min_stack* _min_stack
)
{
    struct dj_linked_node* node;
    struct dj_linked_node* next;

    if (_min_stack)
    {
        node = _min_stack->top;

        while (node)
        {
            // save next node
            next = node->next;

            // free current node
            d_linked_node_free(node);

            // current node is now whichever node was next
            node = next;
        }

        // reset top to NULL after clearing all nodes
        _min_stack->top = NULL;
    }

    return;
}

/*
d_min_stack_peek
  Views the top element on a stack without removing it.
  The counterpart to the pop operation is push; push will insert an element
at the top of the stack. Push and pop operate according to the LIFO (last-in,
first-out) principle.

Parameter(s):
  _min_stack: the stack whose top element is being returned
  _out:       receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the value on the top of the
  stack; NULL_ARGUMENT if _min_stack or _out is NULL; EMPTY if there is no
  element to give back. On a failure, *_out is NULL.
*/
dj_container_status_t d_min_stack_peek(
    struct dj_min_stack* _min_stack,
    void**               _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_min_stack)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_min_stack->top)
    {
        return d_container_status_of(D_CONTAINER_STATUS_EMPTY);
    }

    *_out = _min_stack->top->value;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_min_stack_pop
  Removes the element at top of the given `dj_min_stack` and returns its value.

Parameter(s):
  _min_stack: the `dj_min_stack` being modified by this operation by having the
              top element removed.
  _out:       receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out set; NULL_ARGUMENT if _min_stack or _out
  is NULL; EMPTY if there is no element to give back. On a failure, *_out is
  NULL.
*/
dj_container_status_t d_min_stack_pop(
    struct dj_min_stack* _min_stack,
    void**               _out
)
{
    struct dj_linked_node* node;
    void* value;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    // required that parameter is a non-NULL reference to a non-empty min stack
    if (!_min_stack)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (!_min_stack->top)
    {
        return d_container_status_of(D_CONTAINER_STATUS_EMPTY);
    }

    // store node
    node = _min_stack->top;

    // store node's value
    value = node->value;

    // remove node from stack, making top node the node below it
    _min_stack->top = node->next;

    // free memory associated with redundant node
    d_linked_node_free(node);

    *_out = value;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_min_stack_push
  Adds an element to the top of the given `dj_min_stack`.

Parameter(s):
  _value:     a pointer to a value being added to the top of the `dj_min_stack`.
  _min_stack: the `dj_min_stack` being modified by this operation.
  _out:       receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out set; NULL_ARGUMENT if _min_stack or _out
  is NULL. On a failure, *_out is NULL.
*/
dj_container_status_t d_min_stack_push(
    struct dj_min_stack* _min_stack,
    void*                _value,
    void**               _out
)
{
    dj_container_status_t  status;
    struct dj_linked_node* new_node;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    // _min_stack cannot be null
    if (!_min_stack)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    //   attempt to allocate and initialize a new `dj_linked_node` with the
    // value provided and linked to the current top
    status = d_linked_node_new(_value, _min_stack->top, &new_node);

    // ensure allocation of new `dj_linked_node` allocation was successful
    if (d_container_failed(status))
    {
        return status;
    }

    // make the top of `_min_stack` the new node, linked to the previous top
    _min_stack->top = new_node;

    // return the original value
    *_out = _value;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_min_stack_free
  Frees the space allocated to the `dj_min_stack` and all of the
`dj_linked_node`(s) associated with it.

Parameter(s):
  _min_stack: the `dj_min_stack` being freed.
Return:
  none.
*/
void d_min_stack_free(
    struct dj_min_stack* _min_stack
)
{
    if (_min_stack)
    {
        // free all nodes
        d_min_stack_clear(_min_stack);

        // free struct itself
        free(_min_stack);
    }

    return;
}
