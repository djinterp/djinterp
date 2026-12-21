/*******************************************************************************
* djinterp [utility]                                           document_writer.c
*
* The node array and its cursors, as DDocumentWriter's and DCursor's: a node
* is added at the array's end and linked in; nothing is ever removed, so an
* index stays good for the writer's life.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/util/document/document_writer.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.11
*                                                            revised: 2026.12.21
*******************************************************************************/

#include "../../../../../inc/djinterp/c/util/document/document_writer.h"  // corresponding header
// std
#include <stddef.h>  // size_t, NULL
#include <stdlib.h>  // malloc, realloc, free
#include <string.h>  // memcpy, memset, strlen
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // int32_t


//==============================================================================
// 1.  INTERNAL
//==============================================================================

/**
 * @brief Copies a string that is never NULL after: NULL copies as empty.
 *
 * @param[in]  _text  the string, or NULL.
 * @param[out] _copy  the copy.
 *
 * @return 1, or 0 when memory could not be had.
 */
static int32_t
d_internal_doc_writer_copy(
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
 * @brief Gives the node a cursor is on, to change.
 *
 * @param[in] _cursor  the cursor.
 *
 * @return the node, or NULL when the cursor is on none.
 */
static struct dj_doc_node*
d_internal_doc_writer_focus(
    struct dj_doc_cursor _cursor
)
{
    if (_cursor.writer == NULL)
    {
        return NULL;
    }

    if ( (_cursor.node < 0) ||
         ((size_t)_cursor.node >= _cursor.writer->count) )
    {
        return NULL;
    }

    return &_cursor.writer->nodes[_cursor.node];
}

/**
 * @brief m_add: adds an element of a name under a parent, unlinked, at the
 *        array's end.
 *
 * @param[in,out] _writer  the writer.
 * @param[in]     _name    the name, or NULL.
 * @param[in]     _parent  the parent's index, or D_DOC_NONE.
 * @param[out]    _index   the new node's index.
 *
 * @return 1, or 0 when memory could not be had, in which case nothing is
 *         added.
 */
static int32_t
d_internal_doc_writer_add(
    struct dj_doc_writer* _writer,
    const char*           _name,
    dj_index              _parent,
    dj_index*             _index
)
{
    struct dj_doc_node* grown    = NULL;
    struct dj_doc_node* node     = NULL;
    size_t              capacity = 0u;

    if (_writer->count == _writer->capacity)
    {
        capacity = (_writer->capacity == 0u) ? 16u
                                             : (_writer->capacity * 2u);
        grown    = (struct dj_doc_node*)realloc(_writer->nodes,
                                                capacity * sizeof(*grown));

        if (grown == NULL)
        {
            return 0;
        }

        _writer->nodes    = grown;
        _writer->capacity = capacity;
    }

    node = &_writer->nodes[_writer->count];
    memset(node,
           0,
           sizeof(*node));

    if (!d_internal_doc_writer_copy(_name,
                                    &node->name))
    {
        return 0;
    }

    if (!d_internal_doc_writer_copy(NULL,
                                    &node->text))
    {
        free(node->name);

        return 0;
    }

    node->kind         = D_DOC_NODE_ELEMENT;
    node->parent       = _parent;
    node->first_child  = D_DOC_NONE;
    node->last_child   = D_DOC_NONE;
    node->next_sibling = D_DOC_NONE;
    *_index            = (dj_index)_writer->count;
    ++_writer->count;

    return 1;
}

/**
 * @brief m_link_child: links a node as its parent's last child.
 *
 * @param[in,out] _writer  the writer.
 * @param[in]     _parent  the parent's index.
 * @param[in]     _child   the child's index.
 */
static void
d_internal_doc_writer_link(
    struct dj_doc_writer* _writer,
    dj_index              _parent,
    dj_index              _child
)
{
    struct dj_doc_node* parent = &_writer->nodes[_parent];

    if (parent->first_child == D_DOC_NONE)
    {
        parent->first_child = _child;
        parent->last_child  = _child;

        return;
    }

    _writer->nodes[parent->last_child].next_sibling = _child;
    parent->last_child                              = _child;

    return;
}

/**
 * @brief Adapts d_doc_head_put to a sink's call.
 *
 * @param[in] _self   the head.
 * @param[in] _event  the event.
 *
 * @return as d_doc_head_put.
 */
static int32_t
d_internal_doc_head_put(
    const void* _self,
    const void* _event
)
{
    return d_doc_head_put((const struct dj_doc_head*)_self,
                          _event);
}


//==============================================================================
// 2.  THE WRITER
//==============================================================================

/*
d_doc_writer_init
  No nodes.
*/
void
d_doc_writer_init(
    struct dj_doc_writer* _writer
)
{
    if (_writer == NULL)
    {
        return;
    }

    memset(_writer,
           0,
           sizeof(*_writer));

    return;
}

/*
d_doc_writer_free
  Each node's strings and attributes, then the array.
*/
void
d_doc_writer_free(
    struct dj_doc_writer* _writer
)
{
    struct dj_doc_node* node = NULL;
    size_t              i    = 0u;
    size_t              a    = 0u;

    if (_writer == NULL)
    {
        return;
    }

    for (i = 0u; i < _writer->count; ++i)
    {
        node = &_writer->nodes[i];

        for (a = 0u; a < node->attribute_count; ++a)
        {
            free(node->attributes[a].key);
            free(node->attributes[a].value);
        }

        free(node->attributes);
        free(node->name);
        free(node->text);
    }

    free(_writer->nodes);
    memset(_writer,
           0,
           sizeof(*_writer));

    return;
}

/*
d_doc_writer_root
  A node under no parent.
*/
int32_t
d_doc_writer_root(
    struct dj_doc_writer* _writer,
    const char*           _name,
    struct dj_doc_cursor* _cursor
)
{
    dj_index index = D_DOC_NONE;

    if (_cursor != NULL)
    {
        _cursor->writer = _writer;
        _cursor->node   = D_DOC_NONE;
    }

    if (_writer == NULL)
    {
        return 0;
    }

    if (!d_internal_doc_writer_add(_writer,
                                   _name,
                                   D_DOC_NONE,
                                   &index))
    {
        return 0;
    }

    if (_cursor != NULL)
    {
        _cursor->node = index;
    }

    return 1;
}

/*
d_doc_writer_at
  The writer and the index, unchecked until used.
*/
struct dj_doc_cursor
d_doc_writer_at(
    struct dj_doc_writer* _writer,
    dj_index              _index
)
{
    struct dj_doc_cursor cursor = { NULL, D_DOC_NONE };

    cursor.writer = _writer;
    cursor.node   = _index;

    return cursor;
}

/*
d_doc_writer_node
  Checked against the count.
*/
const struct dj_doc_node*
d_doc_writer_node(
    const struct dj_doc_writer* _writer,
    dj_index                    _index
)
{
    if (_writer == NULL)
    {
        return NULL;
    }

    if ( (_index < 0) ||
         ((size_t)_index >= _writer->count) )
    {
        return NULL;
    }

    return &_writer->nodes[_index];
}

/*
d_doc_writer_node_count
  The count.
*/
size_t
d_doc_writer_node_count(
    const struct dj_doc_writer* _writer
)
{
    if (_writer == NULL)
    {
        return 0u;
    }

    return _writer->count;
}


//==============================================================================
// 3.  CURSORS
//==============================================================================

/*
d_doc_cursor_append_child
  open_child, its cursor dropped.
*/
int32_t
d_doc_cursor_append_child(
    struct dj_doc_cursor _cursor,
    const char*          _name
)
{
    struct dj_doc_cursor child = { NULL, D_DOC_NONE };

    return d_doc_cursor_open_child(_cursor,
                                   _name,
                                   &child);
}

/*
d_doc_cursor_open_child
  Added under the node, then linked last.
*/
int32_t
d_doc_cursor_open_child(
    struct dj_doc_cursor  _cursor,
    const char*           _name,
    struct dj_doc_cursor* _child
)
{
    dj_index index = D_DOC_NONE;

    if (_child != NULL)
    {
        _child->writer = _cursor.writer;
        _child->node   = D_DOC_NONE;
    }

    if (d_internal_doc_writer_focus(_cursor) == NULL)
    {
        return 0;
    }

    if (!d_internal_doc_writer_add(_cursor.writer,
                                   _name,
                                   _cursor.node,
                                   &index))
    {
        return 0;
    }

    d_internal_doc_writer_link(_cursor.writer,
                               _cursor.node,
                               index);

    if (_child != NULL)
    {
        _child->node = index;
    }

    return 1;
}

/*
d_doc_cursor_append
  Added under the node's parent and linked right after the node; the
parent's last child moves only when the node was it.
*/
int32_t
d_doc_cursor_append(
    struct dj_doc_cursor  _cursor,
    const char*           _name,
    struct dj_doc_cursor* _sibling
)
{
    struct dj_doc_node* focus  = NULL;
    dj_index            parent = D_DOC_NONE;
    dj_index            index  = D_DOC_NONE;

    if (_sibling != NULL)
    {
        _sibling->writer = _cursor.writer;
        _sibling->node   = D_DOC_NONE;
    }

    focus = d_internal_doc_writer_focus(_cursor);

    if (focus == NULL)
    {
        return 0;
    }

    parent = focus->parent;

    if (!d_internal_doc_writer_add(_cursor.writer,
                                   _name,
                                   parent,
                                   &index))
    {
        return 0;
    }

    focus = &_cursor.writer->nodes[_cursor.node];
    _cursor.writer->nodes[index].next_sibling = focus->next_sibling;
    focus->next_sibling                       = index;

    if ( (parent != D_DOC_NONE) &&
         (_cursor.writer->nodes[parent].last_child == _cursor.node) )
    {
        _cursor.writer->nodes[parent].last_child = index;
    }

    if (_sibling != NULL)
    {
        _sibling->node = index;
    }

    return 1;
}

/*
d_doc_cursor_text
  The new text copied before the old is released.
*/
int32_t
d_doc_cursor_text(
    struct dj_doc_cursor _cursor,
    const char*          _text
)
{
    struct dj_doc_node* focus = d_internal_doc_writer_focus(_cursor);
    char*               copy  = NULL;

    if (focus == NULL)
    {
        return 0;
    }

    if (!d_internal_doc_writer_copy(_text,
                                    &copy))
    {
        return 0;
    }

    free(focus->text);
    focus->text = copy;

    return 1;
}

/*
d_doc_cursor_attr
  Appended, duplicates kept.
*/
int32_t
d_doc_cursor_attr(
    struct dj_doc_cursor _cursor,
    const char*          _name,
    const char*          _value
)
{
    struct dj_doc_node*      focus    = d_internal_doc_writer_focus(_cursor);
    struct dj_doc_attribute* grown    = NULL;
    struct dj_doc_attribute  pair     = { NULL, NULL };
    size_t                   capacity = 0u;

    if (focus == NULL)
    {
        return 0;
    }

    if (focus->attribute_count == focus->attribute_capacity)
    {
        capacity = (focus->attribute_capacity == 0u)
                       ? 4u
                       : (focus->attribute_capacity * 2u);
        grown    = (struct dj_doc_attribute*)realloc(
            focus->attributes,
            capacity * sizeof(*grown));

        if (grown == NULL)
        {
            return 0;
        }

        focus->attributes         = grown;
        focus->attribute_capacity = capacity;
    }

    if ( (!d_internal_doc_writer_copy(_name,
                                      &pair.key)) ||
         (!d_internal_doc_writer_copy(_value,
                                      &pair.value)) )
    {
        free(pair.key);

        return 0;
    }

    focus->attributes[focus->attribute_count] = pair;
    ++focus->attribute_count;

    return 1;
}

/*
d_doc_cursor_kind
  Any number is kept.
*/
int32_t
d_doc_cursor_kind(
    struct dj_doc_cursor _cursor,
    int32_t              _kind
)
{
    struct dj_doc_node* focus = d_internal_doc_writer_focus(_cursor);

    if (focus == NULL)
    {
        return 0;
    }

    focus->kind = _kind;

    return 1;
}

/*
d_doc_cursor_node
  The node, to read.
*/
const struct dj_doc_node*
d_doc_cursor_node(
    struct dj_doc_cursor _cursor
)
{
    return d_doc_writer_node(_cursor.writer,
                             _cursor.node);
}


//==============================================================================
// 4.  FAN-OUT
//==============================================================================

/*
d_doc_head_put
  The element is opened before the event is rendered, as the C++'s call
chain does it.
*/
int32_t
d_doc_head_put(
    const struct dj_doc_head* _head,
    const void*               _event
)
{
    struct dj_doc_cursor child = { NULL, D_DOC_NONE };
    struct dj_string     text  = { 0u, NULL, 0u };
    int32_t              done  = 0;

    if ( (_head == NULL) ||
         (_head->render == NULL) )
    {
        return 0;
    }

    if (!d_doc_cursor_open_child(_head->head,
                                 _head->element,
                                 &child))
    {
        return 0;
    }

    done = _head->render(_head->context,
                         _event,
                         &text);

    if (done)
    {
        done = d_doc_cursor_text(child,
                                 (text.text != NULL) ? text.text
                                                     : "");
    }

    d_string_free_contents(&text);

    return done;
}

/*
d_doc_head_sink
  The adapter over the head.
*/
struct dj_doc_event_sink
d_doc_head_sink(
    const struct dj_doc_head* _head
)
{
    struct dj_doc_event_sink sink = { NULL, NULL };

    sink.put  = d_internal_doc_head_put;
    sink.self = _head;

    return sink;
}

/*
d_doc_broadcast
  Every sink is called, failed or not.
*/
int32_t
d_doc_broadcast(
    const struct dj_doc_event_sink* _sinks,
    size_t                          _count,
    const void*                     _event
)
{
    int32_t done = 1;
    size_t  i    = 0u;

    if (_sinks == NULL)
    {
        return 0;
    }

    for (i = 0u; i < _count; ++i)
    {
        if (_sinks[i].put == NULL)
        {
            done = 0;

            continue;
        }

        if (!_sinks[i].put(_sinks[i].self,
                           _event))
        {
            done = 0;
        }
    }

    return done;
}
