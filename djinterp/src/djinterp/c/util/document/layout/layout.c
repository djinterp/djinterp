/*******************************************************************************
* djinterp [utility]                                                    layout.c
*
* Layout trees made, copied, moved and released, and their hints replaced or
* emptied, as DLayoutDoc's builders and annotate and forget do.
*   The C++ shares unchanged subtrees between terms through shared_ptr; here
* every branch owns its children, and a copy copies them.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/util/document/layout/layout.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.11
*                                                            revised: 2026.12.21
*******************************************************************************/

#include "../../../../../../inc/djinterp/c/util/document/layout/layout.h"  // corresponding header
// std
#include <stddef.h>  // size_t, NULL
#include <stdlib.h>  // calloc, malloc, realloc, free
#include <string.h>  // memcpy, memset, strlen
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // int32_t


//==============================================================================
// 1.  INTERNAL
//==============================================================================

/**
 * @brief Copies a string; NULL copies as an empty one, so the copy is never
 *        NULL on success.
 *
 * @param[in]  _text  the string, or NULL.
 * @param[out] _copy  the copy, or NULL.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_layout_copy_text(
    const char* _text,
    char**      _copy
)
{
    size_t length = 0u;

    if (_text != NULL)
    {
        length = strlen(_text);
    }

    *_copy = (char*)malloc(length + 1u);

    if (*_copy == NULL)
    {
        return 0;
    }

    if (length > 0u)
    {
        memcpy(*_copy,
               _text,
               length);
    }

    (*_copy)[length] = '\0';

    return 1;
}

/**
 * @brief Makes room for one more child.
 *
 * @param[in,out] _nodes  the children.
 *
 * @return 1, or 0 when memory could not be had, in which case the children
 *         are as they were.
 */
static int32_t
d_internal_layout_room(
    struct dj_layout_nodes* _nodes
)
{
    struct dj_layout_node** grown    = NULL;
    size_t                  capacity = 0u;

    if (_nodes->count < _nodes->capacity)
    {
        return 1;
    }

    capacity = (_nodes->capacity == 0u) ? 4u
                                        : (_nodes->capacity * 2u);
    grown    = (struct dj_layout_node**)realloc(_nodes->items,
                                                capacity * sizeof(*grown));

    if (grown == NULL)
    {
        return 0;
    }

    _nodes->items    = grown;
    _nodes->capacity = capacity;

    return 1;
}

/**
 * @brief Appends a node allocated on its own to a branch's children, after
 *        making room; the node is released when there is none.
 *
 * @param[in,out] _parent  the branch.
 * @param[in]     _child   the node, or NULL.
 *
 * @return the node, or NULL when it was NULL or there was no room.
 */
static struct dj_layout_node*
d_internal_layout_push(
    struct dj_layout_node* _parent,
    struct dj_layout_node* _child
)
{
    if (_child == NULL)
    {
        return NULL;
    }

    if (!d_internal_layout_room(&_parent->children))
    {
        d_layout_node_free(_child);
        free(_child);

        return NULL;
    }

    _parent->children.items[_parent->children.count] = _child;
    ++_parent->children.count;

    return _child;
}


//==============================================================================
// 2.  BUILDING
//==============================================================================

/*
d_layout_node_init_leaf
  The text is copied first, the bag after.
*/
int32_t
d_layout_node_init_leaf(
    struct dj_layout_node*          _node,
    int32_t                         _kind,
    const char*                     _text,
    const struct dj_doc_attributes* _bag
)
{
    if (_node == NULL)
    {
        return 0;
    }

    memset(_node,
           0,
           sizeof(*_node));
    d_doc_attributes_init(&_node->bag);

    if ( (_kind < 0) ||
         (_kind >= D_LAYOUT_ATOM_KIND_COUNT) )
    {
        return 0;
    }

    _node->is_leaf   = 1;
    _node->atom.kind = _kind;

    if ( (!d_internal_layout_copy_text(_text,
                                       &_node->atom.text)) ||
         (!d_doc_attributes_merge(&_node->bag,
                                  _bag)) )
    {
        d_layout_node_free(_node);

        return 0;
    }

    return 1;
}

/*
d_layout_node_init_branch
  No children; the bag is copied.
*/
int32_t
d_layout_node_init_branch(
    struct dj_layout_node*          _node,
    int32_t                         _op,
    const struct dj_doc_attributes* _bag
)
{
    if (_node == NULL)
    {
        return 0;
    }

    memset(_node,
           0,
           sizeof(*_node));
    d_doc_attributes_init(&_node->bag);
    _node->op = _op;

    if (!d_doc_attributes_merge(&_node->bag,
                                _bag))
    {
        d_layout_node_free(_node);

        return 0;
    }

    return 1;
}

/*
d_layout_node_free
  Children first, each one released and then its own allocation.
*/
void
d_layout_node_free(
    struct dj_layout_node* _node
)
{
    size_t i = 0u;

    if (_node == NULL)
    {
        return;
    }

    for (i = 0u; i < _node->children.count; ++i)
    {
        d_layout_node_free(_node->children.items[i]);
        free(_node->children.items[i]);
    }

    free(_node->children.items);
    d_doc_attributes_free(&_node->bag);
    free(_node->atom.text);
    memset(_node,
           0,
           sizeof(*_node));

    return;
}

/*
d_layout_node_copy
  The node as its kind makes it, then each child's copy in order.
*/
int32_t
d_layout_node_copy(
    const struct dj_layout_node* _node,
    struct dj_layout_node*       _copy
)
{
    struct dj_layout_node* child = NULL;
    int32_t                made  = 0;
    size_t                 i     = 0u;

    if (_copy == NULL)
    {
        return 0;
    }

    memset(_copy,
           0,
           sizeof(*_copy));

    if (_node == NULL)
    {
        return 0;
    }

    if (_node->is_leaf)
    {
        return d_layout_node_init_leaf(_copy,
                                       _node->atom.kind,
                                       _node->atom.text,
                                       &_node->bag);
    }

    if (!d_layout_node_init_branch(_copy,
                                   _node->op,
                                   &_node->bag))
    {
        return 0;
    }

    for (i = 0u; i < _node->children.count; ++i)
    {
        child = (struct dj_layout_node*)calloc(1u,
                                               sizeof(*child));
        made  = 0;

        if (child != NULL)
        {
            made = d_layout_node_copy(_node->children.items[i],
                                      child);
        }

        if (!made)
        {
            free(child);
            d_layout_node_free(_copy);

            return 0;
        }

        if (d_internal_layout_push(_copy,
                                   child) == NULL)
        {
            d_layout_node_free(_copy);

            return 0;
        }
    }

    return 1;
}

/*
d_layout_add_leaf
  The leaf is made on its own, then appended.
*/
struct dj_layout_node*
d_layout_add_leaf(
    struct dj_layout_node*          _parent,
    int32_t                         _kind,
    const char*                     _text,
    const struct dj_doc_attributes* _bag
)
{
    struct dj_layout_node* child = NULL;

    if ( (_parent == NULL) ||
         (_parent->is_leaf) )
    {
        return NULL;
    }

    child = (struct dj_layout_node*)calloc(1u,
                                           sizeof(*child));

    if (child == NULL)
    {
        return NULL;
    }

    if (!d_layout_node_init_leaf(child,
                                 _kind,
                                 _text,
                                 _bag))
    {
        free(child);

        return NULL;
    }

    return d_internal_layout_push(_parent,
                                  child);
}

/*
d_layout_add_branch
  As d_layout_add_leaf.
*/
struct dj_layout_node*
d_layout_add_branch(
    struct dj_layout_node*          _parent,
    int32_t                         _op,
    const struct dj_doc_attributes* _bag
)
{
    struct dj_layout_node* child = NULL;

    if ( (_parent == NULL) ||
         (_parent->is_leaf) )
    {
        return NULL;
    }

    child = (struct dj_layout_node*)calloc(1u,
                                           sizeof(*child));

    if (child == NULL)
    {
        return NULL;
    }

    if (!d_layout_node_init_branch(child,
                                   _op,
                                   _bag))
    {
        free(child);

        return NULL;
    }

    return d_internal_layout_push(_parent,
                                  child);
}

/*
d_layout_add_node
  Room is made before anything moves, so a failure leaves both alone.
*/
struct dj_layout_node*
d_layout_add_node(
    struct dj_layout_node* _parent,
    struct dj_layout_node* _node
)
{
    struct dj_layout_node* child = NULL;

    if ( (_parent == NULL)  ||
         (_node == NULL)    ||
         (_parent->is_leaf) )
    {
        return NULL;
    }

    if (!d_internal_layout_room(&_parent->children))
    {
        return NULL;
    }

    child = (struct dj_layout_node*)malloc(sizeof(*child));

    if (child == NULL)
    {
        return NULL;
    }

    memcpy(child,
           _node,
           sizeof(*child));
    memset(_node,
           0,
           sizeof(*_node));

    return d_internal_layout_push(_parent,
                                  child);
}


//==============================================================================
// 3.  ANNOTATIONS
//==============================================================================

/*
d_layout_annotate
  Post-order: the C++'s evaluate folds the children before it calls the
tagger on their parent.
*/
int32_t
d_layout_annotate(
    struct dj_layout_node* _node,
    dj_layout_tag_fn       _tag,
    void*                  _context
)
{
    struct dj_doc_attributes fresh = D_DOC_ATTRIBUTES_INIT;
    size_t                   i     = 0u;

    if ( (_node == NULL) ||
         (_tag == NULL) )
    {
        return 0;
    }

    for (i = 0u; i < _node->children.count; ++i)
    {
        if (!d_layout_annotate(_node->children.items[i],
                               _tag,
                               _context))
        {
            return 0;
        }
    }

    if (!_tag(_context,
              _node,
              &fresh))
    {
        d_doc_attributes_free(&fresh);

        return 0;
    }

    d_doc_attributes_free(&_node->bag);
    _node->bag = fresh;

    return 1;
}

/*
d_layout_forget
  Every bag at every depth, emptied.
*/
void
d_layout_forget(
    struct dj_layout_node* _node
)
{
    size_t i = 0u;

    if (_node == NULL)
    {
        return;
    }

    for (i = 0u; i < _node->children.count; ++i)
    {
        d_layout_forget(_node->children.items[i]);
    }

    d_doc_attributes_free(&_node->bag);

    return;
}
