/*******************************************************************************
* djinterp [parsegen]                                                  compose.c
*
*   Definitions for grammar.h's side tables - terminals, sources, declared
* conflicts - and for composition: one grammar built from several sources.
*
*
* path:      /src/djinterp/modules/parsegen/c/compose.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.12
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/parsegen/c/grammar.h"  // corresponding header
// std
#include <stdio.h>   // snprintf
#include <string.h>  // strcmp, strlen
#if (D_INTERNAL_PARSEGEN_GRAMMAR_HEAP == 1)
#include <stdlib.h>  // free
#endif  // D_INTERNAL_PARSEGEN_GRAMMAR_HEAP
// djinterp
#include "../../../../../inc/djinterp/modules/parse/c/storage.h"  // d_parse_grow, the shared growth policy


// D_INTERNAL_COMPOSE_MESSAGE
//   macro: the size of the buffer a diagnostic is composed in.
#define D_INTERNAL_COMPOSE_MESSAGE  224u

#if (D_INTERNAL_PARSEGEN_GRAMMAR_HEAP == 1)

/**
 * @brief Makes room in one of a grammar's side tables.
 *
 * @note The three tables are owned together: a grammar whose tables a caller
 *       bound never allocates one, and a grammar that bound none allocates all
 *       three as it needs them, whoever owns its nodes - which is what lets a
 *       fixed-storage grammar declare terminals in a build that has a heap.
 *
 * @param[in,out] _grammar   the grammar.
 * @param[in,out] _data      the table's storage.
 * @param[in,out] _capacity  in, its capacity; out, its capacity afterwards.
 * @param[in]     _needed    the entries it must hold.
 * @param[in]     _stride    the size of one entry.
 * @return The storage to use, or NULL when the table cannot hold _needed
 *         entries.
 */
static void*
d_parsegen_compose_internal_grow(
    struct dj_parsegen_grammar* _grammar,
    void*                       _data,
    uint32_t*                   _capacity,
    uint32_t                    _needed,
    uint32_t                    _stride
)
{
    // room enough already
    if (*_capacity >= _needed)
    {
        return _data;
    }

    const int owned =
        ( ((_grammar->flags & D_PARSEGEN_GRAMMAR_OWNS_TABLES) != 0u) ||
          ( (_grammar->terminals == NULL)  &&
            (_grammar->sources == NULL)    &&
            (_grammar->expects == NULL) ) );

    void* const grown = d_parse_grow(_data,
                                     _capacity,
                                     _needed,
                                     _stride,
                                     owned);

    // the grammar owns what it grew, and frees it on release
    if (grown != NULL)
    {
        _grammar->flags |= (uint8_t)D_PARSEGEN_GRAMMAR_OWNS_TABLES;
    }

    return grown;
}

#else

/**
 * @brief Makes room in one of a grammar's side tables: without the grammar's
 *        heap, only the room it has.
 *
 * @param[in] _grammar   the grammar.
 * @param[in] _data      the table's storage.
 * @param[in] _capacity  its capacity.
 * @param[in] _needed    the entries it must hold.
 * @param[in] _stride    the size of one entry.
 * @return The storage, or NULL when the table cannot hold _needed entries.
 */
static void*
d_parsegen_compose_internal_grow(
    struct dj_parsegen_grammar* _grammar,
    void*                       _data,
    uint32_t*                   _capacity,
    uint32_t                    _needed,
    uint32_t                    _stride
)
{
    (void)_grammar;
    (void)_stride;

    return (*_capacity >= _needed) ? _data : NULL;
}

#endif  // D_INTERNAL_PARSEGEN_GRAMMAR_HEAP

/**
 * @brief Emits one composition diagnostic at a node's span, naming a rule.
 *
 * @param[in]     _grammar  the grammar.
 * @param[in,out] _diag     the sink; may be NULL.
 * @param[in]     _code     a dj_parsegen_grammar_diag code.
 * @param[in]     _node     the node the span is taken from; may name none.
 * @param[in]     _format   a format with one %s, the rule's name.
 * @param[in]     _name     the rule's name.
 */
static void
d_parsegen_compose_internal_report(
    const struct dj_parsegen_grammar* _grammar,
    struct dj_parse_diag_sink*        _diag,
    int                               _code,
    int32_t                           _node,
    const char*                       _format,
    const char*                       _name
)
{
    char                                 message[D_INTERNAL_COMPOSE_MESSAGE] =
        {0};
    const struct dj_parsegen_node* const node = d_parsegen_node_at(_grammar,
                                                                   _node);
    struct dj_parse_span                 span = d_parse_span_unknown();

    // a node's place in its source, where the node is known
    if (node)
    {
        span        = d_parse_span_make(node->offset,
                                        node->length);
        span.source = node->source;
    }

    (void)snprintf(message,
                   sizeof(message),
                   _format,
                   _name);

    (void)d_parse_diag_emit(_diag,
                            (int)D_PARSE_SEVERITY_ERROR,
                            (uint16_t)D_PARSEGEN_DIAG_DOMAIN_GRAMMAR,
                            (uint16_t)_code,
                            span,
                            message);

    return;
}

/*
d_parsegen_grammar_bind_tables
  On a heap build, tables the grammar owned are freed first, so binding twice
leaks nothing; the bound arrays then stand in with their capacities, the counts
start at 0, and the grammar stops owning them.
*/
void
d_parsegen_grammar_bind_tables(
    struct dj_parsegen_grammar* _grammar,
    uint32_t*                   _terminals,
    uint32_t                    _terminal_capacity,
    struct dj_parsegen_source*  _sources,
    uint32_t                    _source_capacity,
    struct dj_parsegen_expect*  _expects,
    uint32_t                    _expect_capacity
)
{
    if (!_grammar)
    {
        return;
    }

#if (D_INTERNAL_PARSEGEN_GRAMMAR_HEAP == 1)
    // tables this grammar allocated are given back before they are replaced
    if ((_grammar->flags & D_PARSEGEN_GRAMMAR_OWNS_TABLES) != 0u)
    {
        free(_grammar->terminals);
        free(_grammar->sources);
        free(_grammar->expects);
    }
#endif  // D_INTERNAL_PARSEGEN_GRAMMAR_HEAP

    _grammar->terminals         = _terminals;
    _grammar->terminal_count    = 0u;
    _grammar->terminal_capacity = (_terminals != NULL)
                                  ? _terminal_capacity
                                  : 0u;
    _grammar->sources           = _sources;
    _grammar->source_count      = 0u;
    _grammar->source_capacity   = (_sources != NULL) ? _source_capacity : 0u;
    _grammar->expects           = _expects;
    _grammar->expect_count      = 0u;
    _grammar->expect_capacity   = (_expects != NULL) ? _expect_capacity : 0u;
    _grammar->source            = 0u;
    _grammar->flags             = (uint8_t)(_grammar->flags &
                                            ~D_PARSEGEN_GRAMMAR_OWNS_TABLES);

    return;
}

/*
d_parsegen_terminal_find
  The name is looked up in the pool first: a name the pool never saw names no
terminal, and a found one is a word to compare. The table is then scanned in
declaration order.
*/
int32_t
d_parsegen_terminal_find(
    const struct dj_parsegen_grammar* _grammar,
    const char*                       _name
)
{
    if ( (!_grammar) ||
         (!_name)    )
    {
        return -1;
    }

    // a name never interned cannot be a terminal's
    const uint32_t interned = d_parse_pool_find(&_grammar->pool,
                                                _name,
                                                (uint32_t)strlen(_name) + 1u);

    // a name the pool could not take names no terminal
    if (interned == D_PARSE_POOL_NONE)
    {
        return -1;
    }

    // the terminal the name is interned as
    for (uint32_t index = 0u; index < _grammar->terminal_count; index++)
    {
        if (_grammar->terminals[index] == interned)
        {
            return (int32_t)index;
        }
    }

    return -1;
}

/*
d_parsegen_terminal_declare
  Finds first, so a name declared twice is one terminal; otherwise the table
grows through the compose helper and the name is interned.
*/
int32_t
d_parsegen_terminal_declare(
    struct dj_parsegen_grammar* _grammar,
    const char*                 _name
)
{
    if ( (!_grammar)         ||
         (!_name)            ||
         (_name[0] == '\0')  )
    {
        return -1;
    }

    const int32_t existing = d_parsegen_terminal_find(_grammar,
                                                      _name);

    // a terminal declared once is the same terminal after
    if (existing >= 0)
    {
        return existing;
    }

    void* const grown =
        d_parsegen_compose_internal_grow(_grammar,
                                         _grammar->terminals,
                                         &_grammar->terminal_capacity,
                                         _grammar->terminal_count + 1u,
                                         (uint32_t)sizeof(uint32_t));

    if (!grown)
    {
        return -1;
    }

    _grammar->terminals = (uint32_t*)grown;

    const uint32_t interned = d_parse_pool_intern_string(&_grammar->pool,
                                                         _name);

    if (interned == D_PARSE_POOL_NONE)
    {
        return -1;
    }

    _grammar->terminals[_grammar->terminal_count] = interned;

    return (int32_t)_grammar->terminal_count++;
}

/*
d_parsegen_token_named
  Declares, then makes a TOKEN node for the id; a refused declaration gives
D_PARSEGEN_NO_NODE.
*/
int32_t
d_parsegen_token_named(
    struct dj_parsegen_grammar* _grammar,
    const char*                 _name
)
{
    const int32_t id = d_parsegen_terminal_declare(_grammar,
                                                   _name);

    if (id < 0)
    {
        return D_PARSEGEN_NO_NODE;
    }

    return d_parsegen_token(_grammar,
                            (uint32_t)id);
}

/*
d_parsegen_grammar_source
  The declared sources are searched by name: a known one takes the priority
given and becomes current, a new one is appended. Ids are kept within sixteen
bits, since a rule stores its source's id there.
*/
int32_t
d_parsegen_grammar_source(
    struct dj_parsegen_grammar* _grammar,
    const char*                 _name,
    int32_t                     _priority
)
{
    if (!_grammar)
    {
        return -1;
    }

    if ( (!_name)            ||
         (_name[0] == '\0')  )
    {
        _grammar->source = 0u;

        return 0;
    }

    // a source already named is the one returned
    for (uint32_t index = 0u; index < _grammar->source_count; index++)
    {
        if (strcmp(d_parse_pool_string(&_grammar->pool,
                                       _grammar->sources[index].name),
                   _name) == 0)
        {
            _grammar->sources[index].priority = _priority;
            _grammar->source                  = index + 1u;

            return (int32_t)(index + 1u);
        }
    }

    // a source id is stored in sixteen bits beside a rule
    if (_grammar->source_count >= 0xFFFEu)
    {
        return -1;
    }

    void* const grown = d_parsegen_compose_internal_grow(
                            _grammar,
                            _grammar->sources,
                            &_grammar->source_capacity,
                            _grammar->source_count + 1u,
                            (uint32_t)sizeof(struct dj_parsegen_source));

    if (!grown)
    {
        return -1;
    }

    _grammar->sources = (struct dj_parsegen_source*)grown;

    const uint32_t interned = d_parse_pool_intern_string(&_grammar->pool,
                                                         _name);

    if (interned == D_PARSE_POOL_NONE)
    {
        return -1;
    }

    _grammar->sources[_grammar->source_count].name     = interned;
    _grammar->sources[_grammar->source_count].priority = _priority;
    _grammar->source_count++;
    _grammar->source = _grammar->source_count;

    return (int32_t)_grammar->source;
}

/*
d_parsegen_grammar_use_source
  Checks the id is one declared, or 0, and makes it current.
*/
int
d_parsegen_grammar_use_source(
    struct dj_parsegen_grammar* _grammar,
    uint32_t                    _source
)
{
    // source 0 is the grammar itself; any other must exist
    if ( (!_grammar)                           ||
         (_source > _grammar->source_count)    )
    {
        return -1;
    }

    _grammar->source = _source;

    return 0;
}

/*
d_parsegen_source_name
  Source 0 and an id past the declared ones give the empty string; any other is
the pool's string for its name.
*/
const char*
d_parsegen_source_name(
    const struct dj_parsegen_grammar* _grammar,
    uint32_t                          _source
)
{
    if ( (!_grammar)                         ||
         (_source == 0u)                     ||
         (_source > _grammar->source_count)  )
    {
        return "";
    }

    return d_parse_pool_string(&_grammar->pool,
                               _grammar->sources[_source - 1u].name);
}

/*
d_parsegen_source_priority
  Source 0 and an id past the declared ones give 0.
*/
int32_t
d_parsegen_source_priority(
    const struct dj_parsegen_grammar* _grammar,
    uint32_t                          _source
)
{
    if ( (!_grammar)                         ||
         (_source == 0u)                     ||
         (_source > _grammar->source_count)  )
    {
        return 0;
    }

    return _grammar->sources[_source - 1u].priority;
}

/**
 * @brief Empties a choice node whose members now belong to another, so that
 *        nothing walking the arena counts them twice.
 *
 * @param[in,out] _grammar  the grammar.
 * @param[in]     _node     the choice node left behind.
 */
static void
d_parsegen_compose_internal_orphan(
    struct dj_parsegen_grammar* _grammar,
    int32_t                     _node
)
{
    _grammar->nodes[_node].kind  = (uint16_t)D_PARSEGEN_NODE_EMPTY;
    _grammar->nodes[_node].child = D_PARSEGEN_NO_NODE;

    return;
}

/**
 * @brief Adds an alternative to a rule's body, which becomes an unordered
 *        choice if it is not one already.
 *
 * @note An alternative that is itself an unordered choice is spliced in member
 *       by member, so `=/ a / b` and two `=/` lines give one flat choice - one
 *       production per member when lowered.
 *
 * @param[in,out] _grammar      the grammar.
 * @param[in]     _rule         the rule's index.
 * @param[in]     _alternative  the node to add; its `next` must be free.
 * @return 0 on success; -1 when a node could not be built.
 */
static int
d_parsegen_compose_internal_append(
    struct dj_parsegen_grammar* _grammar,
    uint32_t                    _rule,
    int32_t                     _alternative
)
{
    struct dj_parsegen_node* const added = &_grammar->nodes[_alternative];
    const int32_t                  first =
        (added->kind == (uint16_t)D_PARSEGEN_NODE_UNORDERED_CHOICE)
        ? added->child
        : _alternative;
    int32_t                        body  = _grammar->rules[_rule].body;

    // a spliced choice leaves its node behind, emptied
    if (first != _alternative)
    {
        d_parsegen_compose_internal_orphan(_grammar,
                                           _alternative);
    }

    // a body that is not yet a choice becomes the first member of one
    if (_grammar->nodes[body].kind !=
        (uint16_t)D_PARSEGEN_NODE_UNORDERED_CHOICE)
    {
        const int32_t pair[2] = { body, first };
        const int32_t choice  = d_parsegen_unordered(_grammar,
                                                     pair,
                                                     2u);

        // a choice that could not be made leaves the rule as it was
        if (choice == D_PARSEGEN_NO_NODE)
        {
            return -1;
        }

        _grammar->rules[_rule].body = choice;

        return 0;
    }

    int32_t last = _grammar->nodes[body].child;

    // the choice's last member, to chain the new one after
    while (_grammar->nodes[last].next != D_PARSEGEN_NO_NODE)
    {
        last = _grammar->nodes[last].next;
    }

    _grammar->nodes[last].next = first;
    _grammar->flags            = (uint8_t)(_grammar->flags &
                                           ~(D_PARSEGEN_GRAMMAR_RESOLVED |
                                             D_PARSEGEN_GRAMMAR_VERIFIED |
                                             D_PARSEGEN_GRAMMAR_LOWERED));

    return 0;
}

/**
 * @brief Whether a source may add an alternative to a defined rule, reporting
 *        why not when it may not.
 *
 * @param[in]     _grammar      the grammar.
 * @param[in]     _rule         the defined rule's index.
 * @param[in]     _alternative  the alternative, whose node records its source.
 * @param[in,out] _diag         the sink; may be NULL.
 * @return 1 if it may; 0 otherwise.
 */
static int
d_parsegen_compose_internal_may_extend(
    const struct dj_parsegen_grammar* _grammar,
    uint32_t                          _rule,
    int32_t                           _alternative,
    struct dj_parse_diag_sink*        _diag
)
{
    const struct dj_parsegen_rule* const rule   = &_grammar->rules[_rule];
    const uint32_t                       source =
        _grammar->nodes[_alternative].source;

    // a sealed rule takes nothing more
    if ((rule->flags & D_PARSEGEN_RULE_SEALED) != 0u)
    {
        d_parsegen_compose_internal_report(
            _grammar,
            _diag,
            (int)D_PARSEGEN_DIAG_GRAMMAR_SEALED,
            _alternative,
            "rule '%s' is sealed, and cannot be extended",
            d_parsegen_rule_name(_grammar,
                                 _rule));

        return 0;
    }

    // a rule's own source may always add to it, as ABNF's =/ does
    if ( (source != (uint32_t)rule->source)               &&
         ((rule->flags & D_PARSEGEN_RULE_OPEN) == 0u)     )
    {
        d_parsegen_compose_internal_report(
            _grammar,
            _diag,
            (int)D_PARSEGEN_DIAG_GRAMMAR_NOT_OPEN,
            _alternative,
            "rule '%s' is not open to other sources",
            d_parsegen_rule_name(_grammar,
                                 _rule));

        return 0;
    }

    return 1;
}

/**
 * @brief Gives a pending rule the definition that has now arrived, checking
 *        every alternative added to it before then.
 *
 * @param[in,out] _grammar  the grammar.
 * @param[in]     _rule     the pending rule's index.
 * @param[in]     _body     the definition.
 * @param[in]     _flags    its rule flags.
 * @param[in,out] _diag     the sink; may be NULL.
 * @return 0 on success; -1 when an earlier extension may not stand, or a node
 *         could not be built.
 */
static int
d_parsegen_compose_internal_settle(
    struct dj_parsegen_grammar* _grammar,
    uint32_t                    _rule,
    int32_t                     _body,
    uint16_t                    _flags,
    struct dj_parse_diag_sink*  _diag
)
{
    struct dj_parsegen_rule* const rule    = &_grammar->rules[_rule];
    const int32_t                  pending = rule->body;
    const int32_t                  first   =
        (_grammar->nodes[pending].kind ==
         (uint16_t)D_PARSEGEN_NODE_UNORDERED_CHOICE)
        ? _grammar->nodes[pending].child
        : pending;
    int                            ok      = 1;

    // a pending choice is undone: its members are judged again below
    if (first != pending)
    {
        d_parsegen_compose_internal_orphan(_grammar,
                                           pending);
    }

    rule->flags  = _flags;
    rule->source = (uint16_t)_grammar->source;
    rule->body   = _body;
    rule->offset = _grammar->origin_offset;
    rule->length = _grammar->origin_length;

    // every alternative that came first is judged as if it came after
    for (int32_t cursor = first; cursor != D_PARSEGEN_NO_NODE; )
    {
        const int32_t next = _grammar->nodes[cursor].next;

        _grammar->nodes[cursor].next = D_PARSEGEN_NO_NODE;

        if (!d_parsegen_compose_internal_may_extend(_grammar,
                                                    _rule,
                                                    cursor,
                                                    _diag))
        {
            ok = 0;
        }
        else if (d_parsegen_compose_internal_append(_grammar,
                                                    _rule,
                                                    cursor) != 0)
        {
            return -1;
        }

        cursor = next;
    }

    return ok ? 0 : -1;
}

/*
d_parsegen_rule_define
  An open and sealed mark together is refused first. A new name is added; a
pending one, extended before it was defined, is settled with the alternatives
already added to it; a defined one is the same definition again only when its
flags match and its body's expression hash is equal, and is otherwise a
redefinition.
*/
int
d_parsegen_rule_define(
    struct dj_parsegen_grammar* _grammar,
    const char*                 _name,
    int32_t                     _body,
    uint16_t                    _flags,
    struct dj_parse_diag_sink*  _diag
)
{
    if ( (!_grammar)         ||
         (!_name)            ||
         (_name[0] == '\0')  ||
         (!d_parsegen_node_at(_grammar,
                              _body)) )
    {
        return -1;
    }

    const uint16_t flags = (uint16_t)(_flags & ~D_PARSEGEN_RULE_PENDING);
    const int32_t  found = d_parsegen_rule_index(_grammar,
                                                 _name);

    // a rule cannot be both open and sealed
    if ( ((flags & D_PARSEGEN_RULE_OPEN) != 0u)    &&
         ((flags & D_PARSEGEN_RULE_SEALED) != 0u)  )
    {
        d_parsegen_compose_internal_report(
            _grammar,
            _diag,
            (int)D_PARSEGEN_DIAG_GRAMMAR_OPEN_AND_SEALED,
            _body,
            "rule '%s' is marked both open and sealed",
            _name);

        return -1;
    }

    // a rule not yet declared is added
    if (found < 0)
    {
        return d_parsegen_rule_add(_grammar,
                                   _name,
                                   _body,
                                   flags);
    }

    const struct dj_parsegen_rule* const rule = &_grammar->rules[found];

    // a rule known only from extensions takes them now, judged against it
    if ((rule->flags & D_PARSEGEN_RULE_PENDING) != 0u)
    {
        return d_parsegen_compose_internal_settle(_grammar,
                                                  (uint32_t)found,
                                                  _body,
                                                  flags,
                                                  _diag);
    }

    // the same definition twice is one definition
    if ( (rule->flags == flags)               &&
         (d_parsegen_expr_hash(_grammar,
                               rule->body) ==
          d_parsegen_expr_hash(_grammar,
                               _body))        )
    {
        return 0;
    }

    d_parsegen_compose_internal_report(
        _grammar,
        _diag,
        (int)D_PARSEGEN_DIAG_GRAMMAR_REDEFINED,
        _body,
        "rule '%s' is defined twice, differently",
        _name);

    return -1;
}

/*
d_parsegen_rule_extend
  A defined rule is judged at once by its marks and its source; a name not yet
defined becomes a pending rule holding the alternative, judged when its
definition arrives.
*/
int
d_parsegen_rule_extend(
    struct dj_parsegen_grammar* _grammar,
    const char*                 _name,
    int32_t                     _alternative,
    struct dj_parse_diag_sink*  _diag
)
{
    if ( (!_grammar)                          ||
         (!_name)                             ||
         (_name[0] == '\0')                   ||
         (!d_parsegen_node_at(_grammar,
                              _alternative))  ||
         (_grammar->nodes[_alternative].next !=
          D_PARSEGEN_NO_NODE)                 )
    {
        return -1;
    }

    const int32_t found = d_parsegen_rule_index(_grammar,
                                                _name);

    // extending a rule not yet defined makes it pending
    if (found < 0)
    {
        if (d_parsegen_rule_add(_grammar,
                                _name,
                                _alternative,
                                (uint16_t)D_PARSEGEN_RULE_PENDING) != 0)
        {
            return -1;
        }

        _grammar->rules[_grammar->rule_count - 1u].source = 0u;

        return 0;
    }

    // a defined rule is judged now; a pending one when it is defined
    if ( ((_grammar->rules[found].flags & D_PARSEGEN_RULE_PENDING) == 0u) &&
         (!d_parsegen_compose_internal_may_extend(_grammar,
                                                  (uint32_t)found,
                                                  _alternative,
                                                  _diag))                 )
    {
        return -1;
    }

    return d_parsegen_compose_internal_append(_grammar,
                                              (uint32_t)found,
                                              _alternative);
}

/*
d_parsegen_grammar_compose_check
  One pass over the rules: each still pending is reported, and the result is
whether none was.
*/
int
d_parsegen_grammar_compose_check(
    const struct dj_parsegen_grammar* _grammar,
    struct dj_parse_diag_sink*        _diag
)
{
    if (!_grammar)
    {
        return -1;
    }

    int ok = 1;

    // every rule still pending was extended but never defined
    for (uint32_t index = 0u; index < _grammar->rule_count; index++)
    {
        if ((_grammar->rules[index].flags & D_PARSEGEN_RULE_PENDING) == 0u)
        {
            continue;
        }

        d_parsegen_compose_internal_report(
            _grammar,
            _diag,
            (int)D_PARSEGEN_DIAG_GRAMMAR_UNDEFINED,
            _grammar->rules[index].body,
            "rule '%s' is extended, but no source defines it",
            d_parsegen_rule_name(_grammar,
                                 index));

        ok = 0;
    }

    return ok ? 0 : -1;
}

/*
d_parsegen_grammar_set_start
  A lookup by name, and the rule's index stored as the start.
*/
int
d_parsegen_grammar_set_start(
    struct dj_parsegen_grammar* _grammar,
    const char*                 _name
)
{
    const int32_t found = d_parsegen_rule_index(_grammar,
                                                _name);

    // the start must be a rule
    if (found < 0)
    {
        return -1;
    }

    _grammar->start = (uint32_t)found;

    return 0;
}

/*
d_parsegen_grammar_expect
  Grows the declarations through the compose helper and interns the production
texts and the terminal, so a declaration names productions by text and never by
an index a later edit would move.
*/
int
d_parsegen_grammar_expect(
    struct dj_parsegen_grammar* _grammar,
    const char*                 _first,
    const char*                 _second,
    const char*                 _terminal
)
{
    if ( (!_grammar)  ||
         (!_first)    ||
         (!_terminal) )
    {
        return -1;
    }

    void* const grown = d_parsegen_compose_internal_grow(
                            _grammar,
                            _grammar->expects,
                            &_grammar->expect_capacity,
                            _grammar->expect_count + 1u,
                            (uint32_t)sizeof(struct dj_parsegen_expect));

    if (!grown)
    {
        return -1;
    }

    _grammar->expects = (struct dj_parsegen_expect*)grown;

    struct dj_parsegen_expect record = {0};

    record.first    = d_parse_pool_intern_string(&_grammar->pool,
                                                 _first);
    record.second   = (_second != NULL)
                      ? d_parse_pool_intern_string(&_grammar->pool,
                                                   _second)
                      : D_PARSE_POOL_NONE;
    record.terminal = d_parse_pool_intern_string(&_grammar->pool,
                                                 _terminal);
    record.source   = _grammar->source;

    if ( (record.first == D_PARSE_POOL_NONE)     ||
         (record.terminal == D_PARSE_POOL_NONE)  ||
         ( (_second != NULL) &&
           (record.second == D_PARSE_POOL_NONE) ) )
    {
        return -1;
    }

    _grammar->expects[_grammar->expect_count++] = record;

    return 0;
}
