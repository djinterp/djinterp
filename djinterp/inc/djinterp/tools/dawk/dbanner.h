/*******************************************************************************
* djinterp [tools]                                                     dbanner.h
*
* Banner extension:
*   Builds the node tree for one header's banner.  This is the reference
* extension: it shows what a host has to supply for a stylesheet to say
* anything about a file, and nothing else in the tool knows what a banner is.
*   An extension supplies three things and no more.  Node types, which the
* sheet names with type selectors.  Attributes, which the sheet tests with
* `[name=value]` and which derivations read by name.  Source geometry - line,
* start column, end column, width - which the layout properties compare
* against.  Everything the sheet can say is a consequence of those three.
*   Fields the guide requires but the banner does not carry are emitted as
* nodes with `present` false, because a rule cannot match a node that does not
* exist and `required` would otherwise assert nothing.
*
* HOW TO USE
* ----------
*   dcheck calls it once per file, first: d_banner_build adds the file's node
* and its banner beneath it; for a file with no banner, d_banner_file adds the
* file node alone, and the other extensions build beneath that.
*     uint32_t banner = d_banner_build(tree, path, root);
*     uint32_t file   = d_banner_file(tree, path, root);  // when no banner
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
* path:      /inc/djinterp/tools/dawk/dbanner.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.20
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES AND CONSTANTS
    -------------------
    1.  Constants
         1.  D_BANNER_LINE_MAX
2.  OPERATIONS
    ----------
    1.  Construction
*/

#ifndef DJINTERP_TOOLS_DAWK_DBANNER_H
#define DJINTERP_TOOLS_DAWK_DBANNER_H 1

// djinterp
#include "./dnode.h"  // dj_node_tree
// re_std
#include "../../../re_std/c/cstdint/dstdint.h"  // uint32_t


//==============================================================================
// 1.  TYPES AND CONSTANTS
//==============================================================================

// 1.1    Constants
//------------------------------------------------------------------------------
// 1.1.1
// D_BANNER_LINE_MAX
//   constant: the longest banner line read.  A line beyond this is truncated
// rather than rejected; a banner line that long is already a defect and the
// width rule reports it.
#define D_BANNER_LINE_MAX 512


//==============================================================================
// 2.  OPERATIONS
//==============================================================================

// 2.1    Construction
//------------------------------------------------------------------------------
/**
 * @brief Reads a header's banner block and builds the node tree for it beneath
 *        the file's node.
 *
 * @param[in,out] _tree  the node tree.
 * @param[in]     _path  the path.
 * @param[in]     _root  the tree's root, so the banner's path can be checked
 *                       relative to it.
 * @return the banner node; D_DSS_NO_INDEX when the file has no banner, which
 *         the caller counts as a finding.
 */
uint32_t
d_banner_build(
    struct dj_node_tree* _tree,
    const char*          _path,
    const char*          _root
);

/**
 * @brief Adds a file node carrying `path` (relative to `_root`), `name` and
 *        `top`, the top-level directory.
 *
 * @param[in,out] _tree  the tree to add to.
 * @param[in]     _path  the file's path.
 * @param[in]     _root  the root the walk began at.
 * @return the file node, or `D_DSS_NO_INDEX` when the tree refused it.
 */
uint32_t
d_banner_file(
    struct dj_node_tree* _tree,
    const char*          _path,
    const char*          _root
);


#endif  // DJINTERP_TOOLS_DAWK_DBANNER_H
