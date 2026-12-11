/*******************************************************************************
* djinterp [c][tools]                                                     dgit.h
*
* SCRATCH STUB - not part of the delivered tree.
*   dcheck.c includes this header and calls three functions from it, but
* neither djinterp.zip nor djinterp_7_.zip carries dgit.h or dgit.c (R-26,
* "ext_git as a local hook", is NOT STARTED in the dawk decision register).
* This stub reports "no history" so dcheck links; no sheet reads git facts.
*
*
* path:      /inc/djinterp/tools/dawk/dgit.h
* link(s):   TBA
* author(s): TBA                                                    created: TBA
*                                                                   revised: TBA
*******************************************************************************/

#ifndef DJINTERP_TOOLS_DAWK_DGIT_H
#define DJINTERP_TOOLS_DAWK_DGIT_H 1

// std
#include <stdbool.h>  // bool
#include <stdint.h>   // uint32_t
// djinterp
#include "./dnode.h"  // dj_node_tree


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
