/*******************************************************************************
* djinterp [parsegen]                                             lr_automaton.c
*
*   The LR(0) automaton, and DeRemer and Pennello's LALR(1) lookaheads
* over any automaton of its shape - the LR(0) one, or IELR's split one.
*   LOOKAHEADS FOR EVERY ITEM, NOT ONLY FOR REDUCTIONS. The lookback relation
* is recorded for every (state, item) a walk from a goto reaches, so the
* lookahead of any item can be read: a complete item's for its reduction, a
* right-nullable one's for RNGLR's right-nulled reduction, and a kernel
* item's for IELR's annotations.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/parsegen/c/lr_automaton.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2027.01.01
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/parsegen/c/lr.h"  // corresponding header
// std
#include <stdlib.h>  // qsort
#include <string.h>  // memset, memcmp
// djinterp
#include "./lr_internal.h"  // the generator's state


// D_INTERNAL_LR_FINISHED
//   macro: the digraph traversal's mark for a node whose set is final.
#define D_INTERNAL_LR_FINISHED  0xFFFFFFFFu

/*
d_parsegen_lr_internal_next
  The item's production and dot from the item numbering, and the right-hand
side's symbol at the dot.
*/
uint32_t
d_parsegen_lr_internal_next(
    const struct dj_parsegen_lr_grammar* _g,
    uint32_t                             _item
)
{
    const uint32_t p   = _g->item_production[_item];
    const uint32_t dot = _item - _g->item_base[p];

    // an item with its dot at the end has no next symbol
    if (_g->rhs_index[p] + dot >= _g->rhs_index[p + 1u])
    {
        return D_PARSEGEN_LR_NONE;
    }

    return _g->rhs[_g->rhs_index[p] + dot];
}

/*
d_parsegen_lr_internal_closure
  The kernel first; then each nonterminal after a dot adds its productions'
first items once. A nonterminal is marked added by stamping it with the
closure's generation, not by clearing an array, so a closure costs what it adds.
*/
int
d_parsegen_lr_internal_closure(
    struct dj_parsegen_lr_build*           _build,
    const struct dj_parsegen_lr_automaton* _automaton,
    uint32_t                               _state
)
{
    const struct dj_parsegen_lr_grammar* const g = &_build->g;
    const uint32_t* const index =
        (const uint32_t*)_automaton->kernel_index.data;
    const uint32_t* const kernel = (const uint32_t*)_automaton->kernel.data;

    _build->closure.count = 0u;

    // a fresh generation marks no nonterminal as added yet
    if (++_build->generation == 0u)
    {
        memset(_build->stamp,
               0,
               (size_t)(g->symbols - g->terminals) * sizeof(uint32_t));
        _build->generation = 1u;
    }

    // the closure begins with the state's kernel
    for (uint32_t at = index[_state]; at < index[_state + 1u]; at++)
    {
        uint32_t* const slot = (uint32_t*)
            d_parsegen_lr_internal_vec_push(_build,
                                            &_build->closure);

        if (!slot)
        {
            return -1;
        }

        *slot = kernel[at];
    }

    // each nonterminal after a dot adds its productions' first items, once
    for (uint32_t at = 0u; at < _build->closure.count; at++)
    {
        const uint32_t next =
            d_parsegen_lr_internal_next(g,
                                        ((uint32_t*)_build->closure.data)[at]);

        // a terminal, a complete item, or a nonterminal already added adds
        // nothing
        if ( (next == D_PARSEGEN_LR_NONE)  ||
             (next < g->terminals)         ||
             (_build->stamp[next - g->terminals] == _build->generation) )
        {
            continue;
        }

        _build->stamp[next - g->terminals] = _build->generation;

        // every production of the nonterminal, its dot at the start
        for (uint32_t p = g->first_production[next - g->terminals];
             p < g->first_production[next - g->terminals + 1u];
             p++)
        {
            uint32_t* const slot = (uint32_t*)
                d_parsegen_lr_internal_vec_push(_build,
                                                &_build->closure);

            if (!slot)
            {
                return -1;
            }

            *slot = g->item_base[p];
        }
    }

    _build->items_seen += _build->closure.count;

    // the closures' items together are capped
    if (_build->items_seen > _build->max_items)
    {
        return d_parsegen_lr_internal_fail(
                   _build,
                   (int)D_PARSEGEN_DIAG_FAMILY_LIMIT,
                   "generation reached its cap on items");
    }

    return 0;
}

/*
d_parsegen_lr_internal_transition
  A bisection of the state's transitions, which are sorted by symbol.
*/
uint32_t
d_parsegen_lr_internal_transition(
    const struct dj_parsegen_lr_automaton* _automaton,
    uint32_t                               _state,
    uint32_t                               _symbol
)
{
    const uint32_t* const index   =
        (const uint32_t*)_automaton->trans_index.data;
    const uint32_t* const symbols =
        (const uint32_t*)_automaton->trans_symbol.data;
    uint32_t              low     = index[_state];
    uint32_t              high    = index[_state + 1u];

    // transitions are sorted by symbol
    while (low < high)
    {
        const uint32_t mid = low + ((high - low) / 2u);

        // binary search over the state's transitions, sorted by symbol
        if (symbols[mid] < _symbol)
        {
            low = mid + 1u;
        }
        else
        {
            high = mid;
        }
    }

    // the symbol's transition, if the state has one
    if ( (low < index[_state + 1u]) &&
         (symbols[low] == _symbol)  )
    {
        return ((const uint32_t*)_automaton->trans_target.data)[low];
    }

    return D_PARSEGEN_LR_NONE;
}

/*
d_parsegen_lr_internal_goto_of
  A bisection of the state's transitions to the nonterminal's, then its goto
index.
*/
uint32_t
d_parsegen_lr_internal_goto_of(
    const struct dj_parsegen_lr_automaton* _automaton,
    uint32_t                               _state,
    uint32_t                               _symbol
)
{
    const uint32_t* const index   =
        (const uint32_t*)_automaton->trans_index.data;
    const uint32_t* const symbols =
        (const uint32_t*)_automaton->trans_symbol.data;
    uint32_t              low     = index[_state];
    uint32_t              high    = index[_state + 1u];

    // binary search over the state's transitions, sorted by symbol
    while (low < high)
    {
        const uint32_t mid = low + ((high - low) / 2u);

        if (symbols[mid] < _symbol)
        {
            low = mid + 1u;
        }
        else
        {
            high = mid;
        }
    }

    // the goto's index, if the state has a transition on the symbol
    if ( (low < index[_state + 1u]) &&
         (symbols[low] == _symbol)  )
    {
        return _automaton->trans_goto[low];
    }

    return D_PARSEGEN_LR_NONE;
}

/*
d_parsegen_lr_internal_kernel_find
  A bisection of the state's kernel, which is sorted by item.
*/
uint32_t
d_parsegen_lr_internal_kernel_find(
    const struct dj_parsegen_lr_automaton* _automaton,
    uint32_t                               _state,
    uint32_t                               _item
)
{
    const uint32_t* const index  =
        (const uint32_t*)_automaton->kernel_index.data;
    const uint32_t* const kernel = (const uint32_t*)_automaton->kernel.data;
    uint32_t              low    = index[_state];
    uint32_t              high   = index[_state + 1u];

    // kernels are sorted by item
    while (low < high)
    {
        const uint32_t mid = low + ((high - low) / 2u);

        // binary search over the state's kernel, sorted by item
        if (kernel[mid] < _item)
        {
            low = mid + 1u;
        }
        else
        {
            high = mid;
        }
    }

    // the item's place, if the kernel has it
    if ( (low < index[_state + 1u]) &&
         (kernel[low] == _item)     )
    {
        return low - index[_state];
    }

    return D_PARSEGEN_LR_NONE;
}

// dj_parsegen_internal_lr_table
//   struct: the open-addressed table states are found by kernel in.
struct dj_parsegen_internal_lr_table
{
    uint32_t* slots;
    uint32_t  capacity;
};

/**
 * @brief A digest of a kernel's items.
 *
 * @param[in] _items  the items.
 * @param[in] _count  how many.
 * @return The digest.
 */
static uint32_t
d_internal_kernel_hash(
    const uint32_t* _items,
    uint32_t        _count
)
{
    uint32_t digest = 2166136261u;

    // every item of the kernel
    for (uint32_t at = 0u; at < _count; at++)
    {
        digest = (digest ^ _items[at]) * 16777619u;
    }

    return digest;
}

/**
 * @brief Places a state in the kernel table, doubling the table when half full.
 *
 * @param[in,out] _build      the generation.
 * @param[in]     _automaton  the automaton.
 * @param[in,out] _table      the table.
 * @param[in]     _state      the state to place.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_internal_insert(
    struct dj_parsegen_lr_build*           _build,
    const struct dj_parsegen_lr_automaton* _automaton,
    struct dj_parsegen_internal_lr_table*  _table,
    uint32_t                               _state
)
{
    // the table is kept at most half full: past that it doubles and every state
    // is placed again
    if ((_state + 1u) * 2u > _table->capacity)
    {
        uint32_t* const slots =
            (uint32_t*)d_parsegen_lr_internal_alloc(_build,
                                                    _table->capacity * 2u,
                                                    4u);

        if (!slots)
        {
            return -1;
        }

        memset(slots,
               0xFF,
               (size_t)_table->capacity * 2u * 4u);
        _table->slots     = slots;
        _table->capacity *= 2u;

        // every state already made goes back in, the new one included
        for (uint32_t state = 0u; state < _state; state++)
        {
            // each state already made, rehashed
            if (d_internal_insert(_build,
                                  _automaton,
                                  _table,
                                  state) != 0)
            {
                return -1;
            }
        }
    }

    const uint32_t* const index  =
        (const uint32_t*)_automaton->kernel_index.data;
    const uint32_t* const kernel = (const uint32_t*)_automaton->kernel.data;

    const uint32_t count = index[_state + 1u] - index[_state];
    uint32_t       slot  = d_internal_kernel_hash(&kernel[index[_state]],
                                                  count) &
        (_table->capacity - 1u);

    // linear probing to the first free slot
    while (_table->slots[slot] != D_PARSEGEN_LR_NONE)
    {
        slot = (slot + 1u) & (_table->capacity - 1u);
    }

    _table->slots[slot] = _state;

    return 0;
}

/**
 * @brief The state with a kernel, made if there is none.
 *
 * @param[in,out] _build      the generation.
 * @param[in,out] _automaton  the automaton.
 * @param[in,out] _table      the kernel table.
 * @param[in]     _items      the kernel's items, sorted.
 * @param[in]     _count      how many.
 * @return The state, or D_PARSEGEN_LR_NONE on failure, reported.
 */
static uint32_t
d_internal_state(
    struct dj_parsegen_lr_build*          _build,
    struct dj_parsegen_lr_automaton*      _automaton,
    struct dj_parsegen_internal_lr_table* _table,
    const uint32_t*                       _items,
    uint32_t                              _count
)
{
    uint32_t slot = d_internal_kernel_hash(_items,
                                           _count) &
                    (_table->capacity - 1u);

    // linear probing until a free slot ends the run
    for (;
         _table->slots[slot] != D_PARSEGEN_LR_NONE;
         slot = (slot + 1u) & (_table->capacity - 1u))
    {
        const uint32_t        state  = _table->slots[slot];
        const uint32_t* const index  =
            (const uint32_t*)_automaton->kernel_index.data;
        const uint32_t* const kernel =
            (const uint32_t*)_automaton->kernel.data;

        // a state with the same kernel is the one returned
        if ( (index[state + 1u] - index[state] == _count)              &&
             (memcmp(&kernel[index[state]],
                     _items,
                     (size_t)_count * sizeof(uint32_t)) == 0)          )
        {
            return state;
        }
    }

    // a new state past the cap is refused
    if (_automaton->states >= _build->max_states)
    {
        (void)d_parsegen_lr_internal_fail(
            _build,
            (int)D_PARSEGEN_DIAG_FAMILY_LIMIT,
            "generation reached its cap on states");

        return D_PARSEGEN_LR_NONE;
    }

    // the new state's kernel, copied in
    for (uint32_t at = 0u; at < _count; at++)
    {
        uint32_t* const item = (uint32_t*)
            d_parsegen_lr_internal_vec_push(_build,
                                            &_automaton->kernel);

        if (!item)
        {
            return D_PARSEGEN_LR_NONE;
        }

        *item = _items[at];
    }

    uint32_t* const end = (uint32_t*)
        d_parsegen_lr_internal_vec_push(_build,
                                        &_automaton->kernel_index);

    if (!end)
    {
        return D_PARSEGEN_LR_NONE;
    }

    *end = _automaton->kernel.count;

    const uint32_t state = _automaton->states++;

    return (d_internal_insert(_build,
                              _automaton,
                              _table,
                              state) == 0)
           ? state
           : D_PARSEGEN_LR_NONE;
}

/**
 * @brief Orders (symbol, item) pairs packed into 64 bits.
 *
 * @param[in] _left   one pair.
 * @param[in] _right  the other.
 * @return Negative, zero or positive.
 */
static int
d_internal_compare_pairs(
    const void* _left,
    const void* _right
)
{
    const uint64_t a = *(const uint64_t*)_left;
    const uint64_t b = *(const uint64_t*)_right;

    return (a < b) ? -1 : ((a > b) ? 1 : 0);
}

/**
 * @brief Pairs each item of a state's closure that has a next symbol with
 *        that symbol, sorted, so the items of one transition stand together.
 *
 * @param[in,out] _build      the generation.
 * @param[in]     _automaton  the automaton.
 * @param[in]     _state      the state.
 * @param[out]    _pairs      receives the pairs, symbol << 32 | item + 1.
 * @return 0 on success; -1 when the arena refused or a cap was reached.
 */
static int
d_internal_moves(
    struct dj_parsegen_lr_build*     _build,
    struct dj_parsegen_lr_automaton* _automaton,
    uint32_t                         _state,
    struct dj_parsegen_lr_vec*       _pairs
)
{
    if (d_parsegen_lr_internal_closure(_build,
                                       _automaton,
                                       _state) != 0)
    {
        return -1;
    }

    _pairs->count = 0u;

    // each closure item with a next symbol, paired with that symbol
    for (uint32_t at = 0u; at < _build->closure.count; at++)
    {
        const uint32_t item   = ((uint32_t*)_build->closure.data)[at];
        const uint32_t symbol = d_parsegen_lr_internal_next(&_build->g,
                                                            item);

        // a complete item moves on nothing
        if (symbol == D_PARSEGEN_LR_NONE)
        {
            continue;
        }

        uint64_t* pair = (uint64_t*)d_parsegen_lr_internal_vec_push(_build,
                                                                    _pairs);

        if (!pair)
        {
            return -1;
        }

        *pair = ((uint64_t)symbol << 32) | (uint64_t)(item + 1u);
    }

    qsort(_pairs->data,
          _pairs->count,
          sizeof(uint64_t),
          d_internal_compare_pairs);

    return 0;
}

/**
 * @brief Finds a state's transitions: its closure's items grouped by the symbol
 *        after the dot, each group advanced into a kernel.
 *
 * @param[in,out] _build      the generation.
 * @param[in,out] _automaton  the automaton.
 * @param[in,out] _table      the kernel table.
 * @param[in]     _state      the state, the next to be processed.
 * @param[in,out] _pairs      scratch for (symbol, item) pairs.
 * @param[in,out] _group      scratch for one group's items.
 * @return 0 on success; -1 on failure, reported.
 */
static int
d_internal_successors(
    struct dj_parsegen_lr_build*          _build,
    struct dj_parsegen_lr_automaton*      _automaton,
    struct dj_parsegen_internal_lr_table* _table,
    uint32_t                              _state,
    struct dj_parsegen_lr_vec*            _pairs,
    struct dj_parsegen_lr_vec*            _group
)
{
    if (d_internal_moves(_build,
                         _automaton,
                         _state,
                         _pairs) != 0)
    {
        return -1;
    }

    const uint64_t* const pairs = (const uint64_t*)_pairs->data;

    // the pairs grouped by symbol: each group is one transition
    for (uint32_t at = 0u; at < _pairs->count; )
    {
        const uint32_t symbol = (uint32_t)(pairs[at] >> 32);
        uint32_t       end    = at;

        _group->count = 0u;

        // one group's advanced items, sorted because the pairs are
        while ( (end < _pairs->count) &&
                ((uint32_t)(pairs[end] >> 32) == symbol) )
        {
            uint32_t* const item = (uint32_t*)
                d_parsegen_lr_internal_vec_push(_build,
                                                _group);

            if (!item)
            {
                return -1;
            }

            *item = (uint32_t)pairs[end];
            end++;
        }

        const uint32_t  target = d_internal_state(_build,
                                                  _automaton,
                                                  _table,
                                                  (const uint32_t*)_group->data,
                                                  _group->count);
        uint32_t* const sym    = (uint32_t*)d_parsegen_lr_internal_vec_push(
                                     _build,
                                     &_automaton->trans_symbol);
        uint32_t* const tgt    = (uint32_t*)d_parsegen_lr_internal_vec_push(
                                     _build,
                                     &_automaton->trans_target);

        // the target state, and the transition to it
        if ( (target == D_PARSEGEN_LR_NONE)  ||
             (!sym)                          ||
             (!tgt) )
        {
            return -1;
        }

        *sym = symbol;
        *tgt = target;
        at   = end;
    }

    uint32_t* const end =
        (uint32_t*)d_parsegen_lr_internal_vec_push(_build,
                                                   &_automaton->trans_index);

    if (!end)
    {
        return -1;
    }

    *end = _automaton->trans_symbol.count;

    return 0;
}

/**
 * @brief Starts an empty automaton, and its kernel table.
 *
 * @param[in,out] _build      the generation.
 * @param[in,out] _automaton  the automaton.
 * @param[in,out] _table      the kernel table.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_internal_lr0_begin(
    struct dj_parsegen_lr_build*          _build,
    struct dj_parsegen_lr_automaton*      _automaton,
    struct dj_parsegen_internal_lr_table* _table
)
{
    memset(_automaton,
           0,
           sizeof(*_automaton));

    _table->capacity = 64u;
    _table->slots    = (uint32_t*)d_parsegen_lr_internal_alloc(_build,
                                                               _table->capacity,
                                                               4u);

    if ( (!_table->slots)                                               ||
         (d_parsegen_lr_internal_vec_init(_build,
                                          &_automaton->kernel_index,
                                          4u,
                                          256u) != 0)                   ||
         (d_parsegen_lr_internal_vec_init(_build,
                                          &_automaton->kernel,
                                          4u,
                                          1024u) != 0)                  ||
         (d_parsegen_lr_internal_vec_init(_build,
                                          &_automaton->trans_index,
                                          4u,
                                          256u) != 0)                   ||
         (d_parsegen_lr_internal_vec_init(_build,
                                          &_automaton->trans_symbol,
                                          4u,
                                          1024u) != 0)                  ||
         (d_parsegen_lr_internal_vec_init(_build,
                                          &_automaton->trans_target,
                                          4u,
                                          1024u) != 0)                  ||
         (!d_parsegen_lr_internal_vec_push(_build,
                                           &_automaton->kernel_index))  ||
         (!d_parsegen_lr_internal_vec_push(_build,
                                           &_automaton->trans_index))   )
    {
        return -1;
    }

    memset(_table->slots,
           0xFF,
           (size_t)_table->capacity * 4u);

    return 0;
}

/*
d_parsegen_lr_internal_lr0
  One initial state per start, the kernel [$accept -> . S]; then each state in
the order it was made: its closure grouped by the symbol after the dot, and each
group's advanced items a kernel, looked up in a table of kernels or made a new
state. The caps on states and items are checked as states are made.
*/
int
d_parsegen_lr_internal_lr0(
    struct dj_parsegen_lr_build*     _build,
    struct dj_parsegen_lr_automaton* _automaton
)
{
    struct dj_parsegen_internal_lr_table table = {0};
    struct dj_parsegen_lr_vec            pairs = {0};
    struct dj_parsegen_lr_vec            group = {0};

    if ( (d_internal_lr0_begin(_build,
                               _automaton,
                               &table) != 0)           ||
         (d_parsegen_lr_internal_vec_init(_build,
                                          &pairs,
                                          8u,
                                          256u) != 0)  ||
         (d_parsegen_lr_internal_vec_init(_build,
                                          &group,
                                          4u,
                                          256u) != 0)     )
    {
        return -1;
    }

    _automaton->start_state =
        (uint32_t*)d_parsegen_lr_internal_alloc(_build,
                                                _build->g.start_count,
                                                4u);

    // the start states, one a start rule
    if (!_automaton->start_state)
    {
        return -1;
    }

    // one initial state per start: the kernel [$accept -> . S]
    for (uint32_t k = 0u; k < _build->g.start_count; k++)
    {
        const uint32_t item = _build->g.item_base[k];

        _automaton->start_state[k] = d_internal_state(_build,
                                                      _automaton,
                                                      &table,
                                                      &item,
                                                      1u);

        // a start that made no state cannot go on
        if (_automaton->start_state[k] == D_PARSEGEN_LR_NONE)
        {
            return -1;
        }
    }

    // every state, as it is made, makes its successors
    for (uint32_t state = 0u; state < _automaton->states; state++)
    {
        if (d_internal_successors(_build,
                                  _automaton,
                                  &table,
                                  state,
                                  &pairs,
                                  &group) != 0)
        {
            return -1;
        }
    }

    _automaton->core =
        (uint32_t*)d_parsegen_lr_internal_alloc(_build,
                                                _automaton->states,
                                                4u);

    if (!_automaton->core)
    {
        return -1;
    }

    // each state's core: the item of its kernel
    for (uint32_t state = 0u; state < _automaton->states; state++)
    {
        _automaton->core[state] = state;
    }

    return d_parsegen_lr_internal_finish(_build,
                                         _automaton);
}

/**
 * @brief Gives an automaton the arrays its finish fills.
 *
 * @param[in,out] _build      the generation.
 * @param[in,out] _automaton  the automaton, its transitions made.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_internal_finish_arrays(
    struct dj_parsegen_lr_build*     _build,
    struct dj_parsegen_lr_automaton* _automaton
)
{
    const uint32_t states = _automaton->states;
    const uint32_t count  = _automaton->trans_symbol.count;

    _automaton->accessing    =
        (uint32_t*)d_parsegen_lr_internal_alloc(_build,
                                                states,
                                                4u);
    _automaton->pred_index   =
        (uint32_t*)d_parsegen_lr_internal_alloc(_build,
                                                states + 1u,
                                                4u);
    _automaton->pred         =
        (uint32_t*)d_parsegen_lr_internal_alloc(_build,
                                                count,
                                                4u);
    _automaton->accept_state =
        (uint32_t*)d_parsegen_lr_internal_alloc(_build,
                                                _build->g.start_count,
                                                4u);
    _automaton->trans_goto   =
        (uint32_t*)d_parsegen_lr_internal_alloc(_build,
                                                count,
                                                4u);
    _automaton->goto_trans   =
        (uint32_t*)d_parsegen_lr_internal_alloc(_build,
                                                count,
                                                4u);
    _automaton->goto_state   =
        (uint32_t*)d_parsegen_lr_internal_alloc(_build,
                                                count,
                                                4u);

    if ( (!_automaton->accessing)     ||
         (!_automaton->pred_index)    ||
         (!_automaton->pred)          ||
         (!_automaton->accept_state)  ||
         (!_automaton->trans_goto)    ||
         (!_automaton->goto_trans)    ||
         (!_automaton->goto_state) )
    {
        return -1;
    }

    return 0;
}

/*
d_parsegen_lr_internal_finish
  From the transitions: each state's accessing symbol, its predecessors gathered
in state order so every run numbers them alike, each start's accept state, and
the gotos numbered in state then symbol order.
*/
int
d_parsegen_lr_internal_finish(
    struct dj_parsegen_lr_build*     _build,
    struct dj_parsegen_lr_automaton* _automaton
)
{
    const uint32_t        states  = _automaton->states;
    const uint32_t* const index   =
        (const uint32_t*)_automaton->trans_index.data;
    const uint32_t* const symbols =
        (const uint32_t*)_automaton->trans_symbol.data;
    const uint32_t* const targets =
        (const uint32_t*)_automaton->trans_target.data;

    if (d_internal_finish_arrays(_build,
                                 _automaton) != 0)
    {
        return -1;
    }

    memset(_automaton->accessing,
           0xFF,
           (size_t)states * 4u);
    _automaton->gotos = 0u;

    // each nonterminal transition gets a goto
    for (uint32_t state = 0u; state < states; state++)
    {
        for (uint32_t at = index[state]; at < index[state + 1u]; at++)
        {
            _automaton->accessing[targets[at]] = symbols[at];
            _automaton->pred_index[targets[at] + 1u]++;
            _automaton->trans_goto[at]          = D_PARSEGEN_LR_NONE;

            // a transition on a nonterminal is a goto
            if (symbols[at] >= _build->g.terminals)
            {
                const uint32_t slot = _automaton->gotos++;

                _automaton->trans_goto[at]   = slot;
                _automaton->goto_trans[slot] = at;
                _automaton->goto_state[slot] = state;
            }
        }
    }

    // the predecessors counted per state
    for (uint32_t state = 0u; state < states; state++)
    {
        _automaton->pred_index[state + 1u] += _automaton->pred_index[state];
    }

    uint32_t* const fill = (uint32_t*)d_parsegen_lr_internal_alloc(_build,
                                                                   states,
                                                                   4u);

    if (!fill)
    {
        return -1;
    }

    // predecessors in state order, so they are the same on every run
    for (uint32_t state = 0u; state < states; state++)
    {
        // each state recorded as a predecessor of each of its targets
        for (uint32_t at = index[state]; at < index[state + 1u]; at++)
        {
            const uint32_t target = targets[at];

            _automaton->pred[_automaton->pred_index[target] +
                             fill[target]++] = state;
        }
    }

    // the accepting state of each start
    for (uint32_t k = 0u; k < _build->g.start_count; k++)
    {
        _automaton->accept_state[k] =
            d_parsegen_lr_internal_transition(_automaton,
                                              _automaton->start_state[k],
                                              _build->g.start_symbol[k]);
    }

    return 0;
}

/**
 * @brief Closes a node of the digraph traversal: pops its strongly connected
 *        component, giving every member the node's set.
 *
 * @param[in,out] _sets   the sets.
 * @param[in,out] _mark   the traversal's marks.
 * @param[in]     _stack  the traversal's stack.
 * @param[in,out] _top    in, the stack's depth; out, its depth afterwards.
 * @param[in]     _node   the node.
 */
static void
d_internal_digraph_close(
    struct dj_parsegen_termset* _sets,
    uint32_t*                   _mark,
    const uint32_t*             _stack,
    uint32_t*                   _top,
    uint32_t                    _node
)
{
    // pop the component down to its root, each member taking the root's set
    for (;;)
    {
        const uint32_t member = _stack[--(*_top)];

        _mark[member] = D_INTERNAL_LR_FINISHED;

        if (member == _node)
        {
            return;
        }

        (void)d_parsegen_termset_copy(&_sets[member],
                                      &_sets[_node]);
    }

    return;
}

/*
d_parsegen_lr_internal_digraph
  DeRemer and Pennello's traversal with a stack and a frame of its own per node,
since a grammar from outside the program may make the relation as deep as it
likes: a node's depth marks it on the stack, a lower depth reached through an
edge joins it to a component, and when every edge is done the component's nodes
all take the root's set.
*/
int
d_parsegen_lr_internal_digraph(
    struct dj_parsegen_lr_build* _build,
    uint32_t                     _nodes,
    const uint32_t*              _edge_index,
    const uint32_t*              _edges,
    struct dj_parsegen_termset*  _sets
)
{
    uint32_t* const mark  = (uint32_t*)d_parsegen_lr_internal_alloc(_build,
                                                                    _nodes,
                                                                    4u);
    uint32_t* const stack = (uint32_t*)d_parsegen_lr_internal_alloc(_build,
                                                                    _nodes,
                                                                    4u);
    uint32_t* const frame = (uint32_t*)d_parsegen_lr_internal_alloc(_build,
                                                                    _nodes,
                                                                    4u);
    uint32_t* const edge  = (uint32_t*)d_parsegen_lr_internal_alloc(_build,
                                                                    _nodes,
                                                                    4u);
    uint32_t* const depth = (uint32_t*)d_parsegen_lr_internal_alloc(_build,
                                                                    _nodes,
                                                                    4u);
    uint32_t        top   = 0u;
    uint32_t        calls = 0u;

    if ( (!mark)   ||
         (!stack)  ||
         (!frame)  ||
         (!edge)   ||
         (!depth) )
    {
        return -1;
    }

    // each node not yet reached starts a traversal
    for (uint32_t root = 0u; root < _nodes; root++)
    {
        if (mark[root] != 0u)
        {
            continue;
        }

        frame[calls++] = root;
        stack[top++]   = root;
        mark[root]     = top;
        depth[root]    = top;
        edge[root]     = _edge_index[root];

        // depth first, each node's edges in turn
        while (calls > 0u)
        {
            const uint32_t node = frame[calls - 1u];

            // the node's next edge
            if (edge[node] < _edge_index[node + 1u])
            {
                const uint32_t next = _edges[edge[node]++];

                // a node not yet reached is entered
                if (mark[next] == 0u)
                {
                    frame[calls++] = next;
                    stack[top++]   = next;
                    mark[next]     = top;
                    depth[next]    = top;
                    edge[next]     = _edge_index[next];

                    continue;
                }

                mark[node] = (mark[next] < mark[node]) ? mark[next]
                                                       : mark[node];
                (void)d_parsegen_termset_unite(&_sets[node],
                                               &_sets[next]);

                continue;
            }

            // every edge is done: close the node, and report to its caller
            if (mark[node] == depth[node])
            {
                d_internal_digraph_close(_sets,
                                         mark,
                                         stack,
                                         &top,
                                         node);
            }

            calls--;

            // back in the caller: its depth lowers to the callee's, and it
            // takes the callee's set
            if (calls > 0u)
            {
                const uint32_t caller = frame[calls - 1u];

                mark[caller] = (mark[node] < mark[caller]) ? mark[node]
                                                           : mark[caller];
                (void)d_parsegen_termset_unite(&_sets[caller],
                                               &_sets[node]);
            }
        }
    }

    return 0;
}

/*
d_parsegen_lr_internal_csr
  A counting sort: the pairs are counted per node, the counts summed into each
node's first edge, and each target put at its node's next free place. A node's
entry of the index is the place while the targets go in, and is then its first
edge's again, once every entry has moved up by one.
*/
int
d_parsegen_lr_internal_csr(
    struct dj_parsegen_lr_build*     _build,
    const struct dj_parsegen_lr_vec* _pairs,
    uint32_t                         _nodes,
    uint32_t**                       _index,
    uint32_t**                       _edges
)
{
    const uint64_t* const pairs = (const uint64_t*)_pairs->data;
    uint32_t* const       index = (uint32_t*)d_parsegen_lr_internal_alloc(
                                      _build,
                                      _nodes + 2u,
                                      4u);
    uint32_t* const       edges = (uint32_t*)d_parsegen_lr_internal_alloc(
                                      _build,
                                      _pairs->count,
                                      4u);

    if ( (!index) ||
         (!edges) )
    {
        return -1;
    }

    // the pairs counted per node, two entries on
    for (uint32_t at = 0u; at < _pairs->count; at++)
    {
        index[(uint32_t)(pairs[at] >> 32) + 2u]++;
    }

    // the counts turned into each node's first edge, one entry on
    for (uint32_t node = 0u; node < _nodes; node++)
    {
        index[node + 2u] += index[node + 1u];
    }

    // each target in its node's next place, which ends as the next node's first
    for (uint32_t at = 0u; at < _pairs->count; at++)
    {
        edges[index[(uint32_t)(pairs[at] >> 32) + 1u]++] = (uint32_t)pairs[at];
    }

    *_index = index;
    *_edges = edges;

    return 0;
}

/**
 * @brief Each goto's direct reads - the terminals its target shifts, and $end
 *        where its target accepts - and the reads relation through nullable
 *        nonterminals.
 *
 * @param[in,out] _build      the generation.
 * @param[in]     _automaton  the automaton.
 * @param[out]    _lalr       receives `read`, holding the direct reads.
 * @param[out]    _pairs      receives the reads relation's pairs.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_internal_reads(
    struct dj_parsegen_lr_build*           _build,
    const struct dj_parsegen_lr_automaton* _automaton,
    struct dj_parsegen_lr_lalr*            _lalr,
    struct dj_parsegen_lr_vec*             _pairs
)
{
    const struct dj_parsegen_lr_grammar* const g       = &_build->g;
    const uint32_t* const                      index   =
        (const uint32_t*)_automaton->trans_index.data;
    const uint32_t* const                      symbols =
        (const uint32_t*)_automaton->trans_symbol.data;
    const uint32_t* const                      targets =
        (const uint32_t*)_automaton->trans_target.data;

    // each goto's directly read terminals
    for (uint32_t go = 0u; go < _automaton->gotos; go++)
    {
        const uint32_t to = targets[_automaton->goto_trans[go]];

        if (d_parsegen_termset_alloc(&_lalr->read[go],
                                     _build->scratch,
                                     g->terminals) != 0)
        {
            return -1;
        }

        // a goto into an accepting state reads the end of input
        for (uint32_t k = 0u; k < g->start_count; k++)
        {
            if (_automaton->accept_state[k] == to)
            {
                (void)d_parsegen_termset_add(&_lalr->read[go],
                                             D_PARSEGEN_LR_END);
            }
        }

        // each transition out of the goto's target
        for (uint32_t at = index[to]; at < index[to + 1u]; at++)
        {
            // a terminal is read directly
            if (symbols[at] < g->terminals)
            {
                (void)d_parsegen_termset_add(&_lalr->read[go],
                                             symbols[at]);

                continue;
            }

            // a nullable nonterminal makes the goto read what its goto reads
            if ((g->flags[symbols[at]] & D_PARSEGEN_SYMBOL_NULLABLE) == 0u)
            {
                continue;
            }

            uint64_t* pair = (uint64_t*)d_parsegen_lr_internal_vec_push(_build,
                                                                        _pairs);

            if (!pair)
            {
                return -1;
            }

            *pair = ((uint64_t)go << 32) |
                    (uint64_t)_automaton->trans_goto[at];
        }
    }

    return 0;
}

/**
 * @brief Walks each production of a goto's nonterminal from the goto's state,
 *        recording the lookback of every (state, item) it passes and the
 *        includes relation where the rest after a nonterminal is nullable.
 *
 * @param[in,out] _build      the generation.
 * @param[in]     _automaton  the automaton.
 * @param[in]     _go         the goto.
 * @param[out]    _lookback   receives lookback entries.
 * @param[out]    _includes   receives includes pairs.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_internal_walk(
    struct dj_parsegen_lr_build*           _build,
    const struct dj_parsegen_lr_automaton* _automaton,
    uint32_t                               _go,
    struct dj_parsegen_lr_vec*             _lookback,
    struct dj_parsegen_lr_vec*             _includes
)
{
    const struct dj_parsegen_lr_grammar* const g       = &_build->g;
    const uint32_t* const                      symbols =
        (const uint32_t*)_automaton->trans_symbol.data;
    const uint32_t                             lhs     =
        symbols[_automaton->goto_trans[_go]];

    // each production of the goto's nonterminal, walked from the goto's state
    for (uint32_t p = g->first_production[lhs - g->terminals];
         p < g->first_production[lhs - g->terminals + 1u];
         p++)
    {
        uint32_t state = _automaton->goto_state[_go];

        // each item along the walk, its dot moving through the right side
        for (uint32_t at = g->rhs_index[p]; ; at++)
        {
            const uint32_t item = g->item_base[p] + (at - g->rhs_index[p]);
            struct dj_parsegen_lr_lookback* const back =
                (struct dj_parsegen_lr_lookback*)
                d_parsegen_lr_internal_vec_push(_build,
                                                _lookback);

            if ( (!back) ||
                 (state == D_PARSEGEN_LR_NONE) )
            {
                return -1;
            }

            back->state      = state;
            back->item       = item;
            back->goto_index = _go;

            // the walk ends at the complete item
            if (at >= g->rhs_index[p + 1u])
            {
                break;
            }

            const uint32_t symbol = g->rhs[at];
            const uint32_t next   =
                d_parsegen_lr_internal_transition(_automaton,
                                                  state,
                                                  symbol);

            // (state, symbol) includes the goto when the rest is nullable
            if ( (symbol >= g->terminals) &&
                 (g->item_rest_nullable[item + 1u]) )
            {
                uint64_t* const pair = (uint64_t*)
                    d_parsegen_lr_internal_vec_push(_build,
                                                    _includes);
                const uint32_t  go   =
                    d_parsegen_lr_internal_goto_of(_automaton,
                                                   state,
                                                   symbol);

                if ( (!pair) ||
                     (go == D_PARSEGEN_LR_NONE) )
                {
                    return -1;
                }

                *pair = ((uint64_t)go << 32) | (uint64_t)_go;
            }

            state = next;
        }
    }

    return 0;
}

/**
 * @brief One pass of lookback's order: the entries put in the order of their
 *        states or of their items, equals staying as they stand.
 *
 * @param[in]  _from      the entries.
 * @param[out] _to        receives them, in order.
 * @param[in]  _count     how many.
 * @param[in]  _by_state  nonzero to order by state, 0 by item.
 * @param[out] _place     scratch: one entry for each value there can be, and
 *                        one more.
 * @param[in]  _values    how many values there can be.
 */
static void
d_internal_lookback_pass(
    const struct dj_parsegen_lr_lookback* _from,
    struct dj_parsegen_lr_lookback*       _to,
    uint32_t                              _count,
    int                                   _by_state,
    uint32_t*                             _place,
    uint32_t                              _values
)
{
    memset(_place,
           0,
           ((size_t)_values + 1u) * sizeof(uint32_t));

    // the entries counted per value, one place on
    for (uint32_t at = 0u; at < _count; at++)
    {
        _place[((_by_state) ? _from[at].state : _from[at].item) + 1u]++;
    }

    // the counts turned into each value's first place
    for (uint32_t value = 0u; value < _values; value++)
    {
        _place[value + 1u] += _place[value];
    }

    // each entry in its value's next place
    for (uint32_t at = 0u; at < _count; at++)
    {
        _to[_place[(_by_state) ? _from[at].state : _from[at].item]++] =
            _from[at];
    }

    return;
}

/*
d_parsegen_lr_internal_lookback_sort
  Two counting passes, by item and then by state: the second leaves the items of
each state as the first ordered them, and the entries are back in their own
array after the second.
*/
int
d_parsegen_lr_internal_lookback_sort(
    struct dj_parsegen_lr_build*     _build,
    const struct dj_parsegen_lr_vec* _lookback,
    uint32_t                         _states
)
{
    struct dj_parsegen_lr_lookback* const own    =
        (struct dj_parsegen_lr_lookback*)_lookback->data;
    const uint32_t                        items  = _build->g.items;
    const uint32_t                        values = (_states > items) ? _states
                                                                     : items;

#if (D_INTERNAL_ARENA_MARKS == 1)
    const struct dj_arena_mark mark = d_arena_mark_get(_build->scratch);
#endif  // D_INTERNAL_ARENA_MARKS

    struct dj_parsegen_lr_lookback* const other =
        (struct dj_parsegen_lr_lookback*)d_parsegen_lr_internal_alloc(
            _build,
            _lookback->count,
            (uint32_t)sizeof(struct dj_parsegen_lr_lookback));
    uint32_t* const                       place =
        (uint32_t*)d_parsegen_lr_internal_alloc(_build,
                                                values + 1u,
                                                4u);

    if ( (!other) ||
         (!place) )
    {
        return -1;
    }

    d_internal_lookback_pass(own,
                             other,
                             _lookback->count,
                             0,
                             place,
                             items);
    d_internal_lookback_pass(other,
                             own,
                             _lookback->count,
                             1,
                             place,
                             _states);

#if (D_INTERNAL_ARENA_MARKS == 1)
    (void)d_arena_rewind(_build->scratch,
                         mark);
#endif  // D_INTERNAL_ARENA_MARKS

    return 0;
}

/*
d_parsegen_lr_internal_lalr
  Read starts from each goto's direct reads and is closed over the reads
relation; Follow starts from Read and is closed over includes; both closures are
the digraph. The lookback pairs are gathered goto by goto, then put in the
order of their states and items.
*/
int
d_parsegen_lr_internal_lalr(
    struct dj_parsegen_lr_build*           _build,
    const struct dj_parsegen_lr_automaton* _automaton,
    struct dj_parsegen_lr_lalr*            _lalr
)
{
    struct dj_parsegen_lr_vec reads    = {0};
    struct dj_parsegen_lr_vec includes = {0};
    struct dj_parsegen_lr_vec lookback = {0};
    uint32_t*                 index    = NULL;
    uint32_t*                 edges    = NULL;
    const uint32_t            gotos    = _automaton->gotos;

    memset(_lalr,
           0,
           sizeof(*_lalr));

    _lalr->read   = (struct dj_parsegen_termset*)d_parsegen_lr_internal_alloc(
                        _build,
                        gotos,
                        (uint32_t)sizeof(struct dj_parsegen_termset));
    _lalr->follow = (struct dj_parsegen_termset*)d_parsegen_lr_internal_alloc(
                        _build,
                        gotos,
                        (uint32_t)sizeof(struct dj_parsegen_termset));

    if ( (!_lalr->read)                             ||
         (!_lalr->follow)                           ||
         (d_parsegen_lr_internal_vec_init(_build,
                                          &reads,
                                          8u,
                                          256u))    ||
         (d_parsegen_lr_internal_vec_init(_build,
                                          &includes,
                                          8u,
                                          256u))    ||
         (d_parsegen_lr_internal_vec_init(
              _build,
              &lookback,
              (uint32_t)sizeof(struct dj_parsegen_lr_lookback),
              1024u))                               ||
         (d_internal_reads(_build,
                           _automaton,
                           _lalr,
                           &reads) != 0)            ||
         (d_parsegen_lr_internal_csr(_build,
                                     &reads,
                                     gotos,
                                     &index,
                                     &edges) != 0)  ||
         (d_parsegen_lr_internal_digraph(_build,
                                         gotos,
                                         index,
                                         edges,
                                         _lalr->read) != 0) )
    {
        return -1;
    }

    // each goto's FOLLOW starts as what it reads
    for (uint32_t go = 0u; go < gotos; go++)
    {
        if ( (d_parsegen_termset_alloc(&_lalr->follow[go],
                                       _build->scratch,
                                       _build->g.terminals) != 0) ||
             (d_internal_walk(_build,
                              _automaton,
                              go,
                              &lookback,
                              &includes) != 0)        )
        {
            return -1;
        }

        (void)d_parsegen_termset_copy(&_lalr->follow[go],
                                      &_lalr->read[go]);
    }

    if ( (d_parsegen_lr_internal_csr(_build,
                                     &includes,
                                     gotos,
                                     &index,
                                     &edges) != 0) ||
         (d_parsegen_lr_internal_digraph(_build,
                                         gotos,
                                         index,
                                         edges,
                                         _lalr->follow) != 0)           )
    {
        return -1;
    }

    if (d_parsegen_lr_internal_lookback_sort(_build,
                                             &lookback,
                                             _automaton->states) != 0)
    {
        return -1;
    }

    _lalr->lookback       = (struct dj_parsegen_lr_lookback*)lookback.data;
    _lalr->lookback_count = lookback.count;

    return 0;
}

/**
 * @brief Where an item's run of lookback entries in a state begins, by
 *        bisection: the first entry not before them.
 *
 * @param[in] _lalr   the lookaheads, their lookback sorted.
 * @param[in] _state  the state.
 * @param[in] _item   the item.
 * @return the entry's index.
 */
static uint32_t
d_internal_lookback_first(
    const struct dj_parsegen_lr_lalr* _lalr,
    uint32_t                          _state,
    uint32_t                          _item
)
{
    uint32_t low  = 0u;
    uint32_t high = _lalr->lookback_count;

    // binary search for the first lookback entry of the state
    while (low < high)
    {
        const uint32_t mid = low + ((high - low) / 2u);
        const struct dj_parsegen_lr_lookback* const at = &_lalr->lookback[mid];

        if ( (at->state < _state) ||
             ( (at->state == _state) &&
               (at->item < _item) ) )
        {
            low = mid + 1u;
        }
        else
        {
            high = mid;
        }
    }

    return low;
}

/*
d_parsegen_lr_internal_lookahead
  Bisects the sorted lookback relation to the state and item's first pair
(d_internal_lookback_first), then unites the Follow set of each goto in their
run.
*/
int
d_parsegen_lr_internal_lookahead(
    const struct dj_parsegen_lr_lalr* _lalr,
    uint32_t                          _state,
    uint32_t                          _item,
    struct dj_parsegen_termset*       _out
)
{
    const uint32_t first = d_internal_lookback_first(_lalr,
                                                     _state,
                                                     _item);
    uint32_t       low   = first;

    d_parsegen_termset_clear(_out);

    // each entry of the state with the item unites its goto's FOLLOW
    for (;
         ( (low < _lalr->lookback_count)           &&
           (_lalr->lookback[low].state == _state)  &&
           (_lalr->lookback[low].item == _item) );
         low++)
    {
        (void)d_parsegen_termset_unite(
            _out,
            &_lalr->follow[_lalr->lookback[low].goto_index]);
    }

    return (low > first) ? 1 : 0;
}

/*
d_parsegen_lr_internal_lookahead_has
  As d_parsegen_lr_internal_lookahead, each goto's Follow set asked for the
terminal and none united.
*/
int
d_parsegen_lr_internal_lookahead_has(
    const struct dj_parsegen_lr_lalr* _lalr,
    uint32_t                          _state,
    uint32_t                          _item,
    uint32_t                          _token
)
{
    // each entry of the state with the item, until one's goto has it
    for (uint32_t at = d_internal_lookback_first(_lalr,
                                                 _state,
                                                 _item);
         ( (at < _lalr->lookback_count)           &&
           (_lalr->lookback[at].state == _state)  &&
           (_lalr->lookback[at].item == _item) );
         at++)
    {
        if (d_parsegen_termset_test(
                &_lalr->follow[_lalr->lookback[at].goto_index],
                _token))
        {
            return 1;
        }
    }

    return 0;
}
