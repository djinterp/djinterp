/*******************************************************************************
* djinterp [parse.commonmark]                                  commonmark_tree.c
*
* The CommonMark tree: definitions for commonmark_tree.h.
*   BUILDING. An ENTER adds a node under the open one and opens it; an EXIT
* closes the open node, which must be the event's; a LEAF adds a node and
* leaves the open one open. A node's texts are copied into the arena as it is
* added, each with a NUL after it, so the tree outlives its reader.
*   STORAGE. Nodes and text grow through storage.h's d_parse_grow when the
* tree owns them; on caller storage, a full array fails the tree. The first
* failure is reported, as the reader's storage diagnostic, with the event's
* span.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/parse/c/commonmark/commonmark_tree.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.14
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../../../inc/djinterp/modules/parse/c/commonmark/commonmark_tree.h"  // corresponding header
// std
#include <string.h>  // memcpy, memset, strlen
#if (D_INTERNAL_PARSE_COMMONMARK_HEAP == 1)
#include <stdlib.h>  // free
#endif
// djinterp
#include "../../../../../../inc/djinterp/modules/parse/c/storage.h"  // d_parse_grow
#include "./commonmark_internal.h"  // d_internal_cm_report


//==============================================================================
// 1.  STORAGE
//==============================================================================

/**
 * @brief Fails a tree whose storage is full, reporting it the first time.
 *
 * @param[in,out] _tree    the tree.
 * @param[in,out] _reader  the reader whose sink takes the report.
 * @param[in]     _what    the storage that is full.
 * @param[in]     _span    the event's span.
 * @return false.
 */
static
bool
d_internal_cm_tree_full(
    struct dj_parse_commonmark_tree*   _tree,
    struct dj_parse_commonmark_reader* _reader,
    const char*                        _what,
    struct dj_parse_span               _span
)
{
    struct dj_parse_diag_fact fact = {0};

    // only the first failure is reported
    if ((_tree->flags & D_PARSE_COMMONMARK_TREE_FAILED) == 0u)
    {
        fact = d_parse_diag_fact_text("what",
                                      _what,
                                      (uint32_t)strlen(_what));
        d_internal_cm_report(_reader,
                             (int)D_PARSE_SEVERITY_FATAL,
                             (uint16_t)D_PARSE_COMMONMARK_DIAG_STORAGE,
                             _span,
                             &fact);
    }

    _tree->flags = (uint8_t)(_tree->flags | D_PARSE_COMMONMARK_TREE_FAILED);

    return false;
}

/**
 * @brief Makes room in one of the tree's arrays, growing it where the tree
 *        owns it and the build allows.
 *
 * @param[in,out] _data      the array.
 * @param[in,out] _capacity  its capacity, raised where it grows.
 * @param[in]     _required  how many elements it must hold.
 * @param[in]     _size      the size of one element.
 * @param[in]     _owned     whether the tree owns the array.
 * @return the array, grown or not; NULL where it cannot hold them.
 */
static
void*
d_internal_cm_tree_room(
    void*     _data,
    uint32_t* _capacity,
    uint32_t  _required,
    uint32_t  _size,
    bool      _owned
)
{
    // room enough already
    if (_required <= *_capacity)
    {
        return _data;
    }

#if (D_INTERNAL_PARSE_COMMONMARK_HEAP == 1)
    return _owned ? d_parse_grow(_data,
                                 _capacity,
                                 _required,
                                 _size,
                                 1)
                  : NULL;
#else
    // without the heap no array grows
    (void)_size;
    (void)_owned;

    return NULL;
#endif  // D_INTERNAL_PARSE_COMMONMARK_HEAP
}

/**
 * @brief Copies a text into the tree's arena, with a NUL after it.
 *
 * @param[in,out] _tree    the tree.
 * @param[in]     _data    the text; may be NULL with 0.
 * @param[in]     _size    its bytes.
 * @param[out]    _at      its offset in the arena.
 * @return true; false where the arena cannot hold it.
 */
static
bool
d_internal_cm_tree_text(
    struct dj_parse_commonmark_tree* _tree,
    const char*                      _data,
    uint32_t                         _size,
    uint32_t*                        _at
)
{
    *_at = 0u;

    // nothing to copy: the arena's first byte, a NUL
    if (_size == 0u)
    {
        return true;
    }

    // text past what a node's offset can reach
    if (_size > 0xFFFFFFFEu - _tree->text_used)
    {
        return false;
    }

    char* const text =
        (char*)d_internal_cm_tree_room(
            _tree->text,
            &_tree->text_capacity,
            _tree->text_used + _size + 1u,
            1u,
            (_tree->flags & D_PARSE_COMMONMARK_TREE_OWNED) != 0u);

    // no room for it
    if (text == NULL)
    {
        return false;
    }

    _tree->text = text;
    memcpy(_tree->text + _tree->text_used,
           _data,
           (size_t)_size);
    *_at                                  = _tree->text_used;
    _tree->text[_tree->text_used + _size] = '\0';
    _tree->text_used                     += _size + 1u;

    return true;
}


//==============================================================================
// 2.  LIFETIME
//==============================================================================

/*
d_parse_commonmark_tree_init
  A tree on the caller's storage; the arena's first byte is the NUL every
empty text reads.
*/
void
d_parse_commonmark_tree_init(
    struct dj_parse_commonmark_tree*      _tree,
    struct dj_parse_commonmark_tree_node* _nodes,
    uint32_t                              _node_capacity,
    char*                                 _text,
    uint32_t                              _text_capacity
)
{
    memset(_tree,
           0,
           sizeof(*_tree));
    _tree->nodes         = _nodes;
    _tree->capacity      = (_nodes != NULL) ? _node_capacity : 0u;
    _tree->text          = _text;
    _tree->text_capacity = (_text != NULL) ? _text_capacity : 0u;
    _tree->root          = D_PARSE_COMMONMARK_NO_NODE;
    _tree->open          = D_PARSE_COMMONMARK_NO_NODE;

    // the text's first byte, the empty text's NUL
    if (_tree->text_capacity > 0u)
    {
        _tree->text[0]   = '\0';
        _tree->text_used = 1u;
    }

    return;
}

#if (D_INTERNAL_PARSE_COMMONMARK_HEAP == 1)

/*
d_parse_commonmark_tree_init_heap
  A tree on storage of its own, at its first sizes.
*/
bool
d_parse_commonmark_tree_init_heap(
    struct dj_parse_commonmark_tree* _tree
)
{
    uint32_t nodes = 0u;
    uint32_t text  = 0u;

    d_parse_commonmark_tree_init(_tree,
                                 NULL,
                                 0u,
                                 NULL,
                                 0u);
    _tree->flags = (uint8_t)D_PARSE_COMMONMARK_TREE_OWNED;
    _tree->nodes = (struct dj_parse_commonmark_tree_node*)d_parse_grow(
                       NULL,
                       &nodes,
                       (uint32_t)D_PARSE_COMMONMARK_TREE_DEFAULT_NODES,
                       (uint32_t)sizeof(struct dj_parse_commonmark_tree_node),
                       1);
    _tree->text  =
        (char*)d_parse_grow(NULL,
                            &text,
                            (uint32_t)D_PARSE_COMMONMARK_TREE_DEFAULT_TEXT,
                            1u,
                            1);

    // the heap had none to give
    if ( (_tree->nodes == NULL) ||
         (_tree->text == NULL) )
    {
        d_parse_commonmark_tree_release(_tree);

        return false;
    }

    _tree->capacity      = nodes;
    _tree->text_capacity = text;
    _tree->text[0]       = '\0';
    _tree->text_used     = 1u;

    return true;
}

#endif  // D_INTERNAL_PARSE_COMMONMARK_HEAP

/*
d_parse_commonmark_tree_reset
  An empty tree on the same storage.
*/
void
d_parse_commonmark_tree_reset(
    struct dj_parse_commonmark_tree* _tree
)
{
    _tree->count     = 0u;
    _tree->text_used = (_tree->text_capacity > 0u) ? 1u : 0u;
    _tree->root      = D_PARSE_COMMONMARK_NO_NODE;
    _tree->open      = D_PARSE_COMMONMARK_NO_NODE;
    _tree->flags     = (uint8_t)(_tree->flags &
                                 D_PARSE_COMMONMARK_TREE_OWNED);

    return;
}

/*
d_parse_commonmark_tree_release
  The heap's storage given back; caller storage is the caller's.
*/
void
d_parse_commonmark_tree_release(
    struct dj_parse_commonmark_tree* _tree
)
{
    // nothing to release
    if (_tree == NULL)
    {
        return;
    }

#if (D_INTERNAL_PARSE_COMMONMARK_HEAP == 1)
    // storage the tree took from the heap goes back to it
    if ((_tree->flags & D_PARSE_COMMONMARK_TREE_OWNED) != 0u)
    {
        free(_tree->nodes);
        free(_tree->text);
    }
#endif

    memset(_tree,
           0,
           sizeof(*_tree));
    _tree->root = D_PARSE_COMMONMARK_NO_NODE;
    _tree->open = D_PARSE_COMMONMARK_NO_NODE;

    return;
}


//==============================================================================
// 3.  BUILDING
//==============================================================================

/**
 * @brief Adds a node for an event, under the open node, its texts copied.
 *
 * @param[in,out] _tree    the tree.
 * @param[in,out] _reader  the reader, for a report.
 * @param[in]     _event   the event.
 * @return true; false where the storage is full.
 */
static
bool
d_internal_cm_tree_node(
    struct dj_parse_commonmark_tree*        _tree,
    struct dj_parse_commonmark_reader*      _reader,
    const struct dj_parse_commonmark_event* _event
)
{
    const uint32_t                              index = _tree->count;
    struct dj_parse_commonmark_tree_node* const nodes =
        (struct dj_parse_commonmark_tree_node*)d_internal_cm_tree_room(
            _tree->nodes,
            &_tree->capacity,
            index + 1u,
            (uint32_t)sizeof(struct dj_parse_commonmark_tree_node),
            (_tree->flags & D_PARSE_COMMONMARK_TREE_OWNED) != 0u);

    // no room for the node
    if (nodes == NULL)
    {
        return d_internal_cm_tree_full(_tree,
                                       _reader,
                                       "the tree's nodes",
                                       _event->span);
    }

    _tree->nodes = nodes;
    struct dj_parse_commonmark_tree_node* node = &nodes[index];
    memset(node,
           0,
           sizeof(*node));
    node->type   = _event->node;
    node->level  = _event->level;
    node->marker = _event->marker;
    node->flags  = _event->flags;
    node->start  = _event->start;
    node->span   = _event->span;
    node->parent = _tree->open;
    node->first  = D_PARSE_COMMONMARK_NO_NODE;
    node->last   = D_PARSE_COMMONMARK_NO_NODE;
    node->next   = D_PARSE_COMMONMARK_NO_NODE;

    // its text and its info kept beside the others'
    if ( (!d_internal_cm_tree_text(_tree,
                                   _event->text,
                                   _event->size,
                                   &node->text)) ||
         (!d_internal_cm_tree_text(_tree,
                                   _event->info,
                                   _event->info_size,
                                   &node->info)) )
    {
        return d_internal_cm_tree_full(_tree,
                                       _reader,
                                       "the tree's text",
                                       _event->span);
    }

    node->size      = _event->size;
    node->info_size = _event->info_size;
    _tree->count   += 1u;

    // its place: the root, or the open node's last child
    if (_tree->open == D_PARSE_COMMONMARK_NO_NODE)
    {
        _tree->root = index;
    }
    else
    {
        // after the open node's last child, or as its first
        if (nodes[_tree->open].last != D_PARSE_COMMONMARK_NO_NODE)
        {
            nodes[nodes[_tree->open].last].next = index;
        }
        else
        {
            nodes[_tree->open].first = index;
        }

        nodes[_tree->open].last   = index;
        nodes[_tree->open].count += 1u;
    }

    return true;
}

/*
d_parse_commonmark_tree_add
  One event: a node opened, closed, or added whole.
*/
bool
d_parse_commonmark_tree_add(
    struct dj_parse_commonmark_tree*        _tree,
    struct dj_parse_commonmark_reader*      _reader,
    const struct dj_parse_commonmark_event* _event
)
{
    // a tree that failed takes no more
    if ((_tree->flags & D_PARSE_COMMONMARK_TREE_FAILED) != 0u)
    {
        return false;
    }

    // each kind of event adds, closes, or ends
    switch (_event->kind)
    {
        case D_PARSE_COMMONMARK_EVENT_ENTER:
            // a second document, or a node after the first's end
            if ( (_tree->open == D_PARSE_COMMONMARK_NO_NODE) &&
                 (_tree->root != D_PARSE_COMMONMARK_NO_NODE) )
            {
                break;
            }

            // no room for the node
            if (!d_internal_cm_tree_node(_tree,
                                         _reader,
                                         _event))
            {
                return false;
            }

            _tree->open = _tree->count - 1u;

            return true;
        case D_PARSE_COMMONMARK_EVENT_LEAF:
            // a leaf outside every node
            if (_tree->open == D_PARSE_COMMONMARK_NO_NODE)
            {
                break;
            }

            return d_internal_cm_tree_node(_tree,
                                           _reader,
                                           _event);
        case D_PARSE_COMMONMARK_EVENT_EXIT:
            // the open node must be the one the event closes
            if ( (_tree->open == D_PARSE_COMMONMARK_NO_NODE) ||
                 (_tree->nodes[_tree->open].type != _event->node) )
            {
                break;
            }

            _tree->open = _tree->nodes[_tree->open].parent;

            // the document left: the tree is whole
            if (_tree->open == D_PARSE_COMMONMARK_NO_NODE)
            {
                _tree->flags = (uint8_t)(_tree->flags |
                                         D_PARSE_COMMONMARK_TREE_DONE);
            }

            return true;
        case D_PARSE_COMMONMARK_EVENT_END:
            return ((_tree->flags & D_PARSE_COMMONMARK_TREE_DONE) != 0u);
        default:
            break;
    }

    _tree->flags = (uint8_t)(_tree->flags | D_PARSE_COMMONMARK_TREE_FAILED);

    return false;
}

/*
d_parse_commonmark_tree_read
  Every event of a reader, to its end.
*/
bool
d_parse_commonmark_tree_read(
    struct dj_parse_commonmark_tree*   _tree,
    struct dj_parse_commonmark_reader* _reader
)
{
    struct dj_parse_commonmark_event event = {0};
    int                              kind  = 0;

    // every event, to the end or a failure
    do
    {
        kind = d_parse_commonmark_next(_reader,
                                       &event);

        // an event the tree could not take
        if (!d_parse_commonmark_tree_add(_tree,
                                         _reader,
                                         &event))
        {
            return false;
        }
    } while (kind != (int)D_PARSE_COMMONMARK_EVENT_END);

    return (_reader->errors == 0u);
}


//==============================================================================
// 4.  WALKING
//==============================================================================

/*
d_parse_commonmark_tree_root
  The document's node.
*/
uint32_t
d_parse_commonmark_tree_root(
    const struct dj_parse_commonmark_tree* _tree
)
{
    return _tree->root;
}

/*
d_parse_commonmark_tree_node
  A node by its index, or NULL.
*/
const struct dj_parse_commonmark_tree_node*
d_parse_commonmark_tree_node(
    const struct dj_parse_commonmark_tree* _tree,
    uint32_t                               _index
)
{
    return (_index < _tree->count) ? &_tree->nodes[_index] : NULL;
}

/*
d_parse_commonmark_tree_text
  A node's text, from the arena.
*/
const char*
d_parse_commonmark_tree_text(
    const struct dj_parse_commonmark_tree* _tree,
    uint32_t                               _index,
    uint32_t*                              _size
)
{
    const struct dj_parse_commonmark_tree_node* node =
        d_parse_commonmark_tree_node(_tree,
                                     _index);

    // no such node
    if (node == NULL)
    {
        return NULL;
    }

    // its size, where the caller asks
    if (_size != NULL)
    {
        *_size = node->size;
    }

    return (node->size > 0u) ? (_tree->text + node->text) : "";
}

/*
d_parse_commonmark_tree_info
  A node's info, from the arena.
*/
const char*
d_parse_commonmark_tree_info(
    const struct dj_parse_commonmark_tree* _tree,
    uint32_t                               _index,
    uint32_t*                              _size
)
{
    const struct dj_parse_commonmark_tree_node* node =
        d_parse_commonmark_tree_node(_tree,
                                     _index);

    // no such node
    if (node == NULL)
    {
        return NULL;
    }

    // its size, where the caller asks
    if (_size != NULL)
    {
        *_size = node->info_size;
    }

    return (node->info_size > 0u) ? (_tree->text + node->info) : "";
}
