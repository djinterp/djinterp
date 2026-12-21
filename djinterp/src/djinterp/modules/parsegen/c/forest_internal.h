/*******************************************************************************
* djinterp [parsegen]                                          forest_internal.h
*
*   What glr.c and forest.c share and nothing else sees: the walk from a
* forest's top that orders its nodes children first and finds a cycle.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/parsegen/c/forest_internal.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_C_PARSEGEN_FOREST_INTERNAL_H
#define DJINTERP_C_PARSEGEN_FOREST_INTERNAL_H 1

// djinterp
#include "../../../../../inc/djinterp/modules/parsegen/c/glr.h"  // the forest, the GLR parse

#if defined(INT64_MAX)


D_EXTERN_C_BEGIN

/**
 * @brief The nodes a forest's top reaches, each after every node below it, and
 *        whether any of them reaches itself.
 *
 * @param[in]     _forest  the forest; its top must be set.
 * @param[in,out] _arena   where the order is drawn from.
 * @param[out]    _order   receives the nodes, children first; the top is last.
 * @param[out]    _count   receives how many.
 * @param[out]    _cyclic  receives 1 when a node reaches itself; the order is
 *                         then of the nodes with their edges back to an
 *                         ancestor left out.
 * @return 0 on success; -1 when the arena refused.
 */
int
d_parsegen_forest_internal_order(
    const struct dj_parsegen_forest* _forest,
    struct dj_arena*                 _arena,
    uint32_t**                       _order,
    uint32_t*                        _count,
    int*                             _cyclic
);

D_EXTERN_C_END

#endif  // defined(INT64_MAX)


#endif  // DJINTERP_C_PARSEGEN_FOREST_INTERNAL_H
