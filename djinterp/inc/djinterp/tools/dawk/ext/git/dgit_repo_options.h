/*******************************************************************************
* djinterp [tools]                                           dgit_repo_options.h
*
* What a git repository's walks and its status take as options.
*   The options of dgit_repo.h's history and status, in a header of their
* own, so a unit that fills or reads them need not take the repository's
* whole interface: what d_git_repo_log walks, and what d_git_repo_status
* shows beside the tracked. dgit_repo.h includes this header.
*
* HOW TO USE
* ----------
*     #include "djinterp/tools/dawk/ext/git/dgit_repo_options.h"
*     struct dj_git_status_options o = {0};
*     o.untracked = D_GIT_UNTRACKED_ALL;
*   then hand them to d_git_repo_status, as a log's to d_git_repo_log.
*
* OPTIONS
* -------
*   dj_git_log_options: revisions and revision_count, most, first_parent and
* path. dj_git_status_options: untracked, a dj_git_untracked, and ignored; a
* zeroed one shows what git status shows by default.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/tools/dawk/ext/git/dgit_repo_options.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  Kinds
         1.  dj_git_untracked
    2.  Options
         1.  dj_git_log_options
         2.  dj_git_status_options
*/

#ifndef DJINTERP_TOOLS_DAWK_EXT_GIT_DGIT_REPO_OPTIONS_H
#define DJINTERP_TOOLS_DAWK_EXT_GIT_DGIT_REPO_OPTIONS_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    Kinds
//------------------------------------------------------------------------------
// 1.1.1
// dj_git_untracked
//   enum: how status shows files git does not track, as
//   status.showUntrackedFiles says it.
enum dj_git_untracked
{
    D_GIT_UNTRACKED_NORMAL = 0,  // a directory of them as the directory
    D_GIT_UNTRACKED_NO,          // none
    D_GIT_UNTRACKED_ALL          // every file
};

// 1.2    Options
//------------------------------------------------------------------------------
// 1.2.1
// dj_git_log_options
//   struct: what to walk: revisions to start from - one written ^rev
//   excluding all it reaches - the most commits to give, 0 for all,
//   whether to follow first parents only, and a path that limits the walk
//   to commits that change it, NULL for none.
struct dj_git_log_options
{
    const char* const* revisions;
    size_t             revision_count;
    size_t             most;
    bool               first_parent;
    const char*        path;
};

// 1.2.2
// dj_git_status_options
//   struct: what status shows: untracked files, how, and ignored files.
struct dj_git_status_options
{
    enum dj_git_untracked untracked;
    bool                  ignored;
};


#endif  // DJINTERP_TOOLS_DAWK_EXT_GIT_DGIT_REPO_OPTIONS_H
