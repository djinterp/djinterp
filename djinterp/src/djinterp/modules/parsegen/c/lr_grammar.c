/*******************************************************************************
* djinterp [c][parsegen]                                            lr_grammar.c
*
*   The LR generator's arena arrays, and the canonical grammar it reads a
* lowered grammar into (lr_internal.h).
*
*
* path:      /src/djinterp/modules/parsegen/c/lr_grammar.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.07
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/parsegen/c/lr.h"  // corresponding header
// std
#include <string.h>  // memcpy, memset, strcmp, strlen
// djinterp
#include "./lr_internal.h"  // the generator's state
#include "../../../../../inc/djinterp/modules/parsegen/c/lower.h"  // d_parsegen_bnf_production, _symbols


// dj_parsegen_internal_lr_record
//   struct: one production as read from the lowered grammar, before sorting.
struct dj_parsegen_internal_lr_record
{
    uint32_t lhs;
    uint32_t rhs;
    uint32_t count;
    uint32_t handle;
    uint32_t offset;
    uint32_t length;
    uint32_t source;
    int32_t  priority;
};

// dj_parsegen_internal_lr_sort
//   struct: what the production comparison reads.
struct dj_parsegen_internal_lr_sort
{
    const struct dj_parsegen_internal_lr_record* records;
    const uint32_t*                              rhs;
    const char*                                  names;
};

/*
d_parsegen_lr_internal_fail
  Emits an error under the family's domain with no span, and returns -1 so a
caller can return its result.
*/
int
d_parsegen_lr_internal_fail(
    struct dj_parsegen_lr_build* _build,
    int                          _code,
    const char*                  _message
)
{
    (void)d_parse_diag_emit(_build->diag,
                            (int)D_PARSE_SEVERITY_ERROR,
                            (uint16_t)D_PARSEGEN_DIAG_DOMAIN_FAMILY,
                            (uint16_t)_code,
                            d_parse_span_unknown(),
                            _message);

    return -1;
}

/*
d_parsegen_lr_internal_alloc
  A count of 0 still allocates one entry, so every array has an address; the
storage is 8-byte aligned and zeroed. A refusal is reported as NO_MEMORY, since
the arena's cap is how the byte limit is met.
*/
void*
d_parsegen_lr_internal_alloc(
    struct dj_parsegen_lr_build* _build,
    uint32_t                     _count,
    uint32_t                     _stride
)
{
    const uint32_t count = (_count > 0u) ? _count : 1u;
    void* const    data  = d_arena_allocate_array(_build->scratch,
                                                  count,
                                                  _stride,
                                                  sizeof(uint64_t));

    if (!data)
    {
        (void)d_parsegen_lr_internal_fail(
            _build,
            (int)D_PARSEGEN_DIAG_FAMILY_NO_MEMORY,
            "the arena refused generation's storage");

        return NULL;
    }

    memset(data,
           0,
           (size_t)count * (size_t)_stride);

    return data;
}

/*
d_parsegen_lr_internal_vec_init
  A capacity of 0 starts at 16.
*/
int
d_parsegen_lr_internal_vec_init(
    struct dj_parsegen_lr_build* _build,
    struct dj_parsegen_lr_vec*   _vec,
    uint32_t                     _stride,
    uint32_t                     _capacity
)
{
    _vec->count    = 0u;
    _vec->stride   = _stride;
    _vec->capacity = (_capacity > 0u) ? _capacity : 16u;
    _vec->reserved = 0u;
    _vec->data     = d_parsegen_lr_internal_alloc(_build,
                                                  _vec->capacity,
                                                  _stride);

    return (_vec->data != NULL) ? 0 : -1;
}

/*
d_parsegen_lr_internal_vec_push
  Doubles when full, copying into new storage; the old stays in the arena, which
frees nothing until it is reset. A capacity that would pass 32 bits is refused.
*/
void*
d_parsegen_lr_internal_vec_push(
    struct dj_parsegen_lr_build* _build,
    struct dj_parsegen_lr_vec*   _vec
)
{
    // a full vector doubles
    if (_vec->count >= _vec->capacity)
    {
        // past half the range it cannot double
        if (_vec->capacity > 0x7FFFFFFFu)
        {
            return NULL;
        }

        void* const grown = d_parsegen_lr_internal_alloc(_build,
                                                         _vec->capacity * 2u,
                                                         _vec->stride);

        if (!grown)
        {
            return NULL;
        }

        memcpy(grown,
               _vec->data,
               (size_t)_vec->count * (size_t)_vec->stride);

        _vec->data      = grown;
        _vec->capacity *= 2u;
    }

    char* const entry = (char*)_vec->data +
                        ((size_t)_vec->count * (size_t)_vec->stride);

    memset(entry,
           0,
           (size_t)_vec->stride);
    _vec->count++;

    return entry;
}

/**
 * @brief Orders two productions: by left-hand side, right-hand side, handle,
 *        and - for two that are otherwise one - by where they came from, so the
 *        one kept is the same however the grammar was assembled.
 *
 * @param[in] _sort   what the comparison reads.
 * @param[in] _left   one record's index.
 * @param[in] _right  the other's.
 * @param[in] _full   1 to compare provenance too; 0 to stop at the handle.
 * @return Negative, zero or positive, as strcmp.
 */
static int
d_parsegen_lr_internal_compare(
    const struct dj_parsegen_internal_lr_sort* _sort,
    uint32_t                                   _left,
    uint32_t                                   _right,
    int                                        _full
)
{
    const struct dj_parsegen_internal_lr_record* const a =
        &_sort->records[_left];
    const struct dj_parsegen_internal_lr_record* const b =
        &_sort->records[_right];

    // by left-hand side first
    if (a->lhs != b->lhs)
    {
        return (a->lhs < b->lhs) ? -1 : 1;
    }

    // then by right side, symbol by symbol
    for (uint32_t at = 0u; ( (at < a->count) &&
                             (at < b->count) ); at++)
    {
        const uint32_t x = _sort->rhs[a->rhs + at];
        const uint32_t y = _sort->rhs[b->rhs + at];

        if (x != y)
        {
            return (x < y) ? -1 : 1;
        }
    }

    // a right side that is a prefix of the other comes first
    if (a->count != b->count)
    {
        return (a->count < b->count) ? -1 : 1;
    }

    // then by handle
    if (a->handle != b->handle)
    {
        return (a->handle < b->handle) ? -1 : 1;
    }

    // equal in all but provenance: the dedup's comparison ends here
    if (!_full)
    {
        return 0;
    }

    const int names = strcmp(_sort->names + a->source,
                             _sort->names + b->source);

    // the full order goes on to provenance: the source by name
    if (names != 0)
    {
        return names;
    }

    // then the place in it
    if (a->offset != b->offset)
    {
        return (a->offset < b->offset) ? -1 : 1;
    }

    return (a->length < b->length) ? -1 : ((a->length > b->length) ? 1 : 0);
}

/**
 * @brief Sorts record indices by d_parsegen_lr_internal_compare: a bottom-up
 *        merge sort, since C's qsort takes no context.
 *
 * @param[in]     _sort   what the comparison reads.
 * @param[in,out] _order  the indices to sort.
 * @param[in,out] _spare  scratch of the same length.
 * @param[in]     _count  how many.
 */
static void
d_parsegen_lr_internal_sort(
    const struct dj_parsegen_internal_lr_sort* _sort,
    uint32_t*                                  _order,
    uint32_t*                                  _spare,
    uint32_t                                   _count
)
{
    // bottom-up: runs of one, two, four and so on, merged in pairs
    for (uint32_t width = 1u; width < _count; width *= 2u)
    {
        // each pair of neighbouring runs, merged
        for (uint32_t low = 0u; low < _count; low += 2u * width)
        {
            const uint32_t mid  = (low + width < _count) ? low + width
                                                         : _count;
            const uint32_t high = (low + (2u * width) < _count)
                                  ? low + (2u * width)
                                  : _count;
            uint32_t       i    = low;
            uint32_t       j    = mid;
            uint32_t       out  = low;

            // the smaller head of the two runs goes next
            while ( (i < mid) ||
                    (j < high) )
            {
                const int take_left =
                    ( (j >= high) ||
                      ( (i < mid) &&
                        (d_parsegen_lr_internal_compare(_sort,
                                                        _order[i],
                                                        _order[j],
                                                        1) <= 0) ) );

                _spare[out++] = (take_left) ? _order[i++] : _order[j++];
            }
        }

        memcpy(_order,
               _spare,
               (size_t)_count * sizeof(uint32_t));
    }

    return;
}

/**
 * @brief Sorts a set of names, returning the order.
 *
 * @param[in,out] _build  the generation.
 * @param[in]     _texts  the names.
 * @param[in]     _count  how many.
 * @return The order, or NULL when the arena refused.
 */
static uint32_t*
d_parsegen_lr_internal_names(
    struct dj_parsegen_lr_build* _build,
    const char* const*           _texts,
    uint32_t                     _count
)
{
    uint32_t* const order =
        (uint32_t*)d_parsegen_lr_internal_alloc(_build,
                                                _count,
                                                sizeof(uint32_t));

    if (!order)
    {
        return NULL;
    }

    // insertion sort: a grammar's symbol count is small enough, and this is
    // stable, which a tie between two names never needs but costs nothing
    for (uint32_t index = 0u; index < _count; index++)
    {
        uint32_t at = index;

        // insertion sort by text: the lists are short
        while ( (at > 0u) &&
                (strcmp(_texts[order[at - 1u]],
                        _texts[index]) > 0) )
        {
            order[at] = order[at - 1u];
            at--;
        }

        order[at] = index;
    }

    return order;
}

/**
 * @brief Appends a name to the names buffer being built, or finds it there.
 *
 * @param[in,out] _build   the generation.
 * @param[out]    _buffer  the buffer.
 * @param[in]     _text    the name.
 * @return Its offset, or D_PARSEGEN_LR_NONE when the arena refused.
 */
static uint32_t
d_parsegen_lr_internal_intern(
    struct dj_parsegen_lr_build* _build,
    struct dj_parsegen_lr_vec*   _buffer,
    const char*                  _text
)
{
    const char*  data   = (const char*)_buffer->data;
    const size_t length = strlen(_text);
    uint32_t     at     = 0u;

    // the names are few, and a source's is interned once per production
    while (at < _buffer->count)
    {
        // a text already in the block is shared
        if (strcmp(data + at,
                   _text) == 0)
        {
            return at;
        }

        at += (uint32_t)strlen(data + at) + 1u;
    }

    const uint32_t start = _buffer->count;

    // a new text is copied in, terminator and all
    for (size_t index = 0u; index <= length; index++)
    {
        char* const slot =
            (char*)d_parsegen_lr_internal_vec_push(_build,
                                                   _buffer);

        if (!slot)
        {
            return D_PARSEGEN_LR_NONE;
        }

        *slot = _text[index];
    }

    return start;
}

/**
 * @brief Numbers the symbols: $end, the terminals by name, $accept, the rules
 *        by name; and builds their names and flags.
 *
 * @param[in,out] _build     the generation.
 * @param[in,out] _names     the names buffer being built.
 * @param[out]    _term_map  receives each lowered terminal's symbol.
 * @param[out]    _rule_map  receives each lowered rule's symbol.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_parsegen_lr_internal_symbols(
    struct dj_parsegen_lr_build* _build,
    struct dj_parsegen_lr_vec*   _names,
    uint32_t*                    _term_map,
    uint32_t*                    _rule_map
)
{
    const struct dj_parsegen_grammar* const G      = _build->grammar;
    struct dj_parsegen_lr_grammar* const    g      = &_build->g;
    const char** const                      tnames =
        (const char**)d_parsegen_lr_internal_alloc(_build,
                                                   G->terminal_count,
                                                   sizeof(const char*));
    const char** const                      rnames =
        (const char**)d_parsegen_lr_internal_alloc(_build,
                                                   G->rule_count,
                                                   sizeof(const char*));

    if ( (!tnames) ||
         (!rnames) )
    {
        return -1;
    }

    // each terminal's name
    for (uint32_t id = 0u; id < G->terminal_count; id++)
    {
        tnames[id] = d_parsegen_terminal_name(G,
                                              id);
    }

    // each rule's name
    for (uint32_t rule = 0u; rule < G->rule_count; rule++)
    {
        rnames[rule] = d_parsegen_rule_name(G,
                                            rule);
    }

    const uint32_t* const torder =
        d_parsegen_lr_internal_names(_build,
                                     tnames,
                                     G->terminal_count);
    const uint32_t* const rorder =
        d_parsegen_lr_internal_names(_build,
                                     rnames,
                                     G->rule_count);

    if ( (!torder) ||
         (!rorder) )
    {
        return -1;
    }

    g->name[0]         = d_parsegen_lr_internal_intern(_build,
                                                       _names,
                                                       "$end");
    g->name[g->accept] = d_parsegen_lr_internal_intern(_build,
                                                       _names,
                                                       "$accept");

    // terminals numbered in name order
    for (uint32_t rank = 0u; rank < G->terminal_count; rank++)
    {
        _term_map[torder[rank]] = 1u + rank;
        g->name[1u + rank]      =
            d_parsegen_lr_internal_intern(_build,
                                          _names,
                                          tnames[torder[rank]]);
    }

    // rules numbered in name order after the terminals
    for (uint32_t rank = 0u; rank < G->rule_count; rank++)
    {
        const uint16_t flags = G->rules[rorder[rank]].flags;
        const uint32_t sym   = g->accept + 1u + rank;

        _rule_map[rorder[rank]] = sym;
        g->name[sym]            =
            d_parsegen_lr_internal_intern(_build,
                                          _names,
                                          rnames[rorder[rank]]);
        g->flags[sym]           = (uint8_t)(
            (((flags & D_PARSEGEN_RULE_GENERATED) != 0u)
             ? D_PARSEGEN_SYMBOL_GENERATED : 0u) |
            (((flags & D_PARSEGEN_RULE_CAPTURE) != 0u)
             ? D_PARSEGEN_SYMBOL_CAPTURE : 0u));
    }

    // every symbol must have a name
    for (uint32_t sym = 0u; sym < g->symbols; sym++)
    {
        if (g->name[sym] == D_PARSEGEN_LR_NONE)
        {
            return -1;
        }
    }

    return 0;
}

/**
 * @brief Reads one production of the lowered grammar into a record.
 *
 * @param[in,out] _build     the generation.
 * @param[in,out] _names     the names buffer, for the production's source.
 * @param[in,out] _rhs       the right-hand sides being collected.
 * @param[in]     _term_map  each lowered terminal's symbol.
 * @param[in]     _rule_map  each lowered rule's symbol.
 * @param[in]     _lhs       the production's left-hand side, as a symbol.
 * @param[in]     _node      its handle node.
 * @param[out]    _out       receives the record.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_parsegen_lr_internal_record(
    struct dj_parsegen_lr_build*           _build,
    struct dj_parsegen_lr_vec*             _names,
    struct dj_parsegen_lr_vec*             _rhs,
    const uint32_t*                        _term_map,
    const uint32_t*                        _rule_map,
    uint32_t                               _lhs,
    int32_t                                _node,
    struct dj_parsegen_internal_lr_record* _out
)
{
    const struct dj_parsegen_grammar* const G     = _build->grammar;
    const struct dj_parsegen_node* const    node  = &G->nodes[_node];
    const uint32_t                          count = d_parsegen_bnf_symbols(
                                                        G,
                                                        _node,
                                                        NULL,
                                                        0u);

    _out->lhs      = _lhs;
    _out->rhs      = _rhs->count;
    _out->count    = count;
    _out->handle   = (uint32_t)node->a;
    _out->offset   = node->offset;
    _out->length   = node->length;
    _out->priority = d_parsegen_source_priority(G,
                                                node->source);
    _out->source   =
        d_parsegen_lr_internal_intern(_build,
                                      _names,
                                      d_parsegen_source_name(G,
                                                             node->source));

    const struct dj_parsegen_node* const body = &G->nodes[node->child];
    int32_t cursor = (body->kind == (uint16_t)D_PARSEGEN_NODE_SEQUENCE)
                     ? body->child
                     : node->child;

    // the right side, symbol by symbol
    for (uint32_t at = 0u; at < count; at++)
    {
        const struct dj_parsegen_node* const symbol = &G->nodes[cursor];
        uint32_t* const slot =
            (uint32_t*)d_parsegen_lr_internal_vec_push(_build,
                                                       _rhs);

        if (!slot)
        {
            return -1;
        }

        *slot  = (symbol->kind == (uint16_t)D_PARSEGEN_NODE_TOKEN)
                 ? _term_map[symbol->a]
                 : _rule_map[symbol->b];
        cursor = symbol->next;
    }

    return (_out->source != D_PARSEGEN_LR_NONE) ? 0 : -1;
}

/**
 * @brief Finds the start rules' symbols.
 *
 * @param[in,out] _build     the generation.
 * @param[in]     _rule_map  each lowered rule's symbol.
 * @return 0 on success; -1 when a start names no rule, reported.
 */
static int
d_parsegen_lr_internal_starts(
    struct dj_parsegen_lr_build* _build,
    const uint32_t*              _rule_map
)
{
    const struct dj_parsegen_lr_options* const options = _build->options;
    struct dj_parsegen_lr_grammar* const       g       = &_build->g;

    g->start_count  = ( (options != NULL)         &&
                        (options->starts != NULL) &&
                        (options->start_count > 0u) )
                      ? options->start_count
                      : 1u;
    g->start_symbol = (uint32_t*)d_parsegen_lr_internal_alloc(_build,
                                                              g->start_count,
                                                              sizeof(uint32_t));

    if (!g->start_symbol)
    {
        return -1;
    }

    const int named = ( (options != NULL)         &&
                        (options->starts != NULL) &&
                        (options->start_count > 0u) );

    // each start rule, which must be a rule of the grammar
    for (uint32_t index = 0u; index < g->start_count; index++)
    {
        const int32_t rule =
            named
            ? d_parsegen_rule_index(_build->grammar,
                                    options->starts[index])
            : (int32_t)_build->grammar->start;

        if ( (rule < 0) ||
             ((uint32_t)rule >= _build->grammar->rule_count) )
        {
            return d_parsegen_lr_internal_fail(
                       _build,
                       (int)D_PARSEGEN_DIAG_FAMILY_BAD_START,
                       "a start names no rule of the grammar");
        }

        g->start_symbol[index] = _rule_map[rule];
    }

    return 0;
}

/**
 * @brief Writes the sorted, deduplicated productions into the canonical arrays,
 *        after the $accept productions.
 *
 * @param[in,out] _build    the generation.
 * @param[in]     _records  the records.
 * @param[in]     _order    their sorted order.
 * @param[in]     _count    how many records.
 * @param[in]     _rhs      the collected right-hand sides.
 * @param[in]     _sort     what the comparison reads; its first record is a
 *                          placeholder whose source is the empty name.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_parsegen_lr_internal_place(
    struct dj_parsegen_lr_build*                 _build,
    const struct dj_parsegen_internal_lr_record* _records,
    const uint32_t*                              _order,
    uint32_t                                     _count,
    const uint32_t*                              _rhs,
    const struct dj_parsegen_internal_lr_sort*   _sort
)
{
    struct dj_parsegen_lr_grammar* const g = &_build->g;
    uint32_t                             p = 0u;
    uint32_t                             r = 0u;

    // the $accept productions come first, one a start
    for (; p < g->start_count; p++)
    {
        g->lhs[p]       = g->accept;
        g->rhs_index[p] = r;
        g->rhs[r++]     = g->start_symbol[p];
        g->handle[p]    = D_PARSEGEN_NO_HANDLE;
        g->source[p]    = _sort->records[0].source;
    }

    // then every production, in sorted order
    for (uint32_t index = 0u; index < _count; index++)
    {
        const struct dj_parsegen_internal_lr_record* const record =
            &_records[_order[index]];

        // a production that is another in all but provenance is the same
        // production; the first in sorted order is the one kept
        if ( (index > 0u) &&
             (d_parsegen_lr_internal_compare(_sort,
                                             _order[index - 1u],
                                             _order[index],
                                             0) == 0) )
        {
            continue;
        }

        g->lhs[p]       = record->lhs;
        g->rhs_index[p] = r;
        g->handle[p]    = record->handle;
        g->priority[p]  = record->priority;
        g->offset[p]    = record->offset;
        g->length[p]    = record->length;
        g->source[p]    = record->source;

        // its right side
        for (uint32_t at = 0u; at < record->count; at++)
        {
            g->rhs[r++] = _rhs[record->rhs + at];
        }

        p++;
    }

    g->productions  = p;
    g->rhs_index[p] = r;

    return 0;
}

/**
 * @brief Reads every production of the lowered grammar into records, after a
 *        placeholder for $accept's.
 *
 * @param[in,out] _build     the generation.
 * @param[in,out] _names     the names buffer being built.
 * @param[in,out] _records   receives the records.
 * @param[in,out] _rhs       receives the productions' right sides.
 * @param[in]     _term_map  each lowered terminal's symbol.
 * @param[in]     _rule_map  each lowered rule's symbol.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_parsegen_lr_internal_read_records(
    struct dj_parsegen_lr_build* _build,
    struct dj_parsegen_lr_vec*   _names,
    struct dj_parsegen_lr_vec*   _records,
    struct dj_parsegen_lr_vec*   _rhs,
    const uint32_t*              _term_map,
    const uint32_t*              _rule_map
)
{
    const struct dj_parsegen_grammar* const G = _build->grammar;

    // record 0 is a placeholder whose source is the empty name, for $accept
    struct dj_parsegen_internal_lr_record* const placeholder =
        (struct dj_parsegen_internal_lr_record*)
        d_parsegen_lr_internal_vec_push(_build,
                                        _records);

    if (!placeholder)
    {
        return -1;
    }

    placeholder->source = d_parsegen_lr_internal_intern(_build,
                                                        _names,
                                                        "");

    // every production of every rule, as the lowering wrote them
    for (uint32_t rule = 0u; rule < G->rule_count; rule++)
    {
        int32_t node = D_PARSEGEN_NO_NODE;

        // every production the lowered grammar has for each rule
        for (uint32_t index = 0u;
             (node = d_parsegen_bnf_production(G,
                                               rule,
                                               index)) !=
             D_PARSEGEN_NO_NODE;
             index++)
        {
            struct dj_parsegen_internal_lr_record* const record =
                (struct dj_parsegen_internal_lr_record*)
                d_parsegen_lr_internal_vec_push(_build,
                                                _records);

            if ( (!record)                                              ||
                 (d_parsegen_lr_internal_record(_build,
                                                _names,
                                                _rhs,
                                                _term_map,
                                                _rule_map,
                                                _rule_map[rule],
                                                node,
                                                record) != 0)           )
            {
                return -1;
            }
        }
    }

    return 0;
}

/**
 * @brief Allocates the grammar's production arrays.
 *
 * @param[in,out] _build      the generation.
 * @param[in]     _total      the productions, $accept's among them.
 * @param[in]     _rhs_count  the symbols on every right side, $accept's
 *                            among them.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_parsegen_lr_internal_production_arrays(
    struct dj_parsegen_lr_build* _build,
    uint32_t                     _total,
    uint32_t                     _rhs_count
)
{
    struct dj_parsegen_lr_grammar* const g = &_build->g;

    g->lhs       = (uint32_t*)d_parsegen_lr_internal_alloc(_build,
                                                           _total,
                                                           4u);
    g->rhs_index = (uint32_t*)d_parsegen_lr_internal_alloc(_build,
                                                           _total + 1u,
                                                           4u);
    g->rhs       = (uint32_t*)d_parsegen_lr_internal_alloc(_build,
                                                           _rhs_count,
                                                           4u);
    g->handle    = (uint32_t*)d_parsegen_lr_internal_alloc(_build,
                                                           _total,
                                                           4u);
    g->priority  = (int32_t*)d_parsegen_lr_internal_alloc(_build,
                                                          _total,
                                                          4u);
    g->offset    = (uint32_t*)d_parsegen_lr_internal_alloc(_build,
                                                           _total,
                                                           4u);
    g->length    = (uint32_t*)d_parsegen_lr_internal_alloc(_build,
                                                           _total,
                                                           4u);
    g->source    = (uint32_t*)d_parsegen_lr_internal_alloc(_build,
                                                           _total,
                                                           4u);

    // every array must have been made
    if ( (!g->lhs)       ||
         (!g->rhs_index) ||
         (!g->rhs)       ||
         (!g->handle)    ||
         (!g->priority)  ||
         (!g->offset)    ||
         (!g->length)    ||
         (!g->source) )
    {
        return -1;
    }

    return 0;
}

/**
 * @brief Reads every production of the lowered grammar, sorts them canonically,
 *        and places them after $accept's.
 *
 * @param[in,out] _build     the generation.
 * @param[in,out] _names     the names buffer being built.
 * @param[in]     _term_map  each lowered terminal's symbol.
 * @param[in]     _rule_map  each lowered rule's symbol.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_parsegen_lr_internal_productions(
    struct dj_parsegen_lr_build* _build,
    struct dj_parsegen_lr_vec*   _names,
    const uint32_t*              _term_map,
    const uint32_t*              _rule_map
)
{
    struct dj_parsegen_lr_grammar* const g       = &_build->g;
    struct dj_parsegen_lr_vec            records = {0};
    struct dj_parsegen_lr_vec            rhs     = {0};

    if ( (d_parsegen_lr_internal_vec_init(
              _build,
              &records,
              (uint32_t)sizeof(struct dj_parsegen_internal_lr_record),
              64u) != 0)                                                ||
         (d_parsegen_lr_internal_vec_init(_build,
                                          &rhs,
                                          (uint32_t)sizeof(uint32_t),
                                          256u) != 0)                   )
    {
        return -1;
    }

    if (d_parsegen_lr_internal_read_records(_build,
                                            _names,
                                            &records,
                                            &rhs,
                                            _term_map,
                                            _rule_map) != 0)
    {
        return -1;
    }

    const uint32_t                      count = records.count - 1u;
    uint32_t* const                     order =
        (uint32_t*)d_parsegen_lr_internal_alloc(_build,
                                                count,
                                                sizeof(uint32_t));
    uint32_t* const                     spare =
        (uint32_t*)d_parsegen_lr_internal_alloc(_build,
                                                count,
                                                sizeof(uint32_t));
    struct dj_parsegen_internal_lr_sort sort  = {0};

    if ( (!order) ||
         (!spare) )
    {
        return -1;
    }

    // the records in their place; the placeholder is never sorted
    for (uint32_t index = 0u; index < count; index++)
    {
        order[index] = index + 1u;
    }

    sort.records = (const struct dj_parsegen_internal_lr_record*)records.data;
    sort.rhs     = (const uint32_t*)rhs.data;
    sort.names   = (const char*)_names->data;

    d_parsegen_lr_internal_sort(&sort,
                                order,
                                spare,
                                count);

    const uint32_t total     = g->start_count + count;
    const uint32_t rhs_total = rhs.count + g->start_count;

    if (d_parsegen_lr_internal_production_arrays(_build,
                                                 total,
                                                 rhs_total) != 0)
    {
        return -1;
    }

    return d_parsegen_lr_internal_place(
               _build,
               (const struct dj_parsegen_internal_lr_record*)records.data,
               order,
               count,
               (const uint32_t*)rhs.data,
               &sort);
}

/**
 * @brief Numbers the items, and finds each one's production and whether what is
 *        left after its dot can derive nothing.
 *
 * @param[in,out] _build  the generation; nullability is computed.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_parsegen_lr_internal_items(
    struct dj_parsegen_lr_build* _build
)
{
    struct dj_parsegen_lr_grammar* const g = &_build->g;

    g->item_base = (uint32_t*)d_parsegen_lr_internal_alloc(_build,
                                                           g->productions + 1u,
                                                           4u);

    if (!g->item_base)
    {
        return -1;
    }

    // each production's items begin where the one before ends
    for (uint32_t p = 0u; p < g->productions; p++)
    {
        g->item_base[p + 1u] = g->item_base[p] +
                               (g->rhs_index[p + 1u] - g->rhs_index[p]) + 1u;
    }

    g->items              = g->item_base[g->productions];
    g->item_production    = (uint32_t*)d_parsegen_lr_internal_alloc(_build,
                                                                    g->items,
                                                                    4u);
    g->item_rest_nullable = (uint8_t*)d_parsegen_lr_internal_alloc(_build,
                                                                   g->items,
                                                                   1u);

    if ( (!g->item_production) ||
         (!g->item_rest_nullable) )
    {
        return -1;
    }

    // each item's production, and whether what follows its dot can be empty
    for (uint32_t p = 0u; p < g->productions; p++)
    {
        const uint32_t length = g->rhs_index[p + 1u] - g->rhs_index[p];
        int            rest   = 1;

        // walked from the end, the rest stays nullable until it does not
        for (uint32_t dot = length + 1u; dot > 0u; dot--)
        {
            const uint32_t item = g->item_base[p] + dot - 1u;

            // the symbol after the dot joins the rest
            if (dot - 1u < length)
            {
                rest &= (g->flags[g->rhs[g->rhs_index[p] + dot - 1u]] &
                         D_PARSEGEN_SYMBOL_NULLABLE) != 0u;
            }

            g->item_production[item]    = p;
            g->item_rest_nullable[item] = (uint8_t)rest;
        }
    }

    return 0;
}

/**
 * @brief Computes which nonterminals derive nothing, and every nonterminal's
 *        FIRST set over the terminals; and where each nonterminal's productions
 *        begin.
 *
 * @param[in,out] _build  the generation.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_parsegen_lr_internal_nullable_first(
    struct dj_parsegen_lr_build* _build
)
{
    struct dj_parsegen_lr_grammar* const g            = &_build->g;
    const uint32_t                       nonterminals =
        g->symbols - g->terminals;
    int                                  changed      = 1;

    g->first            = (struct dj_parsegen_termset*)
                          d_parsegen_lr_internal_alloc(
                              _build,
                              nonterminals,
                              (uint32_t)sizeof(struct dj_parsegen_termset));
    g->first_production =
        (uint32_t*)d_parsegen_lr_internal_alloc(_build,
                                                nonterminals + 1u,
                                                4u);

    if ( (!g->first) ||
         (!g->first_production) )
    {
        return -1;
    }

    // each nonterminal's FIRST set
    for (uint32_t nt = 0u; nt < nonterminals; nt++)
    {
        if (d_parsegen_termset_alloc(&g->first[nt],
                                     _build->scratch,
                                     g->terminals) != 0)
        {
            return d_parsegen_lr_internal_fail(
                       _build,
                       (int)D_PARSEGEN_DIAG_FAMILY_NO_MEMORY,
                       "the arena refused generation's storage");
        }
    }

    // where each nonterminal's productions begin
    for (uint32_t nt = 0u, p = 0u; nt <= nonterminals; nt++)
    {
        while ( (p < g->productions) &&
                (g->lhs[p] < g->terminals + nt) )
        {
            p++;
        }

        g->first_production[nt] = p;
    }

    // FIRST and nullability, round after round until nothing changes
    while (changed)
    {
        changed = 0;

        // each production adds to its left-hand side's FIRST
        for (uint32_t p = 0u; p < g->productions; p++)
        {
            const uint32_t lhs = g->lhs[p] - g->terminals;
            int            all = 1;

            // the right side's FIRST while every symbol before can be empty
            for (uint32_t at = g->rhs_index[p]; ( (all) &&
                                                  (at < g->rhs_index[p + 1u]) );
                 at++)
            {
                const uint32_t sym = g->rhs[at];

                // a terminal is its own FIRST, and is never empty
                if (sym < g->terminals)
                {
                    changed |= d_parsegen_termset_add(&g->first[lhs],
                                                      sym);
                    all      = 0;
                }
                else
                {
                    changed |= d_parsegen_termset_unite(
                                   &g->first[lhs],
                                   &g->first[sym - g->terminals]);
                    all      = (g->flags[sym] &
                                D_PARSEGEN_SYMBOL_NULLABLE) != 0u;
                }
            }

            // a right side that can be empty makes its left-hand side so
            if ( (all) &&
                 ((g->flags[g->lhs[p]] & D_PARSEGEN_SYMBOL_NULLABLE) == 0u) )
            {
                g->flags[g->lhs[p]] |= (uint8_t)D_PARSEGEN_SYMBOL_NULLABLE;
                changed              = 1;
            }
        }
    }

    return 0;
}

/*
d_parsegen_lr_internal_follow
  The textbook fixed point, run right to left over each production with a
trailer: the set that follows the symbol at hand. A terminal resets the trailer
to itself; a nonterminal takes the trailer into its FOLLOW set, then adds its
FIRST set to it, or replaces it with that set when the nonterminal is not
nullable. The trailer starts as the production's own FOLLOW set, and $accept's
holds the end, which carries the end to every start.
*/
int
d_parsegen_lr_internal_follow(
    struct dj_parsegen_lr_build* _build,
    struct dj_parsegen_termset** _follow
)
{
    const struct dj_parsegen_lr_grammar* const g            = &_build->g;
    const uint32_t                             nonterminals =
        g->symbols - g->terminals;
    struct dj_parsegen_termset                 trailer      = {0};
    int                                        changed      = 1;

    *_follow = NULL;
    struct dj_parsegen_termset* follow =
        (struct dj_parsegen_termset*)d_parsegen_lr_internal_alloc(
            _build,
            nonterminals,
            (uint32_t)sizeof(struct dj_parsegen_termset));

    if (!follow)
    {
        return -1;
    }

    // each nonterminal's FOLLOW set
    for (uint32_t nt = 0u; nt <= nonterminals; nt++)
    {
        struct dj_parsegen_termset* const set =
            (nt < nonterminals) ? &follow[nt] : &trailer;

        if (d_parsegen_termset_alloc(set,
                                     _build->scratch,
                                     g->terminals) != 0)
        {
            return d_parsegen_lr_internal_fail(
                       _build,
                       (int)D_PARSEGEN_DIAG_FAMILY_NO_MEMORY,
                       "the arena refused generation's storage");
        }
    }

    (void)d_parsegen_termset_add(&follow[g->accept - g->terminals],
                                 D_PARSEGEN_LR_END);

    // FOLLOW, round after round until nothing changes
    while (changed)
    {
        changed = 0;

        // each production passes FOLLOW to the symbols of its right side
        for (uint32_t p = 0u; p < g->productions; p++)
        {
            (void)d_parsegen_termset_copy(&trailer,
                                          &follow[g->lhs[p] - g->terminals]);

            // right to left, carrying what can follow each symbol
            for (uint32_t at = g->rhs_index[p + 1u]; at > g->rhs_index[p];)
            {
                const uint32_t sym = g->rhs[--at];

                // a terminal is what follows the symbol before it
                if (sym < g->terminals)
                {
                    d_parsegen_termset_clear(&trailer);
                    (void)d_parsegen_termset_add(&trailer,
                                                 sym);

                    continue;
                }

                changed |= d_parsegen_termset_unite(&follow[sym - g->terminals],
                                                    &trailer);

                // a symbol that can be empty adds its FIRST; one that cannot
                // replaces
                if ((g->flags[sym] & D_PARSEGEN_SYMBOL_NULLABLE) != 0u)
                {
                    (void)d_parsegen_termset_unite(
                        &trailer,
                        &g->first[sym - g->terminals]);
                }
                else
                {
                    (void)d_parsegen_termset_copy(
                        &trailer,
                        &g->first[sym - g->terminals]);
                }
            }
        }
    }

    *_follow = follow;

    return 0;
}

/**
 * @brief Carries a lowered byte grammar's map from bytes to terminals over to
 *        the canonical terminal numbering.
 *
 * @param[in,out] _build     the generation.
 * @param[in]     _term_map  each lowered terminal's symbol.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_parsegen_lr_internal_bytemap(
    struct dj_parsegen_lr_build* _build,
    const uint32_t*              _term_map
)
{
    const struct dj_parsegen_grammar* const G    = _build->grammar;
    const unsigned char* const              blob =
        (const unsigned char*)d_parse_pool_data(&G->pool,
                                                G->bytemap);

    if ( (G->bytemap == D_PARSE_POOL_NONE)         ||
         (!blob)                                   ||
         (d_parse_pool_length(&G->pool,
                              G->bytemap) != 512u) )
    {
        _build->g.bytemap = NULL;

        return 0;
    }

    _build->g.bytemap =
        (uint16_t*)d_parsegen_lr_internal_alloc(_build,
                                                256u,
                                                (uint32_t)sizeof(uint16_t));

    if (!_build->g.bytemap)
    {
        return -1;
    }

    // each byte's terminal in the lowered grammar
    for (uint32_t value = 0u; value < 256u; value++)
    {
        const uint32_t id = (uint32_t)blob[value * 2u] |
                            ((uint32_t)blob[(value * 2u) + 1u] << 8);

        _build->g.bytemap[value] =
            (id < G->terminal_count) ? (uint16_t)_term_map[id]
                                     : (uint16_t)0xFFFFu;
    }

    return 0;
}

/*
d_parsegen_lr_internal_grammar
  Refuses a grammar not lowered. Symbols are numbered $end, the terminals by
name, $accept, the rules by name; productions are sorted by left-hand side,
right-hand side and handle, after one $accept -> S per start. Nothing then
depends on the order rules or sources were added. Items are numbered production
by production, and the digest and a byte grammar's map are taken over.
*/
int
d_parsegen_lr_internal_grammar(
    struct dj_parsegen_lr_build* _build
)
{
    const struct dj_parsegen_grammar* const G     = _build->grammar;
    struct dj_parsegen_lr_grammar* const    g     = &_build->g;
    struct dj_parsegen_lr_vec               names = {0};

    if ((G->flags & D_PARSEGEN_GRAMMAR_LOWERED) == 0u)
    {
        return d_parsegen_lr_internal_fail(
                   _build,
                   (int)D_PARSEGEN_DIAG_FAMILY_NOT_LOWERED,
                   "the grammar is not in BNF normal form; lower it first");
    }

    g->terminals = G->terminal_count + 1u;
    g->accept    = g->terminals;
    g->symbols   = g->terminals + 1u + G->rule_count;
    g->hash      = d_parsegen_grammar_hash(G);
    g->name      = (uint32_t*)d_parsegen_lr_internal_alloc(_build,
                                                           g->symbols,
                                                           4u);
    g->flags     = (uint8_t*)d_parsegen_lr_internal_alloc(_build,
                                                          g->symbols,
                                                          1u);

    uint32_t* const term_map =
        (uint32_t*)d_parsegen_lr_internal_alloc(_build,
                                                G->terminal_count,
                                                4u);
    uint32_t* const rule_map =
        (uint32_t*)d_parsegen_lr_internal_alloc(_build,
                                                G->rule_count,
                                                4u);

    if ( (!g->name)                                           ||
         (!g->flags)                                          ||
         (!term_map)                                          ||
         (!rule_map)                                          ||
         (d_parsegen_lr_internal_vec_init(_build,
                                          &names,
                                          1u,
                                          1024u) != 0)        ||
         (d_parsegen_lr_internal_symbols(_build,
                                         &names,
                                         term_map,
                                         rule_map) != 0)      ||
         (d_parsegen_lr_internal_starts(_build,
                                        rule_map) != 0)       ||
         (d_parsegen_lr_internal_productions(_build,
                                             &names,
                                             term_map,
                                             rule_map) != 0)  ||
         (d_parsegen_lr_internal_nullable_first(_build) != 0) ||
         (d_parsegen_lr_internal_items(_build) != 0)          ||
         (d_parsegen_lr_internal_bytemap(_build,
                                         term_map) != 0) )
    {
        return -1;
    }

    g->names      = (char*)names.data;
    g->names_size = names.count;

    return 0;
}
