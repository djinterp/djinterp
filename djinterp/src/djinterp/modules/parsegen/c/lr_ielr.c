/*******************************************************************************
* djinterp [parsegen]                                                  lr_ielr.c
*
*   IELR(1) (Denny and Malloy; Bison's lr.type ielr), over the LR(0)
* automaton and its LALR(1) lookaheads.
*   PHASE 1. For each goto (p, A): the terminals that always follow it,
* whatever p's kernel lookaheads are, and the kernel items of p whose
* lookaheads flow into its FOLLOW set - each closed over the gotos of p that
* A begins with a nullable rest.
*   PHASE 2. Every LALR(1) inadequacy - a state with two actions on one
* terminal - is annotated with its contributions: the shift, always, and each
* reduction, by the kernel items whose lookaheads containing the terminal
* would make it. Annotations travel to predecessor states, re-expressed over
* each predecessor's kernel items, for as long as the contributions there
* still depend on its lookaheads.
*   PHASE 3. The LR(0) construction runs again with lookaheads on kernel
* items. A state reached with lookaheads under which some annotation's
* contributions are active differently from an existing state of the same
* core is a new state; otherwise the two merge. The actions a conflict's
* terminal selects are then canonical LR(1)'s, so no merge makes a conflict
* canonical LR(1) does not have.
*   PHASE 4. The split automaton is numbered in the order a breadth-first walk
* meets it, and its lookaheads are LALR(1)'s over it (lr_automaton.c).
*   One departure, for a generalized parser: an annotation compares the SET of
* active contributions rather than a dominant one, since no conflict is
* resolved here; every action is kept, and split states keep each conflict to
* the contexts that have it.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/parsegen/c/lr_ielr.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2027.01.01
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/parsegen/c/lr.h"  // corresponding header
// std
#include <string.h>  // memcmp, memset
// djinterp
#include "./lr_internal.h"                             // the generator's state
#include "../../../../../inc/djinterp/c/util/dhash.h"  // d_hash_fnv1a64_fold


// D_INTERNAL_IELR_BUCKETS
//   macro: how many buckets find an annotation its state already has; a power
// of two. A grammar of 2,900 LR(0) states has some hundred thousand.
#define D_INTERNAL_IELR_BUCKETS     65536u

// dj_parsegen_internal_ielr_contribution
//   struct: one action's contribution to an inadequacy: always, or whenever
// one of `items` (kernel items of the annotated state) has the token.
struct dj_parsegen_internal_ielr_contribution
{
    uint32_t                   always;
    uint32_t                   reserved;
    struct dj_parsegen_termset items;
};

// dj_parsegen_internal_ielr_annotation
//   struct: one inadequacy, as seen from one state; `chain` is the next in its
// bucket, by its state and what it says.
struct dj_parsegen_internal_ielr_annotation
{
    uint32_t                                       token;
    uint32_t                                       count;
    struct dj_parsegen_internal_ielr_contribution* list;
    struct dj_parsegen_internal_ielr_annotation*   next;
    struct dj_parsegen_internal_ielr_annotation*   chain;
    uint64_t                                       hash;
    uint32_t                                       state;
    uint32_t                                       reserved;
};

// dj_parsegen_internal_ielr_test
//   struct: one item an action may depend on: the action holds, its bit set,
// where the item's lookahead has the token.
struct dj_parsegen_internal_ielr_test
{
    uint32_t bit;
    uint32_t item;
    uint32_t token;
};

// dj_parsegen_internal_ielr_plan
//   struct: a core's annotations as its split reads them, once they are all
// made: a bit for each action that always holds, and the tests of the rest,
// one after the other.
struct dj_parsegen_internal_ielr_plan
{
    uint64_t*                              always;
    struct dj_parsegen_internal_ielr_test* tests;
    uint32_t                               count;
    uint32_t                               words;
};

// dj_parsegen_internal_ielr
//   struct: IELR's working state. `contributions` is how many actions a
// state's annotations name in all, `iso_holds` which of them hold in an
// isocore, a bit each, and `holds` the same of a candidate.
struct dj_parsegen_internal_ielr
{
    struct dj_parsegen_lr_build*                  build;
    const struct dj_parsegen_lr_automaton*        lr0;
    const struct dj_parsegen_lr_lalr*             lalr;
    struct dj_parsegen_termset*                   always;
    struct dj_parsegen_termset*                   fki;
    struct dj_parsegen_internal_ielr_annotation** head;
    struct dj_parsegen_internal_ielr_annotation** buckets;
    uint32_t*                                     annotations;
    uint32_t*                                     contributions;
    struct dj_parsegen_internal_ielr_plan*        plans;
    uint64_t*                                     holds;
    struct dj_parsegen_lr_vec                     iso_core;
    struct dj_parsegen_lr_vec                     iso_la;
    struct dj_parsegen_lr_vec                     iso_trans;
    struct dj_parsegen_lr_vec                     iso_next;
    struct dj_parsegen_lr_vec                     queue;
    struct dj_parsegen_lr_vec                     iso_queued;
    struct dj_parsegen_lr_vec                     iso_holds;
    uint32_t*                                     first_iso;
    int                                           capped;
};

/**
 * @brief How many kernel items a state has.
 *
 * @param[in] _automaton  the automaton.
 * @param[in] _state      the state.
 * @return The count.
 */
static uint32_t
d_internal_kernel_size(
    const struct dj_parsegen_lr_automaton* _automaton,
    uint32_t                               _state
)
{
    const uint32_t* const index =
        (const uint32_t*)_automaton->kernel_index.data;

    return index[_state + 1u] - index[_state];
}

/**
 * @brief A state's kernel item, by its index within the kernel.
 *
 * @param[in] _automaton  the automaton.
 * @param[in] _state      the state.
 * @param[in] _index      the index.
 * @return The item.
 */
static uint32_t
d_internal_kernel_item(
    const struct dj_parsegen_lr_automaton* _automaton,
    uint32_t                               _state,
    uint32_t                               _index
)
{
    const uint32_t* const kernel = (const uint32_t*)_automaton->kernel.data;
    const uint32_t* const index  =
        (const uint32_t*)_automaton->kernel_index.data;

    return kernel[index[_state] + _index];
}

/**
 * @brief Turns the internal includes into CSR form over the gotos: a counting
 *        sort, so the pairs of one goto stay in the order they were made.
 *
 * @param[in,out] _build  the generation.
 * @param[in]     _pairs  the pairs, packed from << 32 | to.
 * @param[in]     _gotos  how many gotos.
 * @param[out]    _index  receives the index, _gotos + 1 entries.
 * @param[out]    _edges  receives the targets.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_internal_edges_csr(
    struct dj_parsegen_lr_build*     _build,
    const struct dj_parsegen_lr_vec* _pairs,
    uint32_t                         _gotos,
    uint32_t**                       _index,
    uint32_t**                       _edges
)
{
    *_index = (uint32_t*)d_parsegen_lr_internal_alloc(_build,
                                                      _gotos + 1u,
                                                      4u);
    *_edges = (uint32_t*)d_parsegen_lr_internal_alloc(_build,
                                                      _pairs->count,
                                                      4u);

    if ( (!*_index) ||
         (!*_edges) )
    {
        return -1;
    }

    const uint64_t* const list = (const uint64_t*)_pairs->data;

    // the pairs counted per goto
    for (uint32_t at = 0u; at < _pairs->count; at++)
    {
        (*_index)[(uint32_t)(list[at] >> 32) + 1u]++;
    }

    // the counts turned into each goto's first edge
    for (uint32_t go = 0u; go < _gotos; go++)
    {
        (*_index)[go + 1u] += (*_index)[go];
    }

    uint32_t* const fill = (uint32_t*)d_parsegen_lr_internal_alloc(_build,
                                                                   _gotos,
                                                                   4u);

    if (!fill)
    {
        return -1;
    }

    // each pair into its goto's slots
    for (uint32_t at = 0u; at < _pairs->count; at++)
    {
        const uint32_t from = (uint32_t)(list[at] >> 32);

        (*_edges)[(*_index)[from] + fill[from]++] = (uint32_t)list[at];
    }

    return 0;
}

/**
 * @brief The gotos of each state that a goto internally includes: (p, A)
 *        includes (p, B) when B -> A g with g nullable - the include that stays
 *        in p.
 *
 * @param[in,out] _ielr   the working state.
 * @param[out]    _index  receives the CSR index over gotos.
 * @param[out]    _edges  receives the targets.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_internal_internal_edges(
    struct dj_parsegen_internal_ielr* _ielr,
    uint32_t**                        _index,
    uint32_t**                        _edges
)
{
    struct dj_parsegen_lr_build* const           build   = _ielr->build;
    const struct dj_parsegen_lr_grammar* const   g       = &build->g;
    const struct dj_parsegen_lr_automaton* const a       = _ielr->lr0;
    const uint32_t* const                        symbols =
        (const uint32_t*)a->trans_symbol.data;
    struct dj_parsegen_lr_vec                    pairs   = {0};

    if (d_parsegen_lr_internal_vec_init(build,
                                        &pairs,
                                        8u,
                                        256u) != 0)
    {
        return -1;
    }

    // each goto (p, B), and each production B -> A g of its nonterminal
    for (uint32_t to = 0u; to < a->gotos; to++)
    {
        const uint32_t p   = a->goto_state[to];
        const uint32_t lhs = symbols[a->goto_trans[to]];

        // each production of the goto's nonterminal
        for (uint32_t prod = g->first_production[lhs - g->terminals];
             prod < g->first_production[lhs - g->terminals + 1u];
             prod++)
        {
            const uint32_t item = g->item_base[prod];
            const uint32_t x    = d_parsegen_lr_internal_next(g,
                                                              item);

            // only a nonterminal first, with the rest nullable, includes
            if ( (x == D_PARSEGEN_LR_NONE)            ||
                 (x < g->terminals)                   ||
                 (!g->item_rest_nullable[item + 1u])  )
            {
                continue;
            }

            uint64_t* const pair = (uint64_t*)
                d_parsegen_lr_internal_vec_push(build,
                                                &pairs);
            const uint32_t  from = d_parsegen_lr_internal_goto_of(a,
                                                                  p,
                                                                  x);

            if ( (!pair) ||
                 (from == D_PARSEGEN_LR_NONE) )
            {
                return -1;
            }

            *pair = ((uint64_t)from << 32) | (uint64_t)to;
        }
    }

    return d_internal_edges_csr(build,
                                &pairs,
                                a->gotos,
                                _index,
                                _edges);
}

/**
 * @brief Computes each goto's always-follows and follow kernel items.
 *
 * @param[in,out] _ielr  the working state.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_internal_phase1(
    struct dj_parsegen_internal_ielr* _ielr
)
{
    struct dj_parsegen_lr_build* const           build   = _ielr->build;
    const struct dj_parsegen_lr_grammar* const   g       = &build->g;
    const struct dj_parsegen_lr_automaton* const a       = _ielr->lr0;
    const uint32_t* const                        symbols =
        (const uint32_t*)a->trans_symbol.data;
    uint32_t*                                    index   = NULL;
    uint32_t*                                    edges   = NULL;

    _ielr->always = (struct dj_parsegen_termset*)d_parsegen_lr_internal_alloc(
                        build,
                        a->gotos,
                        (uint32_t)sizeof(struct dj_parsegen_termset));
    _ielr->fki    = (struct dj_parsegen_termset*)d_parsegen_lr_internal_alloc(
                        build,
                        a->gotos,
                        (uint32_t)sizeof(struct dj_parsegen_termset));

    if ( (!_ielr->always) ||
         (!_ielr->fki)    )
    {
        return -1;
    }

    // per goto: what it always reads, and which kernel items it hands on
    for (uint32_t go = 0u; go < a->gotos; go++)
    {
        const uint32_t p    = a->goto_state[go];
        const uint32_t sym  = symbols[a->goto_trans[go]];
        const uint32_t size = d_internal_kernel_size(a,
                                                     p);

        if ( (d_parsegen_termset_alloc(&_ielr->always[go],
                                       build->scratch,
                                       g->terminals) != 0)             ||
             (d_parsegen_termset_alloc(&_ielr->fki[go],
                                       build->scratch,
                                       size) != 0)                     )
        {
            return -1;
        }

        (void)d_parsegen_termset_copy(&_ielr->always[go],
                                      &_ielr->lalr->read[go]);

        // a kernel item [B -> b . A g] with g nullable hands its lookahead on
        for (uint32_t k = 0u; k < size; k++)
        {
            const uint32_t item = d_internal_kernel_item(a,
                                                         p,
                                                         k);

            if ( (d_parsegen_lr_internal_next(g,
                                              item) == sym) &&
                 (g->item_rest_nullable[item + 1u])         )
            {
                (void)d_parsegen_termset_add(&_ielr->fki[go],
                                             k);
            }
        }
    }

    return ( (d_internal_internal_edges(_ielr,
                                        &index,
                                        &edges) == 0)              &&
             (d_parsegen_lr_internal_digraph(build,
                                             a->gotos,
                                             index,
                                             edges,
                                             _ielr->always) == 0)  &&
             (d_parsegen_lr_internal_digraph(build,
                                             a->gotos,
                                             index,
                                             edges,
                                             _ielr->fki) == 0) )
           ? 0
           : -1;
}

/**
 * @brief A fresh annotation for a state, with room for its contributions.
 *
 * @param[in,out] _ielr   the working state.
 * @param[in]     _state  the state it will annotate.
 * @param[in]     _token  the inadequacy's terminal.
 * @param[in]     _count  how many contributions.
 * @return The annotation, or NULL when the arena refused.
 */
static struct dj_parsegen_internal_ielr_annotation*
d_internal_new(
    struct dj_parsegen_internal_ielr* _ielr,
    uint32_t                          _state,
    uint32_t                          _token,
    uint32_t                          _count
)
{
    struct dj_parsegen_lr_build* const build = _ielr->build;
    const uint32_t size = d_internal_kernel_size(_ielr->lr0,
                                                 _state);
    struct dj_parsegen_internal_ielr_annotation* const annotation =
        (struct dj_parsegen_internal_ielr_annotation*)
        d_parsegen_lr_internal_alloc(
            build,
            1u,
            (uint32_t)sizeof(struct dj_parsegen_internal_ielr_annotation));

    if (!annotation)
    // the annotation's lists, one an action
    {
        return NULL;
    }

    annotation->token = _token;
    annotation->count = _count;
    annotation->list  = (struct dj_parsegen_internal_ielr_contribution*)
                        d_parsegen_lr_internal_alloc(
                            build,
                            _count,
                            (uint32_t)sizeof(
                                struct dj_parsegen_internal_ielr_contribution));

    if (!annotation->list)
    {
        return NULL;
    }

    // each action's set of kernel items
    for (uint32_t at = 0u; at < _count; at++)
    {
        if (d_parsegen_termset_alloc(&annotation->list[at].items,
                                     build->scratch,
                                     size) != 0)
        {
            return NULL;
        }
    }

    return annotation;
}

/**
 * @brief Whether any contribution of an annotation depends on lookaheads: one
 *        that is not always active and has kernel items that could make it so.
 *
 * @param[in] _annotation  the annotation.
 * @return 1 if it does; 0 otherwise.
 */
static int
d_internal_useful(
    const struct dj_parsegen_internal_ielr_annotation* _annotation
)
{
    // an annotation is useful while an action has items to depend on
    for (uint32_t at = 0u; at < _annotation->count; at++)
    {
        if ( (!_annotation->list[at].always) &&
             (!d_parsegen_termset_empty(&_annotation->list[at].items)) )
        {
            return 1;
        }
    }

    return 0;
}

/**
 * @brief Whether two annotations of one state say the same thing.
 *
 * @param[in] _left   one.
 * @param[in] _right  the other.
 * @return 1 if they do; 0 otherwise.
 */
static int
d_internal_same(
    const struct dj_parsegen_internal_ielr_annotation* _left,
    const struct dj_parsegen_internal_ielr_annotation* _right
)
{
    // annotations of different tokens or counts differ
    if ( (_left->token != _right->token) ||
         (_left->count != _right->count) )
    {
        return 0;
    }

    // and so do any two lists that differ
    for (uint32_t at = 0u; at < _left->count; at++)
    {
        if ( (_left->list[at].always != _right->list[at].always)         ||
             (!d_parsegen_termset_equal(&_left->list[at].items,
                                        &_right->list[at].items))        )
        {
            return 0;
        }
    }

    return 1;
}

/**
 * @brief What an annotation of a state says, hashed: two that say the same of
 *        one state (d_internal_same) have one hash.
 *
 * @param[in] _state       the state.
 * @param[in] _annotation  the annotation.
 * @return the hash.
 */
static uint64_t
d_internal_annotation_hash(
    uint32_t                                           _state,
    const struct dj_parsegen_internal_ielr_annotation* _annotation
)
{
    uint64_t hash = d_hash_fnv1a64_fold(
        D_HASH_FNV1A64_BASIS,
        ((uint64_t)_state << 32) | _annotation->token);

    // each action: whether it always holds, and the items it may depend on
    for (uint32_t at = 0u; at < _annotation->count; at++)
    {
        const struct dj_parsegen_termset* const items =
            &_annotation->list[at].items;

        hash = d_hash_fnv1a64_fold(hash,
                                   _annotation->list[at].always);

        // the set's words
        for (uint32_t w = 0u; w < ((items->width + 63u) / 64u); w++)
        {
            hash = d_hash_fnv1a64_fold(hash,
                                       items->words[w]);
        }
    }

    return hash ^ (hash >> 32);
}

/**
 * @brief Attaches an annotation to a state, unless the state already has it, or
 *        has as many as the cap allows.
 *
 * @param[in,out] _ielr        the working state.
 * @param[in]     _state       the state.
 * @param[in,out] _annotation  the annotation.
 * @return 1 if it was attached, and so must travel on; 0 otherwise.
 */
static int
d_internal_attach(
    struct dj_parsegen_internal_ielr*            _ielr,
    uint32_t                                     _state,
    struct dj_parsegen_internal_ielr_annotation* _annotation
)
{
    const uint64_t                                      hash   =
        d_internal_annotation_hash(_state,
                                   _annotation);
    struct dj_parsegen_internal_ielr_annotation** const bucket =
        &_ielr->buckets[hash & (D_INTERNAL_IELR_BUCKETS - 1u)];

    // an annotation the state already has is not attached again
    for (const struct dj_parsegen_internal_ielr_annotation* at = *bucket;
         at != NULL;
         at = at->chain)
    {
        if ( (at->hash == hash)     &&
             (at->state == _state)  &&
             (d_internal_same(at,
                              _annotation)) )
        {
            return 0;
        }
    }

    // past the cap, the state stays merged: safe, merely LALR-like there
    if (_ielr->annotations[_state] >= _ielr->build->max_annotations)
    {
        _ielr->capped = 1;

        return 0;
    }

    _annotation->hash   = hash;
    _annotation->state  = _state;
    _annotation->chain  = *bucket;
    *bucket             = _annotation;
    _annotation->next   = _ielr->head[_state];
    _ielr->head[_state] = _annotation;
    _ielr->annotations[_state]++;
    _ielr->contributions[_state] += _annotation->count;

    return 1;
}

// dj_parsegen_internal_ielr_work
//   struct: an annotation that must still travel to its state's
// predecessors.
struct dj_parsegen_internal_ielr_work
{
    struct dj_parsegen_internal_ielr_annotation* annotation;
    uint32_t                                     state;
    uint32_t                                     reserved;
};

/**
 * @brief Whether a kernel item of a state has a terminal in its LALR(1)
 *        lookahead.
 *
 * @param[in,out] _ielr   the working state.
 * @param[in]     _state  the state.
 * @param[in]     _index  the kernel item's index.
 * @param[in]     _token  the terminal.
 * @return 1 if it has; 0 otherwise.
 */
static int
d_internal_has(
    struct dj_parsegen_internal_ielr* _ielr,
    uint32_t                          _state,
    uint32_t                          _index,
    uint32_t                          _token
)
{
    return d_parsegen_lr_internal_lookahead_has(
        _ielr->lalr,
        _state,
        d_internal_kernel_item(_ielr->lr0,
                               _state,
                               _index),
        _token);
}

/**
 * @brief Adds to a contribution what a nonterminal's goto from a state hands
 *        it: always, when the token always follows; otherwise the follow kernel
 *        items whose LALR(1) lookahead has the token.
 *
 * @param[in,out] _ielr          the working state.
 * @param[in]     _state         the state.
 * @param[in]     _symbol        the nonterminal.
 * @param[in]     _token         the terminal.
 * @param[in,out] _contribution  the contribution to add to.
 */
static void
d_internal_through(
    struct dj_parsegen_internal_ielr*              _ielr,
    uint32_t                                       _state,
    uint32_t                                       _symbol,
    uint32_t                                       _token,
    struct dj_parsegen_internal_ielr_contribution* _contribution
)
{
    const uint32_t go = d_parsegen_lr_internal_goto_of(_ielr->lr0,
                                                       _state,
                                                       _symbol);

    // no goto on the symbol hands nothing on
    if (go == D_PARSEGEN_LR_NONE)
    {
        return;
    }

    // a token the goto always reads makes the action always
    if (d_parsegen_termset_test(&_ielr->always[go],
                                _token))
    {
        _contribution->always = 1u;

        return;
    }

    // else each kernel item the goto hands on that has the token
    for (uint32_t k = d_parsegen_termset_next(&_ielr->fki[go],
                                              0u);
         k != D_PARSEGEN_TERMSET_NONE;
         k = d_parsegen_termset_next(&_ielr->fki[go],
                                     k + 1u))
    {
        if (d_internal_has(_ielr,
                           _state,
                           k,
                           _token))
        {
            (void)d_parsegen_termset_add(&_contribution->items,
                                         k);
        }
    }

    return;
}

/**
 * @brief Queues an annotation to travel to its state's predecessors.
 *
 * @param[in,out] _ielr        the working state.
 * @param[in,out] _work        the queue.
 * @param[in,out] _annotation  the annotation.
 * @param[in]     _state       its state.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_internal_push(
    struct dj_parsegen_internal_ielr*            _ielr,
    struct dj_parsegen_lr_vec*                   _work,
    struct dj_parsegen_internal_ielr_annotation* _annotation,
    uint32_t                                     _state
)
{
    struct dj_parsegen_internal_ielr_work* const entry =
        (struct dj_parsegen_internal_ielr_work*)
        d_parsegen_lr_internal_vec_push(_ielr->build,
                                        _work);

    if (!entry)
    {
        return -1;
    }

    entry->annotation = _annotation;
    entry->state      = _state;

    return 0;
}

/**
 * @brief Annotates one inadequacy of a state: its shift and accept, always, and
 *        each reduction whose lookahead has the token.
 *
 * @param[in,out] _ielr     the working state.
 * @param[in,out] _work     the queue of annotations to travel.
 * @param[in]     _state    the state.
 * @param[in]     _token    the terminal with two or more actions.
 * @param[in]     _reduce   the state's complete items.
 * @param[in]     _las      their LALR(1) lookaheads.
 * @param[in]     _count    how many.
 * @param[in]     _actions  how many actions the token has.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_internal_inadequacy(
    struct dj_parsegen_internal_ielr* _ielr,
    struct dj_parsegen_lr_vec*        _work,
    uint32_t                          _state,
    uint32_t                          _token,
    const uint32_t*                   _reduce,
    const struct dj_parsegen_termset* _las,
    uint32_t                          _count,
    uint32_t                          _actions
)
{
    struct dj_parsegen_lr_grammar* const g = &_ielr->build->g;
    struct dj_parsegen_internal_ielr_annotation* const annotation =
        d_internal_new(_ielr,
                       _state,
                       _token,
                       _actions);
    uint32_t used = 0u;

    if (!annotation)
    {
        return -1;
    }

    // a shift or an accept never depends on lookaheads
    if (d_parsegen_lr_internal_transition(_ielr->lr0,
                                          _state,
                                          _token) !=
        D_PARSEGEN_LR_NONE)
    {
        annotation->list[used++].always = 1u;
    }

    // the end of input accepts in a start's accepting state
    for (uint32_t k = 0u; k < g->start_count; k++)
    {
        if ( (_ielr->lr0->accept_state[k] == _state) &&
             (_token == D_PARSEGEN_LR_END)           )
        {
            annotation->list[used++].always = 1u;
            break;
        }
    }

    // each reduction whose lookaheads hold the token contributes
    for (uint32_t r = 0u; r < _count; r++)
    {
        if (!d_parsegen_termset_test(&_las[r],
                                     _token))
        {
            continue;
        }

        const uint32_t kernel = d_parsegen_lr_internal_kernel_find(_ielr->lr0,
                                                                   _state,
                                                                   _reduce[r]);

        // a kernel item contributes itself, an item of the closure through its
        // goto
        if (kernel != D_PARSEGEN_LR_NONE)
        {
            (void)d_parsegen_termset_add(&annotation->list[used].items,
                                         kernel);
        }
        else
        {
            d_internal_through(
                _ielr,
                _state,
                g->lhs[g->item_production[_reduce[r]]],
                _token,
                &annotation->list[used]);
        }

        used++;
    }

    annotation->count = used;

    // an annotation no action depends on, or one already there, goes no further
    if ( (!d_internal_useful(annotation)) ||
         (!d_internal_attach(_ielr,
                             _state,
                             annotation)) )
    {
        return 0;
    }

    return d_internal_push(_ielr,
                           _work,
                           annotation,
                           _state);
}

/**
 * @brief Finds a state's LALR(1) inadequacies and annotates each one.
 *
 * @param[in,out] _ielr   the working state.
 * @param[in,out] _work   the queue of annotations to travel.
 * @param[in]     _state  the LR(0) state.
 * @return 0 on success; -1 when the arena refused, or the item cap was reached.
 */
static int
d_internal_state(
    struct dj_parsegen_internal_ielr* _ielr,
    struct dj_parsegen_lr_vec*        _work,
    uint32_t                          _state
)
{
    struct dj_parsegen_lr_build* const   build = _ielr->build;
    struct dj_parsegen_lr_grammar* const g     = &build->g;
    uint32_t                             count = 0u;

    if (d_parsegen_lr_internal_closure(build,
                                       _ielr->lr0,
                                       _state) != 0)
    {
        return -1;
    }

    uint32_t* const                   reduce =
        (uint32_t*)d_parsegen_lr_internal_alloc(build,
                                                build->closure.count,
                                                4u);
    struct dj_parsegen_termset* const las    =
        (struct dj_parsegen_termset*)d_parsegen_lr_internal_alloc(
            build,
            build->closure.count,
            (uint32_t)sizeof(struct dj_parsegen_termset));
    struct dj_parsegen_termset        every  = {0};

    if ( (!reduce)  ||
         (!las)     ||
         (d_parsegen_termset_alloc(&every,
                                   build->scratch,
                                   g->terminals) != 0) )
    {
        return -1;
    }

    // the complete items, but $accept's, which accept rather than reduce
    for (uint32_t at = 0u; at < build->closure.count; at++)
    {
        const uint32_t item = ((const uint32_t*)build->closure.data)[at];

        if ( (d_parsegen_lr_internal_next(g,
                                          item) != D_PARSEGEN_LR_NONE)  ||
             (g->item_production[item] < g->start_count)                ||
             (d_parsegen_termset_alloc(&las[count],
                                       build->scratch,
                                       g->terminals) != 0)              )
        {
            continue;
        }

        (void)d_parsegen_lr_internal_lookahead(_ielr->lalr,
                                               _state,
                                               item,
                                               &las[count]);
        (void)d_parsegen_termset_unite(&every,
                                       &las[count]);
        reduce[count++] = item;
    }

    // each token two or more actions have is an inadequacy
    for (uint32_t t = d_parsegen_termset_next(&every,
                                              0u);
         t != D_PARSEGEN_TERMSET_NONE;
         t = d_parsegen_termset_next(&every,
                                     t + 1u))
    {
        uint32_t actions = (d_parsegen_lr_internal_transition(_ielr->lr0,
                                                              _state,
                                                              t) !=
                            D_PARSEGEN_LR_NONE) ? 1u : 0u;

        // a start's accepting state accepts at the end of input
        for (uint32_t k = 0u; k < g->start_count; k++)
        {
            actions += ( (_ielr->lr0->accept_state[k] == _state) &&
                         (t == D_PARSEGEN_LR_END) ) ? 1u : 0u;
        }

        // each reduction whose lookaheads hold the token
        for (uint32_t r = 0u; r < count; r++)
        {
            actions += (uint32_t)d_parsegen_termset_test(&las[r],
                                                         t);
        }

        if ( (actions >= 2u) &&
             (d_internal_inadequacy(_ielr,
                                    _work,
                                    _state,
                                    t,
                                    reduce,
                                    las,
                                    count,
                                    actions) != 0)        )
        {
            return -1;
        }
    }

    return 0;
}

/**
 * @brief Re-expresses an annotation of a state over one predecessor's kernel
 *        items.
 *
 * @param[in,out] _ielr        the working state.
 * @param[in]     _annotation  the annotation.
 * @param[in]     _state       its state.
 * @param[in]     _pred        the predecessor.
 * @return The predecessor's annotation, or NULL when the arena refused.
 */
static struct dj_parsegen_internal_ielr_annotation*
d_internal_carry(
    struct dj_parsegen_internal_ielr*                  _ielr,
    const struct dj_parsegen_internal_ielr_annotation* _annotation,
    uint32_t                                           _state,
    uint32_t                                           _pred
)
{
    const struct dj_parsegen_lr_grammar* const g = &_ielr->build->g;
    struct dj_parsegen_internal_ielr_annotation* const carried =
        d_internal_new(_ielr,
                       _pred,
                       _annotation->token,
                       _annotation->count);

    if (!carried)
    {
        return NULL;
    }

    // each action's items, carried back to the predecessor
    for (uint32_t c = 0u; c < _annotation->count; c++)
    {
        const struct dj_parsegen_termset* const items =
            &_annotation->list[c].items;

        carried->list[c].always = _annotation->list[c].always;

        // [B -> b X . d] here was [B -> b . X d] there: a kernel item when b
        // is not empty, and otherwise what the goto on B hands on
        for (uint32_t k = d_parsegen_termset_next(items,
                                                  0u);
             ( (k != D_PARSEGEN_TERMSET_NONE) &&
               (!carried->list[c].always) );
             k = d_parsegen_termset_next(items,
                                         k + 1u))
        {
            const uint32_t item = d_internal_kernel_item(_ielr->lr0,
                                                         _state,
                                                         k);
            const uint32_t back = d_parsegen_lr_internal_kernel_find(_ielr->lr0,
                                                                     _pred,
                                                                     item - 1u);

            if (back != D_PARSEGEN_LR_NONE)
            {
                (void)d_parsegen_termset_add(&carried->list[c].items,
                                             back);

                continue;
            }

            d_internal_through(_ielr,
                               _pred,
                               g->lhs[g->item_production[item]],
                               _annotation->token,
                               &carried->list[c]);
        }

        // an action that always holds needs no items
        if (carried->list[c].always)
        {
            d_parsegen_termset_clear(&carried->list[c].items);
        }
    }

    return carried;
}

/**
 * @brief Annotates every LALR(1) inadequacy, and carries each annotation back
 *        through the states before it for as long as it still depends on their
 *        lookaheads.
 *
 * @param[in,out] _ielr  the working state.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_internal_phase2(
    struct dj_parsegen_internal_ielr* _ielr
)
{
    const struct dj_parsegen_lr_automaton* const a    = _ielr->lr0;
    struct dj_parsegen_lr_vec                    work = {0};

    if (d_parsegen_lr_internal_vec_init(
            _ielr->build,
            &work,
            (uint32_t)sizeof(struct dj_parsegen_internal_ielr_work),
            256u) != 0)
    {
        return -1;
    }

    // every state's inadequacies, annotated
    for (uint32_t state = 0u; state < a->states; state++)
    {
        if (d_internal_state(_ielr,
                             &work,
                             state) != 0)
        {
            return -1;
        }
    }

    // each annotation carried back to every predecessor, until none is useful
    for (uint32_t at = 0u; at < work.count; at++)
    {
        const struct dj_parsegen_internal_ielr_work entry =
            ((const struct dj_parsegen_internal_ielr_work*)work.data)[at];

        // each predecessor of the annotated state
        for (uint32_t p = a->pred_index[entry.state];
             p < a->pred_index[entry.state + 1u];
             p++)
        {
            struct dj_parsegen_internal_ielr_annotation* const carried =
                d_internal_carry(_ielr,
                                 entry.annotation,
                                 entry.state,
                                 a->pred[p]);

            if (!carried)
            {
                return -1;
            }

            if ( (d_internal_useful(carried))        &&
                 (d_internal_attach(_ielr,
                                    a->pred[p],
                                    carried))        &&
                 (d_internal_push(_ielr,
                                  &work,
                                  carried,
                                  a->pred[p]) != 0)  )
            {
                return -1;
            }
        }
    }

    return 0;
}

/**
 * @brief An isocore's kernel lookaheads.
 *
 * @param[in] _ielr  the working state.
 * @param[in] _iso   the isocore.
 * @return Its array of kernel lookahead sets.
 */
static struct dj_parsegen_termset*
d_internal_la(
    const struct dj_parsegen_internal_ielr* _ielr,
    uint32_t                                _iso
)
{
    return ((struct dj_parsegen_termset* const*)_ielr->iso_la.data)[_iso];
}

/**
 * @brief Queues an isocore for processing, unless it is queued already.
 *
 * @param[in,out] _ielr  the working state.
 * @param[in]     _iso   the isocore.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_internal_enqueue(
    struct dj_parsegen_internal_ielr* _ielr,
    uint32_t                          _iso
)
{
    uint8_t* const queued = (uint8_t*)_ielr->iso_queued.data;

    // an isocore already queued stays where it is
    if (queued[_iso])
    {
        return 0;
    }

    uint32_t* const slot = (uint32_t*)
        d_parsegen_lr_internal_vec_push(_ielr->build,
                                        &_ielr->queue);

    if (!slot)
    {
        return -1;
    }

    *slot        = _iso;
    queued[_iso] = 1u;

    return 0;
}

/**
 * @brief A core's annotations as tests, one after the other
 *        (dj_parsegen_internal_ielr_plan): its actions numbered in the
 *        annotations' order.
 *
 * @param[in,out] _ielr  the working state, its annotations all made.
 * @param[in]     _core  the LR(0) state.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_internal_plan(
    struct dj_parsegen_internal_ielr* _ielr,
    uint32_t                          _core
)
{
    struct dj_parsegen_internal_ielr_plan* const plan = &_ielr->plans[_core];
    uint32_t                                     bit  = 0u;

    // the items counted, for the room they take
    for (const struct dj_parsegen_internal_ielr_annotation* annotation =
             _ielr->head[_core];
         annotation != NULL;
         annotation = annotation->next)
    {
        // each action's: none where it always holds
        for (uint32_t c = 0u; c < annotation->count; c++)
        {
            plan->count += (annotation->list[c].always)
                ? 0u : d_parsegen_termset_count(&annotation->list[c].items);
        }
    }

    plan->words  = (_ielr->contributions[_core] + 63u) / 64u;
    plan->always = (uint64_t*)d_parsegen_lr_internal_alloc(_ielr->build,
                                                           plan->words + 1u,
                                                           8u);
    plan->tests  = (struct dj_parsegen_internal_ielr_test*)
                   d_parsegen_lr_internal_alloc(
                       _ielr->build,
                       plan->count + 1u,
                       (uint32_t)sizeof(struct dj_parsegen_internal_ielr_test));

    if ( (!plan->always) ||
         (!plan->tests) )
    {
        return -1;
    }

    plan->count = 0u;

    // every annotation of the core, its actions numbered
    for (const struct dj_parsegen_internal_ielr_annotation* annotation =
             _ielr->head[_core];
         annotation != NULL;
         annotation = annotation->next)
    {
        // each action: a bit, or a test for each item it may depend on
        for (uint32_t c = 0u; c < annotation->count; c++, bit++)
        {
            const struct dj_parsegen_termset* const items =
                &annotation->list[c].items;

            if (annotation->list[c].always)
            {
                plan->always[bit / 64u] |= (uint64_t)1u << (bit % 64u);

                continue;
            }

            // each item: a test
            for (uint32_t k = d_parsegen_termset_next(items,
                                                      0u);
                 k != D_PARSEGEN_TERMSET_NONE;
                 k = d_parsegen_termset_next(items,
                                             k + 1u))
            {
                plan->tests[plan->count].bit   = bit;
                plan->tests[plan->count].item  = k;
                plan->tests[plan->count].token = annotation->token;
                plan->count++;
            }
        }
    }

    return 0;
}

/**
 * @brief Which actions of a core's annotations hold under kernel lookaheads, a
 *        bit each: one that always does, or one of whose items has the token.
 *
 * @note Lookaheads may merge into an isocore only where the same actions hold
 *       under both, so the merged set has those same actions: an isocore's
 *       bits are found once, as it is made, and two isocores are compared by
 *       them alone.
 *
 * @param[in]  _plan  the core's annotations as tests.
 * @param[in]  _la    the kernel lookaheads.
 * @param[out] _out   receives the bits, the plan's words of them.
 */
static void
d_internal_hold(
    const struct dj_parsegen_internal_ielr_plan* _plan,
    const struct dj_parsegen_termset*            _la,
    uint64_t*                                    _out
)
{
    // those that always hold
    for (uint32_t w = 0u; w < _plan->words; w++)
    {
        _out[w] = _plan->always[w];
    }

    // and those an item of whose has the token
    for (uint32_t at = 0u; at < _plan->count; at++)
    {
        const struct dj_parsegen_internal_ielr_test* const test =
            &_plan->tests[at];

        _out[test->bit / 64u] |=
            ((_la[test->item].words[test->token / 64u]
                  >> (test->token % 64u)) & 1u) << (test->bit % 64u);
    }

    return;
}

/**
 * @brief Finds which of a core's actions hold in a new isocore of it, and
 *        chains the isocore after the core's others.
 *
 * @param[in,out] _ielr  the working state.
 * @param[in]     _core  the LR(0) state.
 * @param[in]     _iso   the isocore, the last made.
 * @param[in]     _la    its kernel lookaheads.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_internal_enlist(
    struct dj_parsegen_internal_ielr* _ielr,
    uint32_t                          _core,
    uint32_t                          _iso,
    const struct dj_parsegen_termset* _la
)
{
    struct dj_parsegen_lr_build* const build = _ielr->build;
    uint64_t** const                   holds =
        (uint64_t**)d_parsegen_lr_internal_vec_push(build,
                                                    &_ielr->iso_holds);

    // which actions hold in it, which no lookahead merged into it changes
    if (holds != NULL)
    {
        *holds = (uint64_t*)d_parsegen_lr_internal_alloc(
                     build,
                     _ielr->plans[_core].words + 1u,
                     8u);
    }

    if ( (holds == NULL) ||
         (*holds == NULL) )
    {
        return -1;
    }

    d_internal_hold(&_ielr->plans[_core],
                    _la,
                    *holds);

    // isocores of one core are tried in the order they were made
    if (_ielr->first_iso[_core] == D_PARSEGEN_LR_NONE)
    {
        _ielr->first_iso[_core] = _iso;
    }
    else
    {
        uint32_t* const links = (uint32_t*)_ielr->iso_next.data;
        uint32_t        last  = _ielr->first_iso[_core];

        // the last isocore of the core, to chain the new one after
        while (links[last] != D_PARSEGEN_LR_NONE)
        {
            last = links[last];
        }

        links[last] = _iso;
    }

    return 0;
}

/**
 * @brief Makes a new isocore of a core, with given kernel lookaheads, and
 *        queues it.
 *
 * @param[in,out] _ielr  the working state.
 * @param[in]     _core  the LR(0) state.
 * @param[in]     _from  its kernel lookaheads, copied.
 * @return The isocore, or D_PARSEGEN_LR_NONE on failure, reported.
 */
static uint32_t
d_internal_make(
    struct dj_parsegen_internal_ielr* _ielr,
    uint32_t                          _core,
    const struct dj_parsegen_termset* _from
)
{
    struct dj_parsegen_lr_build* const           build = _ielr->build;
    const struct dj_parsegen_lr_automaton* const a     = _ielr->lr0;
    const uint32_t                               size  =
        d_internal_kernel_size(a,
                               _core);
    const uint32_t* const                        index =
        (const uint32_t*)a->trans_index.data;
    const uint32_t                               iso   = _ielr->iso_core.count;

    // a new isocore past the cap is refused
    if (iso >= build->max_states)
    {
        (void)d_parsegen_lr_internal_fail(
            build,
            (int)D_PARSEGEN_DIAG_FAMILY_LIMIT,
            "generation reached its cap on states");

        return D_PARSEGEN_LR_NONE;
    }

    uint32_t* const                    core  =
        (uint32_t*)d_parsegen_lr_internal_vec_push(build,
                                                   &_ielr->iso_core);
    struct dj_parsegen_termset** const la    =
        (struct dj_parsegen_termset**)d_parsegen_lr_internal_vec_push(
            build,
            &_ielr->iso_la);
    uint32_t** const                   trans =
        (uint32_t**)d_parsegen_lr_internal_vec_push(build,
                                                    &_ielr->iso_trans);
    uint32_t* const                    next  =
        (uint32_t*)d_parsegen_lr_internal_vec_push(build,
                                                   &_ielr->iso_next);
    uint8_t* const                     flag  =
        (uint8_t*)d_parsegen_lr_internal_vec_push(build,
                                                  &_ielr->iso_queued);

    if ( (!core)   ||
         (!la)     ||
         (!trans)  ||
         (!next)   ||
         (!flag) )
    {
        return D_PARSEGEN_LR_NONE;
    }

    *core  = _core;
    *next  = D_PARSEGEN_LR_NONE;
    *la    = (struct dj_parsegen_termset*)d_parsegen_lr_internal_alloc(
                 build,
                 size,
                 (uint32_t)sizeof(struct dj_parsegen_termset));
    *trans = (uint32_t*)d_parsegen_lr_internal_alloc(
                 build,
                 index[_core + 1u] - index[_core],
                 4u);

    if ( (!*la) ||
         (!*trans) )
    {
        return D_PARSEGEN_LR_NONE;
    }

    // its lookaheads, copied from the candidate's
    for (uint32_t k = 0u; k < size; k++)
    {
        if (d_parsegen_termset_alloc(&(*la)[k],
                                     build->scratch,
                                     build->g.terminals) != 0)
        {
            return D_PARSEGEN_LR_NONE;
        }

        (void)d_parsegen_termset_copy(&(*la)[k],
                                      &_from[k]);
    }

    return ( (d_internal_enlist(_ielr,
                                _core,
                                iso,
                                *la) == 0)        &&
             (d_internal_enqueue(_ielr,
                                 iso) == 0) )
           ? iso
           : D_PARSEGEN_LR_NONE;
}

/**
 * @brief The kernel lookaheads a transition from an isocore gives its target
 *        core.
 *
 * @param[in,out] _ielr    the working state.
 * @param[in]     _iso     the isocore the transition leaves.
 * @param[in]     _target  the target core.
 * @param[out]    _out     receives one set per kernel item of the target.
 */
static void
d_internal_candidate(
    struct dj_parsegen_internal_ielr* _ielr,
    uint32_t                          _iso,
    uint32_t                          _target,
    struct dj_parsegen_termset*       _out
)
{
    const struct dj_parsegen_lr_grammar* const   g    = &_ielr->build->g;
    const struct dj_parsegen_lr_automaton* const a    = _ielr->lr0;
    const uint32_t                               core =
        ((const uint32_t*)_ielr->iso_core.data)[_iso];
    const struct dj_parsegen_termset* const      la   = d_internal_la(_ielr,
                                                                      _iso);
    const uint32_t                               size =
        d_internal_kernel_size(a,
                               _target);

    // each kernel item of the target
    for (uint32_t k = 0u; k < size; k++)
    {
        const uint32_t item = d_internal_kernel_item(a,
                                                     _target,
                                                     k);
        const uint32_t back = d_parsegen_lr_internal_kernel_find(a,
                                                                 core,
                                                                 item - 1u);

        // an item carried from the core takes its lookahead
        if (back != D_PARSEGEN_LR_NONE)
        {
            (void)d_parsegen_termset_copy(&_out[k],
                                          &la[back]);

            continue;
        }

        // [B -> . X d] was in the core's closure: what B's goto hands on
        const uint32_t go =
            d_parsegen_lr_internal_goto_of(a,
                                           core,
                                           g->lhs[g->item_production[item]]);

        (void)d_parsegen_termset_copy(&_out[k],
                                      &_ielr->always[go]);

        // and what the kernel items it hands on have
        for (uint32_t j = d_parsegen_termset_next(&_ielr->fki[go],
                                                  0u);
             j != D_PARSEGEN_TERMSET_NONE;
             j = d_parsegen_termset_next(&_ielr->fki[go],
                                         j + 1u))
        {
            (void)d_parsegen_termset_unite(&_out[k],
                                           &la[j]);
        }
    }

    return;
}

/**
 * @brief Recomputes an isocore's transitions from its current lookaheads,
 *        merging each into a compatible isocore of its target or making a new
 *        one.
 *
 * @param[in,out] _ielr       the working state.
 * @param[in]     _iso        the isocore.
 * @param[in,out] _candidate  scratch, one set per kernel item of the largest
 *                            kernel.
 * @return 0 on success; -1 on failure, reported.
 */
static int
d_internal_process(
    struct dj_parsegen_internal_ielr* _ielr,
    uint32_t                          _iso,
    struct dj_parsegen_termset*       _candidate
)
{
    const struct dj_parsegen_lr_automaton* const a = _ielr->lr0;
    const uint32_t core = ((const uint32_t*)_ielr->iso_core.data)[_iso];
    const uint32_t* const index = (const uint32_t*)a->trans_index.data;

    // each transition of the isocore's core
    for (uint32_t tr = index[core]; tr < index[core + 1u]; tr++)
    {
        const uint32_t target = ((const uint32_t*)a->trans_target.data)[tr];
        const uint32_t size   = d_internal_kernel_size(a,
                                                       target);
        uint32_t       found  = _ielr->first_iso[target];

        d_internal_candidate(_ielr,
                             _iso,
                             target,
                             _candidate);

        d_internal_hold(&_ielr->plans[target],
                        _candidate,
                        _ielr->holds);
        const size_t held = (size_t)_ielr->plans[target].words * 8u;

        // the target's isocores, in the order they were made, until one the
        // candidate may merge into: where the same actions hold
        while ( (found != D_PARSEGEN_LR_NONE) &&
                (memcmp(((uint64_t* const*)_ielr->iso_holds.data)[found],
                        _ielr->holds,
                        held) != 0) )
        {
            found = ((const uint32_t*)_ielr->iso_next.data)[found];
        }

        // none compatible: a new isocore
        if (found == D_PARSEGEN_LR_NONE)
        {
            found = d_internal_make(_ielr,
                                    target,
                                    _candidate);

            if (found == D_PARSEGEN_LR_NONE)
            {
                return -1;
            }
        }
        else
        {
            struct dj_parsegen_termset* const la = d_internal_la(_ielr,
                                                                 found);
            int changed = 0;

            for (uint32_t k = 0u; k < size; k++)
            {
                changed |= d_parsegen_termset_unite(&la[k],
                                                    &_candidate[k]);
            }

            // grown lookaheads change what its own transitions hand on
            if ( (changed) &&
                 (d_internal_enqueue(_ielr,
                                     found) != 0) )
            {
                return -1;
            }
        }

        ((uint32_t* const*)_ielr->iso_trans.data)[_iso][tr - index[core]] =
            found;
    }

    return 0;
}

/**
 * @brief Splits states: from one isocore per start, processes isocores in queue
 *        order until no lookahead grows.
 *
 * @param[in,out] _ielr  the working state.
 * @return 0 on success; -1 on failure, reported.
 */
static int
d_internal_phase3(
    struct dj_parsegen_internal_ielr* _ielr
)
{
    struct dj_parsegen_lr_build* const           build  = _ielr->build;
    const struct dj_parsegen_lr_automaton* const a      = _ielr->lr0;
    uint32_t                                     widest = 1u;
    uint32_t                                     most   = 1u;

    _ielr->plans = (struct dj_parsegen_internal_ielr_plan*)
                   d_parsegen_lr_internal_alloc(
                       build,
                       a->states,
                       (uint32_t)sizeof(struct dj_parsegen_internal_ielr_plan));

    if (!_ielr->plans)
    {
        return -1;
    }

    // each core's annotations as tests; the widest kernel, for the candidate's
    // sets, and the most actions, for those that hold under them
    for (uint32_t state = 0u; state < a->states; state++)
    {
        const uint32_t size = d_internal_kernel_size(a,
                                                     state);

        if (d_internal_plan(_ielr,
                            state) != 0)
        {
            return -1;
        }

        widest = (size > widest) ? size : widest;
        most   = (_ielr->plans[state].words > most)
                     ? _ielr->plans[state].words : most;
    }

    _ielr->holds = (uint64_t*)d_parsegen_lr_internal_alloc(build,
                                                           most,
                                                           8u);

    struct dj_parsegen_termset* const candidate =
        (struct dj_parsegen_termset*)d_parsegen_lr_internal_alloc(
            build,
            widest,
            (uint32_t)sizeof(struct dj_parsegen_termset));

    if ( (!candidate) ||
         (!_ielr->holds) )
    {
        return -1;
    }

    // a set per kernel item of the widest
    for (uint32_t k = 0u; k < widest; k++)
    {
        if (d_parsegen_termset_alloc(&candidate[k],
                                     build->scratch,
                                     build->g.terminals) != 0)
        {
            return -1;
        }
    }

    // each start's isocore: its one kernel item is followed by $end
    for (uint32_t k = 0u; k < build->g.start_count; k++)
    {
        d_parsegen_termset_clear(&candidate[0]);
        (void)d_parsegen_termset_add(&candidate[0],
                                     D_PARSEGEN_LR_END);

        if (d_internal_make(_ielr,
                            a->start_state[k],
                            candidate) != k)
        {
            return -1;
        }
    }

    // the queue until it empties: each isocore's transitions, processed
    for (uint32_t head = 0u; head < _ielr->queue.count; head++)
    {
        const uint32_t iso = ((const uint32_t*)_ielr->queue.data)[head];

        ((uint8_t*)_ielr->iso_queued.data)[iso] = 0u;

        if (d_internal_process(_ielr,
                               iso,
                               candidate) != 0)
        {
            return -1;
        }
    }

    return 0;
}

static int
d_internal_assemble(
    struct dj_parsegen_internal_ielr* _ielr,
    const uint32_t*                   _number,
    const uint32_t*                   _order,
    uint32_t                          _count,
    struct dj_parsegen_lr_automaton*  _split
);

/**
 * @brief Builds the split automaton from the isocores a breadth-first walk from
 *        the starts reaches, numbered in the order it reaches them.
 *
 * @param[in,out] _ielr   the working state.
 * @param[out]    _split  receives the automaton, finished.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_internal_phase4(
    struct dj_parsegen_internal_ielr* _ielr,
    struct dj_parsegen_lr_automaton*  _split
)
{
    struct dj_parsegen_lr_build* const           build  = _ielr->build;
    const struct dj_parsegen_lr_automaton* const a      = _ielr->lr0;
    const uint32_t                               isos   = _ielr->iso_core.count;
    const uint32_t*                              cores  =
        (const uint32_t*)_ielr->iso_core.data;
    uint32_t* const                              number =
        (uint32_t*)d_parsegen_lr_internal_alloc(build,
                                                isos,
                                                4u);
    uint32_t* const                              order  =
        (uint32_t*)d_parsegen_lr_internal_alloc(build,
                                                isos,
                                                4u);
    uint32_t                                     count  = 0u;

    memset(_split,
           0,
           sizeof(*_split));

    if ( (!number) ||
         (!order) )
    {
        return -1;
    }

    memset(number,
           0xFF,
           (size_t)isos * 4u);

    // the start isocores first
    for (uint32_t k = 0u; k < build->g.start_count; k++)
    {
        number[k]      = count;
        order[count++] = k;
    }

    // breadth first from the starts: each isocore reached is numbered
    for (uint32_t at = 0u; at < count; at++)
    {
        const uint32_t        iso   = order[at];
        const uint32_t        core  = cores[iso];
        const uint32_t* const index = (const uint32_t*)a->trans_index.data;

        for (uint32_t tr = 0u; tr < index[core + 1u] - index[core]; tr++)
        {
            const uint32_t to =
                ((uint32_t* const*)_ielr->iso_trans.data)[iso][tr];

            // an isocore not yet numbered takes the next number
            if (number[to] == D_PARSEGEN_LR_NONE)
            {
                number[to]     = count;
                order[count++] = to;
            }
        }
    }

    return d_internal_assemble(_ielr,
                               number,
                               order,
                               count,
                               _split);
}

/**
 * @brief Gives the split automaton its vectors and arrays, each vector of
 *        offsets begun with its 0.
 *
 * @param[in,out] _ielr   the working state.
 * @param[in]     _count  how many states it will have.
 * @param[out]    _split  receives the vectors and arrays.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_internal_split_arrays(
    struct dj_parsegen_internal_ielr* _ielr,
    uint32_t                          _count,
    struct dj_parsegen_lr_automaton*  _split
)
{
    struct dj_parsegen_lr_build* const           build = _ielr->build;
    const struct dj_parsegen_lr_automaton* const a     = _ielr->lr0;

    if ( (d_parsegen_lr_internal_vec_init(build,
                                          &_split->kernel_index,
                                          4u,
                                          _count + 1u) != 0)            ||
         (d_parsegen_lr_internal_vec_init(build,
                                          &_split->kernel,
                                          4u,
                                          a->kernel.count) != 0)        ||
         (d_parsegen_lr_internal_vec_init(build,
                                          &_split->trans_index,
                                          4u,
                                          _count + 1u) != 0)            ||
         (d_parsegen_lr_internal_vec_init(build,
                                          &_split->trans_symbol,
                                          4u,
                                          a->trans_symbol.count) != 0)  ||
         (d_parsegen_lr_internal_vec_init(build,
                                          &_split->trans_target,
                                          4u,
                                          a->trans_symbol.count) != 0)  ||
         (!d_parsegen_lr_internal_vec_push(build,
                                           &_split->kernel_index))      ||
         (!d_parsegen_lr_internal_vec_push(build,
                                           &_split->trans_index))       )
    {
        return -1;
    }

    _split->states      = _count;
    _split->core        =
        (uint32_t*)d_parsegen_lr_internal_alloc(build,
                                                _count,
                                                4u);
    _split->start_state =
        (uint32_t*)d_parsegen_lr_internal_alloc(build,
                                                build->g.start_count,
                                                4u);

    if ( (!_split->core) ||
         (!_split->start_state) )
    {
        return -1;
    }

    return 0;
}

/**
 * @brief Writes the split automaton: each reached isocore, in walk order, with
 *        its core's kernel and its own transitions.
 *
 * @param[in,out] _ielr    the working state.
 * @param[in]     _number  each isocore's state number, or D_PARSEGEN_LR_NONE.
 * @param[in]     _order   the isocores in walk order.
 * @param[in]     _count   how many were reached.
 * @param[out]    _split   receives the automaton, finished.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_internal_assemble(
    struct dj_parsegen_internal_ielr* _ielr,
    const uint32_t*                   _number,
    const uint32_t*                   _order,
    uint32_t                          _count,
    struct dj_parsegen_lr_automaton*  _split
)
{
    struct dj_parsegen_lr_build* const           build  = _ielr->build;
    const struct dj_parsegen_lr_automaton* const a      = _ielr->lr0;
    const uint32_t* const                        cores  =
        (const uint32_t*)_ielr->iso_core.data;
    const uint32_t* const                        kindex =
        (const uint32_t*)a->kernel_index.data;
    const uint32_t* const                        tindex =
        (const uint32_t*)a->trans_index.data;
    uint32_t* const* const                       trans  =
        (uint32_t* const*)_ielr->iso_trans.data;

    if (d_internal_split_arrays(_ielr,
                                _count,
                                _split) != 0)
    {
        return -1;
    }

    // each isocore's state: its core's kernel, its lookaheads, its transitions
    for (uint32_t state = 0u; state < _count; state++)
    {
        const uint32_t iso  = _order[state];
        const uint32_t core = cores[iso];

        _split->core[state] = core;

        // the core's kernel items
        for (uint32_t at = kindex[core]; at < kindex[core + 1u]; at++)
        {
            uint32_t* const item = (uint32_t*)
                d_parsegen_lr_internal_vec_push(build,
                                                &_split->kernel);

            if (!item)
            {
                return -1;
            }

            *item = ((const uint32_t*)a->kernel.data)[at];
        }

        // each transition, to the isocore it was resolved to
        for (uint32_t tr = tindex[core]; tr < tindex[core + 1u]; tr++)
        {
            uint32_t* const sym = (uint32_t*)
                d_parsegen_lr_internal_vec_push(build,
                                                &_split->trans_symbol);
            uint32_t* const tgt = (uint32_t*)
                d_parsegen_lr_internal_vec_push(build,
                                                &_split->trans_target);

            if ( (!sym) ||
                 (!tgt) )
            {
                return -1;
            }

            *sym = ((const uint32_t*)a->trans_symbol.data)[tr];
            *tgt = _number[trans[iso][tr - tindex[core]]];
        }

        uint32_t* const kend = (uint32_t*)
            d_parsegen_lr_internal_vec_push(build,
                                            &_split->kernel_index);
        uint32_t* const tend = (uint32_t*)
            d_parsegen_lr_internal_vec_push(build,
                                            &_split->trans_index);

        if ( (!kend) ||
             (!tend) )
        {
            return -1;
        }

        *kend = _split->kernel.count;
        *tend = _split->trans_symbol.count;
    }

    // the start states
    for (uint32_t k = 0u; k < build->g.start_count; k++)
    {
        _split->start_state[k] = _number[k];
    }

    return d_parsegen_lr_internal_finish(build,
                                         _split);
}

/*
d_parsegen_lr_internal_ielr
  The four phases this file's banner gives: what always follows each goto,
annotations of every LALR(1) inadequacy carried back to the predecessors it
depends on, the LR(0) construction again with kernel lookaheads, splitting where
an annotation's contributions differ, and the split automaton renumbered in
breadth-first order. The caps on states and annotations are checked as they are
made.
*/
int
d_parsegen_lr_internal_ielr(
    struct dj_parsegen_lr_build*           _build,
    const struct dj_parsegen_lr_automaton* _lr0,
    const struct dj_parsegen_lr_lalr*      _lalr,
    struct dj_parsegen_lr_automaton*       _split
)
{
    struct dj_parsegen_internal_ielr ielr = {0};

    memset(&ielr,
           0,
           sizeof(ielr));

    ielr.build       = _build;
    ielr.lr0         = _lr0;
    ielr.lalr        = _lalr;
    ielr.head        = (struct dj_parsegen_internal_ielr_annotation**)
                       d_parsegen_lr_internal_alloc(_build,
                                                    _lr0->states,
                                                    (uint32_t)sizeof(void*));
    ielr.annotations = (uint32_t*)d_parsegen_lr_internal_alloc(_build,
                                                               _lr0->states,
                                                               4u);
    ielr.first_iso   = (uint32_t*)d_parsegen_lr_internal_alloc(_build,
                                                               _lr0->states,
                                                               4u);
    ielr.buckets     = (struct dj_parsegen_internal_ielr_annotation**)
                       d_parsegen_lr_internal_alloc(_build,
                                                    D_INTERNAL_IELR_BUCKETS,
                                                    (uint32_t)sizeof(void*));
    ielr.contributions = (uint32_t*)d_parsegen_lr_internal_alloc(_build,
                                                                 _lr0->states,
                                                                 4u);

    if ( (!ielr.head)                                          ||
         (!ielr.buckets)                                       ||
         (!ielr.contributions)                                 ||
         (!ielr.annotations)                                   ||
         (!ielr.first_iso)                                     ||
         (d_parsegen_lr_internal_vec_init(_build,
                                          &ielr.iso_core,
                                          4u,
                                          _lr0->states) != 0)  ||
         (d_parsegen_lr_internal_vec_init(_build,
                                          &ielr.iso_la,
                                          (uint32_t)sizeof(void*),
                                          _lr0->states) != 0)  ||
         (d_parsegen_lr_internal_vec_init(_build,
                                          &ielr.iso_trans,
                                          (uint32_t)sizeof(void*),
                                          _lr0->states) != 0)  ||
         (d_parsegen_lr_internal_vec_init(_build,
                                          &ielr.iso_next,
                                          4u,
                                          _lr0->states) != 0)  ||
         (d_parsegen_lr_internal_vec_init(_build,
                                          &ielr.iso_queued,
                                          1u,
                                          _lr0->states) != 0)  ||
         (d_parsegen_lr_internal_vec_init(_build,
                                          &ielr.iso_holds,
                                          (uint32_t)sizeof(void*),
                                          _lr0->states) != 0)  ||
         (d_parsegen_lr_internal_vec_init(_build,
                                          &ielr.queue,
                                          4u,
                                          _lr0->states) != 0) )
    {
        return -1;
    }

    memset(ielr.first_iso,
           0xFF,
           (size_t)_lr0->states * 4u);

    // the four phases in order
    if ( (d_internal_phase1(&ielr) != 0)  ||
         (d_internal_phase2(&ielr) != 0)  ||
         (d_internal_phase3(&ielr) != 0)  ||
         (d_internal_phase4(&ielr,
                            _split) != 0) )
    {
        return -1;
    }

    // a state left merged at the cap is warned of
    if (ielr.capped)
    {
        (void)d_parse_diag_emit(
            _build->diag,
            (int)D_PARSE_SEVERITY_WARNING,
            (uint16_t)D_PARSEGEN_DIAG_DOMAIN_FAMILY,
            (uint16_t)D_PARSEGEN_DIAG_FAMILY_SPLIT_CAPPED,
            d_parse_span_unknown(),
            "a state reached the cap on annotations and was left merged; "
            "its conflicts may include ones canonical LR(1) does not have");
    }

    return 0;
}
