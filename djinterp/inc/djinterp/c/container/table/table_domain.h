/*******************************************************************************
* djinterp [container]                                            table_domain.h
*
*   The index space. The multi-index i in N^k, the k-box I_T it ranges over, and
* the order both carry. Index and domain are one concept and one file because
* the module's central theorem spans them: the lexicographic order on
* multi-indices and the row-major linear order on the box are the SAME order,
* and d_table_index_lex_compare must agree with d_table_domain_linear on every
* pair of valid indices. Splitting them puts the two halves of that agreement in
* different files.
*
*   Also here: the refinement pair (I_T' and pi) an ATOMIC SPLIT needs, since
* a
* refinement is a statement about the index space and nothing else.
*
*   No storage.  Nothing in this header knows a table has cells.
*
*   PORTABILITY:
*   C99 / C++11, the framework floors.
*
* HOW TO USE
* ----------
*   Include table_domain.h for the table's index space: d_table_domain_make2 and
* its kin make a k-box, d_table_index_of maps a multi-index to a position, and
* d_table_domain_refine narrows a domain.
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
* path:      /inc/djinterp/c/container/table/table_domain.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.02
*                                                            revised: 2026.12.30
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TABLE DOMAIN
    ------------
    1.  Types
         1.  dj_table_index
    2.  The multi-index
         1.  d_table_index_zero
         2.  d_table_index_make2
         3.  d_table_index_of
         4.  d_table_index_at
         5.  d_table_index_storable
         6.  d_table_index_equal
         7.  d_table_index_lex_compare
         8.  dj_table_domain
    3.  The domain I_T
         1.  d_table_domain_make
         2.  d_table_domain_make2
         3.  d_table_domain_rank
         4.  d_table_domain_extent
         5.  d_table_domain_rows
         6.  d_table_domain_cols
         7.  d_table_domain_size
         8.  d_table_domain_empty
         9.  d_table_domain_stride
         10. d_table_domain_contains
         11. d_table_domain_contains2
         12. d_table_domain_linear
         13. d_table_domain_linear2
         14. d_table_domain_index_of
         15. d_table_domain_slice_extent
         16. d_table_domain_slice_offset
         17. d_table_domain_projection_extent
         18. d_table_domain_equal
         19. d_table_domain_refine
         20. d_table_domain_project
*/

#ifndef DJINTERP_C_CONTAINER_TABLE_DOMAIN_H
#define DJINTERP_C_CONTAINER_TABLE_DOMAIN_H 1

// std
#include <stddef.h>  // offsetof
// djinterp
#include "./table_common.h"  // D_TABLE_MAX_RANK, D_TABLE_RANK_TABLE
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TABLE DOMAIN
//==============================================================================

// 1.1    Types
//------------------------------------------------------------------------------
// 1.1.1
// dj_table_index
//   struct: a multi-index i in N^k - the coordinate tuple that addresses one
// atomic position. A table is addressed by coordinate: the address of a cell
// IS its multi-index, which is why a table needs no path apparatus. The
// coordinates sit INLINE, so an index is a value: returned, compared and
// serialized without an allocator. `rank` is how many of them are live.
struct dj_table_index
{
    D_INTERNAL_TABLE_EXTENT coord[D_TABLE_MAX_RANK];
    uint32_t                rank;
};

// 1.2    The multi-index
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief The origin of a rank-_rank index space, every coordinate 0.
 *
 * @param[in] _rank  the number of coordinates.
 * @return the origin.
 */
D_NODISCARD D_INLINE
struct dj_table_index
d_table_index_zero(
    uint32_t _rank
)
{
    struct dj_table_index result = { {0}, 0u };

    result.rank = _rank;

    for (uint32_t r = 0; r < D_TABLE_MAX_RANK; ++r)
    {
        result.coord[r] = 0;
    }

    return result;
}

// 1.2.2
/**
 * @brief The rank-2 multi-index (_row, _column) - the row-and-column case,
 *        which is common enough to name.
 *
 * @note Narrowing is lossless where the caller has established that both
 *       coordinates lie in a domain.
 *
 * @param[in] _row     the row.
 * @param[in] _column  the column.
 * @return the multi-index.
 */
D_NODISCARD D_INLINE
struct dj_table_index
d_table_index_make2(
    size_t _row,
    size_t _column
)
{
    struct dj_table_index result = d_table_index_zero(D_TABLE_RANK_TABLE);

    result.coord[0] = (D_INTERNAL_TABLE_EXTENT)_row;
    result.coord[1] = (D_INTERNAL_TABLE_EXTENT)_column;

    return result;
}

// 1.2.3
/**
 * @brief The multi-index over _rank coordinates read from _coords.
 *
 * @param[in] _coords  array of `_rank` coordinates.
 * @param[in] _rank    the number of coordinates.
 * @return A `dj_table_index` holding those coordinates; positions beyond
 *         D_TABLE_MAX_RANK are dropped.
 */
struct dj_table_index
d_table_index_of(
    const size_t* _coords,
    uint32_t      _rank
);

// 1.2.4
/**
 * @brief Coordinate _r of a multi-index, widened to the addressing width.
 *
 * @param[in] _index  the multi-index.
 * @param[in] _r      the coordinate.
 * @return the coordinate, widened.
 */
D_NODISCARD D_INLINE
size_t
d_table_index_at(
    struct dj_table_index _index,
    uint32_t              _r
)
{
    return (size_t)_index.coord[_r];
}

// 1.2.5
/**
 * @brief Whether every coordinate fits a stored extent, and the rank fits this
 *        build. The guard before narrowing an index that has not been checked
 *        against a domain.
 *
 * @param[in] _coords  array of `_rank` coordinates.
 * @param[in] _rank    the number of coordinates.
 * @return Nonzero when the coordinates fit the representable index space, 0
 *         when the rank exceeds D_TABLE_MAX_RANK or a coordinate is out of
 *         range.
 */
int
d_table_index_storable(
    const size_t* _coords,
    uint32_t      _rank
);

// 1.2.6
/**
 * @brief Whether two multi-indices denote the same position.
 *
 * @note Coordinate separation is automatic - distinct coordinates are distinct
 *       labels - so index identity is componentwise and needs no comparator.
 *       Indices of different rank are never equal.
 *
 * @param[in] _a  the first multi-index.
 * @param[in] _b  the second multi-index.
 * @return nonzero if two multi-indices denote the same position.
 */
D_NODISCARD D_INLINE
int
d_table_index_equal(
    struct dj_table_index _a,
    struct dj_table_index _b
)
{
    if (_a.rank != _b.rank)
    {
        return 0;
    }

    for (uint32_t r = 0; r < _a.rank; ++r)
    {
        if (_a.coord[r] != _b.coord[r])
        {
            return 0;
        }
    }

    return 1;
}

// 1.2.7
/**
 * @brief The lexicographic order on multi-indices - the order a table carries,
 *        each coordinate bearing the order of N.
 *
 * @note The first coordinate dominates and later ones break its ties. Returns a
 *       negative value, zero, or a positive value as _a precedes, equals, or
 *       follows _b.
 *
 * @param[in] _a  the first multi-index.
 * @param[in] _b  the second multi-index.
 * @return a negative value, zero or a positive value as _a precedes, equals or
 *         follows _b.
 */
D_NODISCARD D_INLINE
int
d_table_index_lex_compare(
    struct dj_table_index _a,
    struct dj_table_index _b
)
{
    uint32_t common = ((_a.rank < _b.rank) ? _a.rank : _b.rank);

    for (uint32_t r = 0; r < common; ++r)
    {
        if (_a.coord[r] != _b.coord[r])
        {
            return ((_a.coord[r] < _b.coord[r]) ? -1 : 1);
        }
    }

    // a proper prefix precedes its extensions
    if (_a.rank != _b.rank)
    {
        return ((_a.rank < _b.rank) ? -1 : 1);
    }

    return 0;
}

// 1.2.8
// dj_table_domain
//   struct: the valid indices I_T of a rectangular rank-k table - the k-box
//     I_T = {0..e_0-1} x ... x {0..e_{k-1}-1}, each coordinate's range fixed
// independently. It carries the k extents and nothing else: a rectangular
// domain IS its bounds, and an index is valid exactly when every coordinate
// passes its own range check. An empty domain is a legitimate value. A 0 x 3
// domain is a zero-row table that REMEMBERS its width, so rows may be appended
// to it; that is why the extents are not derived from the cell count.
struct dj_table_domain
{
    D_INTERNAL_TABLE_EXTENT extent[D_TABLE_MAX_RANK];
    uint32_t                rank;
};

// 1.3    The domain I_T
//------------------------------------------------------------------------------
// 1.3.1
/**
 * @brief The k-box domain over _rank extents read from _extents.
 *
 * @param[in] _extents  array of `_rank` extents, one per coordinate.
 * @param[in] _rank     the number of coordinates.
 * @return A `dj_table_domain` over the given extents; coordinates beyond
 *         `_rank` are zeroed.
 */
struct dj_table_domain
d_table_domain_make(
    const size_t* _extents,
    uint32_t      _rank
);

// 1.3.2
/**
 * @brief The rank-2 box of _rows rows and _cols columns.
 *
 * @param[in] _rows  the leading extent.
 * @param[in] _cols  the trailing extent.
 * @return A rank-2 `dj_table_domain` over the two extents.
 */
struct dj_table_domain
d_table_domain_make2(
    size_t _rows,
    size_t _cols
);

// 1.3.3
/**
 * @brief The domain's rank: k, the number of coordinates.
 *
 * @param[in] _domain  the domain.
 * @return the domain's rank, k.
 */
D_NODISCARD D_INLINE
uint32_t
d_table_domain_rank(
    struct dj_table_domain _domain
)
{
    return _domain.rank;
}

// 1.3.4
/**
 * @brief The bound on coordinate _r, widened to the addressing width.
 *
 * @param[in] _domain  the domain.
 * @param[in] _r       the coordinate.
 * @return the bound on coordinate _r, widened to the addressing width.
 */
D_NODISCARD D_INLINE
size_t
d_table_domain_extent(
    struct dj_table_domain _domain,
    uint32_t               _r
)
{
    return (size_t)_domain.extent[_r];
}

// 1.3.5
/**
 * @brief The first extent - the row count of a rank-2 table.
 *
 * @param[in] _domain  the domain.
 * @return the first extent - the row count of a rank-2 table.
 */
D_NODISCARD D_INLINE
size_t
d_table_domain_rows(
    struct dj_table_domain _domain
)
{
    return (size_t)_domain.extent[0];
}

// 1.3.6
/**
 * @brief The second extent - the column count of a rank-2 table.
 *
 * @param[in] _domain  the domain.
 * @return the second extent - the column count of a rank-2 table.
 */
D_NODISCARD D_INLINE
size_t
d_table_domain_cols(
    struct dj_table_domain _domain
)
{
    return ((_domain.rank > 1) ? (size_t)_domain.extent[1] : 0);
}

// 1.3.7
/**
 * @brief |T| = |I_T|, the product of the extents.
 *
 * @note A rank-0 domain holds exactly one position (the empty product), which
 *       is the scalar case.
 *
 * @param[in] _domain  the domain.
 * @return the product of the extents; 1 for a rank-0 domain.
 */
D_NODISCARD D_INLINE
size_t
d_table_domain_size(
    struct dj_table_domain _domain
)
{
    size_t total = 1;

    for (uint32_t r = 0; r < _domain.rank; ++r)
    {
        total = total * (size_t)_domain.extent[r];
    }

    return total;
}

// 1.3.8
/**
 * @brief Whether the domain holds no atomic position.
 *
 * @note A zero extent on ANY coordinate empties the box, so a 0 x 3 domain is
 *       empty and still has a width of 3.
 *
 * @param[in] _domain  the domain.
 * @return nonzero if the domain holds no atomic position.
 */
D_NODISCARD D_INLINE
int
d_table_domain_empty(
    struct dj_table_domain _domain
)
{
    for (uint32_t r = 0; r < _domain.rank; ++r)
    {
        if (_domain.extent[r] == 0)
        {
            return 1;
        }
    }

    return 0;
}

// 1.3.9
/**
 * @brief The atomic step between consecutive positions along coordinate _r -
 *        the product of the extents BELOW it.
 *
 * @note The last coordinate has stride 1, which is what makes the linear order
 *       row-major.
 *
 * @param[in] _domain  the domain.
 * @param[in] _r       the coordinate.
 * @return the atomic step between consecutive positions along coordinate _r -
 *         the product of the extents BELOW it.
 */
D_NODISCARD D_INLINE
size_t
d_table_domain_stride(
    struct dj_table_domain _domain,
    uint32_t               _r
)
{
    size_t step = 1;

    for (uint32_t q = _r + 1; q < _domain.rank; ++q)
    {
        step = step * (size_t)_domain.extent[q];
    }

    return step;
}

// 1.3.10
/**
 * @brief Whether _index is a valid index of I_T.
 *
 * @note For a box domain this is the conjunction of the per-coordinate range
 *       checks; an index that fails it is UNDEFINED, not blank. The bounds
 *       widen to the index width, never the reverse, so a coordinate beyond any
 *       extent answers false rather than wrapping.
 *
 * @param[in] _domain  the domain.
 * @param[in] _index   the multi-index.
 * @return nonzero if _index is a valid index of I_T.
 */
D_NODISCARD D_INLINE
int
d_table_domain_contains(
    struct dj_table_domain _domain,
    struct dj_table_index  _index
)
{
    // an index of another rank addresses a different space
    if (_index.rank != _domain.rank)
    {
        return 0;
    }

    for (uint32_t r = 0; r < _domain.rank; ++r)
    {
        if ((size_t)_index.coord[r] >= (size_t)_domain.extent[r])
        {
            return 0;
        }
    }

    return 1;
}

// 1.3.11
/**
 * @brief The rank-2 d_table_domain_contains, taking loose coordinates.
 *
 * @param[in] _domain  the domain.
 * @param[in] _row     the row.
 * @param[in] _column  the column.
 * @return as d_table_domain_contains.
 */
D_NODISCARD D_INLINE
int
d_table_domain_contains2(
    struct dj_table_domain _domain,
    size_t                 _row,
    size_t                 _column
)
{
    return ( (_domain.rank == D_TABLE_RANK_TABLE)   &&
             (_row    < (size_t)_domain.extent[0])  &&
             (_column < (size_t)_domain.extent[1]) );
}

// 1.3.12
/**
 * @brief The position of _index in the atomic order - the generalised row-major
 *        offset sum_r i_r * stride_r.
 *
 * @note This is the order-isomorphism from the lexicographic order on I_T onto
 *       {0..|T|-1}: the SAME order the table carries, written as an integer,
 *       which is why cells may be stored contiguously without choosing an order
 *       the tex has not already fixed. Unchecked: the caller has established
 *       validity with d_table_domain_contains.
 *
 * @param[in] _domain  the domain.
 * @param[in] _index   the multi-index.
 * @return the position of _index in the atomic order - the generalised
 *         row-major offset sum_r i_r * stride_r.
 */
D_NODISCARD D_INLINE
size_t
d_table_domain_linear(
    struct dj_table_domain _domain,
    struct dj_table_index  _index
)
{
    size_t step = 1;

    // accumulate from the fastest-varying coordinate outwards, so the strides
    // are built once rather than recomputed per coordinate
    uint32_t r = _domain.rank;

    size_t offset = 0;

    while (r != 0)
    {
        --r;

        offset = offset + ((size_t)_index.coord[r] * step);
        step   = step * (size_t)_domain.extent[r];
    }

    return offset;
}

// 1.3.13
/**
 * @brief The rank-2 d_table_domain_linear - row * cols + column.
 *
 * @param[in] _domain  the domain.
 * @param[in] _row     the row.
 * @param[in] _column  the column.
 * @return as d_table_domain_linear.
 */
D_NODISCARD D_INLINE
size_t
d_table_domain_linear2(
    struct dj_table_domain _domain,
    size_t                 _row,
    size_t                 _column
)
{
    return ((_row * (size_t)_domain.extent[1]) + _column);
}

// 1.3.14
/**
 * @brief The inverse of d_table_domain_linear - the multi-index at atomic
 *        position _linear.
 *
 * @note Unchecked; _linear must be below |T|.
 *
 * @param[in] _domain  the domain.
 * @param[in] _linear  the linear position.
 * @return the inverse of d_table_domain_linear - the multi-index at atomic
 *         position _linear.
 */
D_NODISCARD D_INLINE
struct dj_table_index
d_table_domain_index_of(
    struct dj_table_domain _domain,
    size_t                 _linear
)
{
    struct dj_table_index result = d_table_index_zero(_domain.rank);

    // peel the fastest-varying coordinate first, which is the last
    uint32_t r = _domain.rank;

    while (r != 0)
    {
        --r;

        result.coord[r] =
            (D_INTERNAL_TABLE_EXTENT)(_linear % (size_t)_domain.extent[r]);
        _linear = _linear / (size_t)_domain.extent[r];
    }

    return result;
}

// 1.3.15
/**
 * @brief The length of the rank-(k-1) subtable T[p] obtained by fixing the
 *        leading coordinate - bracketing a prefix leaves the suffix set, whose
 *        size is the product of the remaining extents.
 *
 * @param[in] _domain  the domain.
 * @return the length of the rank-(k-1) subtable T[p] obtained by fixing the
 *         leading coordinate - bracketing a prefix leaves the suffix set, whose
 *         size is the product of the remaining extents.
 */
D_NODISCARD D_INLINE
size_t
d_table_domain_slice_extent(
    struct dj_table_domain _domain
)
{
    size_t total = 1;

    for (uint32_t r = 1; r < _domain.rank; ++r)
    {
        total = total * (size_t)_domain.extent[r];
    }

    return total;
}

// 1.3.16
/**
 * @brief The atomic position at which the subtable T[_leading] begins.
 *
 * @param[in] _domain   the domain the slice lives in.
 * @param[in] _leading  the index of the leading slice.
 * @return The linear offset, in positions, at which that slice begins.
 */
size_t
d_table_domain_slice_offset(
    struct dj_table_domain _domain,
    size_t                 _leading
);

// 1.3.17
/**
 * @brief The length of the projection along coordinate _r - over a box domain
 *        every position reaches it, so it is that coordinate's extent.
 *
 * @param[in] _domain  the domain to project.
 * @param[in] _r       the coordinate to project along.
 * @return The length of the projection along `_r`, which over a box domain is
 *         that coordinate's extent.
 */
size_t
d_table_domain_projection_extent(
    struct dj_table_domain _domain,
    uint32_t               _r
);

// 1.3.18
/**
 * @brief Whether two domains admit exactly the same indices.
 *
 * @param[in] _a  the first domain.
 * @param[in] _b  the second domain.
 * @return nonzero if two domains admit exactly the same indices.
 */
D_NODISCARD D_INLINE
int
d_table_domain_equal(
    struct dj_table_domain _a,
    struct dj_table_domain _b
)
{
    if (_a.rank != _b.rank)
    {
        return 0;
    }

    for (uint32_t r = 0; r < _a.rank; ++r)
    {
        if (_a.extent[r] != _b.extent[r])
        {
            return 0;
        }
    }

    return 1;
}

// 1.3.19
/**
 * @brief The finer domain I_T' obtained by subdividing each coordinate by its
 *        factor in _factors - the index-space refinement an ATOMIC SPLIT needs.
 *        Every position of I_T becomes a box of prod_r factor_r positions in
 *        I_T'. The projection back is d_table_domain_project.
 *
 * @param[in] _domain   the domain to subdivide.
 * @param[in] _factors  per-coordinate subdivision factors.
 * @return The finer domain obtained by multiplying each coordinate's extent by
 *         its factor.
 */
struct dj_table_domain
d_table_domain_refine(
    struct dj_table_domain _domain,
    const size_t*          _factors
);

// 1.3.20
/**
 * @brief The coarse index a refined index lies over: pi(i'). With the
 *        refinement above this is coordinatewise integer division by the
 *        factor, so pi is total and every fibre pi^-1(i) is the box of
 *        subpositions of i.
 *
 * @param[in] _refined  an index in the refined domain.
 * @param[in] _factors  the per-coordinate factors the domain was refined by.
 * @return The corresponding index in the coarse domain, each coordinate divided
 *         by its factor.
 */
struct dj_table_index
d_table_domain_project(
    struct dj_table_index _refined,
    const size_t*         _factors
);

// layout assertions - drift becomes a compile error rather than a wire-format
// bug, and both dialects compile them
D_STATIC_ASSERT(offsetof(struct dj_table_index,
                         coord) == 0,
                "dj_table_index field drift: the coordinates must lead");
D_STATIC_ASSERT(offsetof(struct dj_table_index,
                         rank) ==
                    (D_TABLE_MAX_RANK * sizeof(D_INTERNAL_TABLE_EXTENT)),
                "dj_table_index field drift: rank must follow the coordinates");
D_STATIC_ASSERT(offsetof(struct dj_table_domain,
                         extent) == 0,
                "dj_table_domain field drift: the extents must lead");
D_STATIC_ASSERT(offsetof(struct dj_table_domain,
                         rank) ==
                    (D_TABLE_MAX_RANK * sizeof(D_INTERNAL_TABLE_EXTENT)),
                "dj_table_domain field drift: rank must follow the extents");
D_STATIC_ASSERT(sizeof(D_INTERNAL_TABLE_EXTENT) <= sizeof(size_t),
                "an extent must be storable in the addressing width");
D_STATIC_ASSERT(D_TABLE_MAX_RANK >= D_TABLE_RANK_TABLE,
                "the rank cap must admit the row-and-column table");

D_EXTERN_C_END


#endif  // DJINTERP_C_CONTAINER_TABLE_DOMAIN_H
