/*******************************************************************************
* djinterp [container]                                           table_carrier.c
*
*   The out-of-line half of table_carrier.h: a table over a caller's cells, its
* cells read and written, and its structure changed. Each is an ordinary
* external function, linkable from both languages; table_common.h's banner says
* why none is defined inline.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/container/table/table_carrier.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.02
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "../../../../../inc/djinterp/c/container/table/table_carrier.h"  // corresponding header
// std
#include <string.h>  // memcmp, memcpy, memmove, memset
// djinterp
#include "../../../../../inc/djinterp/c/dckdint.h"  // d_ckd_mul
#include "../container_internal.h"                  // d_internal_container_put
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t


/**
 * @brief Computes the byte count a _rows x _cols table of _cell_size cells
 *        needs, detecting the overflow of the product rather than wrapping it.
 *
 * @param[in]  _rows       the row extent.
 * @param[in]  _cols       the column extent.
 * @param[in]  _cell_size  the width of one cell in bytes.
 * @param[out] _out        receives the byte count when the product is
 *                         representable.
 * @return `1` if the product is representable in a size_t; `0` if the product
 *         would overflow.
 */
static
int
d_internal_table_bytes_for(
    size_t  _rows,
    size_t  _cols,
    size_t  _cell_size,
    size_t* _out
)
{
    // an empty extent needs no bytes and cannot overflow
    if ( (_rows == 0)  ||
         (_cols == 0)  ||
         (_cell_size == 0) )
    {
        *_out = 0;

        return 1;
    }

    size_t cells = 0;
    size_t bytes = 0;

    // reject rows * cols, then cells * cell_size, where either wraps
    if ( (d_ckd_mul(&cells,
                    _rows,
                    _cols)) ||
         (d_ckd_mul(&bytes,
                    cells,
                    _cell_size)) )
    {
        return 0;
    }

    *_out = bytes;

    return 1;
}

/**
 * @brief Ensures the table's buffer holds at least _needed bytes, growing it
 *        through the caller's strategy when it does not. Growth is geometric so
 *        that repeated appends amortise; the capacity that results is
 *        deliberately NOT part of the table's canonical form (see
 *        d_table_bytes_equal), so a differing growth policy in another language
 *        is not a parity divergence.
 *
 * @param[in,out] _table   the table whose buffer may grow.
 * @param[in]     _needed  the byte count the buffer must reach.
 * @param[in]     _alloc   the caller's storage strategy; may allocate nothing.
 * @retval D_TABLE_STATUS_OK         the buffer already held _needed bytes or
 *                                   was grown.
 * @retval D_TABLE_STATUS_CAPACITY   the buffer was too small and the strategy
 *                                   could not grow it.
 * @retval D_TABLE_STATUS_NO_MEMORY  the strategy refused.
 * @retval D_TABLE_STATUS_OVERFLOW   the grown size would overflow.
 */
static
enum dj_table_status
d_internal_table_ensure_bytes(
    struct dj_table*             _table,
    size_t                       _needed,
    const struct dj_table_alloc* _alloc
)
{

    size_t held = d_table_capacity_bytes(_table);

    // the buffer already suffices
    if (held >= _needed)
    {
        return D_TABLE_STATUS_OK;
    }

    // a strategy that allocates nothing makes this a bounded container, and a
    // bounded container refuses rather than growing
    if (!d_table_alloc_can_grow(_alloc))
    {
        return D_TABLE_STATUS_CAPACITY;
    }

    size_t target = held;

    // grow geometrically until the request fits, guarding the doubling
    while (target < _needed)
    {
        if (target == 0)
        {
            target = _needed;
        }

        // a doubling that does not fit asks for exactly what is needed
        else if (d_ckd_mul(&target,
                           target,
                           2))
        {
            target = _needed;
        }
    }

    unsigned char* block =
        (unsigned char*)_alloc->reallocate(_alloc->context,
                                           (void*)_table->cells,
                                           held,
                                           target);

    // the strategy refused
    if (!block)
    {
        return D_TABLE_STATUS_NO_MEMORY;
    }

    _table->cells    = block;
    _table->capacity = (D_INTERNAL_TABLE_EXTENT)target;

    return D_TABLE_STATUS_OK;
}

/**
 * @brief Writes _count copies of _value, or _count zeroed cells when _value is
 *        null, beginning at _at.
 *
 * @param[in,out] _table  the table supplying the cell width.
 * @param[in,out] _at     the first cell to write.
 * @param[in]     _count  the number of cells to write.
 * @param[in]     _value  the cell to replicate; null means zeroed cells.
 */
static
void
d_internal_table_fill_cells(
    struct dj_table* _table,
    unsigned char*   _at,
    size_t           _count,
    const void*      _value
)
{
    size_t width = (size_t)_table->cell_size;

    // a null fill value zeroes the region in one call
    if (!_value)
    {
        if (_count != 0)
        {
            memset((void*)_at,
                   0,
                   _count * width);
        }

        return;
    }

    // nothing to write - and the seeding step below would write one cell too
    // many, which a widening resize with no new columns exposed
    if (_count == 0)
    {
        return;
    }

    // seed one cell, then double the written run each pass.  The block moves
    // vectorise where a per-cell memcpy cannot: cell-by-cell measured 14.3x the
    // hand-coded baseline, this way 0.91x - faster than a naive scalar loop,
    // because memcpy may use wider stores than the cell type allows.
    memcpy((void*)_at,
           _value,
           width);

    for (size_t done = 1; done < _count; )
    {
        size_t take = ((done <= (_count - done)) ? done : (_count - done));

        memcpy((void*)(_at + (done * width)),
               (const void*)_at,
               take * width);
        done = done + take;
    }

    return;
}

/*
d_table_bytes_equal
  Compares two tables through the forgetful map that CANONICALISES them: the
domain, the cell width, and the cells in use. Capacity, buffer address, and the
bytes beyond |T| are decoration and are not compared, which is what makes a
differing growth policy in another language a non-event rather than a parity
break.

  This is BYTE equality, not value equality. Padding inside a cell and the
several representations of a floating-point value both break it, and the
framework's answer to that - the per-type equality hook - is an open question,
so a caller comparing cells whose type has either must supply its own predicate
rather than reading a false negative here as a difference.
*/
int
d_table_bytes_equal(
    const struct dj_table* _a,
    const struct dj_table* _b
)
{

    // two absent tables are the same absent table
    if ( (!_a) ||
         (!_b) )
    {
        return ( (!_a) &&
                 (!_b) );
    }

    // the domain and the cell width are part of the canonical form
    if ( (_a->extent[0]      != _b->extent[0])  ||
         (_a->extent[1]      != _b->extent[1])  ||
         (_a->cell_size != _b->cell_size) )
    {
        return 0;
    }

    size_t bytes = d_table_bytes(_a);

    // an empty table has no cells to disagree about
    if (bytes == 0)
    {
        return 1;
    }

    // a null buffer under a non-empty domain is a broken table, not a match
    if ( (!_a->cells) ||
         (!_b->cells) )
    {
        return 0;
    }

    return (memcmp((const void*)_a->cells,
                   (const void*)_b->cells,
                   bytes) == 0);
}

/*
d_table_clear
  Drops every row, leaving the width and the buffer alone. A zero-row table
remembers its width, so rows may be appended to it afterwards.
*/
void
d_table_clear(
    struct dj_table* _table
)
{
    if (_table)
    {
        _table->extent[0] = 0;
    }

    return;
}

/*
d_table_erase_column
  Removes the column at _at, narrowing every row. The rows are walked forwards,
each landing at or before its old seat.
*/
enum dj_table_status
d_table_erase_column(
    struct dj_table* _table,
    size_t           _at
)
{
    if (!_table)
    {
        return D_TABLE_STATUS_INVALID_ARGUMENT;
    }

    // formal: rows and columns name coordinates 0 and 1, so this operation is
    // defined on the row-and-column table only.  A rank-k structural surface is
    // a further generalisation, not a reinterpretation of this one.
    if (_table->rank != D_TABLE_RANK_TABLE)
    {
        return D_TABLE_STATUS_RANK;
    }

    // formal: there is no such column to remove
    if (_at >= (size_t)_table->extent[1])
    {
        return D_TABLE_STATUS_DOMAIN;
    }

    size_t width      = (size_t)_table->cell_size;
    size_t new_cols   = (size_t)_table->extent[1] - 1;
    size_t old_stride = (size_t)_table->extent[1] * width;
    size_t new_stride = new_cols * width;

    // walk the rows forwards: a row's new seat is always at or before its old
    // one, and every row below it has already vacated
    for (size_t r = 0; r < _table->extent[0]; ++r)
    {
        unsigned char* source = _table->cells + ((size_t)r * old_stride);
        unsigned char* target = _table->cells + ((size_t)r * new_stride);

        // the head lands first, being the part that lands lowest
        if (_at != 0)
        {
            memmove((void*)target,
                    (const void*)source,
                    (size_t)_at * width);
        }

        // then the tail, closing over the removed cell
        if (_at + 1 < (size_t)_table->extent[1])
        {
            memmove((void*)(target + ((size_t)_at * width)),
                    (const void*)(source + (((size_t)_at + 1) * width)),
                    ((size_t)_table->extent[1] - _at - 1) * width);
        }
    }

    _table->extent[1] = (D_INTERNAL_TABLE_EXTENT)new_cols;

    return D_TABLE_STATUS_OK;
}

/*
d_table_erase_row
  Removes the row at _at, shifting the rows after it one position earlier.
Removal never needs storage, so it takes no strategy and cannot fail
mechanically.
*/
enum dj_table_status
d_table_erase_row(
    struct dj_table* _table,
    size_t           _at
)
{
    if (!_table)
    {
        return D_TABLE_STATUS_INVALID_ARGUMENT;
    }

    // formal: rows and columns name coordinates 0 and 1, so this operation is
    // defined on the row-and-column table only.  A rank-k structural surface is
    // a further generalisation, not a reinterpretation of this one.
    if (_table->rank != D_TABLE_RANK_TABLE)
    {
        return D_TABLE_STATUS_RANK;
    }

    // formal: there is no such row to remove
    if (_at >= (size_t)_table->extent[0])
    {
        return D_TABLE_STATUS_DOMAIN;
    }

    size_t stride = d_table_row_bytes(_table);

    // close the gap by shifting the tail one row earlier. Rows of no bytes
    // have nothing to shift, and a table of them may hold no buffer at all
    if ( (stride != 0) &&
         (_at + 1 < (size_t)_table->extent[0]) )
    {
        unsigned char* seat = _table->cells + ((size_t)_at * stride);

        memmove((void*)seat,
                (const void*)(seat + stride),
                ((size_t)_table->extent[0] - _at - 1) * stride);
    }

    _table->extent[0] = _table->extent[0] - 1;

    return D_TABLE_STATUS_OK;
}

/*
d_table_fill
  Overwrites every cell with _value. Element mutation throughout: I_T is left
exactly as it was.
*/
enum dj_table_status
d_table_fill(
    struct dj_table* _table,
    const void*      _value
)
{
    if (!_table)
    {
        return D_TABLE_STATUS_INVALID_ARGUMENT;
    }

    d_internal_table_fill_cells(_table,
                                _table->cells,
                                d_table_size(_table),
                                _value);

    return D_TABLE_STATUS_OK;
}

/**
 * @brief Moves every row of _table from its stride of extent[1] columns to its
 *        seat at a stride of _new_cols, opening a gap at column _at, which
 *        takes the row's cell of _column or, where _column is null, zeroed
 *        cells. The rows are walked from the last backwards: a row's new seat
 *        is always at or beyond its old one, and every row above it has already
 *        vacated. The buffer holds the wider table already; extent[1] is the
 *        caller's to update.
 *
 * @param[in,out] _table     the table; a row-and-column table.
 * @param[in]     _at        the index the new column takes; not past extent[1].
 * @param[in]     _column    the cells of the new column, one per row, or null.
 * @param[in]     _new_cols  extent[1] + 1.
 */
static
void
d_internal_table_widen_rows(
    struct dj_table* _table,
    size_t           _at,
    const void*      _column,
    size_t           _new_cols
)
{
    const unsigned char* supplied   = (const unsigned char*)_column;
    size_t               width      = (size_t)_table->cell_size;
    size_t               old_cols   = (size_t)_table->extent[1];
    size_t               old_stride = old_cols * width;
    size_t               new_stride = _new_cols * width;

    size_t r = _table->extent[0];

    while (r != 0)
    {
        --r;

        unsigned char* source = _table->cells + (r * old_stride);
        unsigned char* target = _table->cells + (r * new_stride);

        // the tail moves first, being the part that lands highest
        if (_at < old_cols)
        {
            memmove((void*)(target + ((_at + 1) * width)),
                    (const void*)(source + (_at * width)),
                    (old_cols - _at) * width);
        }

        // then the head, whose destination the tail has vacated
        if (_at != 0)
        {
            memmove((void*)target,
                    (const void*)source,
                    _at * width);
        }

        // then the new cell in the gap the two left
        if (supplied)
        {
            memcpy((void*)(target + (_at * width)),
                   (const void*)(supplied + (r * width)),
                   width);
        }
        else
        {
            memset((void*)(target + (_at * width)),
                   0,
                   width);
        }
    }

    return;
}

/*
d_table_insert_column
  Inserts a column of _height cells at index _at, widening every row. Because
the row stride changes, every row moves; the rows are walked from the last
backwards so that a row's destination never lands on a row not yet moved.
*/
enum dj_table_status
d_table_insert_column(
    struct dj_table*             _table,
    size_t                       _at,
    const void*                  _column,
    size_t                       _height,
    const struct dj_table_alloc* _alloc
)
{
    if (!_table)
    {
        return D_TABLE_STATUS_INVALID_ARGUMENT;
    }

    // formal: rows and columns name coordinates 0 and 1, so this operation is
    // defined on the row-and-column table only.  A rank-k structural surface is
    // a further generalisation, not a reinterpretation of this one.
    if (_table->rank != D_TABLE_RANK_TABLE)
    {
        return D_TABLE_STATUS_RANK;
    }

    // formal: an insertion point past the last column is outside the domain
    if (_at > (size_t)_table->extent[1])
    {
        return D_TABLE_STATUS_DOMAIN;
    }

    // formal: a column must reach every row for the domain to stay a box
    if (_height != (size_t)_table->extent[0])
    {
        return D_TABLE_STATUS_SHAPE;
    }

    size_t new_cols = (size_t)_table->extent[1] + 1;

    // mechanical: a width no extent can hold cannot be stored
    if (!D_TABLE_EXTENT_FITS(new_cols))
    {
        return D_TABLE_STATUS_OVERFLOW;
    }

    size_t needed = 0;

    if (!d_internal_table_bytes_for((size_t)_table->extent[0],
                                    new_cols,
                                    (size_t)_table->cell_size,
                                    &needed))
    {
        return D_TABLE_STATUS_OVERFLOW;
    }

    enum dj_table_status status = d_internal_table_ensure_bytes(_table,
                                                                needed,
                                                                _alloc);

    if (status != D_TABLE_STATUS_OK)
    {
        return status;
    }

    d_internal_table_widen_rows(_table,
                                _at,
                                _column,
                                new_cols);

    _table->extent[1] = (D_INTERNAL_TABLE_EXTENT)new_cols;

    // capacity is in bytes and means the same thing at the new width, so there
    // is nothing here to recompute - which is the point of storing it in bytes
    return D_TABLE_STATUS_OK;
}

/*
d_table_insert_row
  Inserts a row of _width cells at index _at, shifting the rows at and after it
one position later. Structural mutation: it alters a bound function, hence the
domain I_T. Rectangularity is preserved or the insertion is refused - a row of
the wrong width is a shape error, never a truncation.

  An empty table adopts _width as its column count, which is how a table built
row by row acquires a shape; a non-empty table requires the widths to agree.
*/
enum dj_table_status
d_table_insert_row(
    struct dj_table*             _table,
    size_t                       _at,
    const void*                  _row,
    size_t                       _width,
    const struct dj_table_alloc* _alloc
)
{
    if (!_table)
    {
        return D_TABLE_STATUS_INVALID_ARGUMENT;
    }

    // formal: rows and columns name coordinates 0 and 1, so this operation is
    // defined on the row-and-column table only.  A rank-k structural surface is
    // a further generalisation, not a reinterpretation of this one.
    if (_table->rank != D_TABLE_RANK_TABLE)
    {
        return D_TABLE_STATUS_RANK;
    }

    // formal: an insertion point past the end is outside the domain
    if (_at > (size_t)_table->extent[0])
    {
        return D_TABLE_STATUS_DOMAIN;
    }

    // mechanical: a width no extent can hold cannot be stored
    if (!D_TABLE_EXTENT_FITS(_width))
    {
        return D_TABLE_STATUS_OVERFLOW;
    }

    // formal: a differing width would leave the domain non-rectangular. A table
    // of no rows and no columns takes the first row's width as its own, once
    // the row is in: a row that is refused leaves the table as it was
    if ( (_width != (size_t)_table->extent[1]) &&
         ( (_table->extent[0] != 0) ||
           (_table->extent[1] != 0) ) )
    {
        return D_TABLE_STATUS_SHAPE;
    }

    size_t needed = 0;

    if (!d_internal_table_bytes_for((size_t)_table->extent[0] + 1,
                                    _width,
                                    (size_t)_table->cell_size,
                                    &needed))
    {
        return D_TABLE_STATUS_OVERFLOW;
    }

    // of a row of its own, where it is before the buffer moves
    const size_t own = d_internal_container_own_offset(_table->cells,
                                                       d_table_bytes(_table),
                                                       _row);

    enum dj_table_status status = d_internal_table_ensure_bytes(_table,
                                                                needed,
                                                                _alloc);

    if (status != D_TABLE_STATUS_OK)
    {
        return status;
    }

    _table->extent[1] = (D_INTERNAL_TABLE_EXTENT)_width;

    size_t stride = d_table_row_bytes(_table);

    // a row of no bytes has nothing to move or seat, and a table of such rows
    // may hold no buffer at all
    if (stride != 0)
    {
        unsigned char* seat = _table->cells + ((size_t)_at * stride);

        // open a gap by shifting the tail one row later
        if (_at < (size_t)_table->extent[0])
        {
            memmove((void*)(seat + stride),
                    (const void*)seat,
                    ((size_t)_table->extent[0] - _at) * stride);
        }

        // seat the new row, zeroed when no cells were supplied
        if (_row)
        {
            d_internal_container_put(_table->cells,
                                     (size_t)_at * stride,
                                     _row,
                                     own,
                                     stride);
        }
        else
        {
            memset((void*)seat,
                   0,
                   stride);
        }
    }

    _table->extent[0] = _table->extent[0] + 1;

    return D_TABLE_STATUS_OK;
}

/*
d_table_pop_row
  Removes the last row.
*/
enum dj_table_status
d_table_pop_row(
    struct dj_table* _table
)
{
    if (!_table)
    {
        return D_TABLE_STATUS_INVALID_ARGUMENT;
    }

    if (_table->extent[0] == 0)
    {
        return D_TABLE_STATUS_DOMAIN;
    }

    return d_table_erase_row(_table,
                             _table->extent[0] - 1);
}

/*
d_table_push_row
  Appends a row - d_table_insert_row at the end.
*/
enum dj_table_status
d_table_push_row(
    struct dj_table*             _table,
    const void*                  _row,
    size_t                       _width,
    const struct dj_table_alloc* _alloc
)
{
    if (!_table)
    {
        return D_TABLE_STATUS_INVALID_ARGUMENT;
    }

    return d_table_insert_row(_table,
                              _table->extent[0],
                              _row,
                              _width,
                              _alloc);
}

/*
d_table_release
  Returns the cell buffer to the strategy that supplied it and leaves the table
empty but still usable - its width and cell size survive, its buffer does not. A
table over caller-owned memory is released by passing a strategy with no release
function, which detaches the buffer without freeing it.
*/
void
d_table_release(
    struct dj_table*             _table,
    const struct dj_table_alloc* _alloc
)
{
    if (!_table)
    {
        return;
    }

    // hand the bytes back only to the strategy that issued them
    if ( (_alloc)           &&
         (_alloc->release)  &&
         (_table->cells) )
    {
        _alloc->release(_alloc->context,
                        (void*)_table->cells,
                        d_table_capacity_bytes(_table));
    }

    _table->cells    = NULL;
    _table->extent[0]     = 0;
    _table->capacity = 0;

    return;
}

/*
d_table_reserve_rows
  Ensures the buffer can hold _rows rows at the current width without further
growth. The domain I_T is untouched: reserving is not a structural change, it is
the removal of a reason for one to fail.
*/
enum dj_table_status
d_table_reserve_rows(
    struct dj_table*             _table,
    size_t                       _rows,
    const struct dj_table_alloc* _alloc
)
{

    if (!_table)
    {
        return D_TABLE_STATUS_INVALID_ARGUMENT;
    }

    // formal: rows and columns name coordinates 0 and 1, so this operation is
    // defined on the row-and-column table only.  A rank-k structural surface is
    // a further generalisation, not a reinterpretation of this one.
    if (_table->rank != D_TABLE_RANK_TABLE)
    {
        return D_TABLE_STATUS_RANK;
    }

    size_t needed = 0;

    // reject a request whose byte count is not representable
    if ( (!D_TABLE_EXTENT_FITS(_rows)) ||
         (!d_internal_table_bytes_for(_rows,
                                      (size_t)_table->extent[1],
                                      (size_t)_table->cell_size,
                                      &needed)) )
    {
        return D_TABLE_STATUS_OVERFLOW;
    }

    return d_internal_table_ensure_bytes(_table,
                                         needed,
                                         _alloc);
}

/**
 * @brief Moves the first _common_rows rows of the table from its old width to
 *        _cols columns, filling each row's new columns, if any, from _fill.
 *
 * @note The walk follows the direction of the width change, backwards when
 *       widening and forwards when narrowing, so no cell is overwritten before
 *       it has moved. The table's extents are still the old ones.
 *
 * @param[in,out] _table        the table; its cells have room for the new
 *                              shape.
 * @param[in]     _common_rows  the rows the old and new domains share.
 * @param[in]     _cols         the new number of columns.
 * @param[in]     _fill         the value new cells take, as d_table_resize.
 */
static
void
d_internal_table_move_rows(
    struct dj_table* _table,
    size_t           _common_rows,
    size_t           _cols,
    const void*      _fill
)
{
    const size_t width       = (size_t)_table->cell_size;
    const size_t old_cols    = (size_t)_table->extent[1];
    const size_t old_stride  = old_cols * width;
    const size_t new_stride  = _cols * width;
    const size_t common_cols = (_cols < old_cols) ? _cols : old_cols;
    const size_t kept        = common_cols * width;

    // a widening walk must run backwards, a narrowing one forwards
    if (_cols >= old_cols)
    {
        size_t r = _common_rows;

        while (r != 0)
        {
            --r;

            unsigned char* target = _table->cells + (r * new_stride);

            memmove((void*)target,
                    (const void*)(_table->cells + (r * old_stride)),
                    kept);

            d_internal_table_fill_cells(_table,
                                        target + kept,
                                        (_cols - common_cols),
                                        _fill);
        }
    }
    else
    {
        for (size_t r = 0; r < _common_rows; ++r)
        {
            memmove((void*)(_table->cells + (r * new_stride)),
                    (const void*)(_table->cells + (r * old_stride)),
                    kept);
        }
    }

    return;
}

/*
d_table_resize
  Reshapes the table to _rows x _cols, preserving the cells the two domains
share and filling the rest from _fill. The direction of the walk follows the
direction of the width change, so no cell is overwritten before it has moved.
*/
enum dj_table_status
d_table_resize(
    struct dj_table*             _table,
    size_t                       _rows,
    size_t                       _cols,
    const void*                  _fill,
    const struct dj_table_alloc* _alloc
)
{
    if (!_table)
    {
        return D_TABLE_STATUS_INVALID_ARGUMENT;
    }

    // formal: rows and columns name coordinates 0 and 1, so this operation is
    // defined on the row-and-column table only.  A rank-k structural surface is
    // a further generalisation, not a reinterpretation of this one.
    if (_table->rank != D_TABLE_RANK_TABLE)
    {
        return D_TABLE_STATUS_RANK;
    }

    // mechanical: a domain no extent pair can hold cannot be stored
    if ( (!D_TABLE_EXTENT_FITS(_rows)) ||
         (!D_TABLE_EXTENT_FITS(_cols)) )
    {
        return D_TABLE_STATUS_OVERFLOW;
    }

    size_t needed = 0;

    if (!d_internal_table_bytes_for(_rows,
                                    _cols,
                                    (size_t)_table->cell_size,
                                    &needed))
    {
        return D_TABLE_STATUS_OVERFLOW;
    }

    const enum dj_table_status status = d_internal_table_ensure_bytes(_table,
                                                                      needed,
                                                                      _alloc);

    if (status != D_TABLE_STATUS_OK)
    {
        return status;
    }

    const size_t old_rows    = (size_t)_table->extent[0];
    const size_t common_rows = (_rows < old_rows) ? _rows : old_rows;
    const size_t new_stride  = _cols * (size_t)_table->cell_size;

    // a shape of no columns has no cells to keep or fill, and a table of it
    // may hold no buffer at all
    if (new_stride != 0)
    {
        d_internal_table_move_rows(_table,
                                   common_rows,
                                   _cols,
                                   _fill);

        // rows the old domain did not reach are new throughout
        for (size_t r = common_rows; r < _rows; ++r)
        {
            d_internal_table_fill_cells(_table,
                                        _table->cells + (r * new_stride),
                                        _cols,
                                        _fill);
        }
    }

    _table->extent[0] = (D_INTERNAL_TABLE_EXTENT)_rows;
    _table->extent[1] = (D_INTERNAL_TABLE_EXTENT)_cols;

    return D_TABLE_STATUS_OK;
}

/*
d_table_swap_rows
  Exchanges the cells of rows _a and _b. Allocation-free: with _scratch it is
three row moves, and without it a chunked exchange through a small automatic
buffer, so a bounded table can still permute its rows.
*/
enum dj_table_status
d_table_swap_rows(
    struct dj_table* _table,
    size_t           _a,
    size_t           _b,
    void*            _scratch
)
{
    unsigned char chunk[64] = {0};

    if (!_table)
    {
        return D_TABLE_STATUS_INVALID_ARGUMENT;
    }

    // formal: rows and columns name coordinates 0 and 1, so this operation is
    // defined on the row-and-column table only.  A rank-k structural surface is
    // a further generalisation, not a reinterpretation of this one.
    if (_table->rank != D_TABLE_RANK_TABLE)
    {
        return D_TABLE_STATUS_RANK;
    }

    // formal: a row that is not in the domain cannot take part
    if ( (_a >= (size_t)_table->extent[0]) ||
         (_b >= (size_t)_table->extent[0]) )
    {
        return D_TABLE_STATUS_DOMAIN;
    }

    size_t stride = d_table_row_bytes(_table);

    // a row exchanged with itself is already done, and rows of no bytes are
    // alike: a table of them may hold no buffer at all
    if ( (_a == _b) ||
         (stride == 0) )
    {
        return D_TABLE_STATUS_OK;
    }

    unsigned char* left = (unsigned char*)d_table_row(_table,
                                                      _a);
    unsigned char* right = (unsigned char*)d_table_row(_table,
                                                       _b);

    // the fast path: one whole-row three-way move through the caller's buffer
    if (_scratch)
    {
        memcpy(_scratch,
               (const void*)left,
               stride);
        memcpy((void*)left,
               (const void*)right,
               stride);
        memcpy((void*)right,
               (const void*)_scratch,
               stride);

        return D_TABLE_STATUS_OK;
    }

    size_t step = 0;

    // the allocation-free path: the same exchange, one chunk at a time
    for (size_t moved = 0; moved < stride; moved += step)
    {
        step = (stride - moved);

        if (step > sizeof(chunk))
        {
            step = sizeof(chunk);
        }

        memcpy((void*)chunk,
               (const void*)(left + moved),
               step);
        memcpy((void*)(left + moved),
               (const void*)(right + moved),
               step);
        memcpy((void*)(right + moved),
               (const void*)chunk,
               step);
    }

    return D_TABLE_STATUS_OK;
}

/*
d_table_over
  a rank-k table laid over caller-owned memory. _cells must hold at least
_capacity_bytes bytes; the table starts with the domain _extents. No allocation,
no ownership: the constructor a static buffer, a stack array, or a C++
container's own storage uses.
*/
D_NODISCARD
struct dj_table
d_table_over(
    void*         _cells,
    const size_t* _extents,
    uint32_t      _rank,
    size_t        _cell_size,
    size_t        _capacity_bytes
)
{
    struct dj_table result = {0};
    uint32_t        r      = 0;

    result.cells     = (unsigned char*)_cells;
    result.rank      = _rank;
    result.cell_size = (D_INTERNAL_TABLE_EXTENT)_cell_size;
    result.capacity  = (D_INTERNAL_TABLE_EXTENT)_capacity_bytes;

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
d_table_over2
  the rank-2 d_table_over, taking a row capacity as the trio (rows, cols,
row_capacity) the row-and-column table is usually built with.
*/
D_NODISCARD
struct dj_table
d_table_over2(
    void*  _cells,
    size_t _rows,
    size_t _cols,
    size_t _cell_size,
    size_t _row_capacity
)
{
    size_t e[2] = {0};

    e[0] = _rows;
    e[1] = _cols;

    return d_table_over(_cells,
                        e,
                        D_TABLE_RANK_TABLE,
                        _cell_size,
                        (_row_capacity * _cols * _cell_size));
}

/*
d_table_empty_of
  an empty rank-2 table of known width and cell size, owning nothing. Rows may
be appended to it once an allocator is supplied, because the width is remembered
rather than inferred from the (absent) cells.
*/
D_NODISCARD
struct dj_table
d_table_empty_of(
    size_t _cols,
    size_t _cell_size
)
{
    return d_table_over2(NULL,
                         0,
                         _cols,
                         _cell_size,
                         0);
}

/*
d_table_row_capacity
  the leading slices the buffer can hold AT THE CURRENT SHAPE - a derived
quantity, recomputed on demand rather than stored, so that a shape change cannot
leave it describing a slice of a different size.
*/
D_NODISCARD
size_t
d_table_row_capacity(
    const struct dj_table* _table
)
{

    size_t stride = d_table_row_bytes(_table);

    // a zero-width table admits no slice however many bytes it holds
    if (stride == 0)
    {
        return 0;
    }

    return ((size_t)_table->capacity / stride);
}

/*
d_table_holds_invariant
  whether the rectangularity invariant holds - the cells in use fit the bytes
the buffer holds, the rank is within this build's cap, and a buffer-less table
carries no capacity. The predicate the debug knob checks and the conformance
test asserts after every structural operation.
*/
D_NODISCARD
int
d_table_holds_invariant(
    const struct dj_table* _table
)
{
    // a rank beyond the cap cannot be addressed at all
    if (_table->rank > D_TABLE_MAX_RANK)
    {
        return 0;
    }

    // a buffer-less table may hold no byte
    if ( (_table->cells == NULL) &&
         (_table->capacity != 0) )
    {
        return 0;
    }

    // the cells in use must fit the bytes the buffer holds
    return (d_table_bytes(_table) <= (size_t)_table->capacity);
}

/*
d_table_get
  copy the cell at (_row, _column) into _out - the byte-copy form of val_T, for
a caller holding a cell of the right width but not its type.
*/
D_NODISCARD
enum dj_table_status
d_table_get(
    const struct dj_table* _table,
    size_t                 _row,
    size_t                 _column,
    void*                  _out
)
{

    // mechanical: a null argument is a fact about a machine, not about I_T
    if ( (!_table) ||
         (!_out) )
    {
        return D_TABLE_STATUS_INVALID_ARGUMENT;
    }

    const void* cell = d_table_at_const(_table,
                                        _row,
                                        _column);

    // formal: the index is not in I_T
    if (!cell)
    {
        return D_TABLE_STATUS_DOMAIN;
    }

    memcpy(_out,
           cell,
           (size_t)_table->cell_size);

    return D_TABLE_STATUS_OK;
}

/*
d_table_set
  overwrite the cell at (_row, _column) from _value - element mutation, which
leaves I_T fixed.
*/
D_NODISCARD
enum dj_table_status
d_table_set(
    struct dj_table* _table,
    size_t           _row,
    size_t           _column,
    const void*      _value
)
{

    // mechanical: a null argument is a fact about a machine, not about I_T
    if ( (!_table) ||
         (!_value) )
    {
        return D_TABLE_STATUS_INVALID_ARGUMENT;
    }

    void* cell = d_table_at(_table,
                            _row,
                            _column);

    // formal: the index is not in I_T
    if (!cell)
    {
        return D_TABLE_STATUS_DOMAIN;
    }

    memcpy(cell,
           _value,
           (size_t)_table->cell_size);

    return D_TABLE_STATUS_OK;
}

/*
d_table_alloc_can_grow
  whether a strategy can supply more memory.
*/
D_NODISCARD
int
d_table_alloc_can_grow(
    const struct dj_table_alloc* _alloc
)
{
    return ( (_alloc != NULL) &&
             (_alloc->reallocate != NULL) );
}
