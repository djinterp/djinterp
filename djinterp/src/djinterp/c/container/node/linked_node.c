/*******************************************************************************
* djinterp [c][container]                                          linked_node.c
*
* TBA
*
*
* path:      /src/djinterp/c/container/node/linked_node.c
* link(s):   TBA
* author(s): TBA                                                    created: TBA
*                                                            revised: 2026.09.20
*******************************************************************************/
#include "../../../../../inc/djinterp/c/container/node/linked_node.h"


/*
d_linked_node_new
  Allocates and initializes a new `dj_linked_node`, a node with a value and a
pointer to the next node.

Parameter(s):
  _value:     the value held by this node
  _next_node: the next node in this sequence of `dj_linked_node`s.
  _out:       receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the newly-created
  dj_linked_node; NULL_ARGUMENT if _out is NULL. On a failure, *_out is NULL.
*/
dj_container_status_t d_linked_node_new(
    void*                  _value,
    struct dj_linked_node* _next_node,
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

Parameter(s):
  _node: the dj_linked_node being freed.
Return:
  none.
*/
void d_linked_node_free(
    struct dj_linked_node* _node
)
{
    if (_node)
    {
        free(_node);
    }

    return;
}
