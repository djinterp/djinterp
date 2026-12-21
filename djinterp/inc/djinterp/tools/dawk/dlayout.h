/*******************************************************************************
* djinterp [tools]                                                     dlayout.h
*
* Layout:
*   Two things a formatter needs and a selector engine does not provide on its
* own.  The first is the computed value of a property for a node: which rule
* supplies `display` for this row?  The second is table layout, which lines up
* a column across a run of independent lines.
*   Table layout is the vertical alignment the guide keeps asking for under
* different names - trailing include comments, function names after their
* return types, parameter names, variable names in a run of declarations.
* Each is a table: rows are lines, cells are runs within them, and a column
* starts where its widest predecessor plus its gap puts it.  One mechanism,
* four rules.
*   A uniform-slot grid, which is what text_lineup produces for a generated
* token list, is the degenerate table in which every column has one width.
*
* HOW TO USE
* ----------
*   dcheck asks it for a property's computed value on a node, and whether a
* table's columns line up, and repairs one that does not:
*     const char* v = d_layout_computed(sheet, tree, node, "display");
*     if (!d_layout_table_holds(sheet, tree, table, &evaluated))
*         d_layout_table_repair(sheet, tree, table, path, &refusal);
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. The sheet says where
* each column starts.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/tools/dawk/dlayout.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.21
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  OPERATIONS
    ----------
    1.  Computed values
    2.  Table layout
*/

#ifndef DJINTERP_TOOLS_DAWK_DLAYOUT_H
#define DJINTERP_TOOLS_DAWK_DLAYOUT_H 1

// std
#include <stdbool.h>  // bool
// djinterp
#include "./dnode.h"  // dj_node_tree
#include "./dss.h"    // dj_dss_sheet
// re_std
#include "../../../re_std/c/cstdint/dstdint.h"  // uint32_t


//==============================================================================
// 1.  OPERATIONS
//==============================================================================

// 1.1    Computed values
//------------------------------------------------------------------------------
/**
 * @brief The text of the computed value a node's matching rules give a
 *        property: the first value of the winning declaration.
 *
 * @param[in] _sheet     the sheet.
 * @param[in] _tree      the node tree.
 * @param[in] _node      the node's index.
 * @param[in] _property  the property's name.
 * @return the text; NULL when no matching rule declares the property, or its
 *         value is no text.
 */
const char*
d_layout_computed(
    const struct dj_dss_sheet* _sheet,
    struct dj_node_tree*       _tree,
    uint32_t                   _node,
    const char*                _property
);

/**
 * @brief The computed value a property has on a node, as a number.
 *
 * @param[in] _sheet     the sheet.
 * @param[in] _tree      the node tree.
 * @param[in] _node      the node's index.
 * @param[in] _property  the property's name.
 * @param[in] _default   what to give when there is none.
 * @return the number; `_default` when no matching rule declares the property,
 *         or its value is no number.
 */
double
d_layout_computed_number(
    const struct dj_dss_sheet* _sheet,
    struct dj_node_tree*       _tree,
    uint32_t                   _node,
    const char*                _property,
    double                     _default
);

// 1.2    Table layout
//------------------------------------------------------------------------------
/**
 * @brief Whether a table's cells start at its columns' computed starts, row by
 *        row.
 *
 * @param[in]     _sheet          the sheet.
 * @param[in,out] _tree           the node tree.
 * @param[in]     _table          the table node's index.
 * @param[out]    _out_evaluated  receives whether the table had rows to check.
 * @return true when every cell starts at its column, or there are no rows;
 *         false otherwise.
 */
bool
d_layout_table_holds(
    const struct dj_dss_sheet* _sheet,
    struct dj_node_tree*       _tree,
    uint32_t                   _table,
    bool*                      _out_evaluated
);

/**
 * @brief Rewrites a table's lines so that each cell starts at its column's
 *        computed start.
 *
 * @param[in]     _sheet        the sheet.
 * @param[in,out] _tree         the node tree.
 * @param[in]     _table        the table node's index.
 * @param[in]     _path         the file's path.
 * @param[out]    _out_refusal  receives why no repair was made, or NULL; may be
 *                              NULL.
 * @return true when the lines were rewritten; false otherwise.
 */
bool
d_layout_table_repair(
    const struct dj_dss_sheet* _sheet,
    struct dj_node_tree*       _tree,
    uint32_t                   _table,
    const char*                _path,
    const char**               _out_refusal
);


#endif  // DJINTERP_TOOLS_DAWK_DLAYOUT_H
