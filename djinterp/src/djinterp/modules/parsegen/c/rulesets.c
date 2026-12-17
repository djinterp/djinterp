/*******************************************************************************
* djinterp [parsegen]                                                 rulesets.c
*
*   Definitions for the non-inline declarations in rulesets.h.
*
*
* path:      /src/djinterp/modules/parsegen/c/rulesets.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.11
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/parsegen/c/rulesets.h"  // corresponding header
// std
#include <string.h>  // memset
// djinterp
#include "../../../../../inc/djinterp/c/memory/arena.h"  // d_arena_allocate_array
#include "../../../../../inc/djinterp/modules/parsegen/c/analysis.h"  // the analysis domain's codes


// D_INTERNAL_RULESETS_SLACK
//   macro: rounds allowed beyond the variable count before the fixed point is
// declared not to have settled - a guard against a transfer function that is
// not monotone, which would otherwise hang.
#define D_INTERNAL_RULESETS_SLACK   8u

/**
 * @brief Adds what a terminal node can begin with to a set.
 *
 * @param[in]  _grammar  the grammar.
 * @param[in]  _sets     the sets, whose domain decides what a terminal is.
 * @param[in]  _node     the terminal node.
 * @param[out] _out      the set to add to.
 * @return 1 if the set changed; 0 otherwise.
 */
static int
d_parsegen_rulesets_internal_terminal(
    const struct dj_parsegen_grammar*   _grammar,
    const struct dj_parsegen_rule_sets* _sets,
    const struct dj_parsegen_node*      _node,
    struct dj_parsegen_termset*         _out
)
{
    int changed = 0;

    // a terminal's FIRST set holds the terminal it matches
    switch ((enum dj_parsegen_node_kind)_node->kind)
    {
        case D_PARSEGEN_NODE_TOKEN:
            changed = d_parsegen_termset_add(_out,
                                             (uint32_t)_node->a);
            break;

        case D_PARSEGEN_NODE_ANY:
            // any one terminal of the domain - never the end of the input
            for (uint32_t id = 0u; id < _sets->end; id++)
            {
                changed |= d_parsegen_termset_add(_out,
                                                  id);
            }
            break;

        case D_PARSEGEN_NODE_CLASS:
        {
            const struct dj_parse_charset* const set =
                (const struct dj_parse_charset*)
                d_parse_pool_data(&_grammar->pool,
                                  (uint32_t)_node->a);

            // a byte class: each byte in the class, where bytes are the
            // terminals
            for (uint32_t value = 0u;
                 ( (set != NULL) &&
                   (value < 256u) );
                 value++)
            {
                if ( (!_sets->tokens)                                 &&
                     (d_parse_charset_test(set,
                                           (unsigned char)value)) )
                {
                    changed |= d_parsegen_termset_add(_out,
                                                      value);
                }
            }
            break;
        }

        case D_PARSEGEN_NODE_LITERAL:
        {
            const char* const text = d_parse_pool_string(&_grammar->pool,
                                                         (uint32_t)_node->a);

            // a literal: its first byte, where bytes are the terminals
            if ( (!_sets->tokens)    &&
                 (text[0] != '\0')   )
            {
                changed = d_parsegen_termset_add(_out,
                                                 (unsigned char)text[0]);
            }

            break;
        }

        default:
            break;
    }

    return changed;
}

/**
 * @brief The FIRST round for a list: a sequence takes its members' sets while
 *        every member so far can match empty, and a choice takes them all.
 *
 * @param[in]     _grammar   the grammar.
 * @param[in]     _sets      the sets being filled.
 * @param[in]     _node      the sequence or choice.
 * @param[in,out] _out       its FIRST set.
 * @param[out]    _nullable  receives whether it can match empty.
 * @return 1 if the set grew; 0 otherwise.
 */
static int
d_parsegen_rulesets_internal_list(
    const struct dj_parsegen_grammar*   _grammar,
    const struct dj_parsegen_rule_sets* _sets,
    const struct dj_parsegen_node*      _node,
    struct dj_parsegen_termset*         _out,
    int*                                _nullable
)
{
    int     changed  = 0;
    int     nullable = 0;
    int32_t cursor   = _node->child;

    if ((enum dj_parsegen_node_kind)_node->kind == D_PARSEGEN_NODE_SEQUENCE)
    {
        nullable = 1;

        // absorb first sets while every member so far can match empty
        for (;
             ( (cursor != D_PARSEGEN_NO_NODE) &&
               (nullable) );
             cursor = _grammar->nodes[cursor].next)
        {
            changed |= d_parsegen_termset_unite(_out,
                                                &_sets->node_first[cursor]);
            nullable = _sets->node_nullable[cursor];
        }
    }
    else
    {
        // a choice takes every member's set
        for (;
             cursor != D_PARSEGEN_NO_NODE;
             cursor = _grammar->nodes[cursor].next)
        {
            changed  |= d_parsegen_termset_unite(_out,
                                                 &_sets->node_first[cursor]);
            nullable |= _sets->node_nullable[cursor];
        }
    }

    *_nullable = nullable;

    return changed;
}

/**
 * @brief One round of the FIRST fixed point over a single node.
 *
 * @note Sets only grow and nullability only turns on, so each round unites into
 *       what is there rather than recomputing it - the iteration is monotone by
 *       construction.
 *
 * @param[in]     _grammar  the grammar.
 * @param[in,out] _sets     the sets being filled.
 * @param[in]     _index    the node.
 * @return 1 if anything about the node changed; 0 otherwise.
 */
static int
d_parsegen_rulesets_internal_first(
    const struct dj_parsegen_grammar* _grammar,
    struct dj_parsegen_rule_sets*     _sets,
    uint32_t                          _index
)
{
    const struct dj_parsegen_node* const node     = &_grammar->nodes[_index];
    struct dj_parsegen_termset* const    out      = &_sets->node_first[_index];
    int                                  changed  = 0;
    int                                  nullable = 0;
    int32_t                              cursor   = node->child;

    // FIRST by kind: terminals, references, lists, repetition and wrappers
    switch ((enum dj_parsegen_node_kind)node->kind)
    {
        case D_PARSEGEN_NODE_EMPTY:
        case D_PARSEGEN_NODE_AND_PREDICATE:
        case D_PARSEGEN_NODE_NOT_PREDICATE:
            nullable = 1;
            break;

        case D_PARSEGEN_NODE_LITERAL:
            nullable = (d_parse_pool_string(&_grammar->pool,
                                            (uint32_t)node->a)[0] == '\0');
            changed  = d_parsegen_rulesets_internal_terminal(_grammar,
                                                             _sets,
                                                             node,
                                                             out);
            break;

        case D_PARSEGEN_NODE_REF:
            // a reference takes its rule's set
            if ( (node->b >= 0) &&
                 ((uint32_t)node->b < _sets->rule_count) )
            {
                changed  =
                    d_parsegen_termset_unite(out,
                                             &_sets->rule_first[node->b]);
                nullable = _sets->rule_nullable[node->b];
            }

            break;

        case D_PARSEGEN_NODE_SEQUENCE:
        case D_PARSEGEN_NODE_ORDERED_CHOICE:
        case D_PARSEGEN_NODE_UNORDERED_CHOICE:
            changed = d_parsegen_rulesets_internal_list(_grammar,
                                                        _sets,
                                                        node,
                                                        out,
                                                        &nullable);
            break;

        case D_PARSEGEN_NODE_REPEAT:
            if (cursor == D_PARSEGEN_NO_NODE)
            {
                break;
            }

            // at most zero repetitions matches the empty input and nothing
            // else, whatever the child can do
            if ((uint32_t)node->b > 0u)
            {
                changed = d_parsegen_termset_unite(out,
                                                   &_sets->node_first[cursor]);
            }

            nullable = ( ((uint32_t)node->a == 0u) ||
                         (_sets->node_nullable[cursor] != 0u) );
            break;

        case D_PARSEGEN_NODE_CAPTURE:
        case D_PARSEGEN_NODE_ACTION:
        case D_PARSEGEN_NODE_HANDLE:
            if (cursor == D_PARSEGEN_NO_NODE)
            {
                break;
            }

            changed  = d_parsegen_termset_unite(out,
                                                &_sets->node_first[cursor]);
            nullable = _sets->node_nullable[cursor];
            break;

        default:
            changed = d_parsegen_rulesets_internal_terminal(_grammar,
                                                            _sets,
                                                            node,
                                                            out);
            break;
    }

    // nullability only ever turns on
    if ( (nullable) &&
         (!_sets->node_nullable[_index]) )
    {
        _sets->node_nullable[_index] = 1u;
        changed                      = 1;
    }

    return changed;
}

/**
 * @brief Pushes what follows a sequence, and what follows each member within
 *        it, to its members.
 *
 * @note Right to left: what follows member i is the FIRST set of the members
 *       after it, and - while those can all match empty - what follows the
 *       sequence.
 *
 * @param[in]     _grammar  the grammar.
 * @param[in,out] _sets     the sets.
 * @param[in]     _index    the sequence node.
 * @param[in,out] _members  scratch, one entry per node.
 * @param[in,out] _carry    a scratch set of the domain's width.
 * @return 1 if any member's FOLLOW set grew; 0 otherwise.
 */
static int
d_parsegen_rulesets_internal_sequence(
    const struct dj_parsegen_grammar* _grammar,
    struct dj_parsegen_rule_sets*     _sets,
    uint32_t                          _index,
    int32_t*                          _members,
    struct dj_parsegen_termset*       _carry
)
{
    uint32_t count   = 0u;
    int      changed = 0;

    // the members, in order, onto the stack
    for (int32_t cursor = _grammar->nodes[_index].child;
         ( (cursor != D_PARSEGEN_NO_NODE) &&
           (count < _grammar->node_count) );
         cursor = _grammar->nodes[cursor].next)
    {
        _members[count++] = cursor;
    }

    (void)d_parsegen_termset_copy(_carry,
                                  &_sets->node_follow[_index]);

    // last member first: each member's FOLLOW is what comes after it
    while (count > 0u)
    {
        const int32_t member = _members[--count];

        changed |= d_parsegen_termset_unite(&_sets->node_follow[member],
                                            _carry);

        // what follows the member before this one
        if (!_sets->node_nullable[member])
        {
            d_parsegen_termset_clear(_carry);
        }

        (void)d_parsegen_termset_unite(_carry,
                                       &_sets->node_first[member]);
    }

    return changed;
}

/**
 * @brief One round of the FOLLOW fixed point over a single node: pushes what
 *        follows it to its children, or to the rule it refers to.
 *
 * @param[in]     _grammar  the grammar.
 * @param[in,out] _sets     the sets.
 * @param[in]     _index    the node.
 * @param[in,out] _members  scratch, one entry per node.
 * @param[in,out] _carry    a scratch set of the domain's width.
 * @return 1 if any set grew; 0 otherwise.
 */
static int
d_parsegen_rulesets_internal_follow(
    const struct dj_parsegen_grammar* _grammar,
    struct dj_parsegen_rule_sets*     _sets,
    uint32_t                          _index,
    int32_t*                          _members,
    struct dj_parsegen_termset*       _carry
)
{
    const struct dj_parsegen_node* const    node    =
        &_grammar->nodes[_index];
    const struct dj_parsegen_termset* const follow  =
        &_sets->node_follow[_index];
    int                                     changed = 0;

    // FOLLOW by kind: what follows a node passes to what it contains
    switch ((enum dj_parsegen_node_kind)node->kind)
    {
        case D_PARSEGEN_NODE_REF:
            // a reference passes its FOLLOW to its rule's
            if ( (node->b >= 0) &&
                 ((uint32_t)node->b < _sets->rule_count) )
            {
                changed = d_parsegen_termset_unite(&_sets->rule_follow[node->b],
                                                   follow);
            }

            break;

        case D_PARSEGEN_NODE_SEQUENCE:
            changed = d_parsegen_rulesets_internal_sequence(_grammar,
                                                            _sets,
                                                            _index,
                                                            _members,
                                                            _carry);
            break;

        case D_PARSEGEN_NODE_REPEAT:
            if (node->child == D_PARSEGEN_NO_NODE)
            {
                break;
            }

            changed = d_parsegen_termset_unite(&_sets->node_follow[node->child],
                                               follow);

            // a repetition that may run twice is followed by itself
            if ((uint32_t)node->b > 1u)
            {
                changed |= d_parsegen_termset_unite(
                               &_sets->node_follow[node->child],
                               &_sets->node_first[node->child]);
            }

            break;

        default:
            // every child of a choice, a capture, an action, a handle or a
            // predicate is followed by what follows its parent
            for (int32_t cursor = node->child;
                 cursor != D_PARSEGEN_NO_NODE;
                 cursor = _grammar->nodes[cursor].next)
            {
                changed |= d_parsegen_termset_unite(&_sets->node_follow[cursor],
                                                    follow);
            }
            break;
    }

    return changed;
}

/**
 * @brief Draws every array the sets need from an arena.
 *
 * @param[in]     _grammar  the grammar.
 * @param[in,out] _arena    the arena.
 * @param[in,out] _sets     the sets to bind; `width` is already set.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_parsegen_rulesets_internal_bind(
    const struct dj_parsegen_grammar* _grammar,
    struct dj_arena*                  _arena,
    struct dj_parsegen_rule_sets*     _sets
)
{
    const uint32_t nodes = (_grammar->node_count > 0u)
                           ? _grammar->node_count
                           : 1u;
    const uint32_t rules = (_grammar->rule_count > 0u)
                           ? _grammar->rule_count
                           : 1u;
    const uint32_t total = (2u * nodes) + (2u * rules);

    struct dj_parsegen_termset* sets = (struct dj_parsegen_termset*)
        d_arena_allocate_array(_arena,
                               total,
                               sizeof(struct dj_parsegen_termset),
                               sizeof(void*));
    uint8_t* flags = (uint8_t*)d_arena_allocate_array(_arena,
                                                      nodes + rules,
                                                      1u,
                                                      1u);

    if ( (!sets)  ||
         (!flags) )
    {
        return -1;
    }

    memset(flags,
           0,
           (size_t)(nodes + rules));

    // a set for every node and every rule, nodes first
    for (uint32_t index = 0u; index < total; index++)
    {
        if (d_parsegen_termset_alloc(&sets[index],
                                     _arena,
                                     _sets->width) != 0)
        {
            return -1;
        }
    }

    _sets->node_first    = sets;
    _sets->node_follow   = sets + nodes;
    _sets->rule_first    = sets + (2u * nodes);
    _sets->rule_follow   = sets + (2u * nodes) + rules;
    _sets->node_nullable = flags;
    _sets->rule_nullable = flags + nodes;
    _sets->node_count    = _grammar->node_count;
    _sets->rule_count    = _grammar->rule_count;

    return 0;
}

/**
 * @brief Runs the FIRST and nullable fixed point to completion.
 *
 * @param[in]     _grammar  the grammar.
 * @param[in,out] _sets     the sets.
 * @param[in]     _limit    the most rounds allowed.
 * @return 1 if it settled; 0 otherwise.
 */
static int
d_parsegen_rulesets_internal_firsts(
    const struct dj_parsegen_grammar* _grammar,
    struct dj_parsegen_rule_sets*     _sets,
    uint32_t                          _limit
)
{
    // round after round until nothing changes, or the limit is reached
    for (uint32_t round = 0u; round < _limit; round++)
    {
        int changed = 0;

        // every node's FIRST and nullability, from what is known so far
        for (uint32_t index = 0u; index < _grammar->node_count; index++)
        {
            changed |= d_parsegen_rulesets_internal_first(_grammar,
                                                          _sets,
                                                          index);
        }

        // and every rule's, from its body
        for (uint32_t index = 0u; index < _grammar->rule_count; index++)
        {
            const int32_t body = _grammar->rules[index].body;

            changed |= d_parsegen_termset_unite(&_sets->rule_first[index],
                                                &_sets->node_first[body]);

            if ( (_sets->node_nullable[body])   &&
                 (!_sets->rule_nullable[index]) )
            {
                _sets->rule_nullable[index] = 1u;
                changed                     = 1;
            }
        }

        _sets->rounds++;

        // nothing changed: the sets are settled
        if (!changed)
        {
            return 1;
        }
    }

    return 0;
}

/**
 * @brief Runs the FOLLOW fixed point to completion.
 *
 * @note Nodes are visited from the last built to the first, since a parent is
 *       built after its children and FOLLOW flows from parent to child.
 *
 * @param[in]     _grammar  the grammar.
 * @param[in,out] _sets     the sets.
 * @param[in]     _limit    the most rounds allowed.
 * @param[in,out] _members  scratch, one entry per node.
 * @param[in,out] _carry    a scratch set of the domain's width.
 * @return 1 if it settled; 0 otherwise.
 */
static int
d_parsegen_rulesets_internal_follows(
    const struct dj_parsegen_grammar* _grammar,
    struct dj_parsegen_rule_sets*     _sets,
    uint32_t                          _limit,
    int32_t*                          _members,
    struct dj_parsegen_termset*       _carry
)
{
    // round after round until nothing changes, or the limit is reached
    for (uint32_t round = 0u; round < _limit; round++)
    {
        int changed = 0;

        // a rule's FOLLOW passes to its body
        for (uint32_t index = 0u; index < _grammar->rule_count; index++)
        {
            changed |= d_parsegen_termset_unite(
                           &_sets->node_follow[_grammar->rules[index].body],
                           &_sets->rule_follow[index]);
        }

        // nodes last to first: a node is made after its children, so what it
        // learns reaches them in the same round
        for (uint32_t index = _grammar->node_count; index > 0u; index--)
        {
            changed |= d_parsegen_rulesets_internal_follow(_grammar,
                                                           _sets,
                                                           index - 1u,
                                                           _members,
                                                           _carry);
        }

        _sets->rounds++;

        if (!changed)
        {
            return 1;
        }
    }

    return 0;
}

/*
d_parsegen_rule_sets_compute
  Nullable, then FIRST, then FOLLOW, each to a fixpoint over the rules and their
nodes. A set is one wider than the terminals, 257 for a byte grammar, its last
member the end; FOLLOW of every start rule holds the end, since the input may
stop after any of them.
*/
int
d_parsegen_rule_sets_compute(
    const struct dj_parsegen_grammar* _grammar,
    const uint32_t*                   _starts,
    uint32_t                          _start_count,
    struct dj_arena*                  _arena,
    struct dj_parsegen_rule_sets*     _sets,
    struct dj_parse_diag_sink*        _diag
)
{
    if ( (!_grammar)  ||
         (!_arena)    ||
         (!_sets)     )
    {
        return -1;
    }

    memset(_sets,
           0,
           sizeof(*_sets));

    _sets->tokens = (_grammar->terminal_count > 0u) ? 1u : 0u;
    _sets->width  = (_sets->tokens) ? (_grammar->terminal_count + 1u) : 257u;
    _sets->end    = _sets->width - 1u;

    struct dj_parsegen_termset carry   = {0};
    int32_t* const             members =
        (int32_t*)d_arena_allocate_array(
            _arena,
            (_grammar->node_count > 0u) ? _grammar->node_count : 1u,
            sizeof(int32_t),
            sizeof(int32_t));

    if ( (!members)                                     ||
         (d_parsegen_termset_alloc(&carry,
                                   _arena,
                                   _sets->width) != 0)  ||
         (d_parsegen_rulesets_internal_bind(_grammar,
                                            _arena,
                                            _sets) != 0) )
    {
        (void)d_parse_diag_emit(_diag,
                                (int)D_PARSE_SEVERITY_ERROR,
                                (uint16_t)D_PARSEGEN_DIAG_DOMAIN_ANALYSIS,
                                (uint16_t)D_PARSEGEN_DIAG_ANALYSIS_NO_MEMORY,
                                d_parse_span_unknown(),
                                "the arena refused the rule sets' storage");

        return -1;
    }

    // the input may stop after any start rule
    for (uint32_t index = 0u;
         index < ((_starts != NULL) ? _start_count : 1u);
         index++)
    {
        const uint32_t start = (_starts != NULL) ? _starts[index]
                                                 : _grammar->start;

        // a start rule is followed by the end of the input
        if (start < _grammar->rule_count)
        {
            (void)d_parsegen_termset_add(&_sets->rule_follow[start],
                                         _sets->end);
        }
    }

    const uint32_t limit = _grammar->node_count + _grammar->rule_count +
                           (uint32_t)D_INTERNAL_RULESETS_SLACK;

    if ( (!d_parsegen_rulesets_internal_firsts(_grammar,
                                               _sets,
                                               limit))    ||
         (!d_parsegen_rulesets_internal_follows(_grammar,
                                                _sets,
                                                limit,
                                                members,
                                                &carry))  )
    {
        (void)d_parse_diag_emit(_diag,
                                (int)D_PARSE_SEVERITY_ERROR,
                                (uint16_t)D_PARSEGEN_DIAG_DOMAIN_ANALYSIS,
                                (uint16_t)D_PARSEGEN_DIAG_ANALYSIS_NOT_SETTLED,
                                d_parse_span_unknown(),
                                "the rule sets did not reach a fixed point");

        return -1;
    }

    return 0;
}
