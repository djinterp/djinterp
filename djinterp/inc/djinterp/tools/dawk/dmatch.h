/*******************************************************************************
* djinterp [tools]                                                      dmatch.h
*
* Selector matching:
*   Tests a parsed DSS selector against a node.  Matching runs right to left:
* the rightmost compound is tried first and a failure there costs nothing
* further, which is the standard browser optimisation and the reason a sheet
* with many rules stays cheap per node.
*   The matcher knows nothing about what the nodes mean.  It reads type,
* class, attributes and tree position, and nothing else.
*
* HOW TO USE
* ----------
*   A sheet is indexed once, then each node is tested against only the rules its
* type could match:
*     struct dj_match_index* ix = d_match_index_new(sheet);
*     n = d_match_index_candidates(ix, type, rules, capacity);
*     if (d_match_rule(sheet, tree, node, d_dss_rule_at(sheet, rules[i])))
*         // the rule applies to the node
*     d_match_index_free(ix);
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/tools/dawk/dmatch.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.20
*                                                            revised: 2026.12.24
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  OPERATIONS
    ----------
    1.  Matching
    2.  Rule index
    3.  Validation
*/

#ifndef DJINTERP_TOOLS_DAWK_DMATCH_H
#define DJINTERP_TOOLS_DAWK_DMATCH_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "./dnode.h"  // dj_node_tree
#include "./dss.h"    // dj_dss_sheet
// re_std
#include "../../../re_std/c/cstdint/dstdint.h"  // uint32_t


//==============================================================================
// 1.  OPERATIONS
//==============================================================================

// 1.1    Matching
//------------------------------------------------------------------------------
/**
 * @brief Tests one complex selector against one node.
 *
 * @param[in] _sheet     the sheet.
 * @param[in] _tree      the node tree.
 * @param[in] _node      the node's index.
 * @param[in] _selector  the selector's index in the sheet.
 * @return true when the node matches it; false otherwise, or for a missing
 *         sheet, tree or selector.
 */
bool
d_match_selector(
    const struct dj_dss_sheet* _sheet,
    struct dj_node_tree*       _tree,
    uint32_t                   _node,
    uint32_t                   _selector
);

/**
 * @brief Tests a node against a rule's selector list: a match of any one
 *        selector is a match of the rule.
 *
 * @param[in] _sheet  the sheet.
 * @param[in] _tree   the node tree.
 * @param[in] _node   the node's index.
 * @param[in] _rule   the rule.
 * @return true when the node matches the rule; false otherwise.
 */
bool
d_match_rule(
    const struct dj_dss_sheet* _sheet,
    struct dj_node_tree*       _tree,
    uint32_t                   _node,
    const struct dj_dss_rule*  _rule
);

// 1.2    Rule index
//------------------------------------------------------------------------------
// dj_match_index
//   struct: a bound sheet's rules bucketed by the node type their subject
// names, so a node meets only the rules that could match it.
struct dj_match_index;
/**
 * @brief Builds the index of a sheet, which should already be bound.
 *
 * @note An unbound sheet indexes every rule as universal: correct, no faster.
 *
 * @param[in] _sheet  the sheet; it must outlive the index.
 * @return the index, or `NULL` if allocation failed.
 */
struct dj_match_index*
d_match_index_new(
    const struct dj_dss_sheet* _sheet
);

/**
 * @brief Releases a match index.
 *
 * @param[in,out] _index  the index; NULL is accepted, as free accepts it.
 */
void
d_match_index_free(
    struct dj_match_index* _index
);

/**
 * @brief Lists, in ascending rule order, the rules a node of one type could
 *        match.
 *
 * @param[in]  _index     the index.
 * @param[in]  _type      the node's type symbol (`node->type`).
 * @param[out] _out       receives the rule indices.
 * @param[in]  _capacity  its length; the sheet's rule count always suffices.
 * @return how many were written.
 */
size_t
d_match_index_candidates(
    const struct dj_match_index* _index,
    uint32_t                     _type,
    uint32_t*                    _out,
    size_t                       _capacity
);

/**
 * @brief Matches a rule and reports the specificity of its most specific
 *        matching selector, for a CSS cascade.
 *
 * @param[in]  _sheet            the sheet.
 * @param[in]  _tree             the tree.
 * @param[in]  _node             the node.
 * @param[in]  _rule             the rule.
 * @param[out] _out_specificity  receives it; may be `NULL`.
 * @return `true` if any selector of the rule matches.
 */
bool
d_match_rule_specificity(
    const struct dj_dss_sheet* _sheet,
    struct dj_node_tree*       _tree,
    uint32_t                   _node,
    const struct dj_dss_rule*  _rule,
    uint32_t*                  _out_specificity
);

// 1.3    Validation
//------------------------------------------------------------------------------
/**
 * @brief Finds the first simple selector in a sheet that the matcher cannot
 *        evaluate, or that nothing could match: an attribute's text tested
 *        against a number, or its order against a word.
 *
 * @param[in]  _sheet     the sheet.
 * @param[out] _out_line  receives the line of the rule that carries it.
 * @param[out] _out_name  receives its name.
 * @return true when one was found; false when every selector in the sheet is
 *         evaluated.
 */
bool
d_match_unsupported(
    const struct dj_dss_sheet* _sheet,
    uint32_t*                  _out_line,
    const char**               _out_name
);


#endif  // DJINTERP_TOOLS_DAWK_DMATCH_H
