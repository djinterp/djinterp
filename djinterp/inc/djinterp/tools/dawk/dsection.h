/*******************************************************************************
* djinterp [tools]                                                    dsection.h
*
* Section-delimiter extension:
*   Emits one `delimiter` node for every full-line rule that separates the
* sections of a header - a run of `=` for a section, of `-` for a
* subsection.  Two forms are in use and both are reported: the guide's, with
* the fill directly after `//`, and an older spaced form, `// ===`, which is
* the one most of the tree still carries.  A CMake file's delimiters are
* the same lines with `#` for `//`, and d_section_build_marked reads them.
*   The extension reports which form a line takes; it does not decide which
* form is right.  That belongs to the sheet, so a migration between the two
* is a change of rule rather than a change of code.
*
* HOW TO USE
* ----------
*   dcheck calls it on each C or C++ file after the file's node is built, and on
* a file whose comments open otherwise with the marker they open with:
*     d_section_build(tree, file, path);
*     d_section_build_marked(tree, file, path, "#");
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
* path:      /inc/djinterp/tools/dawk/dsection.h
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

#ifndef DJINTERP_TOOLS_DAWK_DSECTION_H
#define DJINTERP_TOOLS_DAWK_DSECTION_H 1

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
 * @brief Reads a C file's section delimiters, which open with `//`, and builds
 *        them beneath the file's node.
 *
 * @param[in,out] _tree  the node tree.
 * @param[in]     _file  the file node's index.
 * @param[in]     _path  the path.
 * @return the node of the sections; D_DSS_NO_INDEX when the file cannot be
 *         read.
 */
uint32_t
d_section_build(
    struct dj_node_tree* _tree,
    uint32_t             _file,
    const char*          _path
);

// d_section_build_marked reads delimiters whose comment opens with
// `_comment` - "//" as d_section_build reads them, "#" in a CMake file
/**
 * @brief Reads a file's section delimiters whose comment opens with a given
 *        marker, and builds them beneath the file's node.
 *
 * @param[in,out] _tree     the node tree.
 * @param[in]     _file     the file node's index.
 * @param[in]     _path     the path.
 * @param[in]     _comment  the marker: "//" for C, "#" for CMake.
 * @return the node of the sections; D_DSS_NO_INDEX when the file cannot be
 *         read.
 */
uint32_t
d_section_build_marked(
    struct dj_node_tree* _tree,
    uint32_t             _file,
    const char*          _path,
    const char*          _comment
);


#endif  // DJINTERP_TOOLS_DAWK_DSECTION_H
