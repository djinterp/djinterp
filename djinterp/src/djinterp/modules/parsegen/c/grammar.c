/*******************************************************************************
* djinterp [parsegen]                                                  grammar.c
*
*   Definitions for the non-inline declarations in grammar.h.
*
*
* path:      /src/djinterp/modules/parsegen/c/grammar.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.19
*                                                            revised: 2026.12.12
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/parsegen/c/grammar.h"  // corresponding header
// std
#include <stdio.h>   // snprintf
#include <string.h>  // memset, strcmp
// djinterp
#include "../../../../../inc/djinterp/c/dckdint.h"                // d_ckd_mul
#include "../../../../../inc/djinterp/modules/parse/c/storage.h"  // d_parse_grow, the shared growth policy
#if (D_INTERNAL_PARSEGEN_GRAMMAR_HEAP == 1)
#include <stdlib.h>  // malloc, free

#endif  // D_INTERNAL_PARSEGEN_GRAMMAR_HEAP


// D_INTERNAL_GRAMMAR_MESSAGE
//   macro: the size of the buffer a diagnostic is composed in before it is
// emitted, so every message here is built the same way whether or not the sink
// offers a printf entry point.
#define D_INTERNAL_GRAMMAR_MESSAGE  192u

// D_INTERNAL_GRAMMAR_PRIMARY
//   macro: the binding strength of a terminal or a parenthesised group - the
// tightest, so it never needs parentheses of its own.
#define D_INTERNAL_GRAMMAR_PRIMARY  4u

/*
d_parsegen_kind_info
  One table indexed by kind, with three readers: the builders take `implies`
from it, verification takes `arity`, and rendering takes `name` and
`precedence`. A new kind needs a row here as well as its builder and its cases
in rendering and analysis. A kind outside the table, the range kept for
out-of-tree kinds included, gives NULL.
*/
const struct dj_parsegen_node_info*
d_parsegen_kind_info(
    int _kind
)
{
    static const struct dj_parsegen_node_info
        table[D_PARSEGEN_NODE_KIND_COUNT] =
    {
        { "empty",     D_PARSEGEN_ARITY_NONE, 4u, { 0u, 0u },
          D_PARSEGEN_EMPTY_PRODUCTION },
        { "any",       D_PARSEGEN_ARITY_NONE, 4u, { 0u, 0u },
          D_PARSEGEN_FEATURE_NONE },
        { "class",     D_PARSEGEN_ARITY_NONE, 4u, { 0u, 0u },
          D_PARSEGEN_CHARACTER_CLASS },
        { "literal",   D_PARSEGEN_ARITY_NONE, 4u, { 0u, 0u },
          D_PARSEGEN_FEATURE_NONE },
        { "ref",       D_PARSEGEN_ARITY_NONE, 4u, { 0u, 0u },
          D_PARSEGEN_FEATURE_NONE },
        { "sequence",  D_PARSEGEN_ARITY_MANY, 2u, { 0u, 0u },
          D_PARSEGEN_FEATURE_NONE },
        { "ordered",   D_PARSEGEN_ARITY_MANY, 1u, { 0u, 0u },
          D_PARSEGEN_ORDERED_CHOICE },
        { "unordered", D_PARSEGEN_ARITY_MANY, 1u, { 0u, 0u },
          D_PARSEGEN_UNORDERED_CHOICE },
        { "repeat",    D_PARSEGEN_ARITY_ONE,  3u, { 0u, 0u },
          D_PARSEGEN_FEATURE_NONE },
        { "capture",   D_PARSEGEN_ARITY_ONE,  4u, { 0u, 0u },
          D_PARSEGEN_CAPTURE },
        { "and",       D_PARSEGEN_ARITY_ONE,  3u, { 0u, 0u },
          D_PARSEGEN_SYNTACTIC_PREDICATE },
        { "not",       D_PARSEGEN_ARITY_ONE,  3u, { 0u, 0u },
          D_PARSEGEN_SYNTACTIC_PREDICATE },
        { "action",    D_PARSEGEN_ARITY_ONE,  4u, { 0u, 0u },
          D_PARSEGEN_HOST_ACTION },
        { "token",     D_PARSEGEN_ARITY_NONE, 4u, { 0u, 0u },
          D_PARSEGEN_TOKEN_STREAM },
        { "handle",    D_PARSEGEN_ARITY_ONE,  1u, { 0u, 0u },
          D_PARSEGEN_FEATURE_NONE }
    };

    // a kind out of range has no row
    if ( (_kind < 0) ||
         (_kind >= (int)D_PARSEGEN_NODE_KIND_COUNT) )
    {
        return NULL;
    }

    return &table[_kind];
}

/*
d_parsegen_grammar_init
  Zeroes the grammar and marks the notation and the byte map as absent; the pool
starts with no storage.
*/
void
d_parsegen_grammar_init(
    struct dj_parsegen_grammar* _grammar
)
{
    if (!_grammar)
    {
        return;
    }

    memset(_grammar,
           0,
           sizeof(*_grammar));

    _grammar->notation = D_PARSE_POOL_NONE;
    _grammar->bytemap  = D_PARSE_POOL_NONE;

    d_parse_pool_init(&_grammar->pool,
                      NULL,
                      0u,
                      NULL,
                      0u);

    return;
}

#if (D_INTERNAL_PARSEGEN_GRAMMAR_HEAP == 1)

/*
d_parsegen_grammar_init_heap
  Starts from d_parsegen_grammar_init and reserves 64 nodes and 16 rules when
asked for 0. Both sizes are checked against size_t before anything is allocated,
and a refusal part way frees what was already taken, so a failure leaks nothing.
*/
int
d_parsegen_grammar_init_heap(
    struct dj_parsegen_grammar* _grammar,
    uint32_t                    _nodes,
    uint32_t                    _rules
)
{
    if (!_grammar)
    {
        return -1;
    }

    d_parsegen_grammar_init(_grammar);

    const uint32_t nodes      = (_nodes > 0u) ? _nodes : 64u;
    const uint32_t rules      = (_rules > 0u) ? _rules : 16u;
    size_t         node_bytes = 0u;
    size_t         rule_bytes = 0u;

    // refuse either size that does not fit in a size_t, before anything is
    // allocated
    if ( (d_ckd_mul(&node_bytes,
                    (size_t)nodes,
                    sizeof(struct dj_parsegen_node)))   ||
         (d_ckd_mul(&rule_bytes,
                    (size_t)rules,
                    sizeof(struct dj_parsegen_rule))) )
    {
        return -1;
    }

    struct dj_parsegen_node* node_store =
        (struct dj_parsegen_node*)malloc(node_bytes);

    // check if the node allocation was successful
    if (!node_store)
    {
        return -1;
    }

    struct dj_parsegen_rule* rule_store =
        (struct dj_parsegen_rule*)malloc(rule_bytes);

    // check if the rule allocation was successful
    if (!rule_store)
    {
        free(node_store);

        return -1;
    }

    // check if the pool's storage was obtained
    if (d_parse_pool_init_heap(&_grammar->pool,
                               0u,
                               0u) != 0)
    {
        free(rule_store);
        free(node_store);

        return -1;
    }

    memset(node_store,
           0,
           (size_t)nodes * sizeof(*node_store));
    memset(rule_store,
           0,
           (size_t)rules * sizeof(*rule_store));

    _grammar->nodes         = node_store;
    _grammar->node_capacity = nodes;
    _grammar->rules         = rule_store;
    _grammar->rule_capacity = rules;
    _grammar->flags         = (uint8_t)(D_PARSEGEN_GRAMMAR_OWNS_NODES |
                                        D_PARSEGEN_GRAMMAR_OWNS_RULES);

    return 0;
}

#endif  // D_INTERNAL_PARSEGEN_GRAMMAR_HEAP

/*
d_parsegen_grammar_reset
  Zeroes the counts, the features, the start, the notation, the provenance
cursor, the terminals, the sources, the declared conflicts and the byte map, and
clears RESOLVED, VERIFIED and LOWERED. The ownership flags stay, and the pool is
reset rather than released.
*/
void
d_parsegen_grammar_reset(
    struct dj_parsegen_grammar* _grammar
)
{
    if (!_grammar)
    {
        return;
    }

    _grammar->node_count     = 0u;
    _grammar->rule_count     = 0u;
    _grammar->features       = D_PARSEGEN_FEATURE_NONE;
    _grammar->start          = 0u;
    _grammar->notation       = D_PARSE_POOL_NONE;
    _grammar->origin_offset  = 0u;
    _grammar->origin_length  = 0u;
    _grammar->terminal_count = 0u;
    _grammar->source_count   = 0u;
    _grammar->source         = 0u;
    _grammar->expect_count   = 0u;
    _grammar->bytemap        = D_PARSE_POOL_NONE;
    _grammar->flags          = (uint8_t)(_grammar->flags &
                                         ~(D_PARSEGEN_GRAMMAR_RESOLVED |
                                           D_PARSEGEN_GRAMMAR_VERIFIED |
                                           D_PARSEGEN_GRAMMAR_LOWERED));

    d_parse_pool_reset(&_grammar->pool);

    return;
}

/*
d_parsegen_grammar_release
  On a heap build, frees the nodes and the rules the grammar owns, and the
terminal, source and conflict tables, which are owned together; storage the
caller bound is never freed. The pool is released and the grammar zeroed.
*/
void
d_parsegen_grammar_release(
    struct dj_parsegen_grammar* _grammar
)
{
    if (!_grammar)
    {
        return;
    }

#if (D_INTERNAL_PARSEGEN_GRAMMAR_HEAP == 1)
    // free only what this grammar allocated; caller storage is never touched
    if ( (_grammar->nodes != NULL) &&
         ((_grammar->flags & D_PARSEGEN_GRAMMAR_OWNS_NODES) != 0u) )
    {
        free(_grammar->nodes);
    }

    // the rules array is freed only when the grammar allocated it
    if ( (_grammar->rules != NULL) &&
         ((_grammar->flags & D_PARSEGEN_GRAMMAR_OWNS_RULES) != 0u) )
    {
        free(_grammar->rules);
    }

    // the side tables are owned together or not at all
    if ((_grammar->flags & D_PARSEGEN_GRAMMAR_OWNS_TABLES) != 0u)
    {
        free(_grammar->terminals);
        free(_grammar->sources);
        free(_grammar->expects);
    }
#endif  // D_INTERNAL_PARSEGEN_GRAMMAR_HEAP

    d_parse_pool_release(&_grammar->pool);

    memset(_grammar,
           0,
           sizeof(*_grammar));

    return;
}

/*
d_parsegen_grammar_at
  Stores the range; each builder copies it onto the node or rule it makes.
*/
void
d_parsegen_grammar_at(
    struct dj_parsegen_grammar* _grammar,
    uint32_t                    _offset,
    uint32_t                    _length
)
{
    if (!_grammar)
    {
        return;
    }

    _grammar->origin_offset = _offset;
    _grammar->origin_length = _length;

    return;
}

/*
d_parsegen_grammar_notation
  Interns the name in the pool; NULL stores no name.
*/
void
d_parsegen_grammar_notation(
    struct dj_parsegen_grammar* _grammar,
    const char*                 _name
)
{
    if (!_grammar)
    {
        return;
    }

    _grammar->notation = (_name != NULL)
                         ? d_parse_pool_intern_string(&_grammar->pool,
                                                      _name)
                         : D_PARSE_POOL_NONE;

    return;
}

#if (D_INTERNAL_PARSEGEN_GRAMMAR_HEAP == 1)

/**
 * @brief Grows one of a grammar's arrays by the shared growth policy.
 *
 * @param[in]     _data      the array.
 * @param[in,out] _capacity  its capacity, raised on success.
 * @param[in]     _required  how many elements it must hold.
 * @param[in]     _size      the size of one element.
 * @param[in]     _owned     the grammar's ownership flag for the array,
 *                           non-zero when it owns it.
 * @return the array's new address, or NULL when it could not grow.
 */
static void*
d_parsegen_grammar_internal_grow(
    void*     _data,
    uint32_t* _capacity,
    uint32_t  _required,
    uint32_t  _size,
    uint32_t  _owned
)
{
    return d_parse_grow(_data,
                        _capacity,
                        _required,
                        _size,
                        (_owned != 0u) ? 1 : 0);
}

#else

/**
 * @brief Refuses to grow one of a grammar's arrays: without its heap, a grammar
 *        holds what its caller's storage holds.
 *
 * @param[in] _data      the array.
 * @param[in] _capacity  its capacity.
 * @param[in] _required  how many elements it would have to hold.
 * @param[in] _size      the size of one element.
 * @param[in] _owned     the grammar's ownership flag for the array.
 * @return NULL.
 */
static void*
d_parsegen_grammar_internal_grow(
    void*     _data,
    uint32_t* _capacity,
    uint32_t  _required,
    uint32_t  _size,
    uint32_t  _owned
)
{
    (void)_data;
    (void)_capacity;
    (void)_required;
    (void)_size;
    (void)_owned;

    return NULL;
}

#endif  // D_INTERNAL_PARSEGEN_GRAMMAR_HEAP

/**
 * @brief Appends a node, attributes it to the current origin, and folds the
 *        capabilities its kind implies into the grammar's set.
 *
 * @param[in,out] _grammar  the grammar to append to.
 * @param[in]     _kind     the node kind.
 * @param[in]     _child    the first child index, or D_PARSEGEN_NO_NODE.
 * @param[in]     _a        the first operand, as the kind's descriptor defines
 *                          it.
 * @param[in]     _b        the second operand.
 * @return The node's index, or D_PARSEGEN_NO_NODE when the arena could not
 *         grow.
 */
static int32_t
d_parsegen_grammar_internal_node(
    struct dj_parsegen_grammar* _grammar,
    int                         _kind,
    int32_t                     _child,
    int32_t                     _a,
    int32_t                     _b
)
{
    if (!_grammar)
    {
        return D_PARSEGEN_NO_NODE;
    }

    // make room, or refuse
    if (_grammar->node_count >= _grammar->node_capacity)
    {
        void* const grown =
            d_parsegen_grammar_internal_grow(_grammar->nodes,
                                             &_grammar->node_capacity,
                                             _grammar->node_count + 1u,
                                             (uint32_t)sizeof(*_grammar->nodes),
                                             (_grammar->flags &
                                              D_PARSEGEN_GRAMMAR_OWNS_NODES));

        // check if memory allocation was successful
        if (!grown)
        {
            return D_PARSEGEN_NO_NODE;
        }

        _grammar->nodes = (struct dj_parsegen_node*)grown;
    }

    const uint32_t index = _grammar->node_count;

    _grammar->nodes[index].kind   = (uint16_t)_kind;
    _grammar->nodes[index].flags  = 0u;
    _grammar->nodes[index].child  = _child;
    _grammar->nodes[index].next   = D_PARSEGEN_NO_NODE;
    _grammar->nodes[index].a      = _a;
    _grammar->nodes[index].b      = _b;
    _grammar->nodes[index].offset = _grammar->origin_offset;
    _grammar->nodes[index].length = _grammar->origin_length;
    _grammar->nodes[index].source = _grammar->source;

    _grammar->node_count++;

    // the capability set follows what was built, so a frontend cannot emit a
    // construct and forget to declare it
    const struct dj_parsegen_node_info* const info =
        d_parsegen_kind_info(_kind);

    // a node's kind carries the features it implies into the grammar's set
    if (info)
    {
        _grammar->features |= info->implies;
    }

    // any construction invalidates the last resolution and verification, and
    // the normal form a lowering left
    _grammar->flags = (uint8_t)(_grammar->flags &
                                ~(D_PARSEGEN_GRAMMAR_RESOLVED |
                                  D_PARSEGEN_GRAMMAR_VERIFIED |
                                  D_PARSEGEN_GRAMMAR_LOWERED));

    return (int32_t)index;
}

/**
 * @brief Chains a list of children onto a node.
 *
 * @param[in,out] _grammar   the grammar holding the nodes.
 * @param[in]     _parent    the node to attach to.
 * @param[in]     _children  the child indices, in order.
 * @param[in]     _count     how many.
 * @return 1 if every child was valid and the chain was built; 0 otherwise.
 */
static int
d_parsegen_grammar_internal_link(
    struct dj_parsegen_grammar* _grammar,
    int32_t                     _parent,
    const int32_t*              _children,
    uint32_t                    _count
)
{
    int32_t previous = D_PARSEGEN_NO_NODE;

    // the children, chained in order under the parent
    for (uint32_t index = 0u; index < _count; index++)
    {
        const int32_t child = _children[index];

        // a child that is not a node would leave a dangling chain, so refuse
        // the whole construction rather than build half of it
        if (!d_parsegen_node_at(_grammar,
                                child))
        {
            return 0;
        }

        // the first child hangs from the parent, each later one from the one
        // before
        if (previous == D_PARSEGEN_NO_NODE)
        {
            _grammar->nodes[_parent].child = child;
        }
        else
        {
            _grammar->nodes[previous].next = child;
        }

        previous = child;
    }

    return 1;
}

/*
d_parsegen_empty
  A node of kind EMPTY with no children and no operands; its table row adds
EMPTY_PRODUCTION to the grammar's features.
*/
int32_t
d_parsegen_empty(
    struct dj_parsegen_grammar* _grammar
)
{
    return d_parsegen_grammar_internal_node(_grammar,
                                            (int)D_PARSEGEN_NODE_EMPTY,
                                            D_PARSEGEN_NO_NODE,
                                            D_PARSEGEN_NO_NODE,
                                            D_PARSEGEN_NO_NODE);
}

/*
d_parsegen_any
  A node of kind ANY with no children and no operands.
*/
int32_t
d_parsegen_any(
    struct dj_parsegen_grammar* _grammar
)
{
    return d_parsegen_grammar_internal_node(_grammar,
                                            (int)D_PARSEGEN_NODE_ANY,
                                            D_PARSEGEN_NO_NODE,
                                            D_PARSEGEN_NO_NODE,
                                            D_PARSEGEN_NO_NODE);
}

/*
d_parsegen_class
  The set is interned in the pool, so two rules writing the same set share one
entry and comparing two classes is comparing two integers. The node's first
operand is the set's pool id.
*/
int32_t
d_parsegen_class(
    struct dj_parsegen_grammar*    _grammar,
    const struct dj_parse_charset* _set
)
{
    if ( (!_grammar) ||
         (!_set)     )
    {
        return D_PARSEGEN_NO_NODE;
    }

    const uint32_t interned = d_parse_pool_intern(&_grammar->pool,
                                                  _set->bits,
                                                  D_PARSE_CHARSET_BYTES);

    // a set the pool could not take makes no node
    if (interned == D_PARSE_POOL_NONE)
    {
        return D_PARSEGEN_NO_NODE;
    }

    return d_parsegen_grammar_internal_node(_grammar,
                                            (int)D_PARSEGEN_NODE_CLASS,
                                            D_PARSEGEN_NO_NODE,
                                            (int32_t)interned,
                                            D_PARSEGEN_NO_NODE);
}

/*
d_parsegen_literal
  The text is interned, and the node's first operand is its pool id. A text of
two or more bytes also adds LITERAL_STRING; the empty text and a single byte do
not.
*/
int32_t
d_parsegen_literal(
    struct dj_parsegen_grammar* _grammar,
    const char*                 _text
)
{
    if ( (!_grammar) ||
         (!_text)    )
    {
        return D_PARSEGEN_NO_NODE;
    }

    const uint32_t interned = d_parse_pool_intern_string(&_grammar->pool,
                                                         _text);

    if (interned == D_PARSE_POOL_NONE)
    {
        return D_PARSEGEN_NO_NODE;
    }

    const int32_t node =
        d_parsegen_grammar_internal_node(_grammar,
                                         (int)D_PARSEGEN_NODE_LITERAL,
                                         D_PARSEGEN_NO_NODE,
                                         (int32_t)interned,
                                         D_PARSEGEN_NO_NODE);

    // a multi-symbol literal is a capability of its own, so declare it
    if ( (node != D_PARSEGEN_NO_NODE)  &&
         (_text[0] != '\0')            &&
         (_text[1] != '\0')            )
    {
        _grammar->features |= D_PARSEGEN_LITERAL_STRING;
    }

    return node;
}

/*
d_parsegen_ref
  The name is interned into the first operand; the second stays
D_PARSEGEN_NO_NODE until d_parsegen_grammar_resolve binds it.
*/
int32_t
d_parsegen_ref(
    struct dj_parsegen_grammar* _grammar,
    const char*                 _name
)
{
    if ( (!_grammar) ||
         (!_name)    )
    {
        return D_PARSEGEN_NO_NODE;
    }

    const uint32_t interned = d_parse_pool_intern_string(&_grammar->pool,
                                                         _name);

    if (interned == D_PARSE_POOL_NONE)
    {
        return D_PARSEGEN_NO_NODE;
    }

    return d_parsegen_grammar_internal_node(_grammar,
                                            (int)D_PARSEGEN_NODE_REF,
                                            D_PARSEGEN_NO_NODE,
                                            (int32_t)interned,
                                            D_PARSEGEN_NO_NODE);
}

/**
 * @brief Builds a node of a many-child kind over a list of children.
 *
 * @param[in,out] _grammar   the grammar to build into.
 * @param[in]     _kind      the node kind.
 * @param[in]     _children  the child indices, in order.
 * @param[in]     _count     how many; must be at least 1.
 * @return The node's index, or D_PARSEGEN_NO_NODE on failure.
 */
static int32_t
d_parsegen_grammar_internal_list(
    struct dj_parsegen_grammar* _grammar,
    int                         _kind,
    const int32_t*              _children,
    uint32_t                    _count
)
{
    if ( (!_grammar)     ||
         (!_children)    ||
         (_count == 0u)  )
    {
        return D_PARSEGEN_NO_NODE;
    }

    // a list of one is that one; wrapping it would make the tree deeper and
    // the rendering noisier for no gain
    if (_count == 1u)
    {
        return d_parsegen_node_at(_grammar,
                                  _children[0])
               ? _children[0]
               : D_PARSEGEN_NO_NODE;
    }

    const int32_t node = d_parsegen_grammar_internal_node(_grammar,
                                                          _kind,
                                                          D_PARSEGEN_NO_NODE,
                                                          D_PARSEGEN_NO_NODE,
                                                          D_PARSEGEN_NO_NODE);

    if (node == D_PARSEGEN_NO_NODE)
    {
        return D_PARSEGEN_NO_NODE;
    }

    // a child that cannot be linked leaves the list unmade
    if (!d_parsegen_grammar_internal_link(_grammar,
                                          node,
                                          _children,
                                          _count))
    {
        return D_PARSEGEN_NO_NODE;
    }

    return node;
}

/*
d_parsegen_sequence
  The list builder the two choices share: a list of one returns that child,
checked; a longer one makes the node and links the children in order through
their `next` fields.
*/
int32_t
d_parsegen_sequence(
    struct dj_parsegen_grammar* _grammar,
    const int32_t*              _children,
    uint32_t                    _count
)
{
    return d_parsegen_grammar_internal_list(_grammar,
                                            (int)D_PARSEGEN_NODE_SEQUENCE,
                                            _children,
                                            _count);
}

/*
d_parsegen_ordered
  The list builder sequences use, with ORDERED_CHOICE as the kind.
*/
int32_t
d_parsegen_ordered(
    struct dj_parsegen_grammar* _grammar,
    const int32_t*              _children,
    uint32_t                    _count
)
{
    return d_parsegen_grammar_internal_list(_grammar,
                                            (int)D_PARSEGEN_NODE_ORDERED_CHOICE,
                                            _children,
                                            _count);
}

/*
d_parsegen_unordered
  The list builder sequences use, with UNORDERED_CHOICE as the kind.
*/
int32_t
d_parsegen_unordered(
    struct dj_parsegen_grammar* _grammar,
    const int32_t*              _children,
    uint32_t                    _count
)
{
    return d_parsegen_grammar_internal_list(
               _grammar,
               (int)D_PARSEGEN_NODE_UNORDERED_CHOICE,
               _children,
               _count);
}

/*
d_parsegen_repeat
  The bounds go in the two operands. Any minimum above 1, or a finite maximum
other than 1, adds BOUNDED_REPEAT, which leaves {0,1}, {1,1}, {0, unbounded} and
{1, unbounded} without it.
*/
int32_t
d_parsegen_repeat(
    struct dj_parsegen_grammar* _grammar,
    int32_t                     _child,
    uint32_t                    _minimum,
    uint32_t                    _maximum
)
{
    // reject a missing child and a range that can never be satisfied
    if ( (!d_parsegen_node_at(_grammar,
                              _child))  ||
         (_minimum > _maximum)          )
    {
        return D_PARSEGEN_NO_NODE;
    }

    const int32_t node =
        d_parsegen_grammar_internal_node(_grammar,
                                         (int)D_PARSEGEN_NODE_REPEAT,
                                         _child,
                                         (int32_t)_minimum,
                                         (int32_t)_maximum);

    // anything that is not one of the three classic forms is a counted
    // repetition, and a family has to be able to ask about that
    if ( (node != D_PARSEGEN_NO_NODE) &&
         (_minimum > 1u)              )
    {
        _grammar->features |= D_PARSEGEN_BOUNDED_REPEAT;
    }
    else if ( (node != D_PARSEGEN_NO_NODE)        &&
              (_maximum != D_PARSEGEN_UNBOUNDED)  &&
              (_maximum != 1u)                    )
    {
        _grammar->features |= D_PARSEGEN_BOUNDED_REPEAT;
    }

    return node;
}

/*
d_parsegen_capture
  The tag is the first operand; a name, when given, is interned into the second,
which is otherwise D_PARSEGEN_NO_NODE.
*/
int32_t
d_parsegen_capture(
    struct dj_parsegen_grammar* _grammar,
    int32_t                     _child,
    int32_t                     _tag,
    const char*                 _name
)
{
    if (!d_parsegen_node_at(_grammar,
                            _child))
    {
        return D_PARSEGEN_NO_NODE;
    }

    int32_t named = D_PARSEGEN_NO_NODE;

    // an optional name, so a diagnostic and a rendering can say which capture
    if (_name)
    {
        const uint32_t interned = d_parse_pool_intern_string(&_grammar->pool,
                                                             _name);

        // a name the pool could not take makes no node
        if (interned == D_PARSE_POOL_NONE)
        {
            return D_PARSEGEN_NO_NODE;
        }

        named = (int32_t)interned;
    }

    return d_parsegen_grammar_internal_node(_grammar,
                                            (int)D_PARSEGEN_NODE_CAPTURE,
                                            _child,
                                            _tag,
                                            named);
}

/*
d_parsegen_predicate
  One builder for both: `_negated` picks NOT_PREDICATE or AND_PREDICATE as the
kind.
*/
int32_t
d_parsegen_predicate(
    struct dj_parsegen_grammar* _grammar,
    int32_t                     _child,
    int                         _negated
)
{
    if (!d_parsegen_node_at(_grammar,
                            _child))
    {
        return D_PARSEGEN_NO_NODE;
    }

    const int kind = (_negated != 0)
                     ? (int)D_PARSEGEN_NODE_NOT_PREDICATE
                     : (int)D_PARSEGEN_NODE_AND_PREDICATE;

    return d_parsegen_grammar_internal_node(_grammar,
                                            kind,
                                            _child,
                                            D_PARSEGEN_NO_NODE,
                                            D_PARSEGEN_NO_NODE);
}

/*
d_parsegen_action
  The code is interned into the first operand and never read here.
*/
int32_t
d_parsegen_action(
    struct dj_parsegen_grammar* _grammar,
    int32_t                     _child,
    const char*                 _code
)
{
    if ( (!d_parsegen_node_at(_grammar,
                              _child))  ||
         (!_code)                       )
    {
        return D_PARSEGEN_NO_NODE;
    }

    const uint32_t interned = d_parse_pool_intern_string(&_grammar->pool,
                                                         _code);

    if (interned == D_PARSE_POOL_NONE)
    {
        return D_PARSEGEN_NO_NODE;
    }

    return d_parsegen_grammar_internal_node(_grammar,
                                            (int)D_PARSEGEN_NODE_ACTION,
                                            _child,
                                            (int32_t)interned,
                                            D_PARSEGEN_NO_NODE);
}

/*
d_parsegen_token
  A TOKEN node whose value is the id; an id past the table, or past what a
node's 32-bit value holds, is refused.
*/
int32_t
d_parsegen_token(
    struct dj_parsegen_grammar* _grammar,
    uint32_t                    _terminal
)
{
    if ( (!_grammar)                              ||
         (_terminal >= _grammar->terminal_count)  ||
         (_terminal > 0x7FFFFFFFu)                )
    {
        return D_PARSEGEN_NO_NODE;
    }

    return d_parsegen_grammar_internal_node(_grammar,
                                            (int)D_PARSEGEN_NODE_TOKEN,
                                            D_PARSEGEN_NO_NODE,
                                            (int32_t)_terminal,
                                            D_PARSEGEN_NO_NODE);
}

/*
d_parsegen_handle
  A HANDLE node over the alternative, its value the handle, so the handle
rides on the alternative through lowering onto each production made from it.
*/
int32_t
d_parsegen_handle(
    struct dj_parsegen_grammar* _grammar,
    int32_t                     _child,
    uint32_t                    _handle
)
{
    if (!d_parsegen_node_at(_grammar,
                            _child))
    {
        return D_PARSEGEN_NO_NODE;
    }

    return d_parsegen_grammar_internal_node(_grammar,
                                            (int)D_PARSEGEN_NODE_HANDLE,
                                            _child,
                                            (int32_t)_handle,
                                            D_PARSEGEN_NO_NODE);
}

/*
d_parsegen_rule_index
  A linear search, in declaration order, comparing names as strings.
*/
int32_t
d_parsegen_rule_index(
    const struct dj_parsegen_grammar* _grammar,
    const char*                       _name
)
{
    if ( (!_grammar) ||
         (!_name)    )
    {
        return -1;
    }

    // the first rule with the name
    for (uint32_t index = 0u; index < _grammar->rule_count; index++)
    {
        if (strcmp(d_parsegen_rule_name(_grammar,
                                        index),
                   _name) == 0)
        {
            return (int32_t)index;
        }
    }

    return -1;
}

/*
d_parsegen_rule_add
  Refuses a name already declared, interns the name, and grows the rule array on
a heap build or refuses on a fixed one. The rule takes its body, its flags, the
current source and the provenance cursor; adding it clears RESOLVED, VERIFIED
and LOWERED.
*/
int
d_parsegen_rule_add(
    struct dj_parsegen_grammar* _grammar,
    const char*                 _name,
    int32_t                     _body,
    uint16_t                    _flags
)
{
    // reject a missing grammar, a nameless rule, and a body that is not a node
    if ( (!_grammar)         ||
         (!_name)            ||
         (_name[0] == '\0')  ||
         (!d_parsegen_node_at(_grammar,
                              _body)) )
    {
        return -1;
    }

    // a duplicate name would make every reference to it ambiguous
    if (d_parsegen_rule_index(_grammar,
                              _name) >= 0)
    {
        return -1;
    }

    const uint32_t interned = d_parse_pool_intern_string(&_grammar->pool,
                                                         _name);

    if (interned == D_PARSE_POOL_NONE)
    {
        return -1;
    }

    // make room, or refuse
    if (_grammar->rule_count >= _grammar->rule_capacity)
    {
        void* const grown =
            d_parsegen_grammar_internal_grow(_grammar->rules,
                                             &_grammar->rule_capacity,
                                             _grammar->rule_count + 1u,
                                             (uint32_t)sizeof(*_grammar->rules),
                                             (_grammar->flags &
                                              D_PARSEGEN_GRAMMAR_OWNS_RULES));

        // check if memory allocation was successful
        if (!grown)
        {
            return -1;
        }

        _grammar->rules = (struct dj_parsegen_rule*)grown;
    }

    const uint32_t index = _grammar->rule_count;

    _grammar->rules[index].name   = interned;
    _grammar->rules[index].body   = _body;
    _grammar->rules[index].flags  = _flags;
    _grammar->rules[index].source = (uint16_t)_grammar->source;
    _grammar->rules[index].offset = _grammar->origin_offset;
    _grammar->rules[index].length = _grammar->origin_length;

    _grammar->rule_count++;

    _grammar->flags = (uint8_t)(_grammar->flags &
                                ~(D_PARSEGEN_GRAMMAR_RESOLVED |
                                  D_PARSEGEN_GRAMMAR_VERIFIED |
                                  D_PARSEGEN_GRAMMAR_LOWERED));

    return 0;
}

/*
d_parsegen_grammar_resolve
  Walks every REF node, looks its name up and writes the rule's index into the
second operand. An unknown name is reported and the walk goes on, so one pass
reports them all; RESOLVED is set only when none was unknown.
*/
int
d_parsegen_grammar_resolve(
    struct dj_parsegen_grammar* _grammar,
    struct dj_parse_diag_sink*  _diag
)
{
    if (!_grammar)
    {
        return -1;
    }

    int ok = 1;

    // each reference, bound to the rule it names
    for (uint32_t index = 0u; index < _grammar->node_count; index++)
    {
        struct dj_parsegen_node* const node = &_grammar->nodes[index];

        if (node->kind != (uint16_t)D_PARSEGEN_NODE_REF)
        {
            continue;
        }

        const char* const name = d_parse_pool_string(&_grammar->pool,
                                                     (uint32_t)node->a);
        const int32_t     rule = d_parsegen_rule_index(_grammar,
                                                       name);

        // an unresolved reference is a grammar error, and naming it is most of
        // the value of reporting it
        if (rule < 0)
        {
            char message[D_INTERNAL_GRAMMAR_MESSAGE] = {0};

            (void)snprintf(message,
                           sizeof(message),
                           "rule '%s' is referenced but never declared",
                           name);

            (void)d_parse_diag_emit(
                _diag,
                (int)D_PARSE_SEVERITY_ERROR,
                (uint16_t)D_PARSEGEN_DIAG_DOMAIN_GRAMMAR,
                (uint16_t)D_PARSEGEN_DIAG_GRAMMAR_UNRESOLVED_REF,
                d_parse_span_make(node->offset,
                                  node->length),
                message);

            ok = 0;

            continue;
        }

        node->b = rule;
    }

    // only a grammar whose every reference bound is resolved
    if (ok)
    {
        _grammar->flags |= (uint8_t)D_PARSEGEN_GRAMMAR_RESOLVED;
    }

    return ok ? 0 : -1;
}

/**
 * @brief Checks that every token names a declared terminal, and that the
 *        grammar does not write both bytes and tokens.
 *
 * @param[in]     _grammar  the grammar to check.
 * @param[in,out] _diag     the sink to report through; may be NULL.
 * @return 1 if the terminals are sound; 0 otherwise, with every problem
 *         reported.
 */
static int
d_parsegen_grammar_internal_terminals(
    const struct dj_parsegen_grammar* _grammar,
    struct dj_parse_diag_sink*        _diag
)
{
    int32_t byte_node  = D_PARSEGEN_NO_NODE;
    int32_t token_node = D_PARSEGEN_NO_NODE;
    int     ok         = 1;

    // the token nodes say which terminals the grammar uses
    for (uint32_t index = 0u; index < _grammar->node_count; index++)
    {
        const struct dj_parsegen_node* const node = &_grammar->nodes[index];

        if (node->kind == (uint16_t)D_PARSEGEN_NODE_TOKEN)
        {
            token_node = (int32_t)index;

            // a token whose id is outside the table names nothing
            if ( (node->a < 0) ||
                 ((uint32_t)node->a >= _grammar->terminal_count) )
            {
                (void)d_parse_diag_emit(
                    _diag,
                    (int)D_PARSE_SEVERITY_ERROR,
                    (uint16_t)D_PARSEGEN_DIAG_DOMAIN_GRAMMAR,
                    (uint16_t)D_PARSEGEN_DIAG_GRAMMAR_BAD_TERMINAL,
                    d_parse_span_make(node->offset,
                                      node->length),
                    "a token names a terminal the table does not declare");

                ok = 0;
            }
        }
        else if ( (node->kind == (uint16_t)D_PARSEGEN_NODE_CLASS)    ||
                  (node->kind == (uint16_t)D_PARSEGEN_NODE_LITERAL)  ||
                  (node->kind == (uint16_t)D_PARSEGEN_NODE_ANY)      )
        {
            byte_node = (int32_t)index;
        }
    }

    // one alphabet or the other, since no family runs both at once
    if ( (byte_node != D_PARSEGEN_NO_NODE)  &&
         (token_node != D_PARSEGEN_NO_NODE) )
    {
        (void)d_parse_diag_emit(
            _diag,
            (int)D_PARSE_SEVERITY_ERROR,
            (uint16_t)D_PARSEGEN_DIAG_DOMAIN_GRAMMAR,
            (uint16_t)D_PARSEGEN_DIAG_GRAMMAR_MIXED_TERMINALS,
            d_parse_span_make(_grammar->nodes[token_node].offset,
                              _grammar->nodes[token_node].length),
            "the grammar writes both bytes and tokens");

        ok = 0;
    }

    return ok;
}

/**
 * @brief The depth of an expression, counted up to one past
 *        D_PARSEGEN_MAX_DEPTH.
 *
 * @note Recursive, and bounded by the cap it enforces, so the walk that refuses
 *       a grammar too deep for the other walkers cannot itself be one of them.
 *
 * @param[in] _grammar  the grammar holding the node.
 * @param[in] _node     the node to measure.
 * @param[in] _level    the depth of _node itself.
 * @return The deepest level reached, at most D_PARSEGEN_MAX_DEPTH + 1.
 */
static uint32_t
d_parsegen_grammar_internal_depth(
    const struct dj_parsegen_grammar* _grammar,
    int32_t                           _node,
    uint32_t                          _level
)
{
    const struct dj_parsegen_node* const node = d_parsegen_node_at(_grammar,
                                                                   _node);

    if ( (!node)                                         ||
         (_level > (uint32_t)D_PARSEGEN_MAX_DEPTH)       )
    {
        return _level;
    }

    uint32_t deepest = _level;
    int32_t  cursor  = node->child;
    uint32_t steps   = 0u;

    // a sibling chain longer than the arena is a cycle verify reports itself
    while ( (cursor != D_PARSEGEN_NO_NODE)      &&
            (steps <= _grammar->node_count)     )
    {
        const uint32_t reached = d_parsegen_grammar_internal_depth(_grammar,
                                                                   cursor,
                                                                   _level + 1u);

        // the deepest child sets the node's depth
        if (reached > deepest)
        {
            deepest = reached;
        }

        // past the limit the rest no longer matters
        if (deepest > (uint32_t)D_PARSEGEN_MAX_DEPTH)
        {
            break;
        }

        const struct dj_parsegen_node* const child =
            d_parsegen_node_at(_grammar,
                               cursor);

        cursor = (child != NULL) ? child->next : D_PARSEGEN_NO_NODE;
        steps++;
    }

    return deepest;
}

/**
 * @brief Checks that no rule's body nests deeper than D_PARSEGEN_MAX_DEPTH.
 *
 * @param[in]     _grammar  the grammar to check.
 * @param[in,out] _diag     the sink to report through; may be NULL.
 * @return 1 if every body is shallow enough; 0 otherwise, with each offending
 *         rule reported.
 */
static int
d_parsegen_grammar_internal_depths(
    const struct dj_parsegen_grammar* _grammar,
    struct dj_parse_diag_sink*        _diag
)
{
    int ok = 1;

    // every rule's body within the nesting limit
    for (uint32_t index = 0u; index < _grammar->rule_count; index++)
    {
        if (d_parsegen_grammar_internal_depth(_grammar,
                                              _grammar->rules[index].body,
                                              1u) <=
            (uint32_t)D_PARSEGEN_MAX_DEPTH)
        {
            continue;
        }

        char message[D_INTERNAL_GRAMMAR_MESSAGE] = {0};

        (void)snprintf(message,
                       sizeof(message),
                       "rule '%s' nests deeper than %u levels",
                       d_parsegen_rule_name(_grammar,
                                            index),
                       (unsigned)D_PARSEGEN_MAX_DEPTH);

        (void)d_parse_diag_emit(_diag,
                                (int)D_PARSE_SEVERITY_ERROR,
                                (uint16_t)D_PARSEGEN_DIAG_DOMAIN_GRAMMAR,
                                (uint16_t)D_PARSEGEN_DIAG_GRAMMAR_TOO_DEEP,
                                d_parse_span_make(
                                    _grammar->rules[index].offset,
                                    _grammar->rules[index].length),
                                message);

        ok = 0;
    }

    return ok;
}

/**
 * @brief Counts a node's children, checking each child's index and that the
 *        chain ends.
 *
 * @note A chain longer than the node arena is a cycle, which would otherwise
 *       hang every walker in the system, so the count stops there.
 *
 * @param[in]     _grammar   the grammar; not NULL.
 * @param[in]     _node      the node whose children are counted; not NULL.
 * @param[out]    _children  receives the count, as far as it got; not NULL.
 * @param[in,out] _diag      the sink to report through; may be NULL.
 * @return 1 when every child is in range and the chain ends; 0 otherwise,
 *         reported.
 */
static int
d_parsegen_grammar_internal_count(
    const struct dj_parsegen_grammar* _grammar,
    const struct dj_parsegen_node*    _node,
    uint32_t*                         _children,
    struct dj_parse_diag_sink*        _diag
)
{
    int32_t cursor = _node->child;

    *_children = 0u;

    // count the list, stopping at a link that leads nowhere
    while (cursor != D_PARSEGEN_NO_NODE)
    {
        if (!d_parsegen_node_at(_grammar,
                                cursor))
        {
            (void)d_parse_diag_emit(_diag,
                                    (int)D_PARSE_SEVERITY_ERROR,
                                    (uint16_t)D_PARSEGEN_DIAG_DOMAIN_GRAMMAR,
                                    (uint16_t)D_PARSEGEN_DIAG_GRAMMAR_BAD_CHILD,
                                    d_parse_span_make(_node->offset,
                                                      _node->length),
                                    "a child index points outside the grammar");

            return 0;
        }

        (*_children)++;
        cursor = _grammar->nodes[cursor].next;

        // a chain longer than the arena is a cycle, which would otherwise
        // hang every walker in the system
        if (*_children > _grammar->node_count)
        {
            (void)d_parse_diag_emit(
                _diag,
                (int)D_PARSE_SEVERITY_ERROR,
                (uint16_t)D_PARSEGEN_DIAG_DOMAIN_GRAMMAR,
                (uint16_t)D_PARSEGEN_DIAG_GRAMMAR_SIBLING_CYCLE,
                d_parse_span_make(_node->offset,
                                  _node->length),
                "a sibling chain loops back on itself");

            return 0;
        }
    }

    return 1;
}

/**
 * @brief Checks one node: that its kind is known, that its children's indices
 *        are in range and their chain ends, and that their count is one its
 *        kind allows.
 *
 * @param[in]     _grammar  the grammar; not NULL.
 * @param[in]     _index    the node's index, below the node count.
 * @param[in,out] _diag     the sink to report through; may be NULL.
 * @return 1 when the node is well formed; 0 otherwise, with each problem
 *         reported.
 */
static int
d_parsegen_grammar_internal_verify_node(
    const struct dj_parsegen_grammar* _grammar,
    uint32_t                          _index,
    struct dj_parse_diag_sink*        _diag
)
{
    int ok = 1;

    const struct dj_parsegen_node* const node = &_grammar->nodes[_index];

    const struct dj_parsegen_node_info* const info =
        d_parsegen_kind_info((int)node->kind);

    // a kind with no row is reported
    if (!info)
    {
        char message[D_INTERNAL_GRAMMAR_MESSAGE] = {0};

        (void)snprintf(message,
                       sizeof(message),
                       "node %u has kind %u, which is not a known "
                       "expression",
                       (unsigned)_index,
                       (unsigned)node->kind);

        (void)d_parse_diag_emit(_diag,
                                (int)D_PARSE_SEVERITY_ERROR,
                                (uint16_t)D_PARSEGEN_DIAG_DOMAIN_GRAMMAR,
                                (uint16_t)D_PARSEGEN_DIAG_GRAMMAR_UNKNOWN_KIND,
                                d_parse_span_make(node->offset,
                                                  node->length),
                                message);

        return 0;
    }

    // count the children, checking each index as we go
    uint32_t children = 0u;

    ok &= d_parsegen_grammar_internal_count(_grammar,
                                            node,
                                            &children,
                                            _diag);

    // arity: a terminal takes none, a modifier takes one, a list takes at
    // least two, since a list of one is returned unwrapped
    const int arity_ok =
        (info->arity == (uint8_t)D_PARSEGEN_ARITY_NONE)
        ? (children == 0u)
        : ((info->arity == (uint8_t)D_PARSEGEN_ARITY_ONE)
           ? (children == 1u)
           : (children >= 2u));

    // a node with the wrong number of children is reported
    if (!arity_ok)
    {
        char message[D_INTERNAL_GRAMMAR_MESSAGE] = {0};

        (void)snprintf(message,
                       sizeof(message),
                       "a '%s' node has %u children, which its kind does "
                       "not allow",
                       info->name,
                       (unsigned)children);

        (void)d_parse_diag_emit(_diag,
                                (int)D_PARSE_SEVERITY_ERROR,
                                (uint16_t)D_PARSEGEN_DIAG_DOMAIN_GRAMMAR,
                                (uint16_t)D_PARSEGEN_DIAG_GRAMMAR_BAD_ARITY,
                                d_parse_span_make(node->offset,
                                                  node->length),
                                message);

        ok = 0;
    }

    return ok;
}

/**
 * @brief Checks that every rule has a body that is a node of the grammar.
 *
 * @param[in]     _grammar  the grammar; not NULL.
 * @param[in,out] _diag     the sink to report through; may be NULL.
 * @return 1 when every rule has a body; 0 otherwise, with each reported.
 */
static int
d_parsegen_grammar_internal_verify_rules(
    const struct dj_parsegen_grammar* _grammar,
    struct dj_parse_diag_sink*        _diag
)
{
    int ok = 1;

    // every rule's body must be a node of the grammar
    for (uint32_t index = 0u; index < _grammar->rule_count; index++)
    {
        if (!d_parsegen_node_at(_grammar,
                                _grammar->rules[index].body))
        {
            char message[D_INTERNAL_GRAMMAR_MESSAGE] = {0};

            (void)snprintf(message,
                           sizeof(message),
                           "rule '%s' has no body",
                           d_parsegen_rule_name(_grammar,
                                                index));

            (void)d_parse_diag_emit(
                _diag,
                (int)D_PARSE_SEVERITY_ERROR,
                (uint16_t)D_PARSEGEN_DIAG_DOMAIN_GRAMMAR,
                (uint16_t)D_PARSEGEN_DIAG_GRAMMAR_NO_BODY,
                d_parse_span_make(_grammar->rules[index].offset,
                                  _grammar->rules[index].length),
                message);

            ok = 0;
        }
    }

    return ok;
}

/*
d_parsegen_grammar_verify
  Checks the start rule, then each node, each rule's body, the terminals and
each body's depth, through the helpers above. Every check runs whatever the
earlier ones found, so one pass reports everything; VERIFIED is set only when
all of them passed.
*/
int
d_parsegen_grammar_verify(
    struct dj_parsegen_grammar* _grammar,
    struct dj_parse_diag_sink*  _diag
)
{
    if (!_grammar)
    {
        return -1;
    }

    int ok = 1;

    // a grammar with rules must have a start symbol among them
    if ( (_grammar->rule_count > 0u) &&
         (_grammar->start >= _grammar->rule_count) )
    {
        (void)d_parse_diag_emit(_diag,
                                (int)D_PARSE_SEVERITY_ERROR,
                                (uint16_t)D_PARSEGEN_DIAG_DOMAIN_GRAMMAR,
                                (uint16_t)D_PARSEGEN_DIAG_GRAMMAR_BAD_START,
                                d_parse_span_unknown(),
                                "the start rule is outside the grammar");

        ok = 0;
    }

    // every node: a known kind, children in range, a count its kind allows
    for (uint32_t index = 0u; index < _grammar->node_count; index++)
    {
        ok &= d_parsegen_grammar_internal_verify_node(_grammar,
                                                      index,
                                                      _diag);
    }

    // every rule must have a body that is a node
    ok &= d_parsegen_grammar_internal_verify_rules(_grammar,
                                                   _diag);

    // tokens name declared terminals, one alphabet, and a bounded depth
    ok &= d_parsegen_grammar_internal_terminals(_grammar,
                                                _diag);
    ok &= d_parsegen_grammar_internal_depths(_grammar,
                                             _diag);

    // only a grammar that passed every check is verified
    if (ok)
    {
        _grammar->flags |= (uint8_t)D_PARSEGEN_GRAMMAR_VERIFIED;
    }

    return ok ? 0 : -1;
}

// dj_parsegen_internal_writer
//   struct: a bounded append cursor, so a renderer can keep reporting what it
// would have needed after the caller's buffer fills.
struct dj_parsegen_internal_writer
{
    char*  cursor;
    size_t remaining;
    size_t needed;
};

/**
 * @brief Appends text to a bounded writer.
 *
 * @param[in,out] _writer  the writer to append to.
 * @param[in]     _text    the text to append.
 */
static void
d_parsegen_internal_put(
    struct dj_parsegen_internal_writer* _writer,
    const char*                         _text
)
{
    const int    written = snprintf(_writer->cursor,
                                    _writer->remaining,
                                    "%s",
                                    _text);
    const size_t grew    = (written < 0) ? 0u : (size_t)written;

    _writer->needed += grew;

    // keep counting once the buffer is full, so the return stays correct
    if (grew < _writer->remaining)
    {
        _writer->cursor    += grew;
        _writer->remaining -= grew;
    }
    else
    {
        _writer->cursor    = NULL;
        _writer->remaining = 0u;
    }

    return;
}

/**
 * @brief Writes one expression, parenthesising a child that binds more
 *        loosely than its parent.
 *
 * @param[in]     _grammar  the grammar holding the node.
 * @param[in]     _node     the node to render.
 * @param[in]     _outer    the binding strength of the context.
 * @param[in,out] _writer   the writer to append to.
 */
static void
d_parsegen_internal_render(
    const struct dj_parsegen_grammar*   _grammar,
    int32_t                             _node,
    uint8_t                             _outer,
    struct dj_parsegen_internal_writer* _writer
);

/**
 * @brief Writes a character class as parse renders it, or a literal between
 *        single quotes.
 *
 * @param[in]     _grammar  the grammar whose pool holds the class or text.
 * @param[in]     _node     the node, a CLASS or a LITERAL.
 * @param[in,out] _writer   the writer to append to.
 */
static void
d_parsegen_internal_render_text(
    const struct dj_parsegen_grammar*   _grammar,
    const struct dj_parsegen_node*      _node,
    struct dj_parsegen_internal_writer* _writer
)
{
    // a class: its members, as parse's charset writes them
    if (_node->kind == (uint16_t)D_PARSEGEN_NODE_CLASS)
    {
        const struct dj_parse_charset* const set =
            (const struct dj_parse_charset*)
            d_parse_pool_data(&_grammar->pool,
                              (uint32_t)_node->a);

        char rendered[96] = {0};

        rendered[0] = '\0';

        // a class written as its bytes
        if (set)
        {
            (void)d_parse_charset_render(set,
                                         rendered,
                                         sizeof(rendered));
        }

        d_parsegen_internal_put(_writer,
                                rendered);

        return;
    }

    char quoted[128] = {0};

    (void)snprintf(quoted,
                   sizeof(quoted),
                   "'%s'",
                   d_parse_pool_string(&_grammar->pool,
                                       (uint32_t)_node->a));

    d_parsegen_internal_put(_writer,
                            quoted);

    return;
}

/**
 * @brief Writes a sequence or a choice: its children in order, between
 *        their separator.
 *
 * @param[in]     _grammar  the grammar holding the node.
 * @param[in]     _node     the node, a SEQUENCE or either kind of choice.
 * @param[in]     _inner    the binding strength of the node's kind, the
 *                          context its children are written in.
 * @param[in,out] _writer   the writer to append to.
 */
static void
d_parsegen_internal_render_list(
    const struct dj_parsegen_grammar*   _grammar,
    const struct dj_parsegen_node*      _node,
    uint8_t                             _inner,
    struct dj_parsegen_internal_writer* _writer
)
{
    // `/` for ordered and `|` for unordered, so the distinction the model
    // refuses to blur is visible in the text as well
    const char* const separator =
        (_node->kind == (uint16_t)D_PARSEGEN_NODE_SEQUENCE)
        ? " "
        : ((_node->kind == (uint16_t)D_PARSEGEN_NODE_ORDERED_CHOICE)
           ? " / "
           : " | ");

    int32_t cursor = _node->child;
    int     first  = 1;

    // each child in turn, a separator before every one but the first
    while (cursor != D_PARSEGEN_NO_NODE)
    {
        // members after the first are set off by the list's separator
        if (!first)
        {
            d_parsegen_internal_put(_writer,
                                    separator);
        }

        first = 0;

        const struct dj_parsegen_node* const child =
            d_parsegen_node_at(_grammar,
                               cursor);

        d_parsegen_internal_render(_grammar,
                                   cursor,
                                   _inner,
                                   _writer);

        cursor = child ? child->next : D_PARSEGEN_NO_NODE;
    }

    return;
}

/**
 * @brief Writes a repetition: its child, then `*`, `+` or `?` for the three
 *        classic bounds, or the bounds themselves.
 *
 * @param[in]     _grammar  the grammar holding the node.
 * @param[in]     _node     the node, a REPEAT.
 * @param[in]     _inner    the binding strength of a REPEAT, the context its
 *                          child is written in.
 * @param[in,out] _writer   the writer to append to.
 */
static void
d_parsegen_internal_render_repeat(
    const struct dj_parsegen_grammar*   _grammar,
    const struct dj_parsegen_node*      _node,
    uint8_t                             _inner,
    struct dj_parsegen_internal_writer* _writer
)
{
    d_parsegen_internal_render(_grammar,
                               _node->child,
                               _inner,
                               _writer);

    const uint32_t minimum = (uint32_t)_node->a;
    const uint32_t maximum = (uint32_t)_node->b;

    // the three bounds with a mark of their own
    if ( (minimum == 0u) &&
         (maximum == D_PARSEGEN_UNBOUNDED) )
    {
        d_parsegen_internal_put(_writer,
                                "*");

        return;
    }

    // one or more is written +
    if ( (minimum == 1u) &&
         (maximum == D_PARSEGEN_UNBOUNDED) )
    {
        d_parsegen_internal_put(_writer,
                                "+");

        return;
    }

    // none or one is written ?
    if ( (minimum == 0u) &&
         (maximum == 1u) )
    {
        d_parsegen_internal_put(_writer,
                                "?");

        return;
    }

    char bounds[32] = {0};

    // any other bounds, written out, an open maximum left empty
    if (maximum == D_PARSEGEN_UNBOUNDED)
    {
        (void)snprintf(bounds,
                       sizeof(bounds),
                       "{%u,}",
                       (unsigned)minimum);
    }
    else
    {
        (void)snprintf(bounds,
                       sizeof(bounds),
                       "{%u,%u}",
                       (unsigned)minimum,
                       (unsigned)maximum);
    }

    d_parsegen_internal_put(_writer,
                            bounds);

    return;
}

/**
 * @brief Writes a node that modifies one child: a capture between angle
 *        brackets, with its name; a predicate after its `&` or `!`; an
 *        action after its child, between `%{` and `}%`.
 *
 * @param[in]     _grammar  the grammar holding the node.
 * @param[in]     _node     the node, a CAPTURE, a predicate or an ACTION.
 * @param[in]     _inner    the binding strength of the node's kind, the
 *                          context its child is written in.
 * @param[in,out] _writer   the writer to append to.
 */
static void
d_parsegen_internal_render_modifier(
    const struct dj_parsegen_grammar*   _grammar,
    const struct dj_parsegen_node*      _node,
    uint8_t                             _inner,
    struct dj_parsegen_internal_writer* _writer
)
{
    // a capture: its name if it has one, then its child, which the brackets
    // already enclose
    if (_node->kind == (uint16_t)D_PARSEGEN_NODE_CAPTURE)
    {
        d_parsegen_internal_put(_writer,
                                "<");

        if (_node->b != D_PARSEGEN_NO_NODE)
        {
            d_parsegen_internal_put(_writer,
                                    d_parse_pool_string(&_grammar->pool,
                                                        (uint32_t)_node->b));
            d_parsegen_internal_put(_writer,
                                    ": ");
        }

        d_parsegen_internal_render(_grammar,
                                   _node->child,
                                   0u,
                                   _writer);
        d_parsegen_internal_put(_writer,
                                ">");

        return;
    }

    // a predicate: its mark, then its child
    if (_node->kind != (uint16_t)D_PARSEGEN_NODE_ACTION)
    {
        d_parsegen_internal_put(
            _writer,
            (_node->kind == (uint16_t)D_PARSEGEN_NODE_AND_PREDICATE)
            ? "&"
            : "!");
        d_parsegen_internal_render(_grammar,
                                   _node->child,
                                   _inner,
                                   _writer);

        return;
    }

    d_parsegen_internal_render(_grammar,
                               _node->child,
                               _inner,
                               _writer);
    d_parsegen_internal_put(_writer,
                            " %{");
    d_parsegen_internal_put(_writer,
                            d_parse_pool_string(&_grammar->pool,
                                                (uint32_t)_node->a));
    d_parsegen_internal_put(_writer,
                            "}%");

    return;
}

/**
 * @brief Writes the two kinds a lowering and a token grammar add: a token, as
 *        its terminal's name between backquotes, and a handle, as the
 *        alternative it wraps followed by ` \@n`.
 *
 * @param[in]     _grammar  the grammar.
 * @param[in]     _node     the node, a TOKEN or a HANDLE.
 * @param[in,out] _writer   the writer.
 */
static void
d_parsegen_internal_render_marked(
    const struct dj_parsegen_grammar*   _grammar,
    const struct dj_parsegen_node*      _node,
    struct dj_parsegen_internal_writer* _writer
)
{
    // a token: its terminal's name
    if (_node->kind == (uint16_t)D_PARSEGEN_NODE_TOKEN)
    {
        d_parsegen_internal_put(_writer,
                                "`");
        d_parsegen_internal_put(_writer,
                                d_parsegen_terminal_name(_grammar,
                                                         (uint32_t)_node->a));
        d_parsegen_internal_put(_writer,
                                "`");

        return;
    }

    char number[24] = {0};

    // a handle annotates the alternative it wraps, which binds as tightly as
    // a sequence does
    d_parsegen_internal_render(_grammar,
                               _node->child,
                               2u,
                               _writer);

    if ((uint32_t)_node->a != D_PARSEGEN_NO_HANDLE)
    {
        (void)snprintf(number,
                       sizeof(number),
                       " @%lu",
                       (unsigned long)(uint32_t)_node->a);
        d_parsegen_internal_put(_writer,
                                number);
    }

    return;
}

/*
d_parsegen_internal_render
  A switch on the node's kind: the empty expression, any symbol and a
reference are written here, and each kind with more to it goes to a helper,
which writes its children through this function again. A node whose kind
binds more loosely than `_outer` is wrapped in parentheses, so the text
reads back as the same tree.
*/
static void
d_parsegen_internal_render(
    const struct dj_parsegen_grammar*   _grammar,
    int32_t                             _node,
    uint8_t                             _outer,
    struct dj_parsegen_internal_writer* _writer
)
{
    const struct dj_parsegen_node* const      node =
        d_parsegen_node_at(_grammar,
                           _node);
    const struct dj_parsegen_node_info* const info =
        (node != NULL) ? d_parsegen_kind_info((int)node->kind)
                       : NULL;

    // a node not in the grammar, or of no kind, is written as a mark
    if ( (!node) ||
         (!info) )
    {
        d_parsegen_internal_put(_writer,
                                "<?>");

        return;
    }

    const int wrap = (info->precedence < _outer) ? 1 : 0;

    // a node of lower precedence than its place is wrapped in parentheses
    if (wrap)
    {
        d_parsegen_internal_put(_writer,
                                "( ");
    }

    // each kind in its notation
    switch ((enum dj_parsegen_node_kind)node->kind)
    {
        case D_PARSEGEN_NODE_EMPTY:
            d_parsegen_internal_put(_writer,
                                    "()");
            break;

        case D_PARSEGEN_NODE_ANY:
            d_parsegen_internal_put(_writer,
                                    ".");
            break;

        case D_PARSEGEN_NODE_REF:
            d_parsegen_internal_put(_writer,
                                    d_parse_pool_string(&_grammar->pool,
                                                        (uint32_t)node->a));
            break;

        case D_PARSEGEN_NODE_CLASS:
        case D_PARSEGEN_NODE_LITERAL:
            d_parsegen_internal_render_text(_grammar,
                                            node,
                                            _writer);
            break;

        case D_PARSEGEN_NODE_SEQUENCE:
        case D_PARSEGEN_NODE_ORDERED_CHOICE:
        case D_PARSEGEN_NODE_UNORDERED_CHOICE:
            d_parsegen_internal_render_list(_grammar,
                                            node,
                                            info->precedence,
                                            _writer);
            break;

        case D_PARSEGEN_NODE_REPEAT:
            d_parsegen_internal_render_repeat(_grammar,
                                              node,
                                              info->precedence,
                                              _writer);
            break;

        case D_PARSEGEN_NODE_CAPTURE:
        case D_PARSEGEN_NODE_AND_PREDICATE:
        case D_PARSEGEN_NODE_NOT_PREDICATE:
        case D_PARSEGEN_NODE_ACTION:
            d_parsegen_internal_render_modifier(_grammar,
                                                node,
                                                info->precedence,
                                                _writer);
            break;

        case D_PARSEGEN_NODE_TOKEN:
        case D_PARSEGEN_NODE_HANDLE:
            d_parsegen_internal_render_marked(_grammar,
                                              node,
                                              _writer);
            break;

        default:
            d_parsegen_internal_put(_writer,
                                    "<?>");
            break;
    }

    if (wrap)
    {
        d_parsegen_internal_put(_writer,
                                " )");
    }

    return;
}

/*
d_parsegen_expr_render
  Sets up a writer over the buffer, empties the buffer, and renders the node at
the outermost precedence. The writer keeps counting once the buffer is full, so
the return is the full length.
*/
size_t
d_parsegen_expr_render(
    const struct dj_parsegen_grammar* _grammar,
    int32_t                           _node,
    char*                             _out,
    size_t                            _size
)
{
    struct dj_parsegen_internal_writer writer = {0};

    writer.cursor    = _out;
    writer.remaining = _size;
    writer.needed    = 0u;

    // write a terminator even for an empty rendering, so the buffer is always
    // a valid string afterwards
    if ( (_out != NULL) &&
         (_size > 0u)   )
    {
        _out[0] = '\0';
    }

    d_parsegen_internal_render(_grammar,
                               _node,
                               0u,
                               &writer);

    return writer.needed;
}

/*
d_parsegen_grammar_render
  Each rule as `name = body ;` and a newline, through the same writer as
d_parsegen_expr_render, so a short buffer still yields the full length.
*/
size_t
d_parsegen_grammar_render(
    const struct dj_parsegen_grammar* _grammar,
    char*                             _out,
    size_t                            _size
)
{
    struct dj_parsegen_internal_writer writer = {0};

    writer.cursor    = _out;
    writer.remaining = _size;
    writer.needed    = 0u;

    if ( (_out != NULL) &&
         (_size > 0u)   )
    {
        _out[0] = '\0';
    }

    if (!_grammar)
    {
        return 0u;
    }

    // one line a rule: `name = body ;`
    for (uint32_t index = 0u; index < _grammar->rule_count; index++)
    {
        d_parsegen_internal_put(&writer,
                                d_parsegen_rule_name(_grammar,
                                                     index));
        d_parsegen_internal_put(&writer,
                                " = ");

        d_parsegen_internal_render(_grammar,
                                   _grammar->rules[index].body,
                                   0u,
                                   &writer);

        d_parsegen_internal_put(&writer,
                                " ;\n");
    }

    return writer.needed;
}
