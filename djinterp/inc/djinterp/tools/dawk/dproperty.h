/*******************************************************************************
* djinterp [tools]                                                   dproperty.h
*
* Property evaluation:
*   Evaluates one declaration against one matched node, and computes the
* repair when the declaration failed and its expected value is derivable.
*   The registry is the whole of what a sheet can say.  A property that is
* parsed but has no evaluator reports as unevaluated rather than passing,
* because a rule that silently holds is worse than one that visibly cannot
* run yet.
*   A repair exists exactly where the expected value is computable without
* asking a human.  That is a property of the property, not a judgement made
* per rule, and it is what partitions a defect list into the part a tool can
* close and the part it cannot.
*
* HOW TO USE
* ----------
*   dcheck evaluates each matched declaration, and asks for the derived value
* and the repair when one fails:
*     if (!d_property_evaluate(sheet, tree, node, decl, &evaluated) &&
*         d_property_derive(sheet, tree, node, decl, want, sizeof(want)))
*         // want is the value the node should have had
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
* path:      /inc/djinterp/tools/dawk/dproperty.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.20
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  OPERATIONS
    ----------
    1.  Evaluation
    2.  Derivation
    3.  Repair
*/

#ifndef DJINTERP_TOOLS_DAWK_DPROPERTY_H
#define DJINTERP_TOOLS_DAWK_DPROPERTY_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "./dnode.h"    // dj_node_tree
#include "./dschema.h"  // dj_schema
#include "./dss.h"      // dj_dss_sheet, dj_dss_declaration
// re_std
#include "../../../re_std/c/cstdint/dstdint.h"  // uint32_t


//==============================================================================
// 1.  OPERATIONS
//==============================================================================

// 1.1    Evaluation
//------------------------------------------------------------------------------
/**
 * @brief Applies one declaration to one matched node: the engine's one
 *        evaluator, which every driver goes through.
 *
 * @param[in]  _sheet          the sheet.
 * @param[in]  _tree           the node tree.
 * @param[in]  _node           the node's index.
 * @param[in]  _declaration    the declaration, from the sheet.
 * @param[out] _out_evaluated  receives whether the property could be evaluated
 *                             here.
 * @return true when the node holds the declaration, or it could not be
 *         evaluated; false when it fails.
 */
bool
d_property_evaluate(
    const struct dj_dss_sheet*       _sheet,
    struct dj_node_tree*             _tree,
    uint32_t                         _node,
    const struct dj_dss_declaration* _declaration,
    bool*                            _out_evaluated
);

// 1.2    Derivation
//------------------------------------------------------------------------------
/**
 * @brief Computes the value a `content:` declaration says a node should hold.
 *
 * @param[in]  _sheet        the sheet.
 * @param[in]  _tree         the node tree.
 * @param[in]  _node         the node's index.
 * @param[in]  _declaration  the declaration.
 * @param[out] _out          receives the text, terminated.
 * @param[in]  _out_size     the size of `_out`.
 * @return true when the value was derived; false when it needs a source this
 *         build does not have, or does not fit.
 */
bool
d_property_derive(
    const struct dj_dss_sheet*       _sheet,
    struct dj_node_tree*             _tree,
    uint32_t                         _node,
    const struct dj_dss_declaration* _declaration,
    char*                            _out,
    size_t                           _out_size
);

/**
 * @brief Copies out the first run of a node's text that matches a `format:`
 *        pattern: the format repair.
 *
 * @param[in]  _sheet        the sheet.
 * @param[in]  _tree         the node tree.
 * @param[in]  _node         the node's index.
 * @param[in]  _declaration  the declaration.
 * @param[out] _out          receives the text, terminated.
 * @param[in]  _out_size     the size of `_out`.
 * @return true when a run matched and fit; false otherwise.
 */
bool
d_property_format_extract(
    const struct dj_dss_sheet*       _sheet,
    struct dj_node_tree*             _tree,
    uint32_t                         _node,
    const struct dj_dss_declaration* _declaration,
    char*                            _out,
    size_t                           _out_size
);

/**
 * @brief A declaration's first numeric value.
 *
 * @param[in] _sheet        the sheet.
 * @param[in] _declaration  the declaration.
 * @return the number; -1 when the declaration carries none.
 */
double
d_property_number(
    const struct dj_dss_sheet*       _sheet,
    const struct dj_dss_declaration* _declaration
);

// 1.3    Repair
//------------------------------------------------------------------------------
/**
 * @brief Computes the corrected text of a node that failed a geometry property.
 *
 * @param[in]  _tree       the node tree.
 * @param[in]  _node       the node's index.
 * @param[in]  _property   the property's name.
 * @param[in]  _want       the value the property wants.
 * @param[in]  _line_text  the text of the line the node sits on.
 * @param[in]  _derived    the value a `content:` declaration derived, or NULL.
 * @param[out] _out        receives the text, terminated.
 * @param[in]  _out_size   the size of `_out`.
 * @return true when a repair was derived; false when none is derivable without
 *         asking a human.
 */
bool
d_property_repair(
    struct dj_node_tree* _tree,
    uint32_t             _node,
    const char*          _property,
    double               _want,
    const char*          _line_text,
    const char*          _derived,
    char*                _out,
    size_t               _out_size
);

// D_PROPERTY_TEXT_MAX
//   constant: room for one derived or extracted value, terminator included.
#define D_PROPERTY_TEXT_MAX 512

// the linter's properties, as a registry the engine validates sheets against
/**
 * @brief The linter's properties, as a registry the engine validates sheets
 *        against.
 *
 * @return the registry; static, never NULL.
 */
const struct dj_schema*
d_property_schema(void);


#endif  // DJINTERP_TOOLS_DAWK_DPROPERTY_H
