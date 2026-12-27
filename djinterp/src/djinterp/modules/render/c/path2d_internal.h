/*******************************************************************************
* djinterp [render]                                            path2d_internal.h
*
*   Walking a path as straight lines, for path2d.h's own sources and
* raster2d.c, which fills one. Nothing installs it.
*   A walk gives one step at a time: a move, a line, a close, or the end. A
* curve comes as as many lines as keep it within the tolerance, evenly spread
* along its parameter (Wang's bound on how far a cubic strays from its
* chords).
*
* HOW TO USE
* ----------
*     struct dj_path2d_walk walk;
*
*     d_path2d_internal_walk_begin(&walk, path, tolerance);
*     while (d_path2d_internal_walk_next(&walk)) { ... walk.step, .from, .to }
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
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/render/c/path2d_internal.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  WALKS
    -----
    1.  The walk
         1.  dj_path2d_walk
         2.  d_path2d_internal_walk_begin
         3.  d_path2d_internal_walk_next
*/

#ifndef DJINTERP_C_RENDER_PATH2D_INTERNAL_H
#define DJINTERP_C_RENDER_PATH2D_INTERNAL_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../inc/djinterp/modules/render/c/path2d.h"  // dj_path2d
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t


//==============================================================================
// 1.  WALKS
//==============================================================================

// 1.1    The walk
//------------------------------------------------------------------------------
// 1.1.1
// dj_path2d_walk
//   struct: a walk along a path, and the step it is on.
struct dj_path2d_walk
{
    // the step: D_PATH2D_MOVE, _LINE or _CLOSE, and its two ends, which are
    // one place for a move
    enum dj_path2d_verb step;
    struct dj_point2d   from;
    struct dj_point2d   to;

    // where the walk is
    const struct dj_path2d* path;
    double                  tolerance;
    size_t                  verb;       // the next to read
    size_t                  point;
    struct dj_point2d       start;      // where the part began
    struct dj_point2d       curve[4];   // the curve being walked
    uint32_t                curve_at;   // how many of its lines are given
    uint32_t                curve_end;  // and how many it has
};

// 1.1.2
/**
 * @brief Begins a walk before a path's first step.
 *
 * @param[out] _walk       the walk.
 * @param[in]  _path       the path, which must not change under it.
 * @param[in]  _tolerance  how far from a curve its lines may stray.
 */
void
d_path2d_internal_walk_begin(
    struct dj_path2d_walk*  _walk,
    const struct dj_path2d* _path,
    double                  _tolerance
);

// 1.1.3
/**
 * @brief Takes the next step.
 *
 * @param[in,out] _walk  the walk.
 * @return true, or false at the path's end.
 */
bool
d_path2d_internal_walk_next(
    struct dj_path2d_walk* _walk
);


#endif  // DJINTERP_C_RENDER_PATH2D_INTERNAL_H
