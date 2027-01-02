/*******************************************************************************
* djinterp [parsegen]                                                lr_tables.c
*
*   d_parsegen_lr_build: the canonical grammar, the automaton and its
* lookaheads, made into tables; conflicts found, matched against the
* grammar's declarations, and reported. Also the tables' queries, their
* key, the check of tables against the grammar they are said to be for, and
* the family's stage.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/parsegen/c/lr_tables.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2027.01.01
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/parsegen/c/lr.h"  // corresponding header
// std
#include <stdbool.h>  // bool
#include <stdio.h>    // snprintf
#include <stdlib.h>   // bsearch, qsort, strtoul
#include <string.h>   // memcmp, memcpy, memset, strcmp, strlen
// djinterp
#include "./lr_internal.h"                             // the generator's state
#include "../../../../../inc/djinterp/c/util/dhash.h"  // d_hash_fnv1a64_u64


// D_INTERNAL_LR_MESSAGE
//   macro: the size of the buffer a conflict's report is composed in.
#define D_INTERNAL_LR_MESSAGE   4096u

// dj_parsegen_internal_lr_result
//   struct: what the build assembles before it is copied into the caller's
// arena.
struct dj_parsegen_internal_lr_result
{
    const struct dj_parsegen_lr_automaton* automaton;
    const struct dj_parsegen_lr_lalr*      lalr;
    const struct dj_parsegen_termset*      follow;
    uint32_t                               kind;
    uint32_t                               reserved;
    struct dj_parsegen_lr_vec              actions;
    uint32_t*                              action_index;
    struct dj_parsegen_lr_vec              conflicts;
};

/**
 * @brief The kind of tables the options ask for.
 *
 * @param[in] _options  the options; may be NULL.
 * @return The kind: D_PARSEGEN_LR_IELR when there are no options.
 */
static uint32_t
d_internal_kind(
    const struct dj_parsegen_lr_options* _options
)
{
    return (_options != NULL) ? _options->kind : D_PARSEGEN_LR_IELR;
}

/**
 * @brief Orders actions by terminal, kind, value, then length.
 *
 * @param[in] _left   one action.
 * @param[in] _right  the other.
 * @return Negative, zero or positive.
 */
static int
d_internal_compare_actions(
    const void* _left,
    const void* _right
)
{
    const struct dj_parsegen_action* const a =
        (const struct dj_parsegen_action*)_left;
    const struct dj_parsegen_action* const b =
        (const struct dj_parsegen_action*)_right;

    // by terminal first
    if (a->terminal != b->terminal)
    {
        return (a->terminal < b->terminal) ? -1 : 1;
    }

    // then by kind: shift, reduce, accept
    if (a->kind != b->kind)
    {
        return (a->kind < b->kind) ? -1 : 1;
    }

    // then by value
    if (a->value != b->value)
    {
        return (a->value < b->value) ? -1 : 1;
    }

    return (a->length < b->length) ? -1 : ((a->length > b->length) ? 1 : 0);
}

/**
 * @brief Appends one action.
 *
 * @param[in,out] _build     the generation.
 * @param[in,out] _actions   the actions being collected.
 * @param[in]     _terminal  its terminal.
 * @param[in]     _kind      a dj_parsegen_action_kind.
 * @param[in]     _value     its state, production or start.
 * @param[in]     _length    a reduction's length.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_internal_add_action(
    struct dj_parsegen_lr_build* _build,
    struct dj_parsegen_lr_vec*   _actions,
    uint32_t                     _terminal,
    uint32_t                     _kind,
    uint32_t                     _value,
    uint32_t                     _length
)
{
    struct dj_parsegen_action* const action = (struct dj_parsegen_action*)
        d_parsegen_lr_internal_vec_push(_build,
                                        _actions);

    if (!action)
    {
        return -1;
    }

    action->terminal = _terminal;
    action->kind     = (uint16_t)_kind;
    action->length   = (uint16_t)_length;
    action->value    = _value;

    return 0;
}

/**
 * @brief Adds a state's reductions: one per (item, terminal) where the item's
 *        rest is nullable and the terminal is in its lookahead.
 *
 * @param[in,out] _build    the generation.
 * @param[in]     _lalr     the lookaheads.
 * @param[in]     _state    the state.
 * @param[in,out] _from     in, where the state's lookback entries begin; out,
 *                          where the next state's do.
 * @param[in,out] _set      scratch.
 * @param[in,out] _actions  the actions being collected.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_internal_reductions(
    struct dj_parsegen_lr_build*      _build,
    const struct dj_parsegen_lr_lalr* _lalr,
    uint32_t                          _state,
    uint32_t*                         _from,
    struct dj_parsegen_termset*       _set,
    struct dj_parsegen_lr_vec*        _actions
)
{
    const struct dj_parsegen_lr_grammar* const g = &_build->g;
    uint32_t at = *_from;

    // each item of the state that has lookback entries
    while ( (at < _lalr->lookback_count)            &&
            (_lalr->lookback[at].state == _state)   )
    {
        const uint32_t item = _lalr->lookback[at].item;
        const uint32_t prod = g->item_production[item];

        d_parsegen_termset_clear(_set);

        // the item's lookahead: the FOLLOW of every goto it looks back to
        for (;
             ( (at < _lalr->lookback_count)           &&
               (_lalr->lookback[at].state == _state)  &&
               (_lalr->lookback[at].item == item) );
             at++)
        {
            (void)d_parsegen_termset_unite(
                _set,
                &_lalr->follow[_lalr->lookback[at].goto_index]);
        }

        // only complete items reduce, and $accept's productions accept instead
        if ( (!g->item_rest_nullable[item])     ||
             (prod < g->start_count)            )
        {
            continue;
        }

        // a reduction on each terminal of the lookahead
        for (uint32_t t = d_parsegen_termset_next(_set,
                                                  0u);
             t != D_PARSEGEN_TERMSET_NONE;
             t = d_parsegen_termset_next(_set,
                                         t + 1u))
        {
            if (d_internal_add_action(
                    _build,
                    _actions,
                    t,
                    (uint32_t)D_PARSEGEN_ACTION_REDUCE,
                    prod,
                    item - g->item_base[prod]) != 0)
            {
                return -1;
            }
        }
    }

    *_from = at;

    return 0;
}

/**
 * @brief Adds one state's reductions for SLR(1) or LR(0): every item of its
 *        closure whose rest is nullable reduces on its rule's FOLLOW set, or
 *        on every terminal.
 *
 * @param[in,out] _build    the generation.
 * @param[in]     _result   what is assembled: its automaton and FOLLOW sets,
 *                          which are NULL for LR(0).
 * @param[in]     _state    the state.
 * @param[in,out] _actions  the actions being collected.
 * @return 0 on success; -1 when the arena refused.
 *
 * The closure is made again here, since the automaton keeps only kernels. It
 * is counted against the item cap alone, as the automaton already passed it.
 */
static int
d_internal_reduce_on(
    struct dj_parsegen_lr_build*                 _build,
    const struct dj_parsegen_internal_lr_result* _result,
    uint32_t                                     _state,
    struct dj_parsegen_lr_vec*                   _actions
)
{
    const struct dj_parsegen_lr_grammar* const g = &_build->g;
    const uint32_t seen = _build->items_seen;

    _build->items_seen = 0u;

    if (d_parsegen_lr_internal_closure(_build,
                                       _result->automaton,
                                       _state) != 0)
    {
        return -1;
    }

    _build->items_seen = seen;

    // each complete item of the state's closure
    for (uint32_t at = 0u; at < _build->closure.count; at++)
    {
        const uint32_t item = ((const uint32_t*)_build->closure.data)[at];
        const uint32_t prod = g->item_production[item];
        const struct dj_parsegen_termset* const on =
            (_result->follow != NULL)
            ? &_result->follow[g->lhs[prod] - g->terminals]
            : NULL;

        // only complete items reduce, and $accept's productions accept instead
        if ( (!g->item_rest_nullable[item])     ||
             (prod < g->start_count)            )
        {
            continue;
        }

        // on the left-hand side's FOLLOW for SLR(1), on every terminal for
        // LR(0)
        for (uint32_t term = (on != NULL) ? d_parsegen_termset_next(on,
                                                                    0u)
                                          : 0u;
             term < g->terminals;
             term = (on != NULL) ? d_parsegen_termset_next(on,
                                                           term + 1u)
                                 : term + 1u)
        {
            if (d_internal_add_action(
                    _build,
                    _actions,
                    term,
                    (uint32_t)D_PARSEGEN_ACTION_REDUCE,
                    prod,
                    item - g->item_base[prod]) != 0)
            {
                return -1;
            }
        }
    }

    return 0;
}

/**
 * @brief Every state's actions: shifts, accepts and reductions, sorted per
 *        state.
 *
 * @param[in,out] _build   the generation.
 * @param[in,out] _result  in, the automaton and its lookaheads - LALR(1)'s,
 *                         FOLLOW sets, or neither for LR(0); out, the actions
 *                         and their index.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_internal_actions(
    struct dj_parsegen_lr_build*           _build,
    struct dj_parsegen_internal_lr_result* _result
)
{
    const struct dj_parsegen_lr_automaton* const a       = _result->automaton;
    const uint32_t* const                        index   =
        (const uint32_t*)a->trans_index.data;
    const uint32_t* const                        symbols =
        (const uint32_t*)a->trans_symbol.data;
    const uint32_t* const                        targets =
        (const uint32_t*)a->trans_target.data;
    struct dj_parsegen_termset                   set     = {0};
    uint32_t                                     from    = 0u;

    _result->action_index =
        (uint32_t*)d_parsegen_lr_internal_alloc(_build,
                                                a->states + 1u,
                                                4u);

    if ( (!_result->action_index)                              ||
         (d_parsegen_termset_alloc(&set,
                                   _build->scratch,
                                   _build->g.terminals) != 0)  ||
         (d_parsegen_lr_internal_vec_init(
              _build,
              &_result->actions,
              (uint32_t)sizeof(struct dj_parsegen_action),
              1024u) != 0) )
    {
        return -1;
    }

    // each state's actions: shifts, accepts, then reductions, sorted
    for (uint32_t state = 0u; state < a->states; state++)
    {
        const uint32_t begin = _result->actions.count;

        // a shift on each terminal transition
        for (uint32_t at = index[state];
             ( (at < index[state + 1u]) &&
               (symbols[at] < _build->g.terminals) );
             at++)
        {
            if (d_internal_add_action(
                    _build,
                    &_result->actions,
                    symbols[at],
                    (uint32_t)D_PARSEGEN_ACTION_SHIFT,
                    targets[at],
                    0u) != 0)
            {
                return -1;
            }
        }

        // the end of input accepts in a start's accepting state
        for (uint32_t k = 0u; k < _build->g.start_count; k++)
        {
            if ( (a->accept_state[k] == state) &&
                 (d_internal_add_action(
                      _build,
                      &_result->actions,
                      D_PARSEGEN_LR_END,
                      (uint32_t)D_PARSEGEN_ACTION_ACCEPT,
                      k,
                      1u) != 0) )
            {
                return -1;
            }
        }

        // LALR(1) and IELR(1) reduce on their lookaheads
        if ( (_result->lalr != NULL) &&
             (d_internal_reductions(_build,
                                    _result->lalr,
                                    state,
                                    &from,
                                    &set,
                                    &_result->actions) != 0) )
        {
            return -1;
        }

        // SLR(1) and LR(0) on FOLLOW or on everything
        if ( (_result->lalr == NULL) &&
             (d_internal_reduce_on(_build,
                                   _result,
                                   state,
                                   &_result->actions) != 0) )
        {
            return -1;
        }

        qsort((struct dj_parsegen_action*)_result->actions.data + begin,
              _result->actions.count - begin,
              sizeof(struct dj_parsegen_action),
              d_internal_compare_actions);

        _result->action_index[state + 1u] = _result->actions.count;
    }

    return 0;
}

/**
 * @brief Whether an action takes part in conflicts: a shift, an accept, or a
 *        reduction of a whole right-hand side.
 *
 * @param[in] _g       the canonical grammar.
 * @param[in] _action  the action.
 * @return 1 if it does; 0 for a right-nulled reduction.
 */
static int
d_internal_standard(
    const struct dj_parsegen_lr_grammar* _g,
    const struct dj_parsegen_action*     _action
)
{
    // only a reduction can stop short of its production's length
    if (_action->kind != (uint16_t)D_PARSEGEN_ACTION_REDUCE)
    {
        return 1;
    }

    return ((uint32_t)_action->length ==
            _g->rhs_index[_action->value + 1u] -
            _g->rhs_index[_action->value])
           ? 1
           : 0;
}

/**
 * @brief Records the conflicts among one state's standard actions on one
 *        terminal: each reduction against the shift or accept, and each pair of
 *        reductions.
 *
 * @param[in,out] _build    the generation.
 * @param[in,out] _result   the result; its conflicts grow.
 * @param[in]     _state    the state.
 * @param[in]     _actions  the state's actions on the terminal.
 * @param[in]     _count    how many.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_internal_pairs(
    struct dj_parsegen_lr_build*           _build,
    struct dj_parsegen_internal_lr_result* _result,
    uint32_t                               _state,
    const struct dj_parsegen_action*       _actions,
    uint32_t                               _count
)
{
    // every pair of the terminal's actions
    for (uint32_t i = 0u; i < _count; i++)
    {
        for (uint32_t j = i + 1u; j < _count; j++)
        {
            const struct dj_parsegen_action* const a = &_actions[i];
            const struct dj_parsegen_action* const b = &_actions[j];

            // a reduction that stops short is a marker, not an action to weigh
            if ( (!d_internal_standard(&_build->g,
                                       a)) ||
                 (!d_internal_standard(&_build->g,
                                       b)) )
            {
                continue;
            }

            struct dj_parsegen_conflict* const conflict =
                (struct dj_parsegen_conflict*)
                d_parsegen_lr_internal_vec_push(_build,
                                                &_result->conflicts);

            if (!conflict)
            {
                return -1;
            }

            const int a_reduces =
                (a->kind == (uint16_t)D_PARSEGEN_ACTION_REDUCE);
            const int b_reduces =
                (b->kind == (uint16_t)D_PARSEGEN_ACTION_REDUCE);

            // a shift sorts before a reduction and an accept after one, so
            // which is the reduction is asked, not assumed
            conflict->state    = _state;
            conflict->terminal = a->terminal;
            conflict->first    = a_reduces ? a->value : b->value;
            conflict->second   = ( (a_reduces) &&
                                   (b_reduces) )
                                 ? b->value
                                 : D_PARSEGEN_LR_NONE;
            conflict->declared = D_PARSEGEN_LR_NONE;
            conflict->own      = 1u;
        }
    }

    return 0;
}

/**
 * @brief Finds every conflict of the tables.
 *
 * @param[in,out] _build   the generation.
 * @param[in,out] _result  the result, its actions built; its conflicts are
 *                         filled.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_internal_conflicts(
    struct dj_parsegen_lr_build*           _build,
    struct dj_parsegen_internal_lr_result* _result
)
{
    const struct dj_parsegen_action* const actions =
        (const struct dj_parsegen_action*)_result->actions.data;

    if (d_parsegen_lr_internal_vec_init(
            _build,
            &_result->conflicts,
            (uint32_t)sizeof(struct dj_parsegen_conflict),
            64u) != 0)
    {
        return -1;
    }

    // each state's actions, a terminal's at a time
    for (uint32_t state = 0u; state < _result->automaton->states; state++)
    {
        uint32_t at = _result->action_index[state];

        // each run of one terminal's actions
        while (at < _result->action_index[state + 1u])
        {
            uint32_t end = at;

            // the run's end
            while ( (end < _result->action_index[state + 1u]) &&
                    (actions[end].terminal == actions[at].terminal) )
            {
                end++;
            }

            // two or more actions on one terminal conflict
            if ( (end - at >= 2u) &&
                 (d_internal_pairs(_build,
                                   _result,
                                   state,
                                   &actions[at],
                                   end - at) != 0)        )
            {
                return -1;
            }

            at = end;
        }
    }

    return 0;
}

/**
 * @brief The automaton and the lookaheads the kind asks for: LALR(1)'s over
 *        the LR(0) automaton, and for IELR(1) again over the split one;
 *        FOLLOW sets for SLR(1); nothing more for LR(0).
 *
 * @param[in,out] _build   the generation; its canonical grammar is built.
 * @param[out]    _lr0     receives the LR(0) automaton.
 * @param[out]    _split   receives IELR(1)'s automaton, for that kind.
 * @param[out]    _lalr    receives LALR(1)'s lookaheads, for those kinds.
 * @param[in,out] _result  in, its kind; out, the automaton and lookaheads to
 *                         build actions from.
 * @return 0 on success; -1 on failure, reported.
 */
static int
d_internal_lookaheads(
    struct dj_parsegen_lr_build*           _build,
    struct dj_parsegen_lr_automaton*       _lr0,
    struct dj_parsegen_lr_automaton*       _split,
    struct dj_parsegen_lr_lalr*            _lalr,
    struct dj_parsegen_internal_lr_result* _result
)
{
    if (d_parsegen_lr_internal_lr0(_build,
                                   _lr0) != 0)
    {
        return -1;
    }

    struct dj_parsegen_termset* follow = NULL;

    _result->automaton = _lr0;

    // the automaton and its lookaheads, by kind
    switch (_result->kind)
    {
        case D_PARSEGEN_LR_IELR:
            // IELR splits the LR(0) automaton and takes LALR(1) lookaheads
            // over the result
            if ( (d_parsegen_lr_internal_lalr(_build,
                                              _lr0,
                                              _lalr) != 0)   ||
                 (d_parsegen_lr_internal_ielr(_build,
                                              _lr0,
                                              _lalr,
                                              _split) != 0)  ||
                 (d_parsegen_lr_internal_lalr(_build,
                                              _split,
                                              _lalr) != 0) )
            {
                return -1;
            }

            _result->automaton = _split;
            _result->lalr      = _lalr;

            return 0;

        case D_PARSEGEN_LR_LALR:
            _result->lalr = _lalr;

            return d_parsegen_lr_internal_lalr(_build,
                                               _lr0,
                                               _lalr);

        case D_PARSEGEN_LR_SLR:
            // SLR(1) needs FOLLOW
            if (d_parsegen_lr_internal_follow(_build,
                                              &follow) != 0)
            {
                return -1;
            }

            _result->follow = follow;

            return 0;

        default:
            return 0;
    }
}

/**
 * @brief Orders conflicts by state, terminal, then their two actions.
 *
 * @param[in] _left   one conflict.
 * @param[in] _right  the other.
 * @return Negative, zero or positive.
 */
static int
d_internal_compare_conflicts(
    const void* _left,
    const void* _right
)
{
    const struct dj_parsegen_conflict* const a =
        (const struct dj_parsegen_conflict*)_left;
    const struct dj_parsegen_conflict* const b =
        (const struct dj_parsegen_conflict*)_right;

    // by state first
    if (a->state != b->state)
    {
        return (a->state < b->state) ? -1 : 1;
    }

    // then by terminal
    if (a->terminal != b->terminal)
    {
        return (a->terminal < b->terminal) ? -1 : 1;
    }

    // then by the first action
    if (a->first != b->first)
    {
        return (a->first < b->first) ? -1 : 1;
    }

    return (a->second < b->second) ? -1 : ((a->second > b->second) ? 1 : 0);
}

/**
 * @brief Indexes IELR(1)'s conflicts by the LR(0) cores of their states, so
 *        that each of another kind's conflicts is found by halving.
 *
 * @param[in,out] _build  the generation, whose arena holds the index.
 * @param[in]     _exact  IELR(1)'s automaton and conflicts.
 * @return The index: a copy of each conflict, its state replaced by its core,
 *         sorted; NULL when the arena refused.
 *
 * A split state's conflicts and its core's are the same conflict, so a
 * search by core finds the conflict in whichever split state has it.
 */
static struct dj_parsegen_conflict*
d_internal_conflict_index(
    struct dj_parsegen_lr_build*                 _build,
    const struct dj_parsegen_internal_lr_result* _exact
)
{
    const uint32_t                           count = _exact->conflicts.count;
    const struct dj_parsegen_conflict* const found =
        (const struct dj_parsegen_conflict*)_exact->conflicts.data;
    struct dj_parsegen_conflict* const       index =
        (struct dj_parsegen_conflict*)d_arena_allocate_array(
            _build->arena,
            (count > 0u) ? count : 1u,
            sizeof(struct dj_parsegen_conflict),
            sizeof(uint64_t));

    // the arena refused
    if (!index)
    {
        return NULL;
    }

    // each conflict, under its state's core
    for (uint32_t at = 0u; at < count; at++)
    {
        index[at]       = found[at];
        index[at].state = _exact->automaton->core[found[at].state];
    }

    qsort(index,
          count,
          sizeof(struct dj_parsegen_conflict),
          d_internal_compare_conflicts);

    return index;
}

/**
 * @brief Marks which of LR(0), SLR(1) or LALR(1) tables' conflicts are the
 *        grammar's own, by building IELR(1)'s, which are canonical LR(1)'s.
 *
 * @param[in,out] _build   the generation.
 * @param[in,out] _result  the tables being assembled; their conflicts' `own`
 *                         is set.
 *
 * The second build is silent and has a budget of its own. When it cannot
 * finish - a cap reached, or the arena spent - every conflict stays the
 * grammar's, which is the safe reading: none is waved through.
 */
static void
d_internal_exact(
    struct dj_parsegen_lr_build*           _build,
    struct dj_parsegen_internal_lr_result* _result
)
{
    // IELR(1)'s conflicts are the grammar's own already, and no conflict needs
    // no comparison
    if ( (_result->kind == D_PARSEGEN_LR_IELR) ||
         (_result->conflicts.count == 0u)      )
    {
        return;
    }

    struct dj_parsegen_internal_lr_result exact = {0};
    struct dj_parsegen_lr_automaton       lr0   = {0};
    struct dj_parsegen_lr_automaton       split = {0};
    struct dj_parsegen_lr_lalr            lalr  = {0};
    struct dj_parse_diag_sink* const      diag  = _build->diag;
    const uint32_t                        seen  = _build->items_seen;
    struct dj_parsegen_conflict* const    list  =
        (struct dj_parsegen_conflict*)_result->conflicts.data;

    memset(&exact,
           0,
           sizeof(exact));
    exact.kind         = D_PARSEGEN_LR_IELR;
    _build->diag       = NULL;
    _build->items_seen = 0u;

    const int built =
        ( (d_internal_lookaheads(_build,
                                 &lr0,
                                 &split,
                                 &lalr,
                                 &exact) == 0)  &&
          (d_internal_actions(_build,
                              &exact) == 0)     &&
          (d_internal_conflicts(_build,
                                &exact) == 0) );

    _build->diag       = diag;
    _build->items_seen = seen;

    // IELR(1)'s conflicts, indexed once; a conflict's state is its own core
    // in the LR(0) numbering the other kinds share
    const struct dj_parsegen_conflict* const index =
        (built) ? d_internal_conflict_index(_build,
                                            &exact)
                : NULL;

    // each conflict, marked by whether IELR(1) has it; without the index,
    // which the arena refused, each stays the grammar's, as when the build
    // does not finish
    for (uint32_t at = 0u;
         ( (index != NULL) &&
           (at < _result->conflicts.count) );
         at++)
    {
        list[at].own = (uint32_t)(bsearch(&list[at],
                                          index,
                                          exact.conflicts.count,
                                          sizeof(struct dj_parsegen_conflict),
                                          d_internal_compare_conflicts) !=
                                  NULL);
    }

    return;
}

/**
 * @brief Copies an array into the tables' arena.
 *
 * @param[in,out] _build   the generation.
 * @param[in]     _data    the array; may be NULL with a count of 0.
 * @param[in]     _count   its entries.
 * @param[in]     _stride  the size of one.
 * @return The copy, or NULL when the arena refused - reported.
 */
static void*
d_internal_copy(
    struct dj_parsegen_lr_build* _build,
    const void*                  _data,
    uint32_t                     _count,
    uint32_t                     _stride
)
{
    void* const copy = d_arena_allocate_array(_build->arena,
                                              (_count > 0u) ? _count : 1u,
                                              _stride,
                                              sizeof(uint64_t));

    if (!copy)
    {
        (void)d_parsegen_lr_internal_fail(
            _build,
            (int)D_PARSEGEN_DIAG_FAMILY_NO_MEMORY,
            "the arena refused the tables' storage");

        return NULL;
    }

    if (_count > 0u)
    {
        memcpy(copy,
               _data,
               (size_t)_count * (size_t)_stride);
    }

    return copy;
}

/**
 * @brief Copies the kernels and gotos of the automaton into the tables, kernels
 *        as (production, dot) items.
 *
 * @param[in,out] _build   the generation.
 * @param[in]     _a       the automaton.
 * @param[in,out] _tables  the tables being filled.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_internal_structure(
    struct dj_parsegen_lr_build*           _build,
    const struct dj_parsegen_lr_automaton* _a,
    struct dj_parsegen_tables*             _tables
)
{
    const struct dj_parsegen_lr_grammar* const g          = &_build->g;
    const uint32_t* const                      tindex     =
        (const uint32_t*)_a->trans_index.data;
    const uint32_t* const                      syms       =
        (const uint32_t*)_a->trans_symbol.data;
    const uint32_t* const                      tgts       =
        (const uint32_t*)_a->trans_target.data;
    struct dj_parsegen_item* const             items      =
        (struct dj_parsegen_item*)d_arena_allocate_array(
            _build->arena,
            _a->kernel.count + 1u,
            sizeof(struct dj_parsegen_item),
            8u);
    uint32_t* const                            goto_index =
        (uint32_t*)d_arena_allocate_array(_build->arena,
                                          _a->states + 1u,
                                          4u,
                                          8u);
    struct dj_parsegen_goto* const             gotos      =
        (struct dj_parsegen_goto*)d_arena_allocate_array(
            _build->arena,
            _a->gotos + 1u,
            sizeof(struct dj_parsegen_goto),
            8u);

    if ( (!items)       ||
         (!goto_index)  ||
         (!gotos) )
    {
        return d_parsegen_lr_internal_fail(
                   _build,
                   (int)D_PARSEGEN_DIAG_FAMILY_NO_MEMORY,
                   "the arena refused the tables' storage");
    }

    // the kernel items as production and dot
    for (uint32_t at = 0u; at < _a->kernel.count; at++)
    {
        const uint32_t item = ((const uint32_t*)_a->kernel.data)[at];

        items[at].production = g->item_production[item];
        items[at].dot        = item - g->item_base[items[at].production];
    }

    goto_index[0] = 0u;

    // the gotos: each nonterminal transition, numbered in order
    for (uint32_t state = 0u, count = 0u; state < _a->states; state++)
    {
        // each transition out of the state
        for (uint32_t at = tindex[state]; at < tindex[state + 1u]; at++)
        {
            // a nonterminal's transition is a goto
            if (syms[at] >= g->terminals)
            {
                gotos[count].symbol  = syms[at];
                gotos[count++].state = tgts[at];
            }
        }

        goto_index[state + 1u] = count;
    }

    _tables->kernels      = items;
    _tables->goto_index   = goto_index;
    _tables->gotos        = gotos;
    _tables->kernel_index =
        (const uint32_t*)d_internal_copy(_build,
                                         _a->kernel_index.data,
                                         _a->states + 1u,
                                         4u);

    return (_tables->kernel_index != NULL) ? 0 : -1;
}

/**
 * @brief Copies the grammar's arrays into the tables: names, symbols,
 *        productions and start symbols.
 *
 * @param[in,out] _build   the generation.
 * @param[in,out] _tables  the tables being filled.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_internal_copy_grammar(
    struct dj_parsegen_lr_build* _build,
    struct dj_parsegen_tables*   _tables
)
{
    const struct dj_parsegen_lr_grammar* const g = &_build->g;
    struct dj_parsegen_tables* const           t = _tables;
    const uint32_t                             P = g->productions;

    t->names               =
        (const char*)d_internal_copy(_build,
                                     g->names,
                                     g->names_size,
                                     1u);
    t->symbol_name         =
        (const uint32_t*)d_internal_copy(_build,
                                         g->name,
                                         g->symbols,
                                         4u);
    t->symbol_flags        =
        (const uint8_t*)d_internal_copy(_build,
                                        g->flags,
                                        g->symbols,
                                        1u);
    t->production_lhs      =
        (const uint32_t*)d_internal_copy(_build,
                                         g->lhs,
                                         P,
                                         4u);
    t->production_rhs      =
        (const uint32_t*)d_internal_copy(_build,
                                         g->rhs_index,
                                         P + 1u,
                                         4u);
    t->rhs                 =
        (const uint32_t*)d_internal_copy(_build,
                                         g->rhs,
                                         g->rhs_index[P],
                                         4u);
    t->production_handle   =
        (const uint32_t*)d_internal_copy(_build,
                                         g->handle,
                                         P,
                                         4u);
    t->production_priority =
        (const int32_t*)d_internal_copy(_build,
                                        g->priority,
                                        P,
                                        4u);
    t->production_offset   =
        (const uint32_t*)d_internal_copy(_build,
                                         g->offset,
                                         P,
                                         4u);
    t->production_length   =
        (const uint32_t*)d_internal_copy(_build,
                                         g->length,
                                         P,
                                         4u);
    t->production_source   =
        (const uint32_t*)d_internal_copy(_build,
                                         g->source,
                                         P,
                                         4u);
    t->start_symbol        =
        (const uint32_t*)d_internal_copy(_build,
                                         g->start_symbol,
                                         g->start_count,
                                         4u);

    // every copy must have been made
    return ( (t->names != NULL)                &&
             (t->symbol_name != NULL)          &&
             (t->symbol_flags != NULL)         &&
             (t->production_lhs != NULL)       &&
             (t->production_rhs != NULL)       &&
             (t->rhs != NULL)                  &&
             (t->production_handle != NULL)    &&
             (t->production_priority != NULL)  &&
             (t->production_offset != NULL)    &&
             (t->production_length != NULL)    &&
             (t->production_source != NULL)    &&
             (t->start_symbol != NULL) )
           ? 0
           : -1;
}

/**
 * @brief Copies everything the tables hold into the caller's arena.
 *
 * @param[in,out] _build      the generation.
 * @param[in]     _result     the assembled actions and conflicts.
 * @param[out]    _tables     receives the tables.
 * @param[out]    _conflicts  receives the tables' conflicts, writable, for
 *                            matching.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_internal_finalize(
    struct dj_parsegen_lr_build*                 _build,
    const struct dj_parsegen_internal_lr_result* _result,
    struct dj_parsegen_tables**                  _tables,
    struct dj_parsegen_conflict**                _conflicts
)
{
    const struct dj_parsegen_lr_grammar* const   g = &_build->g;
    const struct dj_parsegen_lr_automaton* const a = _result->automaton;
    struct dj_parsegen_tables* const             t =
        (struct dj_parsegen_tables*)d_internal_copy(
            _build,
            NULL,
            0u,
            (uint32_t)sizeof(*t));
    const uint32_t                               P = g->productions;

    if (!t)
    {
        return -1;
    }

    memset(t,
           0,
           sizeof(*t));

    t->grammar_hash     = g->hash;
    t->key              = d_parsegen_tables_key(g->hash,
                                                _build->options);
    t->kind             = _result->kind;
    t->terminal_count   = g->terminals;
    t->symbol_count     = g->symbols;
    t->production_count = P;
    t->state_count      = a->states;
    t->start_count      = g->start_count;
    t->conflict_count   = _result->conflicts.count;
    t->names_size       = g->names_size;
    t->flags            = (g->bytemap != NULL) ? D_PARSEGEN_TABLES_BYTES : 0u;

    const int copied = d_internal_copy_grammar(_build,
                                               t);

    t->start_state         =
        (const uint32_t*)d_internal_copy(_build,
                                         a->start_state,
                                         g->start_count,
                                         4u);
    t->accept_state        =
        (const uint32_t*)d_internal_copy(_build,
                                         a->accept_state,
                                         g->start_count,
                                         4u);
    t->action_index        =
        (const uint32_t*)d_internal_copy(_build,
                                         _result->action_index,
                                         a->states + 1u,
                                         4u);
    t->actions             = (const struct dj_parsegen_action*)
                             d_internal_copy(
                                 _build,
                                 _result->actions.data,
                                 _result->actions.count,
                                 (uint32_t)sizeof(struct dj_parsegen_action));
    t->bytemap             = (g->bytemap != NULL)
                             ? (const uint16_t*)d_internal_copy(
                                   _build,
                                   g->bytemap,
                                   256u,
                                   2u)
                             : NULL;
    *_conflicts            = (struct dj_parsegen_conflict*)
                             d_internal_copy(
                                 _build,
                                 _result->conflicts.data,
                                 _result->conflicts.count,
                                 (uint32_t)sizeof(
                                     struct dj_parsegen_conflict));
    t->conflicts           = *_conflicts;

    // every copy must have been made, and the structure with them
    if ( (copied != 0)       ||
         (!t->start_state)   ||
         (!t->accept_state)  ||
         (!t->action_index)  ||
         (!t->actions)       ||
         (!*_conflicts)      ||
         ( (g->bytemap != NULL) &&
           (!t->bytemap) )   ||
         (d_internal_structure(_build,
                               a,
                               t) != 0) )
    {
        return -1;
    }

    *_tables = t;

    return 0;
}

// dj_parsegen_internal_lr_declared
//   struct: a declaration as conflicts are matched to it: the next one on its
// terminal, D_PARSEGEN_LR_NONE after the last; the handles of the productions
// it names, D_PARSEGEN_LR_NONE for one it names by its text; and whether a
// conflict has answered it.
struct dj_parsegen_internal_lr_declared
{
    uint32_t next;
    uint32_t handle[2];
    uint32_t answered;
};

/**
 * @brief The handle a declaration's text names a production by, `\@handle`.
 *
 * @param[in] _text  the declaration's text.
 * @return the handle, or D_PARSEGEN_LR_NONE for a text that is no handle.
 */
static uint32_t
d_internal_declared_handle(
    const char* _text
)
{
    // a handle names a production by number
    if (_text[0] != '@')
    {
        return D_PARSEGEN_LR_NONE;
    }

    char*               end    = NULL;
    const unsigned long handle = strtoul(_text + 1,
                                         &end,
                                         10);

    return ( (end != NULL) &&
             (*end == '\0') ) ? (uint32_t)handle : D_PARSEGEN_LR_NONE;
}

/**
 * @brief Whether a declaration names a production: by its handle, or by its
 *        canonical text.
 *
 * @param[in] _tables      the tables.
 * @param[in] _handle      the handle it names, or D_PARSEGEN_LR_NONE.
 * @param[in] _text        its text.
 * @param[in] _production  the production.
 * @return 1 if it does; 0 otherwise.
 */
static int
d_internal_names_production(
    const struct dj_parsegen_tables* _tables,
    uint32_t                         _handle,
    const char*                      _text,
    uint32_t                         _production
)
{
    // by number
    if (_text[0] == '@')
    {
        return ( (_handle != D_PARSEGEN_LR_NONE) &&
                 (_tables->production_handle[_production] == _handle) );
    }

    char canonical[D_INTERNAL_LR_MESSAGE] = {0};

    (void)d_parsegen_lr_internal_production_text(_tables,
                                                 _production,
                                                 canonical,
                                                 sizeof(canonical));

    return (strcmp(canonical,
                   _text) == 0) ? 1 : 0;
}

/**
 * @brief Whether a declaration on a conflict's terminal expects the conflict.
 *
 * @param[in] _tables    the tables.
 * @param[in] _grammar   the lowered grammar, whose pool holds the declaration's
 *                       text.
 * @param[in] _expect    the declaration.
 * @param[in] _declared  the handles it names.
 * @param[in] _conflict  the conflict.
 * @return 1 if it does; 0 otherwise.
 */
static int
d_internal_matches(
    const struct dj_parsegen_tables*               _tables,
    const struct dj_parsegen_grammar*              _grammar,
    const struct dj_parsegen_expect*               _expect,
    const struct dj_parsegen_internal_lr_declared* _declared,
    const struct dj_parsegen_conflict*             _conflict
)
{
    const char* const first  = d_parse_pool_string(&_grammar->pool,
                                                   _expect->first);
    const char* const second = d_parse_pool_string(&_grammar->pool,
                                                   _expect->second);

    // a shift conflict matches a declaration with one production
    if (_conflict->second == D_PARSEGEN_LR_NONE)
    {
        return ( (_expect->second == D_PARSE_POOL_NONE)          &&
                 (d_internal_names_production(
                      _tables,
                      _declared->handle[0],
                      first,
                      _conflict->first))                         );
    }

    // a declaration with one production cannot match two reductions
    if (_expect->second == D_PARSE_POOL_NONE)
    {
        return 0;
    }

    return ( ( (d_internal_names_production(
                    _tables,
                    _declared->handle[0],
                    first,
                    _conflict->first)) &&
               (d_internal_names_production(
                    _tables,
                    _declared->handle[1],
                    second,
                    _conflict->second)) )                         ||
             ( (d_internal_names_production(
                    _tables,
                    _declared->handle[0],
                    first,
                    _conflict->second)) &&
               (d_internal_names_production(
                    _tables,
                    _declared->handle[1],
                    second,
                    _conflict->first)) )                          );
}

/**
 * @brief Each terminal's declarations, in the order the grammar gives them: a
 *        conflict is matched to those on its terminal alone.
 *
 * @param[in,out] _build     the generation.
 * @param[in]     _tables    the tables.
 * @param[out]    _first     receives each terminal's first, or
 *                           D_PARSEGEN_LR_NONE.
 * @param[out]    _declared  receives the declarations.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_internal_declared_by_terminal(
    struct dj_parsegen_lr_build*              _build,
    const struct dj_parsegen_tables*          _tables,
    uint32_t**                                _first,
    struct dj_parsegen_internal_lr_declared** _declared
)
{
    const struct dj_parsegen_grammar* const G    = _build->grammar;
    uint32_t                                size = 64u;

    // a table of names at most half full
    while (size < (_tables->terminal_count * 2u))
    {
        size *= 2u;
    }

    *_first    = (uint32_t*)d_parsegen_lr_internal_alloc(
                     _build,
                     _tables->terminal_count,
                     4u);
    *_declared = (struct dj_parsegen_internal_lr_declared*)
                 d_parsegen_lr_internal_alloc(
                     _build,
                     G->expect_count,
                     (uint32_t)sizeof(struct dj_parsegen_internal_lr_declared));

    uint32_t* const slots = (uint32_t*)d_parsegen_lr_internal_alloc(_build,
                                                                    size,
                                                                    4u);

    if ( (!*_first)     ||
         (!*_declared)  ||
         (!slots) )
    {
        return -1;
    }

    // each terminal by its name, one more than its number in a slot
    for (uint32_t t = 0u; t < _tables->terminal_count; t++)
    {
        uint32_t at = (uint32_t)d_hash_fnv1a64_text(
                          D_HASH_FNV1A64_BASIS,
                          d_parsegen_tables_symbol_name(_tables,
                                                        t)) & (size - 1u);

        // the next slot free
        while (slots[at] != 0u)
        {
            at = (at + 1u) & (size - 1u);
        }

        slots[at]    = t + 1u;
        (*_first)[t] = D_PARSEGEN_LR_NONE;
    }

    // each declaration, the last first, before those after it on its terminal
    for (uint32_t e = G->expect_count; e-- > 0u; )
    {
        struct dj_parsegen_internal_lr_declared* const d    = &(*_declared)[e];
        const char* const                              name =
            d_parse_pool_string(&G->pool,
                                G->expects[e].terminal);
        uint32_t                                       at   =
            (uint32_t)d_hash_fnv1a64_text(D_HASH_FNV1A64_BASIS,
                                          name) & (size - 1u);

        // the slot of its terminal, or a free one
        while ( (slots[at] != 0u) &&
                (strcmp(d_parsegen_tables_symbol_name(_tables,
                                                      slots[at] - 1u),
                        name) != 0) )
        {
            at = (at + 1u) & (size - 1u);
        }

        d->next      = D_PARSEGEN_LR_NONE;
        d->handle[0] = d_internal_declared_handle(
                           d_parse_pool_string(&G->pool,
                                               G->expects[e].first));
        d->handle[1] = (G->expects[e].second == D_PARSE_POOL_NONE)
                           ? D_PARSEGEN_LR_NONE
                           : d_internal_declared_handle(
                                 d_parse_pool_string(&G->pool,
                                                     G->expects[e].second));

        // on a terminal the tables have: before its others
        if (slots[at] != 0u)
        {
            d->next                   = (*_first)[slots[at] - 1u];
            (*_first)[slots[at] - 1u] = e;
        }
    }

    return 0;
}

/**
 * @brief Matches each conflict against the grammar's declarations, and warns of
 *        each declaration no conflict answers.
 *
 * @param[in,out] _build       the generation.
 * @param[in]     _tables      the tables.
 * @param[in,out] _conflicts   their conflicts, writable.
 * @param[out]    _undeclared  receives how many conflicts no declaration
 *                             expects.
 * @return 0 on success; -1 when the arena refused.
 */
static int
d_internal_declarations(
    struct dj_parsegen_lr_build*     _build,
    const struct dj_parsegen_tables* _tables,
    struct dj_parsegen_conflict*     _conflicts,
    uint32_t*                        _undeclared
)
{
    const struct dj_parsegen_grammar* const  G          = _build->grammar;
    uint32_t*                                first      = NULL;
    struct dj_parsegen_internal_lr_declared* declared   = NULL;
    uint32_t                                 undeclared = 0u;

    if (d_internal_declared_by_terminal(_build,
                                        _tables,
                                        &first,
                                        &declared) != 0)
    {
        return -1;
    }

    // each conflict of the grammar's own against the declarations
    for (uint32_t c = 0u; c < _tables->conflict_count; c++)
    {
        // a conflict only these tables make is no declaration's business
        if (!_conflicts[c].own)
        {
            continue;
        }

        uint32_t e = first[_conflicts[c].terminal];

        // the first declaration on its terminal that matches it
        while ( (e != D_PARSEGEN_LR_NONE) &&
                (!d_internal_matches(_tables,
                                     G,
                                     &G->expects[e],
                                     &declared[e],
                                     &_conflicts[c])) )
        {
            e = declared[e].next;
        }

        // one: answered
        if (e != D_PARSEGEN_LR_NONE)
        {
            _conflicts[c].declared = e;
            declared[e].answered   = 1u;
        }

        undeclared += (_conflicts[c].declared == D_PARSEGEN_LR_NONE) ? 1u
                                                                     : 0u;
    }

    // each declaration must match a conflict
    for (uint32_t e = 0u; e < G->expect_count; e++)
    {
        // a declaration that matched one is fine
        if (declared[e].answered != 0u)
        {
            continue;
        }

        char message[D_INTERNAL_LR_MESSAGE] = {0};

        (void)snprintf(message,
                       sizeof(message),
                       "the conflict declared between '%s' and '%s' on '%s' "
                       "no longer arises",
                       d_parse_pool_string(&G->pool,
                                           G->expects[e].first),
                       (G->expects[e].second != D_PARSE_POOL_NONE)
                       ? d_parse_pool_string(&G->pool,
                                             G->expects[e].second)
                       : "shift",
                       d_parse_pool_string(&G->pool,
                                           G->expects[e].terminal));

        (void)d_parse_diag_emit(_build->diag,
                                (int)D_PARSE_SEVERITY_WARNING,
                                (uint16_t)D_PARSEGEN_DIAG_DOMAIN_FAMILY,
                                (uint16_t)D_PARSEGEN_DIAG_FAMILY_EXPECTED_GONE,
                                d_parse_span_unknown(),
                                message);
    }

    *_undeclared = undeclared;

    return 0;
}

/**
 * @brief Searches for a conflict's counterexample and, when one is found,
 *        reports it as a continuation of the conflict's report.
 *
 * @param[in,out] _build     the generation.
 * @param[in]     _tables    the tables.
 * @param[in]     _conflict  the conflict.
 * @param[in]     _span      where the conflict's first production was
 *                           written.
 * @param[out]    _message   where the example is written.
 * @param[in]     _size      the room there.
 */
static void
d_internal_example(
    struct dj_parsegen_lr_build*     _build,
    const struct dj_parsegen_tables* _tables,
    uint32_t                         _conflict,
    struct dj_parse_span             _span,
    char*                            _message,
    size_t                           _size
)
{
    const struct dj_parsegen_lr_options* const options = _build->options;
    struct dj_parsegen_counterexample          example = {0};

#if (D_INTERNAL_ARENA_MARKS == 1)
    // each search's storage is given back once its example is written,
    // so a report of many conflicts needs the room of one search at once
    const struct dj_arena_mark mark = d_arena_mark_get(_build->scratch);
#endif  // D_INTERNAL_ARENA_MARKS

    if ( (d_parsegen_lr_counterexample(
              _tables,
              _conflict,
              (options != NULL) ? options->example_budget
                                : 0u,
              _build->scratch,
              &example) == 0)                             &&
         (example.found)                                  )
    {
        (void)d_parsegen_counterexample_render(
            _tables,
            &example,
            (options != NULL) ? options->example : NULL,
            (options != NULL) ? options->example_ctx : NULL,
            _message,
            _size);

        (void)d_parse_diag_emit_flagged(
            _build->diag,
            (int)D_PARSE_SEVERITY_NOTE,
            (uint16_t)D_PARSEGEN_DIAG_DOMAIN_FAMILY,
            (uint16_t)D_PARSEGEN_DIAG_FAMILY_EXAMPLE,
            (uint8_t)D_PARSE_DIAG_FLAG_CONTINUATION,
            _span,
            _message);
    }

#if (D_INTERNAL_ARENA_MARKS == 1)
    (void)d_arena_rewind(_build->scratch,
                         mark);
#endif  // D_INTERNAL_ARENA_MARKS

    return;
}

/**
 * @brief Reports every conflict: an undeclared one of the grammar's as an
 *        error with its counterexample after it, a declared one as a note, and
 *        one only the tables make as a warning.
 *
 * @param[in,out] _build   the generation.
 * @param[in]     _tables  the tables.
 */
static void
d_internal_report(
    struct dj_parsegen_lr_build*     _build,
    const struct dj_parsegen_tables* _tables
)
{
    const struct dj_parsegen_lr_options* const options = _build->options;
    const uint32_t                             flags   =
        (options != NULL) ? options->flags : 0u;

    char message[D_INTERNAL_LR_MESSAGE] = {0};

    // each conflict, reported by its kind
    for (uint32_t c = 0u; c < _tables->conflict_count; c++)
    {
        const struct dj_parsegen_conflict* const conflict =
            &_tables->conflicts[c];
        const int declared = (conflict->declared != D_PARSEGEN_LR_NONE);
        struct dj_parse_span span =
            d_parse_span_make(_tables->production_offset[conflict->first],
                              _tables->production_length[conflict->first]);

        // a declared conflict can be kept quiet
        if ( (declared) &&
             ((flags & D_PARSEGEN_LR_QUIET_DECLARED) != 0u) )
        {
            continue;
        }

        (void)d_parsegen_conflict_render(_tables,
                                         c,
                                         message,
                                         sizeof(message));

        // the tables' own conflict is a warning, and has no example to give
        if (!conflict->own)
        {
            (void)d_parse_diag_emit(
                _build->diag,
                (int)D_PARSE_SEVERITY_WARNING,
                (uint16_t)D_PARSEGEN_DIAG_DOMAIN_FAMILY,
                (uint16_t)D_PARSEGEN_DIAG_FAMILY_TABLE_CONFLICT,
                span,
                message);

            continue;
        }

        (void)d_parse_diag_emit(
            _build->diag,
            declared ? (int)D_PARSE_SEVERITY_NOTE
                     : (int)D_PARSE_SEVERITY_ERROR,
            (uint16_t)D_PARSEGEN_DIAG_DOMAIN_FAMILY,
            declared ? (uint16_t)D_PARSEGEN_DIAG_FAMILY_DECLARED
                     : (uint16_t)D_PARSEGEN_DIAG_FAMILY_CONFLICT,
            span,
            message);

        // an example only for an undeclared conflict, when examples are on
        if ( (!declared) &&
             ((flags & D_PARSEGEN_LR_NO_EXAMPLES) == 0u) )
        {
            d_internal_example(_build,
                               _tables,
                               c,
                               span,
                               message,
                               sizeof(message));
        }
    }

    return;
}

/**
 * @brief Fills a generation's working state from the caller's arguments.
 *
 * @param[in,out] _build    the generation.
 * @param[in]     _grammar  the lowered grammar.
 * @param[in]     _options  the options; may be NULL.
 * @param[in,out] _arena    the tables' arena.
 * @param[in,out] _scratch  the scratch arena; may be NULL for _arena.
 * @param[in,out] _diag     the sink.
 */
static void
d_internal_setup(
    struct dj_parsegen_lr_build*         _build,
    const struct dj_parsegen_grammar*    _grammar,
    const struct dj_parsegen_lr_options* _options,
    struct dj_arena*                     _arena,
    struct dj_arena*                     _scratch,
    struct dj_parse_diag_sink*           _diag
)
{
    memset(_build,
           0,
           sizeof(*_build));

    _build->grammar         = _grammar;
    _build->options         = _options;
    _build->arena           = _arena;
    _build->scratch         = (_scratch != NULL) ? _scratch : _arena;
    _build->diag            = _diag;
    _build->max_states      = ( (_options != NULL) &&
                                (_options->max_states > 0u) )
                              ? _options->max_states
                              : (uint32_t)D_PARSEGEN_LR_DEFAULT_STATES;
    _build->max_items       = ( (_options != NULL) &&
                                (_options->max_items > 0u) )
                              ? _options->max_items
                              : (uint32_t)D_PARSEGEN_LR_DEFAULT_ITEMS;
    _build->max_annotations = ( (_options != NULL) &&
                                (_options->max_annotations > 0u) )
                              ? _options->max_annotations
                              : (uint32_t)D_PARSEGEN_LR_DEFAULT_ANNOTATIONS;

    return;
}

/*
d_parsegen_lr_build
  The canonical grammar and the LR(0) automaton; the lookaheads the kind asks
for, with IELR's split automaton; then the actions, the conflicts, the tables
copied out of scratch into `_arena`, the declarations matched and the report
written. Only the tables reach `_arena`. An unknown kind is refused before any
of it.
*/
int
d_parsegen_lr_build(
    const struct dj_parsegen_grammar*    _grammar,
    const struct dj_parsegen_lr_options* _options,
    struct dj_arena*                     _arena,
    struct dj_arena*                     _scratch,
    const struct dj_parsegen_tables**    _tables,
    struct dj_parse_diag_sink*           _diag
)
{
    if ( (!_grammar)  ||
         (!_arena)    ||
         (!_tables) )
    {
        return -1;
    }

    struct dj_parsegen_lr_build           build     = {0};
    struct dj_parsegen_lr_automaton       lr0       = {0};
    struct dj_parsegen_lr_automaton       split     = {0};
    struct dj_parsegen_lr_lalr            lalr      = {0};
    struct dj_parsegen_internal_lr_result result    = {0};
    struct dj_parsegen_tables*            tables    = NULL;
    struct dj_parsegen_conflict*          conflicts = NULL;

    *_tables = NULL;
    memset(&result,
           0,
           sizeof(result));
    d_internal_setup(&build,
                     _grammar,
                     _options,
                     _arena,
                     _scratch,
                     _diag);

    result.kind = d_internal_kind(_options);

    // a kind past the last is no kind
    if (result.kind > D_PARSEGEN_LR_LR0)
    {
        return d_parsegen_lr_internal_fail(
                   &build,
                   (int)D_PARSEGEN_DIAG_FAMILY_BAD_OPTION,
                   "the options name no kind of LR table");
    }

    // the grammar, then the automaton and its lookaheads, then the actions and
    // their conflicts
    if ( (d_parsegen_lr_internal_grammar(&build) != 0)  ||
         (d_parsegen_lr_internal_vec_init(&build,
                                          &build.closure,
                                          4u,
                                          256u) != 0)   ||
         ((build.stamp = (uint32_t*)d_parsegen_lr_internal_alloc(
                             &build,
                             build.g.symbols - build.g.terminals,
                             4u)) == NULL)              ||
         (d_internal_lookaheads(&build,
                                &lr0,
                                &split,
                                &lalr,
                                &result) != 0)          ||
         (d_internal_actions(&build,
                             &result) != 0)             ||
         (d_internal_conflicts(&build,
                               &result) != 0)   )
    {
        return -1;
    }

    // which conflicts are the grammar's, for kinds weaker than IELR(1), but
    // where a parser that only reads asks to leave it out
    if ( (_options == NULL) ||
         (!(_options->flags & D_PARSEGEN_LR_NO_EXACT)) )
    {
        d_internal_exact(&build,
                         &result);
    }

    // the tables, in their final form
    if ( (d_internal_finalize(&build,
                              &result,
                              &tables,
                              &conflicts) != 0) ||
         (d_internal_declarations(&build,
                                  tables,
                                  conflicts,
                                  &tables->undeclared_count) != 0) )
    {
        return -1;
    }

    d_internal_report(&build,
                      tables);

    // an undeclared conflict fails the build unless it is not strict
    if ( (tables->undeclared_count > 0u)                   &&
         (_options != NULL)                                &&
         ((_options->flags & D_PARSEGEN_LR_STRICT) != 0u)  )
    {
        return -1;
    }

    *_tables = tables;

    return (tables->undeclared_count > 0u) ? -1 : 0;
}

/**
 * @brief Whether two arrays of 32-bit words are equal.
 *
 * @param[in] _a      one array; may be NULL when `_count` is 0.
 * @param[in] _b      the other; may be NULL when `_count` is 0.
 * @param[in] _count  the words in each.
 * @return true when every word is equal.
 */
static bool
d_internal_same_words(
    const void* _a,
    const void* _b,
    uint32_t    _count
)
{
    // nothing to compare is the same
    if (_count == 0u)
    {
        return true;
    }

    return ( (_a != NULL)  &&
             (_b != NULL)  &&
             (memcmp(_a,
                     _b,
                     (size_t)_count * 4u) == 0) );
}

/**
 * @brief Whether tables hold the canonical grammar's symbols, productions,
 *        start rules and byte map, field by field, as generation would have
 *        copied them.
 *
 * @param[in]  _tables  the tables.
 * @param[in]  _g       the canonical grammar.
 * @param[out] _what    receives, on a difference, what differs.
 * @return true when nothing differs.
 */
static bool
d_internal_same(
    const struct dj_parsegen_tables*     _tables,
    const struct dj_parsegen_lr_grammar* _g,
    const char**                         _what
)
{
    const uint32_t P     = _g->productions;
    const bool     bytes = ((_tables->flags & D_PARSEGEN_TABLES_BYTES) != 0u);

    *_what = "their counts";

    // another grammar, or another shape, is not the same
    if ( (_tables->grammar_hash != _g->hash)         ||
         (_tables->terminal_count != _g->terminals)  ||
         (_tables->symbol_count != _g->symbols)      ||
         (_tables->production_count != P)            ||
         (_tables->start_count != _g->start_count)   ||
         (_tables->names_size != _g->names_size)     ||
         (bytes != (_g->bytemap != NULL))            )
    {
        return false;
    }

    *_what = "their symbols";

    if ( ( (_g->names_size > 0u) &&
           (memcmp(_tables->names,
                   _g->names,
                   _g->names_size) != 0) )      ||
         (!d_internal_same_words(_tables->symbol_name,
                                 _g->name,
                                 _g->symbols))  ||
         (memcmp(_tables->symbol_flags,
                 _g->flags,
                 _g->symbols) != 0)             )
    {
        return false;
    }

    *_what = "their productions";

    // the productions, word by word
    if ( (!d_internal_same_words(_tables->production_lhs,
                                 _g->lhs,
                                 P))                 ||
         (!d_internal_same_words(_tables->production_rhs,
                                 _g->rhs_index,
                                 P + 1u))            ||
         (!d_internal_same_words(_tables->rhs,
                                 _g->rhs,
                                 _g->rhs_index[P]))  ||
         (!d_internal_same_words(_tables->production_handle,
                                 _g->handle,
                                 P))                 ||
         (!d_internal_same_words(_tables->production_priority,
                                 _g->priority,
                                 P))                 ||
         (!d_internal_same_words(_tables->production_offset,
                                 _g->offset,
                                 P))                 ||
         (!d_internal_same_words(_tables->production_length,
                                 _g->length,
                                 P))                 ||
         (!d_internal_same_words(_tables->production_source,
                                 _g->source,
                                 P))                 )
    {
        return false;
    }

    *_what = "their start rules";

    // and the starts
    if (!d_internal_same_words(_tables->start_symbol,
                               _g->start_symbol,
                               _g->start_count))
    {
        return false;
    }

    *_what = "their byte maps";

    return ( (!bytes)                                                  ||
             (memcmp(_tables->bytemap,
                     _g->bytemap,
                     256u * sizeof(uint16_t)) == 0)                    );
}

/*
d_parsegen_tables_check
  Builds the canonical grammar into scratch, as generation would, then compares
field by field: the counts and the digest, the names and symbol flags, every
production array, the start symbols and the byte map. The states are not
re-derived: that would cost what generating does.
*/
int
d_parsegen_tables_check(
    const struct dj_parsegen_tables*  _tables,
    const struct dj_parsegen_grammar* _grammar,
    struct dj_arena*                  _scratch,
    struct dj_parse_diag_sink*        _diag
)
{
    if ( (!_tables)   ||
         (!_grammar)  ||
         (!_scratch) )
    {
        return -1;
    }

    struct dj_parsegen_lr_build build       = {0};
    const char*                 what        = NULL;
    char                        message[96] = {0};

    d_internal_setup(&build,
                     _grammar,
                     NULL,
                     _scratch,
                     _scratch,
                     _diag);

    // the grammar the tables would be built from
    if (d_parsegen_lr_internal_grammar(&build) != 0)
    {
        return -1;
    }

    if (d_internal_same(_tables,
                        &build.g,
                        &what))
    {
        return 1;
    }

    (void)snprintf(message,
                   sizeof(message),
                   "the tables were not made for this grammar: %s differ",
                   what);
    (void)d_parsegen_lr_internal_fail(&build,
                                      (int)D_PARSEGEN_DIAG_FAMILY_STALE_TABLES,
                                      message);

    return 0;
}

/*
d_parsegen_tables_symbol_name
  An offset into the names pool.
*/
const char*
d_parsegen_tables_symbol_name(
    const struct dj_parsegen_tables* _tables,
    uint32_t                         _symbol
)
{
    if ( (!_tables)                            ||
         (_symbol >= _tables->symbol_count)    )
    {
        return "";
    }

    return _tables->names + _tables->symbol_name[_symbol];
}

/*
d_parsegen_tables_symbol
  $end and $accept by name first. Terminals and nonterminals are each sorted by
name after their first, so each half is bisected.
*/
uint32_t
d_parsegen_tables_symbol(
    const struct dj_parsegen_tables* _tables,
    const char*                      _name
)
{
    if ( (!_tables) ||
         (!_name)   )
    {
        return D_PARSEGEN_LR_NONE;
    }

    const uint32_t ranges[2][2] =
    {
        { 1u, _tables->terminal_count },
        { _tables->terminal_count + 1u, _tables->symbol_count }
    };

    // $end and $accept by name
    if (strcmp(_name,
               "$end") == 0)
    {
        return D_PARSEGEN_LR_END;
    }

    if (strcmp(_name,
               "$accept") == 0)
    {
        return _tables->terminal_count;
    }

    // the terminals, then the nonterminals: each half sorted by name
    for (uint32_t half = 0u; half < 2u; half++)
    {
        uint32_t low  = ranges[half][0];
        uint32_t high = ranges[half][1];

        // binary search over the half
        while (low < high)
        {
            const uint32_t mid   = low + ((high - low) / 2u);
            const int      order = strcmp(d_parsegen_tables_symbol_name(_tables,
                                                                        mid),
                                          _name);

            if (order == 0)
            {
                return mid;
            }

            if (order < 0)
            {
                low = mid + 1u;
            }
            else
            {
                high = mid;
            }
        }
    }

    return D_PARSEGEN_LR_NONE;
}

/*
d_parsegen_tables_terminal_of_byte
  One load from the byte map, where 0xFFFF marks a byte no class has.
*/
uint32_t
d_parsegen_tables_terminal_of_byte(
    const struct dj_parsegen_tables* _tables,
    unsigned char                    _byte
)
{
    if ( (!_tables)           ||
         (!_tables->bytemap)  ||
         (_tables->bytemap[_byte] == 0xFFFFu) )
    {
        return D_PARSEGEN_LR_NONE;
    }

    return _tables->bytemap[_byte];
}

/*
d_parsegen_tables_actions
  A state's actions are sorted by terminal: a bisection finds the first on
`_terminal`, and the run of them is counted.
*/
uint32_t
d_parsegen_tables_actions(
    const struct dj_parsegen_tables*  _tables,
    uint32_t                          _state,
    uint32_t                          _terminal,
    const struct dj_parsegen_action** _first
)
{
    if ( (!_tables) ||
         (_state >= _tables->state_count) )
    {
        return 0u;
    }

    uint32_t       low  = _tables->action_index[_state];
    uint32_t       high = _tables->action_index[_state + 1u];
    const uint32_t end  = high;

    // binary search for the state's first action on the terminal
    while (low < high)
    {
        const uint32_t mid = low + ((high - low) / 2u);

        if (_tables->actions[mid].terminal < _terminal)
        {
            low = mid + 1u;
        }
        else
        {
            high = mid;
        }
    }

    uint32_t count = 0u;

    // and the run of actions on it
    while ( (low + count < end)                                     &&
            (_tables->actions[low + count].terminal == _terminal)   )
    {
        count++;
    }

    if (_first != NULL)
    {
        *_first = &_tables->actions[low];
    }

    return count;
}

/*
d_parsegen_tables_goto
  A bisection of the state's gotos, which are sorted by symbol.
*/
uint32_t
d_parsegen_tables_goto(
    const struct dj_parsegen_tables* _tables,
    uint32_t                         _state,
    uint32_t                         _symbol
)
{
    if ( (!_tables) ||
         (_state >= _tables->state_count) )
    {
        return D_PARSEGEN_LR_NONE;
    }

    uint32_t low  = _tables->goto_index[_state];
    uint32_t high = _tables->goto_index[_state + 1u];

    // binary search over the state's gotos, sorted by symbol
    while (low < high)
    {
        const uint32_t mid = low + ((high - low) / 2u);

        if (_tables->gotos[mid].symbol == _symbol)
        {
            return _tables->gotos[mid].state;
        }

        if (_tables->gotos[mid].symbol < _symbol)
        {
            low = mid + 1u;
        }
        else
        {
            high = mid;
        }
    }

    return D_PARSEGEN_LR_NONE;
}

/*
d_parsegen_tables_rhs_length
  The difference of the production's two offsets into `rhs`.
*/
uint32_t
d_parsegen_tables_rhs_length(
    const struct dj_parsegen_tables* _tables,
    uint32_t                         _production
)
{
    if ( (!_tables) ||
         (_production >= _tables->production_count) )
    {
        return 0u;
    }

    return _tables->production_rhs[_production + 1u] -
           _tables->production_rhs[_production];
}

/*
d_parsegen_tables_key
  FNV-1a over the grammar's digest, the kind and each start's name, written
little-endian as identity.c writes its digests, so a key is the same on every
platform. Caps are not in it: a cap changes whether tables are made, never
which.
*/
uint64_t
d_parsegen_tables_key(
    uint64_t                             _grammar_hash,
    const struct dj_parsegen_lr_options* _options
)
{
    const uint32_t kind = d_internal_kind(_options);
    uint64_t       key  = d_hash_fnv1a64_fold(
                              d_hash_fnv1a64_u64(D_HASH_FNV1A64_BASIS,
                                                 _grammar_hash),
                              kind);

    // each start name, and a separator after it
    for (uint32_t index = 0u;
         ( (_options != NULL)          &&
           (_options->starts != NULL)  &&
           (index < _options->start_count) );
         index++)
    {
        key = d_hash_fnv1a64_fold(d_hash_fnv1a64_text(key,
                                                      _options->starts[index]),
                                  0xFFu);
    }

    return key;
}

/**
 * @brief The family's operations-table entry: tables are the plan.
 *
 * @param[in]     _ctx      unused.
 * @param[in]     _grammar  the lowered grammar.
 * @param[in]     _options  a dj_parsegen_lr_options, or NULL.
 * @param[in,out] _arena    where the tables are drawn from.
 * @param[out]    _plan     receives the tables.
 * @param[in,out] _diag     the sink.
 * @return What d_parsegen_lr_build returns.
 */
static int
d_internal_plan(
    void*                             _ctx,
    const struct dj_parsegen_grammar* _grammar,
    const void*                       _options,
    struct dj_arena*                  _arena,
    const void**                      _plan,
    struct dj_parse_diag_sink*        _diag
)
{
    const struct dj_parsegen_tables* tables = NULL;
    const int                        result =
        d_parsegen_lr_build(_grammar,
                            (const struct dj_parsegen_lr_options*)_options,
                            _arena,
                            NULL,
                            &tables,
                            _diag);

    (void)_ctx;

    *_plan = tables;

    return result;
}

// dj_parsegen_lr_ops
//   constant: the LR family's operations table.
const struct dj_parsegen_family_ops dj_parsegen_lr_ops =
{
    (uint32_t)sizeof(struct dj_parsegen_family_ops),
    d_internal_plan
};

/*
d_parsegen_lr_stage
  A stage record filled field by field: name, summary, kind, what it provides
and rejects, and its operations table.
*/
struct dj_parsegen_stage
d_parsegen_lr_stage(void)
{
    struct dj_parsegen_stage stage = {0};

    memset(&stage,
           0,
           sizeof(stage));

    stage.name     = "lr";
    stage.summary  = "IELR(1) and LALR(1) tables, run by RNGLR";
    stage.kind     = (uint32_t)D_PARSEGEN_STAGE_FAMILY;
    stage.provides = D_PARSEGEN_LEFT_RECURSION   |
                     D_PARSEGEN_UNORDERED_CHOICE |
                     D_PARSEGEN_EMPTY_PRODUCTION |
                     D_PARSEGEN_TOKEN_STREAM     |
                     D_PARSEGEN_AMBIGUITY;
    stage.rejects  = D_PARSEGEN_ORDERED_CHOICE      |
                     D_PARSEGEN_SYNTACTIC_PREDICATE |
                     D_PARSEGEN_HOST_ACTION;
    stage.table    = &dj_parsegen_lr_ops;
    stage.ctx      = NULL;

    return stage;
}
