/*******************************************************************************
* djinterp [tools]                                                        dgit.h
*
* SCRATCH STUB - not part of the delivered tree.
*   dcheck.c includes this header and calls three functions from it, but
* neither djinterp.zip nor djinterp_7_.zip carries dgit.h or dgit.c (R-26,
* "ext_git as a local hook", is NOT STARTED in the dawk decision register).
* This stub reports "no history" so dcheck links; no sheet reads git facts.
*
* HOW TO USE
* ----------
*   dcheck reads a tree's history once, gives each file's node its facts, and
* frees it; this stub reads no history, so the facts are never there:
*     struct dj_git_history* h = d_git_read(root);
*     d_git_build(h, tree, file, relative);
*     d_git_free(h);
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
* path:      /inc/djinterp/tools/dawk/dgit.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.04
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_TOOLS_DAWK_DGIT_H
#define DJINTERP_TOOLS_DAWK_DGIT_H 1

// std
#include <stdbool.h>  // bool
// djinterp
#include "./dnode.h"  // dj_node_tree
// re_std
#include "../../../re_std/c/cstdint/dstdint.h"  // uint32_t


// dj_git_history
//   struct: a repository's history, private; this stub never makes one.
struct dj_git_history;

/**
 * @brief Reads a repository's history: in this stub, none.
 *
 * @param[in] _root  the repository's root.
 * @return NULL, always: this build reads no history.
 */
struct dj_git_history*
d_git_read(
    const char* _root
);

/**
 * @brief Builds a file's history into the tree: in this stub, nothing.
 *
 * @param[in] _history   the history d_git_read gave.
 * @param[in] _tree      the node tree.
 * @param[in] _file      the file node's index.
 * @param[in] _relative  the file's path, relative to the repository's root.
 * @return false, always: this build has no history to build.
 */
bool
d_git_build(
    const struct dj_git_history* _history,
    struct dj_node_tree*         _tree,
    uint32_t                     _file,
    const char*                  _relative
);

/**
 * @brief Releases a history: in this stub, there is none.
 *
 * @param[in] _history  the history; NULL, as d_git_read gives it.
 */
void
d_git_free(
    struct dj_git_history* _history
);


#endif  // DJINTERP_TOOLS_DAWK_DGIT_H
