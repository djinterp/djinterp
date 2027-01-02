/*******************************************************************************
* djinterp [parsegen]                                              lr_internal.h
*
* What the LR generator's sources share, and nothing else includes.
*   THE CANONICAL GRAMMAR. The generator never works on the lowered grammar's
* nodes: it reads them once into arrays - terminals then nonterminals, each
* numbered by name; productions sorted by left-hand side, then right-hand
* side, then handle, with $accept's first in start order - so everything
* built from them is numbered the same way however the grammar was
* assembled.
*
*   THE AUTOMATON. States are kernels of items and sorted transitions, both in
* CSR arrays that grow in state order, since a state's transitions are found
* when it is processed and states are processed in the order they are made.
* The same shape holds the LR(0) automaton and IELR's split one, so the
* lookahead computation is written once for both.
*
*   EVERY ARRAY COMES FROM THE SCRATCH ARENA. A growing array is reallocated
* in the arena and copied; the old block is the arena's to reclaim when the
* caller resets it. That doubles the peak at most, and is what lets the
* arena's cap be the generator's byte cap.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/parsegen/c/lr_internal.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2027.01.01
*******************************************************************************/

#ifndef DJINTERP_C_PARSEGEN_LR_INTERNAL_H
#define DJINTERP_C_PARSEGEN_LR_INTERNAL_H 1

// djinterp
#include "../../../../../inc/djinterp/c/memory/arena.h"  // d_arena_allocate, which every table is drawn from
#include "../../../../../inc/djinterp/modules/parsegen/c/lr.h"  // the tables,
                                                                // the options


// dj_parsegen_lr_vec
//   struct: a growing array drawn from an arena.
struct dj_parsegen_lr_vec
{
    void*    data;
    uint32_t count;
    uint32_t capacity;
    uint32_t stride;
    uint32_t reserved;
};

// dj_parsegen_lr_grammar
//   struct: the canonical grammar (see the banner). Symbols below
// `terminals` are terminals; `accept` is $accept, the first nonterminal.
// Items are numbered production by production: item_base[p] + dot.
struct dj_parsegen_lr_grammar
{
    uint32_t                    terminals;
    uint32_t                    symbols;
    uint32_t                    productions;
    uint32_t                    items;
    uint32_t                    accept;
    uint32_t                    start_count;
    uint32_t                    names_size;
    char*                       names;
    uint32_t*                   name;
    uint8_t*                    flags;
    uint32_t*                   lhs;
    uint32_t*                   rhs_index;
    uint32_t*                   rhs;
    uint32_t*                   handle;
    int32_t*                    priority;
    uint32_t*                   offset;
    uint32_t*                   length;
    uint32_t*                   source;
    uint32_t*                   item_base;
    uint32_t*                   item_production;
    uint8_t*                    item_rest_nullable;
    uint32_t*                   first_production;
    struct dj_parsegen_termset* first;
    uint32_t*                   start_symbol;
    uint16_t*                   bytemap;
    uint64_t                    hash;
};

// dj_parsegen_lr_automaton
//   struct: states, as kernels and sorted transitions. `core` is the LR(0)
// state a split state was made from (itself in the LR(0) automaton); gotos
// are the transitions on nonterminals, numbered in state then symbol order.
struct dj_parsegen_lr_automaton
{
    uint32_t                  states;
    struct dj_parsegen_lr_vec kernel_index;
    struct dj_parsegen_lr_vec kernel;
    struct dj_parsegen_lr_vec trans_index;
    struct dj_parsegen_lr_vec trans_symbol;
    struct dj_parsegen_lr_vec trans_target;
    uint32_t*                 core;
    uint32_t*                 accessing;
    uint32_t*                 pred_index;
    uint32_t*                 pred;
    uint32_t*                 start_state;
    uint32_t*                 accept_state;
    uint32_t                  gotos;
    uint32_t*                 goto_trans;
    uint32_t*                 goto_state;
    uint32_t*                 trans_goto;
};

// dj_parsegen_lr_lookback
//   struct: one (state, item) whose lookahead takes in a goto's FOLLOW set.
struct dj_parsegen_lr_lookback
{
    uint32_t state;
    uint32_t item;
    uint32_t goto_index;
};

// dj_parsegen_lr_lalr
//   struct: DeRemer and Pennello's results over one automaton: Read and
// Follow per goto, and the lookback relation sorted by state then item.
struct dj_parsegen_lr_lalr
{
    struct dj_parsegen_termset*     read;
    struct dj_parsegen_termset*     follow;
    struct dj_parsegen_lr_lookback* lookback;
    uint32_t                        lookback_count;
};

// dj_parsegen_lr_build
//   struct: one generation's working state.
struct dj_parsegen_lr_build
{
    const struct dj_parsegen_grammar*    grammar;
    const struct dj_parsegen_lr_options* options;
    struct dj_arena*                     arena;
    struct dj_arena*                     scratch;
    struct dj_parse_diag_sink*           diag;
    uint32_t                             max_states;
    uint32_t                             max_items;
    uint32_t                             max_annotations;
    uint32_t                             items_seen;
    uint32_t*                            stamp;
    uint32_t                             generation;
    struct dj_parsegen_lr_vec            closure;
    struct dj_parsegen_lr_grammar        g;
};

// vec
/**
 * @brief Appends a zeroed entry to a growing array, doubling it when full.
 *
 * @param[in,out] _build  the generation.
 * @param[in,out] _vec    the array.
 * @return The new entry, or NULL when the arena refused.
 */
void*
d_parsegen_lr_internal_vec_push(
    struct dj_parsegen_lr_build* _build,
    struct dj_parsegen_lr_vec*   _vec
);

/**
 * @brief Starts an empty growing array.
 *
 * @param[in,out] _build     the generation.
 * @param[in,out] _vec       the array.
 * @param[in]     _stride    the size of one entry.
 * @param[in]     _capacity  the entries to reserve.
 * @return 0 on success; -1 when the arena refused.
 */
int
d_parsegen_lr_internal_vec_init(
    struct dj_parsegen_lr_build* _build,
    struct dj_parsegen_lr_vec*   _vec,
    uint32_t                     _stride,
    uint32_t                     _capacity
);

/**
 * @brief Zeroed storage for an array, from the scratch arena.
 *
 * @param[in,out] _build   the generation.
 * @param[in]     _count   the entries; 0 still allocates one.
 * @param[in]     _stride  the size of one.
 * @return The storage, or NULL when the arena refused - reported, as a refused
 *         allocation is how the byte cap is reached.
 */
void*
d_parsegen_lr_internal_alloc(
    struct dj_parsegen_lr_build* _build,
    uint32_t                     _count,
    uint32_t                     _stride
);

/**
 * @brief Reports a generation failure under the family's domain.
 *
 * @param[in,out] _build    the generation.
 * @param[in]     _code     a dj_parsegen_family_diag code.
 * @param[in]     _message  the text.
 * @return -1, always.
 */
int
d_parsegen_lr_internal_fail(
    struct dj_parsegen_lr_build* _build,
    int                          _code,
    const char*                  _message
);

// the canonical grammar
/**
 * @brief Reads a lowered grammar into the canonical grammar (lr_internal.h).
 *
 * @param[in,out] _build  the generation; its grammar must be lowered.
 * @return 0 on success; -1 otherwise, reported.
 */
int
d_parsegen_lr_internal_grammar(
    struct dj_parsegen_lr_build* _build
);

// the automaton
/**
 * @brief The symbol after an item's dot.
 *
 * @param[in] _g     the canonical grammar.
 * @param[in] _item  the item.
 * @return The symbol, or D_PARSEGEN_LR_NONE when the dot is at the end.
 */
uint32_t
d_parsegen_lr_internal_next(
    const struct dj_parsegen_lr_grammar* _g,
    uint32_t                             _item
);

/**
 * @brief The closure of a state's kernel, into the generation's closure array:
 *        the kernel items first, then every item they lead to.
 *
 * @param[in,out] _build      the generation.
 * @param[in]     _automaton  the automaton.
 * @param[in]     _state      the state.
 * @return 0 on success; -1 when the arena refused or the item cap was reached,
 *         reported.
 */
int
d_parsegen_lr_internal_closure(
    struct dj_parsegen_lr_build*           _build,
    const struct dj_parsegen_lr_automaton* _automaton,
    uint32_t                               _state
);

/**
 * @brief Builds the LR(0) automaton: one initial state per start, then every
 *        state reachable from them, processed and numbered in the order they
 *        are made.
 *
 * @param[in,out] _build      the generation; its canonical grammar is built.
 * @param[out]    _automaton  receives the automaton, finished.
 * @return 0 on success; -1 on failure, reported.
 */
int
d_parsegen_lr_internal_lr0(
    struct dj_parsegen_lr_build*     _build,
    struct dj_parsegen_lr_automaton* _automaton
);

/**
 * @brief Derives what an automaton's states and transitions imply: each state's
 *        accessing symbol and predecessors, the accept states, and the gotos.
 *
 * @param[in,out] _build      the generation.
 * @param[in,out] _automaton  the automaton; its states, kernels, transitions,
 *                            start states and cores are set.
 * @return 0 on success; -1 when the arena refused.
 */
int
d_parsegen_lr_internal_finish(
    struct dj_parsegen_lr_build*     _build,
    struct dj_parsegen_lr_automaton* _automaton
);

/**
 * @brief The state a state goes to on a symbol.
 *
 * @param[in] _automaton  the automaton.
 * @param[in] _state      the state.
 * @param[in] _symbol     the symbol.
 * @return The target, or D_PARSEGEN_LR_NONE when there is no transition.
 */
uint32_t
d_parsegen_lr_internal_transition(
    const struct dj_parsegen_lr_automaton* _automaton,
    uint32_t                               _state,
    uint32_t                               _symbol
);

/**
 * @brief The goto a state has on a nonterminal.
 *
 * @param[in] _automaton  the automaton, finished.
 * @param[in] _state      the state.
 * @param[in] _symbol     the nonterminal.
 * @return The goto's index, or D_PARSEGEN_LR_NONE when there is none.
 */
uint32_t
d_parsegen_lr_internal_goto_of(
    const struct dj_parsegen_lr_automaton* _automaton,
    uint32_t                               _state,
    uint32_t                               _symbol
);

/**
 * @brief Where an item is in a state's kernel.
 *
 * @param[in] _automaton  the automaton.
 * @param[in] _state      the state.
 * @param[in] _item       the item.
 * @return Its index within the kernel, or D_PARSEGEN_LR_NONE when it is not a
 *         kernel item of the state.
 */
uint32_t
d_parsegen_lr_internal_kernel_find(
    const struct dj_parsegen_lr_automaton* _automaton,
    uint32_t                               _state,
    uint32_t                               _item
);

/**
 * @brief Turns a list of (from, to) pairs into CSR form over a node count, each
 *        node's targets in the order its pairs stand in.
 *
 * @note Pairs made target by target come out as sorting them whole would leave
 *       them: by node, then by target.
 *
 * @param[in,out] _build  the generation.
 * @param[in]     _pairs  the pairs, packed from << 32 | to, each `from` below
 *                        _nodes.
 * @param[in]     _nodes  how many nodes.
 * @param[out]    _index  receives the index, _nodes + 1 entries.
 * @param[out]    _edges  receives the targets.
 * @return 0 on success; -1 when the arena refused.
 */
int
d_parsegen_lr_internal_csr(
    struct dj_parsegen_lr_build*     _build,
    const struct dj_parsegen_lr_vec* _pairs,
    uint32_t                         _nodes,
    uint32_t**                       _index,
    uint32_t**                       _edges
);

/**
 * @brief Orders lookback entries by state, then by item, equals staying as they
 *        stand: entries made goto by goto end ordered by state, item and goto.
 *
 * @param[in,out] _build     the generation; what the order takes of its scratch
 *                           is given back where the arena has marks.
 * @param[in,out] _lookback  the entries, each state below _states and each item
 *                           below the grammar's item count.
 * @param[in]     _states    how many states the automaton has.
 * @return 0 on success; -1 when the arena refused.
 */
int
d_parsegen_lr_internal_lookback_sort(
    struct dj_parsegen_lr_build*     _build,
    const struct dj_parsegen_lr_vec* _lookback,
    uint32_t                         _states
);

/**
 * @brief DeRemer and Pennello's digraph: makes each node's set the union of its
 *        own and every set reachable from it.
 *
 * @param[in,out] _build       the generation.
 * @param[in]     _nodes       how many nodes.
 * @param[in]     _edge_index  CSR index of the relation, _nodes + 1 entries.
 * @param[in]     _edges       the relation's targets.
 * @param[in,out] _sets        one set per node, in and out.
 * @return 0 on success; -1 when the arena refused.
 */
int
d_parsegen_lr_internal_digraph(
    struct dj_parsegen_lr_build* _build,
    uint32_t                     _nodes,
    const uint32_t*              _edge_index,
    const uint32_t*              _edges,
    struct dj_parsegen_termset*  _sets
);

/**
 * @brief Each nonterminal's FOLLOW set over the canonical grammar: the
 *        terminals that can come straight after it in a sentential form, the
 *        end among them for every start.
 *
 * @note SLR(1) reduces on these.
 *
 * @param[in,out] _build   the generation; its canonical grammar is built.
 * @param[out]    _follow  receives one set per nonterminal, indexed by symbol
 *                         less the terminal count, from the scratch arena.
 * @return 0 on success; -1 when the arena refused, reported.
 */
int
d_parsegen_lr_internal_follow(
    struct dj_parsegen_lr_build* _build,
    struct dj_parsegen_termset** _follow
);

/**
 * @brief DeRemer and Pennello's LALR(1) lookaheads over an automaton: Read
 *        through the reads relation, Follow through the includes relation, and
 *        the lookback relation sorted for d_parsegen_lr_internal_lookahead.
 *
 * @param[in,out] _build      the generation.
 * @param[in]     _automaton  the automaton, finished.
 * @param[out]    _lalr       receives the results.
 * @return 0 on success; -1 on failure, reported.
 */
int
d_parsegen_lr_internal_lalr(
    struct dj_parsegen_lr_build*           _build,
    const struct dj_parsegen_lr_automaton* _automaton,
    struct dj_parsegen_lr_lalr*            _lalr
);

/**
 * @brief An item's LALR(1) lookahead in a state: the union of the Follow sets
 *        of the gotos it looks back to.
 *
 * @param[in]  _lalr   the lookaheads.
 * @param[in]  _state  the state.
 * @param[in]  _item   the item.
 * @param[out] _out    receives the set, which is cleared first.
 * @return 1 if the item is reached in the state by any walk; 0 otherwise.
 */
int
d_parsegen_lr_internal_lookahead(
    const struct dj_parsegen_lr_lalr* _lalr,
    uint32_t                          _state,
    uint32_t                          _item,
    struct dj_parsegen_termset*       _out
);

/**
 * @brief Whether a terminal is in an item's LALR(1) lookahead in a state
 *        (d_parsegen_lr_internal_lookahead), without making the set.
 *
 * @param[in] _lalr   the lookaheads.
 * @param[in] _state  the state.
 * @param[in] _item   the item.
 * @param[in] _token  the terminal.
 * @return 1 if it is; 0 otherwise.
 */
int
d_parsegen_lr_internal_lookahead_has(
    const struct dj_parsegen_lr_lalr* _lalr,
    uint32_t                          _state,
    uint32_t                          _item,
    uint32_t                          _token
);

// review
/**
 * @brief A production's canonical text, `lhs = s1 s2 ...` or `lhs = ()`: what a
 *        declared conflict names it by, and what the BNF rendering writes.
 *
 * @param[in]  _tables      the tables.
 * @param[in]  _production  the production.
 * @param[out] _out         the buffer.
 * @param[in]  _size        its size.
 * @return The characters the text needs, terminator excluded.
 */
size_t
d_parsegen_lr_internal_production_text(
    const struct dj_parsegen_tables* _tables,
    uint32_t                         _production,
    char*                            _out,
    size_t                           _size
);

// IELR(1)
/**
 * @brief IELR(1): splits the LR(0) automaton where its LALR(1) lookaheads would
 *        merge contexts that select different actions on a conflict's terminal.
 *
 * @param[in,out] _build  the generation.
 * @param[in]     _lr0    the LR(0) automaton, finished.
 * @param[in]     _lalr   its LALR(1) lookaheads.
 * @param[out]    _split  receives the split automaton, finished.
 * @return 0 on success; -1 on failure, reported.
 */
int
d_parsegen_lr_internal_ielr(
    struct dj_parsegen_lr_build*           _build,
    const struct dj_parsegen_lr_automaton* _lr0,
    const struct dj_parsegen_lr_lalr*      _lalr,
    struct dj_parsegen_lr_automaton*       _split
);


#endif  // DJINTERP_C_PARSEGEN_LR_INTERNAL_H
