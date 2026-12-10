/*******************************************************************************
* djinterp [c][parse.expr]                                       expr_internal.h
*
* Expression core v2: what the parser and the renderer share, and nothing
* else sees.
*   The renderer decides where brackets go by asking the parser's own rule:
* would the operator after a child, or the child's own operator, group
* otherwise than the term says? One rule, in one place, is what keeps a
* rendered term reading back as itself.
*
*
* path:      /src/djinterp/modules/parse/c/expr/expr_internal.h
* link(s):   /docs/djinterp/modules/parse/c/expr/expression_core_v2.html
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.04
*                                                            revised: 2026.12.07
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE SHARED RULE
    ---------------
    1.  Frame kinds
    2.  Decisions
    3.  d_internal_expr_decide
*/

#ifndef DJINTERP_C_PARSE_EXPR_EXPR_INTERNAL_H
#define DJINTERP_C_PARSE_EXPR_EXPR_INTERNAL_H 1

// djinterp
#include "../../../../../../inc/djinterp/modules/parse/c/expr/signature.h"  // dj_parse_expr_op
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint8_t, int32_t


//==============================================================================
// 1.  THE SHARED RULE
//==============================================================================


// 1.1    Frame kinds
//------------------------------------------------------------------------------
// what an open operator is to the parser: a prefix operator; an infix one; a
// chain; a flattening run; a mixfix operator awaiting a part; one past its
// last part, awaiting its tail
// D_INTERNAL_EXPR_FRAME_PREFIX
//   constant: an open prefix operator.
#define D_INTERNAL_EXPR_FRAME_PREFIX    1u
// D_INTERNAL_EXPR_FRAME_INFIX
//   constant: an open infix operator.
#define D_INTERNAL_EXPR_FRAME_INFIX     2u
// D_INTERNAL_EXPR_FRAME_CHAIN
//   constant: an open chain.
#define D_INTERNAL_EXPR_FRAME_CHAIN     3u
// D_INTERNAL_EXPR_FRAME_FLAT
//   constant: an open flattening run.
#define D_INTERNAL_EXPR_FRAME_FLAT      4u
// D_INTERNAL_EXPR_FRAME_MIXFIX
//   constant: a mixfix operator awaiting a part.
#define D_INTERNAL_EXPR_FRAME_MIXFIX    5u
// D_INTERNAL_EXPR_FRAME_TAIL
//   constant: a mixfix operator past its last part, awaiting its tail.
#define D_INTERNAL_EXPR_FRAME_TAIL      6u


// 1.2    Decisions
//------------------------------------------------------------------------------
// what an arriving operator does with the open one below it: reduces it
// first, stops above it, extends it (a chain's link, a flattening run's
// operand), or meets it as a refused non-associative pair
// D_INTERNAL_EXPR_REDUCE
//   constant: the arriving operator reduces the open one first.
#define D_INTERNAL_EXPR_REDUCE          1
// D_INTERNAL_EXPR_STOP
//   constant: the arriving operator stops above the open one.
#define D_INTERNAL_EXPR_STOP            2
// D_INTERNAL_EXPR_EXTEND
//   constant: the arriving operator extends the open one: a chain's link, a
// flattening run's operand.
#define D_INTERNAL_EXPR_EXTEND          3
// D_INTERNAL_EXPR_NONASSOC
//   constant: the two meet as a refused non-associative pair.
#define D_INTERNAL_EXPR_NONASSOC        4


// 1.3    d_internal_expr_decide
//------------------------------------------------------------------------------
/**
 * @brief Decides what an arriving operator does with an open one.
 *
 * @param[in] _kind        the open operator's frame kind.
 * @param[in] _precedence  its precedence.
 * @param[in] _assoc       its association.
 * @param[in] _open        its operator.
 * @param[in] _op          the arriving operator.
 * @param[in] _postfix     whether the arriving one takes its left operand
 *                         and nothing after it: a postfix operator, or a
 *                         mixfix one with a lead.
 * @return D_INTERNAL_EXPR_REDUCE, _STOP, _EXTEND or _NONASSOC.
 */
int
d_internal_expr_decide(
    uint8_t                        _kind,
    int32_t                        _precedence,
    uint8_t                        _assoc,
    const struct dj_parse_expr_op* _open,
    const struct dj_parse_expr_op* _op,
    bool                           _postfix
);


#endif  // DJINTERP_C_PARSE_EXPR_EXPR_INTERNAL_H
