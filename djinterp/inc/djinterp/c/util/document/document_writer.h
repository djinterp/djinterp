/*******************************************************************************
* djinterp [utility]                                           document_writer.h
*
* A document tree built through cursors that keep their place: its nodes
* sit in one array that only grows, and a cursor is the array's writer and a
* node's index, so a cursor stays on its node however much is added
* elsewhere, and several can be held and written to in any order.
*   This is the C++ DDocumentWriter, DCursor and the node views
* (cpp/util/document/document_writer.hpp) in C, and a suite holds the two to
* one array, node for node, for the same writes.
*   DOCUMENT ORDER is the tree's, not the order of the writes: build the
* skeleton, keep a cursor for each region, then fill the regions as their
* data comes; the printer (document_printer.h) writes each region in its
* place.
*   A NODE has a name, text, a kind (enum dj_doc_node_kind, numbered as the
* C++'s DXmlNodeKind), attributes in the order they were added, duplicates
* kept, and its links: its parent, first and last children, and next
* sibling, each an index or D_DOC_NONE. The root is node 0. A sibling added
* to the root, or a second root, is in the array but under no node, so it
* is never printed, as in the C++.
*   Strings are C strings, copied in; a NUL ends one.
*
* HOW TO USE
* ----------
*   Start a struct dj_doc_writer with d_doc_writer_init and make its root
* with d_doc_writer_root; build with the d_doc_cursor_ functions; read nodes
* with d_doc_writer_node; end with d_doc_writer_free. d_doc_head_put and
* d_doc_broadcast are to_head and broadcast: one turns events into child
* elements under a head, the other gives each event to several sinks.
*
* OPTIONS
* -------
*   Each node's name, text, kind and attributes.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/util/document/document_writer.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.11
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE ARRAY
    ---------
    1.  D_DOC_NONE
    2.  dj_doc_node_kind
    3.  dj_doc_node
    4.  dj_doc_writer
    5.  dj_doc_cursor
2.  THE WRITER
    ----------
    1.  d_doc_writer_init
    2.  d_doc_writer_free
    3.  d_doc_writer_root
    4.  d_doc_writer_at
    5.  d_doc_writer_node
    6.  d_doc_writer_node_count
3.  CURSORS
    -------
    1.  d_doc_cursor_append_child
    2.  d_doc_cursor_open_child
    3.  d_doc_cursor_append
    4.  d_doc_cursor_text
    5.  d_doc_cursor_attr
    6.  d_doc_cursor_kind
    7.  d_doc_cursor_node
4.  FAN-OUT
    -------
    1.  dj_doc_event_render_fn
    2.  dj_doc_head
    3.  d_doc_head_put
    4.  dj_doc_event_sink
    5.  d_doc_head_sink
    6.  d_doc_broadcast
*/

#ifndef DJINTERP_C_UTIL_DOCUMENT_WRITER_H
#define DJINTERP_C_UTIL_DOCUMENT_WRITER_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../djinterp.h"         // framework root
#include "../../dstring.h"          // dj_string
#include "./document_attributes.h"  // dj_doc_attribute
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // int32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  THE ARRAY
//==============================================================================

// 1.1    D_DOC_NONE
//------------------------------------------------------------------------------
// D_DOC_NONE
//   constant: k_none: the index of no node.
#define D_DOC_NONE ((dj_index)-1)

// 1.2    dj_doc_node_kind
//------------------------------------------------------------------------------
// dj_doc_node_kind
//   enum: DXmlNodeKind: a node's kind, as the DOM numbers it. The printer
// writes text, comments and CDATA as themselves and any other kind as an
// element.
enum dj_doc_node_kind
{
    D_DOC_NODE_UNKNOWN                = 0,
    D_DOC_NODE_ELEMENT                = 1,
    D_DOC_NODE_ATTRIBUTE              = 2,
    D_DOC_NODE_TEXT                   = 3,
    D_DOC_NODE_CDATA_SECTION          = 4,
    D_DOC_NODE_ENTITY_REFERENCE       = 5,
    D_DOC_NODE_PROCESSING_INSTRUCTION = 7,
    D_DOC_NODE_COMMENT                = 8,
    D_DOC_NODE_DOCUMENT               = 9,
    D_DOC_NODE_DOCUMENT_TYPE          = 10,
    D_DOC_NODE_DOCUMENT_FRAGMENT      = 11,
    D_DOC_NODE_NOTATION               = 12
};

// 1.3    dj_doc_node
//------------------------------------------------------------------------------
// dj_doc_node
//   struct: DDocNode: its name and text, each owned and never NULL; its
// kind; its links; and its attributes, owned, how many there are and how
// many there is room for.
struct dj_doc_node
{
    char*                    name;
    char*                    text;
    int32_t                  kind;
    dj_index                 parent;
    dj_index                 first_child;
    dj_index                 last_child;
    dj_index                 next_sibling;
    struct dj_doc_attribute* attributes;
    size_t                   attribute_count;
    size_t                   attribute_capacity;
};

// 1.4    dj_doc_writer
//------------------------------------------------------------------------------
// dj_doc_writer
//   struct: DDocumentWriter: the nodes, how many there are and how many
// there is room for. A zeroed writer is an empty one.
struct dj_doc_writer
{
    struct dj_doc_node* nodes;
    size_t              count;
    size_t              capacity;
};

// 1.5    dj_doc_cursor
//------------------------------------------------------------------------------
// dj_doc_cursor
//   struct: DCursor: a writer and the index of the node it is on. It is a
// value: copy it freely.
struct dj_doc_cursor
{
    struct dj_doc_writer* writer;
    dj_index              node;
};


//==============================================================================
// 2.  THE WRITER
//==============================================================================

// 2.1    d_doc_writer_init
//------------------------------------------------------------------------------
/**
 * @brief Empties a writer that holds nothing yet; it cannot fail.
 *
 * @param[out] _writer  the writer.
 */
void
d_doc_writer_init(
    struct dj_doc_writer* _writer
);

// 2.2    d_doc_writer_free
//------------------------------------------------------------------------------
/**
 * @brief Releases every node, and zeroes the writer; it cannot fail.
 *
 * @param[in,out] _writer  the writer, or NULL.
 */
void
d_doc_writer_free(
    struct dj_doc_writer* _writer
);

// 2.3    d_doc_writer_root
//------------------------------------------------------------------------------
/**
 * @brief root: adds a node under no parent; the first is the root, node 0.
 *
 * @param[in,out] _writer  the writer.
 * @param[in]     _name    its name, or NULL for an empty one.
 * @param[out]    _cursor  a cursor on it, or NULL.
 *
 * @return 1, or 0 when the writer is null or memory could not be had, in
 *         which case nothing is added.
 */
int32_t
d_doc_writer_root(
    struct dj_doc_writer* _writer,
    const char*           _name,
    struct dj_doc_cursor* _cursor
);

// 2.4    d_doc_writer_at
//------------------------------------------------------------------------------
/**
 * @brief at: a cursor on a node by its index; it cannot fail.
 *
 * @param[in] _writer  the writer.
 * @param[in] _index   the index; a cursor on an index out of range does
 *                     nothing.
 *
 * @return the cursor.
 */
struct dj_doc_cursor
d_doc_writer_at(
    struct dj_doc_writer* _writer,
    dj_index              _index
);

// 2.5    d_doc_writer_node
//------------------------------------------------------------------------------
/**
 * @brief A node by its index, to read; it cannot fail.
 *
 * @param[in] _writer  the writer, or NULL.
 * @param[in] _index   the index.
 *
 * @return the node, owned by the writer and moved by its next addition, or
 *         NULL when the index is out of range.
 */
const struct dj_doc_node*
d_doc_writer_node(
    const struct dj_doc_writer* _writer,
    dj_index                    _index
);

// 2.6    d_doc_writer_node_count
//------------------------------------------------------------------------------
/**
 * @brief node_count: how many nodes the writer holds; it cannot fail.
 *
 * @param[in] _writer  the writer, or NULL.
 *
 * @return the count.
 */
size_t
d_doc_writer_node_count(
    const struct dj_doc_writer* _writer
);


//==============================================================================
// 3.  CURSORS
//==============================================================================

// 3.1    d_doc_cursor_append_child
//------------------------------------------------------------------------------
/**
 * @brief append_child: adds an element after the node's last child; the
 *        cursor stays where it is.
 *
 * @param[in] _cursor  the cursor.
 * @param[in] _name    the element's name, or NULL for an empty one.
 *
 * @return 1, or 0 when the cursor is not on a node or memory could not be
 *         had, in which case nothing is added.
 */
int32_t
d_doc_cursor_append_child(
    struct dj_doc_cursor _cursor,
    const char*          _name
);

// 3.2    d_doc_cursor_open_child
//------------------------------------------------------------------------------
/**
 * @brief open_child: adds an element after the node's last child, and gives
 *        a cursor on it.
 *
 * @param[in]  _cursor  the cursor.
 * @param[in]  _name    the element's name, or NULL for an empty one.
 * @param[out] _child   a cursor on the element.
 *
 * @return as d_doc_cursor_append_child; on failure `_child` is on no node.
 */
int32_t
d_doc_cursor_open_child(
    struct dj_doc_cursor  _cursor,
    const char*           _name,
    struct dj_doc_cursor* _child
);

// 3.3    d_doc_cursor_append
//------------------------------------------------------------------------------
/**
 * @brief append: adds an element right after the node, under its parent,
 *        and gives a cursor on it.
 *
 * @param[in]  _cursor   the cursor.
 * @param[in]  _name     the element's name, or NULL for an empty one.
 * @param[out] _sibling  a cursor on the element.
 *
 * @return as d_doc_cursor_open_child.
 */
int32_t
d_doc_cursor_append(
    struct dj_doc_cursor  _cursor,
    const char*           _name,
    struct dj_doc_cursor* _sibling
);

// 3.4    d_doc_cursor_text
//------------------------------------------------------------------------------
/**
 * @brief text: replaces the node's text.
 *
 * @param[in] _cursor  the cursor.
 * @param[in] _text    the text, or NULL for an empty one.
 *
 * @return 1, or 0 when the cursor is not on a node or memory could not be
 *         had, in which case the text is as it was.
 */
int32_t
d_doc_cursor_text(
    struct dj_doc_cursor _cursor,
    const char*          _text
);

// 3.5    d_doc_cursor_attr
//------------------------------------------------------------------------------
/**
 * @brief attr: adds an attribute after the node's others, even one whose
 *        name it has.
 *
 * @param[in] _cursor  the cursor.
 * @param[in] _name    the name, or NULL for an empty one.
 * @param[in] _value   the value, or NULL for an empty one.
 *
 * @return 1, or 0 when the cursor is not on a node or memory could not be
 *         had, in which case nothing is added.
 */
int32_t
d_doc_cursor_attr(
    struct dj_doc_cursor _cursor,
    const char*          _name,
    const char*          _value
);

// 3.6    d_doc_cursor_kind
//------------------------------------------------------------------------------
/**
 * @brief kind: sets the node's kind.
 *
 * @param[in] _cursor  the cursor.
 * @param[in] _kind    an enum dj_doc_node_kind, or any other number, which
 *                     prints as an element.
 *
 * @return 1, or 0 when the cursor is not on a node.
 */
int32_t
d_doc_cursor_kind(
    struct dj_doc_cursor _cursor,
    int32_t              _kind
);

// 3.7    d_doc_cursor_node
//------------------------------------------------------------------------------
/**
 * @brief view: the node a cursor is on, to read; it cannot fail.
 *
 * @param[in] _cursor  the cursor.
 *
 * @return as d_doc_writer_node.
 */
const struct dj_doc_node*
d_doc_cursor_node(
    struct dj_doc_cursor _cursor
);


//==============================================================================
// 4.  FAN-OUT
//==============================================================================

// 4.1    dj_doc_event_render_fn
//------------------------------------------------------------------------------
// dj_doc_event_render_fn
//   type: appends the text an event renders as; 1, or 0 when it failed.
typedef int32_t (*dj_doc_event_render_fn)(void*             _context,
                                          const void*       _event,
                                          struct dj_string* _out);

// 4.2    dj_doc_head
//------------------------------------------------------------------------------
// dj_doc_head
//   struct: to_head's sink: the cursor under which each event becomes an
// element, the element's name, borrowed, and the renderer of its text with
// what it is given.
struct dj_doc_head
{
    struct dj_doc_cursor   head;
    const char*            element;
    dj_doc_event_render_fn render;
    void*                  context;
};

// 4.3    d_doc_head_put
//------------------------------------------------------------------------------
/**
 * @brief to_head's call: adds an element under the head whose text is what
 *        the event renders as.
 *
 * @param[in] _head   the head.
 * @param[in] _event  the event.
 *
 * @return 1, or 0 when the head is null, the renderer failed or memory could
 *         not be had; an element added before the renderer failed stays.
 */
int32_t
d_doc_head_put(
    const struct dj_doc_head* _head,
    const void*               _event
);

// 4.4    dj_doc_event_sink
//------------------------------------------------------------------------------
// dj_doc_event_sink
//   struct: a sink of events: what takes one, 1, or 0 when it failed, and
// what it is given; d_doc_head_sink makes one of a head.
struct dj_doc_event_sink
{
    int32_t (*put)(const void* _self,
                   const void* _event);
    const void* self;
};

// 4.5    d_doc_head_sink
//------------------------------------------------------------------------------
/**
 * @brief to_head: a head as a sink of events, each put as d_doc_head_put
 *        puts it; it cannot fail.
 *
 * @param[in] _head  the head; it must outlive the sink.
 *
 * @return the sink.
 */
struct dj_doc_event_sink
d_doc_head_sink(
    const struct dj_doc_head* _head
);

// 4.6    d_doc_broadcast
//------------------------------------------------------------------------------
/**
 * @brief broadcast's call: gives an event to each sink in order, all of
 *        them, as the C++'s fold does.
 *
 * @param[in] _sinks  the sinks.
 * @param[in] _count  how many.
 * @param[in] _event  the event.
 *
 * @return 1, or 0 when the sinks are null or a sink failed.
 */
int32_t
d_doc_broadcast(
    const struct dj_doc_event_sink* _sinks,
    size_t                          _count,
    const void*                     _event
);

D_EXTERN_C_END


#endif  // DJINTERP_C_UTIL_DOCUMENT_WRITER_H
