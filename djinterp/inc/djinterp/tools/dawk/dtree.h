/*******************************************************************************
* djinterp [tools]                                                       dtree.h
*
* Filesystem tree record source:
*   Declares the one entry point that fills a dj_awk_source with a walk over a
* directory tree.  Files are yielded in document order and the record text is
* the file's path.
*   The walk reads directories through dfs.h, behind this seam, so the
* conforming core never links it.
*
* HOW TO USE
* ----------
*   A source made here gives dawk each file under a directory as a record:
*     struct dj_awk_source source;
*     if (d_awk_source_tree_init(&source, "src"))
*         // each record is a file's path, depth first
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
* path:      /inc/djinterp/tools/dawk/dtree.h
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

#ifndef DJINTERP_TOOLS_DAWK_DTREE_H
#define DJINTERP_TOOLS_DAWK_DTREE_H 1

// std
#include <stdbool.h>  // bool
// djinterp
#include "./dsource.h"  // dj_awk_source


//==============================================================================
// 1.  OPERATIONS
//==============================================================================

// 1.1    Construction
//------------------------------------------------------------------------------
/**
 * @brief Makes a source of every file under a directory, walked depth first.
 *
 * @param[out] _source  the descriptor, caller-owned; only the walk's state
 *                      behind it is allocated.
 * @param[in]  _root    the directory's path.
 * @return true when the walk is ready; false when it cannot be allocated.
 */
bool
d_awk_source_tree_init(
    struct dj_awk_source* _source,
    const char*           _root
);


#endif  // DJINTERP_TOOLS_DAWK_DTREE_H
