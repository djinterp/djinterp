/*******************************************************************************
* djinterp [parsegen]                                                 analysis.c
*
*   Definitions for the non-inline declarations in analysis.h.
*
*
* path:      /src/djinterp/modules/parsegen/c/analysis.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.19
*                                                            revised: 2026.12.07
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/parsegen/c/analysis.h"  // corresponding header
// std
#include <stdio.h>   // snprintf
#include <string.h>  // memset
#if (D_INTERNAL_PARSEGEN_GRAMMAR_HEAP == 1)
#include <stdlib.h>  // malloc, free
#endif  // D_INTERNAL_PARSEGEN_GRAMMAR_HEAP
// djinterp
#include "../../../../../inc/djinterp/c/dckdint.h"  // d_ckd_mul


// D_INTERNAL_ANALYSIS_MESSAGE
//   macro: the size of the buffer a diagnostic is composed in.
#define D_INTERNAL_ANALYSIS_MESSAGE 192u

// D_INTERNAL_ANALYSIS_SLACK
//   macro: rounds allowed beyond the longest possible dependency chain before
// the fixed point is declared not to have settled. The iteration is monotone
// over a finite lattice and therefore always terminates; this bound exists to
// turn a mistake in a transfer function into a diagnostic rather than a hang.
#define D_INTERNAL_ANALYSIS_SLACK   8u

// D_INTERNAL_ANALYSIS_FINISH
//   macro: marks a rule on the ordering search's stack whose references are
// pushed already, so popping it finishes it.
#define D_INTERNAL_ANALYSIS_FINISH  0x80000000u

/*
d_parsegen_facts_init
  Zeroes the facts and keeps the arrays; a NULL array counts as capacity 0.
*/
void
d_parsegen_facts_init(
    struct dj_parsegen_facts*      _facts,
    struct dj_parsegen_node_facts* _nodes,
    uint32_t                       _node_capacity,
    struct dj_parsegen_rule_facts* _rules,
    uint32_t                       _rule_capacity,
    uint32_t*                      _work,
    uint8_t*                       _mark,
    int32_t*                       _stack
)
{
    if (!_facts)
    {
        return;
    }

    memset(_facts,
           0,
           sizeof(*_facts));

    _facts->nodes      = _nodes;
    _facts->node_count = (_nodes != NULL) ? _node_capacity : 0u;
    _facts->rules      = _rules;
    _facts->rule_count = (_rules != NULL) ? _rule_capacity : 0u;
    _facts->work       = _work;
    _facts->mark       = _mark;
    _facts->stack      = _stack;

    return;
}

#if (D_INTERNAL_PARSEGEN_GRAMMAR_HEAP == 1)

// dj_parsegen_internal_facts_bytes
//   struct: the sizes of the heap facts' arrays that a count multiplies.
struct dj_parsegen_internal_facts_bytes
{
    size_t node;   // the per-node facts
    size_t rule;   // the per-rule facts
    size_t work;   // the worklist, two indices per rule
    size_t stack;  // the traversal stack, an index per node
};

/**
 * @brief Computes the heap facts' sizes, refusing any that does not fit in a
 *        size_t: four of the upgrade audit's five sites here (the fifth, the
 *        visited set, is a byte per rule, and its size is its count).
 *
 * @param[in]     _nodes  the node count, at least 1.
 * @param[in]     _rules  the rule count, at least 1.
 * @param[in,out] _bytes  the sizes; may not be NULL.
 * @return true where every size fits; false otherwise.
 */
static bool
d_parsegen_internal_facts_bytes(
    uint32_t                                 _nodes,
    uint32_t                                 _rules,
    struct dj_parsegen_internal_facts_bytes* _bytes
)
{
    size_t work_count = 0u;

    return ( (!d_ckd_mul(&_bytes->node,
                         (size_t)_nodes,
                         sizeof(struct dj_parsegen_node_facts)))  &&
             (!d_ckd_mul(&_bytes->rule,
                         (size_t)_rules,
                         sizeof(struct dj_parsegen_rule_facts)))  &&
             (!d_ckd_mul(&work_count,
                         (size_t)_rules,
                         2u))                                     &&
             (!d_ckd_mul(&_bytes->work,
                         work_count,
                         sizeof(uint32_t)))                       &&
             (!d_ckd_mul(&_bytes->stack,
                         (size_t)_nodes,
                         sizeof(int32_t))) );
}

/*
d_parsegen_facts_init_heap
  Sizes the five arrays from the grammar, at least one node and one rule. The
sizes are checked against size_t first, and a refused allocation frees the ones
already made; the facts then own the arrays.
*/
int
d_parsegen_facts_init_heap(
    struct dj_parsegen_facts*         _facts,
    const struct dj_parsegen_grammar* _grammar
)
{
    if ( (!_facts)   ||
         (!_grammar) )
    {
        return -1;
    }

    d_parsegen_facts_init(_facts,
                          NULL,
                          0u,
                          NULL,
                          0u,
                          NULL,
                          NULL,
                          NULL);

    const uint32_t nodes = (_grammar->node_count > 0u)
                           ? _grammar->node_count
                           : 1u;
    const uint32_t rules = (_grammar->rule_count > 0u)
                           ? _grammar->rule_count
                           : 1u;
    struct dj_parsegen_internal_facts_bytes bytes = {0};

    // refuse any size that does not fit in a size_t, before anything is
    // allocated
    if (!d_parsegen_internal_facts_bytes(nodes,
                                         rules,
                                         &bytes))
    {
        return -1;
    }

    struct dj_parsegen_node_facts* node_store =
        (struct dj_parsegen_node_facts*)malloc(bytes.node);

    // check if the per-node allocation was successful
    if (!node_store)
    {
        return -1;
    }

    struct dj_parsegen_rule_facts* rule_store =
        (struct dj_parsegen_rule_facts*)malloc(bytes.rule);

    // check if the per-rule allocation was successful
    if (!rule_store)
    {
        free(node_store);

        return -1;
    }

    uint32_t* work = (uint32_t*)malloc(bytes.work);

    // check if the worklist allocation was successful
    if (!work)
    {
        free(rule_store);
        free(node_store);

        return -1;
    }

    uint8_t* mark = (uint8_t*)malloc((size_t)rules);

    // check if the visited-set allocation was successful
    if (!mark)
    {
        free(work);
        free(rule_store);
        free(node_store);

        return -1;
    }

    int32_t* stack = (int32_t*)malloc(bytes.stack);

    // check if the traversal-stack allocation was successful
    if (!stack)
    {
        free(mark);
        free(work);
        free(rule_store);
        free(node_store);

        return -1;
    }

    _facts->nodes      = node_store;
    _facts->node_count = nodes;
    _facts->rules      = rule_store;
    _facts->rule_count = rules;
    _facts->work       = work;
    _facts->mark       = mark;
    _facts->stack      = stack;
    _facts->flags      = (uint8_t)D_PARSEGEN_FACTS_OWNS_STORAGE;

    return 0;
}

#endif  // D_INTERNAL_PARSEGEN_GRAMMAR_HEAP

/*
d_parsegen_facts_release
  On a heap build, frees the five arrays when the facts own them; the facts are
then zeroed.
*/
void
d_parsegen_facts_release(
    struct dj_parsegen_facts* _facts
)
{
    if (!_facts)
    {
        return;
    }

#if (D_INTERNAL_PARSEGEN_GRAMMAR_HEAP == 1)
    // free only what these facts allocated; caller storage is never touched
    if ((_facts->flags & D_PARSEGEN_FACTS_OWNS_STORAGE) != 0u)
    {
        free(_facts->nodes);
        free(_facts->rules);
        free(_facts->work);
        free(_facts->mark);
        free(_facts->stack);
    }
#endif  // D_INTERNAL_PARSEGEN_GRAMMAR_HEAP

    memset(_facts,
           0,
           sizeof(*_facts));

    return;
}

/**
 * @brief The transfer function of a node with no child to read: the empty
 *        expression, any symbol, a token, a class, a literal, a predicate.
 *
 * @param[in]  _grammar  the grammar being analysed.
 * @param[in]  _node     the node.
 * @param[out] _first    receives the node's first set; cleared on entry.
 * @return The node's NULLABLE and PRODUCTIVE flags.
 */
static uint16_t
d_parsegen_analysis_internal_leaf(
    const struct dj_parsegen_grammar* _grammar,
    const struct dj_parsegen_node*    _node,
    struct dj_parse_charset*          _first
)
{
    // a leaf's facts by kind
    switch ((enum dj_parsegen_node_kind)_node->kind)
    {
        case D_PARSEGEN_NODE_EMPTY:
            return (uint16_t)(D_PARSEGEN_FACT_NULLABLE |
                              D_PARSEGEN_FACT_PRODUCTIVE);

        case D_PARSEGEN_NODE_ANY:
        case D_PARSEGEN_NODE_TOKEN:
            // a token is no byte, so its byte first set is every byte: the
            // sound answer; rulesets.h has the exact one over tokens
            d_parse_charset_fill(_first);

            return (uint16_t)D_PARSEGEN_FACT_PRODUCTIVE;

        case D_PARSEGEN_NODE_CLASS:
        {
            const struct dj_parse_charset* const set =
                (const struct dj_parse_charset*)
                d_parse_pool_data(&_grammar->pool,
                                  (uint32_t)_node->a);

            // a class's FIRST is its own bytes
            if (set)
            {
                *_first = *set;
            }

            // an empty class matches nothing ever, so it is not productive
            return (uint16_t)(d_parse_charset_count(_first) > 0u
                              ? D_PARSEGEN_FACT_PRODUCTIVE
                              : 0u);
        }

        case D_PARSEGEN_NODE_LITERAL:
        {
            const char* const text = d_parse_pool_string(&_grammar->pool,
                                                         (uint32_t)_node->a);

            // the empty literal matches nothing and consumes nothing
            if (text[0] == '\0')
            {
                return (uint16_t)(D_PARSEGEN_FACT_NULLABLE |
                                  D_PARSEGEN_FACT_PRODUCTIVE);
            }

            d_parse_charset_add(_first,
                                (unsigned char)text[0]);

            return (uint16_t)D_PARSEGEN_FACT_PRODUCTIVE;
        }

        case D_PARSEGEN_NODE_AND_PREDICATE:
        case D_PARSEGEN_NODE_NOT_PREDICATE:
            // consumes nothing, so it is nullable and contributes no symbol;
            // the sequence rule then hands back the tighter sound answer
            return (uint16_t)(D_PARSEGEN_FACT_NULLABLE |
                              D_PARSEGEN_FACT_PRODUCTIVE);

        default:
            return 0u;
    }
}

/**
 * @brief The transfer function of a sequence.
 *
 * @param[in]  _grammar  the grammar being analysed.
 * @param[in]  _facts    the facts so far.
 * @param[in]  _node     the node, a SEQUENCE.
 * @param[out] _first    receives the node's first set; cleared on entry.
 * @return The node's NULLABLE and PRODUCTIVE flags.
 *
 * The first set keeps absorbing members' first sets while the members so far
 * are all nullable, which is the only reason nullability is computed
 * alongside rather than after.
 */
static uint16_t
d_parsegen_analysis_internal_sequence(
    const struct dj_parsegen_grammar* _grammar,
    const struct dj_parsegen_facts*   _facts,
    const struct dj_parsegen_node*    _node,
    struct dj_parse_charset*          _first
)
{
    int     nullable   = 1;
    int     productive = 1;
    int32_t cursor     = _node->child;

    // absorb first sets while the members so far can all match empty; the
    // first non-nullable member closes the set
    while (cursor != D_PARSEGEN_NO_NODE)
    {
        const struct dj_parsegen_node_facts* const child =
            d_parsegen_node_facts_at(_facts,
                                     cursor);

        if (!child)
        {
            break;
        }

        // a member counts toward FIRST while every member before it can be
        // empty
        if (nullable)
        {
            d_parse_charset_unite(_first,
                                  &child->first);
        }

        // one member that cannot be empty keeps the sequence from being empty
        if ((child->flags & D_PARSEGEN_FACT_NULLABLE) == 0u)
        {
            nullable = 0;
        }

        // one member that cannot match keeps the sequence from matching
        if ((child->flags & D_PARSEGEN_FACT_PRODUCTIVE) == 0u)
        {
            productive = 0;
        }

        cursor = _grammar->nodes[cursor].next;
    }

    return (uint16_t)((nullable ? D_PARSEGEN_FACT_NULLABLE : 0u) |
                      (productive ? D_PARSEGEN_FACT_PRODUCTIVE : 0u));
}

/**
 * @brief The transfer function of a choice, ordered or unordered.
 *
 * @param[in]  _grammar  the grammar being analysed.
 * @param[in]  _facts    the facts so far.
 * @param[in]  _node     the node, a choice.
 * @param[out] _first    receives the node's first set; cleared on entry.
 * @return The node's NULLABLE and PRODUCTIVE flags.
 */
static uint16_t
d_parsegen_analysis_internal_choice(
    const struct dj_parsegen_grammar* _grammar,
    const struct dj_parsegen_facts*   _facts,
    const struct dj_parsegen_node*    _node,
    struct dj_parse_charset*          _first
)
{
    int     nullable   = 0;
    int     productive = 0;
    int32_t cursor     = _node->child;

    // a choice can begin with anything any alternative can begin with, and
    // succeeds if any alternative does
    while (cursor != D_PARSEGEN_NO_NODE)
    {
        const struct dj_parsegen_node_facts* const child =
            d_parsegen_node_facts_at(_facts,
                                     cursor);

        if (!child)
        {
            break;
        }

        d_parse_charset_unite(_first,
                              &child->first);

        // one member that can be empty lets the choice be empty
        if ((child->flags & D_PARSEGEN_FACT_NULLABLE) != 0u)
        {
            nullable = 1;
        }

        // one member that can match lets the choice match
        if ((child->flags & D_PARSEGEN_FACT_PRODUCTIVE) != 0u)
        {
            productive = 1;
        }

        cursor = _grammar->nodes[cursor].next;
    }

    return (uint16_t)((nullable ? D_PARSEGEN_FACT_NULLABLE : 0u) |
                      (productive ? D_PARSEGEN_FACT_PRODUCTIVE : 0u));
}

/**
 * @brief The transfer function of a node that reads one other's facts: a
 *        reference, a repetition, a capture, an action, a handle.
 *
 * @param[in]  _facts  the facts so far.
 * @param[in]  _node   the node.
 * @param[out] _first  receives the node's first set; cleared on entry.
 * @return The node's NULLABLE and PRODUCTIVE flags.
 *
 * A repetition is nullable when its minimum is zero, whatever its child
 * says; the rest take their one source's facts as they are.
 */
static uint16_t
d_parsegen_analysis_internal_unary(
    const struct dj_parsegen_facts* _facts,
    const struct dj_parsegen_node*  _node,
    struct dj_parse_charset*        _first
)
{
    const uint16_t both = (uint16_t)(D_PARSEGEN_FACT_NULLABLE |
                                     D_PARSEGEN_FACT_PRODUCTIVE);

    // a reference: its rule's facts; an unresolved reference contributes
    // nothing, which keeps the fixed point sound on a grammar that failed to
    // resolve
    if (_node->kind == (uint16_t)D_PARSEGEN_NODE_REF)
    {
        const struct dj_parsegen_rule_facts* const target =
            d_parsegen_rule_facts_at(_facts,
                                     _node->b);

        if (!target)
        {
            return 0u;
        }

        *_first = target->first;

        return (uint16_t)(target->flags & both);
    }

    const struct dj_parsegen_node_facts* const child =
        d_parsegen_node_facts_at(_facts,
                                 _node->child);

    if (child)
    {
        *_first = child->first;
    }

    // a repetition: zero repetitions is a match, whatever the child can do
    if (_node->kind == (uint16_t)D_PARSEGEN_NODE_REPEAT)
    {
        const int none       = ((uint32_t)_node->a == 0u);
        const int nullable   = ( (none) ||
                                 ( (child != NULL) &&
                                   ((child->flags &
                                     D_PARSEGEN_FACT_NULLABLE) != 0u) ) );
        const int productive = ( (none) ||
                                 ( (child != NULL) &&
                                   ((child->flags &
                                     D_PARSEGEN_FACT_PRODUCTIVE) != 0u) ) );

        return (uint16_t)((nullable ? D_PARSEGEN_FACT_NULLABLE : 0u) |
                          (productive ? D_PARSEGEN_FACT_PRODUCTIVE : 0u));
    }

    // transparent: a tag, a host action and a handle change what happens on
    // a match, not what can match
    return (child != NULL) ? (uint16_t)(child->flags & both) : 0u;
}

/**
 * @brief One round of the fixed point over a single node.
 *
 * @note The transfer functions, dispatched from one place. Three of them
 *       deserve their reasoning recorded, since each is a place a careless
 *       reading gets it wrong:
 *       - A PREDICATE consumes nothing, so it is nullable, and it contributes
 *         NOTHING to a first set. Giving `&A` the first set of A would be sound
 *         but looser; giving it the empty set lets the sequence rule hand back
 *         the tighter and still-sound answer.
 *       - A SEQUENCE keeps absorbing first sets while its members are nullable,
 *         which is the only reason nullability has to be computed alongside
 *         rather than after.
 *       - A REPEAT is nullable when its minimum is zero, whatever its child
 *         says.
 *
 * @param[in]     _grammar  the grammar being analysed.
 * @param[in,out] _facts    the facts being filled.
 * @param[in]     _index    the node to update.
 * @return 1 if anything about this node changed; 0 otherwise.
 */
static int
d_parsegen_analysis_internal_node(
    const struct dj_parsegen_grammar* _grammar,
    struct dj_parsegen_facts*         _facts,
    uint32_t                          _index
)
{
    const struct dj_parsegen_node* const node = &_grammar->nodes[_index];
    struct dj_parsegen_node_facts* const out  = &_facts->nodes[_index];

    const uint16_t          was_flags = out->flags;
    struct dj_parse_charset was_first = out->first;
    struct dj_parse_charset first     = {0};

    d_parse_charset_clear(&first);

    uint16_t flags = 0u;

    // the kinds that read other nodes' facts each have a helper; the rest
    // are leaves
    switch ((enum dj_parsegen_node_kind)node->kind)
    {
        case D_PARSEGEN_NODE_SEQUENCE:
            flags = d_parsegen_analysis_internal_sequence(_grammar,
                                                          _facts,
                                                          node,
                                                          &first);
            break;

        case D_PARSEGEN_NODE_ORDERED_CHOICE:
        case D_PARSEGEN_NODE_UNORDERED_CHOICE:
            flags = d_parsegen_analysis_internal_choice(_grammar,
                                                        _facts,
                                                        node,
                                                        &first);
            break;

        case D_PARSEGEN_NODE_REF:
        case D_PARSEGEN_NODE_REPEAT:
        case D_PARSEGEN_NODE_CAPTURE:
        case D_PARSEGEN_NODE_ACTION:
        case D_PARSEGEN_NODE_HANDLE:
            flags = d_parsegen_analysis_internal_unary(_facts,
                                                       node,
                                                       &first);
            break;

        default:
            flags = d_parsegen_analysis_internal_leaf(_grammar,
                                                      node,
                                                      &first);
            break;
    }

    out->flags = flags;
    out->first = first;

    return ( (flags != was_flags) ||
             (!d_parse_charset_equal(&first,
                                     &was_first)) )
           ? 1
           : 0;
}

/**
 * @brief Pushes the leftmost positions inside one node onto the walk's stack:
 *        a sequence's first member, and each after it while those before can
 *        match empty; every alternative of a choice; the one child of a node
 *        with one.
 *
 * @param[in]     _grammar  the grammar being analysed.
 * @param[in]     _facts    the facts, for nullability.
 * @param[in]     _node     the node, not a reference.
 * @param[in,out] _stack    the walk's stack, as deep as the grammar's nodes.
 * @param[in,out] _depth    the stack's depth.
 *
 * A predicate examines its child at this very position, so it propagates
 * left-calls even though it consumes nothing. Nothing is pushed past the
 * stack's depth, the node count.
 */
static void
d_parsegen_analysis_internal_left_push(
    const struct dj_parsegen_grammar* _grammar,
    const struct dj_parsegen_facts*   _facts,
    const struct dj_parsegen_node*    _node,
    int32_t*                          _stack,
    uint32_t*                         _depth
)
{
    const uint32_t limit  = _grammar->node_count;
    int32_t        cursor = _node->child;

    // the positions a node can begin with, by kind
    switch ((enum dj_parsegen_node_kind)_node->kind)
    {
        case D_PARSEGEN_NODE_SEQUENCE:
            // the first member, and each following member only while
            // everything before it can match empty
            while ( (cursor != D_PARSEGEN_NO_NODE) &&
                    (*_depth < limit)              )
            {
                _stack[(*_depth)++] = cursor;

                // a member that cannot be empty ends the positions a sequence
                // begins with
                if (!d_parsegen_nullable(_facts,
                                         cursor))
                {
                    break;
                }

                cursor = _grammar->nodes[cursor].next;
            }
            break;

        case D_PARSEGEN_NODE_ORDERED_CHOICE:
        case D_PARSEGEN_NODE_UNORDERED_CHOICE:
            // every alternative begins at this position
            while ( (cursor != D_PARSEGEN_NO_NODE) &&
                    (*_depth < limit)              )
            {
                _stack[(*_depth)++] = cursor;

                cursor = _grammar->nodes[cursor].next;
            }
            break;

        case D_PARSEGEN_NODE_REPEAT:
        case D_PARSEGEN_NODE_CAPTURE:
        case D_PARSEGEN_NODE_ACTION:
        case D_PARSEGEN_NODE_HANDLE:
        case D_PARSEGEN_NODE_AND_PREDICATE:
        case D_PARSEGEN_NODE_NOT_PREDICATE:
            if (*_depth < limit)
            {
                _stack[(*_depth)++] = cursor;
            }

            break;

        default:
            break;
    }

    return;
}

/**
 * @brief Whether a rule can reach itself without consuming anything first.
 *
 * @note A breadth-first walk of the left-call relation, seeded from the rule's
 *       own leftmost positions. Iterative rather than recursive on purpose: the
 *       grammar is runtime input, and a deeply nested one must not be able to
 *       exhaust the stack.
 *
 * @param[in]     _grammar  the grammar being analysed.
 * @param[in,out] _facts    the facts, whose scratch arrays this uses.
 * @param[in]     _rule     the rule to test.
 * @param[out]    _witness  receives a rule the recursion passes through, or -1;
 *                          optional.
 * @return 1 if the rule is left-recursive; 0 otherwise.
 */
static int
d_parsegen_analysis_internal_left(
    const struct dj_parsegen_grammar* _grammar,
    struct dj_parsegen_facts*         _facts,
    uint32_t                          _rule,
    int32_t*                          _witness
)
{
    const uint32_t rules = _grammar->rule_count;

    uint32_t* const queue = _facts->work;
    uint8_t*  const seen  = _facts->mark;
    int32_t*  const stack = _facts->stack;

    memset(seen,
           0,
           (size_t)rules);

    uint32_t head = 0u;
    uint32_t tail = 0u;

    // the node stack walks leftmost positions within one rule body; the rule
    // queue walks between rules
    uint32_t depth = 0u;

    // no cycle found yet
    if (_witness)
    {
        *_witness = -1;
    }

    // seed from this rule's own body, then from each rule reached
    uint32_t current     = _rule;
    int      first_round = 1;

    for (;;)
    {
        depth = 0u;
        stack[depth++] = _grammar->rules[current].body;

        while (depth > 0u)
        {
            const int32_t index = stack[--depth];

            const struct dj_parsegen_node* const node =
                d_parsegen_node_at(_grammar,
                                   index);

            if (!node)
            {
                continue;
            }

            // anything but a reference pushes the positions inside it
            if (node->kind != (uint16_t)D_PARSEGEN_NODE_REF)
            {
                d_parsegen_analysis_internal_left_push(_grammar,
                                                       _facts,
                                                       node,
                                                       stack,
                                                       &depth);

                continue;
            }

            const int32_t target = node->b;

            if ( (target < 0) ||
                 ((uint32_t)target >= rules) )
            {
                continue;
            }

            // reaching the rule we started from closes a cycle
            if ((uint32_t)target == _rule)
            {
                if (_witness)
                {
                    *_witness = first_round
                                ? (int32_t)_rule
                                : (int32_t)current;
                }

                return 1;
            }

            // any other rule is queued once, to be walked from its body
            if (!seen[target])
            {
                seen[target]  = 1u;
                queue[tail++] = (uint32_t)target;
            }
        }

        // no rule left to walk from: no cycle
        if (head >= tail)
        {
            break;
        }

        current     = queue[head++];
        first_round = 0;
    }

    return 0;
}

/**
 * @brief Marks every rule some chain of references leads to from the start
 *        symbol.
 *
 * @param[in]     _grammar  the grammar being analysed.
 * @param[in,out] _facts    the facts to mark.
 */
static void
d_parsegen_analysis_internal_reach(
    const struct dj_parsegen_grammar* _grammar,
    struct dj_parsegen_facts*         _facts
)
{
    // a grammar without rules reaches nothing
    if (_grammar->rule_count == 0u)
    {
        return;
    }

    uint32_t* const queue = _facts->work;

    uint32_t head = 0u;
    uint32_t tail = 0u;

    const uint32_t start = (_grammar->start < _grammar->rule_count)
                           ? _grammar->start
                           : 0u;

    _facts->rules[start].flags |= (uint16_t)D_PARSEGEN_FACT_REACHABLE;
    queue[tail++] = start;

    // breadth-first between rules, walking each reached rule's body for the
    // references it contains
    while (head < tail)
    {
        const uint32_t rule = queue[head++];

        int32_t* const stack = _facts->stack;
        uint32_t       depth = 0u;

        stack[depth++] = _grammar->rules[rule].body;

        while (depth > 0u)
        {
            const int32_t index = stack[--depth];

            const struct dj_parsegen_node* const node =
                d_parsegen_node_at(_grammar,
                                   index);

            if (!node)
            {
                continue;
            }

            // a reference reaches its rule, once
            if (node->kind == (uint16_t)D_PARSEGEN_NODE_REF)
            {
                const int32_t target = node->b;

                if ( (target >= 0)                              &&
                     ((uint32_t)target < _grammar->rule_count)  &&
                     ((_facts->rules[target].flags &
                       D_PARSEGEN_FACT_REACHABLE) == 0u)        )
                {
                    _facts->rules[target].flags |=
                        (uint16_t)D_PARSEGEN_FACT_REACHABLE;

                    queue[tail++] = (uint32_t)target;
                }

                continue;
            }

            int32_t cursor = node->child;

            // every child is reached
            while ( (cursor != D_PARSEGEN_NO_NODE) &&
                    (depth < _grammar->node_count) )
            {
                stack[depth++] = cursor;

                cursor = _grammar->nodes[cursor].next;
            }
        }
    }

    return;
}

/**
 * @brief Carries one rule's body facts to the rule: its nullability, its
 *        productivity and its first set.
 *
 * @param[in]     _grammar  the grammar.
 * @param[in,out] _facts    the facts.
 * @param[in]     _rule     the rule.
 * @return 1 when the rule's facts changed; 0 otherwise.
 */
static int
d_parsegen_analysis_internal_carry(
    const struct dj_parsegen_grammar* _grammar,
    struct dj_parsegen_facts*         _facts,
    uint32_t                          _rule
)
{
    const uint16_t both = (uint16_t)(D_PARSEGEN_FACT_NULLABLE |
                                     D_PARSEGEN_FACT_PRODUCTIVE);
    const struct dj_parsegen_node_facts* const body =
        d_parsegen_node_facts_at(_facts,
                                 _grammar->rules[_rule].body);

    if (!body)
    {
        return 0;
    }

    struct dj_parsegen_rule_facts* const rule    = &_facts->rules[_rule];
    const uint16_t                       carried = (uint16_t)(body->flags &
                                                              both);

    if ( ((rule->flags & both) == carried)     &&
         (d_parse_charset_equal(&rule->first,
                                &body->first)) )
    {
        return 0;
    }

    rule->flags = (uint16_t)((rule->flags & ~both) | carried);
    rule->first = body->first;

    return 1;
}

/**
 * @brief One round over the rules: each rule takes its body's nullability,
 *        productivity and first set.
 *
 * @param[in]     _grammar  the grammar being analysed.
 * @param[in,out] _facts    the facts being filled.
 * @return 1 when any rule's facts changed; 0 otherwise.
 */
static int
d_parsegen_analysis_internal_rules_round(
    const struct dj_parsegen_grammar* _grammar,
    struct dj_parsegen_facts*         _facts
)
{
    int changed = 0;

    // every rule takes what its body has
    for (uint32_t index = 0u; index < _grammar->rule_count; index++)
    {
        changed |= d_parsegen_analysis_internal_carry(_grammar,
                                                      _facts,
                                                      index);
    }

    return changed;
}

/**
 * @brief Lists the nodes of a rule's body, breadth first, in the facts'
 *        `stack`: every node after its parent, so read backwards every node
 *        comes after its children.
 *
 * @param[in]     _grammar  the grammar.
 * @param[in,out] _facts    the facts; their `stack` receives the list.
 * @param[in]     _rule     the rule.
 * @return How many nodes are listed; never more than the grammar has.
 */
static uint32_t
d_parsegen_analysis_internal_body(
    const struct dj_parsegen_grammar* _grammar,
    struct dj_parsegen_facts*         _facts,
    uint32_t                          _rule
)
{
    int32_t* const list  = _facts->stack;
    uint32_t       count = 0u;
    const int32_t  body  = _grammar->rules[_rule].body;

    if ( (body < 0)                                 ||
         ((uint32_t)body >= _grammar->node_count)   )
    {
        return 0u;
    }

    list[count++] = body;

    // the list is its own queue; a chain too long for it is cut, which only
    // costs the fixed point another round
    for (uint32_t at = 0u; at < count; at++)
    {
        for (int32_t child = _grammar->nodes[list[at]].child;
             ( (child >= 0) &&
               ((uint32_t)child < _grammar->node_count) );
             child = _grammar->nodes[child].next)
        {
            if (count >= _grammar->node_count)
            {
                return count;
            }

            list[count++] = child;
        }
    }

    return count;
}

/**
 * @brief Orders the rules so that each comes after the rules it refers to,
 *        as far as cycles allow: a depth-first search over references, in
 *        post-order, into the first half of the facts' `work`.
 *
 * @param[in]     _grammar  the grammar.
 * @param[in,out] _facts    the facts; `work` receives the order and holds the
 *                          search, and `mark` and `stack` are used up.
 *
 * A rule is marked when it is pushed, so the search holds each rule once and
 * fits the other half of `work`. That can put a rule before one it refers to,
 * which costs a round, never a wrong fact.
 */
static void
d_parsegen_analysis_internal_order(
    const struct dj_parsegen_grammar* _grammar,
    struct dj_parsegen_facts*         _facts
)
{
    const uint32_t  rules   = _grammar->rule_count;
    uint32_t* const order   = _facts->work;
    uint32_t* const pending = _facts->work + rules;
    uint32_t        count   = 0u;

    memset(_facts->mark,
           0,
           (size_t)rules);

    // each rule not yet ordered starts a depth-first walk
    for (uint32_t root = 0u; root < rules; root++)
    {
        uint32_t top = 0u;

        if (_facts->mark[root] != 0u)
        {
            continue;
        }

        pending[top++]     = root;
        _facts->mark[root] = 1u;

        // a rule is ordered after every rule it references
        while (top > 0u)
        {
            const uint32_t entry = pending[top - 1u];

            // a rule whose references are all pushed is finished
            if ((entry & D_INTERNAL_ANALYSIS_FINISH) != 0u)
            {
                top--;
                order[count++] = entry & ~D_INTERNAL_ANALYSIS_FINISH;

                continue;
            }

            pending[top - 1u] = entry | D_INTERNAL_ANALYSIS_FINISH;

            const uint32_t listed = d_parsegen_analysis_internal_body(_grammar,
                                                                      _facts,
                                                                      entry);

            // push each rule the body references and that is not yet ordered
            for (uint32_t at = 0u; at < listed; at++)
            {
                const struct dj_parsegen_node* const node =
                    &_grammar->nodes[_facts->stack[at]];

                if ( (node->kind == (uint16_t)D_PARSEGEN_NODE_REF)  &&
                     (node->b >= 0)                                 &&
                     ((uint32_t)node->b < rules)                    &&
                     (_facts->mark[node->b] == 0u) )
                {
                    _facts->mark[node->b] = 1u;
                    pending[top++]        = (uint32_t)node->b;
                }
            }
        }
    }

    return;
}

/**
 * @brief One round in reference order: each rule's body bottom up, then the
 *        rule, so a fact crosses a chain of references in one round.
 *
 * @param[in]     _grammar  the grammar.
 * @param[in,out] _facts    the facts; `work` holds the order.
 * @return 1 when any fact changed; 0 otherwise.
 */
static int
d_parsegen_analysis_internal_ordered_round(
    const struct dj_parsegen_grammar* _grammar,
    struct dj_parsegen_facts*         _facts
)
{
    int changed = 0;

    // in reference order, each rule's nodes, last to first
    for (uint32_t at = 0u; at < _grammar->rule_count; at++)
    {
        const uint32_t rule   = _facts->work[at];
        const uint32_t listed = d_parsegen_analysis_internal_body(_grammar,
                                                                  _facts,
                                                                  rule);

        for (uint32_t back = listed; back > 0u; back--)
        {
            changed |= d_parsegen_analysis_internal_node(
                           _grammar,
                           _facts,
                           (uint32_t)_facts->stack[back - 1u]);
        }

        changed |= d_parsegen_analysis_internal_carry(_grammar,
                                                      _facts,
                                                      rule);
    }

    return changed;
}

/**
 * @brief Clears the facts and relaxes nodes and rules together until nothing
 *        moves, or a round count the grammar's size bounds passes.
 *
 * @param[in]     _grammar  the grammar being analysed.
 * @param[in,out] _facts    the facts, sized for the grammar.
 * @return 1 when the facts settled; 0 when the bound passed first.
 *
 * Nodes and rules feed each other through references, so both are relaxed in
 * the same loop. The iteration is monotone, so it settles within the bound;
 * passing it means a transfer function is wrong. With the scratch to order
 * them, each round first visits the rules in reference order, which takes a
 * fact along a chain of references in one round rather than one per link;
 * the plain pass after it still reaches every node, a rule's or not. The
 * least fixed point, and so every fact, is the same either way.
 */
static int
d_parsegen_analysis_internal_fixpoint(
    const struct dj_parsegen_grammar* _grammar,
    struct dj_parsegen_facts*         _facts
)
{
    memset(_facts->nodes,
           0,
           (size_t)_grammar->node_count * sizeof(*_facts->nodes));
    memset(_facts->rules,
           0,
           (size_t)_grammar->rule_count * sizeof(*_facts->rules));

    // no rule is known left-recursive yet
    for (uint32_t index = 0u; index < _grammar->rule_count; index++)
    {
        _facts->rules[index].left_witness = -1;
    }

    _facts->implied = D_PARSEGEN_FEATURE_NONE;
    _facts->rounds  = 0u;
    _facts->flags   = (uint8_t)(_facts->flags & ~D_PARSEGEN_FACTS_COMPLETE);

    const uint32_t limit   = _grammar->node_count +
                             _grammar->rule_count +
                             (uint32_t)D_INTERNAL_ANALYSIS_SLACK;
    const int      ordered = ( (_facts->work != NULL)  &&
                               (_facts->mark != NULL)  &&
                               (_facts->stack != NULL) );

    // order the rules once, where the scratch allows
    if (ordered)
    {
        d_parsegen_analysis_internal_order(_grammar,
                                           _facts);
    }

    // relax rules in reference order, when there is scratch to order them,
    // then every node and every rule, until a round changes nothing
    for (uint32_t round = 0u; round < limit; round++)
    {
        int changed = ordered ? d_parsegen_analysis_internal_ordered_round(
                                    _grammar,
                                    _facts)
                              : 0;

        for (uint32_t index = 0u; index < _grammar->node_count; index++)
        {
            changed |= d_parsegen_analysis_internal_node(_grammar,
                                                         _facts,
                                                         index);
        }

        changed |= d_parsegen_analysis_internal_rules_round(_grammar,
                                                            _facts);

        _facts->rounds = round + 1u;

        // a round that changes nothing ends it
        if (!changed)
        {
            return 1;
        }
    }

    return 0;
}

/**
 * @brief Tests one rule for left recursion and, when it is, marks it, folds
 *        LEFT_RECURSION into the facts' capabilities and reports a note.
 *
 * @param[in]     _grammar  the grammar being analysed.
 * @param[in,out] _facts    the facts, settled.
 * @param[in]     _index    the rule.
 * @param[in,out] _diag     the sink to report through; may be NULL.
 *
 * Left recursion is a fact, not an error: whether it matters depends on the
 * family that runs the grammar, which selection decides.
 */
static void
d_parsegen_analysis_internal_report_left(
    const struct dj_parsegen_grammar* _grammar,
    struct dj_parsegen_facts*         _facts,
    uint32_t                          _index,
    struct dj_parse_diag_sink*        _diag
)
{
    struct dj_parsegen_rule_facts* const rule = &_facts->rules[_index];

    int32_t witness = -1;

    // left recursion: a FACT, reported so a reader knows, and folded into
    // the grammar's capabilities so selection can route on it
    if (d_parsegen_analysis_internal_left(_grammar,
                                          _facts,
                                          _index,
                                          &witness))
    {
        rule->flags        |= (uint16_t)D_PARSEGEN_FACT_LEFT_RECURSIVE;
        rule->left_witness  = witness;

        // the rule its own witness: the recursion is direct
        if (witness == (int32_t)_index)
        {
            rule->flags |= (uint16_t)D_PARSEGEN_FACT_DIRECT_LEFT;
        }

        _facts->implied |= D_PARSEGEN_LEFT_RECURSION;

        char message[D_INTERNAL_ANALYSIS_MESSAGE] = {0};

        // two spellings rather than one with conditional fragments, so
        // neither can end up missing a quote
        if (witness == (int32_t)_index)
        {
            (void)snprintf(message,
                           sizeof(message),
                           "rule '%s' is directly left-recursive",
                           d_parsegen_rule_name(_grammar,
                                                _index));
        }
        else
        {
            (void)snprintf(message,
                           sizeof(message),
                           "rule '%s' is left-recursive through '%s'",
                           d_parsegen_rule_name(_grammar,
                                                _index),
                           d_parsegen_rule_name(_grammar,
                                                (uint32_t)witness));
        }

        (void)d_parse_diag_emit(
            _diag,
            (int)D_PARSE_SEVERITY_NOTE,
            (uint16_t)D_PARSEGEN_DIAG_DOMAIN_ANALYSIS,
            (uint16_t)D_PARSEGEN_DIAG_ANALYSIS_LEFT_RECURSIVE,
            d_parse_span_make(_grammar->rules[_index].offset,
                              _grammar->rules[_index].length),
            message);
    }

    return;
}

/**
 * @brief Reports what analysis found about one rule: left recursion as a
 *        note, a rule that can never match as an error, a rule never reached
 *        as a warning.
 *
 * @param[in]     _grammar  the grammar being analysed.
 * @param[in,out] _facts    the facts, settled and with reachability.
 * @param[in]     _index    the rule.
 * @param[in,out] _diag     the sink to report through; may be NULL.
 * @return 1 when the rule can match; 0 when it never can.
 */
static int
d_parsegen_analysis_internal_report(
    const struct dj_parsegen_grammar* _grammar,
    struct dj_parsegen_facts*         _facts,
    uint32_t                          _index,
    struct dj_parse_diag_sink*        _diag
)
{
    const struct dj_parsegen_rule_facts* const rule = &_facts->rules[_index];

    int ok = 1;

    d_parsegen_analysis_internal_report_left(_grammar,
                                             _facts,
                                             _index,
                                             _diag);

    // a rule that can never match makes the grammar unusable under any
    // family, which is a different thing entirely
    if ((rule->flags & D_PARSEGEN_FACT_PRODUCTIVE) == 0u)
    {
        char message[D_INTERNAL_ANALYSIS_MESSAGE] = {0};

        (void)snprintf(message,
                       sizeof(message),
                       "rule '%s' can never match anything",
                       d_parsegen_rule_name(_grammar,
                                            _index));

        (void)d_parse_diag_emit(
            _diag,
            (int)D_PARSE_SEVERITY_ERROR,
            (uint16_t)D_PARSEGEN_DIAG_DOMAIN_ANALYSIS,
            (uint16_t)D_PARSEGEN_DIAG_ANALYSIS_UNPRODUCTIVE,
            d_parse_span_make(_grammar->rules[_index].offset,
                              _grammar->rules[_index].length),
            message);

        ok = 0;
    }

    // an unreachable rule is dead weight, not a failure
    if ((rule->flags & D_PARSEGEN_FACT_REACHABLE) == 0u)
    {
        char message[D_INTERNAL_ANALYSIS_MESSAGE] = {0};

        (void)snprintf(message,
                       sizeof(message),
                       "rule '%s' is never reached from the start symbol",
                       d_parsegen_rule_name(_grammar,
                                            _index));

        (void)d_parse_diag_emit(
            _diag,
            (int)D_PARSE_SEVERITY_WARNING,
            (uint16_t)D_PARSEGEN_DIAG_DOMAIN_ANALYSIS,
            (uint16_t)D_PARSEGEN_DIAG_ANALYSIS_UNREACHABLE,
            d_parse_span_make(_grammar->rules[_index].offset,
                              _grammar->rules[_index].length),
            message);
    }

    return ok;
}

/*
d_parsegen_analyze
  Clears the facts and relaxes them to a fixed point, marks what the start rule
reaches, then judges each rule: left recursion through the left-call search,
then whether it can match and whether it is reached. What analysis implied is
folded into the grammar's features even when a rule can never match.
*/
int
d_parsegen_analyze(
    struct dj_parsegen_grammar* _grammar,
    struct dj_parsegen_facts*   _facts,
    struct dj_parse_diag_sink*  _diag
)
{
    if ( (!_grammar) ||
         (!_facts)   )
    {
        return -1;
    }

    // facts must be at least as large as the grammar, or an index would mean
    // different things on the two sides
    if ( (_facts->node_count < _grammar->node_count)  ||
         (_facts->rule_count < _grammar->rule_count)  ||
         ( (_grammar->rule_count > 0u) &&
           ( (!_facts->work) ||
             (!_facts->mark) ) )                      ||
         ( (_grammar->node_count > 0u) &&
           (!_facts->stack) ) )
    {
        (void)d_parse_diag_emit(_diag,
                                (int)D_PARSE_SEVERITY_ERROR,
                                (uint16_t)D_PARSEGEN_DIAG_DOMAIN_ANALYSIS,
                                (uint16_t)D_PARSEGEN_DIAG_ANALYSIS_UNDERSIZED,
                                d_parse_span_unknown(),
                                "the facts are too small for this grammar");

        return -1;
    }

    // a grammar that was never resolved yields first sets smaller than the
    // truth, which is the unsound direction, so say so rather than proceed
    // quietly
    if ((_grammar->flags & D_PARSEGEN_GRAMMAR_RESOLVED) == 0u)
    {
        (void)d_parse_diag_emit(_diag,
                                (int)D_PARSE_SEVERITY_WARNING,
                                (uint16_t)D_PARSEGEN_DIAG_DOMAIN_ANALYSIS,
                                (uint16_t)D_PARSEGEN_DIAG_ANALYSIS_UNRESOLVED,
                                d_parse_span_unknown(),
                                "analysing a grammar whose references are "
                                "not bound; first sets will be incomplete");
    }

    // the iteration is monotone and must settle; not settling means a transfer
    // function is wrong, which is worth saying loudly
    if (!d_parsegen_analysis_internal_fixpoint(_grammar,
                                               _facts))
    {
        (void)d_parse_diag_emit(_diag,
                                (int)D_PARSE_SEVERITY_ERROR,
                                (uint16_t)D_PARSEGEN_DIAG_DOMAIN_ANALYSIS,
                                (uint16_t)D_PARSEGEN_DIAG_ANALYSIS_NOT_SETTLED,
                                d_parse_span_unknown(),
                                "analysis did not reach a fixed point");

        return -1;
    }

    d_parsegen_analysis_internal_reach(_grammar,
                                       _facts);

    int ok = 1;

    // each rule: left recursion, whether it can match, whether it is reached
    for (uint32_t index = 0u; index < _grammar->rule_count; index++)
    {
        ok &= d_parsegen_analysis_internal_report(_grammar,
                                                  _facts,
                                                  index,
                                                  _diag);
    }

    // what analysis derived becomes part of what the grammar reports, so a
    // family is selected against the whole truth rather than the syntax alone
    _grammar->features |= _facts->implied;

    // only a run that settled every fact is complete
    if (ok)
    {
        _facts->flags |= (uint8_t)D_PARSEGEN_FACTS_COMPLETE;
    }

    return ok ? 0 : -1;
}

/*
d_parsegen_choice_disjoint
  Walks the alternatives keeping the union of the first sets seen so far: the
first alternative that is nullable, or whose first set meets the union, is the
conflict.
*/
int
d_parsegen_choice_disjoint(
    const struct dj_parsegen_grammar* _grammar,
    const struct dj_parsegen_facts*   _facts,
    int32_t                           _choice,
    int32_t*                          _conflict
)
{
    if (_conflict)
    {
        *_conflict = D_PARSEGEN_NO_NODE;
    }

    const struct dj_parsegen_node* const node = d_parsegen_node_at(_grammar,
                                                                   _choice);

    if ( (!node)    ||
         (!_facts)  ||
         ( (node->kind !=
            (uint16_t)D_PARSEGEN_NODE_ORDERED_CHOICE) &&
           (node->kind !=
            (uint16_t)D_PARSEGEN_NODE_UNORDERED_CHOICE) ) )
    {
        return 0;
    }

    struct dj_parse_charset seen = {0};

    d_parse_charset_clear(&seen);

    int32_t cursor = node->child;

    // each alternative's FIRST against the alternatives before it
    while (cursor != D_PARSEGEN_NO_NODE)
    {
        const struct dj_parsegen_node_facts* const child =
            d_parsegen_node_facts_at(_facts,
                                     cursor);

        if (!child)
        {
            return 0;
        }

        // a nullable alternative always matches, so nothing can be dispatched
        // past it whatever its first set says
        if ((child->flags & D_PARSEGEN_FACT_NULLABLE) != 0u)
        {
            if (_conflict)
            {
                *_conflict = cursor;
            }

            return 0;
        }

        // an overlap with an earlier alternative is the conflict
        if (!d_parse_charset_disjoint(&seen,
                                      &child->first))
        {
            if (_conflict)
            {
                *_conflict = cursor;
            }

            return 0;
        }

        d_parse_charset_unite(&seen,
                              &child->first);

        cursor = _grammar->nodes[cursor].next;
    }

    return 1;
}

/*
d_parsegen_choice_head_set
  The choice node's own first set, which analysis already made the union of its
alternatives'.
*/
int
d_parsegen_choice_head_set(
    const struct dj_parsegen_grammar* _grammar,
    const struct dj_parsegen_facts*   _facts,
    int32_t                           _choice,
    struct dj_parse_charset*          _out
)
{
    if (!_out)
    {
        return -1;
    }

    d_parse_charset_clear(_out);

    const struct dj_parsegen_node_facts* const node =
        d_parsegen_node_facts_at(_facts,
                                 _choice);

    if ( (!_grammar) ||
         (!node)     )
    {
        return -1;
    }

    *_out = node->first;

    return 0;
}
