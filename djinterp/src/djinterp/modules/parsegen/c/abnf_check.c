/*******************************************************************************
* djinterp [parsegen]                                               abnf_check.c
*
*   What is checked once every spec of a grammar is read: the core rules
* the specs named are added; every rule named must be defined, and every
* rule extended with `=/` too; analysis then reports what the first
* rule does not reach and what reaches itself before reading anything; and
* a rule that derives itself outright - through a chain of rules every other
* part of which can match nothing - is a warning, since the spec then has
* infinitely many parses of what such a rule matches.
*   The last is found over the rules' "unit" edges: A to B where A's body can
* match exactly what one B matches. Tarjan's algorithm, kept on a stack of its
* own, finds the rules on a cycle of them.
*
*
* path:      /src/djinterp/modules/parsegen/c/abnf_check.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.11
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/parsegen/c/abnf.h"  // corresponding header
// std
#include <stdio.h>   // snprintf
#include <string.h>  // memset
// djinterp
#include "./abnf_internal.h"  // the core rules, reports
#include "../../../../../inc/djinterp/c/memory/arena.h"  // d_arena_init, d_arena_allocate_array
#include "../../../../../inc/djinterp/modules/parsegen/c/analysis.h"  // d_parsegen_analyze, the facts
#include "../../../../../inc/djinterp/modules/parsegen/c/parsegen.h"  // D_PARSEGEN_DIAG_DOMAIN_FRONTEND


// D_INTERNAL_CHECK_NONE
//   macro: "none".
#define D_INTERNAL_CHECK_NONE   0xFFFFFFFFu

/**
 * @brief Adds every core rule the grammar names and does not define, until no
 *        core rule it names is missing; the core rules name each other.
 *
 * @param[in,out] _grammar  the grammar.
 * @param[in,out] _diag     the sink.
 * @return 0 on success; -1 when a core rule could not be added.
 */
static int
d_parsegen_abnf_check_internal_core(
    struct dj_parsegen_grammar* _grammar,
    struct dj_parse_diag_sink*  _diag
)
{
    // the nodes a core rule adds are visited too, as the count grows
    for (uint32_t node = 0u; node < _grammar->node_count; node++)
    {
        const struct dj_parsegen_node* const n = &_grammar->nodes[node];

        // only references can name a core rule
        if (n->kind != (uint16_t)D_PARSEGEN_NODE_REF)
        {
            continue;
        }

        const char* const name = d_parse_pool_string(&_grammar->pool,
                                                     (uint32_t)n->a);

        // a name no rule defines and the core has is added from the core
        if ( (d_parsegen_rule_index(_grammar,
                                    name) < 0)               &&
             (d_parsegen_abnf_internal_core(_grammar,
                                            name,
                                            _diag) < 0) )
        {
            return -1;
        }
    }

    return 0;
}

/**
 * @brief Reports every reference to a rule nobody defined, where it was
 *        written.
 *
 * @param[in]     _grammar  the grammar.
 * @param[in,out] _diag     the sink.
 * @return The number of such references.
 */
static uint32_t
d_parsegen_abnf_check_internal_undefined(
    const struct dj_parsegen_grammar* _grammar,
    struct dj_parse_diag_sink*        _diag
)
{
    uint32_t count        = 0u;
    char     message[160] = {0};

    // every reference must name a rule the grammar defines
    for (uint32_t node = 0u; node < _grammar->node_count; node++)
    {
        const struct dj_parsegen_node* const n = &_grammar->nodes[node];

        if (n->kind != (uint16_t)D_PARSEGEN_NODE_REF)
        {
            continue;
        }

        const char* const name = d_parse_pool_string(&_grammar->pool,
                                                     (uint32_t)n->a);

        // a defined name is fine
        if (d_parsegen_rule_index(_grammar,
                                  name) >= 0)
        {
            continue;
        }

        (void)snprintf(message,
                       sizeof(message),
                       "the rule `%.100s` is named and never defined",
                       name);
        d_parsegen_abnf_internal_report(_diag,
                                        (int)D_PARSE_SEVERITY_ERROR,
                                        (int)D_PARSEGEN_DIAG_ABNF_UNDEFINED,
                                        NULL,
                                        n->source,
                                        n->offset,
                                        n->length,
                                        message);
        count++;
    }

    return count;
}

/**
 * @brief Zeroed storage from an arena.
 *
 * @param[in,out] _arena   the arena.
 * @param[in]     _count   the entries.
 * @param[in]     _stride  an entry's size.
 * @return The storage, or NULL.
 */
static void*
d_parsegen_abnf_check_internal_alloc(
    struct dj_arena* _arena,
    uint32_t         _count,
    size_t           _stride
)
{
    const size_t count = (_count > 0u) ? _count : 1u;
    void* const  data  = d_arena_allocate_array(_arena,
                                                count,
                                                _stride,
                                                8u);

    // scratch starts zeroed
    if (data != NULL)
    {
        memset(data,
               0,
               count * _stride);
    }

    return data;
}

/**
 * @brief Facts sized for a grammar, from an arena.
 *
 * @param[in]     _grammar  the grammar.
 * @param[in,out] _arena    the arena.
 * @param[in,out] _facts    the facts to set up.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_parsegen_abnf_check_internal_facts(
    const struct dj_parsegen_grammar* _grammar,
    struct dj_arena*                  _arena,
    struct dj_parsegen_facts*         _facts
)
{
    const uint32_t nodes      =
        (_grammar->node_count > 0u) ? _grammar->node_count
                                    : 1u;
    const uint32_t rules      =
        (_grammar->rule_count > 0u) ? _grammar->rule_count
                                    : 1u;
    void* const    node_facts = d_parsegen_abnf_check_internal_alloc(
                                    _arena,
                                    nodes,
                                    sizeof(struct dj_parsegen_node_facts));
    void* const    rule_facts = d_parsegen_abnf_check_internal_alloc(
                                    _arena,
                                    rules,
                                    sizeof(struct dj_parsegen_rule_facts));
    void* const    work       =
        d_parsegen_abnf_check_internal_alloc(_arena,
                                             rules * 2u,
                                             sizeof(uint32_t));
    void* const    mark       = d_parsegen_abnf_check_internal_alloc(_arena,
                                                                     rules,
                                                                     1u);
    void* const    stack      =
        d_parsegen_abnf_check_internal_alloc(_arena,
                                             nodes,
                                             sizeof(int32_t));

    if ( (!node_facts)  ||
         (!rule_facts)  ||
         (!work)        ||
         (!mark)        ||
         (!stack) )
    {
        return -1;
    }

    d_parsegen_facts_init(_facts,
                          (struct dj_parsegen_node_facts*)node_facts,
                          nodes,
                          (struct dj_parsegen_rule_facts*)rule_facts,
                          rules,
                          (uint32_t*)work,
                          (uint8_t*)mark,
                          (int32_t*)stack);

    return 0;
}

// dj_parsegen_internal_abnf_cycles
//   struct: the unit edges, by rule, and Tarjan's state over them.
struct dj_parsegen_internal_abnf_cycles
{
    const struct dj_parsegen_grammar* g;
    const struct dj_parsegen_facts*   facts;
    uint32_t*                         from;
    uint32_t*                         to;
    uint32_t                          edge_count;
    uint32_t                          edge_capacity;
    uint32_t*                         index;
    uint32_t*                         order;
    uint32_t*                         low;
    uint32_t*                         stack;
    uint32_t*                         calls;
    uint32_t*                         cursor;
    unsigned char*                    on_stack;
    unsigned char*                    cyclic;
};

/**
 * @brief Whether analysis found a node can match nothing.
 *
 * @param[in] _cycles  the state.
 * @param[in] _node    the node.
 * @return 1 if it can; 0 otherwise.
 */
static int
d_parsegen_abnf_check_internal_nullable(
    const struct dj_parsegen_internal_abnf_cycles* _cycles,
    int32_t                                        _node
)
{
    const struct dj_parsegen_node_facts* const facts =
        d_parsegen_node_facts_at(_cycles->facts,
                                 _node);

    return ( (facts != NULL) &&
             ((facts->flags & D_PARSEGEN_FACT_NULLABLE) != 0u) ) ? 1 : 0;
}

/**
 * @brief Pushes the parts of a node through which the node can match exactly
 *        what one rule matches: every alternative; the one part of a sequence
 *        that cannot match nothing, or every part when all can; a repeated part
 *        when one copy, or any number of copies of a part that can match
 *        nothing, may be all.
 *
 * @param[in]     _cycles  the state.
 * @param[in]     _node    the node.
 * @param[in,out] _stack   the walk's stack.
 * @param[in,out] _depth   its depth; updated.
 * @param[in]     _room    its capacity.
 */
static void
d_parsegen_abnf_check_internal_unit(
    const struct dj_parsegen_internal_abnf_cycles* _cycles,
    int32_t                                        _node,
    int32_t*                                       _stack,
    uint32_t*                                      _depth,
    uint32_t                                       _room
)
{
    const struct dj_parsegen_node* const n     = &_cycles->g->nodes[_node];
    int32_t                              only  = D_PARSEGEN_NO_NODE;
    uint32_t                             solid = 0u;

    // a sequence derives one of its members alone when every other can be empty
    if (n->kind == (uint16_t)D_PARSEGEN_NODE_SEQUENCE)
    {
        for (int32_t c = n->child;
             c != D_PARSEGEN_NO_NODE;
             c = _cycles->g->nodes[c].next)
        {
            if (!d_parsegen_abnf_check_internal_nullable(_cycles,
                                                         c))
            {
                only = c;
                solid++;
            }
        }

        // exactly one member that cannot be empty: the unit edge goes through
        // it
        if (solid == 1u)
        {
            _stack[(*_depth)++] = only;

            return;
        }
    }

    // a repetition of at most zero, or of two or more of a member that cannot
    // be empty, is no unit
    if ( (n->kind == (uint16_t)D_PARSEGEN_NODE_REPEAT)                 &&
         ( ((uint32_t)n->b == 0u)                                    ||
           ( ((uint32_t)n->a > 1u)                                   &&
             (!d_parsegen_abnf_check_internal_nullable(_cycles,
                                                       n->child)) ) ) )
    {
        return;
    }

    // nor is a sequence of two or more such members, or any kind not listed
    if ( (solid > 1u)                                                   ||
         ( (n->kind != (uint16_t)D_PARSEGEN_NODE_SEQUENCE)          &&
           (n->kind != (uint16_t)D_PARSEGEN_NODE_UNORDERED_CHOICE)  &&
           (n->kind != (uint16_t)D_PARSEGEN_NODE_ORDERED_CHOICE)    &&
           (n->kind != (uint16_t)D_PARSEGEN_NODE_REPEAT)            &&
           (n->kind != (uint16_t)D_PARSEGEN_NODE_CAPTURE)           &&
           (n->kind != (uint16_t)D_PARSEGEN_NODE_HANDLE) )              )
    {
        return;
    }

    // every child of what is left can derive the node alone
    for (int32_t c = n->child;
         ( (c != D_PARSEGEN_NO_NODE) &&
           (*_depth < _room) );
         c = _cycles->g->nodes[c].next)
    {
        _stack[(*_depth)++] = c;
    }

    return;
}

/**
 * @brief Every rule's unit edges, gathered by walking its body.
 *
 * @param[in,out] _cycles  the state, its arrays allocated.
 * @param[in,out] _stack   scratch of the node count.
 */
static void
d_parsegen_abnf_check_internal_edges(
    struct dj_parsegen_internal_abnf_cycles* _cycles,
    int32_t*                                 _stack
)
{
    const struct dj_parsegen_grammar* const g = _cycles->g;

    // each rule's body walked for the rules it can derive alone
    for (uint32_t rule = 0u; rule < g->rule_count; rule++)
    {
        uint32_t depth = 0u;

        if (g->rules[rule].body == D_PARSEGEN_NO_NODE)
        {
            continue;
        }

        _stack[depth++] = g->rules[rule].body;

        // a reference ends a path: its rule is a unit edge of this one
        while (depth > 0u)
        {
            const int32_t node = _stack[--depth];
            const struct dj_parsegen_node* const n = &g->nodes[node];

            if (n->kind != (uint16_t)D_PARSEGEN_NODE_REF)
            {
                d_parsegen_abnf_check_internal_unit(_cycles,
                                                    node,
                                                    _stack,
                                                    &depth,
                                                    g->node_count);

                continue;
            }

            const int32_t target =
                d_parsegen_rule_index(g,
                                      d_parse_pool_string(&g->pool,
                                                          (uint32_t)n->a));

            // an edge to a rule, where there is room
            if ( (target >= 0)                                       &&
                 (_cycles->edge_count < _cycles->edge_capacity)      )
            {
                _cycles->from[_cycles->edge_count] = rule;
                _cycles->to[_cycles->edge_count++] = (uint32_t)target;
            }
        }
    }

    return;
}

/**
 * @brief Tarjan's algorithm from one rule, iteratively: marks every rule on a
 *        cycle of unit edges - in a component of more than one rule, or with an
 *        edge to itself.
 *
 * @param[in,out] _cycles  the state, its edges indexed.
 * @param[in]     _root    the rule to start from; not yet visited.
 * @param[in,out] _clock   the visit counter; updated.
 */
static void
d_parsegen_abnf_check_internal_tarjan(
    struct dj_parsegen_internal_abnf_cycles* _cycles,
    uint32_t                                 _root,
    uint32_t*                                _clock
)
{
    uint32_t calls = 0u;
    uint32_t held  = 0u;

    _cycles->calls[calls++] = _root;

    // strongly connected components by Tarjan's method, without recursion
    while (calls > 0u)
    {
        const uint32_t v = _cycles->calls[calls - 1u];

        // a rule entered: numbered, and on the stack
        if (_cycles->low[v] == D_INTERNAL_CHECK_NONE)
        {
            _cycles->low[v]        = (*_clock)++;
            _cycles->cursor[v]     = _cycles->index[v];
            _cycles->stack[held++] = v;
            _cycles->on_stack[v]   = 1u;
            _cycles->order[v]      = _cycles->low[v];
        }

        // its next edge: a rule not yet entered is called, and one still on
        // the stack lowers v's number
        if (_cycles->cursor[v] < _cycles->index[v + 1u])
        {
            const uint32_t w = _cycles->to[_cycles->cursor[v]++];

            // a rule that derives itself alone is a cycle on its own
            if (w == v)
            {
                _cycles->cyclic[v] = 1u;
            }
            else if (_cycles->low[w] == D_INTERNAL_CHECK_NONE)
            {
                _cycles->calls[calls++] = w;
            }
            else if ( (_cycles->on_stack[w]) &&
                      (_cycles->order[w] < _cycles->low[v]) )
            {
                _cycles->low[v] = _cycles->order[w];
            }

            continue;
        }

        calls--;

        // back in the caller: the callee's low number lowers the caller's
        if (calls > 0u)
        {
            const uint32_t parent = _cycles->calls[calls - 1u];

            _cycles->low[parent] = (_cycles->low[v] < _cycles->low[parent])
                                   ? _cycles->low[v] : _cycles->low[parent];
        }

        // a component's root pops the component; one of two or more rules is a
        // cycle
        if (_cycles->low[v] == _cycles->order[v])
        {
            const int many = (_cycles->stack[held - 1u] != v);
            uint32_t  w    = D_INTERNAL_CHECK_NONE;

            // pop down to the root, marking each rule
            do
            {
                w = _cycles->stack[--held];
                _cycles->on_stack[w] = 0u;
                _cycles->cyclic[w]  |= (unsigned char)many;
            }
            while (w != v);
        }
    }

    return;
}

/**
 * @brief Gives the cycle search its arrays.
 *
 * @param[in,out] _cycles  the state, its grammar set.
 * @param[in,out] _arena   scratch.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_parsegen_abnf_check_internal_cycles_arrays(
    struct dj_parsegen_internal_abnf_cycles* _cycles,
    struct dj_arena*                         _arena
)
{
    const uint32_t rules = _cycles->g->rule_count;
    const uint32_t nodes = _cycles->g->node_count;

    _cycles->from     =
        (uint32_t*)d_parsegen_abnf_check_internal_alloc(_arena,
                                                        nodes,
                                                        4u);
    _cycles->to       =
        (uint32_t*)d_parsegen_abnf_check_internal_alloc(_arena,
                                                        nodes,
                                                        4u);
    _cycles->index    =
        (uint32_t*)d_parsegen_abnf_check_internal_alloc(_arena,
                                                        rules + 1u,
                                                        4u);
    _cycles->order    =
        (uint32_t*)d_parsegen_abnf_check_internal_alloc(_arena,
                                                        rules,
                                                        4u);
    _cycles->low      =
        (uint32_t*)d_parsegen_abnf_check_internal_alloc(_arena,
                                                        rules,
                                                        4u);
    _cycles->stack    =
        (uint32_t*)d_parsegen_abnf_check_internal_alloc(_arena,
                                                        rules,
                                                        4u);
    _cycles->calls    =
        (uint32_t*)d_parsegen_abnf_check_internal_alloc(_arena,
                                                        rules,
                                                        4u);
    _cycles->cursor   =
        (uint32_t*)d_parsegen_abnf_check_internal_alloc(_arena,
                                                        rules,
                                                        4u);
    _cycles->on_stack =
        (unsigned char*)d_parsegen_abnf_check_internal_alloc(_arena,
                                                             rules,
                                                             1u);
    _cycles->cyclic   =
        (unsigned char*)d_parsegen_abnf_check_internal_alloc(_arena,
                                                             rules,
                                                             1u);

    if ( (!_cycles->from)      ||
         (!_cycles->to)        ||
         (!_cycles->index)     ||
         (!_cycles->order)     ||
         (!_cycles->low)       ||
         (!_cycles->stack)     ||
         (!_cycles->calls)     ||
         (!_cycles->cursor)    ||
         (!_cycles->on_stack)  ||
         (!_cycles->cyclic) )
    {
        return -1;
    }

    return 0;
}

/**
 * @brief Warns of every rule that derives itself outright.
 *
 * @param[in]     _grammar  the grammar, resolved.
 * @param[in]     _facts    its facts.
 * @param[in,out] _arena    scratch.
 * @param[in,out] _diag     the sink.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_parsegen_abnf_check_internal_cycles(
    const struct dj_parsegen_grammar* _grammar,
    const struct dj_parsegen_facts*   _facts,
    struct dj_arena*                  _arena,
    struct dj_parse_diag_sink*        _diag
)
{
    struct dj_parsegen_internal_abnf_cycles cycles       = {0};
    const uint32_t                          rules        = _grammar->rule_count;
    const uint32_t                          nodes        = _grammar->node_count;
    int32_t* const                          stack        =
        (int32_t*)d_parsegen_abnf_check_internal_alloc(_arena,
                                                       nodes,
                                                       sizeof(int32_t));
    uint32_t                                clock        = 0u;
    char                                    message[200] = {0};

    memset(&cycles,
           0,
           sizeof(cycles));
    cycles.g             = _grammar;
    cycles.facts         = _facts;
    cycles.edge_capacity = nodes;

    if ( (!stack) ||
         (d_parsegen_abnf_check_internal_cycles_arrays(&cycles,
                                                       _arena) != 0) )
    {
        return -1;
    }

    d_parsegen_abnf_check_internal_edges(&cycles,
                                         stack);

    // the edges by rule: counted, summed, then placed (`to` re-sorted)
    for (uint32_t e = 0u; e < cycles.edge_count; e++)
    {
        cycles.index[cycles.from[e] + 1u]++;
    }

    // the edges counted per rule, turned into each rule's first edge
    for (uint32_t r = 0u; r < rules; r++)
    {
        cycles.index[r + 1u] += cycles.index[r];
        cycles.cursor[r]      = cycles.index[r];
        cycles.low[r]         = D_INTERNAL_CHECK_NONE;
    }

    // each edge into its rule's slots
    for (uint32_t e = 0u; e < cycles.edge_count; e++)
    {
        ((uint32_t*)stack)[cycles.cursor[cycles.from[e]]++] = cycles.to[e];
    }

    memcpy(cycles.to,
           stack,
           (size_t)cycles.edge_count * 4u);

    // each rule not yet entered starts a search
    for (uint32_t r = 0u; r < rules; r++)
    {
        if (cycles.low[r] == D_INTERNAL_CHECK_NONE)
        {
            d_parsegen_abnf_check_internal_tarjan(&cycles,
                                                  r,
                                                  &clock);
        }
    }

    for (uint32_t r = 0u; r < rules; r++)
    {
        const struct dj_parsegen_rule* const rule = &_grammar->rules[r];

        // only rules on a cycle are reported
        if (!cycles.cyclic[r])
        {
            continue;
        }

        (void)snprintf(message,
                       sizeof(message),
                       "the rule `%.100s` derives itself, so what it matches "
                       "has infinitely many parses",
                       d_parse_pool_string(&_grammar->pool,
                                           rule->name));
        d_parsegen_abnf_internal_report(_diag,
                                        (int)D_PARSE_SEVERITY_WARNING,
                                        (int)D_PARSEGEN_DIAG_ABNF_CYCLE,
                                        NULL,
                                        rule->source,
                                        rule->offset,
                                        rule->length,
                                        message);
    }

    return 0;
}

/**
 * @brief Analysis's reports - unreachable rules, left recursion, rules that can
 *        never match - and the cycle check, with scratch from an arena.
 *
 * @param[in,out] _grammar  the grammar, resolved.
 * @param[in,out] _arena    the arena.
 * @param[in,out] _diag     the sink.
 * @return 0 on success; -1 when analysis found the grammar unusable (reported)
 *         or the arena refused.
 */
static int
d_parsegen_abnf_check_internal_analyze(
    struct dj_parsegen_grammar* _grammar,
    struct dj_arena*            _arena,
    struct dj_parse_diag_sink*  _diag
)
{
    struct dj_parsegen_facts facts = {0};

    if (d_parsegen_abnf_check_internal_facts(_grammar,
                                             _arena,
                                             &facts) != 0)
    {
        d_parsegen_abnf_internal_report(_diag,
                                        (int)D_PARSE_SEVERITY_ERROR,
                                        (int)D_PARSEGEN_DIAG_ABNF_NO_MEMORY,
                                        NULL,
                                        0u,
                                        0u,
                                        0u,
                                        "the checks could not have their "
                                        "storage");

        return -1;
    }

    const int analyzed = d_parsegen_analyze(_grammar,
                                            &facts,
                                            _diag);

    if (d_parsegen_abnf_check_internal_cycles(_grammar,
                                              &facts,
                                              _arena,
                                              _diag) != 0)
    {
        return -1;
    }

    return (analyzed != 0) ? -1 : 0;
}

/*
d_parsegen_abnf_finish
  The core rules first, unless asked not to; then rules named and never defined,
composition's pending rules, and resolution, any of which stops it; then
analysis and the unit-cycle check, in an arena of its own when none is given.
*/
int
d_parsegen_abnf_finish(
    struct dj_parsegen_grammar*            _grammar,
    const struct dj_parsegen_abnf_options* _options,
    struct dj_arena*                       _arena,
    struct dj_parse_diag_sink*             _diag
)
{
    if (!_grammar)
    {
        return -1;
    }

    // the core rules the spec names but does not define, unless left out
    if ( ( (_options == NULL) ||
           ((_options->flags & D_PARSEGEN_ABNF_NO_CORE) == 0u) ) &&
         (d_parsegen_abnf_check_internal_core(_grammar,
                                              _diag) != 0)       )
    {
        return -1;
    }

    // a reference to nothing, or a rule only ever extended, ends it here
    if ( (d_parsegen_abnf_check_internal_undefined(_grammar,
                                                   _diag) > 0u)  ||
         (d_parsegen_grammar_compose_check(_grammar,
                                           _diag) != 0)          ||
         (d_parsegen_grammar_resolve(_grammar,
                                     _diag) != 0)                )
    {
        return -1;
    }

    struct dj_arena own    = {0};
    int             result = 0;

    // the checks need an arena: the caller's, or one of their own
    if (!_arena)
    {
        const struct dj_arena_config config = d_arena_config_default();

        if (d_arena_init(&own,
                         &config) != D_MEM_OK)
        {
            return -1;
        }
    }

    result =
        d_parsegen_abnf_check_internal_analyze(_grammar,
                                               (_arena != NULL) ? _arena : &own,
                                               _diag);

    // an arena of their own is released
    if (!_arena)
    {
        d_arena_release(&own);
    }

    return result;
}

/**
 * @brief The frontend's read: one spec, read and checked.
 *
 * @param[in]     _ctx      the options, or NULL.
 * @param[in]     _text     the spec.
 * @param[in]     _length   its length.
 * @param[in]     _source   its name.
 * @param[in,out] _grammar  the grammar.
 * @param[in,out] _diag     the sink.
 * @return 0 on success; -1 otherwise.
 */
static int
d_parsegen_abnf_internal_frontend_read(
    void*                       _ctx,
    const char*                 _text,
    size_t                      _length,
    const char*                 _source,
    struct dj_parsegen_grammar* _grammar,
    struct dj_parse_diag_sink*  _diag
)
{
    const struct dj_parsegen_abnf_options* const options =
        (const struct dj_parsegen_abnf_options*)_ctx;
    const int read = d_parsegen_abnf_read(_grammar,
                                          _text,
                                          _length,
                                          _source,
                                          options,
                                          _diag);

    // a spec with errors is still checked, for every report at once
    return ( (d_parsegen_abnf_finish(_grammar,
                                     options,
                                     NULL,
                                     _diag) != 0) ||
             (read != 0) ) ? -1 : 0;
}

// dj_parsegen_abnf_ops
//   constant: the ABNF frontend's operations table.
const struct dj_parsegen_frontend_ops dj_parsegen_abnf_ops =
{
    (uint32_t)sizeof(struct dj_parsegen_frontend_ops),
    d_parsegen_abnf_internal_frontend_read
};

/*
d_parsegen_abnf_stage
  A stage record filled field by field: name, summary, kind, what it provides
and rejects, and its operations table.
*/
struct dj_parsegen_stage
d_parsegen_abnf_stage(void)
{
    struct dj_parsegen_stage stage = {0};

    memset(&stage,
           0,
           sizeof(stage));

    stage.name     = "abnf";
    stage.summary  = "ABNF (RFC 5234, RFC 7405) to the neutral grammar";
    stage.kind     = (uint32_t)D_PARSEGEN_STAGE_FRONTEND;
    stage.provides = D_PARSEGEN_UNORDERED_CHOICE |
                     D_PARSEGEN_BOUNDED_REPEAT   |
                     D_PARSEGEN_EMPTY_PRODUCTION |
                     D_PARSEGEN_LITERAL_STRING   |
                     D_PARSEGEN_CHARACTER_CLASS  |
                     D_PARSEGEN_CASE_INSENSITIVE |
                     D_PARSEGEN_UNICODE;
    stage.table    = &dj_parsegen_abnf_ops;
    stage.ctx      = NULL;

    return stage;
}
