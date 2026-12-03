/*******************************************************************************
* djinterp [c][parse]                                                json_tree.c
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
* path:      /src/djinterp/modules/parse/c/json/json_tree.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.01
*                                                            revised: 2026.12.01
*******************************************************************************/
#include "../../../../../../inc/djinterp/modules/parse/c/json/json_tree.h"  // corresponding header
// std
#include <string.h>  // memcmp, memcpy, memset
#if (D_INTERNAL_PARSE_JSON_HEAP == 1)
    #include <stdlib.h>  // free
#endif
// djinterp
#include "../../../../../../inc/djinterp/modules/parse/c/storage.h"  // d_parse_grow
#include "./json_internal.h"                                          // reports


//==============================================================================
// 1.  STORAGE
//==============================================================================

/*
d_internal_json_tree_full
  Reports that the tree's storage for `_what` is full, once, and fails it.
*/
static bool
d_internal_json_tree_full(
    struct dj_parse_json_tree*   _tree,
    struct dj_parse_json_reader* _reader,
    const char*                  _what,
    struct dj_parse_span         _span
)
{
    if ((_tree->flags & D_PARSE_JSON_TREE_FAILED) == 0u)
    {
        const struct dj_parse_diag_fact fact =
            d_parse_diag_fact_text("what", _what, (uint32_t)strlen(_what));

        d_internal_json_report(_reader, (int)D_PARSE_SEVERITY_FATAL,
                               (uint16_t)D_PARSE_JSON_DIAG_STORAGE, _span,
                               &fact, 1u, 0xFFFFu, _span);
    }

    _tree->flags |= (uint8_t)D_PARSE_JSON_TREE_FAILED;

    return false;
}

/*
d_internal_json_tree_room
  Makes room for `_bytes` more bytes of text; false where there is none.
*/
static bool
d_internal_json_tree_room(
    struct dj_parse_json_tree* _tree,
    uint32_t                   _bytes
)
{
    if (_bytes > (0xFFFFFFFEu - _tree->text_used))
    {
        return false;
    }

    if ((_tree->text_used + _bytes) <= _tree->text_capacity)
    {
        return true;
    }

#if (D_INTERNAL_PARSE_JSON_HEAP == 1)
    {
        void* grown = d_parse_grow(
                          _tree->text, &_tree->text_capacity,
                          _tree->text_used + _bytes, 1u,
                          ((_tree->flags & D_PARSE_JSON_TREE_OWNS_TEXT) != 0u));

        if (grown != NULL)
        {
            _tree->text = (char*)grown;
            return true;
        }
    }
#endif  // D_INTERNAL_PARSE_JSON_HEAP

    return false;
}

/*
d_internal_json_tree_put
  Copies an event's text into the tree, decoded and NUL-terminated, and
gives its offset; D_PARSE_JSON_NO_TEXT where there is no room.
*/
static uint32_t
d_internal_json_tree_put(
    struct dj_parse_json_tree*         _tree,
    const struct dj_parse_json_reader* _reader,
    const struct dj_parse_json_event*  _event
)
{
    const uint32_t at = _tree->text_used;

    if (!d_internal_json_tree_room(_tree, _event->size + 1u))
    {
        return D_PARSE_JSON_NO_TEXT;
    }

    if (_event->text != NULL)
    {
        memcpy(_tree->text + at, _event->text, _event->size);
    }
    else
    {
        // an escaped string the reader had no scratch for
        (void)d_parse_json_event_decode(_reader, _event, _tree->text + at,
                                        _event->size);
    }

    _tree->text[at + _event->size] = '\0';
    _tree->text_used += _event->size + 1u;

    return at;
}

/*
d_internal_json_tree_new
  A new node's index, its storage made; D_PARSE_JSON_NO_NODE where there is
none.
*/
static uint32_t
d_internal_json_tree_new(
    struct dj_parse_json_tree* _tree
)
{
    if (_tree->count >= 0xFFFFFFFEu)
    {
        return D_PARSE_JSON_NO_NODE;
    }

    if (_tree->count >= _tree->capacity)
    {
#if (D_INTERNAL_PARSE_JSON_HEAP == 1)
        void* grown = d_parse_grow(
                          _tree->nodes, &_tree->capacity, _tree->count + 1u,
                          (uint32_t)sizeof(struct dj_parse_json_node),
                          ((_tree->flags & D_PARSE_JSON_TREE_OWNS_NODES) !=
                           0u));

        if (grown == NULL)
        {
            return D_PARSE_JSON_NO_NODE;
        }

        _tree->nodes = (struct dj_parse_json_node*)grown;
#else
        return D_PARSE_JSON_NO_NODE;
#endif  // D_INTERNAL_PARSE_JSON_HEAP
    }

    _tree->count += 1u;

    return _tree->count - 1u;
}


//==============================================================================
// 2.  BUILDING
//==============================================================================

/*
d_internal_json_tree_names_equal
  Whether a member's stored name is these bytes.
*/
static bool
d_internal_json_tree_names_equal(
    const struct dj_parse_json_tree* _tree,
    const struct dj_parse_json_node* _member,
    const char*                      _name,
    uint32_t                         _size
)
{
    return ( (_member->name != D_PARSE_JSON_NO_TEXT) &&
             (_member->name_size == _size) &&
             (memcmp(_tree->text + _member->name, _name, _size) == 0) );
}

/*
d_internal_json_tree_duplicate
  Reports the waiting name as one an earlier member has, with a note at that
member's name, and flags the member to come.
*/
static void
d_internal_json_tree_duplicate(
    struct dj_parse_json_tree*       _tree,
    struct dj_parse_json_reader*     _reader,
    const struct dj_parse_json_node* _first
)
{
    const bool refused =
        ((_reader->options & D_PARSE_JSON_OPT_IJSON) != 0u);
    const uint32_t shown = (_tree->name_size > 64u) ? 64u : _tree->name_size;
    const struct dj_parse_diag_fact fact =
        d_parse_diag_fact_text("name", _tree->text + _tree->name, shown);

    d_internal_json_report(
        _reader,
        refused ? (int)D_PARSE_SEVERITY_ERROR
                : (int)D_PARSE_SEVERITY_WARNING,
        refused ? (uint16_t)D_PARSE_JSON_DIAG_DUPLICATE_REFUSED
                : (uint16_t)D_PARSE_JSON_DIAG_DUPLICATE,
        _tree->name_span, &fact, 1u,
        (uint16_t)D_PARSE_JSON_DIAG_FIRST_NAMED, _first->name_span);

    _tree->name_flags = (uint8_t)D_PARSE_JSON_FLAG_DUPLICATE;
}

/*
d_internal_json_tree_name
  Stores a member's name, and reports it where the open object has a member
of that name already.
*/
static bool
d_internal_json_tree_name(
    struct dj_parse_json_tree*        _tree,
    struct dj_parse_json_reader*      _reader,
    const struct dj_parse_json_event* _event
)
{
    const uint32_t at = d_internal_json_tree_put(_tree, _reader, _event);
    uint32_t       i;

    if (at == D_PARSE_JSON_NO_TEXT)
    {
        return d_internal_json_tree_full(_tree, _reader, "text",
                                         _event->span);
    }

    _tree->name       = at;
    _tree->name_size  = _event->size;
    _tree->name_span  = _event->span;
    _tree->name_flags = 0u;

    for (i = _tree->nodes[_tree->open].first;
         i != D_PARSE_JSON_NO_NODE;
         i = _tree->nodes[i].next)
    {
        if (d_internal_json_tree_names_equal(_tree, &_tree->nodes[i],
                                             _tree->text + at, _event->size))
        {
            d_internal_json_tree_duplicate(_tree, _reader, &_tree->nodes[i]);
            break;
        }
    }

    return true;
}

/*
d_internal_json_tree_link
  Links a new node after its parent's last child, or makes it the root.
*/
static void
d_internal_json_tree_link(
    struct dj_parse_json_tree* _tree,
    uint32_t                   _index
)
{
    const uint32_t parent = _tree->open;

    if (parent == D_PARSE_JSON_NO_NODE)
    {
        _tree->root = _index;
        return;
    }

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
}

/*
d_internal_json_tree_kind
  The node kind of a value's event.
*/
static uint8_t
d_internal_json_tree_kind(
    uint8_t _event_kind
)
{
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

/*
d_internal_json_tree_value
  Adds a value's node, the waiting name its member's name.
*/
static bool
d_internal_json_tree_value(
    struct dj_parse_json_tree*        _tree,
    struct dj_parse_json_reader*      _reader,
    const struct dj_parse_json_event* _event
)
{
    const uint32_t             index = d_internal_json_tree_new(_tree);
    struct dj_parse_json_node* node;
    uint32_t                   text  = D_PARSE_JSON_NO_TEXT;

    if (index == D_PARSE_JSON_NO_NODE)
    {
        return d_internal_json_tree_full(_tree, _reader, "nodes",
                                         _event->span);
    }

    if ( (_event->kind == (uint8_t)D_PARSE_JSON_EVENT_STRING) ||
         (_event->kind == (uint8_t)D_PARSE_JSON_EVENT_NUMBER) )
    {
        text = d_internal_json_tree_put(_tree, _reader, _event);

        if (text == D_PARSE_JSON_NO_TEXT)
        {
            _tree->count -= 1u;
            return d_internal_json_tree_full(_tree, _reader, "text",
                                             _event->span);
        }
    }

    node = &_tree->nodes[index];
    memset(node, 0, sizeof(*node));
    node->kind   = d_internal_json_tree_kind(_event->kind);
    node->flags  = _event->flags;
    node->parent = _tree->open;
    node->next   = D_PARSE_JSON_NO_NODE;
    node->first  = D_PARSE_JSON_NO_NODE;
    node->text   = text;
    node->size   = (text != D_PARSE_JSON_NO_TEXT) ? _event->size : 0u;
    node->name   = D_PARSE_JSON_NO_TEXT;
    node->span   = _event->span;

    if (_tree->name != D_PARSE_JSON_NO_TEXT)
    {
        node->name       = _tree->name;
        node->name_size  = _tree->name_size;
        node->name_span  = _tree->name_span;
        node->flags     |= _tree->name_flags;
        _tree->name       = D_PARSE_JSON_NO_TEXT;
        _tree->name_flags = 0u;
    }

    d_internal_json_tree_link(_tree, index);

    if ( (node->kind == (uint8_t)D_PARSE_JSON_OBJECT) ||
         (node->kind == (uint8_t)D_PARSE_JSON_ARRAY) )
    {
        _tree->open = index;
    }

    return true;
}

/*
d_internal_json_tree_close
  Closes the open container at its end's bracket.
*/
static bool
d_internal_json_tree_close(
    struct dj_parse_json_tree*        _tree,
    const struct dj_parse_json_event* _event
)
{
    struct dj_parse_json_node* node;

    if (_tree->open == D_PARSE_JSON_NO_NODE)
    {
        return false;
    }

    node = &_tree->nodes[_tree->open];
    node->span.length = (_event->span.offset + _event->span.length) -
                        node->span.offset;
    node->next  = D_PARSE_JSON_NO_NODE;
    _tree->open = node->parent;

    return true;
}


//==============================================================================
// 3.  THE PUBLIC FACE
//==============================================================================

void
d_parse_json_tree_init(
    struct dj_parse_json_tree* _tree,
    struct dj_parse_json_node* _nodes,
    uint32_t                   _node_capacity,
    char*                      _text,
    uint32_t                   _text_capacity
)
{
    if (_tree == NULL)
    {
        return;
    }

    memset(_tree, 0, sizeof(*_tree));
    _tree->nodes         = _nodes;
    _tree->capacity      = (_nodes != NULL) ? _node_capacity : 0u;
    _tree->text          = _text;
    _tree->text_capacity = (_text != NULL) ? _text_capacity : 0u;
    d_parse_json_tree_reset(_tree);
}

#if (D_INTERNAL_PARSE_JSON_HEAP == 1)

bool
d_parse_json_tree_init_heap(
    struct dj_parse_json_tree* _tree
)
{
    if (_tree == NULL)
    {
        return false;
    }

    d_parse_json_tree_init(_tree, NULL, 0u, NULL, 0u);
    _tree->flags = (uint8_t)(D_PARSE_JSON_TREE_OWNS_NODES |
                             D_PARSE_JSON_TREE_OWNS_TEXT);

    // the first allocations, at the sizes cfg_parse.h gives
    _tree->nodes = (struct dj_parse_json_node*)d_parse_grow(
                       NULL, &_tree->capacity,
                       (uint32_t)D_PARSE_JSON_TREE_DEFAULT_NODES,
                       (uint32_t)sizeof(struct dj_parse_json_node), 1);
    _tree->text  = (char*)d_parse_grow(
                       NULL, &_tree->text_capacity,
                       (uint32_t)D_PARSE_JSON_TREE_DEFAULT_TEXT, 1u, 1);

    if ( (_tree->nodes == NULL) || (_tree->text == NULL) )
    {
        d_parse_json_tree_release(_tree);
        return false;
    }

    return true;
}

#endif  // D_INTERNAL_PARSE_JSON_HEAP

void
d_parse_json_tree_reset(
    struct dj_parse_json_tree* _tree
)
{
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
    memset(&_tree->name_span, 0, sizeof(_tree->name_span));
}

void
d_parse_json_tree_release(
    struct dj_parse_json_tree* _tree
)
{
    if (_tree == NULL)
    {
        return;
    }

#if (D_INTERNAL_PARSE_JSON_HEAP == 1)
    if ((_tree->flags & D_PARSE_JSON_TREE_OWNS_NODES) != 0u)
    {
        free(_tree->nodes);
    }

    if ((_tree->flags & D_PARSE_JSON_TREE_OWNS_TEXT) != 0u)
    {
        free(_tree->text);
    }
#endif  // D_INTERNAL_PARSE_JSON_HEAP

    d_parse_json_tree_init(_tree, NULL, 0u, NULL, 0u);
}

bool
d_parse_json_tree_add(
    struct dj_parse_json_tree*        _tree,
    struct dj_parse_json_reader*      _reader,
    const struct dj_parse_json_event* _event
)
{
    if ( (_tree == NULL) || (_reader == NULL) || (_event == NULL) ||
         ((_tree->flags & D_PARSE_JSON_TREE_FAILED) != 0u) )
    {
        return false;
    }

    switch (_event->kind)
    {
        case D_PARSE_JSON_EVENT_NAME:
            return ( (_tree->open != D_PARSE_JSON_NO_NODE) &&
                     d_internal_json_tree_name(_tree, _reader, _event) );

        case D_PARSE_JSON_EVENT_OBJECT_END:
        case D_PARSE_JSON_EVENT_ARRAY_END:
            return d_internal_json_tree_close(_tree, _event);

        case D_PARSE_JSON_EVENT_END:
            _tree->flags |= (uint8_t)D_PARSE_JSON_TREE_COMPLETE;
            return true;

        case D_PARSE_JSON_EVENT_ERROR:
        case D_PARSE_JSON_EVENT_NONE:
            _tree->flags |= (uint8_t)D_PARSE_JSON_TREE_FAILED;
            return false;

        default:
            return d_internal_json_tree_value(_tree, _reader, _event);
    }
}

bool
d_parse_json_tree_read(
    struct dj_parse_json_tree*   _tree,
    struct dj_parse_json_reader* _reader
)
{
    struct dj_parse_json_event event;
    uint32_t                   errors;
    int                        kind;

    if ( (_tree == NULL) || (_reader == NULL) )
    {
        return false;
    }

    errors = _reader->errors;

    do
    {
        kind = d_parse_json_next(_reader, &event);

        if (!d_parse_json_tree_add(_tree, _reader, &event))
        {
            return false;
        }
    }
    while (kind != (int)D_PARSE_JSON_EVENT_END);

    return (_reader->errors == errors);
}

uint32_t
d_parse_json_tree_root(
    const struct dj_parse_json_tree* _tree
)
{
    return (_tree != NULL) ? _tree->root : D_PARSE_JSON_NO_NODE;
}

const struct dj_parse_json_node*
d_parse_json_tree_node(
    const struct dj_parse_json_tree* _tree,
    uint32_t                         _index
)
{
    if ( (_tree == NULL) || (_index >= _tree->count) )
    {
        return NULL;
    }

    return &_tree->nodes[_index];
}

uint32_t
d_parse_json_tree_member(
    const struct dj_parse_json_tree* _tree,
    uint32_t                         _object,
    const char*                      _name,
    uint32_t                         _size
)
{
    const struct dj_parse_json_node* object =
        d_parse_json_tree_node(_tree, _object);
    uint32_t                         i;

    if ( (object == NULL) || (object->kind != (uint8_t)D_PARSE_JSON_OBJECT) ||
         ( (_name == NULL) && (_size > 0u) ) )
    {
        return D_PARSE_JSON_NO_NODE;
    }

    for (i = object->first; i != D_PARSE_JSON_NO_NODE;
         i = _tree->nodes[i].next)
    {
        if (d_internal_json_tree_names_equal(_tree, &_tree->nodes[i], _name,
                                             _size))
        {
            return i;
        }
    }

    return D_PARSE_JSON_NO_NODE;
}

uint32_t
d_parse_json_tree_element(
    const struct dj_parse_json_tree* _tree,
    uint32_t                         _array,
    uint32_t                         _place
)
{
    const struct dj_parse_json_node* array =
        d_parse_json_tree_node(_tree, _array);
    uint32_t                         i;
    uint32_t                         n = 0u;

    if ( (array == NULL) || (array->kind != (uint8_t)D_PARSE_JSON_ARRAY) ||
         (_place >= array->count) )
    {
        return D_PARSE_JSON_NO_NODE;
    }

    for (i = array->first; n < _place; i = _tree->nodes[i].next)
    {
        n += 1u;
    }

    return i;
}

const char*
d_parse_json_tree_text(
    const struct dj_parse_json_tree* _tree,
    uint32_t                         _index,
    uint32_t*                        _size
)
{
    const struct dj_parse_json_node* node =
        d_parse_json_tree_node(_tree, _index);

    if ( (node == NULL) || (node->text == D_PARSE_JSON_NO_TEXT) )
    {
        return NULL;
    }

    if (_size != NULL)
    {
        *_size = node->size;
    }

    return _tree->text + node->text;
}

const char*
d_parse_json_tree_name(
    const struct dj_parse_json_tree* _tree,
    uint32_t                         _index,
    uint32_t*                        _size
)
{
    const struct dj_parse_json_node* node =
        d_parse_json_tree_node(_tree, _index);

    if ( (node == NULL) || (node->name == D_PARSE_JSON_NO_TEXT) )
    {
        return NULL;
    }

    if (_size != NULL)
    {
        *_size = node->name_size;
    }

    return _tree->text + node->name;
}

int
d_parse_json_tree_integer(
    const struct dj_parse_json_tree* _tree,
    uint32_t                         _index,
    struct dj_parse_json_integer*    _out
)
{
    const struct dj_parse_json_node* node =
        d_parse_json_tree_node(_tree, _index);

    if ( (node == NULL) || (node->kind != (uint8_t)D_PARSE_JSON_NUMBER) )
    {
        return (int)D_PARSE_JSON_INTEGER_MALFORMED;
    }

    return d_parse_json_integer(_tree->text + node->text, node->size, _out);
}
