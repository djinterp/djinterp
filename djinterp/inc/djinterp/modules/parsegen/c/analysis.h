/*******************************************************************************
* djinterp [parsegen]                                                 analysis.h
*
* What a grammar means, as opposed to what it says.
*   A frontend records syntax: this rule has these alternatives, that one
* repeats. Analysis derives the properties nobody wrote down - whether a rule
* can match nothing, which symbols can begin it, whether it can ever succeed,
* whether anything reaches it, and whether it recurses on its own left edge.
* Everything downstream reads facts, not the grammar: a family decides whether
* it can run this grammar, a pass decides whether a transform is legal, a code
* generator decides how to compile a choice.
*
*   LEFT RECURSION IS A FACT, NOT AN ERROR. This is the piece that makes the
* whole arrangement work. Analysis discovers left recursion and sets
* LEFT_RECURSION on the grammar; it does not complain about it. Whether that
* matters is the FAMILY's business, answered by a registry query - the PEG
* family rejects the capability and an LR family wants it. A grammar that would
* have been a hard error under one parser type is simply routed to another,
* and neither analysis nor the frontend had to know that either existed.
*
*   FIRST SETS ARE SOUND OVER-APPROXIMATIONS. Every set here is a superset of
* what can truly begin a match, never a subset. That direction is what makes
* them safe to optimise against: skipping an alternative whose first set
* excludes the next symbol can never skip an alternative that would have
* matched. A caller must still check nullability before skipping, since a
* nullable alternative matches regardless of what comes next - which is why
* both facts travel together.
*
*   ALPHABET. First sets are 256-bit, because this grammar's terminals are
* classes and literals over bytes. A token-stream family will need a wider
* domain and a second facts representation; that boundary is named here rather
* than papered over.
*
*   Requires: parsegen/c/grammar.h, parse/c/charset.h, parse/c/diagnostic.h.
*
* HOW TO USE
* ----------
*   Initialise facts over caller storage (d_parsegen_facts_init) or sized for
* one grammar (d_parsegen_facts_init_heap), and run d_parsegen_analyze on a
* resolved grammar. Then read what was derived: d_parsegen_node_facts_at and
* d_parsegen_rule_facts_at in full, or d_parsegen_nullable, d_parsegen_first,
* d_parsegen_left_recursive, d_parsegen_choice_disjoint and
* d_parsegen_choice_head_set one fact at a time. Release heap facts with
* d_parsegen_facts_release.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. Analysis derives every
* fact on every run.
*
* CONFIGURATION
* -------------
*   d_parsegen_facts_init_heap exists where a grammar may allocate:
* D_CFG_PARSEGEN_GRAMMAR_HEAP with parse's pool heap (cfg_parsegen.h). The
* header declares only where the build has a 64-bit integer (INT64_MAX).
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/parsegen/c/analysis.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.19
*                                                            revised: 2026.12.15
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  FACTS
    -----
    1.  Properties
         1.  Fact flags
              1.  D_PARSEGEN_FACT_NULLABLE
              2.  D_PARSEGEN_FACT_PRODUCTIVE
              3.  D_PARSEGEN_FACT_REACHABLE
              4.  D_PARSEGEN_FACT_LEFT_RECURSIVE
              5.  D_PARSEGEN_FACT_DIRECT_LEFT
    2.  Per-node facts
         1.  dj_parsegen_node_facts
    3.  Per-rule facts
         1.  dj_parsegen_rule_facts
    4.  The collection
         1.  dj_parsegen_facts
         2.  Collection flags
              1.  D_PARSEGEN_FACTS_OWNS_STORAGE
              2.  D_PARSEGEN_FACTS_COMPLETE
    5.  Diagnostic codes
         1.  dj_parsegen_analysis_diag
2.  OPERATIONS
    ----------
    1.  Lifetime
    2.  Analysis
    3.  Access
    4.  Derived questions
*/

#ifndef DJINTERP_C_PARSEGEN_ANALYSIS_H
#define DJINTERP_C_PARSEGEN_ANALYSIS_H 1

// djinterp
#include "../../parse/c/charset.h"     // dj_parse_charset, the first-set domain
#include "../../parse/c/diagnostic.h"  // the channel analysis reports through
#include "./grammar.h"                 // the grammar analysis reads
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint16_t, int32_t,
                                                   // uint32_t, uint8_t


// 64-bit floor: this header needs a 64-bit integer type, which dstdint.h
// declares only where the build can spell one. Below it - ISO strict C++98
// wherever int64_t is `long long`: a 32-bit target, 64-bit Windows or macOS -
// the header compiles to nothing (the owner's ruling of 2026.10.03 on round 3's
// question 1, (a)).
#if defined(INT64_MAX)


//==============================================================================
// 1.  FACTS
//==============================================================================

// 1.1    Properties
//------------------------------------------------------------------------------
// 1.1.1
// Fact flags

// 1.1.1.1
// D_PARSEGEN_FACT_NULLABLE
//   constant: this expression or rule can match the empty input. A caller
// optimising a choice must check this before skipping an alternative on its
// first set, since a nullable alternative matches whatever comes next.
#define D_PARSEGEN_FACT_NULLABLE        0x0001u

// 1.1.1.2
// D_PARSEGEN_FACT_PRODUCTIVE
//   constant: this expression or rule can match SOMETHING - that is, some
// finite input exists that it accepts. A rule that is not productive can never
// succeed, which makes the grammar unusable rather than merely odd.
#define D_PARSEGEN_FACT_PRODUCTIVE      0x0002u

// 1.1.1.3
// D_PARSEGEN_FACT_REACHABLE
//   constant: rules only. Some chain of references leads here from the start
// symbol. An unreachable rule is dead weight a pass may drop.
#define D_PARSEGEN_FACT_REACHABLE       0x0004u

// 1.1.1.4
// D_PARSEGEN_FACT_LEFT_RECURSIVE
//   constant: rules only. This rule can reach itself without consuming
// anything first, so a top-down parser would recurse forever. Reported, never
// complained about - see the banner.
#define D_PARSEGEN_FACT_LEFT_RECURSIVE  0x0008u

// 1.1.1.5
// D_PARSEGEN_FACT_DIRECT_LEFT
//   constant: rules only. The left recursion is immediate rather than through
// other rules, which is the case a simple transform can remove.
#define D_PARSEGEN_FACT_DIRECT_LEFT     0x0010u

// 1.2    Per-node facts
//------------------------------------------------------------------------------
// 1.2.1
// dj_parsegen_node_facts
//   struct: what was derived about one expression. Per NODE rather than only
// per rule, because the question a code generator asks is about an alternative
// inside a choice, not about the rule containing it.
struct dj_parsegen_node_facts
{
    struct dj_parse_charset first;
    uint16_t                flags;
    uint16_t                reserved;
};

// 1.3    Per-rule facts
//------------------------------------------------------------------------------
// 1.3.1
// dj_parsegen_rule_facts
//   struct: what was derived about one rule. `left_witness` names a rule the
// left recursion passes through, so a diagnostic can say more than that a
// cycle exists - it is the rule itself when the recursion is direct, and -1
// when there is none.
struct dj_parsegen_rule_facts
{
    struct dj_parse_charset first;
    uint16_t                flags;
    uint16_t                reserved;
    int32_t                 left_witness;
};

// 1.4    The collection
//------------------------------------------------------------------------------
// 1.4.1
// dj_parsegen_facts
//   struct: the derived properties of one grammar, indexed the same way the
// grammar is - so a node index means the same thing in both.
//   `work`, `mark` and `stack` are analysis scratch. They are in the public
// struct rather than allocated per call because a build with no allocator must
// still be able to analyse a grammar, and the only way to do that in C is to
// let the caller supply the space.
//   `stack` is sized by NODE count rather than by nesting depth, because a
// choice with a hundred alternatives pushes a hundred entries and a fixed
// depth would silently stop short - which would under-report left recursion,
// the one direction that is not safe to be wrong in.
struct dj_parsegen_facts
{
    struct dj_parsegen_node_facts* nodes;
    uint32_t                       node_count;
    struct dj_parsegen_rule_facts* rules;
    uint32_t                       rule_count;
    uint32_t*                      work;
    uint8_t*                       mark;
    int32_t*                       stack;
    dj_parsegen_features           implied;
    uint32_t                       rounds;
    uint8_t                        flags;
    uint8_t                        reserved[3];
};

// 1.4.2
// Collection flags

// 1.4.2.1
// D_PARSEGEN_FACTS_OWNS_STORAGE
//   constant: the arrays were allocated by the facts and are freed by
// d_parsegen_facts_release.
#define D_PARSEGEN_FACTS_OWNS_STORAGE   0x01u

// 1.4.2.2
// D_PARSEGEN_FACTS_COMPLETE
//   constant: analysis ran to a fixed point over a grammar of this size.
#define D_PARSEGEN_FACTS_COMPLETE       0x02u

// 1.5    Diagnostic codes
//------------------------------------------------------------------------------
// 1.5.1
// dj_parsegen_analysis_diag
//   enum: the conditions analysis reports, under
// D_PARSEGEN_DIAG_DOMAIN_ANALYSIS. The severity each is emitted at is part of
// its meaning: LEFT_RECURSIVE is a note, because it is a fact for selection
// rather than a fault; UNREACHABLE is a warning; UNPRODUCTIVE is an error,
// because no family could run the grammar. Append-only.
enum dj_parsegen_analysis_diag
{
    D_PARSEGEN_DIAG_ANALYSIS_UNDERSIZED     = 0,
    D_PARSEGEN_DIAG_ANALYSIS_UNRESOLVED     = 1,
    D_PARSEGEN_DIAG_ANALYSIS_NOT_SETTLED    = 2,
    D_PARSEGEN_DIAG_ANALYSIS_LEFT_RECURSIVE = 3,
    D_PARSEGEN_DIAG_ANALYSIS_UNPRODUCTIVE   = 4,
    D_PARSEGEN_DIAG_ANALYSIS_UNREACHABLE    = 5,
    D_PARSEGEN_DIAG_ANALYSIS_NO_MEMORY      = 6
};


//==============================================================================
// 2.  OPERATIONS
//==============================================================================

D_EXTERN_C_BEGIN

// 2.1    Lifetime
//------------------------------------------------------------------------------
/**
 * @brief Initialises facts over caller-supplied storage.
 *
 * @note The scratch arrays are not optional when the grammar has rules: left
 *       recursion is found by searching the left-call relation, and that search
 *       needs somewhere to keep its worklist.
 *
 * @param[out] _facts          the facts to initialise; ignored if NULL.
 * @param[in]  _nodes          storage for per-node facts; may be NULL.
 * @param[in]  _node_capacity  how many nodes _nodes holds.
 * @param[in]  _rules          storage for per-rule facts; may be NULL.
 * @param[in]  _rule_capacity  how many rules _rules holds.
 * @param[in]  _work           scratch, 2 entries per rule; may be NULL.
 * @param[in]  _mark           scratch, 1 entry per rule; may be NULL.
 * @param[in]  _stack          scratch, 1 entry per node; may be NULL.
 */
void
d_parsegen_facts_init(
    struct dj_parsegen_facts*      _facts,
    struct dj_parsegen_node_facts* _nodes,
    uint32_t                       _node_capacity,
    struct dj_parsegen_rule_facts* _rules,
    uint32_t                       _rule_capacity,
    uint32_t*                      _work,
    uint8_t*                       _mark,
    int32_t*                       _stack
);
#if (D_INTERNAL_PARSEGEN_GRAMMAR_HEAP == 1)
/**
 * @brief Initialises facts sized for one grammar, over storage it allocates and
 *        owns.
 *
 * @param[out] _facts    the facts to initialise; ignored if NULL.
 * @param[in]  _grammar  the grammar the facts will describe; ignored if NULL.
 * @return 0 on success; -1 on an invalid argument or a refused allocation.
 */
D_NODISCARD
int
d_parsegen_facts_init_heap(
    struct dj_parsegen_facts*         _facts,
    const struct dj_parsegen_grammar* _grammar
);
#endif  // D_INTERNAL_PARSEGEN_GRAMMAR_HEAP
/**
 * @brief Releases any storage the facts own and leaves them empty.
 *
 * @param[in,out] _facts  the facts to release; ignored if NULL.
 */
void
d_parsegen_facts_release(
    struct dj_parsegen_facts* _facts
);

// 2.2    Analysis
//------------------------------------------------------------------------------
//   reads the grammar, fills the facts, and folds what it DERIVED into the
// grammar's capability set - which is why the grammar is not const. A grammar
// that has not been analysed under-reports what it uses, and a family selected
// against that under-report would be the wrong family.
/**
 * @brief Derives what a grammar means and folds it into what the grammar
 *        reports.
 *
 * @note Left recursion is reported as a NOTE, never an error. Whether it is a
 *       problem depends on which family will run the grammar, and that is a
 *       registry query - so analysis sets LEFT_RECURSION and lets selection
 *       decide. A rule that can never match, by contrast, makes the grammar
 *       unusable under any family, and is an error.
 *
 * @param[in,out] _grammar  the grammar to analyse; its capability set is
 *                          updated. May be NULL.
 * @param[in,out] _facts    the facts to fill; must be sized for the grammar.
 *                          May be NULL.
 * @param[in,out] _diag     the sink to report through; may be NULL.
 * @pre    the grammar has been resolved, or references contribute nothing and
 *         the first sets come back smaller than the truth.
 * @post   on success D_PARSEGEN_FACTS_COMPLETE is set and the grammar's feature
 *         set includes everything analysis derived.
 * @return 0 if the grammar is analysable and usable; -1 on a missing argument,
 *         facts too small for the grammar, facts that did not settle, or a rule
 *         that can never match.
 */
D_NODISCARD
int
d_parsegen_analyze(
    struct dj_parsegen_grammar* _grammar,
    struct dj_parsegen_facts*   _facts,
    struct dj_parse_diag_sink*  _diag
);

// 2.3    Access
//------------------------------------------------------------------------------
/**
 * @brief What was derived about one expression.
 *
 * @param[in] _facts  the facts to read; may be NULL.
 * @param[in] _node   the node index.
 * @return A pointer to the node's facts, or NULL when the index names none.
 */
D_INLINE
const struct dj_parsegen_node_facts*
d_parsegen_node_facts_at(
    const struct dj_parsegen_facts* _facts,
    int32_t                         _node
)
{
    // a node outside the facts has none
    if ( (!_facts)                                ||
         (!_facts->nodes)                         ||
         (_node < 0)                              ||
         ((uint32_t)_node >= _facts->node_count)  )
    {
        return NULL;
    }

    return &_facts->nodes[_node];
}

/**
 * @brief What was derived about one rule.
 *
 * @param[in] _facts  the facts to read; may be NULL.
 * @param[in] _rule   the rule index.
 * @return A pointer to the rule's facts, or NULL when the index names none.
 */
D_INLINE
const struct dj_parsegen_rule_facts*
d_parsegen_rule_facts_at(
    const struct dj_parsegen_facts* _facts,
    int32_t                         _rule
)
{
    // a rule outside the facts has none
    if ( (!_facts)                                ||
         (!_facts->rules)                         ||
         (_rule < 0)                              ||
         ((uint32_t)_rule >= _facts->rule_count)  )
    {
        return NULL;
    }

    return &_facts->rules[_rule];
}

/**
 * @brief Whether an expression can match the empty input.
 *
 * @param[in] _facts  the facts to read; may be NULL.
 * @param[in] _node   the node index.
 * @return 1 if the expression can match nothing at all; 0 if it cannot, or the
 *         index names no node.
 */
D_INLINE
int
d_parsegen_nullable(
    const struct dj_parsegen_facts* _facts,
    int32_t                         _node
)
{
    const struct dj_parsegen_node_facts* const node =
        d_parsegen_node_facts_at(_facts,
                                 _node);

    // a node with no facts is not known to be nullable
    if (!node)
    {
        return 0;
    }

    return ((node->flags & D_PARSEGEN_FACT_NULLABLE) != 0u) ? 1 : 0;
}

/**
 * @brief The symbols that can begin a match of an expression.
 *
 * @note A sound over-approximation: never smaller than the truth, so a test
 *       against it can rule an alternative OUT but must not be read as ruling
 *       one in.
 *
 * @param[in] _facts  the facts to read; may be NULL.
 * @param[in] _node   the node index.
 * @return A pointer to the set, or NULL when the index names no node.
 */
D_INLINE
const struct dj_parse_charset*
d_parsegen_first(
    const struct dj_parsegen_facts* _facts,
    int32_t                         _node
)
{
    const struct dj_parsegen_node_facts* const node =
        d_parsegen_node_facts_at(_facts,
                                 _node);

    if (!node)
    {
        return NULL;
    }

    return &node->first;
}

/**
 * @brief Whether a rule can reach itself without consuming anything first.
 *
 * @param[in] _facts  the facts to read; may be NULL.
 * @param[in] _rule   the rule index.
 * @return 1 if the rule is left-recursive; 0 otherwise.
 */
D_INLINE
int
d_parsegen_left_recursive(
    const struct dj_parsegen_facts* _facts,
    int32_t                         _rule
)
{
    const struct dj_parsegen_rule_facts* const rule =
        d_parsegen_rule_facts_at(_facts,
                                 _rule);

    if (!rule)
    {
        return 0;
    }

    return ((rule->flags & D_PARSEGEN_FACT_LEFT_RECURSIVE) != 0u) ? 1 : 0;
}

// 2.4    Derived questions
//------------------------------------------------------------------------------
//   the questions a pass or a code generator actually asks. Naming them here
// rather than leaving each caller to re-derive them from first sets is what
// keeps one subtle rule - that a nullable alternative can never be dispatched
// past - in one place instead of in every optimiser that forgets it.
/**
 * @brief Whether the alternatives of a choice can be told apart by one symbol.
 *
 * @note This is the precondition for two separate transforms: lowering an
 *       unordered choice to an ordered one without changing the language, and
 *       compiling either into a jump table instead of a cascade of attempts.
 *       Both need the same two things, and the second is the one that gets
 *       forgotten - a NULLABLE alternative matches whatever comes next, so no
 *       amount of first-set inspection can dispatch past it.
 *
 * @param[in]  _grammar   the grammar holding the node; may be NULL.
 * @param[in]  _facts     its analysed facts; may be NULL.
 * @param[in]  _choice    the choice node to test.
 * @param[out] _conflict  receives an alternative that overlaps an earlier one,
 *                        or is nullable; optional.
 * @return 1 if every alternative begins with a distinct symbol set and none is
 *         nullable; 0 otherwise, including when the node is not a choice.
 */
D_NODISCARD
int
d_parsegen_choice_disjoint(
    const struct dj_parsegen_grammar* _grammar,
    const struct dj_parsegen_facts*   _facts,
    int32_t                           _choice,
    int32_t*                          _conflict
);

/**
 * @brief The symbols any alternative of a choice can begin with.
 *
 * @note What a head-fail test compares against: if the next symbol is outside
 *       this set and the choice is not nullable, the whole choice can be
 *       skipped without attempting any alternative.
 *
 * @param[in]  _grammar  the grammar holding the node; may be NULL.
 * @param[in]  _facts    its analysed facts; may be NULL.
 * @param[in]  _choice   the node to summarise.
 * @param[out] _out      receives the union of the alternatives' first sets.
 * @return 0 on success; -1 on an invalid argument.
 */
D_NODISCARD
int
d_parsegen_choice_head_set(
    const struct dj_parsegen_grammar* _grammar,
    const struct dj_parsegen_facts*   _facts,
    int32_t                           _choice,
    struct dj_parse_charset*          _out
);

D_EXTERN_C_END

#endif  // defined(INT64_MAX)


#endif  // DJINTERP_C_PARSEGEN_ANALYSIS_H
