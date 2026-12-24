/*******************************************************************************
* djinterp [container]                                                 table.hpp
*
* DTable: the dynamic table, whose rows and columns come and go.
*   table - the fully dynamic member of the table trio. A rank-2, rectangular,
* cell-homogeneous table whose two extents are read and changed at runtime:
* cells may be overwritten, and whole rows and columns may be added or removed.
* It is the table analogue of `std::vector` lifted to two coordinates, kept
* rectangular (every row the same width).
*   Its place on the first few axes (Part I, in order):
*     - Lifetime  : mutable_storage  - an ordinary runtime object.
*     - Storage   : dynamic_storage  - a heap-backed std::vector; a table whose
*                                       row count is read at runtime is dynamic.
*     - Mutability: fully_mutable    - both capabilities: element mutation
*                                       overwrites a cell value with I_T fixed,
*                                       and structural mutation changes I_T
*                                       itself (appending a row alters a bound
*                                       function, hence the domain), which
*                                       dynamic storage and spare capacity
*                                       allow.
*   It is ordered (row-major = lexicographic on multi-indices), unbounded (|T|
* is capped only by available capacity), and iterable.
*   Rectangularity. The domain is kept a box I_T = {0..rows-1} x {0..cols-1}:
* every inserted row must match the current width and every inserted column the
* current height. A jagged table (rows of differing widths) is a distinct,
* planned container; this one holds the rectangular invariant cells.size() ==
* rows * cols. An empty table remembers its width, so rows may be appended to a
* 0-row table of known column count.
*   Relation to the siblings. static_table and fixed_table fix the shape at
* compile time (immutable and element-mutable respectively) in inline storage.
* The read-only surface is inherited from table_base; this class adds element
* mutation and the full structural surface.
*   Invalidation. Cell pointers, iterators, and row/column views are backed by
* the vector's buffer and are invalidated by any structural change or
* reallocation, exactly as for std::vector.
*   Portability. C++14 baseline.
*
* HOW TO USE
* ----------
*   Include it and declare a DTable<T>; overwrite cells, and add or remove whole
* rows and columns, each matching the current width or height.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++14 it is empty.
*
*
* requires:  C++14 <--> C++26
* path:      /inc/djinterp/cpp/container/table/table.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.04
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  is_table (detection trait)
    --------------------------
2.  TABLE (class)
    -------------
3.  AXIS CONFORMANCE
    ----------------
4.  EQUALITY / SWAP
    ---------------
*/

#ifndef DJINTERP_CONTAINER_TABLE_HPP
#define DJINTERP_CONTAINER_TABLE_HPP 1

// FLOOR, FOR NOW: below C++14 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP14_OR_HIGHER

// std
#include <algorithm>         // std::stable_sort
#include <cstddef>           // std::size_t, std::ptrdiff_t
#include <initializer_list>  // std::initializer_list
#include <iterator>          // std::distance
#include <limits>            // std::numeric_limits
#include <type_traits>       // std::false_type, std::true_type
#include <utility>           // std::declval
#include <vector>            // std::vector
// djinterp
#include "../../djinterp.hpp"                      // framework root
#include "../../../c/container/table/table_common.h"  // dj_table_status
#include "../container_failure.hpp"                // internal::container_fail
#include "./table_base.hpp"                        // DTableBase, row/column
                                                   // views
#include "../container_options.hpp"                // axis enums, options base
#include "../traits/mutable_container_traits.hpp"  // DMutability grade
#include "../../binary/encode_options.hpp"         // enc_tau<E>,
                                                   // put_length<L,E>, serial
                                                   // enums
#include "../../binary/decode_options.hpp"         // dec_tau<E>,
                                                   // get_length<L,E>
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"      // re_std::uint64_t
#include "../../../../re_std/cpp/expected/expected.hpp"    // re_std::expected
#include "../../../../re_std/cpp/expected/unexpected.hpp"  // re_std::unexpected


NS_DJINTERP


//==============================================================================
// 1.  is_table (detection trait)
//==============================================================================

// DTable (fwd)
//   class: forward declaration for the detection trait below.
// forward declarations
template<typename    Type,
         typename    DifferenceType,
         typename    SizeType,
         typename    Iterator,
         typename    ConstIterator,
         typename... Options>
class DTable;

// is_table
//   trait: true when Type (after stripping cv/ref) is a specialization of
// table.
NS_INTERNAL

    template<typename Type>
    struct is_table_impl : std::false_type
    {};

    template<typename    T,
             typename    D,
             typename    S,
             typename    I,
             typename    CI,
             typename... O>
    struct is_table_impl<DTable<T, D, S, I, CI, O...>>
        : std::true_type
    {};

NS_END  // internal

template<typename Type>
struct is_table : internal::is_table_impl<clean_t<Type>>
{};

#if D_ENV_CPP_FEATURE_LANG_INLINE_VARIABLES
// is_table_v
//   value: variable-template shorthand for is_table<Type>::value.
template<typename Type>
inline constexpr bool is_table_v = is_table<Type>::value;
#endif


//==============================================================================
// 2.  TABLE (class)
//==============================================================================

// DTable
//   class: a dynamic, fully-mutable rank-2 cell-homogeneous table, cells
// stored row-major in a std::vector. Inherits the const surface from
// table_base and adds element mutation plus row and column structural
// operations, holding the rectangular invariant cells.size() == rows * cols.
template<typename    Type,
         typename    DifferenceType = std::ptrdiff_t,
         typename    SizeType       = std::size_t,
         typename    Iterator       = Type*,
         typename    ConstIterator  = const Type*,
         typename... Options>
class DTable
    : public DTableBase<DTable<Type,
                              DifferenceType,
                              SizeType,
                              Iterator,
                              ConstIterator,
                              Options...>,
                        Type,
                        SizeType,
                        DifferenceType>,
      public DOptionsContainerBase<Options...>
{
private:
    using base_type    = DTableBase<DTable,
                                    Type,
                                    SizeType,
                                    DifferenceType>;
    using storage_type = std::vector<Type>;

public:
    // --- 1. member types and axis positions ---

    using value_type      = Type;
    using cell_type       = Type;
    using size_type       = SizeType;
    using difference_type = DifferenceType;
    using reference       = Type&;
    using const_reference = const Type&;
    using pointer         = Type*;
    using const_pointer   = const Type*;

    using iterator        = Iterator;
    using const_iterator  = ConstIterator;

    using row_type           = internal::basic_row_view<Type>;
    using const_row_type     = typename base_type::const_row_type;
    using column_type        = internal::basic_column_view<Type>;
    using const_column_type  = typename base_type::const_column_type;
    using row_iterator       = internal::row_cursor<Type>;
    using const_row_iterator = typename base_type::const_row_iterator;

    // void_result, table_result
    //   type: what a mutator that can fail returns: nothing, or the table
    // itself, on success; on failure, a dj_table_status, as the C table's
    // operations return: D_TABLE_STATUS_DOMAIN for an index outside the
    // table, D_TABLE_STATUS_SHAPE for a row or column that would break its
    // rectangle, D_TABLE_STATUS_OVERFLOW for a cell count std::size_t cannot
    // hold. A failed call changes nothing.
    using void_result  = re_std::expected<void, dj_table_status>;
    using table_result = re_std::expected<DTable, dj_table_status>;

    static constexpr DContainerLifetime      lifetime      =
        DContainerLifetime::mutable_storage;
    static constexpr DContainerStorageKind   storage_kind  =
        DContainerStorageKind::dynamic_storage;
    static constexpr DMutability              mutability_grade =
        DMutability::fully_mutable;
    static constexpr DContainerOrdering      ordering      =
        DContainerOrdering::ordered;
    static constexpr DContainerBounds        bounds        =
        DContainerBounds::unbounded;
    static constexpr DContainerIterability   iterability   =
        DContainerIterability::iterable;
    static constexpr DContainerMultiplicity  multiplicity_grade =
        DContainerMultiplicity::multi;   // m = infinity; cells keyed by
                                         // position
    static constexpr DContainerStructure     structure     =
        DContainerStructure::hierarchical;  // uniformly nested; depth = rank =
                                            // 2

    // Iterability stage sub-axis: the row count is a runtime value, so neither
    // the cursor nor the values are compile-time-expressible (the "vector /
    // list" row of the Iterability table) - runtime-iterable only.
    static constexpr bool compile_time_iterable = false;
    static constexpr bool compile_time_values   = false;

    // --- 2. construction ---

    // default: an empty 0 x 0 table.
    DTable()
        : m_cells(),
          m_rows(0),
          m_cols(0)
    {}

    // dimensioned: a _rows x _cols table with every cell value-initialized.
    DTable(
        size_type _rows,
        size_type _cols
    )
        : m_cells(m_cell_count_or_fail(_rows, _cols)),
          m_rows(_rows),
          m_cols(_cols)
    {}

    // dimensioned + fill: a _rows x _cols table with every cell equal to
    // _value.
    DTable(
        size_type     _rows,
        size_type     _cols,
        const Type&  _value
    )
        : m_cells(m_cell_count_or_fail(_rows, _cols),
                  _value),
          m_rows(_rows),
          m_cols(_cols)
    {}

    DTable(
        const DTable&
    ) = default;

    DTable(
        DTable&&
    ) = default;

    DTable& operator=(
        const DTable&
    ) = default;

    DTable& operator=(
        DTable&&
    ) = default;

    ~DTable() = default;

    // from_rows
    //   factory: a table from nested rows, the first row setting the width,
    // `DTable<int>::from_rows({ {1, 2, 3}, {4, 5, 6} })`: the table, or
    // D_TABLE_STATUS_SHAPE when a row's width differs from the first's. No
    // rows make a 0 x 0 table. It is the one way to build a table from rows.
    D_NODISCARD static
    table_result from_rows(
        std::initializer_list<std::initializer_list<Type>> _rows
    )
    {
        DTable result;

        // width is set by the first row; every row must share it
        if (_rows.size() != 0)
        {
            result.m_cols = static_cast<size_type>(_rows.begin()->size());
        }

        for (const std::initializer_list<Type>& r : _rows)
        {
            if (static_cast<size_type>(r.size()) != result.m_cols)
            {
                return re_std::unexpected<dj_table_status>(
                    D_TABLE_STATUS_SHAPE);
            }

            result.m_cells.insert(result.m_cells.end(), r.begin(), r.end());
            ++result.m_rows;
        }

        return static_cast<DTable&&>(result);
    }

    // from_flat
    //   factory: adopts a row-major cell buffer, split into _rows x _cols: the
    // table, or D_TABLE_STATUS_OVERFLOW when _rows * _cols does not fit
    // std::size_t, or D_TABLE_STATUS_SHAPE when the buffer does not hold
    // exactly that many cells.
    D_NODISCARD static
    table_result from_flat(
        storage_type _flat,
        size_type    _rows,
        size_type    _cols
    )
    {
        std::size_t count = 0;

        // the shape must have a cell count std::size_t can hold
        if (!m_cell_count(_rows, _cols, count))
        {
            return re_std::unexpected<dj_table_status>(
                D_TABLE_STATUS_OVERFLOW);
        }

        // the buffer must exactly fill it
        if (_flat.size() != count)
        {
            return re_std::unexpected<dj_table_status>(D_TABLE_STATUS_SHAPE);
        }

        DTable t;
        t.m_cells = static_cast<storage_type&&>(_flat);
        t.m_rows  = _rows;
        t.m_cols  = _cols;

        return static_cast<DTable&&>(t);
    }

    // --- 3. table_base hooks (contiguous row-major buffer + the two extents)
    // ---

    D_NODISCARD
    pointer data() noexcept
    {
        return m_cells.data();
    }

    D_NODISCARD
    const_pointer data() const noexcept
    {
        return m_cells.data();
    }

    D_NODISCARD
    size_type rows() const noexcept
    {
        return m_rows;
    }

    D_NODISCARD
    size_type cols() const noexcept
    {
        return m_cols;
    }

    // capacity in whole rows the current buffer can hold without reallocating.
    D_NODISCARD
    size_type row_capacity() const noexcept
    {
        // an unknown width cannot express a row capacity
        if (m_cols == 0)
        {
            return 0;
        }

        return static_cast<size_type>(m_cells.capacity() /
                                      static_cast<std::size_t>(m_cols));
    }

    // --- boundedness accessors (unbounded: capacity is spare buffer, not a
    // cap) ---

    // capacity - cells the buffer holds without reallocating. This is spare
    // room, not a fixed cap: a table grows past it, so it is NOT a bounding
    // signal (the paired reserve() below is the framework's growability tell).
    D_NODISCARD
    size_type capacity() const noexcept
    {
        return static_cast<size_type>(m_cells.capacity());
    }

    // max_size - the largest cell count the implementation can address.
    D_NODISCARD
    size_type max_size() const noexcept
    {
        return static_cast<size_type>(m_cells.max_size());
    }

    // --- 4. element access (writable; re-export const observers) ---

    using base_type::at;
    using base_type::operator();
    using base_type::operator[];
    using base_type::row;
    using base_type::column;
    using base_type::begin;
    using base_type::end;
    using base_type::row_begin;
    using base_type::row_end;

    D_NODISCARD reference operator()(
        size_type _r,
        size_type _c
    )
    {
        return m_cells[(static_cast<std::size_t>(_r) *
                        static_cast<std::size_t>(m_cols)) + _c];
    }

    D_NODISCARD
    reference at(
        size_type _r,
        size_type _c
    )
    {
        // reject an index outside the rectangular domain I_T
        if (!this->contains(_r, _c))
        {
            internal::container_fail<std::out_of_range>("table::at");
        }

        return m_cells[(static_cast<std::size_t>(_r) *
                        static_cast<std::size_t>(m_cols)) + _c];
    }

    // --- 5. subtable / projection (writable) ---

    D_NODISCARD
    row_type row(
        size_type _r
    )
    {
        return row_type(m_cells.data() + (static_cast<std::size_t>(_r) *
                                          static_cast<std::size_t>(m_cols)),
                        m_cols);
    }

    D_NODISCARD
    row_type operator[](
        size_type _r
    )
    {
        return row(_r);
    }

    D_NODISCARD
    column_type column(
        size_type _c
    )
    {
        return column_type(m_cells.data() + _c,
                           m_rows,
                           static_cast<difference_type>(m_cols));
    }

    // --- 6. cell / row iteration (writable) ---

    D_NODISCARD
    iterator begin() noexcept
    {
        return m_cells.data();
    }

    D_NODISCARD
    iterator end() noexcept
    {
        return m_cells.data() + m_cells.size();
    }

    D_NODISCARD
    row_iterator row_begin() noexcept
    {
        return row_iterator(m_cells.data(), 0, m_cols);
    }

    D_NODISCARD
    row_iterator row_end() noexcept
    {
        return row_iterator(m_cells.data(),
                            static_cast<difference_type>(m_rows),
                            m_cols);
    }

    // --- 7. row structural operations (structural mutation: I_T changes) ---

    // push_row (initializer list)
    //   appends a row at the bottom. On the first row of a width-less table
    // the width is adopted; otherwise the row must match the current width,
    // or the call fails with D_TABLE_STATUS_SHAPE.
    D_NODISCARD
    void_result push_row(
        std::initializer_list<Type> _row
    )
    {
        return push_row(_row.begin(), _row.end());
    }

    // push_row (range)
    //   appends the row [_first, _last), as the initializer-list form does.
    template<typename InputIt>
    D_NODISCARD
    void_result push_row(
        InputIt _first,
        InputIt _last
    )
    {
        const std::size_t width =
            static_cast<std::size_t>(std::distance(_first, _last));

        // a row of another width would break the rectangle
        if (!m_adopt_or_check_width(width))
        {
            return re_std::unexpected<dj_table_status>(D_TABLE_STATUS_SHAPE);
        }

        m_cells.insert(m_cells.end(), _first, _last);
        ++m_rows;

        return void_result();
    }

    // insert_row
    //   inserts a row before index _at (0 <= _at <= rows): fails with
    // D_TABLE_STATUS_DOMAIN past the end, or D_TABLE_STATUS_SHAPE for a row of
    // another width.
    D_NODISCARD
    void_result insert_row(
        size_type                   _at,
        std::initializer_list<Type> _row
    )
    {
        // an insertion point past the end is out of range
        if (_at > m_rows)
        {
            return re_std::unexpected<dj_table_status>(D_TABLE_STATUS_DOMAIN);
        }

        // a row of another width would break the rectangle
        if (!m_adopt_or_check_width(_row.size()))
        {
            return re_std::unexpected<dj_table_status>(D_TABLE_STATUS_SHAPE);
        }

        m_cells.insert(
            m_cells.begin() + (static_cast<std::size_t>(_at) *
                               static_cast<std::size_t>(m_cols)),
            _row.begin(),
            _row.end());
        ++m_rows;

        return void_result();
    }

    // erase_row
    //   removes the row at index _at, or fails with D_TABLE_STATUS_DOMAIN when
    // there is none. The width is retained, so the emptied table can still
    // take new rows.
    D_NODISCARD
    void_result erase_row(
        size_type _at
    )
    {
        // no such row to erase
        if (_at >= m_rows)
        {
            return re_std::unexpected<dj_table_status>(D_TABLE_STATUS_DOMAIN);
        }

        const std::size_t start =
            static_cast<std::size_t>(_at) * static_cast<std::size_t>(m_cols);

        m_cells.erase(m_cells.begin() + start,
                      m_cells.begin() + start +
                          static_cast<std::size_t>(m_cols));
        --m_rows;

        return void_result();
    }

    // pop_row
    //   removes the last row.
    void pop_row()
    {
        // nothing to remove
        if (m_rows == 0)
        {
            return;
        }

        // the last row is there, so its erasure cannot fail
        static_cast<void>(erase_row(m_rows - 1));

        return;
    }

    // --- 8. column structural operations (rebuild the row-major buffer) ---

    // insert_column
    //   inserts a column before index _at (0 <= _at <= cols). The supplied
    // cells run top-to-bottom and must number exactly rows (one per row). It
    // fails with D_TABLE_STATUS_DOMAIN past the end, or D_TABLE_STATUS_SHAPE
    // for a column of another height.
    D_NODISCARD
    void_result insert_column(
        size_type                   _at,
        std::initializer_list<Type> _column
    )
    {
        // an insertion point past the end is out of range
        if (_at > m_cols)
        {
            return re_std::unexpected<dj_table_status>(D_TABLE_STATUS_DOMAIN);
        }

        // one new cell per row is required, a 0-row table included: there a
        // column must be empty, since its cells would have no row to go in.
        // (Rows adopt a width on an empty table; columns never adopt a
        // height - the same rule as the C carrier's d_table_insert_column.)
        if (static_cast<size_type>(_column.size()) != m_rows)
        {
            return re_std::unexpected<dj_table_status>(D_TABLE_STATUS_SHAPE);
        }

        // a 0-row table only widens its recorded width
        if (m_rows == 0)
        {
            ++m_cols;

            return void_result();
        }

        const std::size_t old_cols = static_cast<std::size_t>(m_cols);
        const std::size_t new_cols = old_cols + 1;

        storage_type rebuilt;
        rebuilt.reserve(static_cast<std::size_t>(m_rows) * new_cols);

        const Type* col_src = _column.begin();

        // rebuild row by row, splicing the new cell in at _at
        for (std::size_t r = 0; r < static_cast<std::size_t>(m_rows); ++r)
        {
            const std::size_t base = r * old_cols;

            // cells left of the insertion point
            for (std::size_t c = 0; c < static_cast<std::size_t>(_at); ++c)
            {
                rebuilt.push_back(m_cells[base + c]);
            }

            // the inserted cell for this row
            rebuilt.push_back(col_src[r]);

            // cells at and right of the insertion point
            for (std::size_t c = static_cast<std::size_t>(_at);
                 c < old_cols;
                 ++c)
            {
                rebuilt.push_back(m_cells[base + c]);
            }
        }

        m_cells = static_cast<storage_type&&>(rebuilt);
        m_cols  = static_cast<size_type>(new_cols);

        return void_result();
    }

    // push_column
    //   appends a column on the right, as insert_column does.
    D_NODISCARD
    void_result push_column(
        std::initializer_list<Type> _column
    )
    {
        return insert_column(m_cols, _column);
    }

    // erase_column
    //   removes the column at index _at, or fails with D_TABLE_STATUS_DOMAIN
    // when there is none.
    D_NODISCARD
    void_result erase_column(
        size_type _at
    )
    {
        // no such column to erase
        if (_at >= m_cols)
        {
            return re_std::unexpected<dj_table_status>(D_TABLE_STATUS_DOMAIN);
        }

        // a 0-row table only narrows its recorded width
        if (m_rows == 0)
        {
            --m_cols;

            return void_result();
        }

        const std::size_t old_cols = static_cast<std::size_t>(m_cols);
        const std::size_t new_cols = old_cols - 1;

        storage_type rebuilt;
        rebuilt.reserve(static_cast<std::size_t>(m_rows) * new_cols);

        // rebuild row by row, dropping column _at
        for (std::size_t r = 0; r < static_cast<std::size_t>(m_rows); ++r)
        {
            const std::size_t base = r * old_cols;

            for (std::size_t c = 0; c < old_cols; ++c)
            {
                // skip the erased column
                if (c == static_cast<std::size_t>(_at))
                {
                    continue;
                }

                rebuilt.push_back(m_cells[base + c]);
            }
        }

        m_cells = static_cast<storage_type&&>(rebuilt);
        m_cols  = static_cast<size_type>(new_cols);

        return void_result();
    }

    // pop_column
    //   removes the last column.
    void pop_column()
    {
        // nothing to remove
        if (m_cols == 0)
        {
            return;
        }

        // the last column is there, so its erasure cannot fail
        static_cast<void>(erase_column(m_cols - 1));

        return;
    }

    // --- 9. reshape / capacity / whole-grid ---

    // resize
    //   reshapes to _rows x _cols, keeping the cells in the overlapping
    // top-left block and filling any new cells with _value; fails with
    // D_TABLE_STATUS_OVERFLOW when _rows * _cols does not fit std::size_t.
    D_NODISCARD
    void_result resize(
        size_type   _rows,
        size_type   _cols,
        const Type& _value = Type()
    )
    {
        // a no-op reshape avoids the rebuild
        if ( (_rows == m_rows) &&
             (_cols == m_cols) )
        {
            return void_result();
        }

        std::size_t count = 0;

        // the new shape must have a cell count std::size_t can hold
        if (!m_cell_count(_rows, _cols, count))
        {
            return re_std::unexpected<dj_table_status>(
                D_TABLE_STATUS_OVERFLOW);
        }

        storage_type rebuilt(count,
                             _value);

        const std::size_t copy_rows =
            (static_cast<std::size_t>(_rows) < static_cast<std::size_t>(m_rows))
                ? static_cast<std::size_t>(_rows)
                : static_cast<std::size_t>(m_rows);

        const std::size_t copy_cols =
            (static_cast<std::size_t>(_cols) < static_cast<std::size_t>(m_cols))
                ? static_cast<std::size_t>(_cols)
                : static_cast<std::size_t>(m_cols);

        // carry over the overlapping top-left block
        for (std::size_t r = 0; r < copy_rows; ++r)
        {
            for (std::size_t c = 0; c < copy_cols; ++c)
            {
                rebuilt[(r * static_cast<std::size_t>(_cols)) + c] =
                    m_cells[(r * static_cast<std::size_t>(m_cols)) + c];
            }
        }

        m_cells = static_cast<storage_type&&>(rebuilt);
        m_rows  = _rows;
        m_cols  = _cols;

        return void_result();
    }

    // reserve
    //   reserves buffer capacity for _cells cells. This is the framework's
    // growability signal (a reserve(size_type) accessor): together with a
    // capacity() that is spare room rather than a cap, it marks the table
    // unbounded, distinguishing it from the fixed-capacity static/fixed tables.
    void reserve(
        size_type _cells
    )
    {
        m_cells.reserve(static_cast<std::size_t>(_cells));

        return;
    }

    // reserve_rows
    //   reserves buffer capacity for _row_capacity whole rows (width must be
    // known); fails with D_TABLE_STATUS_OVERFLOW when that many cells do not
    // fit std::size_t.
    D_NODISCARD
    void_result reserve_rows(
        size_type _row_capacity
    )
    {
        // a width must be established before rows can be reserved
        if (m_cols == 0)
        {
            return void_result();
        }

        std::size_t count = 0;

        // the rows' cell count must fit std::size_t
        if (!m_cell_count(_row_capacity, m_cols, count))
        {
            return re_std::unexpected<dj_table_status>(
                D_TABLE_STATUS_OVERFLOW);
        }

        m_cells.reserve(count);

        return void_result();
    }

    // fill
    //   writes _value into every cell, leaving the shape fixed.
    void fill(
        const Type& _value
    )
    {
        // overwrite every cell
        for (Type& cell : m_cells)
        {
            cell = _value;
        }

        return;
    }

    // clear
    //   drops all rows and columns, leaving a 0 x 0 table.
    void clear() noexcept
    {
        m_cells.clear();
        m_rows = 0;
        m_cols = 0;

        return;
    }

    // shrink_to_fit
    //   requests release of unused buffer capacity.
    void shrink_to_fit()
    {
        m_cells.shrink_to_fit();

        return;
    }

    // swap
    //   exchanges the contents and shapes of two tables.
    void swap(
        DTable& _other
    ) noexcept
    {
        m_cells.swap(_other.m_cells);

        size_type tr = m_rows;
        m_rows        = _other.m_rows;
        _other.m_rows = tr;

        size_type tc = m_cols;
        m_cols        = _other.m_cols;
        _other.m_cols = tc;

        return;
    }

    // sort_rows
    //   stably reorders the rows so consecutive rows are non-decreasing under
    // _cmp(const_row_type a, const_row_type b) - the sorted overlay on the
    // row dimension (relational ORDER BY). It permutes which values sit at
    // existing positions and leaves I_T fixed, so despite this table's full
    // mutability it is a pure element mutation, not a structural one.
    template<typename RowCompare>
    void sort_rows(
        RowCompare _cmp
    )
    {
        // a table with no rows or a single row is trivially in order
        if (m_rows < 2)
        {
            return;
        }

        const DTable& cself = *this;

        // build and stably sort a row-index permutation by the comparator
        std::vector<size_type> perm(static_cast<std::size_t>(m_rows));
        for (size_type i = 0; i < m_rows; ++i)
        {
            perm[i] = i;
        }

        std::stable_sort(perm.begin(), perm.end(),
            [&cself, &_cmp](size_type _a, size_type _b)
            {
                return _cmp(cself.row(_a), cself.row(_b));
            });

        // materialize the reordered grid, then adopt it (I_T unchanged)
        storage_type reordered;
        reordered.reserve(m_cells.size());

        for (size_type i = 0; i < m_rows; ++i)
        {
            const std::size_t src =
                static_cast<std::size_t>(perm[i]) *
                static_cast<std::size_t>(m_cols);

            for (std::size_t c = 0; c < static_cast<std::size_t>(m_cols); ++c)
            {
                reordered.push_back(m_cells[src + c]);
            }
        }

        m_cells.swap(reordered);

        return;
    }

    // --- transformation (twin of filterability below) ---

    // map
    //   the functorial mapping mu_f: applies _fn to every cell and returns a
    // same-shape table over the image type sigma = f(tau). Size and
    // arrangement are preserved exactly; a non-monotone or non-injective _fn
    // may break sortedness or uniqueness. When sigma differs from tau the
    // result is a fresh DTable<sigma> (a transform source builds the retyped
    // image elsewhere).
    template<typename Fn>
    D_NODISCARD
    DTable<
        clean_t<decltype(std::declval<Fn&>()(std::declval<const Type&>()))>>
    map(
        Fn _fn
    ) const
    {
        using mapped_cell =
            clean_t<decltype(std::declval<Fn&>()(std::declval<const Type&>()))>;

        std::vector<mapped_cell> out;
        out.reserve(m_cells.size());

        // rewrite each cell by its image, row-major
        for (const Type& cell : m_cells)
        {
            out.push_back(_fn(cell));
        }

        // the image has this table's shape, so from_flat cannot fail
        typename DTable<mapped_cell>::table_result image =
            DTable<mapped_cell>::from_flat(
                static_cast<std::vector<mapped_cell>&&>(out), m_rows, m_cols);

        return static_cast<DTable<mapped_cell>&&>(*image);
    }

    // map_inplace
    //   the element-preserving mapping (sigma = tau) applied in place: each
    // cell is overwritten by its image, leaving I_T fixed. Size and shape
    // preserved.
    template<typename Fn>
    void map_inplace(
        Fn _fn
    )
    {
        for (Type& cell : m_cells)
        {
            cell = static_cast<Type>(_fn(cell));
        }

        return;
    }

    // --- filterability (row selection: closed on the table, WHERE) ---

    // filter_rows
    //   the selection sigma_phi over rows: returns a fresh table of the rows
    // whose row view satisfies _pred, each keeping its cells and relative
    // order.
    // Row selection preserves rectangularity (a sub-table is a table), so it is
    // closed; |result| <= |this|, and the constant-false predicate yields the
    // empty (0-row) table - the one bound selection may break.  The result
    // keeps this table's width even with no rows, as filter_rows_inplace does.
    template<typename Pred>
    D_NODISCARD
    DTable filter_rows(
        Pred _pred
    ) const
    {
        DTable out(0, m_cols);

        // gather the surviving rows into a fresh table of this width
        for (size_type r = 0; r < m_rows; ++r)
        {
            const_row_type row_r = this->row(r);

            if (_pred(row_r))
            {
                // a row of this table's width cannot fail
                static_cast<void>(out.push_row(row_r.begin(), row_r.end()));
            }
        }

        return out;
    }

    // filter_rows_inplace
    //   the same selection performed in place: rows failing _pred are removed
    // and the buffer rebuilt from the survivors. This is the closed,
    // build-capable selection that makes the dynamic table filterable at the
    // row level; the width is retained even when no row survives.
    template<typename Pred>
    void filter_rows_inplace(
        Pred _pred
    )
    {
        const DTable& cself = *this;

        storage_type kept;
        size_type    kept_rows = 0;

        // keep only rows satisfying the predicate
        for (size_type r = 0; r < m_rows; ++r)
        {
            const_row_type row_r = cself.row(r);

            if (_pred(row_r))
            {
                const std::size_t base =
                    static_cast<std::size_t>(r) *
                    static_cast<std::size_t>(m_cols);

                for (std::size_t c = 0;
                     c < static_cast<std::size_t>(m_cols);
                     ++c)
                {
                    kept.push_back(m_cells[base + c]);
                }

                ++kept_rows;
            }
        }

        m_cells.swap(kept);
        m_rows = kept_rows;   // m_cols (width) retained

        return;
    }

    // --- serialization (Serialization: shape + cells, under the serial
    // options) ---

    // encode_into_e / decode_e
    //   the parameterised member enc_tau / dec_tau: the SHAPE (rows then cols,
    // each a length field per <L,E>) and the cells (each a leaf under
    // enc_tau<E>). This is where the container-serial options reach the
    // table's own bytes; the reservation on decode is capped by the reader's
    // remaining bytes, so a corrupt oversized count cannot force a runaway
    // allocation.
    template<DSerialEndian E,
             DSerialLength L,
             typename      Sink>
    void encode_into_e(
        Sink& _sink
    ) const
    {
        internal::put_length<L, E>(_sink,
                                   static_cast<re_std::uint64_t>(m_rows));
        internal::put_length<L, E>(_sink,
                                   static_cast<re_std::uint64_t>(m_cols));

        for (const_pointer p = data(); p != (data() + this->size()); ++p)
        {
            encode_leaf_into<E>(_sink, *p);
        }

        return;
    }

    template<DSerialEndian E,
             DSerialLength L>
    static
    DDecodeResult<DTable> decode_e(
        DByteReader& _reader
    )
    {
        re_std::uint64_t _rr = 0;
        re_std::uint64_t _cc = 0;

        if (!internal::get_length<L, E>(_reader, _rr))
        {
            return decode_failure<DTable>();
        }
        if (!internal::get_length<L, E>(_reader, _cc))
        {
            return decode_failure<DTable>();
        }

        // a shape whose cell count std::size_t cannot hold is corrupt: a
        // wrapped product would read too few cells and pass from_flat
        const re_std::uint64_t _max =
            static_cast<re_std::uint64_t>(
                (std::numeric_limits<std::size_t>::max)());

        if ( (_rr > _max)  ||
             (_cc > _max)  ||
             ( (_cc != 0) &&
               (_rr > (_max / _cc)) ) )
        {
            return decode_failure<DTable>();
        }

        const std::size_t _rows  = static_cast<std::size_t>(_rr);
        const std::size_t _cols  = static_cast<std::size_t>(_cc);
        const std::size_t _count = _rows * _cols;

        storage_type _cells;

        // never trust a corrupt count beyond the bytes left (>= 1 per cell)
        _cells.reserve(
            (_count < _reader.remaining()) ? _count : _reader.remaining());

        for (std::size_t i = 0; i < _count; ++i)
        {
            DDecodeResult<Type> _cell = decode_leaf<E, Type>(_reader);
            if (!_cell.m_ok) { return decode_failure<DTable>(); }

            _cells.push_back(static_cast<Type&&>(_cell.m_value));
        }

        // the shape and the count were checked above, so this cannot fail
        table_result _table =
            DTable::from_flat(static_cast<storage_type&&>(_cells),
                              static_cast<size_type>(_rows),
                              static_cast<size_type>(_cols));

        if (!_table)
        {
            return decode_failure<DTable>();
        }

        return decode_success(static_cast<DTable&&>(*_table));
    }

    // encode_into / decode
    //   the foundational member surface: the default (big-endian, 8-byte
    // count) delegating to the parameterised pair. This is what the option
    // front ends observe; call encode_into_e<E,L> directly for another
    // (endian, length).
    template<typename Sink>
    void encode_into(
        Sink& _sink
    ) const
    {
        this->template encode_into_e<DSerialEndian::big,
                                     DSerialLength::u64>(_sink);

        return;
    }

    static
    DDecodeResult<DTable> decode(
        DByteReader& _reader
    )
    {
        return decode_e<DSerialEndian::big, DSerialLength::u64>(_reader);
    }

private:
    // m_cell_count
    //   the cell count of a _rows x _cols box, into _count; false, leaving
    // _count alone, when the product does not fit std::size_t. A wrapped
    // product would pass every later size check and leave extents claiming
    // cells the buffer does not hold.
    static
    bool m_cell_count(
        size_type    _rows,
        size_type    _cols,
        std::size_t& _count
    )
    {
        const std::size_t r = static_cast<std::size_t>(_rows);
        const std::size_t c = static_cast<std::size_t>(_cols);

        if ( (c != 0) &&
             (r > ((std::numeric_limits<std::size_t>::max)() / c)) )
        {
            return false;
        }

        _count = (r * c);

        return true;
    }

    // m_cell_count_or_fail
    //   the cell count of a _rows x _cols box, for a constructor, which has no
    // value to fail with: a count std::size_t cannot hold is a broken
    // precondition, reported as internal::container_fail reports one.
    static
    std::size_t m_cell_count_or_fail(
        size_type _rows,
        size_type _cols
    )
    {
        std::size_t count = 0;

        // a count that does not fit has no buffer to make
        if (!m_cell_count(_rows, _cols, count))
        {
            internal::container_fail<std::length_error>(
                "table: rows * cols does not fit std::size_t.");
        }

        return count;
    }

    // m_adopt_or_check_width
    //   on a width-less (0-column) table, adopts _width as the column count;
    // otherwise whether _width matches, the rectangular invariant.
    bool m_adopt_or_check_width(
        std::size_t _width
    )
    {
        // a table that has never had a width takes this row's width
        if ( (m_cols == 0) &&
             (m_rows == 0) )
        {
            m_cols = static_cast<size_type>(_width);

            return true;
        }

        // otherwise the row must match the established width
        return (_width == static_cast<std::size_t>(m_cols));
    }

    storage_type m_cells;   // row-major cell buffer; size() == m_rows * m_cols
    size_type    m_rows;    // extent along coordinate 1 (m_1 + 1)
    size_type    m_cols;    // extent along coordinate 2 (m_2 + 1)
};


//==============================================================================
// 3.  AXIS CONFORMANCE
//==============================================================================
// The framework's classifiers must agree with the declared positions
// (representative instantiation).

namespace table_axis_conformance
{
    using DTableProbe = DTable<int>;

    // Iterability: iterable, and non-const (fully mutable -> settable cursor).
    static_assert(is_iterable_container_v<DTableProbe>,
                  "table must classify as iterable.");
    static_assert(iteration_mode_of<DTableProbe>::value
                      == DIterationMode::non_const,
                  "table iteration must be non-const (fully mutable).");

    // Boundedness: no fixed cap (capacity() is spare room, reserve() grows) ->
    // unbounded.
    static_assert(is_unbounded_container_v<DTableProbe>,
                  "table must classify as unbounded.");
    static_assert(!is_bounded_container_v<DTableProbe>,
                  "table must not classify as bounded.");

    // Multiplicity: comparator-less, position-keyed -> sequence (m = infinity).
    static_assert(multiplicity_kind_of<DTableProbe>::value
                      == DMultiplicityKind::sequence,
                  "table must classify as a sequence (m = infinity).");

    // Sortedness / Ordering: ordered, and order-dependent (not sorted in
    // itself).
    static_assert(is_ordered_container_v<DTableProbe>,
                  "table must classify as ordered.");
    static_assert(sortedness_of<DTableProbe>::value
                      == DSortedness::order_dependent,
                  "table must classify as order-dependent (unsorted).");

    // Structure: uniformly nested (rank-2) -> hierarchical.
    static_assert(is_hierarchical_container_v<DTableProbe>,
                  "table must classify as hierarchical (uniformly nested).");
    static_assert(!is_flat_container_v<DTableProbe>,
                  "table must not classify as flat.");
    static_assert(structure_kind_of<DTableProbe>::value
                      == DStructureKind::hierarchical,
                  "table structure_kind must be hierarchical.");

    // Filterability and Transformability (composite, detection-only): at the
    // CELL level a filter/transform SOURCE - it grows by rows, not cells, so
    // it has no cell-level build (push_back) and a re-typed image or
    // cell-selection is a fresh container. Its filterability/transformability
    // is at the ROW level (filter_rows_inplace / map_inplace), which the
    // element-level trait does not measure. Verified out-of-band (see the note
    // in static_table.hpp).
}


//==============================================================================
// 4.  EQUALITY / SWAP
//==============================================================================

// operator== / operator!=
//   compares two tables cell-by-cell after a shape check (positional identity).
template<typename    Type,
         typename    D,
         typename    S,
         typename    I,
         typename    CI,
         typename... O>
D_NODISCARD
bool
operator==(
    const DTable<Type, D, S, I, CI, O...>& _a,
    const DTable<Type, D, S, I, CI, O...>& _b
)
{
    return _a.content_equals(_b);
}

template<typename    Type,
         typename    D,
         typename    S,
         typename    I,
         typename    CI,
         typename... O>
D_NODISCARD
bool
operator!=(
    const DTable<Type, D, S, I, CI, O...>& _a,
    const DTable<Type, D, S, I, CI, O...>& _b
)
{
    return !(_a == _b);
}

// swap
//   free swap for two tables.
template<typename    Type,
         typename    D,
         typename    S,
         typename    I,
         typename    CI,
         typename... O>
void
swap(
    DTable<Type, D, S, I, CI, O...>& _a,
    DTable<Type, D, S, I, CI, O...>& _b
) noexcept
{
    _a.swap(_b);

    return;
}

// select_rows
//   the external selection strategy: builds a fresh DTable<element_type> from
// the rows of any table-like source whose row view satisfies _pred. This is
// how a filter SOURCE (static_table, fixed_table - fixed-shape, so unable to
// receive an arbitrary sub-selection in place) feeds a selection: the
// survivors are gathered into the filterable table type. Arrangement and
// per-row cells are preserved; the row order carries over unchanged, and the
// source's width carries over even when no row survives.
template<typename Src,
         typename Pred>
D_NODISCARD
DTable<typename Src::element_type>
select_rows(
    const Src& _src,
    Pred       _pred
)
{
    DTable<typename Src::element_type> out(
        0,
        static_cast<std::size_t>(_src.column_count()));

    using src_size = typename Src::size_type;

    // gather rows of the source that satisfy the predicate
    for (src_size r = 0; r < _src.row_count(); ++r)
    {
        auto row_r = _src.row(r);

        if (_pred(row_r))
        {
            // a row of the source's width cannot fail
            static_cast<void>(out.push_row(row_r.begin(), row_r.end()));
        }
    }

    return out;
}

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_TABLE_HPP
