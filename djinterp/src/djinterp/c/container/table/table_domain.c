/*******************************************************************************
* djinterp [container]                                            table_domain.c
*
*   The out-of-line half of table_domain.h: a domain made, refined, projected and
* sliced, and an index read from its coordinates. Each is an ordinary external
* function, linkable from both languages; table_common.h's banner says why none
* is defined inline.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/container/table/table_domain.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.04
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "../../../../../inc/djinterp/c/container/table/table_domain.h"  // corresponding header
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t
// std
#include <stddef.h>  // size_t


/*
d_table_domain_make
  the k-box domain over _rank extents read from _extents.
*/
D_NODISCARD
struct dj_table_domain
d_table_domain_make(
    const size_t* _extents,
    uint32_t      _rank
)
{
    struct dj_table_domain result = {0};
    uint32_t               r      = 0;

    result.rank = _rank;

    for (r = 0; r < D_TABLE_MAX_RANK; ++r)
    {
        result.extent[r] = 0;
    }

    for (r = 0;
         ( (r < _rank) &&
           (r < D_TABLE_MAX_RANK) );
         ++r)
    {
        result.extent[r] = (D_INTERNAL_TABLE_EXTENT)_extents[r];
    }

    return result;
}

/*
d_table_domain_make2
  the rank-2 box of _rows rows and _cols columns.
*/
D_NODISCARD
struct dj_table_domain
d_table_domain_make2(
    size_t _rows,
    size_t _cols
)
{
    size_t e[2] = {0};

    e[0] = _rows;
    e[1] = _cols;

    return d_table_domain_make(e,
                               D_TABLE_RANK_TABLE);
}

/*
d_table_domain_slice_offset
  the atomic position at which the subtable T[_leading] begins.
*/
D_NODISCARD
size_t
d_table_domain_slice_offset(
    struct dj_table_domain _domain,
    size_t                 _leading
)
{
    return (_leading * d_table_domain_slice_extent(_domain));
}

/*
d_table_domain_projection_extent
  the length of the projection along coordinate _r - over a box domain every
position reaches it, so it is that coordinate's extent.
*/
D_NODISCARD
size_t
d_table_domain_projection_extent(
    struct dj_table_domain _domain,
    uint32_t               _r
)
{
    return (size_t)_domain.extent[_r];
}

/*
d_table_domain_refine
  the finer domain I_T' obtained by subdividing each coordinate by its factor in
_factors - the index-space refinement an ATOMIC SPLIT needs. Every position of
I_T becomes a box of prod_r factor_r positions in I_T'. The projection back is
d_table_domain_project.
*/
D_NODISCARD
struct dj_table_domain
d_table_domain_refine(
    struct dj_table_domain _domain,
    const size_t*          _factors
)
{
    struct dj_table_domain result = _domain;

    for (uint32_t r = 0; r < _domain.rank; ++r)
    {
        result.extent[r] = (D_INTERNAL_TABLE_EXTENT)
            ((size_t)_domain.extent[r] * _factors[r]);
    }

    return result;
}

/*
d_table_domain_project
  pi(i') - the coarse index a refined index lies over. With the refinement above
this is coordinatewise integer division by the factor, so pi is total and every
fibre pi^-1(i) is the box of subpositions of i.
*/
D_NODISCARD
struct dj_table_index
d_table_domain_project(
    struct dj_table_index _refined,
    const size_t*         _factors
)
{
    struct dj_table_index result = d_table_index_zero(_refined.rank);

    for (uint32_t r = 0; r < _refined.rank; ++r)
    {
        result.coord[r] = (D_INTERNAL_TABLE_EXTENT)
            ((size_t)_refined.coord[r] / _factors[r]);
    }

    return result;
}

/*
d_table_index_of
  the multi-index over _rank coordinates read from _coords.
*/
D_NODISCARD
struct dj_table_index
d_table_index_of(
    const size_t* _coords,
    uint32_t      _rank
)
{
    struct dj_table_index result = d_table_index_zero(_rank);

    for (uint32_t r = 0;
         ( (r < _rank) &&
           (r < D_TABLE_MAX_RANK) );
         ++r)
    {
        result.coord[r] = (D_INTERNAL_TABLE_EXTENT)_coords[r];
    }

    return result;
}

/*
d_table_index_storable
  whether every coordinate fits a stored extent, and the rank fits this build.
The guard before narrowing an index that has not been checked against a domain.
*/
D_NODISCARD
int
d_table_index_storable(
    const size_t* _coords,
    uint32_t      _rank
)
{
    if (_rank > D_TABLE_MAX_RANK)
    {
        return 0;
    }

    for (uint32_t r = 0; r < _rank; ++r)
    {
        if (!D_TABLE_EXTENT_FITS(_coords[r]))
        {
            return 0;
        }
    }

    return 1;
}
