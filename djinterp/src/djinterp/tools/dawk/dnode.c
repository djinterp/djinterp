/*******************************************************************************
* djinterp [tools]                                                       dnode.c
*
* Node tree:
*   Growable arrays of nodes and attributes plus an intern table, all indexed
* by uint32_t.  Children are appended in document order and linked through
* next_sibling, so a build is append-only and never rewrites an earlier node.
*   The intern table is a linear probe over FNV-1a.  Trees here hold a few
* dozen nodes per file, so the table is rebuilt per file rather than shared;
* sharing it across files is the obvious optimisation and is deliberately not
* done yet, because a shared table outlives a tree and that lifetime question
* deserves its own decision.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/tools/dawk/dnode.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.20
*                                                            revised: 2026.12.22
*******************************************************************************/
#include "../../../../inc/djinterp/tools/dawk/dnode.h"  // corresponding header
// std
#include <stdlib.h>  // malloc, realloc, free, calloc
#include <string.h>  // memcpy, memcmp, strlen
// djinterp
#include "../../../../inc/djinterp/c/util/dhash.h"  // d_hash_fnv1a32_bytes


// dj_node_tree
//   struct: the arrays and the intern table behind them.
struct dj_node_tree
{
    struct dj_node* nodes;
    size_t          node_count;
    size_t          node_capacity;

    struct dj_node_attribute* attributes;
    size_t                    attribute_count;
    size_t                    attribute_capacity;

    char*                     text;
    size_t                    text_used;
    size_t                    text_capacity;

    uint32_t*                 offsets;
    size_t                    id_count;
    size_t                    id_capacity;

    uint32_t*                 buckets;
    size_t                    bucket_mask;

    uint32_t                  next_origin;

    struct dj_text_intern*    symbols;      // types and attribute names
    bool                      owns_symbols;
};

/**
 * @brief Doubles the bucket array and refiles every identifier.
 *
 * @param[in,out] _tree  the node tree.
 * @return true when refiled; false when the larger array cannot be allocated,
 *         the tree left as it was.
 */
static
bool
d_internal_node_rehash(
    struct dj_node_tree* _tree
)
{
    const size_t grown = (_tree->bucket_mask == 0)
                       ? 128u
                       : ((_tree->bucket_mask + 1u) * 2u);

    uint32_t* const buckets = malloc(grown * sizeof(uint32_t));

    // no room for the larger table
    if (!buckets)
    {
        return false;
    }

    // every bucket empty
    for (size_t at = 0; at < grown; ++at)
    {
        buckets[at] = D_DSS_NO_INDEX;
    }

    free(_tree->buckets);

    _tree->buckets     = buckets;
    _tree->bucket_mask = grown - 1u;

    // then every text put back where it now hashes
    for (uint32_t id = 0; id < (uint32_t)_tree->id_count; ++id)
    {
        const char* const text = _tree->text + _tree->offsets[id];

        size_t slot = d_hash_fnv1a32_bytes(D_HASH_FNV1A32_BASIS,
                                           text,
                                           strlen(text))
                    & _tree->bucket_mask;

        // the next free bucket
        while (_tree->buckets[slot] != D_DSS_NO_INDEX)
        {
            slot = (slot + 1u) & _tree->bucket_mask;
        }

        _tree->buckets[slot] = id;
    }

    return true;
}

/*
d_node_intern
  Returns the identifier for a counted string, adding it when new.
  Long as the table's first making, its growth past two thirds full and the
text buffer's growth stand beside the probe they serve, each a few lines.
*/
uint32_t
d_node_intern(
    struct dj_node_tree* _tree,
    const char*          _text,
    size_t               _length
)
{
    // no tree, or no text
    if ( (!_tree) ||
         (!_text) )
    {
        return D_DSS_NO_INDEX;
    }

    // the table is made on the first text
    if ( (_tree->bucket_mask == 0)        &&
         (!d_internal_node_rehash(_tree)) )
    {
        return D_DSS_NO_INDEX;
    }

    // two thirds full is where linear probing starts to cluster
    if (((_tree->id_count + 1u) * 3u) > ((_tree->bucket_mask + 1u) * 2u))
    {
        if (!d_internal_node_rehash(_tree))
        {
            return D_DSS_NO_INDEX;
        }
    }

    size_t slot = d_hash_fnv1a32_bytes(D_HASH_FNV1A32_BASIS,
                                       _text,
                                       _length) & _tree->bucket_mask;

    // the text's bucket, or the first free one
    while (_tree->buckets[slot] != D_DSS_NO_INDEX)
    {
        const uint32_t    id    = _tree->buckets[slot];
        const char* const found = _tree->text + _tree->offsets[id];

        // already interned: its id
        if ( (strlen(found) == _length) &&
             (memcmp(found,
                     _text,
                     _length) == 0) )
        {
            return id;
        }

        slot = (slot + 1u) & _tree->bucket_mask;
    }

    if ((_tree->text_used + _length + 1u) > _tree->text_capacity)
    {
        size_t grown = (_tree->text_capacity == 0) ? 2048u
                                                   : _tree->text_capacity;

        // the text buffer doubles until the text fits
        while (grown < (_tree->text_used + _length + 1u))
        {
            grown *= 2u;
        }

        char* const text = realloc(_tree->text,
                                   grown);

        if (!text)
        {
            return D_DSS_NO_INDEX;
        }

        _tree->text          = text;
        _tree->text_capacity = grown;
    }

    if (_tree->id_count == _tree->id_capacity)
    {
        const size_t grown = (_tree->id_capacity == 0) ? 64u
                                                       : (_tree->id_capacity
                                                          * 2u);

        uint32_t* const offsets = realloc(_tree->offsets,
                                          grown * sizeof(uint32_t));

        if (!offsets)
        {
            return D_DSS_NO_INDEX;
        }

        _tree->offsets     = offsets;
        _tree->id_capacity = grown;
    }

    const uint32_t id = (uint32_t)_tree->id_count;

    _tree->offsets[id] = (uint32_t)_tree->text_used;

    memcpy(_tree->text + _tree->text_used,
           _text,
           _length);

    _tree->text[_tree->text_used + _length] = '\0';
    _tree->text_used                       += _length + 1u;

    ++_tree->id_count;

    _tree->buckets[slot] = id;

    return id;
}

/*
d_node_tree_new
  Allocates an empty tree.
*/
struct dj_node_tree*
d_node_tree_new(void)
{
    struct dj_text_intern* const symbols = d_text_intern_new();

    // no symbol table, no tree
    if (!symbols)
    {
        return NULL;
    }

    struct dj_node_tree* const tree = d_node_tree_new_shared(symbols);

    if (!tree)
    {
        d_text_intern_free(symbols);

        return NULL;
    }

    tree->owns_symbols = true;

    return tree;
}

/*
d_node_tree_new_shared
  The table outlives every clear: names are per run, texts per file.
*/
struct dj_node_tree*
d_node_tree_new_shared(
    struct dj_text_intern* _symbols
)
{
    if (!_symbols)
    {
        return NULL;
    }

    struct dj_node_tree* const tree = calloc(1u,
                                             sizeof(struct dj_node_tree));

    // a tree that shares symbols does not own them
    if (tree)
    {
        tree->symbols      = _symbols;
        tree->owns_symbols = false;
    }

    return tree;
}

/*
d_node_tree_free
  Releases the tree and everything it owns.
*/
void
d_node_tree_free(
    struct dj_node_tree* _tree
)
{
    if (_tree)
    {
        free(_tree->nodes);
        free(_tree->attributes);
        free(_tree->text);
        free(_tree->offsets);
        free(_tree->buckets);

        // symbols only when the tree owns them
        if (_tree->owns_symbols)
        {
            d_text_intern_free(_tree->symbols);
        }

        free(_tree);
    }

    return;
}

/*
d_node_tree_clear
  Empties the tree without releasing its allocations, so a walk over many
files reuses one set of buffers.  The origin counter is not reset: identity
stays unique across every file in a run.
*/
void
d_node_tree_clear(
    struct dj_node_tree* _tree
)
{
    if (_tree)
    {
        _tree->node_count      = 0;
        _tree->attribute_count = 0;
        _tree->text_used       = 0;
        _tree->id_count        = 0;

        // every bucket empty again
        for (size_t at = 0;
             ( (_tree->buckets)           &&
               (at <= _tree->bucket_mask) );
             ++at)
        {
            _tree->buckets[at] = D_DSS_NO_INDEX;
        }
    }

    return;
}

/*
d_node_add
  Appends a node beneath a parent and links it as the parent's last child.
Passing D_DSS_NO_INDEX as the parent creates a root.
*/
uint32_t
d_node_add(
    struct dj_node_tree* _tree,
    uint32_t             _parent,
    const char*          _type
)
{
    // no tree, or no type
    if ( (!_tree) ||
         (!_type) )
    {
        return D_DSS_NO_INDEX;
    }

    // a full node array grows first
    if (_tree->node_count == _tree->node_capacity)
    {
        const size_t grown = (_tree->node_capacity == 0)
                           ? 64u
                           : (_tree->node_capacity * 2u);

        struct dj_node* const nodes = realloc(_tree->nodes,
                                              grown * sizeof(struct dj_node));

        if (!nodes)
        {
            return D_DSS_NO_INDEX;
        }

        _tree->nodes         = nodes;
        _tree->node_capacity = grown;
    }

    const uint32_t at = (uint32_t)_tree->node_count;

    struct dj_node* const node = &_tree->nodes[at];

    memset(node,
           0,
           sizeof(*node));

    node->type            = d_text_intern_add(_tree->symbols,
                                              _type,
                                              strlen(_type));
    node->text            = D_DSS_NO_INDEX;
    node->parent          = _parent;
    node->first_child     = D_DSS_NO_INDEX;
    node->last_child      = D_DSS_NO_INDEX;
    node->next_sibling    = D_DSS_NO_INDEX;
    node->first_attribute = D_DSS_NO_INDEX;
    node->origin          = _tree->next_origin;
    node->present         = true;

    ++_tree->next_origin;
    ++_tree->node_count;

    // link as the parent's last child so children stay in document order;
    // the parent remembers its last child, since walking the sibling list to
    // find it made building a wide node quadratic - a file whose top level
    // holds every token of a large header took minutes
    if (_parent != D_DSS_NO_INDEX)
    {
        struct dj_node* const parent = &_tree->nodes[_parent];

        // the parent's first child, or the last one's next sibling
        if (parent->first_child == D_DSS_NO_INDEX)
        {
            parent->first_child   = at;
            node->index_in_parent = 0;
        }
        else
        {
            const uint32_t last = parent->last_child;

            _tree->nodes[last].next_sibling = at;
            node->index_in_parent           =
                _tree->nodes[last].index_in_parent + 1u;
        }

        parent->last_child = at;
    }

    return at;
}

/*
d_node_set_attribute
  Attaches an interned name/value pair.  A value that parses wholly as a
number is kept as one too, so a numeric attribute comparison needs no second
conversion at match time.
  Long as a node's run of attributes is found, grown or moved to the end, then
set, each a step.
*/
bool
d_node_set_attribute(
    struct dj_node_tree* _tree,
    uint32_t             _node,
    const char*          _name,
    const char*          _value
)
{
    if ( (!_tree)                      ||
         (_node >= _tree->node_count)  ||
         (!_name) )
    {
        return false;
    }

    // a full attribute array grows first
    if (_tree->attribute_count == _tree->attribute_capacity)
    {
        const size_t grown = (_tree->attribute_capacity == 0)
                           ? 64u
                           : (_tree->attribute_capacity * 2u);

        struct dj_node_attribute* const grown_data =
            realloc(_tree->attributes,
                    grown * sizeof(struct dj_node_attribute));

        if (!grown_data)
        {
            return false;
        }

        _tree->attributes         = grown_data;
        _tree->attribute_capacity = grown;
    }

    const uint32_t at = (uint32_t)_tree->attribute_count;

    struct dj_node_attribute* const attribute = &_tree->attributes[at];

    attribute->name    = d_text_intern_add(_tree->symbols,
                                           _name,
                                           strlen(_name));
    attribute->value   = _value ? d_node_intern(_tree,
                                                _value,
                                                strlen(_value))
                                : D_DSS_NO_INDEX;
    attribute->number  = 0.0;
    attribute->numeric = false;

    // a value that reads whole as a number is numeric too
    if (_value)
    {
        char* end = NULL;

        const double parsed = strtod(_value,
                                     &end);

        if ( (end != _value) &&
             (*end == '\0') )
        {
            attribute->number  = parsed;
            attribute->numeric = true;
        }
    }

    struct dj_node* const node = &_tree->nodes[_node];

    // A node's attributes are one contiguous run, so an attribute added to a
    // node that is no longer the last to have one would land beyond its
    // range - unreachable, and its range would run into another node's.
    // Relocating the run to the end keeps the invariant, and lets any
    // extension add a fact to any node at any time.
    if ( (node->attribute_count > 0) &&
         ((node->first_attribute + node->attribute_count) != at) )
    {
        // a node's attributes must be contiguous: moved to the end with room
        if ((_tree->attribute_count + node->attribute_count + 1u)
            > _tree->attribute_capacity)
        {
            size_t grown = (_tree->attribute_capacity == 0)
                         ? 64u : _tree->attribute_capacity;

            while (grown < (_tree->attribute_count + node->attribute_count
                            + 1u))
            {
                grown *= 2u;
            }

            struct dj_node_attribute* const moved =
                realloc(_tree->attributes,
                        grown * sizeof(struct dj_node_attribute));

            if (!moved)
            {
                return false;
            }

            _tree->attributes         = moved;
            _tree->attribute_capacity = grown;
        }

        // the new attribute was written at the end, where the run now goes,
        // so it is held aside and follows the run: the run then starts where
        // it stood, and ends with it
        const struct dj_node_attribute pending =
            _tree->attributes[_tree->attribute_count];

        (void)memmove(&_tree->attributes[_tree->attribute_count],
                      &_tree->attributes[node->first_attribute],
                      node->attribute_count
                      * sizeof(struct dj_node_attribute));

        _tree->attributes[_tree->attribute_count + node->attribute_count]
            = pending;

        node->first_attribute = (uint32_t)_tree->attribute_count;

        _tree->attribute_count += node->attribute_count;

        ++node->attribute_count;
        ++_tree->attribute_count;

        return true;
    }

    if (node->first_attribute == D_DSS_NO_INDEX)
    {
        node->first_attribute = at;
    }

    ++node->attribute_count;
    ++_tree->attribute_count;

    return true;
}

/*
d_node_set_text
  Interns a node's own source text.
*/
bool
d_node_set_text(
    struct dj_node_tree* _tree,
    uint32_t             _node,
    const char*          _text,
    size_t               _length
)
{
    if ( (!_tree)                      ||
         (_node >= _tree->node_count)  ||
         (!_text) )
    {
        return false;
    }

    _tree->nodes[_node].text = d_node_intern(_tree,
                                             _text,
                                             _length);

    return (_tree->nodes[_node].text != D_DSS_NO_INDEX);
}

/*
d_node_count
  A missing tree holds no nodes.
*/
size_t
d_node_count(
    const struct dj_node_tree* _tree
)
{
    return _tree ? _tree->node_count : 0u;
}

/*
d_node_at
  Bounds-checked: the node array grows, so a pointer into it is good only until
the next node is added.
*/
struct dj_node*
d_node_at(
    struct dj_node_tree* _tree,
    uint32_t             _at
)
{
    if ( (!_tree)                   ||
         (_at >= _tree->node_count) )
    {
        return NULL;
    }

    return &_tree->nodes[_at];
}

/*
d_node_attribute_at
  Bounds-checked, as d_node_at is.
*/
const struct dj_node_attribute*
d_node_attribute_at(
    const struct dj_node_tree* _tree,
    uint32_t                   _at
)
{
    if ( (!_tree)                        ||
         (_at >= _tree->attribute_count) )
    {
        return NULL;
    }

    return &_tree->attributes[_at];
}

/*
d_node_text
  Bounds-checked against the ids the tree has given.
*/
const char*
d_node_text(
    const struct dj_node_tree* _tree,
    uint32_t                   _id
)
{
    if ( (!_tree)           ||
         (!_tree->offsets)  ||
         (_id >= _tree->id_count) )
    {
        return "";
    }

    return _tree->text + _tree->offsets[_id];
}

/*
d_node_find_id
  A lookup in the tree's symbol table, which adds nothing.
*/
uint32_t
d_node_find_id(
    const struct dj_node_tree* _tree,
    const char*                _text
)
{
    if ( (!_tree) ||
         (!_text) )
    {
        return D_DSS_NO_INDEX;
    }

    return d_text_intern_find(_tree->symbols,
                              _text,
                              strlen(_text));
}

/*
d_node_find_text
  A lookup in the hash of texts, which adds nothing.
*/
uint32_t
d_node_find_text(
    const struct dj_node_tree* _tree,
    const char*                _text
)
{
    // no tree, no text, or no table yet
    if ( (!_tree)  ||
         (!_text)  ||
         (_tree->bucket_mask == 0) )
    {
        return D_DSS_NO_INDEX;
    }

    const size_t length = strlen(_text);

    size_t slot = d_hash_fnv1a32_bytes(D_HASH_FNV1A32_BASIS,
                                       _text,
                                       length) & _tree->bucket_mask;

    // the text's bucket, probed on until a free one ends the search
    while (_tree->buckets[slot] != D_DSS_NO_INDEX)
    {
        const uint32_t    id    = _tree->buckets[slot];
        const char* const found = _tree->text + _tree->offsets[id];

        if ( (strlen(found) == length) &&
             (memcmp(found,
                     _text,
                     length) == 0) )
        {
            return id;
        }

        slot = (slot + 1u) & _tree->bucket_mask;
    }

    return D_DSS_NO_INDEX;
}

/*
d_node_name
  The symbol table's text for the symbol.
*/
const char*
d_node_name(
    const struct dj_node_tree* _tree,
    uint32_t                   _symbol
)
{
    return _tree ? d_text_intern_text(_tree->symbols,
                                      _symbol) : "";
}

/*
d_node_tree_symbols
  The table the tree was made with, its own or shared.
*/
struct dj_text_intern*
d_node_tree_symbols(
    const struct dj_node_tree* _tree
)
{
    return _tree ? _tree->symbols : NULL;
}
