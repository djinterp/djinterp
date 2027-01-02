/*******************************************************************************
* djinterp [parse.json]                                              json_tree.c
*
* The JSON tree: definitions for json_tree.h.
*   APPENDING. Each new value is linked after its container's last child.
* While a container is open its own `next`, which is its sibling only once
* it is closed, holds that last child, so appending costs one step and no
* storage beside the nodes; its end puts `next` back to no node.
*   NAMES. A name is stored when its event comes and waits for its value;
* it is compared there with every earlier member's name in the open object,
* so finding a name given twice costs a pass over the object's members, the
* same pass d_parse_json_tree_member makes.
*   STORAGE. Nodes and text grow through storage.h's d_parse_grow when the
* tree owns them; caller storage never grows, and the first event it cannot
* hold is reported once and fails the tree.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/parse/c/json/json_tree.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.01
*                                                            revised: 2027.01.01
*******************************************************************************/
#include "../../../../../../inc/djinterp/modules/parse/c/json/json_tree.h"  // corresponding header
// std
#include <string.h>  // memcmp, memcpy, memset
#if (D_INTERNAL_PARSE_JSON_HEAP == 1)
    #include <stdlib.h>  // free
#endif
// djinterp
#include "../../../../../../inc/djinterp/modules/parse/c/storage.h"  // d_parse_grow
#include "./json_internal.h"                                         // reports


//==============================================================================
// 1.  STORAGE
//==============================================================================

/**
 * @brief Reports that the tree's storage for `_what` is full, once, and fails
 *        it.
 *
 * @param[in,out] _tree    the tree, failed.
 * @param[in,out] _reader  the reader, whose sink is told.
 * @param[in]     _what    what is full: "nodes" or "text".
 * @param[in]     _span    where the value that did not fit stands.
 * @return false.
 */
static bool
d_internal_json_tree_full(
    struct dj_parse_json_tree*   _tree,
    struct dj_parse_json_reader* _reader,
    const char*                  _what,
    struct dj_parse_span         _span
)
{
    // only the first failure is reported; the tree is marked failed after it
    if ((_tree->flags & D_PARSE_JSON_TREE_FAILED) == 0u)
    {
        const struct dj_parse_diag_fact fact =
            d_parse_diag_fact_text("what",
                                   _what,
                                   (uint32_t)strlen(_what));

        d_internal_json_report(_reader,
                               (int)D_PARSE_SEVERITY_FATAL,
                               (uint16_t)D_PARSE_JSON_DIAG_STORAGE,
                               _span,
                               &fact,
                               1u,
                               0xFFFFu,
                               _span);
    }

    _tree->flags |= (uint8_t)D_PARSE_JSON_TREE_FAILED;

    return false;
}

#if (D_INTERNAL_PARSE_JSON_HEAP == 1)

/**
 * @brief Grows one of the tree's arrays by the shared policy.
 *
 * @param[in]     _data      the array.
 * @param[in,out] _capacity  its capacity, raised on success.
 * @param[in]     _required  how many elements it must hold.
 * @param[in]     _size      the size of one element.
 * @param[in]     _owned     whether the tree owns the array.
 * @return the array's new address, or NULL when it could not grow.
 */
static void*
d_internal_json_tree_grow(
    void*     _data,
    uint32_t* _capacity,
    uint32_t  _required,
    uint32_t  _size,
    bool      _owned
)
{
    return d_parse_grow(_data,
                        _capacity,
                        _required,
                        _size,
                        _owned);
}

#else

/**
 * @brief Refuses to grow one of the tree's arrays: without the reader's heap,
 *        a tree holds what its caller's storage holds.
 *
 * @param[in]     _data      the array.
 * @param[in,out] _capacity  its capacity, left as it is.
 * @param[in]     _required  how many elements it would have to hold.
 * @param[in]     _size      the size of one element.
 * @param[in]     _owned     whether the tree owns the array.
 * @return NULL.
 */
static void*
d_internal_json_tree_grow(
    void*     _data,
    uint32_t* _capacity,
    uint32_t  _required,
    uint32_t  _size,
    bool      _owned
)
{
    (void)_data;
    (void)_capacity;
    (void)_required;
    (void)_size;
    (void)_owned;

    return NULL;
}

#endif  // D_INTERNAL_PARSE_JSON_HEAP

/**
 * @brief Makes room for `_bytes` more bytes of text; false where there is none.
 *
 * @param[in,out] _tree   the tree, whose text grows where it owns it.
 * @param[in]     _bytes  how many bytes more.
 * @return true when they fit, false otherwise.
 */
static bool
d_internal_json_tree_room(
    struct dj_parse_json_tree* _tree,
    uint32_t                   _bytes
)
{
    // refuse a size the 32-bit offsets cannot reach
    if (_bytes > (0xFFFFFFFEu - _tree->text_used))
    {
        return false;
    }

    // room enough already
    if ((_tree->text_used + _bytes) <= _tree->text_capacity)
    {
        return true;
    }

    // grow the text, where the heap is there to grow it
    void* const grown =
        d_internal_json_tree_grow(_tree->text,
                                  &_tree->text_capacity,
                                  _tree->text_used + _bytes,
                                  1u,
                                  ((_tree->flags &
                                    D_PARSE_JSON_TREE_OWNS_TEXT) != 0u));

    // the text could not grow
    if (grown == NULL)
    {
        return false;
    }

    _tree->text = (char*)grown;

    return true;
}

/**
 * @brief Copies an event's text into the tree, decoded and NUL-terminated, and
 *        gives its offset; D_PARSE_JSON_NO_TEXT where there is no room.
 *
 * @param[in,out] _tree    the tree.
 * @param[in]     _reader  the reader the event came from.
 * @param[in]     _event   the event, a string or a name.
 * @return the text's offset in the tree, or D_PARSE_JSON_NO_TEXT.
 */
static uint32_t
d_internal_json_tree_put(
    struct dj_parse_json_tree*         _tree,
    const struct dj_parse_json_reader* _reader,
    const struct dj_parse_json_event*  _event
)
{
    // room for the text and its terminator, or no text at all
    if (!d_internal_json_tree_room(_tree,
                                   _event->size + 1u))
    {
        return D_PARSE_JSON_NO_TEXT;
    }

    const uint32_t at = _tree->text_used;

    // the event's own text, or the reader's decoding of an escaped string
    if (_event->text != NULL)
    {
        memcpy(_tree->text + at,
               _event->text,
               _event->size);
    }
    else
    {
        // an escaped string the reader had no scratch for
        (void)d_parse_json_event_decode(_reader,
                                        _event,
                                        _tree->text + at,
                                        _event->size);
    }

    _tree->text[at + _event->size] = '\0';
    _tree->text_used += _event->size + 1u;

    return at;
}

/**
 * @brief A new node's index, its storage made; D_PARSE_JSON_NO_NODE where there
 *        is none.
 *
 * @param[in,out] _tree  the tree, whose nodes grow where it owns them.
 * @return the new node's index, or D_PARSE_JSON_NO_NODE.
 */
static uint32_t
d_internal_json_tree_new(
    struct dj_parse_json_tree* _tree
)
{
    // a count past the last index would collide with D_PARSE_JSON_NO_NODE
    if (_tree->count >= 0xFFFFFFFEu)
    {
        return D_PARSE_JSON_NO_NODE;
    }

    // full: grow the nodes, where the heap is there to grow them
    if (_tree->count >= _tree->capacity)
    {
        void* const grown =
            d_internal_json_tree_grow(_tree->nodes,
                                      &_tree->capacity,
                                      _tree->count + 1u,
                                      (uint32_t)sizeof(*_tree->nodes),
                                      ((_tree->flags &
                                        D_PARSE_JSON_TREE_OWNS_NODES) != 0u));

        // the nodes could not grow
        if (grown == NULL)
        {
            return D_PARSE_JSON_NO_NODE;
        }

        _tree->nodes = (struct dj_parse_json_node*)grown;
    }

    _tree->count += 1u;

    return _tree->count - 1u;
}


//==============================================================================
// 2.  BUILDING
//==============================================================================

/**
 * @brief Whether a member's stored name is these bytes.
 *
 * @param[in] _tree    the tree holding the name.
 * @param[in] _member  the member.
 * @param[in] _name    the bytes.
 * @param[in] _size    how many.
 * @return true when the name is those bytes, false otherwise.
 */
static bool
d_internal_json_tree_names_equal(
    const struct dj_parse_json_tree* _tree,
    const struct dj_parse_json_node* _member,
    const char*                      _name,
    uint32_t                         _size
)
{
    return ( (_member->name != D_PARSE_JSON_NO_TEXT)  &&
             (_member->name_size == _size)            &&
             (memcmp(_tree->text + _member->name,
                     _name,
                     _size) == 0) );
}

/**
 * @brief Reports the waiting name as one an earlier member has, with a note at
 *        that member's name, and flags the member to come.
 *
 * @param[in,out] _tree    the tree, whose next member is flagged.
 * @param[in,out] _reader  the reader, whose sink is told.
 * @param[in]     _first   the earlier member of that name.
 */
static void
d_internal_json_tree_duplicate(
    struct dj_parse_json_tree*       _tree,
    struct dj_parse_json_reader*     _reader,
    const struct dj_parse_json_node* _first
)
{
    const bool refused = ((_reader->options & D_PARSE_JSON_OPT_IJSON) != 0u);
    const uint32_t shown = (_tree->name_size > 64u) ? 64u : _tree->name_size;
    const struct dj_parse_diag_fact fact =
        d_parse_diag_fact_text("name",
                               _tree->text + _tree->name,
                               shown);

    d_internal_json_report(
        _reader,
        refused ? (int)D_PARSE_SEVERITY_ERROR
                : (int)D_PARSE_SEVERITY_WARNING,
        refused ? (uint16_t)D_PARSE_JSON_DIAG_DUPLICATE_REFUSED
                : (uint16_t)D_PARSE_JSON_DIAG_DUPLICATE,
        _tree->name_span,
        &fact,
        1u,
        (uint16_t)D_PARSE_JSON_DIAG_FIRST_NAMED,
        _first->name_span);

    _tree->name_flags = (uint8_t)D_PARSE_JSON_FLAG_DUPLICATE;

    return;
}

/**
 * @brief Stores a member's name, and reports it where the open object has a
 *        member of that name already.
 *
 * @param[in,out] _tree    the tree, which holds the name until its value comes.
 * @param[in,out] _reader  the reader, whose sink is told of a duplicate.
 * @param[in]     _event   the name's event.
 * @return true, or false when the text is full.
 */
static bool
d_internal_json_tree_name(
    struct dj_parse_json_tree*        _tree,
    struct dj_parse_json_reader*      _reader,
    const struct dj_parse_json_event* _event
)
{
    const uint32_t at = d_internal_json_tree_put(_tree,
                                                 _reader,
                                                 _event);

    // the name could not be stored
    if (at == D_PARSE_JSON_NO_TEXT)
    {
        return d_internal_json_tree_full(_tree,
                                         _reader,
                                         "text",
                                         _event->span);
    }

    _tree->name       = at;
    _tree->name_size  = _event->size;
    _tree->name_span  = _event->span;
    _tree->name_flags = 0u;

    // look for the name among the open object's members so far
    for (uint32_t i = _tree->nodes[_tree->open].first;
         i != D_PARSE_JSON_NO_NODE;
         i = _tree->nodes[i].next)
    {
        // an earlier member of the same name goes to the duplicate rule, once
        if (d_internal_json_tree_names_equal(_tree,
                                             &_tree->nodes[i],
                                             _tree->text + at,
                                             _event->size))
        {
            d_internal_json_tree_duplicate(_tree,
                                           _reader,
                                           &_tree->nodes[i]);
            break;
        }
    }

    return true;
}

/**
 * @brief Links a new node after its parent's last child, or makes it the root.
 *
 * @param[in,out] _tree   the tree.
 * @param[in]     _index  the new node.
 */
static void
d_internal_json_tree_link(
    struct dj_parse_json_tree* _tree,
    uint32_t                   _index
)
{
    const uint32_t parent = _tree->open;

    // the first value is the root
    if (parent == D_PARSE_JSON_NO_NODE)
    {
        _tree->root = _index;

        return;
    }

    // the parent's first child, or the last child's next sibling
    if (_tree->nodes[parent].first == D_PARSE_JSON_NO_NODE)
    {
        _tree->nodes[parent].first = _index;
    }
    else
    {
        _tree->nodes[_tree->nodes[parent].next].next = _index;
    }

    // while it is open, a container's next is its last child
    _tree->nodes[parent].next   = _index;
    _tree->nodes[parent].count += 1u;

    return;
}

/**
 * @brief The node kind of a value's event.
 *
 * @param[in] _event_kind  the event's kind, a value's.
 * @return the node's kind.
 */
static uint8_t
d_internal_json_tree_kind(
    uint8_t _event_kind
)
{
    // each value event's node kind
    switch (_event_kind)
    {
        case D_PARSE_JSON_EVENT_OBJECT_BEGIN: return D_PARSE_JSON_OBJECT;
        case D_PARSE_JSON_EVENT_ARRAY_BEGIN:  return D_PARSE_JSON_ARRAY;
        case D_PARSE_JSON_EVENT_STRING:       return D_PARSE_JSON_STRING;
        case D_PARSE_JSON_EVENT_NUMBER:       return D_PARSE_JSON_NUMBER;
        case D_PARSE_JSON_EVENT_TRUE:         return D_PARSE_JSON_TRUE;
        case D_PARSE_JSON_EVENT_FALSE:        return D_PARSE_JSON_FALSE;
        default:                              return D_PARSE_JSON_NULL;
    }
}

/**
 * @brief Adds a value's node, the waiting name its member's name.
 *
 * @param[in,out] _tree    the tree.
 * @param[in,out] _reader  the reader, whose sink is told when storage is full.
 * @param[in]     _event   the value's event.
 * @return true, or false when the nodes or the text are full.
 */
static bool
d_internal_json_tree_value(
    struct dj_parse_json_tree*        _tree,
    struct dj_parse_json_reader*      _reader,
    const struct dj_parse_json_event* _event
)
{
    const uint32_t index = d_internal_json_tree_new(_tree);
    uint32_t       text  = D_PARSE_JSON_NO_TEXT;

    // no node to hold the value
    if (index == D_PARSE_JSON_NO_NODE)
    {
        return d_internal_json_tree_full(_tree,
                                         _reader,
                                         "nodes",
                                         _event->span);
    }

    // a string or a number carries its text
    if ( (_event->kind == (uint8_t)D_PARSE_JSON_EVENT_STRING) ||
         (_event->kind == (uint8_t)D_PARSE_JSON_EVENT_NUMBER) )
    {
        text = d_internal_json_tree_put(_tree,
                                        _reader,
                                        _event);

        // the text could not be stored, so neither is the node
        if (text == D_PARSE_JSON_NO_TEXT)
        {
            _tree->count -= 1u;

            return d_internal_json_tree_full(_tree,
                                             _reader,
                                             "text",
                                             _event->span);
        }
    }

    struct dj_parse_json_node* node = &_tree->nodes[index];
    memset(node,
           0,
           sizeof(*node));
    node->kind   = d_internal_json_tree_kind(_event->kind);
    node->flags  = _event->flags;
    node->parent = _tree->open;
    node->next   = D_PARSE_JSON_NO_NODE;
    node->first  = D_PARSE_JSON_NO_NODE;
    node->text   = text;
    node->size   = (text != D_PARSE_JSON_NO_TEXT) ? _event->size : 0u;
    node->name   = D_PARSE_JSON_NO_TEXT;
    node->span   = _event->span;

    // a member takes the name read before it
    if (_tree->name != D_PARSE_JSON_NO_TEXT)
    {
        node->name       = _tree->name;
        node->name_size  = _tree->name_size;
        node->name_span  = _tree->name_span;
        node->flags     |= _tree->name_flags;

        _tree->name       = D_PARSE_JSON_NO_TEXT;
        _tree->name_flags = 0u;
    }

    d_internal_json_tree_link(_tree,
                              index);

    // a container stays open for the values inside it
    if ( (node->kind == (uint8_t)D_PARSE_JSON_OBJECT) ||
         (node->kind == (uint8_t)D_PARSE_JSON_ARRAY) )
    {
        _tree->open = index;
    }

    return true;
}

/**
 * @brief Closes the open container at its end's bracket.
 *
 * @param[in,out] _tree   the tree.
 * @param[in]     _event  the container's end, whose bracket ends its span.
 * @return true, or false when no container is open.
 */
static bool
d_internal_json_tree_close(
    struct dj_parse_json_tree*        _tree,
    const struct dj_parse_json_event* _event
)
{
    // a close with nothing open
    if (_tree->open == D_PARSE_JSON_NO_NODE)
    {
        return false;
    }

    struct dj_parse_json_node* node = &_tree->nodes[_tree->open];
    node->span.length = (_event->span.offset + _event->span.length) -
                        node->span.offset;
    node->next  = D_PARSE_JSON_NO_NODE;
    _tree->open = node->parent;

    return true;
}


//==============================================================================
// 3.  THE PUBLIC FACE
//==============================================================================

/*
d_parse_json_tree_init
  A NULL array is no room for it, whatever the capacity given; the tree is then
reset to hold nothing.
*/
void
d_parse_json_tree_init(
    struct dj_parse_json_tree* _tree,
    struct dj_parse_json_node* _nodes,
    uint32_t                   _node_capacity,
    char*                      _text,
    uint32_t                   _text_capacity
)
{
    // nothing to initialize
    if (_tree == NULL)
    {
        return;
    }

    memset(_tree,
           0,
           sizeof(*_tree));
    _tree->nodes         = _nodes;
    _tree->capacity      = (_nodes != NULL) ? _node_capacity : 0u;
    _tree->text          = _text;
    _tree->text_capacity = (_text != NULL) ? _text_capacity : 0u;
    d_parse_json_tree_reset(_tree);

    return;
}

#if (D_INTERNAL_PARSE_JSON_HEAP == 1)

/*
d_parse_json_tree_init_heap
  Both arrays are allocated at cfg_parse.h's sizes and owned, so they grow as
the text needs; a refusal releases what was had.
*/
bool
d_parse_json_tree_init_heap(
    struct dj_parse_json_tree* _tree
)
{
    // nothing to initialize
    if (_tree == NULL)
    {
        return false;
    }

    d_parse_json_tree_init(_tree,
                           NULL,
                           0u,
                           NULL,
                           0u);
    _tree->flags = (uint8_t)(D_PARSE_JSON_TREE_OWNS_NODES |
                             D_PARSE_JSON_TREE_OWNS_TEXT);

    // the first allocations, at the sizes cfg_parse.h gives
    _tree->nodes = (struct dj_parse_json_node*)d_parse_grow(
                       NULL,
                       &_tree->capacity,
                       (uint32_t)D_PARSE_JSON_TREE_DEFAULT_NODES,
                       (uint32_t)sizeof(*_tree->nodes),
                       1);
    _tree->text  = (char*)d_parse_grow(NULL,
                                       &_tree->text_capacity,
                                       (uint32_t)D_PARSE_JSON_TREE_DEFAULT_TEXT,
                                       1u,
                                       1);

    // either allocation failed: give back what the other took
    if ( (_tree->nodes == NULL) ||
         (_tree->text == NULL) )
    {
        d_parse_json_tree_release(_tree);

        return false;
    }

    return true;
}

#endif  // D_INTERNAL_PARSE_JSON_HEAP

/*
d_parse_json_tree_reset
  The storage, and whether the tree owns it, are kept; what it held, its open
container and its waiting name are forgotten.
*/
void
d_parse_json_tree_reset(
    struct dj_parse_json_tree* _tree
)
{
    // nothing to reset
    if (_tree == NULL)
    {
        return;
    }

    _tree->count      = 0u;
    _tree->text_used  = 0u;
    _tree->root       = D_PARSE_JSON_NO_NODE;
    _tree->open       = D_PARSE_JSON_NO_NODE;
    _tree->name       = D_PARSE_JSON_NO_TEXT;
    _tree->name_size  = 0u;
    _tree->name_flags = 0u;
    _tree->flags     &= (uint8_t)(D_PARSE_JSON_TREE_OWNS_NODES |
                                  D_PARSE_JSON_TREE_OWNS_TEXT);
    memset(&_tree->name_span,
           0,
           sizeof(_tree->name_span));

    return;
}

/*
d_parse_json_tree_release
  Only the arrays the tree owns are freed; it is then as init leaves it with no
storage.
*/
void
d_parse_json_tree_release(
    struct dj_parse_json_tree* _tree
)
{
    // nothing to release
    if (_tree == NULL)
    {
        return;
    }

#if (D_INTERNAL_PARSE_JSON_HEAP == 1)
    // free only the nodes the tree allocated
    if ((_tree->flags & D_PARSE_JSON_TREE_OWNS_NODES) != 0u)
    {
        free(_tree->nodes);
    }

    // free only the text the tree allocated
    if ((_tree->flags & D_PARSE_JSON_TREE_OWNS_TEXT) != 0u)
    {
        free(_tree->text);
    }
#endif  // D_INTERNAL_PARSE_JSON_HEAP

    d_parse_json_tree_init(_tree,
                           NULL,
                           0u,
                           NULL,
                           0u);

    return;
}

/*
d_parse_json_tree_add
  A name waits for its value; a value becomes a node, linked after its parent's
last child; an end closes the open container, and the text's end marks the tree
complete. A failed tree takes nothing more.
*/
bool
d_parse_json_tree_add(
    struct dj_parse_json_tree*        _tree,
    struct dj_parse_json_reader*      _reader,
    const struct dj_parse_json_event* _event
)
{
    // refuse missing arguments, and a tree that has already failed
    if ( (_tree == NULL)    ||
         (_reader == NULL)  ||
         (_event == NULL)   ||
         ((_tree->flags & D_PARSE_JSON_TREE_FAILED) != 0u) )
    {
        return false;
    }

    // each event to the tree: a name, a value, or a container's close
    switch (_event->kind)
    {
        case D_PARSE_JSON_EVENT_NAME:
            return ( (_tree->open != D_PARSE_JSON_NO_NODE) &&
                     (d_internal_json_tree_name(_tree,
                                                _reader,
                                                _event)) );

        case D_PARSE_JSON_EVENT_OBJECT_END:
        case D_PARSE_JSON_EVENT_ARRAY_END:
            return d_internal_json_tree_close(_tree,
                                              _event);

        case D_PARSE_JSON_EVENT_END:
            _tree->flags |= (uint8_t)D_PARSE_JSON_TREE_COMPLETE;

            return true;

        case D_PARSE_JSON_EVENT_ERROR:
        case D_PARSE_JSON_EVENT_NONE:
            _tree->flags |= (uint8_t)D_PARSE_JSON_TREE_FAILED;

            return false;

        default:
            return d_internal_json_tree_value(_tree,
                                              _reader,
                                              _event);
    }
}

/*
d_parse_json_tree_read
  Each event the reader gives goes to the tree, to the text's end; any error the
reader counted on the way makes the reading a failure, though the tree keeps
what it took.
*/
bool
d_parse_json_tree_read(
    struct dj_parse_json_tree*   _tree,
    struct dj_parse_json_reader* _reader
)
{
    // refuse missing arguments
    if ( (_tree == NULL) ||
         (_reader == NULL) )
    {
        return false;
    }

    struct dj_parse_json_event event  = {0};
    uint32_t                   errors = 0u;
    int                        kind   = 0;

    errors = _reader->errors;

    // read events until the end, adding each to the tree
    do
    {
        kind = d_parse_json_next(_reader,
                                 &event);

        // an event the tree could not take stops the read
        if (!d_parse_json_tree_add(_tree,
                                   _reader,
                                   &event))
        {
            return false;
        }
    }
    while (kind != (int)D_PARSE_JSON_EVENT_END);

    return (_reader->errors == errors);
}

/*
d_parse_json_tree_root
  The root is held, so no walk is needed.
*/
uint32_t
d_parse_json_tree_root(
    const struct dj_parse_json_tree* _tree
)
{
    return (_tree != NULL) ? _tree->root : D_PARSE_JSON_NO_NODE;
}

/*
d_parse_json_tree_node
  An index at or past the count names no node.
*/
const struct dj_parse_json_node*
d_parse_json_tree_node(
    const struct dj_parse_json_tree* _tree,
    uint32_t                         _index
)
{
    // refuse a missing tree or an index past its nodes
    if ( (_tree == NULL) ||
         (_index >= _tree->count) )
    {
        return NULL;
    }

    return &_tree->nodes[_index];
}

/*
d_parse_json_tree_member
  The members are walked in order, so the first of a duplicated name is the one
found.
*/
uint32_t
d_parse_json_tree_member(
    const struct dj_parse_json_tree* _tree,
    uint32_t                         _object,
    const char*                      _name,
    uint32_t                         _size
)
{
    const struct dj_parse_json_node* object = d_parse_json_tree_node(_tree,
                                                                     _object);

    // only an object has members, and only a name with its bytes is looked for
    if ( (object == NULL)                                ||
         (object->kind != (uint8_t)D_PARSE_JSON_OBJECT)  ||
         ( (_name == NULL) &&
           (_size > 0u) ) )
    {
        return D_PARSE_JSON_NO_NODE;
    }

    // walk the members in order, first to last
    for (uint32_t i = object->first;
         i != D_PARSE_JSON_NO_NODE;
         i = _tree->nodes[i].next)
    {
        // the first member of this name wins
        if (d_internal_json_tree_names_equal(_tree,
                                             &_tree->nodes[i],
                                             _name,
                                             _size))
        {
            return i;
        }
    }

    return D_PARSE_JSON_NO_NODE;
}

/*
d_parse_json_tree_element
  A place at or past the array's count is refused at once; otherwise the
elements are walked in order, from the first.
*/
uint32_t
d_parse_json_tree_element(
    const struct dj_parse_json_tree* _tree,
    uint32_t                         _array,
    uint32_t                         _place
)
{
    const struct dj_parse_json_node* array = d_parse_json_tree_node(_tree,
                                                                    _array);

    // only an array has elements, and only up to its count
    if ( (array == NULL)                               ||
         (array->kind != (uint8_t)D_PARSE_JSON_ARRAY)  ||
         (_place >= array->count) )
    {
        return D_PARSE_JSON_NO_NODE;
    }

    uint32_t i = 0u;
    uint32_t n = 0u;

    // walk to the element at the place asked for
    for (i = array->first; n < _place; i = _tree->nodes[i].next)
    {
        n += 1u;
    }

    return i;
}

/*
d_parse_json_tree_text
  The text is stored NUL-terminated, so the pointer is usable as a string.
*/
const char*
d_parse_json_tree_text(
    const struct dj_parse_json_tree* _tree,
    uint32_t                         _index,
    uint32_t*                        _size
)
{
    const struct dj_parse_json_node* node = d_parse_json_tree_node(_tree,
                                                                   _index);

    // no node, or one with no text
    if ( (node == NULL) ||
         (node->text == D_PARSE_JSON_NO_TEXT) )
    {
        return NULL;
    }

    // the size, where the caller asked for it
    if (_size != NULL)
    {
        *_size = node->size;
    }

    return _tree->text + node->text;
}

/*
d_parse_json_tree_name
  The name is stored NUL-terminated, so the pointer is usable as a string.
*/
const char*
d_parse_json_tree_name(
    const struct dj_parse_json_tree* _tree,
    uint32_t                         _index,
    uint32_t*                        _size
)
{
    const struct dj_parse_json_node* node = d_parse_json_tree_node(_tree,
                                                                   _index);

    // no node, or one with no name
    if ( (node == NULL) ||
         (node->name == D_PARSE_JSON_NO_TEXT) )
    {
        return NULL;
    }

    // the size, where the caller asked for it
    if (_size != NULL)
    {
        *_size = node->name_size;
    }

    return _tree->text + node->name;
}

/*
d_parse_json_tree_integer
  The number's spelling, stored as read, is converted by d_parse_json_integer.
*/
int
d_parse_json_tree_integer(
    const struct dj_parse_json_tree* _tree,
    uint32_t                         _index,
    struct dj_parse_json_integer*    _out
)
{
    const struct dj_parse_json_node* node = d_parse_json_tree_node(_tree,
                                                                   _index);

    // only a number has an integer
    if ( (node == NULL) ||
         (node->kind != (uint8_t)D_PARSE_JSON_NUMBER) )
    {
        return (int)D_PARSE_JSON_INTEGER_MALFORMED;
    }

    return d_parse_json_integer(_tree->text + node->text,
                                node->size,
                                _out);
}
