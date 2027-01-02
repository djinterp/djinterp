/*******************************************************************************
* djinterp [container]                                            table_layout.h
*
*   Gamma, the cover over the atomic positions: regions, the owner function,
* anchors, layout-aware access, and the merge and split moves.
*
*   PORTABILITY:
*   C99 / C++11, the framework floors.
*
* HOW TO USE
* ----------
*   Include table_layout.h for the regions over a table's positions:
* d_table_region_make makes a region, d_table_regions_overlap and
* d_table_region_is_merge test regions, and d_table_layout_merge and
* d_table_layout_is_anchor build and read a layout of merged cells.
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
* path:      /inc/djinterp/c/container/table/table_layout.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.02
*                                                            revised: 2026.12.30
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TABLE LAYOUT
    ------------
    1.  Types
         1.  dj_table_region
         2.  dj_table_layout
    2.  The layout cover Gamma
         1.  d_table_region_make
         2.  d_table_region_make2
         3.  d_table_region_singleton
         4.  d_table_region_origin
         5.  d_table_region_span
         6.  d_table_region_extent
         7.  d_table_region_is_merge
         8.  d_table_region_is_merged_along
         9.  d_table_region_contains
         10. d_table_region_anchor
         11. d_table_region_within
         12. d_table_regions_overlap
         13. dj_table_layout
         14. d_table_layout_over
         15. d_table_layout_wears_no_merges
         16. d_table_layout_owner
         17. d_table_layout_span
         18. d_table_layout_anchor_of
         19. d_table_layout_is_anchor
         20. d_table_resolve_index
         21. d_table_resolve
         22. d_table_region_contains2
         23. d_table_layout_owner2
         24. d_table_layout_anchor_of2
         25. d_table_layout_is_anchor2
    3.  Mutation and reordering
         1.  d_table_region_partitions
         2.  d_table_layout_split
         3.  d_table_layout_merge
         4.  d_table_index_fibre
    4.  Operations (cont.)
         1.  d_table_layout_validate
*/

#ifndef DJINTERP_C_CONTAINER_TABLE_LAYOUT_H
#define DJINTERP_C_CONTAINER_TABLE_LAYOUT_H 1

// std
#include <stddef.h>  // offsetof
// djinterp
#include "./table_carrier.h"  // dj_table, D_STATIC_ASSERT
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TABLE LAYOUT
//==============================================================================

// 1.1    Types
//------------------------------------------------------------------------------
// 1.1.1
// dj_table_region
//   struct: the region R_C of a layout cell - a non-empty k-box of atomic
// positions,
//     R_C = ( prod_{r=0..k-1} [origin_r, origin_r + span_r) ) intersect I_T.
// Its extent |R_C| is the product of the spans; it is a MERGE when that exceeds
// one, and merged ALONG coordinate r when span_r exceeds one.  shape(C) is the
// span tuple.
struct dj_table_region
{
    D_INTERNAL_TABLE_EXTENT origin[D_TABLE_MAX_RANK];
    D_INTERNAL_TABLE_EXTENT span[D_TABLE_MAX_RANK];
    uint32_t                rank;
};

// 1.1.2
// dj_table_layout
//   struct: the cover Gamma over a table's atomic positions, given by its
// MERGES alone. Every position no declared merge covers is its own singleton
// cell - the trivial cover Gamma_0 on the rest - so a partition of I_T is
// recovered from the merge list exactly when the merges are in bounds and
// pairwise disjoint, and a layout with no merges IS Gamma_0. The struct owns
// nothing: `merges` is caller-owned, exactly as dj_table's cells are, so a
// compile-time cover in C++ and a parser-accumulated one in C present the same
// object.
struct dj_table_layout
{
    const struct dj_table_region* merges;   // the declared merged cells
    D_INTERNAL_TABLE_EXTENT       count;    // how many
};

// 1.2    The layout cover Gamma
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief The region spanning _spans from _origins, over _rank coordinates.
 *
 * @param[in] _origins  array of `_rank` origin coordinates.
 * @param[in] _spans    array of `_rank` spans, one per coordinate.
 * @param[in] _rank     the number of coordinates.
 * @return A `dj_table_region` at those origins with those spans; coordinates
 *         beyond `_rank` are zeroed.
 */
struct dj_table_region
d_table_region_make(
    const size_t* _origins,
    const size_t* _spans,
    uint32_t      _rank
);

// 1.2.2
/**
 * @brief The rank-2 region spanning _rows x _cols from (_row0, _col0).
 *
 * @param[in] _row0  the leading origin.
 * @param[in] _col0  the trailing origin.
 * @param[in] _rows  the leading span.
 * @param[in] _cols  the trailing span.
 * @return A rank-2 `dj_table_region`.
 */
struct dj_table_region
d_table_region_make2(
    size_t _row0,
    size_t _col0,
    size_t _rows,
    size_t _cols
);

// 1.2.3
/**
 * @brief The singleton region at _index - the layout cell the trivial cover
 *        Gamma_0 gives every atomic position.
 *
 * @param[in] _index  the position the region covers.
 * @return The region covering exactly that one position - every span 1.
 */
struct dj_table_region
d_table_region_singleton(
    struct dj_table_index _index
);

// 1.2.4
/**
 * @brief The region's origin along coordinate _r.
 *
 * @param[in] _region  the region.
 * @param[in] _r       the coordinate.
 * @return the region's origin along coordinate _r.
 */
D_NODISCARD D_INLINE
size_t
d_table_region_origin(
    struct dj_table_region _region,
    uint32_t               _r
)
{
    return (size_t)_region.origin[_r];
}

// 1.2.5
/**
 * @brief The region's span along coordinate _r: shape(C) there.
 *
 * @param[in] _region  the region.
 * @param[in] _r       the coordinate.
 * @return the region's span along _r.
 */
D_NODISCARD D_INLINE
size_t
d_table_region_span(
    struct dj_table_region _region,
    uint32_t               _r
)
{
    return (size_t)_region.span[_r];
}

// 1.2.6
/**
 * @brief |R_C|, the number of atomic positions the region holds - the product
 *        of its spans.
 *
 * @param[in] _region  the region.
 * @return the number of atomic positions the region holds.
 */
D_NODISCARD D_INLINE
size_t
d_table_region_extent(
    struct dj_table_region _region
)
{
    size_t total = 1;

    for (uint32_t r = 0; r < _region.rank; ++r)
    {
        total = total * (size_t)_region.span[r];
    }

    return total;
}

// 1.2.7
/**
 * @brief Whether the region spans more than one atomic position.
 *
 * @param[in] _region  the region to test.
 * @return Nonzero when the region covers more than one position, 0 when it is a
 *         singleton.
 */
int
d_table_region_is_merge(
    struct dj_table_region _region
);

// 1.2.8
/**
 * @brief Whether the region is merged along coordinate _r.
 *
 * @param[in] _region  the region to test.
 * @param[in] _r       the coordinate to test along.
 * @return Nonzero when the region spans more than one position along `_r`.
 */
int
d_table_region_is_merged_along(
    struct dj_table_region _region,
    uint32_t               _r
);

// 1.2.9
/**
 * @brief Whether the region covers the atomic position _index.
 *
 * @param[in] _region  the region.
 * @param[in] _index   the multi-index.
 * @return nonzero if the region covers the atomic position _index.
 */
D_NODISCARD D_INLINE
int
d_table_region_contains(
    struct dj_table_region _region,
    struct dj_table_index  _index
)
{
    if (_index.rank != _region.rank)
    {
        return 0;
    }

    for (uint32_t r = 0; r < _region.rank; ++r)
    {
        size_t c = (size_t)_index.coord[r];

        if ( (c <  (size_t)_region.origin[r]) ||
             (c >= (size_t)_region.origin[r] + (size_t)_region.span[r]) )
        {
            return 0;
        }
    }

    return 1;
}

// 1.2.10
/**
 * @brief The canonical representative that names a merged cell once:
 *        anchor(C) = min_lex R_C.
 *
 * @note For a box that is its origin.
 *
 * @param[in] _region  the region.
 * @return the region's anchor, its origin.
 */
D_NODISCARD D_INLINE
struct dj_table_index
d_table_region_anchor(
    struct dj_table_region _region
)
{
    struct dj_table_index result = { {0}, 0u };

    result.rank = _region.rank;

    for (uint32_t r = 0; r < D_TABLE_MAX_RANK; ++r)
    {
        result.coord[r] = _region.origin[r];
    }

    return result;
}

// 1.2.11
/**
 * @brief Whether the region lies wholly inside a domain. A cover's regions
 *        must, since a layout cell is a region of ATOMIC positions.
 *
 * @param[in] _region  the region to test.
 * @param[in] _domain  the domain it must lie inside.
 * @return Nonzero when the region lies wholly inside the domain, 0 when the
 *         ranks disagree or any coordinate runs past its extent.
 */
int
d_table_region_within(
    struct dj_table_region _region,
    struct dj_table_domain _domain
);

// 1.2.12
/**
 * @brief Whether two regions share any atomic position. A cover's regions must
 *        not: every atomic position lies in exactly one cell. Two boxes overlap
 *        exactly when they overlap on EVERY coordinate.
 *
 * @param[in] _a  the first region.
 * @param[in] _b  the second region.
 * @return Nonzero when the two regions share at least one position, 0 when the
 *         ranks disagree or they are disjoint along any coordinate.
 */
int
d_table_regions_overlap(
    struct dj_table_region _a,
    struct dj_table_region _b
);

// 1.2.13
/**
 * @brief The trivial cover Gamma_0 - no merges, so every atomic position is its
 *        own layout cell.
 *
 * @note This is the ordinary table.
 *
 * @return the cover.
 */
D_NODISCARD D_INLINE
struct dj_table_layout
d_table_layout_none(void)
{
    struct dj_table_layout result = {
        NULL,  // merges
        0      // count
    };

    return result;
}

// 1.2.14
/**
 * @brief The cover given by _count declared merges at _merges.
 *
 * @param[in] _merges  the caller's array of merged regions.
 * @param[in] _count   the number of regions at `_merges`.
 * @return A `dj_table_layout` viewing that array. The layout borrows the
 *         storage and never owns it.
 */
struct dj_table_layout
d_table_layout_over(
    const struct dj_table_region* _merges,
    size_t                        _count
);

// 1.2.15
/**
 * @brief Whether every region is a singleton - the Gamma_0 case.
 *
 * @param[in] _layout  the layout to interrogate.
 * @return Nonzero when the layout declares no merges, 0 when it declares any.
 */
int
d_table_layout_wears_no_merges(
    const struct dj_table_layout* _layout
);

// 1.2.16
/**
 * @brief The layout cell owning the atomic position _index: cell_T(i).
 *
 * @note A declared merge that covers it, or the singleton cell there. Total on
 *       I_T by construction, which is what makes Gamma a cover.
 *
 * @param[in] _layout  the layout.
 * @param[in] _index   the multi-index.
 * @return the layout cell owning the position: a declared merge that covers it,
 *         or the singleton there.
 */
D_NODISCARD D_INLINE
struct dj_table_region
d_table_layout_owner(
    const struct dj_table_layout* _layout,
    struct dj_table_index         _index
)
{
    // the first declared merge covering the position owns it; a valid cover
    // has at most one, so "first" and "the" coincide
    for (size_t i = 0; i < (size_t)_layout->count; ++i)
    {
        if (d_table_region_contains(_layout->merges[i],
                                    _index))
        {
            return _layout->merges[i];
        }
    }

    return d_table_region_singleton(_index);
}

// 1.2.17
/**
 * @brief The region of the position's owner: span_T(i) = R_{cell_T(i)}.
 *
 * @param[in] _layout  the layout.
 * @param[in] _index   the multi-index.
 * @return the region of the position's owner.
 */
D_NODISCARD D_INLINE
struct dj_table_region
d_table_layout_span(
    const struct dj_table_layout* _layout,
    struct dj_table_index         _index
)
{
    return d_table_layout_owner(_layout,
                                _index);
}

// 1.2.18
/**
 * @brief The position every index in a merged region reads as:
 *        anchor(cell_T(i)).
 *
 * @note Off the merges it is the index itself.
 *
 * @param[in] _layout  the layout.
 * @param[in] _index   the multi-index.
 * @return the position the index reads as: its owner's anchor, or the index
 *         itself off the merges.
 */
D_NODISCARD D_INLINE
struct dj_table_index
d_table_layout_anchor_of(
    const struct dj_table_layout* _layout,
    struct dj_table_index         _index
)
{
    return d_table_region_anchor(d_table_layout_owner(_layout,
                                                      _index));
}

// 1.2.19
/**
 * @brief Whether the position names its own cell - i in A_T. A covered
 *        non-anchor position remains a valid index and defers to the cell
 *        anchored elsewhere.
 *
 * @param[in] _layout  the layout to consult.
 * @param[in] _index   the position to test.
 * @return Nonzero when the position names its own cell, 0 when it is covered by
 *         a merge anchored elsewhere.
 */
int
d_table_layout_is_anchor(
    const struct dj_table_layout* _layout,
    struct dj_table_index         _index
);

// 1.2.20
/**
 * @brief LAYOUT-AWARE access at a rank-k index - a pointer to the value the
 *        position reads as, which is its anchor's cell, T[i] =
 *        T[anchor(cell_T(i))].
 *
 * @note The two accesses agree off the merges, so passing Gamma_0 gives exactly
 *       d_table_cell_at_const. NULL when the index is outside I_T.
 *
 * @param[in] _table   the table.
 * @param[in] _layout  the layout.
 * @param[in] _index   the multi-index.
 * @return the value's address, or NULL when the index is outside I_T.
 */
D_NODISCARD D_INLINE
const void*
d_table_resolve_index(
    const struct dj_table*        _table,
    const struct dj_table_layout* _layout,
    struct dj_table_index         _index
)
{
    // an out-of-domain index is undefined under either access
    if (!d_table_contains(_table,
                          _index))
    {
        return NULL;
    }

    // A cover with no merges IS Gamma_0, under which every position anchors
    // itself, so there is nothing to resolve. The ordinary table takes this
    // branch, and the branch is worth its cost by a wide margin: an owner
    // search that can only ever return the singleton still builds a region and
    // an index by value, and a swept read measured 66x the hand-coded baseline
    // without this test and 2.1x with it.
    if (_layout->count == 0)
    {
        return d_table_cell_at_const(_table,
                                     _index);
    }

    return d_table_cell_at_const(_table,
                                 d_table_layout_anchor_of(_layout,
                                                          _index));
}

// 1.2.21
/**
 * @brief The rank-2 d_table_resolve_index.
 *
 * @param[in] _table   the table.
 * @param[in] _layout  the layout.
 * @param[in] _row     the row.
 * @param[in] _col     the column.
 * @return as d_table_resolve_index.
 */
D_NODISCARD D_INLINE
const void*
d_table_resolve(
    const struct dj_table*        _table,
    const struct dj_table_layout* _layout,
    size_t                        _row,
    size_t                        _col
)
{
    // the same trivial-cover shortcut as d_table_resolve_index, taken before
    // an index is built rather than after: constructing one is most of what is
    // left to pay once the owner search is skipped
    if (_layout->count == 0)
    {
        return d_table_at_const(_table,
                                _row,
                                _col);
    }

    return d_table_resolve_index(_table,
                                 _layout,
                                 d_table_index_make2(_row,
                                                     _col));
}

// 1.2.22
/**
 * @brief The rank-2 d_table_region_contains, taking loose coordinates.
 *
 * @param[in] _region  the region.
 * @param[in] _row     the row.
 * @param[in] _col     the column.
 * @return as d_table_region_contains.
 */
D_NODISCARD D_INLINE
int
d_table_region_contains2(
    struct dj_table_region _region,
    size_t                 _row,
    size_t                 _col
)
{
    return d_table_region_contains(_region,
                                   d_table_index_make2(_row,
                                                       _col));
}

// 1.2.23
/**
 * @brief The rank-2 d_table_layout_owner.
 *
 * @param[in] _layout  the layout.
 * @param[in] _row     the row.
 * @param[in] _col     the column.
 * @return as d_table_layout_owner.
 */
D_NODISCARD D_INLINE
struct dj_table_region
d_table_layout_owner2(
    const struct dj_table_layout* _layout,
    size_t                        _row,
    size_t                        _col
)
{
    return d_table_layout_owner(_layout,
                                d_table_index_make2(_row,
                                                    _col));
}

// 1.2.24
/**
 * @brief The rank-2 d_table_layout_anchor_of.
 *
 * @param[in] _layout  the layout.
 * @param[in] _row     the row.
 * @param[in] _col     the column.
 * @return as d_table_layout_anchor_of.
 */
D_NODISCARD D_INLINE
struct dj_table_index
d_table_layout_anchor_of2(
    const struct dj_table_layout* _layout,
    size_t                        _row,
    size_t                        _col
)
{
    return d_table_layout_anchor_of(_layout,
                                    d_table_index_make2(_row,
                                                        _col));
}

// 1.2.25
/**
 * @brief The rank-2 d_table_layout_is_anchor.
 *
 * @param[in] _layout  the layout.
 * @param[in] _row     the row.
 * @param[in] _col     the column.
 * @return as d_table_layout_is_anchor.
 */
D_NODISCARD D_INLINE
int
d_table_layout_is_anchor2(
    const struct dj_table_layout* _layout,
    size_t                        _row,
    size_t                        _col
)
{
    return d_table_layout_is_anchor(_layout,
                                    d_table_index_make2(_row,
                                                        _col));
}

// V.b   Splits
//   containers.tex defines a SPLIT as a refinement of the cover: it replaces a
// cell C by a partition of its OWN region into s >= 2 non-empty pieces,
//     union_a R_a = R_C,   R_a intersect R_b = empty,
// each piece becoming a layout cell C_j = (R_j, v_j, tau_j).  So a split is the
// inverse move to a merge, and it is an OVERLAY move: I_T does not change.
//
//   SPLITTING AN ATOMIC CELL IS A DIFFERENT MOVE.  A singleton region cannot be
// partitioned, so the interface gesture that splits an atomic cell is modelled
// beneath the cover instead: the atomic domain itself is refined to a finer
// I_T' with a projection pi : I_T' -> I_T, and the position i is split exactly
// when |pi^-1(i)| > 1.  d_table_domain_refine and d_table_domain_project are
// that pair; the new subcells are supported on the fibre.
//
//   The two are not interchangeable, and the tex says so plainly: splitting an
// existing cell is an overlay move, splitting an atomic cell is a refinement of
// the index space beneath it.

// 1.3    Mutation and reordering
//------------------------------------------------------------------------------
// 1.3.1
/**
 * @brief Checks that _count pieces really do partition _whole: each piece lies
 *        inside it, no two share a position, and together they account for
 *        every one of its atomic positions. This is the precondition a split
 *        must satisfy, and checking extents rather than walking positions keeps
 *        it O(s^2) in the piece count rather than O(|R_C|).
 *
 * @param[in] _pieces  the candidate pieces.
 * @param[in] _count   how many.
 * @param[in] _whole   the region they must partition.
 * @retval D_TABLE_STATUS_OK                the pieces partition _whole.
 * @retval D_TABLE_STATUS_INVALID_ARGUMENT  _pieces was null with a non-zero
 *                                          count.
 * @retval D_TABLE_STATUS_SHAPE             fewer than two pieces were offered.
 * @retval D_TABLE_STATUS_RANK              a piece has another rank.
 * @retval D_TABLE_STATUS_COVER             a piece escapes _whole, two pieces
 *                                          overlap, or the extents do not sum
 *                                          to |R_C|.
 */
enum dj_table_status
d_table_region_partitions(
    const struct dj_table_region* _pieces,
    size_t                        _count,
    struct dj_table_region        _whole
);

// 1.3.2
/**
 * @brief Replaces the merge at _which by _pieces, which must partition it. The
 *        cover is edited in place in the caller's array: the split cell is
 *        removed, and every piece that is itself a merge is appended. Pieces
 *        that come out singleton are NOT stored, because Gamma_0 already gives
 *        every uncovered position its own cell - storing them would be a second
 *        spelling of the same cover.
 *
 * @note This is the OVERLAY move. Splitting a cell whose region is already a
 *       singleton cannot partition it and is refused; that gesture needs
 *       d_table_domain_refine.
 *
 * @param[in,out] _merges       the caller's merge array, edited in place.
 * @param[in,out] _count        the live merge count, updated on success.
 * @param[in]     _capacity     the array's capacity in regions.
 * @param[in]     _which        the index of the merge to split.
 * @param[in]     _pieces       the partition of that merge's region.
 * @param[in]     _piece_count  how many pieces.
 * @retval D_TABLE_STATUS_OK                the cover was refined.
 * @retval D_TABLE_STATUS_INVALID_ARGUMENT  a required argument was null.
 * @retval D_TABLE_STATUS_DOMAIN            _which names no merge.
 * @retval D_TABLE_STATUS_CAPACITY          the array cannot hold the result.
 * Otherwise, whatever d_table_region_partitions refuses the partition with.
 */
enum dj_table_status
d_table_layout_split(
    struct dj_table_region*       _merges,
    size_t*                       _count,
    size_t                        _capacity,
    size_t                        _which,
    const struct dj_table_region* _pieces,
    size_t                        _piece_count
);

// 1.3.3
/**
 * @brief Adds _region to the cover as a merged cell - the move a split inverts.
 *        The region must lie in I_T and must not meet any cell already
 *        declared, since the cells of a cover partition the atomic domain.
 *
 * @param[in,out] _merges    the caller's merge array, appended to.
 * @param[in,out] _count     the live merge count, updated on success.
 * @param[in]     _capacity  the array's capacity in regions.
 * @param[in]     _region    the region to merge.
 * @param[in]     _domain    the atomic domain the cover lies over.
 * @retval D_TABLE_STATUS_OK                the cell was added.
 * @retval D_TABLE_STATUS_INVALID_ARGUMENT  a required argument was null.
 * @retval D_TABLE_STATUS_SHAPE             the region is a singleton (nothing
 *                                          to merge).
 * @retval D_TABLE_STATUS_DOMAIN            it leaves I_T.
 * @retval D_TABLE_STATUS_COVER             it meets a cell already declared.
 * @retval D_TABLE_STATUS_CAPACITY          the array is full.
 */
enum dj_table_status
d_table_layout_merge(
    struct dj_table_region* _merges,
    size_t*                 _count,
    size_t                  _capacity,
    struct dj_table_region  _region,
    struct dj_table_domain  _domain
);

// 1.3.4
/**
 * @brief Enumerates pi^-1(_coarse) - the refined positions lying over one
 *        coarse position under the subdivision _factors. This is the set an
 *        ATOMIC SPLIT's subcells are supported on, and its size is the product
 *        of the factors.
 *
 * @param[in]  _coarse        the position being split.
 * @param[in]  _factors       the per-coordinate subdivision factors.
 * @param[out] _out           receives the fibre; may be null to measure only.
 * @param[out] _out_capacity  how many indices _out can hold.
 * @return The size of the fibre, whether or not it was written. A caller
 *         passing a null _out, or too small a capacity, receives the count and
 *         writes nothing.
 */
size_t
d_table_index_fibre(
    struct dj_table_index  _coarse,
    const size_t*          _factors,
    struct dj_table_index* _out,
    size_t                 _out_capacity
);

// 1.4    Operations (cont.)
//------------------------------------------------------------------------------
// 1.4.1
/**
 * @brief Checks that the declared merges of a cover really do give a partition
 *        of the atomic domain. Every position no merge covers is its own
 *        singleton cell, so the partition holds exactly when each merge lies
 *        inside I_T and no two merges share a position.
 *
 * @param[in] _layout  the cover to check.
 * @param[in] _domain  the atomic domain the cover lies over.
 * @retval D_TABLE_STATUS_OK                the merges give a partition.
 * @retval D_TABLE_STATUS_INVALID_ARGUMENT  _layout was null.
 * @retval D_TABLE_STATUS_DOMAIN            a merge left I_T or was empty.
 * @retval D_TABLE_STATUS_SHAPE             two merges shared an atomic
 *                                          position.
 */
enum dj_table_status
d_table_layout_validate(
    const struct dj_table_layout* _layout,
    struct dj_table_domain        _domain
);

// layout assertions - drift becomes a compile error rather than a wire-format
// bug, and both dialects compile them
D_STATIC_ASSERT(offsetof(struct dj_table_region,
                         origin) == 0,
                "dj_table_region field drift: the origin must lead");

D_STATIC_ASSERT(offsetof(struct dj_table_region,
                         span) ==
                    (D_TABLE_MAX_RANK * sizeof(D_INTERNAL_TABLE_EXTENT)),
                "dj_table_region field drift: spans must follow the origin");

D_EXTERN_C_END


#endif  // DJINTERP_C_CONTAINER_TABLE_LAYOUT_H
