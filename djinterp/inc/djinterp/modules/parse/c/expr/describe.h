/*******************************************************************************
* djinterp [parse.expr]                                               describe.h
*
*   Expression core v2 as desc describes it: a signature with its operators
* and its roles, an operator, a role, a term with its nodes, and a node. Each
* has facts, for `--help`, a debugger's window, a log record or a tool, and
* prose, for a person: "a sealed expression signature with 30 operators and
* 42 roles".
*   A unit and a header of their own, above desc, so that the core's own
* headers include nothing of desc, and a program that describes none of
* these types links none of this. A description reads its object's fields and
* calls none of the core's functions.
*
* HOW TO USE
* ----------
*   Describe an object as any described type is, by D_DESC_OF:
*     char                  text[256];
*     struct dj_desc_buffer buffer;
*     d_desc_buffer_init(&buffer, text, sizeof(text));
*     d_desc_units_say(D_DESC_OF(dj_parse_expr_signature), &signature,
*                      D_DESC_RING_LINE, D_DESC_LAYERS_ALL, 0u,
*                      d_desc_put_buffer, &buffer);
* or give its facts to a sink, for JSON, text or a log record:
*     d_desc_run_facts(&sink, D_DESC_OF(dj_parse_expr_signature), &signature);
*   A signature's facts nest its operators, under "operators", and its roles,
* under "roles", and a term's nest its nodes, under "nodes": each a list, in
* the order it is stored, an item keyed by its place from 0. The JSON machine
* writes a list as an array, so a node's place is its index. A sink that does
* not want the contents layer is given none of them.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. desc's own options
* choose how much is said and in what form (desc.ring, desc.layers).
*
* CONFIGURATION
* -------------
*   D_CFG_PARSE_EXPR_DESCRIBE (cfg_parse.h), 1 wherever desc is built, leaves
* the descriptions out at 0; desc's knobs (cfg_desc.h) say which of the prose
* and the facts are built, and how much of the prose.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/parse/c/expr/describe.h
* link(s):   /docs/djinterp/modules/parse/c/expr/expression_core_v2.html
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.29
*                                                            revised: 2026.12.30
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DESCRIPTIONS
    ------------
    1.  The language
         1.  dj_desc_type_dj_parse_expr_signature
         2.  dj_desc_type_dj_parse_expr_op
         3.  dj_desc_type_dj_parse_expr_role
    2.  What was read
         1.  dj_desc_type_dj_parse_expr_term
         2.  dj_desc_type_dj_parse_expr_node
*/

#ifndef DJINTERP_C_PARSE_EXPR_DESCRIBE_H
#define DJINTERP_C_PARSE_EXPR_DESCRIBE_H 1

// djinterp
#include "../../../../c/djinterp.h"    // framework root
#include "../../config/c/cfg_parse.h"  // D_INTERNAL_PARSE_EXPR_DESCRIBE

#if (D_INTERNAL_PARSE_EXPR_DESCRIBE == 1)

// djinterp
#include "../../../../c/desc/desc_units.h"  // struct dj_desc_type
#include "./signature.h"                    // dj_parse_expr_signature
#include "./term.h"                         // dj_parse_expr_term


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  DESCRIPTIONS
//==============================================================================
// each is named for D_DESC_OF: D_DESC_OF(dj_parse_expr_term) is
// &dj_desc_type_dj_parse_expr_term. Each type's name is the scope of its
// options: desc.parse_expr_term.ring, once d_desc_declare has declared it. A
// fact with nothing to say is none: an operator that joins no chain has no
// `join`.

// 1.1    The language
//------------------------------------------------------------------------------
// 1.1.1
// dj_desc_type_dj_parse_expr_signature
//   constant: a signature: "a sealed expression signature with 30 operators
// and 42 roles". Its facts: sealed, operator_count, role_count, juxtapose (the
// juxtaposition operator's id), juxtapose_asks (whether the language is asked
// first), operator_capacity and role_capacity; its contents, each operator
// under "operators" and each role under "roles", as the two below give them.
extern const struct dj_desc_type dj_desc_type_dj_parse_expr_signature;

// 1.1.2
// dj_desc_type_dj_parse_expr_op
//   constant: an operator: "an infix expression operator spelled '+', with
// precedence 50", or "a mixfix expression operator begun by '(', with 2
// keywords". Its facts: id, spelling (a mixfix one's first keyword's), form,
// precedence (none for a mixfix one that takes no operand outside its
// keywords), association (an infix one's, and a mixfix one's with a tail),
// join (the operator a chain's links are joined by), flatten, word,
// transparent, commutative, associative and idempotent; and a mixfix one's
// keyword_count, lead, tail, list_hole, min_items, max_items (none where a
// list has no bound), row_operator, rows_operator and hole_mode. A mixfix
// one's contents are its keywords, a list under "keywords", and its
// list's separators, "separator" and "row_separator": the class and the
// spelling of each.
extern const struct dj_desc_type dj_desc_type_dj_parse_expr_op;

// 1.1.3
// dj_desc_type_dj_parse_expr_role
//   constant: a role: "an expression role of token class 4 in operator
// position". Its facts: class, position, kind, operator (the operator it
// begins or stands for), modes (the set of parse modes it is there in; none
// for every mode), callable, callee, adjacent and no_juxtapose.
extern const struct dj_desc_type dj_desc_type_dj_parse_expr_role;

// 1.2    What was read
//------------------------------------------------------------------------------
// 1.2.1
// dj_desc_type_dj_parse_expr_term
//   constant: a term: "an expression term with 7 nodes and a depth of 4". Its
// facts: node_count, depth, root (its root's place among the nodes), holes (how
// many operands were missing, counted by a walk of the nodes), arguments,
// node_capacity and argument_capacity; its contents, each node under "nodes",
// as the one below gives it, an application's with its children's places
// under "operands".
extern const struct dj_desc_type dj_desc_type_dj_parse_expr_term;

// 1.2.2
// dj_desc_type_dj_parse_expr_node
//   constant: a node: "an expression node applying operator 3 to 2 operands".
// Its facts: kind, the operator and the operand_count of an application, the
// class and the value of a leaf, depth, offset, length, grouped, chain,
// juxtaposed, flattened and rows.
extern const struct dj_desc_type dj_desc_type_dj_parse_expr_node;

D_EXTERN_C_END

#endif  // D_INTERNAL_PARSE_EXPR_DESCRIBE


#endif  // DJINTERP_C_PARSE_EXPR_DESCRIBE_H
