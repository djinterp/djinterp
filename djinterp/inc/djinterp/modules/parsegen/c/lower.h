/*******************************************************************************
* djinterp [parsegen]                                                    lower.h
*
* Lowering from EBNF to BNF, as a pass, and its rendering.
*   Every LR family reads productions - a left-hand side and a string of
* symbols - not expressions. This pass rewrites a grammar into that shape and
* nothing else, so the language does not change: the lowered grammar accepts
* exactly what its source does.
*
*   BNF NORMAL FORM, IN THE NEUTRAL GRAMMAR. The output is a grammar like any
* other, so the registry runs this as a PASS and every tool that reads a
* grammar reads it. Its shape is fixed: every rule's body is an unordered
* choice of productions, or one production; every production is a HANDLE
* node, whose child is EMPTY, one symbol, or a SEQUENCE of symbols; every
* symbol is a REF or a TOKEN. The handle node is where a production keeps
* what lowering knows about it: its handle in `a`, and in `b` the node
* of the source grammar it was made from, whose span and source it also
* carries.
*
*   HOW EACH SHAPE LOWERS.
*     - A repetition becomes a left-recursive helper rule, with its bounds
*       kept: `x{2,}` is `R = x x | R x`; a bounded one lists its counts, or
*       chains helpers past D_PARSEGEN_LOWER_EXPAND optional copies.
*     - An optional becomes an empty alternative of a helper: `O = () | x`.
*     - A nested group or choice becomes a helper rule.
*     - A capture becomes a helper rule marked D_PARSEGEN_RULE_CAPTURE, whose
*       one production carries the capture's tag where a production carries a
*       handle.
*     - A literal becomes its terminals, inline.
*   Helpers are marked D_PARSEGEN_RULE_GENERATED and named for what they
* hold - a kind and a digest of the expression, `rep.0123abcd` - so the name
* is the same whatever order the grammar was built in, and two identical
* expressions share one helper.
*
*   BYTES BECOME BLOCKS. A byte grammar's terminals are classes of bytes, and
* an LR table over 256 terminals per class would be mostly empty. The pass
* partitions the bytes into the coarsest blocks every class and literal the
* grammar uses is a union of, makes each block a terminal named by the class
* it is, and stores the map from bytes to terminals in the lowered grammar
* (`bytemap`). A byte no class uses maps to D_PARSEGEN_LOWER_NO_TERMINAL.
* Token grammars keep their terminal table as it is.
*
*   WHAT IT REFUSES. Ordered choice and predicates have no meaning in BNF -
* lowering them would silently change the language - and an action is code,
* which nothing in a grammar runs. Each is reported and refused.
*
*   PROVISIONAL. This interface is new in 0.9, and provisional through it:
* it may change before 1.0, which holds it.
*
*   Requires: parsegen/c/grammar.h, parsegen/c/stage.h.
*
* HOW TO USE
* ----------
*   Lower a resolved grammar into another with d_parsegen_lower. Read the result
* by rule with d_parsegen_bnf_production and d_parsegen_bnf_symbols, name a
* production as a declared conflict does with d_parsegen_bnf_production_text,
* and write it for review with d_parsegen_bnf_render. d_parsegen_lower_stage is
* the pass as a stage to register.
*
* OPTIONS
* -------
*   dj_parsegen_lower_options: expand, how many optional copies a bounded
* repetition lists before it chains helpers; max_count, the largest repetition
* bound lowered; max_rules, a cap on the lowered grammar's rules. A zero selects
* each default, and NULL options all of them.
*
* CONFIGURATION
* -------------
*   D_PARSEGEN_LOWER_EXPAND and D_PARSEGEN_LOWER_MAX_COUNT are the defaults a
* zero selects, each overridable before this header is included. The header
* declares only where the build has a 64-bit integer (INT64_MAX).
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/parsegen/c/lower.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.11
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  LOWERING
    --------
    1.  Constants
         1.  D_PARSEGEN_LOWER_EXPAND
         2.  D_PARSEGEN_LOWER_NO_TERMINAL
         3.  D_PARSEGEN_LOWER_MAX_COUNT
    2.  Options
         1.  dj_parsegen_lower_options
    3.  Diagnostic codes
         1.  dj_parsegen_pass_diag
2.  OPERATIONS
    ----------
    1.  Lowering
    2.  Productions of a lowered grammar
    3.  Rendering
    4.  The pass, as a stage
*/

#ifndef DJINTERP_C_PARSEGEN_LOWER_H
#define DJINTERP_C_PARSEGEN_LOWER_H 1

// std
#include <stddef.h>               // size_t
// djinterp
#include "../../parse/c/diagnostic.h"  // the channel lowering reports through
#include "./grammar.h"                 // the grammars read and written
#include "./stage.h"                   // dj_parsegen_pass_ops
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t, int32_t

// 64-bit floor (the owner's ruling of 2026.10.03 on round 3's question 1, (a))
#if defined(INT64_MAX)


//==============================================================================
// 1.  LOWERING
//==============================================================================

// 1.1    Constants
//------------------------------------------------------------------------------
// 1.1.1
// D_PARSEGEN_LOWER_EXPAND
//   constant: the default for how many optional copies a bounded repetition
// lists as productions before it chains helpers instead. `x{1,4}` lists four
// productions; `x{1,40}` chains, so the lowered grammar grows linearly in the
// bound rather than quadratically.
#ifndef D_PARSEGEN_LOWER_EXPAND
#   define D_PARSEGEN_LOWER_EXPAND      8u
#endif  // D_PARSEGEN_LOWER_EXPAND

// 1.1.2
// D_PARSEGEN_LOWER_NO_TERMINAL
//   constant: the bytemap entry for a byte no class of the grammar uses.
#define D_PARSEGEN_LOWER_NO_TERMINAL    0xFFFFu

// 1.1.3
// D_PARSEGEN_LOWER_MAX_COUNT
//   constant: the default cap on a repetition's bounds the pass will lower,
// since a count is copied into productions and a grammar may come from
// outside the program.
#ifndef D_PARSEGEN_LOWER_MAX_COUNT
#   define D_PARSEGEN_LOWER_MAX_COUNT   4096u
#endif  // D_PARSEGEN_LOWER_MAX_COUNT

// 1.2    Options
//------------------------------------------------------------------------------
// 1.2.1
// dj_parsegen_lower_options
//   struct: what a caller may set. A zero in any field selects its default,
// so a zeroed struct is the default configuration.
//   `expand` is D_PARSEGEN_LOWER_EXPAND's role; `max_count` caps repetition
// bounds; `max_rules` caps the rules the lowered grammar may have, helpers
// included (default: no cap but the arena's).
struct dj_parsegen_lower_options
{
    uint32_t expand;
    uint32_t max_count;
    uint32_t max_rules;
    uint32_t reserved;
};

// 1.3    Diagnostic codes
//------------------------------------------------------------------------------
// 1.3.1
// dj_parsegen_pass_diag
//   enum: the conditions the lowering pass reports, under
// D_PARSEGEN_DIAG_DOMAIN_PASS. Append-only.
enum dj_parsegen_pass_diag
{
    D_PARSEGEN_DIAG_PASS_UNSUPPORTED = 0,
    D_PARSEGEN_DIAG_PASS_UNRESOLVED  = 1,
    D_PARSEGEN_DIAG_PASS_PENDING     = 2,
    D_PARSEGEN_DIAG_PASS_NO_STORAGE  = 3,
    D_PARSEGEN_DIAG_PASS_TOO_LARGE   = 4,
    D_PARSEGEN_DIAG_PASS_NOT_LOWERED = 5
};


//==============================================================================
// 2.  OPERATIONS
//==============================================================================

D_EXTERN_C_BEGIN

// 2.1    Lowering
//------------------------------------------------------------------------------
//   `_out` is emptied and rebuilt; it must have storage to grow into, or be
// heap-backed. The source keeps its rule order, with helpers after.
/**
 * @brief Lowers a grammar from EBNF to BNF normal form.
 *
 * @param[in]     _in       the grammar to read; may not be NULL.
 * @param[out]    _out      the grammar to build into, emptied first; may not be
 *                          NULL or _in.
 * @param[in]     _options  the pass's options; may be NULL for the defaults.
 * @param[in,out] _diag     the sink to report through; may be NULL.
 * @return 0 on success; -1 otherwise, with every reason reported. A build with
 *         no heap cannot lower, and says so.
 */
D_NODISCARD
int
d_parsegen_lower(
    const struct dj_parsegen_grammar*       _in,
    struct dj_parsegen_grammar*             _out,
    const struct dj_parsegen_lower_options* _options,
    struct dj_parse_diag_sink*              _diag
);

// 2.2    Productions of a lowered grammar
//------------------------------------------------------------------------------
//   A rule's productions in order, as handle nodes, without walking the
// normal form by hand. `_index` counts from 0; past the last, NO_NODE.
/**
 * @brief One production of a rule of a lowered grammar.
 *
 * @param[in] _lowered  the lowered grammar; may be NULL.
 * @param[in] _rule     the rule's index.
 * @param[in] _index    which production, counting from 0.
 * @return The production's handle node, or D_PARSEGEN_NO_NODE past the last.
 */
int32_t
d_parsegen_bnf_production(
    const struct dj_parsegen_grammar* _lowered,
    uint32_t                          _rule,
    uint32_t                          _index
);

/**
 * @brief The symbols of a production, as REF and TOKEN nodes in order.
 *
 * @param[in]  _lowered     the lowered grammar; may be NULL.
 * @param[in]  _production  a handle node d_parsegen_bnf_production returned.
 * @param[out] _out         receives up to _capacity node indices; may be NULL.
 * @param[in]  _capacity    how many _out holds.
 * @return How many symbols the production has, which may exceed _capacity.
 */
uint32_t
d_parsegen_bnf_symbols(
    const struct dj_parsegen_grammar* _lowered,
    int32_t                           _production,
    int32_t*                          _out,
    uint32_t                          _capacity
);

/**
 * @brief A production's canonical text, as a declared conflict names it.
 *
 * @param[in]  _lowered     the lowered grammar; may be NULL.
 * @param[in]  _rule        the production's rule.
 * @param[in]  _production  its handle node.
 * @param[out] _out         the buffer; may be NULL when _size is 0.
 * @param[in]  _size        its size, terminator included.
 * @return The characters the text needs, terminator excluded.
 */
size_t
d_parsegen_bnf_production_text(
    const struct dj_parsegen_grammar* _lowered,
    uint32_t                          _rule,
    int32_t                           _production,
    char*                             _out,
    size_t                            _size
);

// 2.3    Rendering
//------------------------------------------------------------------------------
//   one production per line: its canonical text - what a declared conflict
// names it by - then its handle and where it came from, for review.
// `_source` is the grammar the lowering read, for the origin's rule
// name; it may be NULL.
/**
 * @brief Writes a lowered grammar for review, one production per line.
 *
 * @param[in]  _lowered  the lowered grammar; may be NULL.
 * @param[in]  _source   the grammar it was lowered from, for each origin's
 *                       kind; may be NULL.
 * @param[out] _out      the buffer; may be NULL when _size is 0.
 * @param[in]  _size     its size, terminator included.
 * @return The characters the rendering needs, terminator excluded.
 */
size_t
d_parsegen_bnf_render(
    const struct dj_parsegen_grammar* _lowered,
    const struct dj_parsegen_grammar* _source,
    char*                             _out,
    size_t                            _size
);

// 2.4    The pass, as a stage
//------------------------------------------------------------------------------
// dj_parsegen_lower_ops
//   constant: the pass's operations table; its context is a
// dj_parsegen_lower_options, or NULL for the defaults.
extern const struct dj_parsegen_pass_ops dj_parsegen_lower_ops;

/**
 * @brief The lowering pass as a registrable stage.
 *
 * @note It provides what BNF normal form uses - unordered choice, empty
 *       productions, tokens - and rejects what BNF cannot mean: ordered choice,
 *       predicates, and code.
 *
 * @return The stage, its context NULL for the default options.
 */
struct dj_parsegen_stage
d_parsegen_lower_stage(void);

D_EXTERN_C_END

#endif  // defined(INT64_MAX)


#endif  // DJINTERP_C_PARSEGEN_LOWER_H
