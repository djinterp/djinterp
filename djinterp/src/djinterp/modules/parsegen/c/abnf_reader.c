/*******************************************************************************
* djinterp [parsegen]                                              abnf_reader.c
*
*   Readers: a spec lowered and made into tables, then run by
* the generalized parser over an input's bytes.
*   A reading's tree is one derivation of the forest - the best by lazy
* k-best, so ties go by priority and then by production order; in a cyclic
* forest, the least: the cheapest, then the one of fewest nodes, then as
* k-best orders them, found by a search that makes the least node not yet
* final final first (Knuth's generalization of Dijkstra's algorithm), and
* never on a cycle, as a cycle adds a node - with every node a reported
* rule turned into a match. The walk keeps its own stack and the position it
* is at, which is where an empty match lies, since an empty derivation is
* shared by every position.
*   The trees part, if they do, at the first node of that walk with more
* than one family: every node before it has one way to be derived, and that
* node has two.
*   A binarized forest is read as it is. An intermediate node is walked as
* part of the node above it, its children in its run's place, and is never a
* match; a node's ways to be derived are its families' and, where it has one,
* the intermediate nodes' along that family's run, so the walk meets the
* node where the trees part at the same place in either form. A node's
* families come in an order that rises child by child, by each child's end
* (glr.c's seal), and k-best's ties go by it, so without a hook, whose
* values split nodes of one span, the best derivation is the same in either
* form. So is a cyclic forest's least: an intermediate node is no node of
* the tree, a derivation's cost and size add over it, and so a family's
* least run is its children's least, whichever form holds it.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/parsegen/c/abnf_reader.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/parsegen/c/abnf.h"  // corresponding header
// std
#include <stdio.h>   // snprintf
#include <string.h>  // memcpy, memset, strlen
// djinterp
#include "./abnf_internal.h"  // reports, line and column
#include "../../../../../inc/djinterp/c/dckdint.h"       // d_sat_add_u64
#include "../../../../../inc/djinterp/c/memory/arena.h"  // d_arena_init, d_arena_allocate_array, d_arena_allocate_zeroed_array
#include "../../../../../inc/djinterp/modules/parsegen/c/lower.h"  // d_parsegen_lower
#include "../../../../../inc/djinterp/modules/parsegen/c/parsegen.h"  // D_PARSEGEN_DIAG_DOMAIN_FRONTEND


// D_INTERNAL_READER_NONE
//   macro: "none".
#define D_INTERNAL_READER_NONE  0xFFFFFFFFu

// D_INTERNAL_READER_MESSAGE
//   macro: the size of the buffer a report is composed in.
#define D_INTERNAL_READER_MESSAGE   320u

/**
 * @brief Copies names into an arena in lower case, as the grammar names rules.
 *
 * @param[in]     _names  the names.
 * @param[in]     _count  how many.
 * @param[in,out] _arena  the arena.
 * @return The copies, or NULL when the arena refused.
 */
static const char**
d_internal_lower_names(
    const char* const* _names,
    uint32_t           _count,
    struct dj_arena*   _arena
)
{
    const char** const copies =
        (const char**)d_arena_allocate_array(_arena,
                                             (_count > 0u) ? _count : 1u,
                                             sizeof(const char*),
                                             8u);

    // each name, copied lower-case, as ABNF's names are case-blind
    for (uint32_t at = 0u;
         ( (copies != NULL) &&
           (at < _count) );
         at++)
    {
        const size_t length = strlen(_names[at]);
        char* const  copy   = (char*)d_arena_allocate_array(_arena,
                                                            length + 1u,
                                                            1u,
                                                            1u);

        if (!copy)
        {
            return NULL;
        }

        // every byte through the terminator
        for (size_t c = 0u; c <= length; c++)
        {
            copy[c] = ( (_names[at][c] >= 'A') &&
                        (_names[at][c] <= 'Z') )
                      ? (char)(_names[at][c] | 0x20)
                      : _names[at][c];
        }

        copies[at] = copy;
    }

    return copies;
}

/**
 * @brief Lowers a spec and makes its tables, generation's working storage in an
 *        arena of its own.
 *
 * @param[in]     _spec         the spec's grammar, finished.
 * @param[in,out] _scratch      the grammar it is lowered into.
 * @param[in]     _starts       the start rules' names, in lower case; may be
 *                              NULL.
 * @param[in]     _start_count  how many.
 * @param[in]     _kind         D_PARSEGEN_LR_IELR or _LALR.
 * @param[in]     _flags        the generation's flags.
 * @param[in,out] _arena        where the tables are drawn from.
 * @param[out]    _tables       receives the tables.
 * @param[in,out] _diag         the sink for generation's reports; may be NULL.
 * @return As d_parsegen_lr_build; -1 without tables when the spec does not
 *         lower.
 */
static int
d_internal_tables(
    const struct dj_parsegen_grammar* _spec,
    struct dj_parsegen_grammar*       _scratch,
    const char* const*                _starts,
    uint32_t                          _start_count,
    uint32_t                          _kind,
    uint32_t                          _flags,
    struct dj_arena*                  _arena,
    const struct dj_parsegen_tables** _tables,
    struct dj_parse_diag_sink*        _diag
)
{
    struct dj_parsegen_lr_options options = {0};
    struct dj_arena               work    = {0};
    const struct dj_arena_config  config  = d_arena_config_default();

    *_tables = NULL;

    // the spec, lowered to BNF in the scratch arena
    if (d_parsegen_lower(_spec,
                         _scratch,
                         NULL,
                         _diag) != 0)
    {
        return -1;
    }

    // the tables are built in a work arena of their own
    if (d_arena_init(&work,
                     &config) != D_MEM_OK)
    {
        return -1;
    }

    memset(&options,
           0,
           sizeof(options));
    options.kind        = _kind;
    options.flags       = _flags;
    options.starts      = _starts;
    options.start_count = _start_count;
    const int result = d_parsegen_lr_build(_scratch,
                                           &options,
                                           _arena,
                                           &work,
                                           _tables,
                                           _diag);
    d_arena_release(&work);

    return result;
}

/**
 * @brief Marks each symbol of the tables a reader reports: every capture, and
 *        every named rule or only those listed.
 *
 * @param[in]     _tables      the reader's tables.
 * @param[in]     _rules       the rules to report, lower-cased; NULL for
 *                             every named rule.
 * @param[in]     _rule_count  how many `_rules` holds.
 * @param[in,out] _arena       where the marks are made.
 * @param[in,out] _diag        the sink.
 * @return the marks, one a symbol; NULL when the arena refused or a listed
 *         rule is not in the spec.
 */
static unsigned char*
d_internal_marks(
    const struct dj_parsegen_tables* _tables,
    const char* const*               _rules,
    uint32_t                         _rule_count,
    struct dj_arena*                 _arena,
    struct dj_parse_diag_sink*       _diag
)
{
    unsigned char* const report =
        (unsigned char*)d_arena_allocate_array(_arena,
                                               _tables->symbol_count,
                                               1u,
                                               1u);

    if (!report)
    {
        return NULL;
    }

    memset(report,
           0,
           _tables->symbol_count);

    // every named rule and capture; then, given a list, only it and captures
    for (uint32_t s = _tables->terminal_count + 1u;
         s < _tables->symbol_count;
         s++)
    {
        const uint8_t flags = _tables->symbol_flags[s];

        report[s] = (unsigned char)
                    ( ((flags & D_PARSEGEN_SYMBOL_CAPTURE) != 0u)        ||
                      ( (_rules == NULL) &&
                        ((flags & D_PARSEGEN_SYMBOL_GENERATED) == 0u) ) );
    }

    // each listed rule, which must be in the spec
    for (uint32_t at = 0u;
         ( (_rules != NULL) &&
           (at < _rule_count) );
         at++)
    {
        const uint32_t s = d_parsegen_tables_symbol(_tables,
                                                    _rules[at]);
        char           message[D_INTERNAL_READER_MESSAGE] = {0};

        // a listed rule the spec does not have stops the build
        if ( (s == D_PARSEGEN_LR_NONE) ||
             (s <= _tables->terminal_count) )
        {
            (void)snprintf(message,
                           sizeof(message),
                           "the spec has no rule `%.200s` to report",
                           _rules[at]);
            d_parsegen_abnf_internal_report(_diag,
                                            (int)D_PARSE_SEVERITY_ERROR,
                                            (int)D_PARSEGEN_DIAG_ABNF_BAD_RULE,
                                            NULL,
                                            0u,
                                            0u,
                                            0u,
                                            message);

            return NULL;
        }

        report[s] = 1u;
    }

    return report;
}

/*
d_parsegen_abnf_reader_build
  Lower-cases the start and rule names, lowers the spec into scratch and builds
LALR tables without counterexamples, then marks each symbol to report: every
capture, and every named rule or only those listed.
*/
int
d_parsegen_abnf_reader_build(
    const struct dj_parsegen_grammar* _spec,
    struct dj_parsegen_grammar*       _scratch,
    const char* const*                _starts,
    uint32_t                          _start_count,
    const char* const*                _rules,
    uint32_t                          _rule_count,
    struct dj_arena*                  _arena,
    struct dj_parsegen_abnf_reader*   _reader,
    struct dj_parse_diag_sink*        _diag
)
{
    if ( (!_spec)        ||
         (!_scratch)     ||
         (!_arena)       ||
         (!_reader)      ||
         ( (_start_count > 0u) &&
           (!_starts) )  ||
         ( (_rule_count > 0u) &&
           (!_rules) ) )
    {
        return -1;
    }

    const struct dj_parsegen_tables* tables = NULL;

    memset(_reader,
           0,
           sizeof(*_reader));

    const char** const starts = d_internal_lower_names(_starts,
                                                       _start_count,
                                                       _arena);
    const char** const rules  = d_internal_lower_names(_rules,
                                                       _rule_count,
                                                       _arena);

    // the lowered names of the starts and of the rules to report
    if ( (!starts) ||
         (!rules) )
    {
        return -1;
    }

    (void)d_internal_tables(
        _spec,
        _scratch,
        (_start_count > 0u) ? starts : NULL,
        _start_count,
        D_PARSEGEN_LR_LALR,
        D_PARSEGEN_LR_NO_EXAMPLES,
        _arena,
        &tables,
        NULL);

    // tables that could not be built are reported
    if (!tables)
    {
        d_parsegen_abnf_internal_report(
            _diag,
            (int)D_PARSE_SEVERITY_ERROR,
            (int)D_PARSEGEN_DIAG_ABNF_BAD_RULE,
            NULL,
            0u,
            0u,
            0u,
            "the spec could not be made into tables: run "
            "d_parsegen_abnf_conflicts for the reasons");

        return -1;
    }

    unsigned char* const report = d_internal_marks(tables,
                                                   (_rules != NULL) ? rules
                                                                    : NULL,
                                                   _rule_count,
                                                   _arena,
                                                   _diag);

    if (!report)
    {
        return -1;
    }

    _reader->tables = tables;
    _reader->report = report;

    return 0;
}

/*
d_parsegen_abnf_conflicts
  The same tables a reader builds, but IELR, with counterexamples, and with the
report going to the sink; the count is the tables' undeclared conflicts.
*/
int
d_parsegen_abnf_conflicts(
    const struct dj_parsegen_grammar* _spec,
    struct dj_parsegen_grammar*       _scratch,
    const char* const*                _starts,
    uint32_t                          _start_count,
    struct dj_arena*                  _arena,
    struct dj_parse_diag_sink*        _diag
)
{
    if ( (!_spec)     ||
         (!_scratch)  ||
         (!_arena)    ||
         ( (_start_count > 0u) &&
           (!_starts) ) )
    {
        return -1;
    }

    const struct dj_parsegen_tables* tables = NULL;

    const char** const starts = d_internal_lower_names(_starts,
                                                       _start_count,
                                                       _arena);

    // the start names, lowered
    if (!starts)
    {
        return -1;
    }

    (void)d_internal_tables(
        _spec,
        _scratch,
        (_start_count > 0u) ? starts : NULL,
        _start_count,
        D_PARSEGEN_LR_IELR,
        0u,
        _arena,
        &tables,
        _diag);

    return (tables != NULL) ? (int)tables->undeclared_count : -1;
}

/*
d_parsegen_abnf_match_name
  The tables' name of the match's symbol.
*/
const char*
d_parsegen_abnf_match_name(
    const struct dj_parsegen_abnf_reader* _reader,
    const struct dj_parsegen_abnf_match*  _match
)
{
    if ( (!_reader)          ||
         (!_reader->tables)  ||
         (!_match) )
    {
        return "";
    }

    return d_parsegen_tables_symbol_name(_reader->tables,
                                         _match->symbol);
}

// dj_parsegen_internal_abnf_frame
//   struct: one node on the walk of a derivation: the node and its rank, the
// family chosen and the child the walk is at, the position it is at, and
// the match its reported matches go under.
struct dj_parsegen_internal_abnf_frame
{
    uint32_t node;
    uint32_t rank;
    uint32_t family;
    uint32_t child;
    uint32_t start;
    uint32_t at;
    uint32_t match;
    uint32_t reserved;
};

// dj_parsegen_internal_abnf_least
//   struct: a node's least derivation in a cyclic forest, as far as it is
// known: its cost, its size - how many nodes of its tree are not
// intermediate - the family it takes, and 1 once that is final.
struct dj_parsegen_internal_abnf_least
{
    uint64_t cost;
    uint64_t size;
    uint32_t family;
    uint32_t done;
};

// dj_parsegen_internal_abnf_due
//   struct: a node on the search's heap, at the cost and size it was given.
struct dj_parsegen_internal_abnf_due
{
    uint64_t cost;
    uint64_t size;
    uint32_t node;
    uint32_t reserved;
};

// dj_parsegen_internal_abnf_search
//   struct: the search for a cyclic forest's least derivations: each node's
// as far as known; each family's owner, its children not yet final, and
// the cost and size of those that are; the families each node is a child
// of, in `users` from `index`; and the heap of nodes given a derivation.
struct dj_parsegen_internal_abnf_search
{
    const struct dj_parsegen_forest*        forest;
    struct dj_arena*                        arena;
    struct dj_parsegen_internal_abnf_least* least;
    uint32_t*                               owner;
    uint32_t*                               pending;
    uint64_t*                               cost;
    uint64_t*                               size;
    uint32_t*                               index;
    uint32_t*                               users;
    struct dj_parsegen_internal_abnf_due*   heap;
    uint32_t                                count;
    uint32_t                                capacity;
};

// dj_parsegen_internal_abnf_walk
//   struct: a walk of one derivation into matches.
struct dj_parsegen_internal_abnf_walk
{
    const struct dj_parsegen_abnf_reader*         reader;
    const struct dj_parsegen_forest*              forest;
    struct dj_parsegen_kbest*                     kbest;
    struct dj_arena*                              arena;
    struct dj_parsegen_abnf_match*                matches;
    uint32_t*                                     last;
    uint32_t                                      count;
    uint32_t                                      capacity;
    uint32_t                                      last_capacity;
    uint32_t                                      last_root;
    struct dj_parsegen_internal_abnf_frame*       frames;
    const struct dj_parsegen_internal_abnf_least* least;
    uint32_t                                      depth;
    uint32_t                                      room;
    uint32_t                                      split;
    uint32_t                                      split_start;
    uint32_t                                      split_end;
    uint32_t                                      reserved;
};

/**
 * @brief Doubles an array drawn from an arena.
 *
 * @param[in,out] _arena     the arena.
 * @param[out]    _data      the array; updated.
 * @param[in]     _count     the entries in use.
 * @param[in,out] _capacity  the capacity; updated.
 * @param[in]     _stride    an entry's size.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_internal_grow(
    struct dj_arena* _arena,
    void**           _data,
    uint32_t         _count,
    uint32_t*        _capacity,
    size_t           _stride
)
{
    const uint32_t capacity = (*_capacity > 0u) ? *_capacity * 2u : 16u;
    void* const    grown    = (capacity > *_capacity)
                              ? d_arena_grow_array(_arena,
                                                   *_data,
                                                   _count,
                                                   *_capacity,
                                                   capacity,
                                                   _stride,
                                                   8u)
                              : NULL;

    // a capacity that wrapped, or an arena that refused
    if (!grown)
    {
        return -1;
    }

    *_data     = grown;
    *_capacity = capacity;

    return 0;
}

/**
 * @brief Whether one derivation is less than another: the cheaper, or at
 *        equal cost the smaller.
 *
 * @param[in] _a  a node on the heap.
 * @param[in] _b  another.
 * @return 1 if `_a` is less; 0 otherwise.
 */
static int
d_internal_less(
    const struct dj_parsegen_internal_abnf_due* _a,
    const struct dj_parsegen_internal_abnf_due* _b
)
{
    // the cheaper first, then the smaller
    if (_a->cost != _b->cost)
    {
        return (_a->cost < _b->cost) ? 1 : 0;
    }

    return (_a->size < _b->size) ? 1 : 0;
}

/**
 * @brief Puts a node on the search's heap at a cost and size.
 *
 * @param[in,out] _search  the search.
 * @param[in]     _node    the node.
 * @param[in]     _cost    its derivation's cost.
 * @param[in]     _size    its size.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_internal_due_push(
    struct dj_parsegen_internal_abnf_search* _search,
    uint32_t                                 _node,
    uint64_t                                 _cost,
    uint64_t                                 _size
)
{
    // room for one more
    if ( (_search->count == _search->capacity)                  &&
         (d_internal_grow(_search->arena,
                          (void**)&_search->heap,
                          _search->count,
                          &_search->capacity,
                          sizeof(*_search->heap)) != 0)         )
    {
        return -1;
    }

    struct dj_parsegen_internal_abnf_due* const heap = _search->heap;
    uint32_t                                    at   = _search->count++;

    heap[at].cost     = _cost;
    heap[at].size     = _size;
    heap[at].node     = _node;
    heap[at].reserved = 0u;

    // up past every parent it is less than
    while ( (at > 0u)                                              &&
            (d_internal_less(&heap[at],
                             &heap[(at - 1u) / 2u]) != 0)          )
    {
        const struct dj_parsegen_internal_abnf_due held = heap[at];

        heap[at]               = heap[(at - 1u) / 2u];
        heap[(at - 1u) / 2u]   = held;
        at                     = (at - 1u) / 2u;
    }

    return 0;
}

/**
 * @brief Takes the least node off the search's heap.
 *
 * @param[in,out] _search  the search; its heap not empty.
 * @return The node taken.
 */
static struct dj_parsegen_internal_abnf_due
d_internal_due_pop(
    struct dj_parsegen_internal_abnf_search* _search
)
{
    struct dj_parsegen_internal_abnf_due* const heap  = _search->heap;
    const struct dj_parsegen_internal_abnf_due  least = heap[0];
    uint32_t                                    at    = 0u;

    heap[0] = heap[--_search->count];

    // down past every child less than it, the lesser child first
    for (;;)
    {
        const uint32_t left  = (2u * at) + 1u;
        const uint32_t right = left + 1u;
        uint32_t       next  = at;

        if ( (left < _search->count)                          &&
             (d_internal_less(&heap[left],
                              &heap[next]) != 0)              )
        {
            next = left;
        }

        if ( (right < _search->count)                         &&
             (d_internal_less(&heap[right],
                              &heap[next]) != 0)              )
        {
            next = right;
        }

        // no child is less: it rests here
        if (next == at)
        {
            break;
        }

        {
            const struct dj_parsegen_internal_abnf_due held = heap[at];

            heap[at]   = heap[next];
            heap[next] = held;
            at         = next;
        }
    }

    return least;
}

/**
 * @brief Whether one family comes before another of the same node where
 *        their derivations are equal: k-best's order, the higher priority,
 *        then the lower production, then the earlier family.
 *
 * @param[in] _forest  the forest.
 * @param[in] _a       a family.
 * @param[in] _b       another.
 * @return 1 if `_a` comes first; 0 otherwise.
 */
static int
d_internal_prefer(
    const struct dj_parsegen_forest* _forest,
    uint32_t                         _a,
    uint32_t                         _b
)
{
    const uint32_t pa = _forest->families[_a].production;
    const uint32_t pb = _forest->families[_b].production;
    const int32_t  qa = _forest->tables->production_priority[pa];
    const int32_t  qb = _forest->tables->production_priority[pb];

    // the higher priority, then the lower production, then the earlier
    if (qa != qb)
    {
        return (qa > qb) ? 1 : 0;
    }

    if (pa != pb)
    {
        return (pa < pb) ? 1 : 0;
    }

    return (_a < _b) ? 1 : 0;
}

/**
 * @brief Gives a family's owner the derivation through it, now that every
 *        child of the family is final, if it is less than the owner's, or
 *        equal and the family comes first.
 *
 * @param[in,out] _search  the search.
 * @param[in]     _family  the family.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_internal_offer(
    struct dj_parsegen_internal_abnf_search* _search,
    uint32_t                                 _family
)
{
    const uint32_t                                owner =
        _search->owner[_family];
    struct dj_parsegen_internal_abnf_least* const least =
        &_search->least[owner];
    struct dj_parsegen_internal_abnf_due          due   = {0};
    struct dj_parsegen_internal_abnf_due          held  = {0};

    // a final node takes nothing more
    if (least->done != 0u)
    {
        return 0;
    }

    // the family's children, and the owner itself unless it is intermediate
    due.cost  = _search->cost[_family];
    due.size  = ((_search->forest->nodes[owner].flags &
                  D_PARSEGEN_FOREST_INTERMEDIATE) != 0u)
                ? _search->size[_family]
                : d_sat_add_u64(_search->size[_family],
                                1u);
    held.cost = least->cost;
    held.size = least->size;

    // a first derivation, or a lesser one: taken, and the owner put due
    if ( (least->family == D_INTERNAL_READER_NONE)  ||
         (d_internal_less(&due,
                          &held) != 0)              )
    {
        least->cost   = due.cost;
        least->size   = due.size;
        least->family = _family;

        return d_internal_due_push(_search,
                                   owner,
                                   due.cost,
                                   due.size);
    }

    // an equal one: the family k-best's order puts first
    if ( (d_internal_less(&held,
                          &due) == 0)                        &&
         (d_internal_prefer(_search->forest,
                            _family,
                            least->family) != 0)             )
    {
        least->family = _family;
    }

    return 0;
}

/**
 * @brief Seeds a search: every leaf due at its own cost, as one node, and
 *        every family with no child offered to its owner.
 *
 * @param[in,out] _search  the search, linked.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_internal_search_seed(
    struct dj_parsegen_internal_abnf_search* _search
)
{
    const struct dj_parsegen_forest* const forest = _search->forest;

    // each node none yet, then seeded
    for (uint32_t n = 0u; n < forest->node_count; n++)
    {
        const struct dj_parsegen_forest_node* const node = &forest->nodes[n];

        _search->least[n].cost   = UINT64_MAX;
        _search->least[n].size   = UINT64_MAX;
        _search->least[n].family = D_INTERNAL_READER_NONE;
        _search->least[n].done   = 0u;

        // a leaf: its one derivation, of its own cost
        if (node->family_count == 0u)
        {
            _search->least[n].cost = node->cost;
            _search->least[n].size = 1u;

            if (d_internal_due_push(_search,
                                    n,
                                    node->cost,
                                    1u) != 0)
            {
                return -1;
            }

            continue;
        }

        // a family with no child is whole already
        for (uint32_t f = 0u; f < node->family_count; f++)
        {
            if ( (forest->families[node->first_family + f].child_count ==
                  0u)                                                    &&
                 (d_internal_offer(_search,
                                   node->first_family + f) != 0)        )
            {
                return -1;
            }
        }
    }

    return 0;
}

/**
 * @brief Runs a search: the least node due is final, and each family it
 *        is a child of takes its cost and size, offered to its owner once
 *        every child is final.
 *
 * @param[in,out] _search  the search, set up.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_internal_search_run(
    struct dj_parsegen_internal_abnf_search* _search
)
{
    // until no node is due
    while (_search->count > 0u)
    {
        const struct dj_parsegen_internal_abnf_due due =
            d_internal_due_pop(_search);
        struct dj_parsegen_internal_abnf_least* const least =
            &_search->least[due.node];

        // a node already final, or due at more than it now has
        if ( (least->done != 0u)        ||
             (due.cost != least->cost)  ||
             (due.size != least->size)  )
        {
            continue;
        }

        least->done = 1u;

        // each place the node holds in a family
        for (uint32_t at = _search->index[due.node];
             at < _search->index[due.node + 1u];
             at++)
        {
            const uint32_t family = _search->users[at];

            _search->cost[family] = d_sat_add_u64(_search->cost[family],
                                                  due.cost);
            _search->size[family] = d_sat_add_u64(_search->size[family],
                                                  due.size);

            // the family's last child: its owner offered the derivation
            if ( (--_search->pending[family] == 0u)            &&
                 (d_internal_offer(_search,
                                   family) != 0)              )
            {
                return -1;
            }
        }
    }

    return 0;
}

/**
 * @brief Links a search's arrays - each family's owner and the children it
 *        waits for, and each node's families as a child - then seeds it.
 *
 * @param[in,out] _search  the search, its arrays drawn.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_internal_search_link(
    struct dj_parsegen_internal_abnf_search* _search
)
{
    const struct dj_parsegen_forest* const forest = _search->forest;
    uint32_t* const                        index  = _search->index;

    // each node's families: their owner, their wait, each child's count
    for (uint32_t n = 0u; n < forest->node_count; n++)
    {
        const struct dj_parsegen_forest_node* const node = &forest->nodes[n];

        // each family of the node, its children counted where they are
        for (uint32_t f = 0u; f < node->family_count; f++)
        {
            const uint32_t                                family =
                node->first_family + f;
            const struct dj_parsegen_forest_family* const fam    =
                &forest->families[family];
            const uint32_t* const                         kids   =
                &forest->children[fam->first_child];

            _search->owner[family]   = n;
            _search->pending[family] = fam->child_count;
            _search->cost[family]    = fam->cost;
            _search->size[family]    = 0u;

            // each child counted once for every place it holds
            for (uint32_t c = 0u; c < fam->child_count; c++)
            {
                index[kids[c] + 1u]++;
            }
        }
    }

    // each node's places start where the node before it's end
    for (uint32_t n = 0u; n < forest->node_count; n++)
    {
        index[n + 1u] += index[n];
    }

    // each family filled into its children's places
    for (uint32_t f = 0u; f < forest->family_count; f++)
    {
        const struct dj_parsegen_forest_family* const fam  =
            &forest->families[f];
        const uint32_t* const                         kids =
            &forest->children[fam->first_child];

        // the child's next place takes the family
        for (uint32_t c = 0u; c < fam->child_count; c++)
        {
            _search->users[index[kids[c]]++] = f;
        }
    }

    // each run moved back to its start
    for (uint32_t n = forest->node_count; n > 0u; n--)
    {
        index[n] = index[n - 1u];
    }

    index[0] = 0u;

    return d_internal_search_seed(_search);
}

/**
 * @brief Sets a search up over a forest: its arrays drawn, linked and
 *        seeded.
 *
 * @param[out]    _search  the search.
 * @param[in]     _forest  the forest.
 * @param[in,out] _arena   where the search lives.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_internal_search_init(
    struct dj_parsegen_internal_abnf_search* _search,
    const struct dj_parsegen_forest*         _forest,
    struct dj_arena*                         _arena
)
{
    const uint32_t nodes    = _forest->node_count;
    const uint32_t families = _forest->family_count;
    uint32_t       children = 0u;

    // every family's children, laid out one after another
    for (uint32_t f = 0u; f < families; f++)
    {
        children += _forest->families[f].child_count;
    }

    memset(_search,
           0,
           sizeof(*_search));
    _search->forest  = _forest;
    _search->arena   = _arena;
    _search->least   = (struct dj_parsegen_internal_abnf_least*)
                       d_arena_allocate_array(_arena,
                                              (dj_mem_size)nodes + 1u,
                                              sizeof(*_search->least),
                                              8u);
    _search->owner   = (uint32_t*)d_arena_allocate_array(
                           _arena,
                           (dj_mem_size)families + 1u,
                           4u,
                           4u);
    _search->pending = (uint32_t*)d_arena_allocate_array(
                           _arena,
                           (dj_mem_size)families + 1u,
                           4u,
                           4u);
    _search->cost    = (uint64_t*)d_arena_allocate_array(
                           _arena,
                           (dj_mem_size)families + 1u,
                           8u,
                           8u);
    _search->size    = (uint64_t*)d_arena_allocate_array(
                           _arena,
                           (dj_mem_size)families + 1u,
                           8u,
                           8u);
    _search->index   = (uint32_t*)d_arena_allocate_zeroed_array(
                           _arena,
                           (dj_mem_size)nodes + 1u,
                           4u,
                           4u);
    _search->users   = (uint32_t*)d_arena_allocate_array(
                           _arena,
                           (dj_mem_size)children + 1u,
                           4u,
                           4u);

    // an arena that refused any of them
    if ( (!_search->least)    ||
         (!_search->owner)    ||
         (!_search->pending)  ||
         (!_search->cost)     ||
         (!_search->size)     ||
         (!_search->index)    ||
         (!_search->users)    )
    {
        return -1;
    }

    return d_internal_search_link(_search);
}

/**
 * @brief Whether a node can be derived more than one way of its own: it has
 *        two or more families, or its one family is a binarized production's
 *        and an intermediate node along that family's run has two or more.
 *
 * @param[in] _forest  the forest.
 * @param[in] _node    the node.
 * @return 1 if it can; 0 if it has one way to be derived, or none.
 */
static int
d_internal_ambiguous(
    const struct dj_parsegen_forest* _forest,
    uint32_t                         _node
)
{
    uint32_t node = _node;

    // down the run's intermediate nodes while each has one family
    while (_forest->nodes[node].family_count == 1u)
    {
        const uint32_t family = _forest->nodes[node].first_family;
        const uint32_t count  = _forest->families[family].child_count;
        const uint32_t last   = (count > 0u)
                                ? d_parsegen_forest_child(_forest,
                                                          family,
                                                          count - 1u)
                                : D_INTERNAL_READER_NONE;

        // a run with no intermediate node left is derived one way
        if ( (last == D_INTERNAL_READER_NONE)                           ||
             ((_forest->nodes[last].flags &
               D_PARSEGEN_FOREST_INTERMEDIATE) == 0u)                  )
        {
            return 0;
        }

        node = last;
    }

    return (_forest->nodes[node].family_count > 1u) ? 1 : 0;
}

/**
 * @brief The family a node's derivation takes, and its children's ranks:
 *        k-best's, or in a cyclic forest the node's least derivation's.
 *
 * @param[in,out] _walk  the walk.
 * @param[in]     _node  the node.
 * @param[in]     _rank  its rank.
 * @return The family, or D_INTERNAL_READER_NONE.
 */
static uint32_t
d_internal_choose(
    struct dj_parsegen_internal_abnf_walk* _walk,
    uint32_t                               _node,
    uint32_t                               _rank
)
{
    // with k-best, the family of the derivation of the rank asked for
    if (_walk->kbest != NULL)
    {
        return (d_parsegen_kbest_get(_walk->kbest,
                                     _node,
                                     _rank,
                                     NULL) == 1)
               ? d_parsegen_kbest_family(_walk->kbest,
                                         _node,
                                         _rank)
               : D_INTERNAL_READER_NONE;
    }

    // without, the family of the node's least derivation, once final
    return (_walk->least[_node].done != 0u) ? _walk->least[_node].family
                                            : D_INTERNAL_READER_NONE;
}

/**
 * @brief Makes a node of the walk a match, the last child of the match above
 *        it.
 *
 * @param[in,out] _walk    the walk; room for the match is made.
 * @param[in,out] _frame   the node's frame; its match becomes the new one.
 * @param[in]     _symbol  the node's symbol.
 * @param[in]     _end     where it ends.
 * @return 0.
 */
static int
d_internal_emit(
    struct dj_parsegen_internal_abnf_walk*  _walk,
    struct dj_parsegen_internal_abnf_frame* _frame,
    uint32_t                                _symbol,
    uint32_t                                _end
)
{
    const uint32_t                       index  = _walk->count++;
    const uint32_t                       parent = _frame->match;
    struct dj_parsegen_abnf_match* const match  = &_walk->matches[index];
    uint32_t* const                      before =
        (parent != D_INTERNAL_READER_NONE)
        ? &_walk->last[parent] : &_walk->last_root;

    match->symbol      = _symbol;
    match->start       = _frame->start;
    match->end         = _end;
    match->parent      = parent;
    match->first_child = D_INTERNAL_READER_NONE;
    match->next        = D_INTERNAL_READER_NONE;
    _walk->last[index] = D_INTERNAL_READER_NONE;

    if (*before != D_INTERNAL_READER_NONE)
    {
        _walk->matches[*before].next = index;
    }
    else if (parent != D_INTERNAL_READER_NONE)
    {
        _walk->matches[parent].first_child = index;
    }

    *before       = index;
    _frame->match = index;

    return 0;
}

/**
 * @brief Starts a node on the walk: where it starts, the family it takes, the
 *        match it is if its rule is reported, and the first node with two
 *        families.
 *
 * @param[in,out] _walk   the walk.
 * @param[in]     _node   the node.
 * @param[in]     _rank   its rank.
 * @param[in]     _at     the position the walk is at.
 * @param[in]     _match  the match above it.
 * @return 0 on success; -1 when the arena refused or the derivation is broken.
 */
static int
d_internal_push(
    struct dj_parsegen_internal_abnf_walk* _walk,
    uint32_t                               _node,
    uint32_t                               _rank,
    uint32_t                               _at,
    uint32_t                               _match
)
{
    const struct dj_parsegen_forest_node* const n     =
        &_walk->forest->nodes[_node];
    struct dj_parsegen_internal_abnf_frame*     frame = NULL;
    const uint32_t                              start =
        (n->start == D_PARSEGEN_NO_POSITION) ? _at
                                             : n->start;
    const uint32_t                              end   =
        (n->end == D_PARSEGEN_NO_POSITION) ? start
                                           : n->end;

    if ( (_walk->depth == _walk->room)          &&
         (d_internal_grow(
              _walk->arena,
              (void**)&_walk->frames,
              _walk->depth,
              &_walk->room,
              sizeof(*frame)) != 0)             )
    {
        return -1;
    }

    frame         = &_walk->frames[_walk->depth++];
    frame->node   = _node;
    frame->rank   = _rank;
    frame->child  = 0u;
    frame->start  = start;
    frame->at     = start;
    frame->match  = _match;
    frame->family = (n->family_count > 0u)
                    ? d_internal_choose(_walk,
                                        _node,
                                        _rank)
                    : D_INTERNAL_READER_NONE;

    // a node with families but none chosen cannot be walked
    if ( (n->family_count > 0u) &&
         (frame->family == D_INTERNAL_READER_NONE) )
    {
        return -1;
    }

    // the first node derived more than one way marks the input ambiguous;
    // an intermediate node's ways are its node's, found from there
    if ( (_walk->split == D_INTERNAL_READER_NONE)             &&
         ((n->flags & D_PARSEGEN_FOREST_INTERMEDIATE) == 0u)  &&
         (d_internal_ambiguous(_walk->forest,
                               _node) != 0)                   )
    {
        _walk->split       = _node;
        _walk->split_start = start;
        _walk->split_end   = end;
    }

    // a node of a reported rule, other than the top, is a match; an
    // intermediate node's symbol is a production, and it is never one
    if ( ((n->flags & (D_PARSEGEN_FOREST_TOP |
                       D_PARSEGEN_FOREST_INTERMEDIATE)) == 0u)  &&
         (n->symbol < _walk->reader->tables->symbol_count)      &&
         (_walk->reader->report[n->symbol])                     )
    {
        // room for one more match, and for its last child
        if ( ( (_walk->count == _walk->capacity)                         &&
               (d_internal_grow(
                    _walk->arena,
                    (void**)&_walk->matches,
                    _walk->count,
                    &_walk->capacity,
                    sizeof(*_walk->matches)) != 0) )                        ||
             ( (_walk->count == _walk->last_capacity)                    &&
               (d_internal_grow(
                    _walk->arena,
                    (void**)&_walk->last,
                    _walk->count,
                    &_walk->last_capacity,
                    sizeof(*_walk->last)) != 0) )                           )
        {
            return -1;
        }

        return d_internal_emit(_walk,
                               frame,
                               n->symbol,
                               end);
    }

    return 0;
}

/**
 * @brief Walks one derivation from the forest's top into matches.
 *
 * @param[in,out] _walk  the walk, set up.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_internal_walk(
    struct dj_parsegen_internal_abnf_walk* _walk
)
{
    const struct dj_parsegen_forest* const forest = _walk->forest;

    // the walk starts at the top
    if (d_internal_push(_walk,
                        forest->top,
                        0u,
                        0u,
                        D_INTERNAL_READER_NONE) != 0)
    {
        return -1;
    }

    // depth first, each node's chosen family's children in order
    while (_walk->depth > 0u)
    {
        const uint32_t top    = _walk->depth - 1u;
        const uint32_t family = _walk->frames[top].family;

        // a child of the chosen family not yet walked is pushed
        if ( (family != D_INTERNAL_READER_NONE)                         &&
             (_walk->frames[top].child <
              forest->families[family].child_count)                     )
        {
            const uint32_t index = _walk->frames[top].child++;
            const uint32_t child = d_parsegen_forest_child(forest,
                                                           family,
                                                           index);
            const uint32_t rank  = (_walk->kbest != NULL)
                                   ? d_parsegen_kbest_child(
                                         _walk->kbest,
                                         _walk->frames[top].node,
                                         _walk->frames[top].rank,
                                         index)
                                   : 0u;

            if (d_internal_push(
                    _walk,
                    child,
                    rank,
                    _walk->frames[top].at,
                    _walk->frames[top].match) != 0)
            {
                return -1;
            }

            continue;
        }

        // done: the node above goes on from where this one ends
        {
            const struct dj_parsegen_forest_node* const n =
                &forest->nodes[_walk->frames[top].node];
            const uint32_t end = (n->end == D_PARSEGEN_NO_POSITION)
                                 ? _walk->frames[top].start : n->end;

            _walk->depth--;

            // a node's end is where the node above it goes on from
            if (_walk->depth > 0u)
            {
                _walk->frames[_walk->depth - 1u].at = end;
            }
        }
    }

    return 0;
}

/**
 * @brief Reports a reading that matched nothing: where, and what could have
 *        come there - the bytes of every expected terminal as one class, and
 *        the end of the input if it could have stopped there.
 *
 * @param[in]     _reader  the reader.
 * @param[in]     _result  the result, its position set.
 * @param[in]     _bytes   the input.
 * @param[in,out] _diag    the sink.
 */
static void
d_internal_expected(
    const struct dj_parsegen_abnf_reader* _reader,
    const struct dj_parsegen_abnf_result* _result,
    const char*                           _bytes,
    struct dj_parse_diag_sink*            _diag
)
{
    const struct dj_parsegen_tables* const t   = _reader->tables;
    struct dj_parse_charset                set = {0};
    const int                              end =
        d_parsegen_termset_test(&_result->expected,
                                D_PARSEGEN_LR_END);

    char rendered[D_INTERNAL_READER_MESSAGE / 2u] = {0};
    char message[D_INTERNAL_READER_MESSAGE]       = {0};

    d_parse_charset_clear(&set);

    // the expected terminals' bytes
    for (uint32_t byte = 0u; byte < 256u; byte++)
    {
        const uint32_t terminal = (uint32_t)t->bytemap[byte];

        if ( (terminal != 0xFFFFu)                        &&
             (d_parsegen_termset_test(&_result->expected,
                                      terminal))          )
        {
            d_parse_charset_add(&set,
                                (unsigned char)byte);
        }
    }

    (void)d_parse_charset_render(&set,
                                 rendered,
                                 sizeof(rendered));

    const int bytes = (d_parse_charset_count(&set) != 0u);

    (void)snprintf(message,
                   sizeof(message),
                   "no match at line %lu, column %lu: expected %s%s%s",
                   (unsigned long)_result->line,
                   (unsigned long)_result->column,
                   (bytes) ? rendered : "",
                   ( (end) &&
                     (bytes) ) ? " or " : "",
                   (end) ? "the end of the input"
                         : ((bytes) ? "" : "nothing"));
    d_parsegen_abnf_internal_report(_diag,
                                    (int)D_PARSE_SEVERITY_ERROR,
                                    (int)D_PARSEGEN_DIAG_ABNF_NO_MATCH,
                                    _bytes,
                                    0u,
                                    _result->at,
                                    0u,
                                    message);

    return;
}

/**
 * @brief The tree of a reading that matched, and where its trees part if they
 *        do.
 *
 * @param[in]     _reader  the reader.
 * @param[in]     _flags   the reading's flags.
 * @param[in,out] _arena   where the tree lives.
 * @param[in,out] _result  the result; its forest parsed.
 * @param[in]     _bytes   the input.
 * @param[in,out] _diag    the sink.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_internal_tree(
    const struct dj_parsegen_abnf_reader* _reader,
    uint32_t                              _flags,
    struct dj_arena*                      _arena,
    struct dj_parsegen_abnf_result*       _result,
    const char*                           _bytes,
    struct dj_parse_diag_sink*            _diag
)
{
    struct dj_parsegen_internal_abnf_walk   walk   = {0};
    struct dj_parsegen_kbest                kbest  = {0};
    struct dj_parsegen_internal_abnf_search search = {0};

    memset(&walk,
           0,
           sizeof(walk));
    walk.reader    = _reader;
    walk.forest    = &_result->forest;
    walk.arena     = _arena;
    walk.split     = D_INTERNAL_READER_NONE;
    walk.last_root = D_INTERNAL_READER_NONE;

    // an acyclic forest is ranked, so its best derivation can be walked
    if (!_result->forest.cyclic)
    {
        if (d_parsegen_kbest_init(&kbest,
                                  &_result->forest,
                                  _arena) != 0)
        {
            return -1;
        }

        walk.kbest = &kbest;
    }

    // a cyclic forest is searched for each node's least derivation
    if (_result->forest.cyclic)
    {
        // an arena that refused
        if ( (d_internal_search_init(&search,
                                     &_result->forest,
                                     _arena) != 0)        ||
             (d_internal_search_run(&search) != 0)        )
        {
            return -1;
        }

        walk.least = search.least;
    }

    if (d_internal_walk(&walk) != 0)
    {
        return -1;
    }

    _result->matches     = walk.matches;
    _result->match_count = walk.count;
    _result->status      = (uint32_t)D_PARSEGEN_ABNF_MATCHED;

    // an ambiguous input is an error unless the best derivation was asked for
    if ( ((_flags & D_PARSEGEN_ABNF_BEST) == 0u)  &&
         (walk.split != D_INTERNAL_READER_NONE)   )
    {
        char message[D_INTERNAL_READER_MESSAGE] = {0};

        _result->status = (uint32_t)D_PARSEGEN_ABNF_AMBIGUOUS;
        _result->at     = walk.split_start;
        _result->length = walk.split_end - walk.split_start;
        d_parsegen_abnf_internal_line(_bytes,
                                      _result->at,
                                      &_result->line,
                                      &_result->column);
        (void)snprintf(message,
                       sizeof(message),
                       "the input matches in more than one way: the "
                       "readings part at line %lu, column %lu, over %lu "
                       "bytes, as `%.100s`",
                       (unsigned long)_result->line,
                       (unsigned long)_result->column,
                       (unsigned long)_result->length,
                       d_parsegen_tables_symbol_name(
                           _reader->tables,
                           _result->forest.nodes[walk.split].symbol));
        d_parsegen_abnf_internal_report(_diag,
                                        (int)D_PARSE_SEVERITY_ERROR,
                                        (int)D_PARSEGEN_DIAG_ABNF_AMBIGUOUS,
                                        _bytes,
                                        0u,
                                        _result->at,
                                        _result->length,
                                        message);
    }

    return 0;
}

/*
d_parsegen_abnf_parse
  Parses the bytes with the reader's tables; on a match, walks the forest to the
matches, refusing where two readings part unless D_PARSEGEN_ABNF_BEST; on none,
locates the furthest byte reached and takes the forest's expected set.
*/
int
d_parsegen_abnf_parse(
    const struct dj_parsegen_abnf_reader*   _reader,
    const void*                             _bytes,
    size_t                                  _length,
    uint32_t                                _flags,
    const struct dj_parsegen_parse_options* _options,
    struct dj_arena*                        _arena,
    struct dj_parsegen_abnf_result*         _result,
    struct dj_parse_diag_sink*              _diag
)
{
    if ( (!_reader)          ||
         (!_reader->tables)  ||
         (!_reader->report)  ||
         (!_arena)           ||
         (!_result) )
    {
        return -1;
    }

    const char* const bytes = (const char*)_bytes;

    memset(_result,
           0,
           sizeof(*_result));

    if (d_parsegen_parse_bytes(_reader->tables,
                               _bytes,
                               _length,
                               _options,
                               _arena,
                               &_result->forest,
                               NULL) != 0)
    {
        return -1;
    }

    _result->expected = _result->forest.expected;

    // a parse that hit a cap says so
    if (_result->forest.status == (uint32_t)D_PARSEGEN_PARSE_LIMIT)
    {
        _result->status = (uint32_t)D_PARSEGEN_ABNF_LIMIT;
        d_parsegen_abnf_internal_report(_diag,
                                        (int)D_PARSE_SEVERITY_ERROR,
                                        (int)D_PARSEGEN_DIAG_ABNF_LIMIT,
                                        NULL,
                                        0u,
                                        0u,
                                        0u,
                                        "the reading reached a cap");

        return 0;
    }

    // a parse that matched nothing says so
    if (_result->forest.status == (uint32_t)D_PARSEGEN_PARSE_FAILED)
    {
        _result->status = (uint32_t)D_PARSEGEN_ABNF_NO_MATCH;
        _result->at     = _result->forest.furthest;
        d_parsegen_abnf_internal_line(bytes,
                                      _result->at,
                                      &_result->line,
                                      &_result->column);
        d_internal_expected(_reader,
                            _result,
                            bytes,
                            _diag);

        return 0;
    }

    return d_internal_tree(_reader,
                           _flags,
                           _arena,
                           _result,
                           bytes,
                           _diag);
}
