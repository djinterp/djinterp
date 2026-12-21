/*******************************************************************************
* djinterp [tools]                                                        dgit.c
*
* A scratch stub of dgit.h's three functions, so dcheck links without
* reading git: no history is read, so every file is one git knows nothing of,
* and no node is given a git fact.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/tools/dawk/dgit.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.04
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../inc/djinterp/tools/dawk/dgit.h"  // corresponding header
// std
#include <stddef.h>  // NULL


/*
d_git_read
  A stub: no history is read, so every file is one git knows nothing of.
*/
struct dj_git_history*
d_git_read(
    const char* _root
)
{
    (void)_root;

    return NULL;
}

/*
d_git_build
  A stub: there is no history to build.
*/
bool
d_git_build(
    const struct dj_git_history* _history,
    struct dj_node_tree*         _tree,
    uint32_t                     _file,
    const char*                  _relative
)
{
    (void)_history;
    (void)_tree;
    (void)_file;
    (void)_relative;

    return false;
}

/*
d_git_free
  A stub: d_git_read gives nothing to release.
*/
void
d_git_free(
    struct dj_git_history* _history
)
{
    (void)_history;

    return;
}
