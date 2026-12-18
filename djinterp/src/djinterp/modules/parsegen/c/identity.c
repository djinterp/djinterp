/*******************************************************************************
* djinterp [parsegen]                                                 identity.c
*
*   A grammar's identity: d_parsegen_grammar_hash and d_parsegen_expr_hash.
*   THE ALGORITHM, AS DEFINED. Every digest here is 64-bit FNV-1a (offset
* basis 14695981039346656037, prime 1099511628211) over bytes this file
* writes, with every integer written little-endian at its stated width and
* every string written as its 32-bit length and then its bytes. A set of
* digests - the members of an unordered choice, the rules of a grammar, its
* terminals, its declared conflicts - is folded in as its count, the 64-bit
* wrapping sum of mix(d) over its members, and the exclusive-or of
* mix(d ^ 0x9E3779B97F4A7C15) over them, where mix is splitmix64's finaliser.
* That is order-free by construction, so a grammar built from the same
* sources in any order digests the same, and it is the same on every platform
* djinterp builds on, so a grammar checked on one machine can be named by its
* digest on another. A digest names a grammar and cannot prove one: whoever
* chooses grammars can make two share one, so tables found by it are compared
* with the grammar (d_parsegen_tables_check) where grammars come from outside
* the program.
*   WHAT IS DIGESTED IS WHAT THE GRAMMAR MEANS. Names, not pool indices or
* rule indices; a class's 256 bits, not its spelling; a terminal's name, not
* its id; never a source offset, a node index, or the capability set (which
* analysis adds to). Provenance that changes what a table does is digested:
* each top-level alternative's source, by name and priority.
*
*
* path:      /src/djinterp/modules/parsegen/c/identity.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.11
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/parsegen/c/grammar.h"  // corresponding header
// std
#include <string.h>  // strlen


// D_INTERNAL_IDENTITY_OFFSET
//   macro: FNV-1a's 64-bit offset basis.
#define D_INTERNAL_IDENTITY_OFFSET  14695981039346656037ULL

// D_INTERNAL_IDENTITY_PRIME
//   macro: FNV-1a's 64-bit prime.
#define D_INTERNAL_IDENTITY_PRIME   1099511628211ULL

// D_INTERNAL_IDENTITY_GOLDEN
//   macro: what a member's digest is xored with before its second mix.
#define D_INTERNAL_IDENTITY_GOLDEN  0x9E3779B97F4A7C15ULL

// dj_parsegen_internal_multiset
//   struct: an order-free fold of a set of digests.
struct dj_parsegen_internal_multiset
{
    uint64_t count;
    uint64_t sum;
    uint64_t exclusive;
};

/**
 * @brief splitmix64's finaliser.
 *
 * @param[in] _value  the value to mix.
 * @return The mixed value.
 */
static uint64_t
d_parsegen_identity_internal_mix(
    uint64_t _value
)
{
    _value ^= _value >> 30;
    _value *= 0xBF58476D1CE4E5B9ULL;
    _value ^= _value >> 27;
    _value *= 0x94D049BB133111EBULL;
    _value ^= _value >> 31;

    return _value;
}

/**
 * @brief Folds one byte into a digest.
 *
 * @param[in] _digest  the digest.
 * @param[in] _byte    the byte.
 * @return The digest afterwards.
 */
static uint64_t
d_parsegen_identity_internal_byte(
    uint64_t _digest,
    uint32_t _byte
)
{
    return (_digest ^ (uint64_t)(_byte & 0xFFu)) * D_INTERNAL_IDENTITY_PRIME;
}

/**
 * @brief Folds a 32-bit integer into a digest, little-endian.
 *
 * @param[in] _digest  the digest.
 * @param[in] _value   the integer.
 * @return The digest afterwards.
 */
static uint64_t
d_parsegen_identity_internal_u32(
    uint64_t _digest,
    uint32_t _value
)
{
    // the value's four bytes, least significant first
    for (uint32_t shift = 0u; shift < 32u; shift += 8u)
    {
        _digest = d_parsegen_identity_internal_byte(_digest,
                                                    _value >> shift);
    }

    return _digest;
}

/**
 * @brief Folds a 64-bit integer into a digest, little-endian.
 *
 * @param[in] _digest  the digest.
 * @param[in] _value   the integer.
 * @return The digest afterwards.
 */
static uint64_t
d_parsegen_identity_internal_u64(
    uint64_t _digest,
    uint64_t _value
)
{
    _digest = d_parsegen_identity_internal_u32(_digest,
                                               (uint32_t)_value);

    return d_parsegen_identity_internal_u32(_digest,
                                            (uint32_t)(_value >> 32));
}

/**
 * @brief Folds a byte string into a digest: its 32-bit length, then its bytes.
 *
 * @param[in] _digest  the digest.
 * @param[in] _data    the bytes; may be NULL with a length of 0.
 * @param[in] _length  how many.
 * @return The digest afterwards.
 */
static uint64_t
d_parsegen_identity_internal_bytes(
    uint64_t    _digest,
    const void* _data,
    uint32_t    _length
)
{
    const unsigned char* const bytes = (const unsigned char*)_data;

    _digest = d_parsegen_identity_internal_u32(_digest,
                                               _length);

    // every byte, in order
    for (uint32_t index = 0u; index < _length; index++)
    {
        _digest = d_parsegen_identity_internal_byte(_digest,
                                                    bytes[index]);
    }

    return _digest;
}

/**
 * @brief Folds a NUL-terminated string into a digest.
 *
 * @param[in] _digest  the digest.
 * @param[in] _text    the string; NULL folds as "".
 * @return The digest afterwards.
 */
static uint64_t
d_parsegen_identity_internal_text(
    uint64_t    _digest,
    const char* _text
)
{
    // no text digests as the empty text
    if (!_text)
    {
        _text = "";
    }

    return d_parsegen_identity_internal_bytes(_digest,
                                              _text,
                                              (uint32_t)strlen(_text));
}

/**
 * @brief Adds a digest to an order-free fold.
 *
 * @param[in,out] _set     the fold.
 * @param[in]     _digest  the member's digest.
 */
static void
d_parsegen_identity_internal_add(
    struct dj_parsegen_internal_multiset* _set,
    uint64_t                              _digest
)
{
    _set->count++;
    _set->sum       += d_parsegen_identity_internal_mix(_digest);
    _set->exclusive ^= d_parsegen_identity_internal_mix(
                           _digest ^ D_INTERNAL_IDENTITY_GOLDEN);

    return;
}

/**
 * @brief Folds an order-free set into a digest.
 *
 * @param[in] _digest  the digest.
 * @param[in] _set     the set.
 * @return The digest afterwards.
 */
static uint64_t
d_parsegen_identity_internal_fold(
    uint64_t                                    _digest,
    const struct dj_parsegen_internal_multiset* _set
)
{
    _digest = d_parsegen_identity_internal_u64(_digest,
                                               _set->count);
    _digest = d_parsegen_identity_internal_u64(_digest,
                                               _set->sum);

    return d_parsegen_identity_internal_u64(_digest,
                                            _set->exclusive);
}

/**
 * @brief Folds a pool string into a digest, by its bytes.
 *
 * @param[in] _digest   the digest.
 * @param[in] _grammar  the grammar whose pool holds it.
 * @param[in] _index    the pool index; D_PARSE_POOL_NONE folds as a single 0xFF
 *                      byte.
 * @return The digest afterwards.
 */
static uint64_t
d_parsegen_identity_internal_pooled(
    uint64_t                          _digest,
    const struct dj_parsegen_grammar* _grammar,
    uint32_t                          _index
)
{
    // a missing name folds as a byte no text can end with
    if (_index == D_PARSE_POOL_NONE)
    {
        return d_parsegen_identity_internal_byte(_digest,
                                                 0xFFu);
    }

    return d_parsegen_identity_internal_text(
               d_parsegen_identity_internal_byte(_digest,
                                                 0x01u),
               d_parse_pool_string(&_grammar->pool,
                                   _index));
}

static uint64_t
d_parsegen_identity_internal_node(
    const struct dj_parsegen_grammar* _grammar,
    int32_t                           _node,
    uint32_t                          _depth
);

/**
 * @brief Folds a node's children: in order, or as a set for an unordered
 *        choice.
 *
 * @param[in] _digest   the digest.
 * @param[in] _grammar  the grammar.
 * @param[in] _node     the parent node.
 * @param[in] _depth    the parent's depth.
 * @return The digest afterwards.
 */
static uint64_t
d_parsegen_identity_internal_children(
    uint64_t                          _digest,
    const struct dj_parsegen_grammar* _grammar,
    const struct dj_parsegen_node*    _node,
    uint32_t                          _depth
)
{
    struct dj_parsegen_internal_multiset set       = { 0u, 0u, 0u };
    const int                            unordered =
        (_node->kind == (uint16_t)D_PARSEGEN_NODE_UNORDERED_CHOICE);
    uint32_t                             steps     = 0u;

    // each child, at most as many as the grammar has nodes
    for (int32_t cursor = _node->child;
         ( (cursor != D_PARSEGEN_NO_NODE) &&
           (steps <= _grammar->node_count) );
         steps++)
    {
        const uint64_t child = d_parsegen_identity_internal_node(_grammar,
                                                                 cursor,
                                                                 _depth + 1u);

        // an unordered choice's children count as a set, others in order
        if (unordered)
        {
            d_parsegen_identity_internal_add(&set,
                                             child);
        }
        else
        {
            _digest = d_parsegen_identity_internal_u64(_digest,
                                                       child);
        }

        const struct dj_parsegen_node* const at = d_parsegen_node_at(_grammar,
                                                                     cursor);

        cursor = (at != NULL) ? at->next : D_PARSEGEN_NO_NODE;
    }

    if (unordered)
    {
        _digest = d_parsegen_identity_internal_fold(_digest,
                                                    &set);
    }

    return d_parsegen_identity_internal_u32(_digest,
                                            steps);
}

/**
 * @brief Folds what a node's operands mean, by kind.
 *
 * @param[in] _digest   the digest.
 * @param[in] _grammar  the grammar.
 * @param[in] _node     the node.
 * @return The digest afterwards.
 */
static uint64_t
d_parsegen_identity_internal_operands(
    uint64_t                          _digest,
    const struct dj_parsegen_grammar* _grammar,
    const struct dj_parsegen_node*    _node
)
{
    // each kind folds the operands it has
    switch ((enum dj_parsegen_node_kind)_node->kind)
    {
        case D_PARSEGEN_NODE_CLASS:
            return d_parsegen_identity_internal_bytes(
                       _digest,
                       d_parse_pool_data(&_grammar->pool,
                                         (uint32_t)_node->a),
                       d_parse_pool_length(&_grammar->pool,
                                           (uint32_t)_node->a));

        case D_PARSEGEN_NODE_LITERAL:
        case D_PARSEGEN_NODE_REF:
        case D_PARSEGEN_NODE_ACTION:
            return d_parsegen_identity_internal_pooled(_digest,
                                                       _grammar,
                                                       (uint32_t)_node->a);

        case D_PARSEGEN_NODE_TOKEN:
            return d_parsegen_identity_internal_text(
                       _digest,
                       d_parsegen_terminal_name(_grammar,
                                                (uint32_t)_node->a));

        case D_PARSEGEN_NODE_REPEAT:
            _digest = d_parsegen_identity_internal_u32(_digest,
                                                       (uint32_t)_node->a);

            return d_parsegen_identity_internal_u32(_digest,
                                                    (uint32_t)_node->b);

        case D_PARSEGEN_NODE_CAPTURE:
            _digest = d_parsegen_identity_internal_u32(_digest,
                                                       (uint32_t)_node->a);

            return d_parsegen_identity_internal_pooled(_digest,
                                                       _grammar,
                                                       (uint32_t)_node->b);

        case D_PARSEGEN_NODE_HANDLE:
            return d_parsegen_identity_internal_u32(_digest,
                                                    (uint32_t)_node->a);

        default:
            return _digest;
    }
}

/**
 * @brief The digest of one expression, without provenance.
 *
 * @note Recursive, and bounded by D_PARSEGEN_MAX_DEPTH: an expression deeper
 *       than that - which verification refuses - digests as a fixed marker
 *       rather than being walked.
 *
 * @param[in] _grammar  the grammar.
 * @param[in] _node     the node.
 * @param[in] _depth    its depth.
 * @return The digest.
 */
static uint64_t
d_parsegen_identity_internal_node(
    const struct dj_parsegen_grammar* _grammar,
    int32_t                           _node,
    uint32_t                          _depth
)
{
    const struct dj_parsegen_node* const node = d_parsegen_node_at(_grammar,
                                                                   _node);
    uint64_t digest = D_INTERNAL_IDENTITY_OFFSET;

    // a node that is not there, or nested past the limit, folds as a mark
    if ( (!node)                                    ||
         (_depth > (uint32_t)D_PARSEGEN_MAX_DEPTH)  )
    {
        return d_parsegen_identity_internal_u32(digest,
                                                0xFFFFFFFFu);
    }

    digest = d_parsegen_identity_internal_u32(digest,
                                              node->kind);
    digest = d_parsegen_identity_internal_operands(digest,
                                                   _grammar,
                                                   node);

    return d_parsegen_identity_internal_children(digest,
                                                 _grammar,
                                                 node,
                                                 _depth);
}

/*
d_parsegen_expr_hash
  The same walk the grammar's digest makes over each rule's body, started at one
node, with provenance left out.
*/
uint64_t
d_parsegen_expr_hash(
    const struct dj_parsegen_grammar* _grammar,
    int32_t                           _node
)
{
    if (!_grammar)
    {
        return D_INTERNAL_IDENTITY_OFFSET;
    }

    return d_parsegen_identity_internal_node(_grammar,
                                             _node,
                                             1u);
}

/**
 * @brief The digest of a rule's top-level alternative, with its provenance.
 *
 * @param[in] _grammar  the grammar.
 * @param[in] _node     the alternative.
 * @return The digest.
 */
static uint64_t
d_parsegen_identity_internal_alternative(
    const struct dj_parsegen_grammar* _grammar,
    int32_t                           _node
)
{
    const struct dj_parsegen_node* const node = d_parsegen_node_at(_grammar,
                                                                   _node);
    uint64_t digest = D_INTERNAL_IDENTITY_OFFSET;
    uint32_t source = (node != NULL) ? node->source : 0u;

    digest = d_parsegen_identity_internal_u64(
                 digest,
                 d_parsegen_identity_internal_node(_grammar,
                                                   _node,
                                                   2u));
    digest = d_parsegen_identity_internal_text(digest,
                                               d_parsegen_source_name(_grammar,
                                                                      source));

    return d_parsegen_identity_internal_u32(
               digest,
               (uint32_t)d_parsegen_source_priority(_grammar,
                                                    source));
}

/**
 * @brief The digest of one rule: its name, its flags, and its alternatives as a
 *        set, each with its provenance.
 *
 * @param[in] _grammar  the grammar.
 * @param[in] _rule     the rule's index.
 * @return The digest.
 */
static uint64_t
d_parsegen_identity_internal_rule(
    const struct dj_parsegen_grammar* _grammar,
    uint32_t                          _rule
)
{
    const struct dj_parsegen_rule* const rule   = &_grammar->rules[_rule];
    const struct dj_parsegen_node* const body   =
        d_parsegen_node_at(_grammar,
                           rule->body);
    struct dj_parsegen_internal_multiset set    = { 0u, 0u, 0u };
    uint64_t                             digest = D_INTERNAL_IDENTITY_OFFSET;
    uint32_t                             steps  = 0u;

    digest = d_parsegen_identity_internal_text(digest,
                                               d_parsegen_rule_name(_grammar,
                                                                    _rule));
    digest = d_parsegen_identity_internal_u32(digest,
                                              rule->flags);

    // a body that is not a choice is one alternative
    if ( (!body)                                                       ||
         (body->kind != (uint16_t)D_PARSEGEN_NODE_UNORDERED_CHOICE)    )
    {
        d_parsegen_identity_internal_add(
            &set,
            d_parsegen_identity_internal_alternative(_grammar,
                                                     rule->body));
    }
    else
    {
        // each alternative of an unordered choice, as a set
        for (int32_t cursor = body->child;
             ( (cursor != D_PARSEGEN_NO_NODE) &&
               (steps <= _grammar->node_count) );
             steps++)
        {
            d_parsegen_identity_internal_add(
                &set,
                d_parsegen_identity_internal_alternative(_grammar,
                                                         cursor));

            cursor = _grammar->nodes[cursor].next;
        }
    }

    return d_parsegen_identity_internal_fold(digest,
                                             &set);
}

/**
 * @brief Folds a grammar's side tables: its terminals and its declared
 *        conflicts, each as a set.
 *
 * @param[in] _digest   the digest.
 * @param[in] _grammar  the grammar.
 * @return The digest afterwards.
 */
static uint64_t
d_parsegen_identity_internal_tables(
    uint64_t                          _digest,
    const struct dj_parsegen_grammar* _grammar
)
{
    struct dj_parsegen_internal_multiset terminals = { 0u, 0u, 0u };
    struct dj_parsegen_internal_multiset expects   = { 0u, 0u, 0u };

    // the terminals by name, as a set
    for (uint32_t index = 0u; index < _grammar->terminal_count; index++)
    {
        d_parsegen_identity_internal_add(
            &terminals,
            d_parsegen_identity_internal_text(D_INTERNAL_IDENTITY_OFFSET,
                                              d_parsegen_terminal_name(_grammar,
                                                                       index)));
    }

    // each declared conflict, as a set
    for (uint32_t index = 0u; index < _grammar->expect_count; index++)
    {
        const struct dj_parsegen_expect* const record =
            &_grammar->expects[index];
        uint64_t one = D_INTERNAL_IDENTITY_OFFSET;

        one = d_parsegen_identity_internal_pooled(one,
                                                  _grammar,
                                                  record->first);
        one = d_parsegen_identity_internal_pooled(one,
                                                  _grammar,
                                                  record->second);
        one = d_parsegen_identity_internal_pooled(one,
                                                  _grammar,
                                                  record->terminal);
        one = d_parsegen_identity_internal_text(
                  one,
                  d_parsegen_source_name(_grammar,
                                         record->source));

        d_parsegen_identity_internal_add(&expects,
                                         one);
    }

    _digest = d_parsegen_identity_internal_fold(_digest,
                                                &terminals);

    return d_parsegen_identity_internal_fold(_digest,
                                             &expects);
}

/*
d_parsegen_grammar_hash
  A tag string, then the rules folded as an unordered set by name and body, the
start rule by name, the terminals and the declared conflicts; a lowered byte
grammar's map from bytes to terminals is part of it. The fold and the byte order
are this file's banner.
*/
uint64_t
d_parsegen_grammar_hash(
    const struct dj_parsegen_grammar* _grammar
)
{
    uint64_t digest =
        d_parsegen_identity_internal_text(D_INTERNAL_IDENTITY_OFFSET,
                                          "djinterp parsegen grammar 1");

    if (!_grammar)
    {
        return digest;
    }

    struct dj_parsegen_internal_multiset rules = { 0u, 0u, 0u };

    for (uint32_t index = 0u; index < _grammar->rule_count; index++)
    {
        d_parsegen_identity_internal_add(
            &rules,
            d_parsegen_identity_internal_rule(_grammar,
                                              index));
    }

    digest = d_parsegen_identity_internal_fold(digest,
                                               &rules);

    // the start symbol, by name
    digest = d_parsegen_identity_internal_text(
                 digest,
                 (_grammar->start < _grammar->rule_count)
                 ? d_parsegen_rule_name(_grammar,
                                        _grammar->start)
                 : "");

    digest = d_parsegen_identity_internal_tables(digest,
                                                 _grammar);

    // a lowered byte grammar's map from bytes to terminals is part of it
    if (_grammar->bytemap != D_PARSE_POOL_NONE)
    {
        digest = d_parsegen_identity_internal_bytes(
                     digest,
                     d_parse_pool_data(&_grammar->pool,
                                       _grammar->bytemap),
                     d_parse_pool_length(&_grammar->pool,
                                         _grammar->bytemap));
    }

    return digest;
}
