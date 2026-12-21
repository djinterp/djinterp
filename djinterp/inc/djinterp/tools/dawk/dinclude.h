/*******************************************************************************
* djinterp [tools]                                                    dinclude.h
*
* Include extension:
*   Builds include groups: each maximal run of consecutive `#include` lines is
* one `include-group`, each line an `include`, and each include carries a
* `directive` cell and, when the line has one, a `summary` cell for its
* trailing `//` comment.  A category comment such as `// std` is not an
* include, so it ends a run, which is exactly how the guide groups them.
*   An include with no summary carries an absent summary node, so the guide's
* rule that every include has one can be stated and reported.
*
* HOW TO USE
* ----------
*   dcheck calls it on each C or C++ file after the file's node is built, and a
* sheet reads its `include-group` and `include` nodes:
*     d_include_build(tree, file, path);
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
* path:      /inc/djinterp/tools/dawk/dinclude.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.21
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  OPERATIONS
    ----------
    1.  Construction
*/

#ifndef DJINTERP_TOOLS_DAWK_DINCLUDE_H
#define DJINTERP_TOOLS_DAWK_DINCLUDE_H 1

// djinterp
#include "./dnode.h"  // dj_node_tree
// re_std
#include "../../../re_std/c/cstdint/dstdint.h"  // uint32_t


//==============================================================================
// 1.  OPERATIONS
//==============================================================================

// 1.1    Construction
//------------------------------------------------------------------------------
/**
 * @brief Reads a file's #include lines and builds them, grouped as the file
 *        groups them, beneath the file's node.
 *
 * @param[in,out] _tree  the node tree.
 * @param[in]     _file  the file node's index.
 * @param[in]     _path  the path.
 * @return the node of the includes; D_DSS_NO_INDEX when the file cannot be
 *         read.
 */
uint32_t
d_include_build(
    struct dj_node_tree* _tree,
    uint32_t             _file,
    const char*          _path
);


#endif  // DJINTERP_TOOLS_DAWK_DINCLUDE_H
