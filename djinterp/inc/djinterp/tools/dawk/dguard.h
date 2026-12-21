/*******************************************************************************
* djinterp [tools]                                                      dguard.h
*
* Include-guard extension:
*   Builds the node tree for a header's include guard - the `#ifndef`, the
* `#define` and the closing `#endif` comment - as three nodes beneath one
* `guard` node, each carrying the symbol it names.
*   This is the second extension, and it exists partly to prove that one is
* not special.  It contributes its own node types into the same tree the
* banner extension is filling, beneath the same file node, and neither knows
* the other is there.  A sheet may select across both.
*
* HOW TO USE
* ----------
*   dcheck calls it on each header after the file's node is built, and a sheet
* reads the `guard` node beneath it:
*     d_guard_build(tree, file, path);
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
* path:      /inc/djinterp/tools/dawk/dguard.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.20
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  OPERATIONS
    ----------
    1.  Construction
*/

#ifndef DJINTERP_TOOLS_DAWK_DGUARD_H
#define DJINTERP_TOOLS_DAWK_DGUARD_H 1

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
 * @brief Reads a header's include guard and builds its three parts beneath the
 *        file's node.
 *
 * @param[in,out] _tree  the node tree.
 * @param[in]     _file  the file node's index.
 * @param[in]     _path  the path.
 * @return the guard's node; D_DSS_NO_INDEX when the file cannot be read or has
 *         no guard.
 */
uint32_t
d_guard_build(
    struct dj_node_tree* _tree,
    uint32_t             _file,
    const char*          _path
);


#endif  // DJINTERP_TOOLS_DAWK_DGUARD_H
