/*******************************************************************************
* djinterp [c][parsegen]                                            lr_example.c
*
*   Counterexamples for conflicts, after Isradisaikul and Myers.
*   THE PREFIX. A breadth-first search over (state, item, whether the conflict's
* terminal may follow) - their lookahead-sensitive search, with the lookahead
* reduced to the one terminal that matters - finds the shortest viable prefix
* by which the first action's item is reached with the terminal after it.
*   THE OTHER ACTION. A backward search along that same prefix finds a chain of
* items by which the second action - the shift, or another reduction with the
* terminal after it - is reached on the same prefix.
*   UNIFYING. Two parser configurations then run in lockstep from the shared
* prefix, one taking each action, each reducing as LR(0) allows and both
* shifting the same symbols - terminals or nonterminals - until their stacks
* are the same. Two derivations of one sentential form are an ambiguity, and
* completing the common stack and expanding every nonterminal to its shortest
* string gives a string of terminals with both. The search is bounded by a
* budget, as theirs is by time.
*   NON-UNIFYING. When the budget runs out, the two chains give two strings
* that agree up to the conflict and its terminal: where one more terminal of
* lookahead would decide.
*
*
* path:      /src/djinterp/modules/parsegen/c/lr_example.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.11
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/parsegen/c/lr.h"  // corresponding header
// std
#include <stdio.h>   // snprintf
#include <string.h>  // memset
// djinterp
#include "./lr_internal.h"  // the generator's state


// D_INTERNAL_EX_INFINITE
//   macro: a length no string has.
#define D_INTERNAL_EX_INFINITE      0x3FFFFFFFu

// D_INTERNAL_EX_MAX_SHIFTS
//   macro: the most symbols the unifying search shifts past the conflict.
#define D_INTERNAL_EX_MAX_SHIFTS    10u

// D_INTERNAL_EX_MAX_REDUCED
//   macro: the most stacks one side's reductions may reach in one step.
#define D_INTERNAL_EX_MAX_REDUCED   48u

// dj_parsegen_internal_ex
//   struct: one search's working state, over the tables alone.
struct dj_parsegen_internal_ex
{
    const struct dj_parsegen_tables* t;
    struct dj_arena*                 arena;
    uint32_t                         budget;
    uint32_t                         token;
    uint32_t*                        item_base;
    uint32_t*                        item_production;
    uint32_t*                        first_production;
    uint32_t*                        min_length;
    uint32_t*                        min_production;
    uint32_t*                        lead_length;
    uint32_t*                        lead_production;
    uint32_t*                        lead_position;
    struct dj_parsegen_termset*      first;
    struct dj_parsegen_lr_vec        nodes;
    struct dj_parsegen_lr_vec        scratch;
    struct dj_parsegen_lr_vec        entries;
    struct dj_parsegen_lr_vec        trees;
    struct dj_parsegen_lr_vec        kids;
    struct dj_parsegen_lr_vec        pairs;
    struct dj_parsegen_lr_vec        reduced[2];
    uint32_t                         items;
};

// dj_parsegen_internal_ex_entry
//   struct: one cell of a persistent parser stack in the unifying search:
// its state, the cell below it, its depth, the derivation of its symbol, and
// a digest of the states from the bottom up to it.
struct dj_parsegen_internal_ex_entry
{
    uint32_t state;
    uint32_t parent;
    uint32_t depth;
    uint32_t tree;
    uint64_t hash;
};

// dj_parsegen_internal_ex_tree
//   struct: a derivation in the unifying search, its children in `kids`; a
// leaf, production D_PARSEGEN_LR_NONE, is expanded at its shortest later.
struct dj_parsegen_internal_ex_tree
{
    uint32_t symbol;
    uint32_t production;
    uint32_t first;
    uint32_t count;
};

// dj_parsegen_internal_ex_pair
//   struct: the two configurations of the unifying search, after `shifts`
// symbols shifted by both.
struct dj_parsegen_internal_ex_pair
{
    uint32_t a;
    uint32_t b;
    uint32_t shifts;
    uint32_t reserved;
};

/**
 * @brief Zeroed storage from the search's arena.
 *
 * @param[in,out] _ex      the search.
 * @param[in]     _count   the entries.
 * @param[in]     _stride  the size of one.
 * @return The storage, or NULL when the arena refused.
 */
static void*
d_parsegen_ex_internal_alloc(
    struct dj_parsegen_internal_ex* _ex,
    uint32_t                        _count,
    uint32_t                        _stride
)
{
    void* const data = d_arena_allocate_array(_ex->arena,
                                              (_count > 0u) ? _count : 1u,
                                              _stride,
                                              8u);

    // scratch starts zeroed
    if (data != NULL)
    {
        memset(data,
               0,
               (size_t)((_count > 0u) ? _count : 1u) * _stride);
    }

    return data;
}

/**
 * @brief Appends a zeroed entry to an arena array, doubling it when full.
 *
 * @param[in,out] _ex   the search.
 * @param[in,out] _vec  the array.
 * @return The entry, or NULL when the arena refused.
 */
static void*
d_parsegen_ex_internal_push(
    struct dj_parsegen_internal_ex* _ex,
    struct dj_parsegen_lr_vec*      _vec
)
{
    // a full vector doubles
    if (_vec->count >= _vec->capacity)
    {
        const uint32_t capacity = (_vec->capacity > 0u) ? _vec->capacity * 2u
                                                        : 64u;
        void* const    grown    = d_parsegen_ex_internal_alloc(_ex,
                                                               capacity,
                                                               _vec->stride);

        // the arena refused: the search stops
        if (!grown)
        {
            return NULL;
        }

        // what the old array held, carried over
        if (_vec->count > 0u)
        {
            memcpy(grown,
                   _vec->data,
                   (size_t)_vec->count * (size_t)_vec->stride);
        }

        _vec->data     = grown;
        _vec->capacity = capacity;
    }

    char* const entry = (char*)_vec->data +
                        ((size_t)_vec->count++ * (size_t)_vec->stride);

    memset(entry,
           0,
           (size_t)_vec->stride);

    return entry;
}

/**
 * @brief A production's right-hand side symbol at a position.
 *
 * @param[in] _t   the tables.
 * @param[in] _p   the production.
 * @param[in] _at  the position.
 * @return The symbol, or D_PARSEGEN_LR_NONE past the end.
 */
static uint32_t
d_parsegen_ex_internal_rhs(
    const struct dj_parsegen_tables* _t,
    uint32_t                         _p,
    uint32_t                         _at
)
{
    // past the end of the right side there is no symbol
    if (_at >= d_parsegen_tables_rhs_length(_t,
                                            _p))
    {
        return D_PARSEGEN_LR_NONE;
    }

    return _t->rhs[_t->production_rhs[_p] + _at];
}

/**
 * @brief Whether a symbol derives nothing.
 *
 * @param[in] _t       the tables.
 * @param[in] _symbol  the symbol.
 * @return 1 if it does; 0 otherwise.
 */
static int
d_parsegen_ex_internal_nullable(
    const struct dj_parsegen_tables* _t,
    uint32_t                         _symbol
)
{
    return ((_t->symbol_flags[_symbol] & D_PARSEGEN_SYMBOL_NULLABLE) != 0u)
           ? 1
           : 0;
}

/**
 * @brief Each symbol's shortest string, and the production that gives it, by a
 *        fixed point that records a production only when it strictly improves -
 *        so following the records always terminates.
 *
 * @param[in,out] _ex  the search.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_parsegen_ex_internal_shortest(
    struct dj_parsegen_internal_ex* _ex
)
{
    const struct dj_parsegen_tables* const t = _ex->t;
    int changed = 1;

    _ex->min_length     =
        (uint32_t*)d_parsegen_ex_internal_alloc(_ex,
                                                t->symbol_count,
                                                4u);
    _ex->min_production =
        (uint32_t*)d_parsegen_ex_internal_alloc(_ex,
                                                t->symbol_count,
                                                4u);

    if ( (!_ex->min_length) ||
         (!_ex->min_production) )
    {
        return -1;
    }

    // a terminal is one long; a nonterminal not yet derived, infinitely
    for (uint32_t s = 0u; s < t->symbol_count; s++)
    {
        _ex->min_length[s]     = (s < t->terminal_count)
                                 ? 1u : D_INTERNAL_EX_INFINITE;
        _ex->min_production[s] = D_PARSEGEN_LR_NONE;
    }

    // round after round, until no shortest length shrinks
    while (changed)
    {
        changed = 0;

        // each production offers its left-hand side a derivation
        for (uint32_t p = 0u; p < t->production_count; p++)
        {
            uint32_t total = 0u;

            // the sum of its symbols' shortest lengths, capped at infinity
            for (uint32_t at = 0u;
                 at < d_parsegen_tables_rhs_length(t,
                                                   p);
                 at++)
            {
                total += _ex->min_length[d_parsegen_ex_internal_rhs(t,
                                                                    p,
                                                                    at)];
                total  = (total > D_INTERNAL_EX_INFINITE)
                         ? D_INTERNAL_EX_INFINITE : total;
            }

            // a shorter derivation replaces the one known
            if (total < _ex->min_length[t->production_lhs[p]])
            {
                _ex->min_length[t->production_lhs[p]]     = total;
                _ex->min_production[t->production_lhs[p]] = p;
                changed                                   = 1;
            }
        }
    }

    return 0;
}

/**
 * @brief One production's best way to begin with the search's terminal: its
 *        first symbols that derive nothing, then one that begins with the
 *        terminal, then the rest at their shortest.
 *
 * @param[in]  _ex        the search.
 * @param[in]  _p         the production.
 * @param[out] _position  receives where the leading symbol is.
 * @return The length of the string, or D_INTERNAL_EX_INFINITE.
 */
static uint32_t
d_parsegen_ex_internal_lead_one(
    const struct dj_parsegen_internal_ex* _ex,
    uint32_t                              _p,
    uint32_t*                             _position
)
{
    const struct dj_parsegen_tables* const t      = _ex->t;
    const uint32_t                         length =
        d_parsegen_tables_rhs_length(t,
                                     _p);
    uint32_t                               best   = D_INTERNAL_EX_INFINITE;

    // each place the lead could stand in the production
    for (uint32_t at = 0u; at < length; at++)
    {
        const uint32_t symbol = d_parsegen_ex_internal_rhs(t,
                                                           _p,
                                                           at);
        uint32_t       total  = (symbol == _ex->token)
                                ? 1u
                                : ( (symbol >= t->terminal_count)
                                    ? _ex->lead_length[symbol]
                                    : D_INTERNAL_EX_INFINITE );

        // the symbols after it, at their shortest
        for (uint32_t rest = at + 1u;
             ( (rest < length) &&
               (total < D_INTERNAL_EX_INFINITE) );
             rest++)
        {
            total += _ex->min_length[d_parsegen_ex_internal_rhs(t,
                                                                _p,
                                                                rest)];
        }

        // the shortest so far is kept, with where its lead stands
        if (total < best)
        {
            best       = total;
            *_position = at;
        }

        // only a symbol that derives nothing may come before the lead
        if (!d_parsegen_ex_internal_nullable(t,
                                             symbol))
        {
            break;
        }
    }

    return (best > D_INTERNAL_EX_INFINITE) ? D_INTERNAL_EX_INFINITE : best;
}

/**
 * @brief Each nonterminal's shortest string that begins with the search's
 *        terminal, by the same strictly-improving fixed point.
 *
 * @param[in,out] _ex  the search; its shortest strings are known.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_parsegen_ex_internal_leading(
    struct dj_parsegen_internal_ex* _ex
)
{
    const struct dj_parsegen_tables* const t = _ex->t;
    int changed = 1;

    _ex->lead_length     =
        (uint32_t*)d_parsegen_ex_internal_alloc(_ex,
                                                t->symbol_count,
                                                4u);
    _ex->lead_production =
        (uint32_t*)d_parsegen_ex_internal_alloc(_ex,
                                                t->symbol_count,
                                                4u);
    _ex->lead_position   =
        (uint32_t*)d_parsegen_ex_internal_alloc(_ex,
                                                t->symbol_count,
                                                4u);

    if ( (!_ex->lead_length)     ||
         (!_ex->lead_production) ||
         (!_ex->lead_position) )
    {
        return -1;
    }

    // the token's own lead is one long; every other symbol's, unknown
    for (uint32_t s = 0u; s < t->symbol_count; s++)
    {
        _ex->lead_length[s] = D_INTERNAL_EX_INFINITE;
    }

    // round after round, until no lead length shrinks
    while (changed)
    {
        changed = 0;

        // each production offers its left-hand side a derivation with the lead
        for (uint32_t p = 0u; p < t->production_count; p++)
        {
            uint32_t       position = 0u;
            const uint32_t total    =
                d_parsegen_ex_internal_lead_one(_ex,
                                                p,
                                                &position);

            // a shorter one replaces the one known
            if (total < _ex->lead_length[t->production_lhs[p]])
            {
                _ex->lead_length[t->production_lhs[p]]     = total;
                _ex->lead_production[t->production_lhs[p]] = p;
                _ex->lead_position[t->production_lhs[p]]   = position;
                changed                                    = 1;
            }
        }
    }

    return 0;
}

/**
 * @brief Numbers the items as the generator numbers them: each production's
 *        begin where the one before ends, one more than its length apart.
 *
 * @param[in,out] _ex  the search.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_parsegen_ex_internal_items(
    struct dj_parsegen_internal_ex* _ex
)
{
    const struct dj_parsegen_tables* const t = _ex->t;

    _ex->item_base =
        (uint32_t*)d_parsegen_ex_internal_alloc(_ex,
                                                t->production_count + 1u,
                                                4u);

    if (!_ex->item_base)
    {
        return -1;
    }

    // each production's items begin where the one before ends
    for (uint32_t p = 0u; p < t->production_count; p++)
    {
        _ex->item_base[p + 1u] = _ex->item_base[p] +
                                 d_parsegen_tables_rhs_length(t,
                                                              p) + 1u;
    }

    _ex->items           = _ex->item_base[t->production_count];
    _ex->item_production = (uint32_t*)d_parsegen_ex_internal_alloc(_ex,
                                                                   _ex->items,
                                                                   4u);

    if (!_ex->item_production)
    {
        return -1;
    }

    // each item's production
    for (uint32_t p = 0u; p < t->production_count; p++)
    {
        for (uint32_t i = _ex->item_base[p]; i < _ex->item_base[p + 1u]; i++)
        {
            _ex->item_production[i] = p;
        }
    }

    return 0;
}

/**
 * @brief Every nonterminal's FIRST set, and where each nonterminal's
 *        productions begin; items numbered as the generator numbers them.
 *
 * @param[in,out] _ex  the search.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_parsegen_ex_internal_first(
    struct dj_parsegen_internal_ex* _ex
)
{
    const struct dj_parsegen_tables* const t            = _ex->t;
    const uint32_t                         nonterminals =
        t->symbol_count - t->terminal_count;
    int                                    changed      = 1;

    _ex->first            =
        (struct dj_parsegen_termset*)d_parsegen_ex_internal_alloc(
            _ex,
            nonterminals,
            (uint32_t)sizeof(struct dj_parsegen_termset));
    _ex->first_production =
        (uint32_t*)d_parsegen_ex_internal_alloc(_ex,
                                                nonterminals + 1u,
                                                4u);

    if ( (!_ex->first)                            ||
         (!_ex->first_production)                 ||
         (d_parsegen_ex_internal_items(_ex) != 0) )
    {
        return -1;
    }

    // where each nonterminal's productions begin
    for (uint32_t nt = 0u, p = 0u; nt <= nonterminals; nt++)
    {
        while ( (p < t->production_count) &&
                (t->production_lhs[p] < t->terminal_count + nt) )
        {
            p++;
        }

        _ex->first_production[nt] = p;

        if ( (nt < nonterminals)                                       &&
             (d_parsegen_termset_alloc(&_ex->first[nt],
                                       _ex->arena,
                                       t->terminal_count) != 0)        )
        {
            return -1;
        }
    }

    while (changed)
    {
        changed = 0;

        // each production adds to its left-hand side's FIRST
        for (uint32_t p = 0u; p < t->production_count; p++)
        {
            struct dj_parsegen_termset* const out =
                &_ex->first[t->production_lhs[p] - t->terminal_count];

            // the right side's FIRST, while every symbol before can be empty
            for (uint32_t at = 0u;
                 at < d_parsegen_tables_rhs_length(t,
                                                   p);
                 at++)
            {
                const uint32_t s = d_parsegen_ex_internal_rhs(t,
                                                              p,
                                                              at);

                changed |= (s < t->terminal_count)
                           ? d_parsegen_termset_add(out,
                                                    s)
                           : d_parsegen_termset_unite(
                                 out,
                                 &_ex->first[s - t->terminal_count]);

                // a symbol that cannot be empty ends the right side's FIRST
                if (!d_parsegen_ex_internal_nullable(t,
                                                     s))
                {
                    break;
                }
            }
        }
    }

    return 0;
}

// dj_parsegen_internal_ex_node
//   struct: one node of a breadth-first search over state-items: forward,
// (state, item, flag); backward, (stack position, item, flag). `flag` is 1
// while the conflict's terminal must still follow the item's production.
struct dj_parsegen_internal_ex_node
{
    uint32_t place;
    uint32_t item;
    uint32_t flag;
    uint32_t parent;
};

// dj_parsegen_internal_ex_set
//   struct: an open-addressed set of 64-bit keys, for what a search has seen.
struct dj_parsegen_internal_ex_set
{
    uint64_t* keys;
    uint32_t  capacity;
    uint32_t  count;
};

// dj_parsegen_internal_ex_chain
//   struct: a derivation's open items along a prefix, outermost first: each
// level's production, the stack position it began at, and its dot.
struct dj_parsegen_internal_ex_chain
{
    uint32_t* production;
    uint32_t* position;
    uint32_t* dot;
    uint32_t  levels;
};

// dj_parsegen_internal_ex_prefix
//   struct: the shared prefix: its states (depth + 1) and the symbols shifted
// between them (depth, symbol[k] entering state[k + 1]).
struct dj_parsegen_internal_ex_prefix
{
    uint32_t* state;
    uint32_t* symbol;
    uint32_t  depth;
};

/**
 * @brief Adds a key to a seen-set, growing it at half full.
 *
 * @param[in,out] _ex   the search.
 * @param[in,out] _set  the set.
 * @param[in]     _key  the key; never all ones.
 * @return 1 if it was new; 0 if it was there; -1 when the arena refused.
 */
static int
d_parsegen_ex_internal_insert(
    struct dj_parsegen_internal_ex*     _ex,
    struct dj_parsegen_internal_ex_set* _set,
    uint64_t                            _key
)
{
    // the set is kept at most half full: past that it doubles
    if ((_set->count + 1u) * 2u > _set->capacity)
    {
        struct dj_parsegen_internal_ex_set grown = {0};

        grown.capacity = (_set->capacity > 0u) ? _set->capacity * 2u : 1024u;
        grown.count    = 0u;
        grown.keys     = (uint64_t*)d_parsegen_ex_internal_alloc(_ex,
                                                                 grown.capacity,
                                                                 8u);

        if (!grown.keys)
        {
            return -1;
        }

        memset(grown.keys,
               0xFF,
               (size_t)grown.capacity * 8u);

        // every key of the old table, rehashed
        for (uint32_t at = 0u; at < _set->capacity; at++)
        {
            if (_set->keys[at] != ~(uint64_t)0u)
            {
                (void)d_parsegen_ex_internal_insert(_ex,
                                                    &grown,
                                                    _set->keys[at]);
            }
        }

        *_set = grown;
    }

    uint32_t slot = (uint32_t)((_key * 0x9E3779B97F4A7C15ULL) >> 33) &
                    (_set->capacity - 1u);

    // linear probing to the key, or to a free slot
    while (_set->keys[slot] != ~(uint64_t)0u)
    {
        // a key already there is not added again
        if (_set->keys[slot] == _key)
        {
            return 0;
        }

        slot = (slot + 1u) & (_set->capacity - 1u);
    }

    _set->keys[slot] = _key;
    _set->count++;

    return 1;
}

/**
 * @brief The state a state shifts a terminal to, or goes to on a nonterminal.
 *
 * @param[in] _t       the tables.
 * @param[in] _state   the state.
 * @param[in] _symbol  the symbol.
 * @return The state, or D_PARSEGEN_LR_NONE.
 */
static uint32_t
d_parsegen_ex_internal_shift(
    const struct dj_parsegen_tables* _t,
    uint32_t                         _state,
    uint32_t                         _symbol
)
{
    // a nonterminal moves by goto
    if (_symbol >= _t->terminal_count)
    {
        return d_parsegen_tables_goto(_t,
                                      _state,
                                      _symbol);
    }

    const struct dj_parsegen_action* action = NULL;

    const uint32_t count = d_parsegen_tables_actions(_t,
                                                     _state,
                                                     _symbol,
                                                     &action);

    // a terminal by its shift
    for (uint32_t at = 0u; at < count; at++)
    {
        if (action[at].kind == (uint16_t)D_PARSEGEN_ACTION_SHIFT)
        {
            return action[at].value;
        }
    }

    return D_PARSEGEN_LR_NONE;
}

/**
 * @brief Whether the conflict's terminal can come right after an item's next
 *        symbol
 *
 * @param[in] _ex    the search.
 * @param[in] _item  the item whose next symbol is being entered.
 * @param[in] _flag  whether the terminal may follow the item's production.
 * @return 1 if it can; 0 otherwise.
 *
 * - in what is left of its production, or, where that can derive nothing,
 * after the production itself.
 */
static uint32_t
d_parsegen_ex_internal_follows(
    const struct dj_parsegen_internal_ex* _ex,
    uint32_t                              _item,
    uint32_t                              _flag
)
{
    const struct dj_parsegen_tables* const t   = _ex->t;
    const uint32_t                         p   = _ex->item_production[_item];
    const uint32_t                         len = d_parsegen_tables_rhs_length(
                                                     t,
                                                     p);

    // each symbol after the item's next one
    for (uint32_t at = _item - _ex->item_base[p] + 1u; at < len; at++)
    {
        const uint32_t s = d_parsegen_ex_internal_rhs(t,
                                                      p,
                                                      at);

        // the token itself follows
        if (s == _ex->token)
        {
            return 1u;
        }

        // a nonterminal whose FIRST holds the token follows with it
        if ( (s >= t->terminal_count)                                     &&
             (d_parsegen_termset_test(&_ex->first[s - t->terminal_count],
                                      _ex->token))                        )
        {
            return 1u;
        }

        // a symbol that cannot be empty ends the search
        if (!d_parsegen_ex_internal_nullable(t,
                                             s))
        {
            return 0u;
        }
    }

    return _flag;
}

/**
 * @brief Queues a search node unless it was seen.
 *
 * @param[in,out] _ex      the search.
 * @param[in,out] _nodes   the queue.
 * @param[in,out] _seen    the seen-set.
 * @param[in]     _place   its state or position.
 * @param[in]     _item    its item.
 * @param[in]     _flag    its flag.
 * @param[in]     _parent  the node it came from.
 * @return 0 on success; -1 when the arena refused or the budget is spent.
 */
static int
d_parsegen_ex_internal_visit(
    struct dj_parsegen_internal_ex*     _ex,
    struct dj_parsegen_lr_vec*          _nodes,
    struct dj_parsegen_internal_ex_set* _seen,
    uint32_t                            _place,
    uint32_t                            _item,
    uint32_t                            _flag,
    uint32_t                            _parent
)
{
    const uint64_t key   = ((uint64_t)_place * (uint64_t)_ex->items + _item) *
                           2u + _flag;
    const int      fresh = d_parsegen_ex_internal_insert(_ex,
                                                         _seen,
                                                         key);

    // a node seen before is not made again
    if (fresh <= 0)
    {
        return fresh;
    }

    // past the budget the search stops
    if (_nodes->count >= _ex->budget * 16u)
    {
        return -1;
    }

    struct dj_parsegen_internal_ex_node* const node =
        (struct dj_parsegen_internal_ex_node*)
        d_parsegen_ex_internal_push(_ex,
                                    _nodes);

    if (!node)
    {
        return -1;
    }

    node->place  = _place;
    node->item   = _item;
    node->flag   = _flag;
    node->parent = _parent;

    return 0;
}

/**
 * @brief Takes a node of the forward search a step on: shifts its item's next
 *        symbol, and for a nonterminal opens each of its productions.
 *
 * @param[in,out] _ex     the search.
 * @param[in,out] _nodes  the search's nodes.
 * @param[in,out] _seen   the nodes already made.
 * @param[in]     _at     the node.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_parsegen_ex_internal_step(
    struct dj_parsegen_internal_ex*     _ex,
    struct dj_parsegen_lr_vec*          _nodes,
    struct dj_parsegen_internal_ex_set* _seen,
    uint32_t                            _at
)
{
    const struct dj_parsegen_tables* const    t    = _ex->t;
    const struct dj_parsegen_internal_ex_node node =
        ((const struct dj_parsegen_internal_ex_node*)_nodes->data)[_at];
    const uint32_t                            p    =
        _ex->item_production[node.item];
    const uint32_t                            next =
        d_parsegen_ex_internal_rhs(t,
                                   p,
                                   node.item - _ex->item_base[p]);

    // a complete item moves nowhere
    if (next == D_PARSEGEN_LR_NONE)
    {
        return 0;
    }

    const uint32_t to = d_parsegen_ex_internal_shift(t,
                                                     node.place,
                                                     next);

    // the next symbol shifted, where the state has a move on it
    if ( (to != D_PARSEGEN_LR_NONE)                    &&
         (d_parsegen_ex_internal_visit(_ex,
                                       _nodes,
                                       _seen,
                                       to,
                                       node.item + 1u,
                                       node.flag,
                                       _at) < 0)       )
    {
        return -1;
    }

    // only a nonterminal opens productions
    if (next < t->terminal_count)
    {
        return 0;
    }

    const uint32_t flag = d_parsegen_ex_internal_follows(_ex,
                                                         node.item,
                                                         node.flag);

    // each of the nonterminal's productions, its dot at the start
    for (uint32_t q = _ex->first_production[next - t->terminal_count];
         q < _ex->first_production[next - t->terminal_count + 1u];
         q++)
    {
        if (d_parsegen_ex_internal_visit(_ex,
                                         _nodes,
                                         _seen,
                                         node.place,
                                         _ex->item_base[q],
                                         flag,
                                         _at) < 0)
        {
            return -1;
        }
    }

    return 0;
}

/**
 * @brief The shortest lookahead-sensitive path to an item in a state with the
 *        conflict's terminal after it.
 *
 * @param[in,out] _ex     the search.
 * @param[in]     _state  the conflict's state.
 * @param[in]     _item   the item to reach.
 * @param[out]    _nodes  receives the search; the goal is its last node.
 * @return 1 if a path was found; 0 if not; -1 when the arena refused.
 */
static int
d_parsegen_ex_internal_forward(
    struct dj_parsegen_internal_ex* _ex,
    uint32_t                        _state,
    uint32_t                        _item,
    struct dj_parsegen_lr_vec*      _nodes
)
{
    const struct dj_parsegen_tables* const t    = _ex->t;
    struct dj_parsegen_internal_ex_set     seen = {0};

    memset(&seen,
           0,
           sizeof(seen));
    _nodes->count  = 0u;
    _nodes->stride = (uint32_t)sizeof(struct dj_parsegen_internal_ex_node);

    // a node per start, at its start state's place
    for (uint32_t k = 0u; k < t->start_count; k++)
    {
        if (d_parsegen_ex_internal_visit(
                _ex,
                _nodes,
                &seen,
                t->start_state[k],
                _ex->item_base[k],
                (_ex->token == D_PARSEGEN_LR_END) ? 1u : 0u,
                D_PARSEGEN_LR_NONE) < 0)
        {
            return -1;
        }
    }

    // breadth first, so the first goal reached is the nearest
    for (uint32_t at = 0u; at < _nodes->count; at++)
    {
        const struct dj_parsegen_internal_ex_node node =
            ((const struct dj_parsegen_internal_ex_node*)_nodes->data)[at];

        if ( (node.place == _state) &&
             (node.item == _item)   &&
             (node.flag == 1u)      )
        {
            // the goal goes last, so the caller finds it there
            struct dj_parsegen_internal_ex_node* const last =
                (struct dj_parsegen_internal_ex_node*)
                d_parsegen_ex_internal_push(_ex,
                                            _nodes);

            // the goal's node, kept
            if (!last)
            {
                return -1;
            }

            *last = node;

            return 1;
        }

        if (d_parsegen_ex_internal_step(_ex,
                                        _nodes,
                                        &seen,
                                        at) != 0)
        {
            return -1;
        }
    }

    return 0;
}

/**
 * @brief The closure of a state, as a set over items and as a list.
 *
 * @param[in,out] _ex     the search.
 * @param[in]     _state  the state.
 * @param[out]    _set    receives the set, of the search's item count.
 * @param[out]    _list   receives the items.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_parsegen_ex_internal_closure(
    struct dj_parsegen_internal_ex* _ex,
    uint32_t                        _state,
    struct dj_parsegen_termset*     _set,
    struct dj_parsegen_lr_vec*      _list
)
{
    const struct dj_parsegen_tables* const t = _ex->t;

    _list->count  = 0u;
    _list->stride = 4u;

    if (d_parsegen_termset_alloc(_set,
                                 _ex->arena,
                                 _ex->items) != 0)
    {
        return -1;
    }

    // the state's kernel items begin the closure
    for (uint32_t at = t->kernel_index[_state];
         at < t->kernel_index[_state + 1u];
         at++)
    {
        const uint32_t  item = _ex->item_base[t->kernels[at].production] +
                               t->kernels[at].dot;
        uint32_t* const slot = (uint32_t*)
            d_parsegen_ex_internal_push(_ex,
                                        _list);

        if (!slot)
        {
            return -1;
        }

        *slot = item;
        (void)d_parsegen_termset_add(_set,
                                     item);
    }

    // each item with a nonterminal after its dot adds that nonterminal's
    for (uint32_t at = 0u; at < _list->count; at++)
    {
        const uint32_t item = ((const uint32_t*)_list->data)[at];
        const uint32_t p    = _ex->item_production[item];
        const uint32_t next =
            d_parsegen_ex_internal_rhs(t,
                                       p,
                                       item - _ex->item_base[p]);

        // a complete item or a terminal adds nothing
        if ( (next == D_PARSEGEN_LR_NONE) ||
             (next < t->terminal_count) )
        {
            continue;
        }

        // each production of the nonterminal, once
        for (uint32_t q = _ex->first_production[next - t->terminal_count];
             q < _ex->first_production[next - t->terminal_count + 1u];
             q++)
        {
            if (!d_parsegen_termset_add(_set,
                                        _ex->item_base[q]))
            {
                continue;
            }

            uint32_t* slot = (uint32_t*)d_parsegen_ex_internal_push(_ex,
                                                                    _list);

            if (!slot)
            {
                return -1;
            }

            *slot = _ex->item_base[q];
        }
    }

    return 0;
}

/**
 * @brief Reads the prefix and the first chain off a forward search's path.
 *
 * @param[in,out] _ex      the search.
 * @param[in]     _nodes   the forward search; its last node is the goal.
 * @param[out]    _prefix  receives the prefix.
 * @param[out]    _chain   receives the chain of open items.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_parsegen_ex_internal_prefix(
    struct dj_parsegen_internal_ex*        _ex,
    const struct dj_parsegen_lr_vec*       _nodes,
    struct dj_parsegen_internal_ex_prefix* _prefix,
    struct dj_parsegen_internal_ex_chain*  _chain
)
{
    const struct dj_parsegen_internal_ex_node* const nodes =
        (const struct dj_parsegen_internal_ex_node*)_nodes->data;
    uint32_t length = 0u;

    // the path's length, from the goal back to a start
    for (uint32_t at = _nodes->count - 1u;
         at != D_PARSEGEN_LR_NONE;
         at = nodes[at].parent)
    {
        length++;
    }

    uint32_t* const path = (uint32_t*)d_parsegen_ex_internal_alloc(_ex,
                                                                   length,
                                                                   4u);

    _prefix->state     = (uint32_t*)d_parsegen_ex_internal_alloc(_ex,
                                                                 length + 1u,
                                                                 4u);
    _prefix->symbol    = (uint32_t*)d_parsegen_ex_internal_alloc(_ex,
                                                                 length,
                                                                 4u);
    _chain->production = (uint32_t*)d_parsegen_ex_internal_alloc(_ex,
                                                                 length,
                                                                 4u);
    _chain->position   = (uint32_t*)d_parsegen_ex_internal_alloc(_ex,
                                                                 length,
                                                                 4u);
    _chain->dot        = (uint32_t*)d_parsegen_ex_internal_alloc(_ex,
                                                                 length,
                                                                 4u);

    if ( (!path)               ||
         (!_prefix->state)     ||
         (!_prefix->symbol)    ||
         (!_chain->production) ||
         (!_chain->position)   ||
         (!_chain->dot) )
    {
        return -1;
    }

    // the path in order, from the start
    for (uint32_t at = _nodes->count - 1u, k = length;
         at != D_PARSEGEN_LR_NONE;
         at = nodes[at].parent)
    {
        path[--k] = at;
    }

    _prefix->depth        = 0u;
    _prefix->state[0]     = nodes[path[0]].place;
    _chain->levels        = 1u;
    _chain->production[0] = _ex->item_production[nodes[path[0]].item];
    _chain->position[0]   = 0u;

    // each step: a shift extends the prefix; anything else opens a level
    for (uint32_t step = 1u; step < length; step++)
    {
        const struct dj_parsegen_internal_ex_node* const a =
            &nodes[path[step - 1u]];
        const struct dj_parsegen_internal_ex_node* const b =
            &nodes[path[step]];
        const uint32_t p = _ex->item_production[a->item];

        // a step to the next item of the same production is a shift
        if ( (b->item == a->item + 1u)                          &&
             (_ex->item_production[b->item] == p)               )
        {
            _prefix->symbol[_prefix->depth]  =
                d_parsegen_ex_internal_rhs(_ex->t,
                                           p,
                                           a->item - _ex->item_base[p]);
            _prefix->state[++_prefix->depth] = b->place;

            continue;
        }

        // a production step: the level above stops where the child begins
        _chain->dot[_chain->levels - 1u]   = a->item - _ex->item_base[p];
        _chain->production[_chain->levels] = _ex->item_production[b->item];
        _chain->position[_chain->levels++] = _prefix->depth;
    }

    _chain->dot[_chain->levels - 1u] =
        nodes[path[length - 1u]].item -
        _ex->item_base[_ex->item_production[nodes[path[length - 1u]].item]];

    return 0;
}

/**
 * @brief Reads a chain off a backward search: from the start's item it reached,
 *        back along the nodes to the item it began from.
 *
 * @param[in,out] _ex     the search.
 * @param[in]     _nodes  the backward search's nodes.
 * @param[in]     _goal   the start's node.
 * @param[out]    _chain  receives the chain.
 * @return 1 on success; -1 when the arena refused.
 */
static int
d_parsegen_ex_internal_unwind(
    struct dj_parsegen_internal_ex*       _ex,
    const struct dj_parsegen_lr_vec*      _nodes,
    uint32_t                              _goal,
    struct dj_parsegen_internal_ex_chain* _chain
)
{
    const struct dj_parsegen_internal_ex_node* const nodes =
        (const struct dj_parsegen_internal_ex_node*)_nodes->data;
    uint32_t length = 0u;

    // the chain's length, from the goal back
    for (uint32_t at = _goal; at != D_PARSEGEN_LR_NONE; at = nodes[at].parent)
    {
        length++;
    }

    _chain->production = (uint32_t*)d_parsegen_ex_internal_alloc(_ex,
                                                                 length,
                                                                 4u);
    _chain->position   = (uint32_t*)d_parsegen_ex_internal_alloc(_ex,
                                                                 length,
                                                                 4u);
    _chain->dot        = (uint32_t*)d_parsegen_ex_internal_alloc(_ex,
                                                                 length,
                                                                 4u);

    if ( (!_chain->production) ||
         (!_chain->position)   ||
         (!_chain->dot) )
    {
        return -1;
    }

    // the parents run from the start's item toward where the search began
    _chain->levels        = 1u;
    _chain->production[0] = _ex->item_production[nodes[_goal].item];
    _chain->position[0]   = 0u;

    uint32_t at = _goal;

    // each step back: a move to the same place's next opens a level
    for (uint32_t next = nodes[at].parent;
         next != D_PARSEGEN_LR_NONE;
         at = next, next = nodes[next].parent)
    {
        const uint32_t p = _ex->item_production[nodes[at].item];

        // a step that moves the place is a shift, not a level
        if (nodes[next].place == nodes[at].place + 1u)
        {
            continue;
        }

        _chain->dot[_chain->levels - 1u]   = nodes[at].item -
                                             _ex->item_base[p];
        _chain->production[_chain->levels] =
            _ex->item_production[nodes[next].item];
        _chain->position[_chain->levels++] = nodes[next].place;
    }

    _chain->dot[_chain->levels - 1u] =
        nodes[at].item - _ex->item_base[_ex->item_production[nodes[at].item]];

    return 1;
}

/**
 * @brief Queues the nodes one node of the backward search leads to: the item
 *        one symbol back along the prefix, or - at a dot at the start - each
 *        item of the state there whose next symbol the item's production is
 *        for.
 *
 * @param[in,out] _ex      the search.
 * @param[in]     _prefix  the prefix.
 * @param[in]     _sets    each prefix state's closure, as a set.
 * @param[in]     _lists   each prefix state's closure, as a list.
 * @param[in,out] _nodes   the search's nodes.
 * @param[in,out] _seen    its seen-set.
 * @param[in]     _at      the node's index.
 * @return 0 on success; -1 when the arena refused or the budget is spent.
 */
static int
d_parsegen_ex_internal_backward_step(
    struct dj_parsegen_internal_ex*              _ex,
    const struct dj_parsegen_internal_ex_prefix* _prefix,
    const struct dj_parsegen_termset*            _sets,
    const struct dj_parsegen_lr_vec*             _lists,
    struct dj_parsegen_lr_vec*                   _nodes,
    struct dj_parsegen_internal_ex_set*          _seen,
    uint32_t                                     _at
)
{
    const struct dj_parsegen_internal_ex_node node =
        ((const struct dj_parsegen_internal_ex_node*)_nodes->data)[_at];
    const uint32_t                            p    =
        _ex->item_production[node.item];
    const uint32_t                            dot  =
        node.item - _ex->item_base[p];

    // an item past its start steps back over the symbol before its dot
    if (dot > 0u)
    {
        const uint32_t k = node.place;

        // back one state, if the prefix has the symbol there and the item
        if ( (k > 0u)                                  &&
             (_prefix->symbol[k - 1u] ==
              d_parsegen_ex_internal_rhs(_ex->t,
                                         p,
                                         dot - 1u))    &&
             (d_parsegen_termset_test(&_sets[k - 1u],
                                      node.item - 1u)) )
        {
            return d_parsegen_ex_internal_visit(_ex,
                                                _nodes,
                                                _seen,
                                                k - 1u,
                                                node.item - 1u,
                                                node.flag,
                                                _at);
        }

        return 0;
    }

    const uint32_t lhs = _ex->t->production_lhs[p];
    const struct dj_parsegen_lr_vec* const list = &_lists[node.place];

    // an item at its start: each item of the state that has its left-hand side
    // next
    for (uint32_t i = 0u; i < list->count; i++)
    {
        const uint32_t parent = ((const uint32_t*)list->data)[i];
        const uint32_t q      = _ex->item_production[parent];
        uint32_t       flag   = 0u;

        // only items that have the left-hand side after their dot
        if (d_parsegen_ex_internal_rhs(_ex->t,
                                       q,
                                       parent - _ex->item_base[q]) != lhs)
        {
            continue;
        }

        // the terminal must still follow: here, or later, or nowhere
        if ( (node.flag != 0u)                        &&
             (!d_parsegen_ex_internal_follows(_ex,
                                              parent,
                                              0u))    )
        {
            // the terminal must still follow: here, or later, or nowhere
            if (!d_parsegen_ex_internal_follows(_ex,
                                                parent,
                                                1u))
            {
                continue;
            }

            flag = 1u;
        }

        // the item before, as a node
        if (d_parsegen_ex_internal_visit(_ex,
                                         _nodes,
                                         _seen,
                                         node.place,
                                         parent,
                                         flag,
                                         _at) < 0)
        {
            return -1;
        }
    }

    return 0;
}

/**
 * @brief Seeds the backward search with the items of the prefix's last state
 *        that take the second action: the shift's, or the second reduction's
 *        with the terminal after it.
 *
 * @param[in,out] _ex      the search.
 * @param[in]     _list    the closure of the prefix's last state, as a list.
 * @param[in]     _depth   the prefix's depth.
 * @param[in]     _second  the second production, or D_PARSEGEN_LR_NONE for
 *                         the shift.
 * @param[in,out] _nodes   the search's nodes.
 * @param[in,out] _seen    the nodes already made.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_parsegen_ex_internal_backward_seed(
    struct dj_parsegen_internal_ex*     _ex,
    const struct dj_parsegen_lr_vec*    _list,
    uint32_t                            _depth,
    uint32_t                            _second,
    struct dj_parsegen_lr_vec*          _nodes,
    struct dj_parsegen_internal_ex_set* _seen
)
{
    const struct dj_parsegen_tables* const t    = _ex->t;
    const uint32_t                         flag =
        (_second == D_PARSEGEN_LR_NONE) ? 0u : 1u;

    // each item of the prefix's last state
    for (uint32_t i = 0u; i < _list->count; i++)
    {
        const uint32_t item = ((const uint32_t*)_list->data)[i];
        const uint32_t p    = _ex->item_production[item];
        const uint32_t next =
            d_parsegen_ex_internal_rhs(t,
                                       p,
                                       item - _ex->item_base[p]);
        const int      want =
            (_second == D_PARSEGEN_LR_NONE)
            ? (next == _ex->token)
            : ( (p == _second) &&
                (next == D_PARSEGEN_LR_NONE) );

        // an item that takes the second action seeds the search
        if ( (want)                                                     &&
             (d_parsegen_ex_internal_visit(_ex,
                                           _nodes,
                                           _seen,
                                           _depth,
                                           item,
                                           flag,
                                           D_PARSEGEN_LR_NONE) < 0)     )
        {
            return -1;
        }
    }

    return 0;
}

/**
 * @brief Finds a chain of open items by which a second action is reached on the
 *        same prefix: from its item at the prefix's end back to a start's.
 *
 * @param[in,out] _ex      the search.
 * @param[in]     _prefix  the prefix.
 * @param[in]     _second  the second production, or D_PARSEGEN_LR_NONE for the
 *                         shift.
 * @param[out]    _chain   receives the chain.
 * @return 1 if a chain was found; 0 if not; -1 when the arena refused.
 */
static int
d_parsegen_ex_internal_backward(
    struct dj_parsegen_internal_ex*              _ex,
    const struct dj_parsegen_internal_ex_prefix* _prefix,
    uint32_t                                     _second,
    struct dj_parsegen_internal_ex_chain*        _chain
)
{
    const struct dj_parsegen_tables* const t     = _ex->t;
    const uint32_t                         depth = _prefix->depth;
    struct dj_parsegen_internal_ex_set     seen  = {0};
    struct dj_parsegen_lr_vec              nodes = {0};
    struct dj_parsegen_termset* const      sets  =
        (struct dj_parsegen_termset*)d_parsegen_ex_internal_alloc(
            _ex,
            depth + 1u,
            (uint32_t)sizeof(struct dj_parsegen_termset));
    struct dj_parsegen_lr_vec* const       lists =
        (struct dj_parsegen_lr_vec*)d_parsegen_ex_internal_alloc(
            _ex,
            depth + 1u,
            (uint32_t)sizeof(struct dj_parsegen_lr_vec));

    memset(&seen,
           0,
           sizeof(seen));
    memset(&nodes,
           0,
           sizeof(nodes));
    nodes.stride = (uint32_t)sizeof(struct dj_parsegen_internal_ex_node);

    if ( (!sets) ||
         (!lists) )
    {
        return -1;
    }

    // each state of the prefix, as its closure and as a list
    for (uint32_t k = 0u; k <= depth; k++)
    {
        if (d_parsegen_ex_internal_closure(_ex,
                                           _prefix->state[k],
                                           &sets[k],
                                           &lists[k]) != 0)
        {
            return -1;
        }
    }

    if (d_parsegen_ex_internal_backward_seed(_ex,
                                             &lists[depth],
                                             depth,
                                             _second,
                                             &nodes,
                                             &seen) != 0)
    {
        return -1;
    }

    // breadth first, back toward the prefix's start
    for (uint32_t at = 0u; at < nodes.count; at++)
    {
        const struct dj_parsegen_internal_ex_node node =
            ((const struct dj_parsegen_internal_ex_node*)nodes.data)[at];
        const uint32_t p = _ex->item_production[node.item];

        // a start's item at the bottom, with nothing left owing
        if ( (node.place == 0u)                       &&
             (p < t->start_count)                     &&
             (node.item == _ex->item_base[p])         &&
             (t->start_state[p] == _prefix->state[0]) &&
             ( (node.flag == 0u) ||
               (_ex->token == D_PARSEGEN_LR_END) ) )
        {
            return d_parsegen_ex_internal_unwind(_ex,
                                                 &nodes,
                                                 at,
                                                 _chain);
        }

        // each node's step back
        if (d_parsegen_ex_internal_backward_step(_ex,
                                                 _prefix,
                                                 sets,
                                                 lists,
                                                 &nodes,
                                                 &seen,
                                                 at) != 0)
        {
            return -1;
        }
    }

    return 0;
}

/**
 * @brief Reserves a node's children, consecutive at the end of the node array.
 *
 * @param[in,out] _ex          the search.
 * @param[in]     _node        the node.
 * @param[in]     _production  its production.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_parsegen_ex_internal_reserve(
    struct dj_parsegen_internal_ex* _ex,
    uint32_t                        _node,
    uint32_t                        _production
)
{
    const uint32_t count = d_parsegen_tables_rhs_length(_ex->t,
                                                        _production);
    const uint32_t first = _ex->nodes.count;

    // a child slot per symbol of the production
    for (uint32_t at = 0u; at < count; at++)
    {
        struct dj_parsegen_derivation* const child =
            (struct dj_parsegen_derivation*)
            d_parsegen_ex_internal_push(_ex,
                                        &_ex->nodes);

        // an arena that refused stops the search
        if (!child)
        {
            return -1;
        }

        child->symbol     = d_parsegen_ex_internal_rhs(_ex->t,
                                                       _production,
                                                       at);
        child->production = D_PARSEGEN_LR_NONE;
    }

    struct dj_parsegen_derivation* const node =
        &((struct dj_parsegen_derivation*)_ex->nodes.data)[_node];

    node->production  = _production;
    node->first_child = first;
    node->child_count = count;

    return 0;
}

/**
 * @brief Expands a node's symbol into a derivation: its shortest, or - when
 *        `_lead` is set - its shortest that begins with the search's terminal.
 *
 * @note The productions followed were each recorded only on a strict
 *       improvement, so the expansion always reaches terminals.
 *
 * @param[in,out] _ex    the search.
 * @param[in]     _node  the node, whose symbol is set.
 * @param[in]     _lead  1 to begin with the terminal; 0 for the shortest.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_parsegen_ex_internal_expand(
    struct dj_parsegen_internal_ex* _ex,
    uint32_t                        _node,
    int                             _lead
)
{
    const uint32_t symbol     =
        ((const struct dj_parsegen_derivation*)_ex->nodes.data)[_node].symbol;
    const uint32_t production = _lead ? _ex->lead_production[symbol]
                                      : _ex->min_production[symbol];

    // a terminal, or a symbol with no derivation, stays a leaf
    if ( (symbol < _ex->t->terminal_count)       ||
         (production == D_PARSEGEN_LR_NONE)      )
    {
        return 0;
    }

    // its children, by the production chosen
    if (d_parsegen_ex_internal_reserve(_ex,
                                       _node,
                                       production) != 0)
    {
        return -1;
    }

    const struct dj_parsegen_derivation node =
        ((const struct dj_parsegen_derivation*)_ex->nodes.data)[_node];

    // each child expanded in turn, the lead carried where it stands
    for (uint32_t at = 0u; at < node.child_count; at++)
    {
        const int lead = ( (_lead)                                       &&
                           (at == _ex->lead_position[symbol])            &&
                           (d_parsegen_ex_internal_rhs(_ex->t,
                                                       production,
                                                       at) != _ex->token) );

        if (d_parsegen_ex_internal_expand(_ex,
                                          node.first_child + at,
                                          lead) != 0)
        {
            return -1;
        }
    }

    return 0;
}

/**
 * @brief Expands the symbols after the conflict, in the order the string has
 *        them - the innermost level's first - so the first terminal after the
 *        conflict is the conflict's own where the derivation owes it.
 *
 * @param[in,out] _ex     the search.
 * @param[in]     _slots  the suffix's nodes, by level, each level left to
 *                        right.
 * @param[in]     _count  how many.
 * @param[in]     _owe    1 when the terminal must still come first.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_parsegen_ex_internal_suffix(
    struct dj_parsegen_internal_ex* _ex,
    const uint32_t*                 _slots,
    uint32_t                        _count,
    int                             _owe
)
{
    // each suffix slot in order
    for (uint32_t at = 0u; at < _count; at++)
    {
        const struct dj_parsegen_derivation* const nodes  =
            (const struct dj_parsegen_derivation*)_ex->nodes.data;
        const uint32_t                             symbol =
            nodes[_slots[at]].symbol;
        int                                        lead   = 0;

        // the token itself pays what is owed
        if ( (_owe) &&
             (symbol == _ex->token) )
        {
            _owe = 0;
        }
        // or a nonterminal that can lead with it
        else if ( (_owe)                                               &&
                  (symbol >= _ex->t->terminal_count)                   &&
                  (_ex->lead_length[symbol] < D_INTERNAL_EX_INFINITE)  )
        {
            lead = 1;
            _owe = 0;
        }

        if (d_parsegen_ex_internal_expand(_ex,
                                          _slots[at],
                                          lead) != 0)
        {
            return -1;
        }
    }

    return 0;
}

/**
 * @brief Puts the stacked suffix slots in the string's order - innermost level
 *        first, each level left to right - and expands them.
 *
 * @param[in,out] _ex     the search; its scratch holds (level, node) pairs.
 * @param[in]     _chain  the chain.
 * @param[in]     _owe    1 when the conflict's terminal must come first.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_parsegen_ex_internal_order_suffix(
    struct dj_parsegen_internal_ex*             _ex,
    const struct dj_parsegen_internal_ex_chain* _chain,
    int                                         _owe
)
{
    const uint32_t        pairs = _ex->scratch.count / 2u;
    const uint32_t* const stack = (const uint32_t*)_ex->scratch.data;
    uint32_t* const       order = (uint32_t*)d_parsegen_ex_internal_alloc(_ex,
                                                                          pairs,
                                                                          4u);
    uint32_t              count = 0u;

    if (!order)
    {
        return -1;
    }

    // the deepest level's slots first
    for (uint32_t level = _chain->levels; level > 0u; level--)
    {
        // each stacked slot of the level
        for (uint32_t at = 0u; at < pairs; at++)
        {
            // a slot of the level
            if (stack[2u * at] == level - 1u)
            {
                order[count++] = stack[(2u * at) + 1u];
            }
        }
    }

    return d_parsegen_ex_internal_suffix(_ex,
                                         order,
                                         count,
                                         _owe);
}

/**
 * @brief A derivation tree from a chain: each level a node, its children before
 *        the dot the prefix's symbols, the next level at the dot, the rest
 *        after; the innermost level shifting the terminal at its dot, or
 *        complete.
 *
 * @param[in,out] _ex     the search.
 * @param[in]     _chain  the chain.
 * @param[in]     _shift  1 when the innermost level shifts the terminal.
 * @param[out]    _root   receives the root's node.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_parsegen_ex_internal_tree(
    struct dj_parsegen_internal_ex*             _ex,
    const struct dj_parsegen_internal_ex_chain* _chain,
    int                                         _shift,
    uint32_t*                                   _root
)
{
    struct dj_parsegen_derivation* root = (struct dj_parsegen_derivation*)
        d_parsegen_ex_internal_push(_ex,
                                    &_ex->nodes);
    uint32_t node = _ex->nodes.count - 1u;

    // an arena that refused stops the search
    if (!root)
    {
        return -1;
    }

    root->symbol = _ex->t->production_lhs[_chain->production[0]];
    *_root       = node;
    _ex->scratch.count = 0u;

    // each level of the chain, from the outermost
    for (uint32_t level = 0u; level < _chain->levels; level++)
    {
        const uint32_t p     = _chain->production[level];
        const uint32_t dot   = _chain->dot[level];
        const int      inner = (level + 1u == _chain->levels);

        if (d_parsegen_ex_internal_reserve(_ex,
                                           node,
                                           p) != 0)
        {
            return -1;
        }

        const struct dj_parsegen_derivation at =
            ((const struct dj_parsegen_derivation*)_ex->nodes.data)[node];

        // each child of the level's production
        for (uint32_t c = 0u; c < at.child_count; c++)
        {
            // the children before the dot are expanded now
            if ( (c < dot) &&
                 (d_parsegen_ex_internal_expand(_ex,
                                                at.first_child + c,
                                                0) != 0) )
            {
                return -1;
            }

            // those after it wait as the suffix; the inner level's next one
            // too, unless it is the shift
            if ( (c < dot) ||
                 ( (c == dot) &&
                   ( (!inner) ||
                     (_shift) ) ) )
            {
                continue;
            }

            // each suffix slot is stacked with its level
            uint32_t* slot =
                (uint32_t*)d_parsegen_ex_internal_push(_ex,
                                                       &_ex->scratch);

            // an arena that refused stops the search
            if (!slot)
            {
                return -1;
            }

            *slot = level;
            slot  = (uint32_t*)d_parsegen_ex_internal_push(_ex,
                                                           &_ex->scratch);

            // an arena that refused stops the search
            if (!slot)
            {
                return -1;
            }

            *slot = at.first_child + c;
        }

        node = at.first_child + dot;
    }

    // the levels' suffixes were gathered outermost first; the string has
    // the innermost first, so they are reordered level by level
    return d_parsegen_ex_internal_order_suffix(_ex,
                                               _chain,
                                               !_shift);
}

/**
 * @brief A leaf derivation of a symbol, for the unifying search.
 *
 * @param[in,out] _ex      the search.
 * @param[in]     _symbol  the symbol.
 * @return Its index, or D_PARSEGEN_LR_NONE when the arena refused.
 */
static uint32_t
d_parsegen_ex_internal_leaf(
    struct dj_parsegen_internal_ex* _ex,
    uint32_t                        _symbol
)
{
    struct dj_parsegen_internal_ex_tree* const tree =
        (struct dj_parsegen_internal_ex_tree*)
        d_parsegen_ex_internal_push(_ex,
                                    &_ex->trees);

    // an arena that refused stops the search
    if (!tree)
    {
        return D_PARSEGEN_LR_NONE;
    }

    tree->symbol     = _symbol;
    tree->production = D_PARSEGEN_LR_NONE;

    return _ex->trees.count - 1u;
}

/**
 * @brief Pushes a cell onto a persistent stack.
 *
 * @param[in,out] _ex      the search.
 * @param[in]     _parent  the cell below, or D_PARSEGEN_LR_NONE for the bottom.
 * @param[in]     _state   its state.
 * @param[in]     _tree    its derivation, or D_PARSEGEN_LR_NONE.
 * @return The cell, or D_PARSEGEN_LR_NONE when the arena refused.
 */
static uint32_t
d_parsegen_ex_internal_cell(
    struct dj_parsegen_internal_ex* _ex,
    uint32_t                        _parent,
    uint32_t                        _state,
    uint32_t                        _tree
)
{
    struct dj_parsegen_internal_ex_entry* const entry =
        (struct dj_parsegen_internal_ex_entry*)
        d_parsegen_ex_internal_push(_ex,
                                    &_ex->entries);

    // an arena that refused stops the search
    if (!entry)
    {
        return D_PARSEGEN_LR_NONE;
    }

    const struct dj_parsegen_internal_ex_entry* const below =
        (_parent != D_PARSEGEN_LR_NONE)
        ? &((const struct dj_parsegen_internal_ex_entry*)
            _ex->entries.data)[_parent]
        : NULL;

    entry->state  = _state;
    entry->parent = _parent;
    entry->tree   = _tree;
    entry->depth  = (below != NULL) ? below->depth + 1u : 0u;
    entry->hash   = (((below != NULL) ? below->hash : 1469598103934665603ULL)
                     ^ (uint64_t)_state) * 1099511628211ULL;

    return _ex->entries.count - 1u;
}

/**
 * @brief A cell of the unifying search's stacks.
 *
 * @param[in] _ex    the search.
 * @param[in] _cell  the cell.
 * @return The cell.
 */
static struct dj_parsegen_internal_ex_entry
d_parsegen_ex_internal_at(
    const struct dj_parsegen_internal_ex* _ex,
    uint32_t                              _cell
)
{
    return ((const struct dj_parsegen_internal_ex_entry*)
            _ex->entries.data)[_cell];
}

/**
 * @brief Shifts a symbol - a terminal, or a nonterminal by its goto - onto a
 *        stack.
 *
 * @param[in,out] _ex      the search.
 * @param[in]     _top     the stack.
 * @param[in]     _symbol  the symbol.
 * @return The new top, or D_PARSEGEN_LR_NONE when the state has no move on it.
 */
static uint32_t
d_parsegen_ex_internal_push_symbol(
    struct dj_parsegen_internal_ex* _ex,
    uint32_t                        _top,
    uint32_t                        _symbol
)
{
    const uint32_t to   =
        d_parsegen_ex_internal_shift(_ex->t,
                                     d_parsegen_ex_internal_at(_ex,
                                                               _top).state,
                                     _symbol);
    const uint32_t tree = (to != D_PARSEGEN_LR_NONE)
                          ? d_parsegen_ex_internal_leaf(_ex,
                                                        _symbol)
                          : D_PARSEGEN_LR_NONE;

    // a symbol with no derivation cannot be pushed
    if (tree == D_PARSEGEN_LR_NONE)
    {
        return D_PARSEGEN_LR_NONE;
    }

    return d_parsegen_ex_internal_cell(_ex,
                                       _top,
                                       to,
                                       tree);
}

/**
 * @brief Reduces a stack by a production: pops its right-hand side, and goes to
 *        the left-hand side from the state below, with a derivation of the
 *        popped cells.
 *
 * @param[in,out] _ex          the search.
 * @param[in]     _top         the stack.
 * @param[in]     _production  the production.
 * @return The new top, or D_PARSEGEN_LR_NONE when the stack is too short, there
 *         is no goto, or the arena refused.
 */
static uint32_t
d_parsegen_ex_internal_reduce(
    struct dj_parsegen_internal_ex* _ex,
    uint32_t                        _top,
    uint32_t                        _production
)
{
    const uint32_t length = d_parsegen_tables_rhs_length(_ex->t,
                                                         _production);
    uint32_t       below  = _top;

    // a stack too shallow cannot reduce
    if (d_parsegen_ex_internal_at(_ex,
                                  _top).depth < length)
    {
        return D_PARSEGEN_LR_NONE;
    }

    const uint32_t first = _ex->kids.count;

    // room for the children
    for (uint32_t at = 0u; at < length; at++)
    {
        // an arena that refused stops the search
        if (!d_parsegen_ex_internal_push(_ex,
                                         &_ex->kids))
        {
            return D_PARSEGEN_LR_NONE;
        }
    }

    // the popped cells' derivations become the children, left to right
    for (uint32_t at = length; at > 0u; at--)
    {
        ((uint32_t*)_ex->kids.data)[first + at - 1u] =
            d_parsegen_ex_internal_at(_ex,
                                      below).tree;
        below = d_parsegen_ex_internal_at(_ex,
                                          below).parent;
    }

    const uint32_t to =
        d_parsegen_tables_goto(_ex->t,
                               d_parsegen_ex_internal_at(_ex,
                                                         below).state,
                               _ex->t->production_lhs[_production]);
    struct dj_parsegen_internal_ex_tree* const tree =
        (to != D_PARSEGEN_LR_NONE)
        ? (struct dj_parsegen_internal_ex_tree*)
          d_parsegen_ex_internal_push(_ex,
                                      &_ex->trees)
        : NULL;

    // an arena that refused stops the search
    if (!tree)
    {
        return D_PARSEGEN_LR_NONE;
    }

    tree->symbol     = _ex->t->production_lhs[_production];
    tree->production = _production;
    tree->first      = first;
    tree->count      = length;

    return d_parsegen_ex_internal_cell(_ex,
                                       below,
                                       to,
                                       _ex->trees.count - 1u);
}

/**
 * @brief Whether an earlier action of a state reduces by the same production in
 *        full, so each production is tried once per state.
 *
 * @param[in] _t       the tables.
 * @param[in] _state   the state.
 * @param[in] _action  the action's index.
 * @return 1 if an earlier one does; 0 otherwise.
 */
static int
d_parsegen_ex_internal_seen_reduce(
    const struct dj_parsegen_tables* _t,
    uint32_t                         _state,
    uint32_t                         _action
)
{
    const struct dj_parsegen_action* const action = &_t->actions[_action];

    // each action of the state before this one
    for (uint32_t at = _t->action_index[_state]; at < _action; at++)
    {
        // the same reduction met before
        if ( (_t->actions[at].kind == (uint16_t)D_PARSEGEN_ACTION_REDUCE) &&
             (_t->actions[at].value == action->value)                     &&
             (_t->actions[at].length == action->length)                   )
        {
            return 1;
        }
    }

    return 0;
}

/**
 * @brief Every stack one side can reach from one by reductions LR(0) allows,
 *        itself included, up to a bound.
 *
 * @param[in,out] _ex   the search.
 * @param[in]     _top  the stack.
 * @param[out]    _out  receives the stacks.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_parsegen_ex_internal_reach(
    struct dj_parsegen_internal_ex* _ex,
    uint32_t                        _top,
    struct dj_parsegen_lr_vec*      _out
)
{
    const struct dj_parsegen_tables* const t = _ex->t;

    _out->count  = 0u;
    _out->stride = 4u;
    uint32_t* slot = (uint32_t*)d_parsegen_ex_internal_push(_ex,
                                                            _out);

    // an arena that refused stops the search
    if (!slot)
    {
        return -1;
    }

    *slot = _top;

    // each stack reached, each reduction from it, up to the cap
    for (uint32_t at = 0u;
         ( (at < _out->count) &&
           (_out->count < D_INTERNAL_EX_MAX_REDUCED) );
         at++)
    {
        const uint32_t state =
            d_parsegen_ex_internal_at(_ex,
                                      ((uint32_t*)_out->data)[at]).state;

        // each action of the top's state
        for (uint32_t a = t->action_index[state];
             a < t->action_index[state + 1u];
             a++)
        {
            const struct dj_parsegen_action* const action = &t->actions[a];

            // each complete production once: the first action that names it
            if ( (action->kind != (uint16_t)D_PARSEGEN_ACTION_REDUCE) ||
                 ((uint32_t)action->length !=
                  d_parsegen_tables_rhs_length(t,
                                               action->value))        ||
                 (d_parsegen_ex_internal_seen_reduce(t,
                                                     state,
                                                     a))              )
            {
                continue;
            }

            // the cap reached: no more stacks
            if (_out->count >= D_INTERNAL_EX_MAX_REDUCED)
            {
                break;
            }

            const uint32_t next =
                d_parsegen_ex_internal_reduce(_ex,
                                              ((uint32_t*)_out->data)[at],
                                              action->value);

            // a reduction the stack cannot take reaches nothing
            if (next == D_PARSEGEN_LR_NONE)
            {
                continue;
            }

            slot = (uint32_t*)d_parsegen_ex_internal_push(_ex,
                                                          _out);

            // an arena that refused stops the search
            if (!slot)
            {
                return -1;
            }

            *slot = next;
        }
    }

    return 0;
}

/**
 * @brief Whether two stacks hold the same states.
 *
 * @param[in] _ex  the search.
 * @param[in] _x   one stack.
 * @param[in] _y   the other.
 * @return 1 if they do; 0 otherwise.
 */
static int
d_parsegen_ex_internal_same(
    const struct dj_parsegen_internal_ex* _ex,
    uint32_t                              _x,
    uint32_t                              _y
)
{
    // cell by cell down both stacks, until they meet
    while (_x != _y)
    {
        const struct dj_parsegen_internal_ex_entry a =
            d_parsegen_ex_internal_at(_ex,
                                      _x);
        const struct dj_parsegen_internal_ex_entry b =
            d_parsegen_ex_internal_at(_ex,
                                      _y);

        // cells that differ are different stacks
        if ( (a.hash != b.hash)   ||
             (a.depth != b.depth) ||
             (a.state != b.state) )
        {
            return 0;
        }

        // a stack's bottom ends it: both must end there
        if (a.parent == D_PARSEGEN_LR_NONE)
        {
            return (b.parent == D_PARSEGEN_LR_NONE) ? 1 : 0;
        }

        _x = a.parent;
        _y = b.parent;
    }

    return 1;
}

/**
 * @brief The derivation of $accept from a start's derivation.
 *
 * @param[in,out] _ex     the search.
 * @param[in]     _tree   the start symbol's derivation.
 * @param[in]     _start  the start's index, which is its $accept production.
 * @return The derivation, or D_PARSEGEN_LR_NONE when the arena refused.
 */
static uint32_t
d_parsegen_ex_internal_root(
    struct dj_parsegen_internal_ex* _ex,
    uint32_t                        _tree,
    uint32_t                        _start
)
{
    uint32_t* const kid = (uint32_t*)d_parsegen_ex_internal_push(_ex,
                                                                 &_ex->kids);
    struct dj_parsegen_internal_ex_tree* const root =
        (kid != NULL) ? (struct dj_parsegen_internal_ex_tree*)
                        d_parsegen_ex_internal_push(_ex,
                                                    &_ex->trees)
                      : NULL;

    // an arena that refused stops the search
    if (!root)
    {
        return D_PARSEGEN_LR_NONE;
    }

    ((uint32_t*)_ex->kids.data)[_ex->kids.count - 1u] = _tree;
    root->symbol     = _ex->t->production_lhs[_start];
    root->production = _start;
    root->first      = _ex->kids.count - 1u;
    root->count      = 1u;

    return _ex->trees.count - 1u;
}

/**
 * @brief Completes a stack to its start's acceptance: repeatedly, the top
 *        state's kernel item that pops the most is finished - its rest shifted
 *        as leaves, then reduced - which every kernel item can be, since a
 *        state's kernel items all agree with its stack.
 *
 * @param[in,out] _ex   the search.
 * @param[in]     _top  the stack.
 * @return The derivation of $accept, or D_PARSEGEN_LR_NONE when no completion
 *         was found within the bound.
 */
static uint32_t
d_parsegen_ex_internal_complete(
    struct dj_parsegen_internal_ex* _ex,
    uint32_t                        _top
)
{
    const struct dj_parsegen_tables* const t = _ex->t;

    // at most 256 steps toward the accepting state
    for (uint32_t step = 0u; step < 256u; step++)
    {
        const struct dj_parsegen_internal_ex_entry top =
            d_parsegen_ex_internal_at(_ex,
                                      _top);
        uint32_t best = D_PARSEGEN_LR_NONE;

        // a single cell in an accepting state is done
        for (uint32_t k = 0u;
             ( (top.depth == 1u) &&
               (k < t->start_count) );
             k++)
        {
            if (t->accept_state[k] == top.state)
            {
                return d_parsegen_ex_internal_root(_ex,
                                                   top.tree,
                                                   k);
            }
        }

        // the kernel item furthest along
        for (uint32_t at = t->kernel_index[top.state];
             at < t->kernel_index[top.state + 1u];
             at++)
        {
            if ( (best == D_PARSEGEN_LR_NONE)                        ||
                 (t->kernels[at].dot > t->kernels[best].dot)         )
            {
                best = at;
            }
        }

        // no item, or only items at their start: nothing to complete
        if ( (best == D_PARSEGEN_LR_NONE) ||
             (t->kernels[best].dot == 0u) )
        {
            return D_PARSEGEN_LR_NONE;
        }

        const uint32_t p = t->kernels[best].production;

        // the rest of the item's right side, pushed
        for (uint32_t at = t->kernels[best].dot;
             ( (_top != D_PARSEGEN_LR_NONE) &&
               (at < d_parsegen_tables_rhs_length(t,
                                                  p)) );
             at++)
        {
            _top = d_parsegen_ex_internal_push_symbol(
                       _ex,
                       _top,
                       d_parsegen_ex_internal_rhs(t,
                                                  p,
                                                  at));
        }

        _top = (_top != D_PARSEGEN_LR_NONE)
               ? d_parsegen_ex_internal_reduce(_ex,
                                               _top,
                                               p)
               : D_PARSEGEN_LR_NONE;

        // a stack that cannot go on completes nothing
        if (_top == D_PARSEGEN_LR_NONE)
        {
            return D_PARSEGEN_LR_NONE;
        }
    }

    return D_PARSEGEN_LR_NONE;
}

/**
 * @brief Writes a search derivation into the counterexample's node array,
 *        expanding every leaf at its shortest.
 *
 * @param[in,out] _ex    the search.
 * @param[in]     _tree  the search derivation.
 * @param[in]     _node  the node it becomes, whose symbol is set.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_parsegen_ex_internal_convert(
    struct dj_parsegen_internal_ex* _ex,
    uint32_t                        _tree,
    uint32_t                        _node
)
{
    const struct dj_parsegen_internal_ex_tree tree =
        ((const struct dj_parsegen_internal_ex_tree*)_ex->trees.data)[_tree];

    // a leaf converts as itself
    if (tree.production == D_PARSEGEN_LR_NONE)
    {
        return d_parsegen_ex_internal_expand(_ex,
                                             _node,
                                             0);
    }

    // room for the children
    if (d_parsegen_ex_internal_reserve(_ex,
                                       _node,
                                       tree.production) != 0)
    {
        return -1;
    }

    const uint32_t first = ((const struct dj_parsegen_derivation*)
                            _ex->nodes.data)[_node].first_child;

    // each child converted in turn
    for (uint32_t at = 0u; at < tree.count; at++)
    {
        if (d_parsegen_ex_internal_convert(
                _ex,
                ((const uint32_t*)_ex->kids.data)[tree.first + at],
                first + at) != 0)
        {
            return -1;
        }
    }

    return 0;
}

/**
 * @brief The key a pair of stacks is known by in the seen-set: the digests of
 *        their states, and the symbols both have shifted.
 *
 * @param[in] _a       one stack's digest.
 * @param[in] _b       the other's.
 * @param[in] _shifts  the symbols both have shifted.
 * @return The key; never all ones.
 */
static uint64_t
d_parsegen_ex_internal_pair_key(
    uint64_t _a,
    uint64_t _b,
    uint32_t _shifts
)
{
    const uint64_t key = (_a * 31u) ^ (_b * 0x9E3779B97F4A7C15ULL) ^
                         (uint64_t)_shifts;

    return (key == ~(uint64_t)0u) ? 0u : key;
}

/**
 * @brief Queues a pair of configurations.
 *
 * @param[in,out] _ex      the search.
 * @param[in]     _a       one stack.
 * @param[in]     _b       the other.
 * @param[in]     _shifts  the symbols both have shifted.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_parsegen_ex_internal_queue(
    struct dj_parsegen_internal_ex* _ex,
    uint32_t                        _a,
    uint32_t                        _b,
    uint32_t                        _shifts
)
{
    struct dj_parsegen_internal_ex_pair* const pair =
        (struct dj_parsegen_internal_ex_pair*)
        d_parsegen_ex_internal_push(_ex,
                                    &_ex->pairs);

    // an arena that refused stops the search
    if (!pair)
    {
        return -1;
    }

    pair->a      = _a;
    pair->b      = _b;
    pair->shifts = _shifts;

    return 0;
}

/**
 * @brief Queues every pair that shifting one more common symbol gives: the
 *        conflict's terminal first, then any symbol both tops can move on;
 *        each pair once, and none once the queue holds as many as the budget
 *        lets the search take.
 *
 * A pair's key is worked out from the states the shift would reach before
 * either stack grows, so a pair already seen, or one the search would never
 * take, costs nothing.
 *
 * @param[in,out] _ex      the search.
 * @param[in,out] _seen    the pairs seen.
 * @param[in]     _x       one side's stack.
 * @param[in]     _y       the other's.
 * @param[in]     _shifts  the symbols both have shifted so far.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_parsegen_ex_internal_advance(
    struct dj_parsegen_internal_ex*     _ex,
    struct dj_parsegen_internal_ex_set* _seen,
    uint32_t                            _x,
    uint32_t                            _y,
    uint32_t                            _shifts
)
{
    const struct dj_parsegen_tables* const     t      = _ex->t;
    const struct dj_parsegen_internal_ex_entry x      =
        d_parsegen_ex_internal_at(_ex,
                                  _x);
    const struct dj_parsegen_internal_ex_entry y      =
        d_parsegen_ex_internal_at(_ex,
                                  _y);
    const uint32_t                             shifts =
        t->action_index[x.state + 1u] -
        t->action_index[x.state];
    const uint32_t                             moves  =
        shifts + t->goto_index[x.state + 1u] -
        t->goto_index[x.state];

    // the state's own moves, terminals then nonterminals, each in the order
    // the tables keep them: the symbols it can move on, and no others
    for (uint32_t move = 0u;
         ( (move < moves) &&
           (_ex->pairs.count < _ex->budget) );
         move++)
    {
        const struct dj_parsegen_action* const action =
            (move < shifts) ? &t->actions[t->action_index[x.state] + move]
                            : NULL;
        const uint32_t symbol =
            (action != NULL)
            ? action->terminal
            : t->gotos[t->goto_index[x.state] + move - shifts].symbol;

        // only shifts, and only the token on the first step
        if ( ( (action != NULL) &&
               (action->kind != (uint16_t)D_PARSEGEN_ACTION_SHIFT) ) ||
             ( (_shifts == 0u) &&
               (symbol != _ex->token) ) )
        {
            continue;
        }

        const uint32_t to_x = d_parsegen_ex_internal_shift(t,
                                                           x.state,
                                                           symbol);
        const uint32_t to_y = d_parsegen_ex_internal_shift(t,
                                                           y.state,
                                                           symbol);

        // both stacks must move on the symbol
        if ( (to_x == D_PARSEGEN_LR_NONE) ||
             (to_y == D_PARSEGEN_LR_NONE) )
        {
            continue;
        }

        // the digests the two new cells will have, as a cell makes them
        const int fresh =
            d_parsegen_ex_internal_insert(_ex,
                                          _seen,
                                          d_parsegen_ex_internal_pair_key(
                                              (x.hash ^ (uint64_t)to_x) *
                                              1099511628211ULL,
                                              (y.hash ^ (uint64_t)to_y) *
                                              1099511628211ULL,
                                              _shifts + 1u));

        // a pair met before is not queued again
        if (fresh <= 0)
        {
            // an arena that refused stops the search
            if (fresh < 0)
            {
                return -1;
            }

            continue;
        }

        const uint32_t a = d_parsegen_ex_internal_push_symbol(_ex,
                                                              _x,
                                                              symbol);
        const uint32_t b = (a != D_PARSEGEN_LR_NONE)
                           ? d_parsegen_ex_internal_push_symbol(_ex,
                                                                _y,
                                                                symbol)
                           : D_PARSEGEN_LR_NONE;

        // both stacks pushed, and queued as a pair
        if ( (b == D_PARSEGEN_LR_NONE)                                    ||
             (d_parsegen_ex_internal_queue(_ex,
                                           a,
                                           b,
                                           _shifts + 1u) != 0) )
        {
            return -1;
        }
    }

    return 0;
}

/**
 * @brief Finishes a unification: completes both stacks - identical in their
 *        states - and writes both derivations into the counterexample's nodes.
 *
 * @param[in,out] _ex    the search.
 * @param[in]     _x     one side's stack.
 * @param[in]     _y     the other's.
 * @param[out]    _root  receives the two roots.
 * @return 1 on success; 0 when no completion was found; -1 when the arena
 *         refused.
 */
static int
d_parsegen_ex_internal_unified(
    struct dj_parsegen_internal_ex* _ex,
    uint32_t                        _x,
    uint32_t                        _y,
    uint32_t*                       _root
)
{
    const uint32_t tops[2] = { _x, _y };

    // each side's derivation, from its stack
    for (uint32_t side = 0u; side < 2u; side++)
    {
        const uint32_t tree = d_parsegen_ex_internal_complete(_ex,
                                                              tops[side]);

        // a side that cannot complete has no derivation
        if (tree == D_PARSEGEN_LR_NONE)
        {
            return 0;
        }

        struct dj_parsegen_derivation* const node =
            (struct dj_parsegen_derivation*)d_parsegen_ex_internal_push(
                _ex,
                &_ex->nodes);

        // an arena that refused stops the search
        if (!node)
        {
            return -1;
        }

        node->symbol     = ((const struct dj_parsegen_internal_ex_tree*)
                            _ex->trees.data)[tree].symbol;
        node->production = D_PARSEGEN_LR_NONE;
        _root[side]      = _ex->nodes.count - 1u;

        // the side's stack converted into its tree
        if (d_parsegen_ex_internal_convert(_ex,
                                           tree,
                                           _root[side]) != 0)
        {
            return -1;
        }
    }

    return 1;
}

/**
 * @brief Takes one pair of the unifying search, its two sides' reductions
 *        reached: the first stack of one side, in order, that holds the same
 *        states as a stack of the other, or else every pair that shifting one
 *        more common symbol gives two of them.
 *
 * A stack's digest is compared before its states, so most of the stacks that
 * differ are told apart without walking them. Which pair unifies first, and
 * what is queued, are as if each two stacks were compared and advanced in
 * turn: what advancing queues before a unification is never taken.
 *
 * @param[in,out] _ex      the search.
 * @param[in,out] _seen    the pairs seen.
 * @param[in]     _pair    the pair.
 * @param[in]     _second  the second action's production, or
 *                         D_PARSEGEN_LR_NONE for the shift.
 * @param[out]    _x       receives one side's stack, when they unify.
 * @param[out]    _y       receives the other's.
 * @return 1 when two stacks unify; 0 when none do; -1 when the arena refused.
 */
static int
d_parsegen_ex_internal_take(
    struct dj_parsegen_internal_ex*            _ex,
    struct dj_parsegen_internal_ex_set*        _seen,
    const struct dj_parsegen_internal_ex_pair* _pair,
    uint32_t                                   _second,
    uint32_t*                                  _x,
    uint32_t*                                  _y
)
{
    // on the shift, the first step's other side is its own stack alone
    const uint32_t* const xs = (const uint32_t*)_ex->reduced[0].data;
    const uint32_t* const ys = (const uint32_t*)_ex->reduced[1].data;
    const uint32_t        nx = _ex->reduced[0].count;
    const uint32_t        ny = ( (_pair->shifts == 0u) &&
                                 (_second == D_PARSEGEN_LR_NONE) )
                               ? 1u
                               : _ex->reduced[1].count;
    uint64_t              digest[D_INTERNAL_EX_MAX_REDUCED] = {0};

    // the end of the input is never shifted, so a conflict on it unifies
    // where it stands; any other, only once both have shifted
    if ( (_pair->shifts > 0u) ||
         (_ex->token == D_PARSEGEN_LR_END) )
    {
        // the other side's digests, once
        for (uint32_t j = 0u; j < ny; j++)
        {
            digest[j] = d_parsegen_ex_internal_at(_ex,
                                                  ys[j]).hash;
        }

        // each pair of stacks the reductions reach
        for (uint32_t i = 0u; i < nx; i++)
        {
            const uint64_t hash = d_parsegen_ex_internal_at(_ex,
                                                            xs[i]).hash;

            // the same stack on both sides unifies
            for (uint32_t j = 0u; j < ny; j++)
            {
                if ( (digest[j] == hash)                            &&
                     (d_parsegen_ex_internal_same(_ex,
                                                  xs[i],
                                                  ys[j])) )
                {
                    *_x = xs[i];
                    *_y = ys[j];

                    return 1;
                }
            }
        }
    }

    // past the end of the input, or past the cap on shifts, nothing more
    if ( (_ex->token == D_PARSEGEN_LR_END)              ||
         (_pair->shifts >= D_INTERNAL_EX_MAX_SHIFTS)    )
    {
        return 0;
    }

    // each pair of stacks moves on together
    for (uint32_t i = 0u; i < nx; i++)
    {
        for (uint32_t j = 0u; j < ny; j++)
        {
            // a pair queued past the budget would never be taken
            if (_ex->pairs.count >= _ex->budget)
            {
                return 0;
            }

            // each pair advanced
            if (d_parsegen_ex_internal_advance(_ex,
                                               _seen,
                                               xs[i],
                                               ys[j],
                                               _pair->shifts) != 0)
            {
                return -1;
            }
        }
    }

    return 0;
}

/**
 * @brief Pushes a prefix's stack, cell by cell, from its first state.
 *
 * @param[in,out] _ex      the search.
 * @param[in]     _prefix  the prefix.
 * @return the top cell, or D_PARSEGEN_LR_NONE where a cell could not be made.
 */
static uint32_t
d_parsegen_ex_internal_push_prefix(
    struct dj_parsegen_internal_ex*              _ex,
    const struct dj_parsegen_internal_ex_prefix* _prefix
)
{
    uint32_t top = d_parsegen_ex_internal_cell(_ex,
                                               D_PARSEGEN_LR_NONE,
                                               _prefix->state[0],
                                               D_PARSEGEN_LR_NONE);

    // the prefix pushed, cell by cell
    for (uint32_t k = 0u;
         ( (top != D_PARSEGEN_LR_NONE) &&
           (k < _prefix->depth) );
         k++)
    {
        const uint32_t leaf = d_parsegen_ex_internal_leaf(_ex,
                                                          _prefix->symbol[k]);

        top = (leaf != D_PARSEGEN_LR_NONE)
              ? d_parsegen_ex_internal_cell(_ex,
                                            top,
                                            _prefix->state[k + 1u],
                                            leaf)
              : D_PARSEGEN_LR_NONE;
    }

    return top;
}

/**
 * @brief The unifying search: from the shared prefix, one side takes the first
 *        action and the other the second; both reduce as LR(0) allows and shift
 *        the same symbols until their stacks hold the same states.
 *
 * @param[in,out] _ex      the search.
 * @param[in]     _prefix  the prefix.
 * @param[in]     _first   the first action's production.
 * @param[in]     _second  the second's, or D_PARSEGEN_LR_NONE for the shift.
 * @param[out]    _root    receives the two roots.
 * @return 1 if a unification was found; 0 if not within the budget; -1 when the
 *         arena refused.
 */
static int
d_parsegen_ex_internal_unify(
    struct dj_parsegen_internal_ex*              _ex,
    const struct dj_parsegen_internal_ex_prefix* _prefix,
    uint32_t                                     _first,
    uint32_t                                     _second,
    uint32_t*                                    _root
)
{
    struct dj_parsegen_internal_ex_set seen = {0};
    const uint32_t                     top  =
        d_parsegen_ex_internal_push_prefix(_ex,
                                           _prefix);

    memset(&seen,
           0,
           sizeof(seen));

    const uint32_t a = (top != D_PARSEGEN_LR_NONE)
                       ? d_parsegen_ex_internal_reduce(_ex,
                                                       top,
                                                       _first)
                       : D_PARSEGEN_LR_NONE;
    const uint32_t b = (_second == D_PARSEGEN_LR_NONE)
                       ? top
                       : d_parsegen_ex_internal_reduce(_ex,
                                                       top,
                                                       _second);

    if ( (a == D_PARSEGEN_LR_NONE) ||
         (b == D_PARSEGEN_LR_NONE) )
    {
        return 0;
    }

    const uint64_t key =
        d_parsegen_ex_internal_pair_key(d_parsegen_ex_internal_at(_ex,
                                                                  a).hash,
                                        d_parsegen_ex_internal_at(_ex,
                                                                  b).hash,
                                        0u);

    if ( (d_parsegen_ex_internal_insert(_ex,
                                        &seen,
                                        key) < 0)    ||
         (d_parsegen_ex_internal_queue(_ex,
                                       a,
                                       b,
                                       0u) != 0) )
    {
        return 0;
    }

    // breadth first over pairs, up to the budget
    for (uint32_t at = 0u;
         ( (at < _ex->pairs.count) &&
           (at < _ex->budget) );
         at++)
    {
        const struct dj_parsegen_internal_ex_pair pair =
            ((const struct dj_parsegen_internal_ex_pair*)_ex->pairs.data)[at];
        uint32_t                                  x    = D_PARSEGEN_LR_NONE;
        uint32_t                                  y    = D_PARSEGEN_LR_NONE;

        // the reductions both sides reach
        if ( (d_parsegen_ex_internal_reach(_ex,
                                           pair.a,
                                           &_ex->reduced[0]) != 0)         ||
             (d_parsegen_ex_internal_reach(_ex,
                                           pair.b,
                                           &_ex->reduced[1]) != 0)         )
        {
            return -1;
        }

        const int found = d_parsegen_ex_internal_take(_ex,
                                                      &seen,
                                                      &pair,
                                                      _second,
                                                      &x,
                                                      &y);

        // a unifying example is found
        if (found != 0)
        {
            return (found > 0) ? d_parsegen_ex_internal_unified(_ex,
                                                                x,
                                                                y,
                                                                _root)
                               : -1;
        }
    }

    return 0;
}

/**
 * @brief The terminals a derivation's leaves spell, left to right.
 *
 * @param[in,out] _ex    the search.
 * @param[in]     _root  the derivation.
 * @param[out]    _out   receives the terminals.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_parsegen_ex_internal_leaves(
    struct dj_parsegen_internal_ex* _ex,
    uint32_t                        _root,
    struct dj_parsegen_lr_vec*      _out
)
{
    const struct dj_parsegen_derivation node =
        ((const struct dj_parsegen_derivation*)_ex->nodes.data)[_root];

    // a leaf is a terminal, or a nonterminal left unexpanded
    if (node.production == D_PARSEGEN_LR_NONE)
    {
        // a nonterminal leaf is written as its shortest yield
        if (node.symbol >= _ex->t->terminal_count)
        {
            return 0;
        }

        uint32_t* slot = (uint32_t*)d_parsegen_ex_internal_push(_ex,
                                                                _out);

        if (!slot)
        {
            return -1;
        }

        *slot = node.symbol;

        return 0;
    }

    // each child's leaves in order
    for (uint32_t at = 0u; at < node.child_count; at++)
    {
        if (d_parsegen_ex_internal_leaves(_ex,
                                          node.first_child + at,
                                          _out) != 0)
        {
            return -1;
        }
    }

    return 0;
}

/**
 * @brief Prepares a search over tables for a conflict's terminal.
 *
 * @param[in,out] _ex      the search.
 * @param[in]     _tables  the tables.
 * @param[in]     _token   the conflict's terminal.
 * @param[in]     _budget  the pairs the unifying search may try; 0 for the
 *                         default.
 * @param[in,out] _arena   where everything is drawn from.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_parsegen_ex_internal_setup(
    struct dj_parsegen_internal_ex*  _ex,
    const struct dj_parsegen_tables* _tables,
    uint32_t                         _token,
    uint32_t                         _budget,
    struct dj_arena*                 _arena
)
{
    memset(_ex,
           0,
           sizeof(*_ex));

    _ex->t      = _tables;
    _ex->arena  = _arena;
    _ex->token  = _token;
    _ex->budget = (_budget > 0u)
                  ? _budget
                  : (uint32_t)D_PARSEGEN_LR_DEFAULT_EXAMPLE_BUDGET;

    _ex->nodes.stride      = (uint32_t)sizeof(struct dj_parsegen_derivation);
    _ex->scratch.stride    = 4u;
    _ex->entries.stride    =
        (uint32_t)sizeof(struct dj_parsegen_internal_ex_entry);
    _ex->trees.stride      =
        (uint32_t)sizeof(struct dj_parsegen_internal_ex_tree);
    _ex->kids.stride       = 4u;
    _ex->pairs.stride      =
        (uint32_t)sizeof(struct dj_parsegen_internal_ex_pair);
    _ex->reduced[0].stride = 4u;
    _ex->reduced[1].stride = 4u;

    return ( (d_parsegen_ex_internal_first(_ex) == 0)     &&
             (d_parsegen_ex_internal_shortest(_ex) == 0)  &&
             (d_parsegen_ex_internal_leading(_ex) == 0)   )
           ? 0
           : -1;
}

/**
 * @brief Fills a counterexample's strings and dots from its derivations.
 *
 * @param[in,out] _ex      the search.
 * @param[in]     _prefix  the prefix, whose shortest expansions come before the
 *                         dot.
 * @param[out]    _out     the counterexample, its roots set.
 * @param[in]     _count   how many derivations have their own string: 1 or 2.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_parsegen_ex_internal_strings(
    struct dj_parsegen_internal_ex*              _ex,
    const struct dj_parsegen_internal_ex_prefix* _prefix,
    struct dj_parsegen_counterexample*           _out,
    uint32_t                                     _count
)
{
    uint32_t dot = 0u;

    // the prefix's symbols, written once
    for (uint32_t k = 0u; k < _prefix->depth; k++)
    {
        dot += _ex->min_length[_prefix->symbol[k]];
    }

    // each side's leaves after the prefix
    for (uint32_t side = 0u; side < _count; side++)
    {
        struct dj_parsegen_lr_vec text = {0};

        memset(&text,
               0,
               sizeof(text));
        text.stride = 4u;

        if (d_parsegen_ex_internal_leaves(_ex,
                                          _out->root[side],
                                          &text) != 0)
        {
            return -1;
        }

        _out->example[side] = (const uint32_t*)text.data;
        _out->length[side]  = text.count;
        _out->dot[side]     = dot;
    }

    return 0;
}

/**
 * @brief Finds the path to the conflict's first reduction or, when there is
 *        none, to its second's, the two then swapped.
 *
 * @param[in,out] _ex        the search.
 * @param[in,out] _conflict  the conflict; its reductions swapped when the
 *                           second's path serves.
 * @param[out]    _nodes     receives the search; the goal is its last node.
 * @return 1 if a path was found; 0 if not; -1 when the arena refused.
 */
static int
d_parsegen_ex_internal_first_path(
    struct dj_parsegen_internal_ex* _ex,
    struct dj_parsegen_conflict*    _conflict,
    struct dj_parsegen_lr_vec*      _nodes
)
{
    const struct dj_parsegen_tables* const t     = _ex->t;
    uint32_t                               item  =
        _ex->item_base[_conflict->first] +
        d_parsegen_tables_rhs_length(t,
                                     _conflict->first);
    int                                    found =
        d_parsegen_ex_internal_forward(_ex,
                                       _conflict->state,
                                       item,
                                       _nodes);

    // the second reduction's prefix may serve where the first's does not
    if ( (found == 0) &&
         (_conflict->second != D_PARSEGEN_LR_NONE) )
    {
        const uint32_t swap = _conflict->first;

        _conflict->first  = _conflict->second;
        _conflict->second = swap;
        item              = _ex->item_base[_conflict->first] +
                            d_parsegen_tables_rhs_length(t,
                                                         _conflict->first);
        found             = d_parsegen_ex_internal_forward(_ex,
                                                           _conflict->state,
                                                           item,
                                                           _nodes);
    }

    return found;
}

/*
d_parsegen_lr_counterexample
  Isradisaikul and Myers' search, as this file's banner gives it: the shortest
prefix to the first action with the terminal after it, by breadth-first search;
the other action's chain on the same prefix, by a backward search; then two
configurations run in lockstep within a budget, to a unifying example or, when
it runs out, a non-unifying one. The second reduction's prefix may serve where
the first's does not, so both are tried.
*/
int
d_parsegen_lr_counterexample(
    const struct dj_parsegen_tables*   _tables,
    uint32_t                           _conflict,
    uint32_t                           _budget,
    struct dj_arena*                   _arena,
    struct dj_parsegen_counterexample* _out
)
{
    if ( (!_tables) ||
         (!_arena)  ||
         (!_out)    ||
         (_conflict >= _tables->conflict_count) )
    {
        return -1;
    }

    struct dj_parsegen_internal_ex        ex        = {0};
    struct dj_parsegen_internal_ex_prefix prefix    = {0};
    struct dj_parsegen_internal_ex_chain  chains[2] = {0};
    struct dj_parsegen_lr_vec             nodes     = {0};

    memset(_out,
           0,
           sizeof(*_out));

    struct dj_parsegen_conflict c = _tables->conflicts[_conflict];

    if (d_parsegen_ex_internal_setup(&ex,
                                     _tables,
                                     c.terminal,
                                     _budget,
                                     _arena) != 0)
    {
        return -1;
    }

    int found = d_parsegen_ex_internal_first_path(&ex,
                                                  &c,
                                                  &nodes);

    // no path to the conflict's first reduction: no example
    if (found <= 0)
    {
        return found;
    }

    if ( (d_parsegen_ex_internal_prefix(&ex,
                                        &nodes,
                                        &prefix,
                                        &chains[0]) != 0)               ||
         ((found = d_parsegen_ex_internal_backward(&ex,
                                                   &prefix,
                                                   c.second,
                                                   &chains[1])) < 0)    )
    {
        return -1;
    }

    // no path to the second action
    if (found == 0)
    {
        return 0;
    }

    found = d_parsegen_ex_internal_unify(&ex,
                                         &prefix,
                                         c.first,
                                         c.second,
                                         _out->root);

    // an arena that refused stops the search
    if (found < 0)
    {
        return -1;
    }

    _out->unifying = (found > 0) ? 1u : 0u;

    // without a unifying example, each side's own derivation
    if ( (!_out->unifying)                                               &&
         ( (d_parsegen_ex_internal_tree(&ex,
                                        &chains[0],
                                        0,
                                        &_out->root[0]) != 0)          ||
           (d_parsegen_ex_internal_tree(&ex,
                                        &chains[1],
                                        c.second == D_PARSEGEN_LR_NONE,
                                        &_out->root[1]) != 0) )          )
    {
        return -1;
    }

    // the strings, one per side or one for both
    if (d_parsegen_ex_internal_strings(&ex,
                                       &prefix,
                                       _out,
                                       _out->unifying ? 1u : 2u) != 0)
    {
        return -1;
    }

    _out->found      = 1u;
    _out->nodes      = (const struct dj_parsegen_derivation*)ex.nodes.data;
    _out->node_count = ex.nodes.count;

    return 0;
}

// dj_parsegen_internal_ex_render
//   struct: a rendering's state: where text goes, the hook, and how many
// terminals have been written, so the dot lands where it belongs.
struct dj_parsegen_internal_ex_render
{
    const struct dj_parsegen_tables*         t;
    const struct dj_parsegen_counterexample* ce;
    dj_parsegen_example_fn                   hook;
    void*                                    ctx;
    char*                                    out;
    size_t                                   size;
    size_t                                   needed;
    uint32_t                                 written;
    uint32_t                                 dot;
    int                                      dotted;
};

/**
 * @brief Appends text to a rendering.
 *
 * @param[in,out] _r     the rendering.
 * @param[in]     _text  the text.
 */
static void
d_parsegen_ex_internal_text(
    struct dj_parsegen_internal_ex_render* _r,
    const char*                            _text
)
{
    const int room    = ( (_r->out != NULL) &&
                          (_r->needed < _r->size) );
    const int written = snprintf(room ? (_r->out + _r->needed) : NULL,
                                 room ? (_r->size - _r->needed) : 0u,
                                 "%s",
                                 _text);

    _r->needed += (written > 0) ? (size_t)written : 0u;

    return;
}

/**
 * @brief Appends a terminal as example text, through the hook, with the dot
 *        before it when it is the first after the conflict.
 *
 * @param[in,out] _r         the rendering.
 * @param[in]     _terminal  the terminal.
 */
static void
d_parsegen_ex_internal_terminal(
    struct dj_parsegen_internal_ex_render* _r,
    uint32_t                               _terminal
)
{
    const char* const name = d_parsegen_tables_symbol_name(_r->t,
                                                           _terminal);
    const char*       text = (_r->hook != NULL)
                             ? _r->hook(_r->ctx,
                                        _terminal,
                                        name)
                             : NULL;

    // the dot is written before the first terminal past the prefix
    if ( (!_r->dotted) &&
         (_r->written == _r->dot) )
    {
        d_parsegen_ex_internal_text(_r,
                                    "\xE2\x80\xA2 ");
        _r->dotted = 1;
    }

    d_parsegen_ex_internal_text(_r,
                                (text != NULL) ? text : name);
    d_parsegen_ex_internal_text(_r,
                                " ");
    _r->written++;

    return;
}

/**
 * @brief Appends a string of terminals, with its dot.
 *
 * @param[in,out] _r     the rendering.
 * @param[in]     _side  which string.
 */
static void
d_parsegen_ex_internal_string(
    struct dj_parsegen_internal_ex_render* _r,
    uint32_t                               _side
)
{
    _r->written = 0u;
    _r->dot     = _r->ce->dot[_side];
    _r->dotted  = 0;

    // each terminal of the side
    for (uint32_t at = 0u; at < _r->ce->length[_side]; at++)
    {
        d_parsegen_ex_internal_terminal(_r,
                                        _r->ce->example[_side][at]);
    }

    // a dot not yet written goes at the end
    if (!_r->dotted)
    {
        d_parsegen_ex_internal_text(_r,
                                    "\xE2\x80\xA2");
    }

    return;
}

/**
 * @brief Appends a derivation in brackets, `A -> [ b C -> [ d ] ]`, terminals
 *        as example text and the dot where it falls.
 *
 * @param[in,out] _r     the rendering.
 * @param[in]     _node  the derivation's node.
 */
static void
d_parsegen_ex_internal_derivation(
    struct dj_parsegen_internal_ex_render* _r,
    uint32_t                               _node
)
{
    const struct dj_parsegen_derivation node = _r->ce->nodes[_node];

    // a leaf is written as itself
    if (node.production == D_PARSEGEN_LR_NONE)
    {
        if (node.symbol < _r->t->terminal_count)
        {
            d_parsegen_ex_internal_terminal(_r,
                                            node.symbol);
        }
        else
        {
            d_parsegen_ex_internal_text(
                _r,
                d_parsegen_tables_symbol_name(_r->t,
                                              node.symbol));
            d_parsegen_ex_internal_text(_r,
                                        " ");
        }

        return;
    }

    // $accept is the frame, not a node a reader wants
    if (node.symbol != _r->t->terminal_count)
    {
        d_parsegen_ex_internal_text(_r,
                                    d_parsegen_tables_symbol_name(_r->t,
                                                                  node.symbol));
        d_parsegen_ex_internal_text(_r,
                                    " -> [ ");
    }

    // each child, in order
    for (uint32_t at = 0u; at < node.child_count; at++)
    {
        d_parsegen_ex_internal_derivation(_r,
                                          node.first_child + at);
    }

    // the node's bracket closed, but for $accept's
    if (node.symbol != _r->t->terminal_count)
    {
        d_parsegen_ex_internal_text(_r,
                                    "] ");
    }

    return;
}

/**
 * @brief Appends one derivation's line, its dot placed by its own string.
 *
 * @param[in,out] _r      the rendering.
 * @param[in]     _label  the line's label.
 * @param[in]     _side   which derivation.
 * @param[in]     _dot    where its dot is.
 */
static void
d_parsegen_ex_internal_side(
    struct dj_parsegen_internal_ex_render* _r,
    const char*                            _label,
    uint32_t                               _side,
    uint32_t                               _dot
)
{
    _r->written = 0u;
    _r->dot     = _dot;
    _r->dotted  = 0;

    d_parsegen_ex_internal_text(_r,
                                _label);
    d_parsegen_ex_internal_derivation(_r,
                                      _r->ce->root[_side]);

    return;
}

/*
d_parsegen_counterexample_render
  The example's terminals through the hook, then each derivation, through the
counting writer.
*/
size_t
d_parsegen_counterexample_render(
    const struct dj_parsegen_tables*         _tables,
    const struct dj_parsegen_counterexample* _example,
    dj_parsegen_example_fn                   _hook,
    void*                                    _ctx,
    char*                                    _out,
    size_t                                   _size
)
{
    struct dj_parsegen_internal_ex_render r = {0};

    memset(&r,
           0,
           sizeof(r));
    r.t = _tables; r.ce = _example; r.hook = _hook; r.ctx = _ctx;
    r.out = _out;  r.size = _size;

    if ( (_out != NULL) &&
         (_size > 0u) )
    {
        _out[0] = '\0';
    }

    if ( (!_tables)  ||
         (!_example) ||
         (!_example->found) )
    {
        return 0u;
    }

    // a unifying example has one string and two derivations
    if (_example->unifying)
    {
        d_parsegen_ex_internal_text(&r,
                                    "ambiguous: ");
        d_parsegen_ex_internal_string(&r,
                                      0u);
        d_parsegen_ex_internal_side(&r,
                                    "\n  one derivation: ",
                                    0u,
                                    _example->dot[0]);
        d_parsegen_ex_internal_side(&r,
                                    "\n  another: ",
                                    1u,
                                    _example->dot[0]);

        return r.needed;
    }

    d_parsegen_ex_internal_text(&r,
                                "one more terminal of lookahead would "
                                "decide:\n  by the first action: ");
    d_parsegen_ex_internal_string(&r,
                                  0u);
    d_parsegen_ex_internal_side(&r,
                                "\n    ",
                                0u,
                                _example->dot[0]);
    d_parsegen_ex_internal_text(&r,
                                "\n  by the second: ");
    d_parsegen_ex_internal_string(&r,
                                  1u);
    d_parsegen_ex_internal_side(&r,
                                "\n    ",
                                1u,
                                _example->dot[1]);

    return r.needed;
}
