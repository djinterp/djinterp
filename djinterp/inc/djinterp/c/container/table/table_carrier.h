/*******************************************************************************
* djinterp [container]                                           table_carrier.h
*
*   The CELL-HOMOGENEOUS carrier: one cell type serves every cell, so the
* cells sit contiguously in the atomic order and the type is carried as a
* single byte width.  Also the caller-chosen storage strategy, and the
* structural mutation that changes I_T.
*
*   PORTABILITY:
*   C99 / C++11, the framework floors.
*
* HOW TO USE
* ----------
*   Include table_carrier.h for the table's storage, one cell type for every
* cell: d_table_over wraps a caller's cells, d_table_set writes one,
* d_table_push_row, d_table_pop_row, d_table_resize and d_table_clear change its
* shape.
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
* path:      /inc/djinterp/c/container/table/table_carrier.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.02
*                                                            revised: 2026.12.30
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TABLE CARRIER
    -------------
    1.  Types
         1.  dj_table
         2.  dj_table_alloc
    2.  The carrier   (the CELL-HOMOGENEOUS table)
         1.  d_table_domain_of
         2.  d_table_rank
         3.  d_table_over
         4.  d_table_over2
         5.  d_table_empty_of
         6.  d_table_size
         7.  d_table_bytes
         8.  d_table_capacity_bytes
         9.  d_table_row_bytes
         10. d_table_row_capacity
         11. d_table_is_empty
         12. d_table_contains
         13. d_table_contains2
         14. d_table_holds_invariant
         15. d_table_cell_at
         16. d_table_cell
         17. d_table_cell_const
         18. d_table_cell_at_const
         19. d_table_at_index
         20. d_table_at
         21. d_table_at_const
         22. d_table_row
         23. d_table_row_const
         24. d_table_get
         25. d_table_set
    3.  The storage strategy
         1.  dj_table_alloc
         2.  d_table_alloc_can_grow
    4.  Structural mutation Structural mutation changes I_T itself - appending
         1.  d_table_reserve_rows
         2.  d_table_push_row
         3.  d_table_insert_row
         4.  d_table_erase_row
         5.  d_table_pop_row
         6.  d_table_insert_column
         7.  d_table_erase_column
         8.  d_table_resize
         9.  d_table_fill
         10. d_table_swap_rows
         11. d_table_clear
         12. d_table_release
         13. d_table_bytes_equal
*/

#ifndef DJINTERP_C_CONTAINER_TABLE_CARRIER_H
#define DJINTERP_C_CONTAINER_TABLE_CARRIER_H 1

// std
#include <stddef.h>  // offsetof
// djinterp
#include "./table_domain.h"  // dj_table_domain, dj_table_index, D_STATIC_ASSERT
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TABLE CARRIER
//==============================================================================

// 1.1    Types
//------------------------------------------------------------------------------
// 1.1.1
// dj_table
//   struct: the cell-homogeneous rank-2 table - the tex's T_ and I_T in their
// lowered form. One cell type serves every cell, so the cell type is carried
// as a single byte width and the cells sit contiguously in the atomic
// (row-major, lexicographic) order. The rectangularity invariant is the
// module's one structural claim: the
// cells in use are exactly rows * cols, and every operation that changes the
// domain restores it before returning. The struct owns nothing - ownership is
// the caller's, or the allocator's - so copying it copies a view, and
// d_table_release is the only thing that frees.
struct dj_table
{
    unsigned char*          cells;      // row-major, |T| * cell_size bytes
    D_INTERNAL_TABLE_EXTENT extent[D_TABLE_MAX_RANK];   // the k bounds
    D_INTERNAL_TABLE_EXTENT cell_size;  // sizeof(tau); ONE size for all cells
    D_INTERNAL_TABLE_EXTENT capacity;   // BYTES the buffer holds
    uint32_t                rank;       // k
};

// 1.1.2
// dj_table_alloc
//   struct: the caller's storage strategy. Structural mutation needs memory;
// this module refuses to choose where it comes from, so every growing
// operation takes one of these and there is no default anywhere in the core. A
// table over a fixed buffer passes a zeroed dj_table_alloc and gets
// D_TABLE_STATUS_CAPACITY instead of a hidden malloc - which is what BOUNDED
// means, made mechanical.
struct dj_table_alloc
{
    void* (*reallocate)(void*  _context,    // a null _block means allocate
                        void*  _block,
                        size_t _old_size,
                        size_t _new_size);
    void  (*release)(void*  _context,       // may be null
                     void*  _block,
                     size_t _size);
    void*   context;                        // passed through untouched
};

// 1.2    The carrier   (the CELL-HOMOGENEOUS table)
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief The domain I_T of a table - the projection that lets every domain
 *        query above apply to a table without restating it.
 *
 * @param[in] _table  the table.
 * @return the table's domain.
 */
D_NODISCARD D_INLINE
struct dj_table_domain
d_table_domain_of(
    const struct dj_table* _table
)
{
    struct dj_table_domain result = { {0}, 0u };

    result.rank = _table->rank;

    for (uint32_t r = 0; r < D_TABLE_MAX_RANK; ++r)
    {
        result.extent[r] = _table->extent[r];
    }

    return result;
}

// 1.2.2
/**
 * @brief The table's rank: k, the number of coordinates the table is
 *        addressed by.
 *
 * @param[in] _table  the table.
 * @return the table's rank, k.
 */
D_NODISCARD D_INLINE
uint32_t
d_table_rank(
    const struct dj_table* _table
)
{
    return _table->rank;
}

// 1.2.3
/**
 * @brief A rank-k table laid over caller-owned memory. _cells must hold at
 *        least _capacity_bytes bytes; the table starts with the domain
 *        _extents. No allocation, no ownership: the constructor a static
 *        buffer, a stack array, or a C++ container's own storage uses.
 *
 * @param[in,out] _cells           the caller's cell buffer; may be NULL for an
 *                                 empty table.
 * @param[in]     _extents         array of `_rank` extents, one per coordinate.
 * @param[in]     _rank            the number of coordinates; must not exceed
 *                                 D_TABLE_MAX_RANK.
 * @param[in]     _cell_size       the size, in bytes, of a single cell.
 * @param[in]     _capacity_bytes  the size, in bytes, of the buffer at
 *                                 `_cells`.
 * @return A `dj_table` viewing the caller's buffer. The table borrows the
 *         storage and never owns it.
 */
struct dj_table
d_table_over(
    void*         _cells,
    const size_t* _extents,
    uint32_t      _rank,
    size_t        _cell_size,
    size_t        _capacity_bytes
);

// 1.2.4
/**
 * @brief The rank-2 d_table_over, taking a row capacity as the trio (rows,
 *        cols, row_capacity) the row-and-column table is usually built with.
 *
 * @param[in,out] _cells         the caller's cell buffer; may be NULL for an
 *                               empty table.
 * @param[in]     _rows          the leading extent.
 * @param[in]     _cols          the trailing extent.
 * @param[in]     _cell_size     the size, in bytes, of a single cell.
 * @param[in]     _row_capacity  the number of rows the buffer can hold.
 * @return A rank-2 `dj_table` viewing the caller's buffer.
 */
struct dj_table
d_table_over2(
    void*  _cells,
    size_t _rows,
    size_t _cols,
    size_t _cell_size,
    size_t _row_capacity
);

// 1.2.5
/**
 * @brief An empty rank-2 table of known width and cell size, owning nothing.
 *        Rows may be appended to it once an allocator is supplied, because the
 *        width is remembered rather than inferred from the (absent) cells.
 *
 * @param[in] _cols       the trailing extent the empty table is shaped to.
 * @param[in] _cell_size  the size, in bytes, of a single cell.
 * @return A `dj_table` with no cells but a settled column count, so a later
 *         fill need not restate the shape.
 */
struct dj_table
d_table_empty_of(
    size_t _cols,
    size_t _cell_size
);

// 1.2.6
/**
 * @brief |T|, the number of atomic cells.
 *
 * @param[in] _table  the table.
 * @return the number of atomic cells, |T|.
 */
D_NODISCARD D_INLINE
size_t
d_table_size(
    const struct dj_table* _table
)
{
    return d_table_domain_size(d_table_domain_of(_table));
}

// 1.2.7
/**
 * @brief The number of cell bytes in use - the runtime sizeof of the table's
 *        contents, |T| * cell_size.
 *
 * @note (The struct's own sizeof is a compile-time constant and says nothing
 *       about the cells.)
 *
 * @param[in] _table  the table.
 * @return the number of cell bytes in use - the runtime sizeof of the table's
 *         contents, |T| * cell_size.
 */
D_NODISCARD D_INLINE
size_t
d_table_bytes(
    const struct dj_table* _table
)
{
    return (d_table_size(_table) * (size_t)_table->cell_size);
}

// 1.2.8
/**
 * @brief The number of cell bytes the buffer holds, in use or not.
 *
 * @param[in] _table  the table.
 * @return the number of cell bytes the buffer holds, in use or not.
 */
D_NODISCARD D_INLINE
size_t
d_table_capacity_bytes(
    const struct dj_table* _table
)
{
    return (size_t)_table->capacity;
}

// 1.2.9
/**
 * @brief The byte length of one leading slice - the product of every extent but
 *        the first, times the cell size.
 *
 * @note For a rank-2 table, one row.
 *
 * @param[in] _table  the table.
 * @return the byte length of one leading slice - the product of every extent
 *         but the first, times the cell size.
 */
D_NODISCARD D_INLINE
size_t
d_table_row_bytes(
    const struct dj_table* _table
)
{
    return (d_table_domain_slice_extent(d_table_domain_of(_table)) *
            (size_t)_table->cell_size);
}

// 1.2.10
/**
 * @brief The leading slices the buffer can hold AT THE CURRENT SHAPE - a
 *        derived quantity, recomputed on demand rather than stored, so that a
 *        shape change cannot leave it describing a slice of a different size.
 *
 * @param[in] _table  the table to measure.
 * @return The number of leading slices the buffer can hold at the current
 *         shape, or 0 when the table is zero-width.
 */
size_t
d_table_row_capacity(
    const struct dj_table* _table
);

// 1.2.11
/**
 * @brief Whether the table holds no atomic cell.
 *
 * @param[in] _table  the table.
 * @return nonzero if the table holds no atomic cell.
 */
D_NODISCARD D_INLINE
int
d_table_is_empty(
    const struct dj_table* _table
)
{
    return d_table_domain_empty(d_table_domain_of(_table));
}

// 1.2.12
/**
 * @brief Whether _index is a valid index of this table.
 *
 * @param[in] _table  the table.
 * @param[in] _index  the multi-index.
 * @return nonzero if _index is a valid index of this table.
 */
D_NODISCARD D_INLINE
int
d_table_contains(
    const struct dj_table* _table,
    struct dj_table_index  _index
)
{
    return d_table_domain_contains(d_table_domain_of(_table),
                                   _index);
}

// 1.2.13
/**
 * @brief The rank-2 d_table_contains, taking loose coordinates.
 *
 * @param[in] _table   the table.
 * @param[in] _row     the row.
 * @param[in] _column  the column.
 * @return as d_table_contains.
 */
D_NODISCARD D_INLINE
int
d_table_contains2(
    const struct dj_table* _table,
    size_t                 _row,
    size_t                 _column
)
{
    return ( (_table->rank == D_TABLE_RANK_TABLE)   &&
             (_row    < (size_t)_table->extent[0])  &&
             (_column < (size_t)_table->extent[1]) );
}

// 1.2.14
/**
 * @brief Whether the rectangularity invariant holds - the cells in use fit the
 *        bytes the buffer holds, the rank is within this build's cap, and a
 *        buffer-less table carries no capacity. The predicate the debug knob
 *        checks and the conformance test asserts after every structural
 *        operation.
 *
 * @param[in] _table  the table to check.
 * @return Nonzero when the table's rank, extents and capacity are mutually
 *         consistent, 0 when any of them contradicts the others.
 */
int
d_table_holds_invariant(
    const struct dj_table* _table
);

// 1.2.15
/**
 * @brief A pointer to the cell at _index - val_T applied to a valid index, in
 *        its lowered (byte) form.
 *
 * @note Unchecked; the caller has established validity.
 *
 * @param[in,out] _table  the table.
 * @param[in]     _index  the multi-index.
 * @return a pointer to the cell at _index - val_T applied to a valid index, in
 *         its lowered (byte) form.
 */
D_NODISCARD D_INLINE
void*
d_table_cell_at(
    struct dj_table*      _table,
    struct dj_table_index _index
)
{
    return (void*)(_table->cells +
                   (d_table_domain_linear(d_table_domain_of(_table),
                                          _index) *
                    (size_t)_table->cell_size));
}

// 1.2.16
/**
 * @brief The rank-2 d_table_cell_at.
 *
 * @note Unchecked.
 *
 * @param[in,out] _table   the table.
 * @param[in]     _row     the row.
 * @param[in]     _column  the column.
 * @return as d_table_cell_at.
 */
D_NODISCARD D_INLINE
void*
d_table_cell(
    struct dj_table* _table,
    size_t           _row,
    size_t           _column
)
{
    return (void*)(_table->cells +
                   ((((_row * (size_t)_table->extent[1]) + _column)) *
                    (size_t)_table->cell_size));
}

// 1.2.17
/**
 * @brief The read-only d_table_cell.
 *
 * @param[in] _table   the table.
 * @param[in] _row     the row.
 * @param[in] _column  the column.
 * @return as d_table_cell.
 */
D_NODISCARD D_INLINE
const void*
d_table_cell_const(
    const struct dj_table* _table,
    size_t                 _row,
    size_t                 _column
)
{
    return (const void*)(_table->cells +
                         ((((_row * (size_t)_table->extent[1]) + _column)) *
                          (size_t)_table->cell_size));
}

// 1.2.18
/**
 * @brief The read-only, rank-k d_table_cell_at.
 *
 * @param[in] _table  the table.
 * @param[in] _index  the multi-index.
 * @return as d_table_cell_at.
 */
D_NODISCARD D_INLINE
const void*
d_table_cell_at_const(
    const struct dj_table* _table,
    struct dj_table_index  _index
)
{
    return (const void*)(_table->cells +
                         (d_table_domain_linear(d_table_domain_of(_table),
                                                _index) *
                          (size_t)_table->cell_size));
}

// 1.2.19
/**
 * @brief The checked, rank-k cell pointer - NULL when the index is outside I_T.
 *
 * @note NULL here reports a FORMAL condition (the index is undefined) and is
 *       the C spelling of the C++ face's std::out_of_range.
 *
 * @param[in,out] _table  the table.
 * @param[in]     _index  the multi-index.
 * @return the checked, rank-k cell pointer - NULL when the index is outside
 *         I_T.
 */
D_NODISCARD D_INLINE
void*
d_table_at_index(
    struct dj_table*      _table,
    struct dj_table_index _index
)
{
    // an out-of-domain index is undefined, not blank
    if (!d_table_contains(_table,
                          _index))
    {
        return NULL;
    }

    return d_table_cell_at(_table,
                           _index);
}

// 1.2.20
/**
 * @brief The checked rank-2 cell pointer, or NULL off the domain.
 *
 * @param[in,out] _table   the table.
 * @param[in]     _row     the row.
 * @param[in]     _column  the column.
 * @return the checked rank-2 cell pointer, or NULL off the domain.
 */
D_NODISCARD D_INLINE
void*
d_table_at(
    struct dj_table* _table,
    size_t           _row,
    size_t           _column
)
{
    if (!d_table_contains2(_table,
                           _row,
                           _column))
    {
        return NULL;
    }

    return d_table_cell(_table,
                        _row,
                        _column);
}

// 1.2.21
/**
 * @brief The read-only d_table_at.
 *
 * @param[in] _table   the table.
 * @param[in] _row     the row.
 * @param[in] _column  the column.
 * @return as d_table_at.
 */
D_NODISCARD D_INLINE
const void*
d_table_at_const(
    const struct dj_table* _table,
    size_t                 _row,
    size_t                 _column
)
{
    if (!d_table_contains2(_table,
                           _row,
                           _column))
    {
        return NULL;
    }

    return d_table_cell_const(_table,
                              _row,
                              _column);
}

// 1.2.22
/**
 * @brief A pointer to the first cell of the leading slice T[_leading].
 *
 * @note The slice's length is d_table_domain_slice_extent and its stride is one
 *       cell, so a slice is contiguous. Unchecked.
 *
 * @param[in,out] _table    the table.
 * @param[in]     _leading  the leading coordinate's value: which slice.
 * @return a pointer to the first cell of the leading slice T[_leading].
 */
D_NODISCARD D_INLINE
void*
d_table_row(
    struct dj_table* _table,
    size_t           _leading
)
{
    return (void*)(_table->cells + (_leading * d_table_row_bytes(_table)));
}

// 1.2.23
/**
 * @brief The read-only d_table_row.
 *
 * @param[in] _table    the table.
 * @param[in] _leading  the leading coordinate's value: which slice.
 * @return as d_table_row.
 */
D_NODISCARD D_INLINE
const void*
d_table_row_const(
    const struct dj_table* _table,
    size_t                 _leading
)
{
    return (const void*)(_table->cells +
                         (_leading * d_table_row_bytes(_table)));
}

// 1.2.24
/**
 * @brief Copy the cell at (_row, _column) into _out - the byte-copy form of
 *        val_T, for a caller holding a cell of the right width but not its
 *        type.
 *
 * @param[in]  _table   the table to read; must not be NULL.
 * @param[in]  _row     the leading coordinate.
 * @param[in]  _column  the trailing coordinate.
 * @param[out] _out     destination for the cell's bytes; must not be NULL.
 * @return A `dj_table_status`: success when the cell was copied out, or the
 *         status naming why it could not be.
 */
enum dj_table_status
d_table_get(
    const struct dj_table* _table,
    size_t                 _row,
    size_t                 _column,
    void*                  _out
);

// 1.2.25
/**
 * @brief Overwrite the cell at (_row, _column) from _value - element mutation,
 *        which leaves I_T fixed.
 *
 * @param[in,out] _table   the table to write; must not be NULL.
 * @param[in]     _row     the leading coordinate.
 * @param[in]     _column  the trailing coordinate.
 * @param[in]     _value   source bytes for the cell; must not be NULL.
 * @return A `dj_table_status`: success when the cell was written, or the status
 *         naming why it could not be.
 */
enum dj_table_status
d_table_set(
    struct dj_table* _table,
    size_t           _row,
    size_t           _column,
    const void*      _value
);

// 1.3    The storage strategy
//------------------------------------------------------------------------------
// 1.3.1
/**
 * @brief The storage strategy that allocates nothing.
 *
 * @note A table carrying it cannot grow past its buffer and reports
 *       D_TABLE_STATUS_CAPACITY when asked to.
 *
 * @return the strategy.
 */
D_NODISCARD D_INLINE
struct dj_table_alloc
d_table_alloc_none(void)
{
    struct dj_table_alloc result = {
        NULL,  // reallocate
        NULL,  // release
        NULL   // context
    };

    return result;
}

// 1.3.2
/**
 * @brief Whether a strategy can supply more memory.
 *
 * @param[in] _alloc  the allocation strategy to interrogate; may be NULL.
 * @return Nonzero when the strategy can reallocate, 0 when it is absent or
 *         fixed-size.
 */
int
d_table_alloc_can_grow(
    const struct dj_table_alloc* _alloc
);

// 1.4    Structural mutation Structural mutation changes I_T itself - appending
//------------------------------------------------------------------------------
// a row alters a bound function, hence the domain - so it needs storage and
// spare capacity. These are the operations that can fail, and they are defined
// out of line: they loop, they may allocate, and inlining them would buy
// nothing the domain algebra above has not already bought. Every one preserves
// rectangularity or refuses; a row of the wrong width is a SHAPE error, not a
// truncation.

// 1.4.1
/**
 * @brief Ensures the buffer can hold _rows rows at the current width without
 *        further growth. The domain I_T is untouched: reserving is not a
 *        structural change, it is the removal of a reason for one to fail.
 *
 * @param[in,out] _table  the table whose buffer may grow.
 * @param[in]     _rows   the row count to make room for.
 * @param[in]     _alloc  the caller's storage strategy.
 * @retval D_TABLE_STATUS_OK                the room exists or was made.
 * @retval D_TABLE_STATUS_INVALID_ARGUMENT  _table was null.
 * @retval D_TABLE_STATUS_OVERFLOW          the byte count would overflow.
 * @retval D_TABLE_STATUS_CAPACITY          passed on from
 *                                          d_internal_table_ensure_bytes.
 * @retval D_TABLE_STATUS_NO_MEMORY         passed on from
 *                                          d_internal_table_ensure_bytes.
 */
enum dj_table_status
d_table_reserve_rows(
    struct dj_table*             _table,
    size_t                       _rows,
    const struct dj_table_alloc* _alloc
);

// 1.4.2
/**
 * @brief Appends a row - d_table_insert_row at the end.
 *
 * @param[in,out] _table  the table to append to.
 * @param[in]     _row    the cells of the new row; null means a zeroed row.
 * @param[in]     _width  the number of cells in _row.
 * @param[in]     _alloc  the caller's storage strategy.
 * @return A dj_table_status value, per d_table_insert_row.
 */
enum dj_table_status
d_table_push_row(
    struct dj_table*             _table,
    const void*                  _row,
    size_t                       _width,
    const struct dj_table_alloc* _alloc
);

// 1.4.3
/**
 * @brief Inserts a row of _width cells at index _at, shifting the rows at and
 *        after it one position later. Structural mutation: it alters a bound
 *        function, hence the domain I_T. Rectangularity is preserved or the
 *        insertion is refused - a row of the wrong width is a shape error,
 *        never a truncation.
 *
 * @note An empty table adopts _width as its column count, which is how a table
 *       built row by row acquires a shape; a non-empty table requires the
 *       widths to agree.
 *
 * @param[in,out] _table  the table to insert into.
 * @param[in]     _at     the index the new row takes; must not exceed the row
 *                        count.
 * @param[in]     _row    the cells of the new row; null means a zeroed row.
 * @param[in]     _width  the number of cells in _row.
 * @param[in]     _alloc  the caller's storage strategy.
 * @retval D_TABLE_STATUS_OK                the row was inserted.
 * @retval D_TABLE_STATUS_INVALID_ARGUMENT  _table was null.
 * @retval D_TABLE_STATUS_DOMAIN            _at exceeded the row count.
 * @retval D_TABLE_STATUS_SHAPE             _width disagreed with the table's
 *                                          width.
 * @retval D_TABLE_STATUS_CAPACITY          passed on from
 *                                          d_internal_table_ensure_bytes.
 * @retval D_TABLE_STATUS_NO_MEMORY         passed on from
 *                                          d_internal_table_ensure_bytes.
 * @retval D_TABLE_STATUS_OVERFLOW          passed on from
 *                                          d_internal_table_ensure_bytes.
 */
enum dj_table_status
d_table_insert_row(
    struct dj_table*             _table,
    size_t                       _at,
    const void*                  _row,
    size_t                       _width,
    const struct dj_table_alloc* _alloc
);

// 1.4.4
/**
 * @brief Removes the row at _at, shifting the rows after it one position
 *        earlier. Removal never needs storage, so it takes no strategy and
 *        cannot fail mechanically.
 *
 * @param[in,out] _table  the table to erase from.
 * @param[in]     _at     the row to remove.
 * @retval D_TABLE_STATUS_OK                the row was removed.
 * @retval D_TABLE_STATUS_INVALID_ARGUMENT  _table was null.
 * @retval D_TABLE_STATUS_DOMAIN            _at was not a valid row index.
 */
enum dj_table_status
d_table_erase_row(
    struct dj_table* _table,
    size_t           _at
);

// 1.4.5
/**
 * @brief Removes the last row.
 *
 * @param[in,out] _table  the table to shorten.
 * @retval D_TABLE_STATUS_OK                a row was removed.
 * @retval D_TABLE_STATUS_INVALID_ARGUMENT  _table was null.
 * @retval D_TABLE_STATUS_DOMAIN            the table had no rows.
 */
enum dj_table_status
d_table_pop_row(
    struct dj_table* _table
);

// 1.4.6
/**
 * @brief Inserts a column of _height cells at index _at, widening every row.
 *        Because the row stride changes, every row moves; the rows are walked
 *        from the last backwards so that a row's destination never lands on a
 *        row not yet moved.
 *
 * @param[in,out] _table   the table to widen.
 * @param[in]     _at      the index the new column takes; must not exceed the
 *                         column count.
 * @param[in]     _column  the cells of the new column, one per row; null means
 *                         zeroed cells.
 * @param[in]     _height  the number of cells in _column.
 * @param[in]     _alloc   the caller's storage strategy.
 * @retval D_TABLE_STATUS_OK                the column was inserted.
 * @retval D_TABLE_STATUS_INVALID_ARGUMENT  _table was null.
 * @retval D_TABLE_STATUS_RANK              _table is not a row-and-column
 *                                          table.
 * @retval D_TABLE_STATUS_DOMAIN            _at exceeded the column count.
 * @retval D_TABLE_STATUS_SHAPE             _height disagreed with the row
 *                                          count.
 * @retval D_TABLE_STATUS_OVERFLOW          the wider table's size does not fit,
 *                                          or passed on from
 *                                          d_internal_table_ensure_bytes.
 * @retval D_TABLE_STATUS_CAPACITY          passed on from
 *                                          d_internal_table_ensure_bytes.
 * @retval D_TABLE_STATUS_NO_MEMORY         passed on from
 *                                          d_internal_table_ensure_bytes.
 */
enum dj_table_status
d_table_insert_column(
    struct dj_table*             _table,
    size_t                       _at,
    const void*                  _column,
    size_t                       _height,
    const struct dj_table_alloc* _alloc
);

// 1.4.7
/**
 * @brief Removes the column at _at, narrowing every row. The rows are walked
 *        forwards, each landing at or before its old seat.
 *
 * @param[in,out] _table  the table to narrow.
 * @param[in]     _at     the column to remove.
 * @retval D_TABLE_STATUS_OK                the column was removed.
 * @retval D_TABLE_STATUS_INVALID_ARGUMENT  _table was null.
 * @retval D_TABLE_STATUS_DOMAIN            _at was not a valid column index.
 */
enum dj_table_status
d_table_erase_column(
    struct dj_table* _table,
    size_t           _at
);

// 1.4.8
/**
 * @brief Reshapes the table to _rows x _cols, preserving the cells the two
 *        domains share and filling the rest from _fill. The direction of the
 *        walk follows the direction of the width change, so no cell is
 *        overwritten before it has moved.
 *
 * @param[in,out] _table  the table to reshape.
 * @param[in]     _rows   the new row extent.
 * @param[in]     _cols   the new column extent.
 * @param[in]     _fill   the cell new positions take; null means zeroed cells.
 * @param[in]     _alloc  the caller's storage strategy.
 * @retval D_TABLE_STATUS_OK                the table was reshaped.
 * @retval D_TABLE_STATUS_INVALID_ARGUMENT  _table was null.
 * @retval D_TABLE_STATUS_CAPACITY          passed on from
 *                                          d_internal_table_ensure_bytes.
 * @retval D_TABLE_STATUS_NO_MEMORY         passed on from
 *                                          d_internal_table_ensure_bytes.
 * @retval D_TABLE_STATUS_OVERFLOW          passed on from
 *                                          d_internal_table_ensure_bytes.
 */
enum dj_table_status
d_table_resize(
    struct dj_table*             _table,
    size_t                       _rows,
    size_t                       _cols,
    const void*                  _fill,
    const struct dj_table_alloc* _alloc
);

// 1.4.9
/**
 * @brief Overwrites every cell with _value. Element mutation throughout: I_T is
 *        left exactly as it was.
 *
 * @param[in,out] _table  the table to overwrite.
 * @param[in]     _value  the cell to replicate; null means zeroed cells.
 * @retval D_TABLE_STATUS_OK                the cells were written.
 * @retval D_TABLE_STATUS_INVALID_ARGUMENT  _table was null.
 */
enum dj_table_status
d_table_fill(
    struct dj_table* _table,
    const void*      _value
);

// 1.4.10
/**
 * @brief Exchanges the cells of rows _a and _b. Allocation-free: with _scratch
 *        it is three row moves, and without it a chunked exchange through a
 *        small automatic buffer, so a bounded table can still permute its rows.
 *
 * @param[in,out] _table    the table whose rows exchange.
 * @param[in]     _a        one row index.
 * @param[in]     _b        the other row index.
 * @param[in,out] _scratch  a buffer of at least one row's bytes, or null.
 * @retval D_TABLE_STATUS_OK                the rows were exchanged.
 * @retval D_TABLE_STATUS_INVALID_ARGUMENT  _table was null.
 * @retval D_TABLE_STATUS_DOMAIN            either index was not a valid row
 *                                          index.
 */
enum dj_table_status
d_table_swap_rows(
    struct dj_table* _table,
    size_t           _a,
    size_t           _b,
    void*            _scratch
);

// 1.4.11
/**
 * @brief Drops every row, leaving the width and the buffer alone. A zero-row
 *        table remembers its width, so rows may be appended to it afterwards.
 *
 * @param[in,out] _table  the table to empty; may be null.
 */
void
d_table_clear(
    struct dj_table* _table
);

// 1.4.12
/**
 * @brief Returns the cell buffer to the strategy that supplied it and leaves
 *        the table empty but still usable - its width and cell size survive,
 *        its buffer does not. A table over caller-owned memory is released by
 *        passing a strategy with no release function, which detaches the buffer
 *        without freeing it.
 *
 * @param[in,out] _table  the table to release; may be null.
 * @param[in]     _alloc  the strategy that supplied the buffer; may be null.
 */
void
d_table_release(
    struct dj_table*             _table,
    const struct dj_table_alloc* _alloc
);

// comparison

// 1.4.13
/**
 * @brief Compares two tables through the forgetful map that CANONICALISES them:
 *        the domain, the cell width, and the cells in use. Capacity, buffer
 *        address, and the bytes beyond |T| are decoration and are not compared,
 *        which is what makes a differing growth policy in another language a
 *        non-event rather than a parity break.
 *
 * @note This is BYTE equality, not value equality. Padding inside a cell and
 *       the several representations of a floating-point value both break it,
 *       and the framework's answer to that - the per-type equality hook - is an
 *       open question, so a caller comparing cells whose type has either must
 *       supply its own predicate rather than reading a false negative here as a
 *       difference.
 *
 * @param[in] _a  one table; may be null.
 * @param[in] _b  the other table; may be null.
 * @return `1` if both are null, or both have the same domain and cell width and
 *         the same cells in use, `0` otherwise.
 */
int
d_table_bytes_equal(
    const struct dj_table* _a,
    const struct dj_table* _b
);

// layout assertions - drift becomes a compile error rather than a wire-format
// bug, and both dialects compile them
D_STATIC_ASSERT(offsetof(struct dj_table,
                         cells) == 0,
                "dj_table field drift: cells must lead");
D_STATIC_ASSERT(offsetof(struct dj_table,
                         extent) == sizeof(void*),
                "dj_table field drift: the extents must follow cells");

D_EXTERN_C_END


#endif  // DJINTERP_C_CONTAINER_TABLE_CARRIER_H
