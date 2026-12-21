/*******************************************************************************
* djinterp [parsegen]                                                 rulesets.h
*
* Facts by rule: nullable, FIRST and FOLLOW, over tokens or bytes.
*   analysis.h answers what a byte grammar can begin with, in 256-bit charsets.
* This answers the three questions any parser of a caller's own can be pruned
* by - can this rule match nothing, which terminals can begin it, which can
* come after it - for a grammar over tokens as well as one over bytes, before
* any LR family exists.
*
*   ONE DOMAIN, ONE EXTRA MEMBER. A token grammar's sets are over its terminal
* ids; a byte grammar's over the 256 byte values. Either way the domain has
* one member more, `end`, for the end of the input, so the start rule's FOLLOW
* set says the input may stop after it. The sets are termsets of the domain's
* width, with no limit of 256.
*
*   SETS FOR NODES AS WELL AS RULES. A caller pruning a choice asks about an
* alternative, not about the rule holding it, so every node has its nullable
* flag, its FIRST set and its FOLLOW set too, indexed as the grammar is.
*
*   FOLLOW THROUGH THE EBNF. The sets are computed over the grammar as written,
* not over a lowering of it: a repetition whose maximum is above one is
* followed by its own first set; a predicate's subject by what follows the
* predicate, the sound reading for a construct no context-free set describes.
*
*   PROVISIONAL. This interface is new in 0.9, and provisional through it:
* it may change before 1.0, which holds it.
*
*   Requires: parsegen/c/grammar.h, parsegen/c/termset.h, memory/arena.h.
*
* HOW TO USE
* ----------
*   Compute a grammar's sets into an arena with d_parsegen_rule_sets_compute,
* giving the start rules whose FOLLOW sets end the input. Then ask by rule
* (d_parsegen_rule_nullable, d_parsegen_rule_first, d_parsegen_rule_follow) or
* by node (d_parsegen_node_set_nullable, d_parsegen_node_set_first,
* d_parsegen_node_set_follow).
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. Every set is computed,
* over the domain the grammar's terminals make.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. The sets live in the arena given. The
* header declares only where the build has a 64-bit integer (INT64_MAX).
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/parsegen/c/rulesets.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE SETS
    --------
    1.  The collection
         1.  dj_parsegen_rule_sets
2.  OPERATIONS
    ----------
    1.  Computation
    2.  Access by rule
    3.  Access by node
*/

#ifndef DJINTERP_C_PARSEGEN_RULESETS_H
#define DJINTERP_C_PARSEGEN_RULESETS_H 1

// djinterp
#include "../../parse/c/diagnostic.h"  // the channel computation reports through
#include "./grammar.h"            // the grammar the sets describe
#include "./termset.h"            // dj_parsegen_termset, the sets themselves
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint8_t, uint32_t, int32_t


// dj_arena
//   struct: memory/arena.h's arena, which this header names only by pointer;
// a source that allocates includes arena.h itself.
struct dj_arena;

// 64-bit floor (the owner's ruling of 2026.10.03 on round 3's question 1, (a))
#if defined(INT64_MAX)


//==============================================================================
// 1.  THE SETS
//==============================================================================

// 1.1    The collection
//------------------------------------------------------------------------------
// 1.1.1
// dj_parsegen_rule_sets
//   struct: the sets of one grammar, indexed as the grammar is. `width` is the
// domain's size and `end` its last member, the end of the input; `tokens` is
// 1 when the domain is the grammar's terminal ids and 0 when it is bytes.
// every array is drawn from the arena d_parsegen_rule_sets_compute was given,
// and lives as long as that arena does.
struct dj_parsegen_rule_sets
{
    struct dj_parsegen_termset* node_first;
    struct dj_parsegen_termset* node_follow;
    uint8_t*                    node_nullable;
    uint32_t                    node_count;
    struct dj_parsegen_termset* rule_first;
    struct dj_parsegen_termset* rule_follow;
    uint8_t*                    rule_nullable;
    uint32_t                    rule_count;
    uint32_t                    width;
    uint32_t                    end;
    uint32_t                    rounds;
    uint8_t                     tokens;
    uint8_t                     reserved[3];
};


//==============================================================================
// 2.  OPERATIONS
//==============================================================================

D_EXTERN_C_BEGIN

// 2.1    Computation
//------------------------------------------------------------------------------
//   the grammar must be resolved, or a reference contributes nothing. The
// start rules are those whose FOLLOW sets hold `end`: the grammar's own start
// when none are given, or each of several.
/**
 * @brief Computes every rule's and every node's nullable flag, FIRST set and
 *        FOLLOW set.
 *
 * @param[in]     _grammar      the grammar; must be resolved, and may not be
 *                              NULL.
 * @param[in]     _starts       the start rules' indices; NULL uses the
 *                              grammar's start.
 * @param[in]     _start_count  how many.
 * @param[in,out] _arena        where the sets are drawn from; may not be NULL.
 * @param[out]    _sets         receives the sets; may not be NULL.
 * @param[in,out] _diag         the sink to report through; may be NULL.
 * @return 0 on success; -1 on an invalid argument, a refused allocation, or a
 *         fixed point that did not settle.
 */
D_NODISCARD
int
d_parsegen_rule_sets_compute(
    const struct dj_parsegen_grammar* _grammar,
    const uint32_t*                   _starts,
    uint32_t                          _start_count,
    struct dj_arena*                  _arena,
    struct dj_parsegen_rule_sets*     _sets,
    struct dj_parse_diag_sink*        _diag
);

// 2.2    Access by rule
//------------------------------------------------------------------------------
/**
 * @brief Whether a rule can match the empty input.
 *
 * @param[in] _sets  the sets; may be NULL.
 * @param[in] _rule  the rule's index.
 * @return 1 if it can; 0 if it cannot, or the index names no rule.
 */
D_INLINE
int
d_parsegen_rule_nullable(
    const struct dj_parsegen_rule_sets* _sets,
    uint32_t                            _rule
)
{
    // a rule outside the sets has none
    if ( (!_sets)                      ||
         (!_sets->rule_nullable)       ||
         (_rule >= _sets->rule_count)  )
    {
        return 0;
    }

    return (_sets->rule_nullable[_rule] != 0u) ? 1 : 0;
}

/**
 * @brief The terminals that can begin a match of a rule.
 *
 * @param[in] _sets  the sets; may be NULL.
 * @param[in] _rule  the rule's index.
 * @return The set, or NULL when the index names no rule.
 */
D_INLINE
const struct dj_parsegen_termset*
d_parsegen_rule_first(
    const struct dj_parsegen_rule_sets* _sets,
    uint32_t                            _rule
)
{
    // a rule outside the sets has none
    if ( (!_sets)                      ||
         (!_sets->rule_first)          ||
         (_rule >= _sets->rule_count)  )
    {
        return NULL;
    }

    return &_sets->rule_first[_rule];
}

/**
 * @brief The terminals that can come after a match of a rule, `end` included
 *        where the input may stop there.
 *
 * @param[in] _sets  the sets; may be NULL.
 * @param[in] _rule  the rule's index.
 * @return The set, or NULL when the index names no rule.
 */
D_INLINE
const struct dj_parsegen_termset*
d_parsegen_rule_follow(
    const struct dj_parsegen_rule_sets* _sets,
    uint32_t                            _rule
)
{
    // a rule outside the sets has none
    if ( (!_sets)                      ||
         (!_sets->rule_follow)         ||
         (_rule >= _sets->rule_count)  )
    {
        return NULL;
    }

    return &_sets->rule_follow[_rule];
}

// 2.3    Access by node
//------------------------------------------------------------------------------
/**
 * @brief Whether an expression can match the empty input.
 *
 * @param[in] _sets  the sets; may be NULL.
 * @param[in] _node  the node's index.
 * @return 1 if it can; 0 if it cannot, or the index names no node.
 */
D_INLINE
int
d_parsegen_node_set_nullable(
    const struct dj_parsegen_rule_sets* _sets,
    int32_t                             _node
)
{
    // a node outside the sets has none
    if ( (!_sets)                                ||
         (!_sets->node_nullable)                 ||
         (_node < 0)                             ||
         ((uint32_t)_node >= _sets->node_count)  )
    {
        return 0;
    }

    return (_sets->node_nullable[_node] != 0u) ? 1 : 0;
}

/**
 * @brief The terminals that can begin a match of an expression.
 *
 * @param[in] _sets  the sets; may be NULL.
 * @param[in] _node  the node's index.
 * @return The set, or NULL when the index names no node.
 */
D_INLINE
const struct dj_parsegen_termset*
d_parsegen_node_set_first(
    const struct dj_parsegen_rule_sets* _sets,
    int32_t                             _node
)
{
    if ( (!_sets)                                ||
         (!_sets->node_first)                    ||
         (_node < 0)                             ||
         ((uint32_t)_node >= _sets->node_count)  )
    {
        return NULL;
    }

    return &_sets->node_first[_node];
}

/**
 * @brief The terminals that can come after a match of an expression.
 *
 * @param[in] _sets  the sets; may be NULL.
 * @param[in] _node  the node's index.
 * @return The set, or NULL when the index names no node.
 */
D_INLINE
const struct dj_parsegen_termset*
d_parsegen_node_set_follow(
    const struct dj_parsegen_rule_sets* _sets,
    int32_t                             _node
)
{
    if ( (!_sets)                                ||
         (!_sets->node_follow)                   ||
         (_node < 0)                             ||
         ((uint32_t)_node >= _sets->node_count)  )
    {
        return NULL;
    }

    return &_sets->node_follow[_node];
}

D_EXTERN_C_END

#endif  // defined(INT64_MAX)


#endif  // DJINTERP_C_PARSEGEN_RULESETS_H
