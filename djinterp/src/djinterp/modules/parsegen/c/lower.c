/*******************************************************************************
* djinterp [parsegen]                                                    lower.c
*
*   Definitions for the non-inline declarations in lower.h.
*   The pass keeps two stacks while it works: the symbols of the production
* being built, and the productions of the rule being built. A helper made in
* the middle of a production pushes its own above them and pops back, so
* helpers nest to any depth the source does without the pass allocating per
* helper.
*
*
* path:      /src/djinterp/modules/parsegen/c/lower.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.12
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/parsegen/c/lower.h"  // corresponding header
// std
#include <stdio.h>   // snprintf
#include <string.h>  // memset, strcmp
#if (D_INTERNAL_PARSEGEN_GRAMMAR_HEAP == 1)
#include <stdlib.h>  // free
#endif  // D_INTERNAL_PARSEGEN_GRAMMAR_HEAP
// djinterp
#include "../../../../../inc/djinterp/modules/parse/c/storage.h"  // d_parse_grow


// D_INTERNAL_LOWER_NONTERMINAL
//   macro: the bit that marks a stacked symbol as a nonterminal, whose other
// bits are the pool index of its name in the output grammar; without it, a
// symbol is a terminal id.
#define D_INTERNAL_LOWER_NONTERMINAL    0x80000000u

// D_INTERNAL_LOWER_MESSAGE
//   macro: the size of the buffer a diagnostic is composed in.
#define D_INTERNAL_LOWER_MESSAGE        192u

// dj_parsegen_internal_lower
//   struct: the pass's working state.
struct dj_parsegen_internal_lower
{
    const struct dj_parsegen_grammar* in;
    struct dj_parsegen_grammar*       out;
    struct dj_parse_diag_sink*        diag;
    uint32_t                          expand;
    uint32_t                          max_count;
    uint32_t                          max_rules;
    int                               tokens;
    int                               ok;
    uint16_t                          map[256];
    uint32_t*                         syms;
    uint32_t                          sym_count;
    uint32_t                          sym_capacity;
    int32_t*                          prods;
    uint32_t                          prod_count;
    uint32_t                          prod_capacity;
    uint64_t*                         helper_hash;
    uint32_t*                         helper_name;
    uint32_t                          helper_count;
    uint32_t                          helper_capacity;
    uint32_t                          hash_capacity;
};

#if (D_INTERNAL_PARSEGEN_GRAMMAR_HEAP == 1)

/**
 * @brief Reports a problem at a source node and marks the pass failed.
 *
 * @param[in,out] _lower  the pass.
 * @param[in]     _code   a dj_parsegen_pass_diag code.
 * @param[in]     _node   the source node; may name none.
 * @param[in]     _text   the message.
 * @return 0, always, so a caller can return the report.
 */
static int
d_parsegen_lower_internal_fail(
    struct dj_parsegen_internal_lower* _lower,
    int                                _code,
    int32_t                            _node,
    const char*                        _text
)
{
    const struct dj_parsegen_node* const node = d_parsegen_node_at(_lower->in,
                                                                   _node);
    struct dj_parse_span                 span = d_parse_span_unknown();

    // a failure at a node is reported where the node was written
    if (node)
    {
        span        = d_parse_span_make(node->offset,
                                        node->length);
        span.source = node->source;
    }

    (void)d_parse_diag_emit(_lower->diag,
                            (int)D_PARSE_SEVERITY_ERROR,
                            (uint16_t)D_PARSEGEN_DIAG_DOMAIN_PASS,
                            (uint16_t)_code,
                            span,
                            _text);

    _lower->ok = 0;

    return 0;
}

/**
 * @brief Pushes a symbol onto the production being built.
 *
 * @param[in,out] _lower   the pass.
 * @param[in]     _symbol  a terminal id, or a name's pool index with the
 *                         nonterminal bit.
 * @return 1 on success; 0 when the stack could not grow.
 */
static int
d_parsegen_lower_internal_push(
    struct dj_parsegen_internal_lower* _lower,
    uint32_t                           _symbol
)
{
    void* const grown = d_parse_grow(_lower->syms,
                                     &_lower->sym_capacity,
                                     _lower->sym_count + 1u,
                                     (uint32_t)sizeof(uint32_t),
                                     1);

    // a stack that cannot grow fails the pass
    if (!grown)
    {
        return d_parsegen_lower_internal_fail(
                   _lower,
                   (int)D_PARSEGEN_DIAG_PASS_NO_STORAGE,
                   D_PARSEGEN_NO_NODE,
                   "the pass could not grow its stack");
    }

    _lower->syms                      = (uint32_t*)grown;
    _lower->syms[_lower->sym_count++] = _symbol;

    return 1;
}

/**
 * @brief Pushes copies of a range of the symbol stack, so a child lowered once
 *        can be written as often as a production needs it.
 *
 * @param[in,out] _lower  the pass.
 * @param[in]     _begin  the range's first symbol.
 * @param[in]     _end    one past its last.
 * @param[in]     _times  how many copies to push.
 * @return 1 on success; 0 when the stack could not grow.
 */
static int
d_parsegen_lower_internal_repeat_range(
    struct dj_parsegen_internal_lower* _lower,
    uint32_t                           _begin,
    uint32_t                           _end,
    uint32_t                           _times
)
{
    // the run, once per copy
    for (uint32_t copy = 0u; copy < _times; copy++)
    {
        // each symbol of the run
        for (uint32_t at = _begin; at < _end; at++)
        {
            // the stack may move as it grows, so read by index each time
            if (!d_parsegen_lower_internal_push(_lower,
                                                _lower->syms[at]))
            {
                return 0;
            }
        }
    }

    return 1;
}

/**
 * @brief Builds the output node for one stacked symbol.
 *
 * @param[in,out] _lower   the pass.
 * @param[in]     _symbol  the symbol.
 * @return The node, or D_PARSEGEN_NO_NODE when it could not be built.
 */
static int32_t
d_parsegen_lower_internal_symbol_node(
    struct dj_parsegen_internal_lower* _lower,
    uint32_t                           _symbol
)
{
    // a nonterminal's reference, or a terminal's token
    if ((_symbol & D_INTERNAL_LOWER_NONTERMINAL) != 0u)
    {
        return d_parsegen_ref(
                   _lower->out,
                   d_parse_pool_string(&_lower->out->pool,
                                       _symbol &
                                       ~D_INTERNAL_LOWER_NONTERMINAL));
    }

    return d_parsegen_token(_lower->out,
                            _symbol);
}

/**
 * @brief Turns the symbols stacked since a mark into one production of the rule
 *        being built, and pops them.
 *
 * @param[in,out] _lower   the pass.
 * @param[in]     _begin   the mark: the production's first symbol.
 * @param[in]     _handle  its handle, or D_PARSEGEN_NO_HANDLE.
 * @param[in]     _origin  the source node it was made from.
 * @return 1 on success; 0 on failure, reported.
 */
static int
d_parsegen_lower_internal_production(
    struct dj_parsegen_internal_lower* _lower,
    uint32_t                           _begin,
    uint32_t                           _handle,
    int32_t                            _origin
)
{
    const struct dj_parsegen_node* const origin = d_parsegen_node_at(_lower->in,
                                                                     _origin);
    const uint32_t                       count  = _lower->sym_count - _begin;
    int32_t                              body   = D_PARSEGEN_NO_NODE;

    // the production is attributed to where its source came from
    d_parsegen_grammar_at(_lower->out,
                          (origin != NULL) ? origin->offset : 0u,
                          (origin != NULL) ? origin->length : 0u);
    _lower->out->source = (origin != NULL) ? origin->source : 0u;

    // an empty right side is the empty node
    if (count == 0u)
    {
        body = d_parsegen_empty(_lower->out);
    }
    else
    {
        // the symbol nodes are built in a run, so their indices are too
        const int32_t first = (int32_t)_lower->out->node_count;

        // each symbol of the production, made in a run
        for (uint32_t at = _begin; at < _lower->sym_count; at++)
        {
            if (d_parsegen_lower_internal_symbol_node(_lower,
                                                      _lower->syms[at]) !=
                first + (int32_t)(at - _begin))
            {
                return d_parsegen_lower_internal_fail(
                           _lower,
                           (int)D_PARSEGEN_DIAG_PASS_NO_STORAGE,
                           _origin,
                           "the output grammar could not grow");
            }
        }

        body = first;

        // two or more symbols make a sequence; one stands alone
        if (count > 1u)
        {
            // the sequence is built over a run borrowed from the production
            // stack's spare room, above its last entry
            void* const room = d_parse_grow(_lower->prods,
                                            &_lower->prod_capacity,
                                            _lower->prod_count + count,
                                            (uint32_t)sizeof(int32_t),
                                            1);

            // a stack that cannot grow fails the pass
            if (!room)
            {
                return d_parsegen_lower_internal_fail(
                           _lower,
                           (int)D_PARSEGEN_DIAG_PASS_NO_STORAGE,
                           _origin,
                           "the pass could not grow its stack");
            }

            _lower->prods = (int32_t*)room;

            // the run's indices, above the stack's last entry
            for (uint32_t at = 0u; at < count; at++)
            {
                _lower->prods[_lower->prod_count + at] = first + (int32_t)at;
            }

            body = d_parsegen_sequence(_lower->out,
                                       &_lower->prods[_lower->prod_count],
                                       count);
        }
    }

    const int32_t production = d_parsegen_handle(_lower->out,
                                                 body,
                                                 _handle);
    void* const   grown      = d_parse_grow(_lower->prods,
                                            &_lower->prod_capacity,
                                            _lower->prod_count + 1u,
                                            (uint32_t)sizeof(int32_t),
                                            1);

    // the production made, and pushed
    if ( (production == D_PARSEGEN_NO_NODE) ||
         (!grown)                           )
    {
        return d_parsegen_lower_internal_fail(
                   _lower,
                   (int)D_PARSEGEN_DIAG_PASS_NO_STORAGE,
                   _origin,
                   "the output grammar could not grow");
    }

    _lower->out->nodes[production].b    = _origin;
    _lower->prods                       = (int32_t*)grown;
    _lower->prods[_lower->prod_count++] = production;
    _lower->sym_count                   = _begin;

    return 1;
}

/**
 * @brief Makes the productions stacked since a mark the body of a rule, and
 *        pops them.
 *
 * @param[in,out] _lower  the pass.
 * @param[in]     _rule   the output rule's index.
 * @param[in]     _begin  the mark: the rule's first production.
 * @return 1 on success; 0 on failure, reported.
 */
static int
d_parsegen_lower_internal_body(
    struct dj_parsegen_internal_lower* _lower,
    uint32_t                           _rule,
    uint32_t                           _begin
)
{
    const uint32_t count = _lower->prod_count - _begin;
    int32_t        body  = D_PARSEGEN_NO_NODE;

    // one production stands alone; more make a choice
    if (count == 1u)
    {
        body = _lower->prods[_begin];
    }
    else if (count > 1u)
    {
        body = d_parsegen_unordered(_lower->out,
                                    &_lower->prods[_begin],
                                    count);
    }

    _lower->prod_count = _begin;

    // a body that could not be made fails the pass
    if (body == D_PARSEGEN_NO_NODE)
    {
        return d_parsegen_lower_internal_fail(
                   _lower,
                   (int)D_PARSEGEN_DIAG_PASS_NO_STORAGE,
                   D_PARSEGEN_NO_NODE,
                   "the output grammar could not grow");
    }

    _lower->out->rules[_rule].body = body;

    return 1;
}

static int
d_parsegen_lower_internal_items(
    struct dj_parsegen_internal_lower* _lower,
    int32_t                            _node
);

static int
d_parsegen_lower_internal_name_blocks(
    struct dj_parsegen_internal_lower* _lower,
    const uint16_t*                    _block,
    const uint8_t*                     _used
);

/**
 * @brief Lowers one alternative, or each of a choice's, into productions of the
 *        rule being built.
 *
 * @note A handle wrapping a choice is carried onto every production made from
 *       it, which is all a handle promises; an inner handle wins over an outer
 *       one.
 *
 * @param[in,out] _lower   the pass.
 * @param[in]     _node    the alternative.
 * @param[in]     _handle  the handle it inherits.
 * @param[in]     _origin  the node it is attributed to.
 * @return 1 on success; 0 on failure, reported.
 */
static int
d_parsegen_lower_internal_alternatives(
    struct dj_parsegen_internal_lower* _lower,
    int32_t                            _node,
    uint32_t                           _handle,
    int32_t                            _origin
)
{
    const struct dj_parsegen_node* const node = d_parsegen_node_at(_lower->in,
                                                                   _node);

    // a node not in the grammar contributes nothing
    if (!node)
    {
        return d_parsegen_lower_internal_fail(
                   _lower,
                   (int)D_PARSEGEN_DIAG_PASS_UNSUPPORTED,
                   _node,
                   "an alternative is not a node");
    }

    // a handle's alternatives carry its handle
    if (node->kind == (uint16_t)D_PARSEGEN_NODE_HANDLE)
    {
        return d_parsegen_lower_internal_alternatives(_lower,
                                                      node->child,
                                                      (uint32_t)node->a,
                                                      _node);
    }

    // an unordered choice's members are its alternatives
    if (node->kind == (uint16_t)D_PARSEGEN_NODE_UNORDERED_CHOICE)
    {
        // each member, as alternatives of its own
        for (int32_t cursor = node->child;
             cursor != D_PARSEGEN_NO_NODE;
             cursor = _lower->in->nodes[cursor].next)
        {
            if (!d_parsegen_lower_internal_alternatives(_lower,
                                                        cursor,
                                                        _handle,
                                                        cursor))
            {
                return 0;
            }
        }

        return 1;
    }

    const uint32_t begin = _lower->sym_count;

    // anything else is one alternative: its items, as a production
    if (!d_parsegen_lower_internal_items(_lower,
                                         _node))
    {
        return 0;
    }

    return d_parsegen_lower_internal_production(_lower,
                                                begin,
                                                _handle,
                                                _origin);
}

/**
 * @brief The digest a helper is named and shared by: what it lowers, and how.
 *
 * @param[in] _lower  the pass.
 * @param[in] _tag    the helper's kind.
 * @param[in] _node   the source node it lowers.
 * @param[in] _extra  a number that further distinguishes it, such as a chain's
 *                    length.
 * @return The digest.
 */
static uint64_t
d_parsegen_lower_internal_digest(
    const struct dj_parsegen_internal_lower* _lower,
    const char*                              _tag,
    int32_t                                  _node,
    uint32_t                                 _extra
)
{
    uint64_t digest = d_parsegen_expr_hash(_lower->in,
                                           _node);

    // the tag's bytes, then the node, then the extra, FNV-1a
    for (const char* at = _tag; *at != '\0'; at++)
    {
        digest = (digest ^ (unsigned char)*at) * 1099511628211ULL;
    }

    // the value's four bytes, least significant first
    for (uint32_t shift = 0u; shift < 32u; shift += 8u)
    {
        digest = (digest ^ ((_extra >> shift) & 0xFFu)) * 1099511628211ULL;
    }

    return digest;
}

/**
 * @brief The name of a helper already made for a digest.
 *
 * @param[in] _lower   the pass.
 * @param[in] _digest  the helper's digest.
 * @return The name's pool index in the output grammar, or D_PARSE_POOL_NONE.
 */
static uint32_t
d_parsegen_lower_internal_find_helper(
    const struct dj_parsegen_internal_lower* _lower,
    uint64_t                                 _digest
)
{
    // the helper of the digest, if it was made before
    for (uint32_t index = 0u; index < _lower->helper_count; index++)
    {
        if (_lower->helper_hash[index] == _digest)
        {
            return _lower->helper_name[index];
        }
    }

    return D_PARSE_POOL_NONE;
}

/**
 * @brief Declares a helper rule, with a body to be replaced once its
 *        productions are built, and records it under its digest.
 *
 * @note The name is the kind and eight hex digits of the digest; on the rare
 *       collision with a different helper of that name, all sixteen.
 *
 * @param[in,out] _lower   the pass.
 * @param[in]     _tag     the helper's kind.
 * @param[in]     _digest  its digest.
 * @param[in]     _flags   its rule flags beyond GENERATED.
 * @param[out]    _rule    receives its index in the output grammar.
 * @return The name's pool index, or D_PARSE_POOL_NONE on failure, reported.
 */
static uint32_t
d_parsegen_lower_internal_new_helper(
    struct dj_parsegen_internal_lower* _lower,
    const char*                        _tag,
    uint64_t                           _digest,
    uint16_t                           _flags,
    uint32_t*                          _rule
)
{
    char name[48] = {0};

    (void)snprintf(name,
                   sizeof(name),
                   "%s.%08lx",
                   _tag,
                   (unsigned long)((_digest ^ (_digest >> 32)) &
                                   0xFFFFFFFFu));

    // a name that a rule of the grammar already has is not taken
    if (d_parsegen_rule_index(_lower->out,
                              name) >= 0)
    {
        (void)snprintf(name,
                       sizeof(name),
                       "%s.%08lx%08lx",
                       _tag,
                       (unsigned long)((_digest >> 32) & 0xFFFFFFFFu),
                       (unsigned long)(_digest & 0xFFFFFFFFu));
    }

    const int32_t placeholder = d_parsegen_empty(_lower->out);
    const int     too_many    =
        ( (_lower->max_rules > 0u) &&
          (_lower->out->rule_count >= _lower->max_rules) );

    // past the rule cap, or with no placeholder, the helper cannot be made
    if ( (too_many)                                      ||
         (placeholder == D_PARSEGEN_NO_NODE)             ||
         (d_parsegen_rule_add(_lower->out,
                              name,
                              placeholder,
                              (uint16_t)(D_PARSEGEN_RULE_GENERATED |
                                         _flags)) != 0)  )
    {
        (void)d_parsegen_lower_internal_fail(
            _lower,
            too_many ? (int)D_PARSEGEN_DIAG_PASS_TOO_LARGE
                     : (int)D_PARSEGEN_DIAG_PASS_NO_STORAGE,
            D_PARSEGEN_NO_NODE,
            too_many ? "the lowered grammar would have too many rules"
                     : "the output grammar could not grow");

        return D_PARSE_POOL_NONE;
    }

    *_rule = _lower->out->rule_count - 1u;

    void* const hashes = d_parse_grow(_lower->helper_hash,
                                      &_lower->hash_capacity,
                                      _lower->helper_count + 1u,
                                      (uint32_t)sizeof(uint64_t),
                                      1);

    _lower->helper_hash = (hashes != NULL) ? (uint64_t*)hashes
                                           : _lower->helper_hash;

    void* const names = d_parse_grow(_lower->helper_name,
                                     &_lower->helper_capacity,
                                     _lower->helper_count + 1u,
                                     (uint32_t)sizeof(uint32_t),
                                     1);

    // the arrays that cannot grow fail the pass
    if ( (!hashes) ||
         (!names)  )
    {
        (void)d_parsegen_lower_internal_fail(
            _lower,
            (int)D_PARSEGEN_DIAG_PASS_NO_STORAGE,
            D_PARSEGEN_NO_NODE,
            "the pass could not grow its table");

        return D_PARSE_POOL_NONE;
    }

    _lower->helper_name                       = (uint32_t*)names;
    _lower->helper_hash[_lower->helper_count] = _digest;
    _lower->helper_name[_lower->helper_count]  =
        _lower->out->rules[*_rule].name;

    return _lower->helper_name[_lower->helper_count++];
}

/**
 * @brief The productions of a class or any-symbol helper: one terminal each.
 *
 * @param[in,out] _lower  the pass.
 * @param[in]     _node   the CLASS or ANY node.
 * @return 1 on success; 0 on failure, reported.
 */
static int
d_parsegen_lower_internal_block_productions(
    struct dj_parsegen_internal_lower* _lower,
    int32_t                            _node
)
{
    const struct dj_parsegen_node* const node      = &_lower->in->nodes[_node];
    const struct dj_parse_charset*       set       = NULL;
    uint8_t                              seen[256] = {0};

    memset(seen,
           0,
           sizeof(seen));

    // a class's bytes, or every byte for any
    if (node->kind == (uint16_t)D_PARSEGEN_NODE_CLASS)
    {
        set = (const struct dj_parse_charset*)
              d_parse_pool_data(&_lower->in->pool,
                                (uint32_t)node->a);
    }

    // terminals in id order, so the productions are too
    for (uint32_t value = 0u; value < 256u; value++)
    {
        // a byte outside the class has no part in it
        if ( (set != NULL)                                 &&
             (!d_parse_charset_test(set,
                                    (unsigned char)value)) )
        {
            continue;
        }

        // each byte's block, marked
        if (_lower->map[value] != D_PARSEGEN_LOWER_NO_TERMINAL)
        {
            seen[_lower->map[value]] = 1u;
        }
    }

    // one production a block the bytes touch, in id order
    for (uint32_t id = 0u; id < _lower->out->terminal_count; id++)
    {
        const uint32_t begin = _lower->sym_count;

        if ( (!seen[id])                                                   ||
             ( (d_parsegen_lower_internal_push(_lower,
                                               id))             &&
               (d_parsegen_lower_internal_production(_lower,
                                                     begin,
                                                     D_PARSEGEN_NO_HANDLE,
                                                     _node)) )             )
        {
            continue;
        }

        return 0;
    }

    return 1;
}

/**
 * @brief Lowers a repetition's child onto the symbol stack once, so its
 *        productions can copy it.
 *
 * @param[in,out] _lower  the pass.
 * @param[in]     _node   the REPEAT node.
 * @param[out]    _begin  receives where the child's symbols begin.
 * @param[out]    _end    receives one past where they end.
 * @return 1 on success; 0 on failure, reported.
 */
static int
d_parsegen_lower_internal_child_range(
    struct dj_parsegen_internal_lower* _lower,
    int32_t                            _node,
    uint32_t*                          _begin,
    uint32_t*                          _end
)
{
    *_begin = _lower->sym_count;

    // the child's items, as the run to repeat
    if (!d_parsegen_lower_internal_items(_lower,
                                         _lower->in->nodes[_node].child))
    {
        return 0;
    }

    *_end = _lower->sym_count;

    return 1;
}

/**
 * @brief Pushes one production of `_count` copies of a stacked child, preceded
 *        by a nonterminal when `_lead` names one.
 *
 * @param[in,out] _lower   the pass.
 * @param[in]     _lead    a nonterminal symbol to start with, or 0 for none.
 * @param[in]     _begin   the child's first symbol on the stack.
 * @param[in]     _end     one past its last.
 * @param[in]     _count   the copies.
 * @param[in]     _origin  the source node.
 * @return 1 on success; 0 on failure, reported.
 */
static int
d_parsegen_lower_internal_counted(
    struct dj_parsegen_internal_lower* _lower,
    uint32_t                           _lead,
    uint32_t                           _begin,
    uint32_t                           _end,
    uint32_t                           _count,
    int32_t                            _origin
)
{
    const uint32_t mark = _lower->sym_count;

    // the lead in front, then the run that many times
    if ( ( (_lead != 0u) &&
           (!d_parsegen_lower_internal_push(_lower,
                                            _lead)) )      ||
         (!d_parsegen_lower_internal_repeat_range(_lower,
                                                  _begin,
                                                  _end,
                                                  _count)) )
    {
        return 0;
    }

    return d_parsegen_lower_internal_production(_lower,
                                                mark,
                                                D_PARSEGEN_NO_HANDLE,
                                                _origin);
}

static uint32_t
d_parsegen_lower_internal_helper(
    struct dj_parsegen_internal_lower* _lower,
    const char*                        _tag,
    int32_t                            _node,
    uint32_t                           _extra
);

/**
 * @brief The productions of a `chn` helper: x^m, then the `tail` chain of
 *        n - m optional copies.
 *
 * @param[in,out] _lower    the pass.
 * @param[in]     _node     the REPEAT node.
 * @param[in]     _begin    where its child's symbols begin.
 * @param[in]     _end      where they end.
 * @param[in]     _minimum  its least count, m.
 * @param[in]     _maximum  its greatest count, n.
 * @return 1 on success; 0 on failure, reported.
 */
static int
d_parsegen_lower_internal_chain(
    struct dj_parsegen_internal_lower* _lower,
    int32_t                            _node,
    uint32_t                           _begin,
    uint32_t                           _end,
    uint32_t                           _minimum,
    uint32_t                           _maximum
)
{
    uint32_t       tail = D_PARSE_POOL_NONE;
    const uint32_t mark = _lower->sym_count;

    // the tails are made shortest first, so each finds the one it refers
    // to already made, and none recurses
    for (uint32_t length = 1u; length <= (_maximum - _minimum); length++)
    {
        tail = d_parsegen_lower_internal_helper(_lower,
                                                "tail",
                                                _node,
                                                length);

        if (tail == D_PARSE_POOL_NONE)
        {
            break;
        }
    }

    if (tail == D_PARSE_POOL_NONE)
    {
        return 0;
    }

    const uint32_t symbol = tail | D_INTERNAL_LOWER_NONTERMINAL;

    return ( (d_parsegen_lower_internal_repeat_range(_lower,
                                                     _begin,
                                                     _end,
                                                     _minimum))  &&
             (d_parsegen_lower_internal_push(_lower,
                                             symbol))            &&
             (d_parsegen_lower_internal_production(_lower,
                                                   mark,
                                                   D_PARSEGEN_NO_HANDLE,
                                                   _node))       );
}

/**
 * @brief The productions of an `opt` helper, or of a `tail`: the empty
 *        production, then one copy and, for a tail longer than one, the
 *        tail one shorter.
 *
 * @param[in,out] _lower  the pass.
 * @param[in]     _tag    the helper's kind.
 * @param[in]     _node   the REPEAT node.
 * @param[in]     _begin  where its child's symbols begin.
 * @param[in]     _end    where they end.
 * @param[in]     _extra  for a tail, its length.
 * @return 1 on success; 0 on failure, reported.
 */
static int
d_parsegen_lower_internal_optional(
    struct dj_parsegen_internal_lower* _lower,
    const char*                        _tag,
    int32_t                            _node,
    uint32_t                           _begin,
    uint32_t                           _end,
    uint32_t                           _extra
)
{
    const int longer = ( (strcmp(_tag,
                                 "tail") == 0) &&
                         (_extra > 1u) );
    uint32_t  rest   = 0u;

    if (longer)
    {
        rest = d_parsegen_lower_internal_helper(_lower,
                                                "tail",
                                                _node,
                                                _extra - 1u);
    }

    if (rest == D_PARSE_POOL_NONE)
    {
        return 0;
    }

    const uint32_t symbol = rest | D_INTERNAL_LOWER_NONTERMINAL;

    return ( (d_parsegen_lower_internal_counted(_lower,
                                                0u,
                                                _begin,
                                                _end,
                                                0u,
                                                _node))     &&
             (d_parsegen_lower_internal_repeat_range(_lower,
                                                     _begin,
                                                     _end,
                                                     1u))   &&
             ( (rest == 0u) ||
               (d_parsegen_lower_internal_push(_lower,
                                               symbol)) )   &&
             (d_parsegen_lower_internal_production(_lower,
                                                   _end,
                                                   D_PARSEGEN_NO_HANDLE,
                                                   _node))  );
}

/**
 * @brief The productions of a repetition helper, by its shape.
 *
 * @note `opt` is () | x; `rep` is x^m | R x, left-recursive with its minimum
 *       kept; `rng` lists x^m through x^n; `chn` is x^m T, where T is a `tail`
 *       chain of n - m optional copies; `tail` k is () | x tail k-1.
 *
 * @param[in,out] _lower  the pass.
 * @param[in]     _tag    the helper's kind.
 * @param[in]     _node   the REPEAT node.
 * @param[in]     _self   the helper's own name, as a nonterminal symbol.
 * @param[in]     _extra  for a tail, its length.
 * @return 1 on success; 0 on failure, reported.
 */
static int
d_parsegen_lower_internal_repeat_productions(
    struct dj_parsegen_internal_lower* _lower,
    const char*                        _tag,
    int32_t                            _node,
    uint32_t                           _self,
    uint32_t                           _extra
)
{
    const uint32_t minimum = (uint32_t)_lower->in->nodes[_node].a;
    const uint32_t maximum = (uint32_t)_lower->in->nodes[_node].b;
    uint32_t       begin   = 0u;
    uint32_t       end     = 0u;
    int            ok      = 1;

    // the child's items: the run each production repeats
    if (!d_parsegen_lower_internal_child_range(_lower,
                                               _node,
                                               &begin,
                                               &end))
    {
        return 0;
    }

    // by the helper's shape
    if (strcmp(_tag,
               "rep") == 0)
    {
        ok = ( (d_parsegen_lower_internal_counted(_lower,
                                                  0u,
                                                  begin,
                                                  end,
                                                  minimum,
                                                  _node))  &&
               (d_parsegen_lower_internal_counted(_lower,
                                                  _self,
                                                  begin,
                                                  end,
                                                  1u,
                                                  _node))  );
    }
    else if (strcmp(_tag,
                    "rng") == 0)
    {
        // each count from the least to the greatest
        for (uint32_t count = minimum;
             ( (ok) &&
             (count <= maximum) );
             count++)
        {
            ok = d_parsegen_lower_internal_counted(_lower,
                                                   0u,
                                                   begin,
                                                   end,
                                                   count,
                                                   _node);
        }
    }
    else if (strcmp(_tag,
                    "chn") == 0)
    {
        ok = d_parsegen_lower_internal_chain(_lower,
                                             _node,
                                             begin,
                                             end,
                                             minimum,
                                             maximum);
    }
    else
    {
        ok = d_parsegen_lower_internal_optional(_lower,
                                                _tag,
                                                _node,
                                                begin,
                                                end,
                                                _extra);
    }

    _lower->sym_count = begin;

    return ok;
}

/**
 * @brief Builds a new helper's productions, by its kind.
 *
 * @param[in,out] _lower  the pass.
 * @param[in]     _tag    the helper's kind.
 * @param[in]     _node   the source node it lowers.
 * @param[in]     _self   its own name, as a nonterminal symbol.
 * @param[in]     _extra  for a tail, its length.
 * @return 1 on success; 0 on failure, reported.
 */
static int
d_parsegen_lower_internal_helper_productions(
    struct dj_parsegen_internal_lower* _lower,
    const char*                        _tag,
    int32_t                            _node,
    uint32_t                           _self,
    uint32_t                           _extra
)
{
    const struct dj_parsegen_node* const node = &_lower->in->nodes[_node];

    // a group or a handle lowers as its alternatives
    if ( (strcmp(_tag,
                 "grp") == 0) ||
         (strcmp(_tag,
                 "hnd") == 0) )
    {
        return d_parsegen_lower_internal_alternatives(_lower,
                                                      _node,
                                                      D_PARSEGEN_NO_HANDLE,
                                                      _node);
    }

    // a class or any byte lowers as one production a block
    if ( (strcmp(_tag,
                 "cls") == 0) ||
         (strcmp(_tag,
                 "any") == 0) )
    {
        return d_parsegen_lower_internal_block_productions(_lower,
                                                           _node);
    }

    // a capture lowers as one production
    if (strcmp(_tag,
               "cap") == 0)
    {
        const uint32_t begin = _lower->sym_count;

        // a capture's one production carries its tag where a handle goes
        return ( (d_parsegen_lower_internal_items(_lower,
                                                  node->child))       &&
                 (d_parsegen_lower_internal_production(_lower,
                                                       begin,
                                                       (uint32_t)node->a,
                                                       _node)) );
    }

    return d_parsegen_lower_internal_repeat_productions(_lower,
                                                        _tag,
                                                        _node,
                                                        _self,
                                                        _extra);
}

/**
 * @brief The helper rule for a source node, made if it is not made yet.
 *
 * @param[in,out] _lower  the pass.
 * @param[in]     _tag    the helper's kind: grp, hnd, cls, any, cap, opt, rep,
 *                        rng, chn, or tail.
 * @param[in]     _node   the source node it lowers.
 * @param[in]     _extra  for a tail, its length; otherwise 0.
 * @return The helper's name as a pool index in the output grammar, or
 *         D_PARSE_POOL_NONE on failure, reported.
 */
static uint32_t
d_parsegen_lower_internal_helper(
    struct dj_parsegen_internal_lower* _lower,
    const char*                        _tag,
    int32_t                            _node,
    uint32_t                           _extra
)
{
    const uint64_t digest = d_parsegen_lower_internal_digest(_lower,
                                                             _tag,
                                                             _node,
                                                             _extra);
    const uint32_t found  = d_parsegen_lower_internal_find_helper(_lower,
                                                                  digest);
    uint32_t       rule   = 0u;

    // a helper made before is used again
    if (found != D_PARSE_POOL_NONE)
    {
        return found;
    }

    const uint32_t name =
        d_parsegen_lower_internal_new_helper(
            _lower,
            _tag,
            digest,
            (strcmp(_tag,
                    "cap") == 0) ? (uint16_t)D_PARSEGEN_RULE_CAPTURE
                                       : (uint16_t)0u,
            &rule);
    const uint32_t mark = _lower->prod_count;

    // a helper with no name, or no rule, fails the pass
    if ( (name == D_PARSE_POOL_NONE)              ||
         (!d_parsegen_lower_internal_helper_productions(
               _lower,
               _tag,
               _node,
               name | D_INTERNAL_LOWER_NONTERMINAL,
               _extra))                           ||
         (!d_parsegen_lower_internal_body(_lower,
                                          rule,
                                          mark))  )
    {
        return D_PARSE_POOL_NONE;
    }

    return name;
}

/**
 * @brief Pushes a reference to a node's helper.
 *
 * @param[in,out] _lower  the pass.
 * @param[in]     _tag    the helper's kind.
 * @param[in]     _node   the source node.
 * @return 1 on success; 0 on failure, reported.
 */
static int
d_parsegen_lower_internal_push_helper(
    struct dj_parsegen_internal_lower* _lower,
    const char*                        _tag,
    int32_t                            _node
)
{
    const uint32_t name = d_parsegen_lower_internal_helper(_lower,
                                                           _tag,
                                                           _node,
                                                           0u);

    return ( (name != D_PARSE_POOL_NONE)                     &&
             (d_parsegen_lower_internal_push(
                  _lower,
                  name | D_INTERNAL_LOWER_NONTERMINAL))      );
}

/**
 * @brief Lowers a repetition in place: inline for an exact count, a helper for
 *        any other shape.
 *
 * @param[in,out] _lower  the pass.
 * @param[in]     _node   the REPEAT node.
 * @return 1 on success; 0 on failure, reported.
 */
static int
d_parsegen_lower_internal_repeat(
    struct dj_parsegen_internal_lower* _lower,
    int32_t                            _node
)
{
    const uint32_t minimum = (uint32_t)_lower->in->nodes[_node].a;
    const uint32_t maximum = (uint32_t)_lower->in->nodes[_node].b;
    uint32_t       begin   = 0u;
    uint32_t       end     = 0u;

    // a bound past the cap fails the pass
    if ( (minimum > _lower->max_count)                                 ||
         ( (maximum != D_PARSEGEN_UNBOUNDED) &&
           (maximum > _lower->max_count) )                             )
    {
        return d_parsegen_lower_internal_fail(
                   _lower,
                   (int)D_PARSEGEN_DIAG_PASS_TOO_LARGE,
                   _node,
                   "a repetition's bound is above the pass's cap");
    }

    // a repetition of at most zero matches the empty string
    if (maximum == 0u)
    {
        return 1;
    }

    // an exact count is that many copies, in place
    if (minimum == maximum)
    {
        if (!d_parsegen_lower_internal_child_range(_lower,
                                                   _node,
                                                   &begin,
                                                   &end))
        {
            return 0;
        }

        const int ok = d_parsegen_lower_internal_repeat_range(_lower,
                                                              begin,
                                                              end,
                                                              minimum - 1u);

        return ok;
    }

    // none or one is an `opt` helper
    if ( (minimum == 0u) &&
         (maximum == 1u) )
    {
        return d_parsegen_lower_internal_push_helper(_lower,
                                                     "opt",
                                                     _node);
    }

    // an unbounded repetition is a `rep` helper
    if (maximum == D_PARSEGEN_UNBOUNDED)
    {
        return d_parsegen_lower_internal_push_helper(_lower,
                                                     "rep",
                                                     _node);
    }

    return d_parsegen_lower_internal_push_helper(
               _lower,
               ((maximum - minimum) <= _lower->expand) ? "rng" : "chn",
               _node);
}

/**
 * @brief Lowers a byte terminal in place: a literal's terminals, a class that
 *        is one block as that block, and anything wider as a helper.
 *
 * @param[in,out] _lower  the pass.
 * @param[in]     _node   the CLASS, LITERAL or ANY node.
 * @return 1 on success; 0 on failure, reported.
 */
static int
d_parsegen_lower_internal_bytes(
    struct dj_parsegen_internal_lower* _lower,
    int32_t                            _node
)
{
    // a byte terminal has no place in a grammar over tokens
    if (_lower->tokens)
    {
        return d_parsegen_lower_internal_fail(
                   _lower,
                   (int)D_PARSEGEN_DIAG_PASS_UNSUPPORTED,
                   _node,
                   "a byte terminal in a grammar over tokens");
    }

    const struct dj_parsegen_node* const node = &_lower->in->nodes[_node];

    // a literal is its bytes' blocks, in order
    if (node->kind == (uint16_t)D_PARSEGEN_NODE_LITERAL)
    {
        const char* const text = d_parse_pool_string(&_lower->in->pool,
                                                     (uint32_t)node->a);

        // each byte's block, as a terminal
        for (const char* at = text; *at != '\0'; at++)
        {
            if (!d_parsegen_lower_internal_push(
                     _lower,
                     _lower->map[(unsigned char)*at]))
            {
                return 0;
            }
        }

        return 1;
    }

    // any byte is a helper of every block
    if (node->kind == (uint16_t)D_PARSEGEN_NODE_ANY)
    {
        return d_parsegen_lower_internal_push_helper(_lower,
                                                     "any",
                                                     _node);
    }

    const struct dj_parse_charset* const set   =
        (const struct dj_parse_charset*)
        d_parse_pool_data(&_lower->in->pool,
                          (uint32_t)node->a);
    uint32_t                             block = D_PARSEGEN_LOWER_NO_TERMINAL;
    int                                  wide  = 0;

    // a class's blocks: one is its terminal, more a helper
    for (uint32_t value = 0u;
         ( (set != NULL) &&
           (value < 256u) );
         value++)
    {
        // a byte outside the class adds nothing
        if (!d_parse_charset_test(set,
                                  (unsigned char)value))
        {
            continue;
        }

        wide  |= ( (block != D_PARSEGEN_LOWER_NO_TERMINAL) &&
                   (block != _lower->map[value]) );
        block  = _lower->map[value];
    }

    // a class with no byte at all matches nothing
    if (block == D_PARSEGEN_LOWER_NO_TERMINAL)
    {
        return d_parsegen_lower_internal_fail(
                   _lower,
                   (int)D_PARSEGEN_DIAG_PASS_UNSUPPORTED,
                   _node,
                   "a class matches no byte at all");
    }

    return wide ? d_parsegen_lower_internal_push_helper(_lower,
                                                        "cls",
                                                        _node)
                : d_parsegen_lower_internal_push(_lower,
                                                 block);
}

/**
 * @brief Lowers an expression in a production's position, pushing its symbols.
 *
 * @param[in,out] _lower  the pass.
 * @param[in]     _node   the source node.
 * @return 1 on success; 0 on failure, reported.
 */
static int
d_parsegen_lower_internal_items(
    struct dj_parsegen_internal_lower* _lower,
    int32_t                            _node
)
{
    const struct dj_parsegen_node* const node = d_parsegen_node_at(_lower->in,
                                                                   _node);

    // a node not in the grammar contributes nothing
    if (!node)
    {
        return d_parsegen_lower_internal_fail(
                   _lower,
                   (int)D_PARSEGEN_DIAG_PASS_UNSUPPORTED,
                   _node,
                   "an expression is not a node");
    }

    // the items of a node, by kind
    switch ((enum dj_parsegen_node_kind)node->kind)
    {
        case D_PARSEGEN_NODE_EMPTY:
            return 1;

        case D_PARSEGEN_NODE_TOKEN:
            return d_parsegen_lower_internal_push(_lower,
                                                  (uint32_t)node->a);

        case D_PARSEGEN_NODE_CLASS:
        case D_PARSEGEN_NODE_LITERAL:
        case D_PARSEGEN_NODE_ANY:
            return d_parsegen_lower_internal_bytes(_lower,
                                                   _node);

        case D_PARSEGEN_NODE_REF:
        {
            const char* const name = d_parse_pool_string(&_lower->in->pool,
                                                         (uint32_t)node->a);
            const int32_t     rule = d_parsegen_rule_index(_lower->out,
                                                           name);

            return (rule >= 0)
                   ? d_parsegen_lower_internal_push(
                         _lower,
                         _lower->out->rules[rule].name |
                         D_INTERNAL_LOWER_NONTERMINAL)
                   : d_parsegen_lower_internal_fail(
                         _lower,
                         (int)D_PARSEGEN_DIAG_PASS_UNRESOLVED,
                         _node,
                         "a reference names no rule");
        }

        case D_PARSEGEN_NODE_SEQUENCE:
            // a sequence's members, in order
            for (int32_t cursor = node->child;
                 cursor != D_PARSEGEN_NO_NODE;
                 cursor = _lower->in->nodes[cursor].next)
            {
                if (!d_parsegen_lower_internal_items(_lower,
                                                     cursor))
                {
                    return 0;
                }
            }

            return 1;

        case D_PARSEGEN_NODE_UNORDERED_CHOICE:
            return d_parsegen_lower_internal_push_helper(_lower,
                                                         "grp",
                                                         _node);

        case D_PARSEGEN_NODE_HANDLE:
            return d_parsegen_lower_internal_push_helper(_lower,
                                                         "hnd",
                                                         _node);

        case D_PARSEGEN_NODE_CAPTURE:
            return d_parsegen_lower_internal_push_helper(_lower,
                                                         "cap",
                                                         _node);

        case D_PARSEGEN_NODE_REPEAT:
            return d_parsegen_lower_internal_repeat(_lower,
                                                    _node);

        default:
            return d_parsegen_lower_internal_fail(
                       _lower,
                       (int)D_PARSEGEN_DIAG_PASS_UNSUPPORTED,
                       _node,
                       "ordered choice, predicates and actions have no "
                       "meaning in BNF");
    }
}

/**
 * @brief Refines the byte partition by one set: every block splits into its
 *        part inside the set and its part outside.
 *
 * @param[in,out] _block  the block of each byte, renumbered by this call.
 * @param[in,out] _count  in, the number of blocks; out, the number afterwards.
 * @param[in]     _in     for each byte, whether it is in the set.
 */
static void
d_parsegen_lower_internal_note_set(
    uint16_t*      _block,
    uint32_t*      _count,
    const uint8_t* _in
)
{
    uint16_t remap[512] = {0};
    uint32_t count      = 0u;

    // no block remapped yet
    for (uint32_t index = 0u; index < 512u; index++)
    {
        remap[index] = 0xFFFFu;
    }

    // new blocks are numbered by their lowest byte, which keeps the numbering
    // the same whatever order the sets arrive in
    for (uint32_t value = 0u; value < 256u; value++)
    {
        const uint32_t key = ((uint32_t)_block[value] * 2u) +
                             (_in[value] ? 1u : 0u);

        // a block and membership seen first takes the next number
        if (remap[key] == 0xFFFFu)
        {
            remap[key] = (uint16_t)count++;
        }

        _block[value] = remap[key];
    }

    *_count = count;

    return;
}

/**
 * @brief Partitions the bytes into the coarsest blocks every class and literal
 *        of the source is a union of, and declares a terminal for each block in
 *        use.
 *
 * @param[in,out] _lower  the pass.
 * @return 1 on success; 0 on failure, reported.
 */
static int
d_parsegen_lower_internal_partition(
    struct dj_parsegen_internal_lower* _lower
)
{
    uint16_t block[256] = {0};
    uint8_t  in[256]    = {0};
    uint8_t  used[256]  = {0};
    uint32_t count      = 1u;

    memset(block,
           0,
           sizeof(block));
    memset(used,
           0,
           sizeof(used));

    // each byte node splits the blocks it touches
    for (uint32_t index = 0u; index < _lower->in->node_count; index++)
    {
        const struct dj_parsegen_node* const node = &_lower->in->nodes[index];
        const char* text = (node->kind == (uint16_t)D_PARSEGEN_NODE_LITERAL)
                           ? d_parse_pool_string(&_lower->in->pool,
                                                 (uint32_t)node->a)
                           : "";

        // any byte touches every byte
        if (node->kind == (uint16_t)D_PARSEGEN_NODE_ANY)
        {
            memset(used,
                   1,
                   sizeof(used));
        }

        // a class splits the blocks by its bytes
        if (node->kind == (uint16_t)D_PARSEGEN_NODE_CLASS)
        {
            const struct dj_parse_charset* const set =
                (const struct dj_parse_charset*)
                d_parse_pool_data(&_lower->in->pool,
                                  (uint32_t)node->a);

            // each byte, in the class or not
            for (uint32_t value = 0u; value < 256u; value++)
            {
                in[value]    = ( (set != NULL) &&
                                 (d_parse_charset_test(set,
                                                       (unsigned char)value)) );
                used[value] |= in[value];
            }

            d_parsegen_lower_internal_note_set(block,
                                               &count,
                                               in);
        }

        // each character of a literal is a block of its own
        for (; *text != '\0'; text++)
        {
            memset(in,
                   0,
                   sizeof(in));
            in[(unsigned char)*text]   = 1u;
            used[(unsigned char)*text] = 1u;

            d_parsegen_lower_internal_note_set(block,
                                               &count,
                                               in);
        }
    }

    return d_parsegen_lower_internal_name_blocks(_lower,
                                                 block,
                                                 used);
}

/**
 * @brief Declares a terminal for each block of bytes some class uses, named by
 *        the class the block is, and stores the map from bytes to terminals.
 *
 * @param[in,out] _lower  the pass.
 * @param[in]     _block  the block of each byte, numbered by lowest byte.
 * @param[in]     _used   for each byte, whether any class or literal uses it.
 * @return 1 on success; 0 on failure, reported.
 */
static int
d_parsegen_lower_internal_name_blocks(
    struct dj_parsegen_internal_lower* _lower,
    const uint16_t*                    _block,
    const uint8_t*                     _used
)
{
    uint16_t terminal[256] = {0};
    uint8_t  bytes[512]    = {0};
    char     name[96]      = {0};

    // no block has a terminal yet
    for (uint32_t index = 0u; index < 256u; index++)
    {
        terminal[index] = (uint16_t)D_PARSEGEN_LOWER_NO_TERMINAL;
    }

    // each used byte's terminal: its block's, declared once
    for (uint32_t value = 0u; value < 256u; value++)
    {
        const uint16_t block = _block[value];

        // a block's terminal is declared at its lowest byte, so in order
        if ( (!_used[value])                                          ||
             (terminal[block] != D_PARSEGEN_LOWER_NO_TERMINAL)        )
        {
            _lower->map[value] = _used[value]
                                 ? terminal[block]
                                 : (uint16_t)D_PARSEGEN_LOWER_NO_TERMINAL;
            continue;
        }

        struct dj_parse_charset set = {0};

        d_parse_charset_clear(&set);

        // the block's bytes, as a class for its name
        for (uint32_t other = value; other < 256u; other++)
        {
            if (_block[other] == block)
            {
                d_parse_charset_add(&set,
                                    (unsigned char)other);
            }
        }

        (void)d_parse_charset_render(&set,
                                     name,
                                     sizeof(name));

        const int32_t id = d_parsegen_terminal_declare(_lower->out,
                                                       name);

        // a terminal that could not be declared fails the pass
        if (id < 0)
        {
            return d_parsegen_lower_internal_fail(
                       _lower,
                       (int)D_PARSEGEN_DIAG_PASS_NO_STORAGE,
                       D_PARSEGEN_NO_NODE,
                       "a terminal could not be declared");
        }

        terminal[block]    = (uint16_t)id;
        _lower->map[value] = (uint16_t)id;
    }

    // the map is carried as 256 little-endian 16-bit entries
    for (uint32_t value = 0u; value < 256u; value++)
    {
        bytes[(value * 2u)]      = (uint8_t)(_lower->map[value] & 0xFFu);
        bytes[(value * 2u) + 1u] = (uint8_t)(_lower->map[value] >> 8);
    }

    _lower->out->bytemap = d_parse_pool_intern(&_lower->out->pool,
                                               bytes,
                                               (uint32_t)sizeof(bytes));

    return (_lower->out->bytemap != D_PARSE_POOL_NONE)
           ? 1
           : d_parsegen_lower_internal_fail(
                 _lower,
                 (int)D_PARSEGEN_DIAG_PASS_NO_STORAGE,
                 D_PARSEGEN_NO_NODE,
                 "the byte map could not be stored");
}

/**
 * @brief Gives the output grammar the source's terminals or byte blocks,
 *        sources, and declared conflicts, so ids and provenance mean the same
 *        on both sides.
 *
 * @param[in,out] _lower  the pass.
 * @return 1 on success; 0 on failure, reported.
 */
static int
d_parsegen_lower_internal_tables(
    struct dj_parsegen_internal_lower* _lower
)
{
    const struct dj_parsegen_grammar* const in = _lower->in;

    // each source, carried over
    for (uint32_t id = 1u; id <= in->source_count; id++)
    {
        if (d_parsegen_grammar_source(_lower->out,
                                      d_parsegen_source_name(in,
                                                             id),
                                      d_parsegen_source_priority(in,
                                                                 id)) !=
            (int32_t)id)
        {
            return d_parsegen_lower_internal_fail(
                       _lower,
                       (int)D_PARSEGEN_DIAG_PASS_NO_STORAGE,
                       D_PARSEGEN_NO_NODE,
                       "a source could not be copied");
        }
    }

    // each declared conflict, carried over
    for (uint32_t index = 0u; index < in->expect_count; index++)
    {
        const struct dj_parsegen_expect* const record = &in->expects[index];

        _lower->out->source = record->source;

        if (d_parsegen_grammar_expect(
                _lower->out,
                d_parse_pool_string(&in->pool,
                                    record->first),
                (record->second != D_PARSE_POOL_NONE)
                ? d_parse_pool_string(&in->pool,
                                      record->second)
                : NULL,
                d_parse_pool_string(&in->pool,
                                    record->terminal)) != 0)
        {
            return d_parsegen_lower_internal_fail(
                       _lower,
                       (int)D_PARSEGEN_DIAG_PASS_NO_STORAGE,
                       D_PARSEGEN_NO_NODE,
                       "a declaration could not be copied");
        }
    }

    // a grammar over bytes declares its terminals from the blocks
    if (!_lower->tokens)
    {
        return d_parsegen_lower_internal_partition(_lower);
    }

    // a grammar over tokens carries its terminals over
    for (uint32_t id = 0u; id < in->terminal_count; id++)
    {
        if (d_parsegen_terminal_declare(_lower->out,
                                        d_parsegen_terminal_name(in,
                                                                 id)) !=
            (int32_t)id)
        {
            return d_parsegen_lower_internal_fail(
                       _lower,
                       (int)D_PARSEGEN_DIAG_PASS_NO_STORAGE,
                       D_PARSEGEN_NO_NODE,
                       "a terminal could not be copied");
        }
    }

    return 1;
}

/**
 * @brief Declares every source rule in the output, in the source's order, then
 *        lowers each one's body.
 *
 * @note Declared first and lowered second, so a reference finds its rule
 *       however the two are ordered, and the rendering lists the source's rules
 *       before any helper.
 *
 * @param[in,out] _lower  the pass.
 * @return 1 on success; 0 on failure, reported.
 */
static int
d_parsegen_lower_internal_rules(
    struct dj_parsegen_internal_lower* _lower
)
{
    const struct dj_parsegen_grammar* const in = _lower->in;

    // every rule declared first, so a reference finds its rule
    for (uint32_t index = 0u; index < in->rule_count; index++)
    {
        const struct dj_parsegen_rule* const rule = &in->rules[index];

        // a rule only ever extended has no body to lower
        if ((rule->flags & D_PARSEGEN_RULE_PENDING) != 0u)
        {
            return d_parsegen_lower_internal_fail(
                       _lower,
                       (int)D_PARSEGEN_DIAG_PASS_PENDING,
                       rule->body,
                       "a rule is extended, but no source defines it");
        }

        d_parsegen_grammar_at(_lower->out,
                              rule->offset,
                              rule->length);
        _lower->out->source = rule->source;

        const int32_t placeholder = d_parsegen_empty(_lower->out);

        if ( (placeholder == D_PARSEGEN_NO_NODE)                         ||
             (d_parsegen_rule_add(_lower->out,
                                  d_parsegen_rule_name(in,
                                                       index),
                                  placeholder,
                                  rule->flags) != 0)                     )
        {
            return d_parsegen_lower_internal_fail(
                       _lower,
                       (int)D_PARSEGEN_DIAG_PASS_NO_STORAGE,
                       rule->body,
                       "a rule could not be declared");
        }
    }

    // then every rule's alternatives, while the pass is good
    for (uint32_t index = 0u;
         ( (index < in->rule_count) &&
           (_lower->ok) );
         index++)
    {
        const uint32_t mark = _lower->prod_count;

        if ( (!d_parsegen_lower_internal_alternatives(
                   _lower,
                   in->rules[index].body,
                   D_PARSEGEN_NO_HANDLE,
                   in->rules[index].body))             ||
             (!d_parsegen_lower_internal_body(_lower,
                                              index,
                                              mark))   )
        {
            return 0;
        }
    }

    return _lower->ok;
}

/**
 * @brief The pass, once its working state is set up.
 *
 * @param[in,out] _lower  the pass.
 * @return 1 on success; 0 on failure, reported.
 */
static int
d_parsegen_lower_internal_run(
    struct dj_parsegen_internal_lower* _lower
)
{
    d_parsegen_grammar_reset(_lower->out);

    // a grammar with a terminal table, or a token, is over tokens
    _lower->tokens = (_lower->in->terminal_count > 0u) ? 1 : 0;

    // any token makes the grammar one over tokens
    for (uint32_t index = 0u; index < _lower->in->node_count; index++)
    {
        if (_lower->in->nodes[index].kind ==
            (uint16_t)D_PARSEGEN_NODE_TOKEN)
        {
            _lower->tokens = 1;
        }
    }

    // the tables, then the rules
    if ( (!d_parsegen_lower_internal_tables(_lower))  ||
         (!d_parsegen_lower_internal_rules(_lower))   )
    {
        return 0;
    }

    _lower->out->start  = _lower->in->start;
    _lower->out->source = 0u;

    // the lowered grammar's references, bound
    if (d_parsegen_grammar_resolve(_lower->out,
                                   _lower->diag) != 0)
    {
        return d_parsegen_lower_internal_fail(
                   _lower,
                   (int)D_PARSEGEN_DIAG_PASS_UNRESOLVED,
                   D_PARSEGEN_NO_NODE,
                   "the lowered grammar did not resolve");
    }

    _lower->out->flags |= (uint8_t)D_PARSEGEN_GRAMMAR_LOWERED;

    return 1;
}

/**
 * @brief Takes the options' limits and runs the pass, its working storage
 *        freed before it returns.
 *
 * @param[in]     _in       the grammar to lower.
 * @param[in,out] _out      the grammar the lowered rules go into.
 * @param[in]     _options  the limits; may be NULL for the defaults.
 * @param[in,out] _diag     the sink.
 * @return 0 when the grammar lowered; -1 when the pass failed.
 */
static int
d_parsegen_lower_internal_start(
    const struct dj_parsegen_grammar*       _in,
    struct dj_parsegen_grammar*             _out,
    const struct dj_parsegen_lower_options* _options,
    struct dj_parse_diag_sink*              _diag
)
{
    struct dj_parsegen_internal_lower lower = {0};

    memset(&lower,
           0,
           sizeof(lower));

    lower.in        = _in;
    lower.out       = _out;
    lower.diag      = _diag;
    lower.ok        = 1;
    lower.expand    = ( (_options != NULL) &&
                        (_options->expand > 0u) )
                      ? _options->expand
                      : (uint32_t)D_PARSEGEN_LOWER_EXPAND;
    lower.max_count = ( (_options != NULL) &&
                        (_options->max_count > 0u) )
                      ? _options->max_count
                      : (uint32_t)D_PARSEGEN_LOWER_MAX_COUNT;
    lower.max_rules = (_options != NULL) ? _options->max_rules : 0u;

    const int ok = ( (d_parsegen_lower_internal_run(&lower)) &&
                     (lower.ok) );

    free(lower.syms);
    free(lower.prods);
    free(lower.helper_hash);
    free(lower.helper_name);

    return ok ? 0 : -1;
}

#else

/**
 * @brief Reports that this build cannot lower: without the grammar's heap
 *        the pass has no working storage.
 *
 * @param[in]     _in       the grammar to lower.
 * @param[in]     _out      the grammar the lowered rules go into.
 * @param[in]     _options  the limits; may be NULL for the defaults.
 * @param[in,out] _diag     the sink.
 * @return -1, D_PARSEGEN_DIAG_PASS_NO_STORAGE reported.
 */
static int
d_parsegen_lower_internal_start(
    const struct dj_parsegen_grammar*       _in,
    struct dj_parsegen_grammar*             _out,
    const struct dj_parsegen_lower_options* _options,
    struct dj_parse_diag_sink*              _diag
)
{
    (void)_in;
    (void)_out;
    (void)_options;

    (void)d_parse_diag_emit(_diag,
                            (int)D_PARSE_SEVERITY_ERROR,
                            (uint16_t)D_PARSEGEN_DIAG_DOMAIN_PASS,
                            (uint16_t)D_PARSEGEN_DIAG_PASS_NO_STORAGE,
                            d_parse_span_unknown(),
                            "lowering needs a heap, and this build has none");

    return -1;
}

#endif  // D_INTERNAL_PARSEGEN_GRAMMAR_HEAP

/*
d_parsegen_lower
  Takes the options' limits, then runs the pass over the rules with its two
stacks, the symbols of the production being built and the productions of the
rule; helpers it makes are found again by their expression hash, so one
construct used twice makes one helper. A build with no heap reports that it
cannot lower.
*/
int
d_parsegen_lower(
    const struct dj_parsegen_grammar*       _in,
    struct dj_parsegen_grammar*             _out,
    const struct dj_parsegen_lower_options* _options,
    struct dj_parse_diag_sink*              _diag
)
{
    if ( (!_in)                                            ||
         (!_out)                                           ||
         ((const struct dj_parsegen_grammar*)_out == _in)  )
    {
        return -1;
    }

    // lowered, where the build has the heap to lower with
    return d_parsegen_lower_internal_start(_in,
                                           _out,
                                           _options,
                                           _diag);
}

/*
d_parsegen_bnf_production
  A rule's body is one alternative, or an unordered choice whose children are
its productions, so the production of an index is the choice's child of that
index.
*/
int32_t
d_parsegen_bnf_production(
    const struct dj_parsegen_grammar* _lowered,
    uint32_t                          _rule,
    uint32_t                          _index
)
{
    const struct dj_parsegen_rule* const rule = d_parsegen_rule_at(_lowered,
                                                                   _rule);
    const struct dj_parsegen_node* const body =
        (rule != NULL) ? d_parsegen_node_at(_lowered,
                                            rule->body) : NULL;

    // a rule with no body has no production
    if (!body)
    {
        return D_PARSEGEN_NO_NODE;
    }

    // a body that is no choice is the rule's one production
    if (body->kind != (uint16_t)D_PARSEGEN_NODE_UNORDERED_CHOICE)
    {
        return (_index == 0u) ? rule->body : D_PARSEGEN_NO_NODE;
    }

    int32_t cursor = body->child;

    // the choice's member of the index
    for (uint32_t step = 0u;
         ( (step < _index) &&
           (cursor != D_PARSEGEN_NO_NODE) );
         step++)
    {
        cursor = _lowered->nodes[cursor].next;
    }

    return cursor;
}

/*
d_parsegen_bnf_symbols
  A production is EMPTY, one REF or TOKEN, or a sequence of them; the symbols
are copied out in order, up to `_capacity`, and counted past it.
*/
uint32_t
d_parsegen_bnf_symbols(
    const struct dj_parsegen_grammar* _lowered,
    int32_t                           _production,
    int32_t*                          _out,
    uint32_t                          _capacity
)
{
    const struct dj_parsegen_node* const production =
        d_parsegen_node_at(_lowered,
                           _production);
    const struct dj_parsegen_node* const body =
        (production != NULL) ? d_parsegen_node_at(_lowered,
                                                  production->child)
                             : NULL;
    uint32_t count = 0u;

    if ( (!body)                                            ||
         (body->kind == (uint16_t)D_PARSEGEN_NODE_EMPTY)    )
    {
        return 0u;
    }

    // a production that is no sequence is one symbol, or none
    if (body->kind != (uint16_t)D_PARSEGEN_NODE_SEQUENCE)
    {
        if ( (_out != NULL) &&
             (_capacity > 0u) )
        {
            _out[0] = production->child;
        }

        return 1u;
    }

    // each symbol of the sequence
    for (int32_t cursor = body->child;
         cursor != D_PARSEGEN_NO_NODE;
         cursor = _lowered->nodes[cursor].next)
    {
        if ( (_out != NULL) &&
             (count < _capacity) )
        {
            _out[count] = cursor;
        }

        count++;
    }

    return count;
}

// dj_parsegen_internal_bnf_writer
//   struct: a bounded append cursor that keeps counting once its buffer is
// full, so a renderer reports the size it needed.
struct dj_parsegen_internal_bnf_writer
{
    char*  out;
    size_t size;
    size_t needed;
};

/**
 * @brief Appends text to a bounded writer.
 *
 * @param[in,out] _writer  the writer.
 * @param[in]     _text    the text.
 */
static void
d_parsegen_bnf_internal_put(
    struct dj_parsegen_internal_bnf_writer* _writer,
    const char*                             _text
)
{
    const int room    = ( (_writer->out != NULL) &&
                          (_writer->needed < _writer->size) );
    const int written = snprintf(room ? (_writer->out + _writer->needed)
                                      : NULL,
                                 room ? (_writer->size - _writer->needed)
                                      : 0u,
                                 "%s",
                                 _text);

    _writer->needed += (written > 0) ? (size_t)written : 0u;

    return;
}

/**
 * @brief Writes a production's canonical text: `lhs = s1 s2 ...`, or `lhs =
 *        ()`.
 *
 * @param[in]     _lowered     the lowered grammar.
 * @param[in]     _rule        the production's rule.
 * @param[in]     _production  its handle node.
 * @param[in,out] _writer      the writer.
 */
static void
d_parsegen_bnf_internal_text(
    const struct dj_parsegen_grammar*       _lowered,
    uint32_t                                _rule,
    int32_t                                 _production,
    struct dj_parsegen_internal_bnf_writer* _writer
)
{
    const struct dj_parsegen_node* const production =
        d_parsegen_node_at(_lowered,
                           _production);
    const struct dj_parsegen_node* const body       =
        (production != NULL) ? d_parsegen_node_at(_lowered,
                                                  production->child)
                             : NULL;

    d_parsegen_bnf_internal_put(_writer,
                                d_parsegen_rule_name(_lowered,
                                                     _rule));
    d_parsegen_bnf_internal_put(_writer,
                                " =");

    if ( (!body)                                            ||
         (body->kind == (uint16_t)D_PARSEGEN_NODE_EMPTY)    )
    {
        d_parsegen_bnf_internal_put(_writer,
                                    " ()");

        return;
    }

    int32_t cursor = (body->kind == (uint16_t)D_PARSEGEN_NODE_SEQUENCE)
                     ? body->child
                     : production->child;

    // each symbol, a token in backquotes and a reference by name
    while (cursor != D_PARSEGEN_NO_NODE)
    {
        const struct dj_parsegen_node* const symbol =
            &_lowered->nodes[cursor];

        d_parsegen_bnf_internal_put(_writer,
                                    " ");

        if (symbol->kind == (uint16_t)D_PARSEGEN_NODE_TOKEN)
        {
            d_parsegen_bnf_internal_put(_writer,
                                        "`");
            d_parsegen_bnf_internal_put(
                _writer,
                d_parsegen_terminal_name(_lowered,
                                         (uint32_t)symbol->a));
            d_parsegen_bnf_internal_put(_writer,
                                        "`");
        }
        else
        {
            d_parsegen_bnf_internal_put(
                _writer,
                d_parse_pool_string(&_lowered->pool,
                                    (uint32_t)symbol->a));
        }

        cursor = (body->kind == (uint16_t)D_PARSEGEN_NODE_SEQUENCE)
                 ? symbol->next
                 : D_PARSEGEN_NO_NODE;
    }

    return;
}

/*
d_parsegen_bnf_production_text
  Writes through a writer that counts what it would write past `_size`, as every
rendering here does.
*/
size_t
d_parsegen_bnf_production_text(
    const struct dj_parsegen_grammar* _lowered,
    uint32_t                          _rule,
    int32_t                           _production,
    char*                             _out,
    size_t                            _size
)
{
    struct dj_parsegen_internal_bnf_writer writer = {0};

    writer.out    = _out;
    writer.size   = _size;
    writer.needed = 0u;

    if ( (_out != NULL) &&
         (_size > 0u)   )
    {
        _out[0] = '\0';
    }

    if (_lowered != NULL)
    {
        d_parsegen_bnf_internal_text(_lowered,
                                     _rule,
                                     _production,
                                     &writer);
    }

    return writer.needed;
}

/**
 * @brief Writes a production's annotations: its handle, or a capture's tag, and
 *        the node, span and source it came from.
 *
 * @param[in]     _lowered     the lowered grammar.
 * @param[in]     _source      the grammar it was lowered from; may be NULL.
 * @param[in]     _rule        the production's rule.
 * @param[in]     _production  its handle node.
 * @param[in,out] _writer      the writer.
 */
static void
d_parsegen_bnf_internal_origin(
    const struct dj_parsegen_grammar*       _lowered,
    const struct dj_parsegen_grammar*       _source,
    uint32_t                                _rule,
    int32_t                                 _production,
    struct dj_parsegen_internal_bnf_writer* _writer
)
{
    const struct dj_parsegen_node* const node      =
        &_lowered->nodes[_production];
    const struct dj_parsegen_node_info*  kind      = NULL;
    char                                 text[160] = {0};

    // a production with a handle shows it: # for a capture's, @ otherwise
    if ((uint32_t)node->a != D_PARSEGEN_NO_HANDLE)
    {
        (void)snprintf(text,
                       sizeof(text),
                       ((_lowered->rules[_rule].flags &
                         D_PARSEGEN_RULE_CAPTURE) != 0u)
                       ? "  #%lu"
                       : "  @%lu",
                       (unsigned long)(uint32_t)node->a);
        d_parsegen_bnf_internal_put(_writer,
                                    text);
    }

    // with the source grammar, the kind of node the production came from
    if (_source != NULL)
    {
        const struct dj_parsegen_node* const origin =
            d_parsegen_node_at(_source,
                               node->b);

        kind = (origin != NULL) ? d_parsegen_kind_info((int)origin->kind)
                                : NULL;
    }

    (void)snprintf(text,
                   sizeof(text),
                   "  <- %s %ld at %lu+%lu",
                   (kind != NULL) ? kind->name : "node",
                   (long)node->b,
                   (unsigned long)node->offset,
                   (unsigned long)node->length);
    d_parsegen_bnf_internal_put(_writer,
                                text);

    // a source other than the grammar's own is named
    if (node->source != 0u)
    {
        d_parsegen_bnf_internal_put(_writer,
                                    " in ");
        d_parsegen_bnf_internal_put(_writer,
                                    d_parsegen_source_name(_lowered,
                                                           node->source));
    }

    return;
}

/*
d_parsegen_bnf_render
  Each rule's productions in order, one line each, through the counting writer.
*/
size_t
d_parsegen_bnf_render(
    const struct dj_parsegen_grammar* _lowered,
    const struct dj_parsegen_grammar* _source,
    char*                             _out,
    size_t                            _size
)
{
    struct dj_parsegen_internal_bnf_writer writer = {0};

    writer.out    = _out;
    writer.size   = _size;
    writer.needed = 0u;

    if ( (_out != NULL) &&
         (_size > 0u)   )
    {
        _out[0] = '\0';
    }

    // no grammar renders nothing
    if (!_lowered)
    {
        return 0u;
    }

    // each rule's productions, one a line
    for (uint32_t rule = 0u; rule < _lowered->rule_count; rule++)
    {
        // the rule's productions until there are no more
        for (uint32_t index = 0u; ; index++)
        {
            const int32_t production = d_parsegen_bnf_production(_lowered,
                                                                 rule,
                                                                 index);

            if (production == D_PARSEGEN_NO_NODE)
            {
                break;
            }

            d_parsegen_bnf_internal_text(_lowered,
                                         rule,
                                         production,
                                         &writer);
            d_parsegen_bnf_internal_put(&writer,
                                        " ;");
            d_parsegen_bnf_internal_origin(_lowered,
                                           _source,
                                           rule,
                                           production,
                                           &writer);
            d_parsegen_bnf_internal_put(&writer,
                                        "\n");
        }
    }

    return writer.needed;
}

/**
 * @brief The pass's operations-table entry.
 *
 * @param[in]     _ctx   a dj_parsegen_lower_options, or NULL.
 * @param[in]     _in    the grammar to read.
 * @param[out]    _out   the grammar to build into.
 * @param[in,out] _diag  the sink.
 * @return What d_parsegen_lower returns.
 */
static int
d_parsegen_lower_internal_apply(
    void*                             _ctx,
    const struct dj_parsegen_grammar* _in,
    struct dj_parsegen_grammar*       _out,
    struct dj_parse_diag_sink*        _diag
)
{
    return d_parsegen_lower(_in,
                            _out,
                            (const struct dj_parsegen_lower_options*)_ctx,
                            _diag);
}

// dj_parsegen_lower_ops
//   constant: the lowering pass's operations table.
const struct dj_parsegen_pass_ops dj_parsegen_lower_ops =
{
    (uint32_t)sizeof(struct dj_parsegen_pass_ops),
    d_parsegen_lower_internal_apply
};

/*
d_parsegen_lower_stage
  A stage record filled field by field: name, summary, kind, what it provides
and rejects, and its operations table.
*/
struct dj_parsegen_stage
d_parsegen_lower_stage(void)
{
    struct dj_parsegen_stage stage = {0};

    memset(&stage,
           0,
           sizeof(stage));

    stage.name     = "lower";
    stage.summary  = "EBNF to BNF normal form";
    stage.kind     = (uint32_t)D_PARSEGEN_STAGE_PASS;
    stage.provides = D_PARSEGEN_UNORDERED_CHOICE |
                     D_PARSEGEN_EMPTY_PRODUCTION |
                     D_PARSEGEN_TOKEN_STREAM;
    stage.rejects  = D_PARSEGEN_ORDERED_CHOICE      |
                     D_PARSEGEN_SYNTACTIC_PREDICATE |
                     D_PARSEGEN_HOST_ACTION;
    stage.table    = &dj_parsegen_lower_ops;
    stage.ctx      = NULL;

    return stage;
}
