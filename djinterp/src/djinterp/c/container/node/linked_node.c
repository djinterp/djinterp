/*******************************************************************************
* djinterp [container]                                             linked_node.c
*
* TBA
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/container/node/linked_node.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.04
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "../../../../../inc/djinterp/c/container/node/linked_node.h"  // corresponding header
// std
#include <stdlib.h>  // malloc, free


/*
d_linked_node_new
  Allocates and initializes a new `dj_linked_node`, a node with a value and a
pointer to the next node.
*/
dj_container_status_t
d_linked_node_new(
    void*                   _value,
    struct dj_linked_node*  _next_node,
    struct dj_linked_node** _out
)
{
    struct dj_linked_node* new_node = malloc(sizeof(struct dj_linked_node));

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (new_node)
    {
        new_node->value = _value;
        new_node->next  = _next_node;
    }

    *_out = new_node;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_linked_node_free
  Frees the memory allocated this dj_linked_node.
*/
void
d_linked_node_free(
    struct dj_linked_node* _node
)
{
    if (_node)
    {
        free(_node);
    }

    return;
}
