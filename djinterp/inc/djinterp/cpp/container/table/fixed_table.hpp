/*******************************************************************************
* djinterp [container]                                           fixed_table.hpp
*
* DFixedTable: an R x C table of writable cells in inline storage.
*   fixed_table - the fixed-shape mutable grid of the table trio. A rank-2,
* rectangular, cell-homogeneous table whose two extents R and C are fixed by the
* type, held in inline storage, whose cells may be overwritten but whose shape
* never changes. It is the table analogue of `std::array` lifted to two
* coordinates: value-mutable, no growth.
*   Its place on the first few axes (Part I, in order):
*     - Lifetime  : mutable_storage  - an ordinary runtime object.
*     - Storage   : static_storage   - an inline std::array, no allocation; the
*                                       compile-time bounds are exactly what an
*                                       inline table requires.
*     - Mutability: element_mutable  - a cell value v_i may be overwritten with
*                                       I_T left fixed, but no row or column may
*                                       be added or removed (structural mutation
*                                       would change I_T and needs dynamic
*                                       storage).
*   It is ordered, bounded (|T| = R*C, a compile-time constant), and iterable.
*   Relation to the siblings. static_table freezes Mutability to immutable (a
* compile-time constant); table relaxes Storage to dynamic and Mutability to
* fully_mutable (rows and columns may be added and removed). The read-only
* surface is inherited from table_base; this class adds the writable half -
* non-const cell, row, and column access, non-const cell and row iteration,
* whole-grid fill, and swap.
*   Portability. C++14 baseline (relaxed constexpr for the mutating accessors).
*
* HOW TO USE
* ----------
*   Include it and declare a DFixedTable<T, R, C>; overwrite cells, rows and
* columns, fill it or swap it, but its shape never changes.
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
* path:      /inc/djinterp/cpp/container/table/fixed_table.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.04
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  is_fixed_table (detection trait)
    --------------------------------
2.  fixed_table (class)
    -------------------
3.  AXIS CONFORMANCE
    ----------------
4.  make_fixed_table / EQUALITY / SWAP
    ----------------------------------
*/

#ifndef DJINTERP_CONTAINER_TABLE_FIXED_TABLE_HPP
#define DJINTERP_CONTAINER_TABLE_FIXED_TABLE_HPP 1

// FLOOR, FOR NOW: below C++14 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP14_OR_HIGHER

// std
#include <algorithm>    // std::stable_sort
#include <array>        // std::array
#include <cstddef>      // std::size_t, std::ptrdiff_t
#include <type_traits>  // std::enable_if, std::false_type, std::true_type
#include <utility>      // std::declval
// djinterp
#include "../../djinterp.hpp"                      // framework root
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
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint64_t


// DJINTERP_TABLE_MUT_CONSTEXPR
//   constexpr on a MUTATING member only where C++14 relaxed constexpr allows a
// non-const member to be constexpr; empty in C++11. Undefined at end of file.
#if ( D_ENV_CPP_FEATURE_LANG_CONSTEXPR_VAL >= 201304L )
    #define DJINTERP_TABLE_MUT_CONSTEXPR  D_CONSTEXPR
#else
    #define DJINTERP_TABLE_MUT_CONSTEXPR
#endif

NS_DJINTERP


//==============================================================================
// 1.  is_fixed_table (detection trait)
//==============================================================================

// DFixedTable (fwd)
//   class: forward declaration for the detection trait below.
// forward declarations
template<typename    Type,
         std::size_t Rows,
         std::size_t Cols,
         typename    DifferenceType,
         typename    SizeType,
         typename    Iterator,
         typename    ConstIterator,
         typename... Options>
class DFixedTable;

// is_fixed_table
//   trait: true when Type (after stripping cv/ref) is a specialization of
// fixed_table.
NS_INTERNAL

    template<typename Type>
    struct is_fixed_table_impl : std::false_type
    {};

    template<typename    T,
             std::size_t R,
             std::size_t C,
             typename    D,
             typename    S,
             typename    I,
             typename    CI,
             typename... O>
    struct is_fixed_table_impl<DFixedTable<T, R, C, D, S, I, CI, O...>>
        : std::true_type
    {};

NS_END  // internal

template<typename Type>
struct is_fixed_table : internal::is_fixed_table_impl<clean_t<Type>>
{};

#if D_ENV_CPP_FEATURE_LANG_INLINE_VARIABLES
// is_fixed_table_v
//   value: variable-template shorthand for is_fixed_table<Type>::value.
template<typename Type>
inline constexpr bool is_fixed_table_v = is_fixed_table<Type>::value;
#endif


//==============================================================================
// 2.  fixed_table (class)
//==============================================================================

// DFixedTable
//   class: a fixed-shape mutable rank-2 cell-homogeneous table of Rows by
// Cols cells, stored row-major in an inline std::array. Inherits the const
// surface from table_base and adds the writable half; the shape is frozen.
template<typename    Type,
         std::size_t Rows,
         std::size_t Cols,
         typename    DifferenceType = std::ptrdiff_t,
         typename    SizeType       = std::size_t,
         typename    Iterator       = Type*,
         typename    ConstIterator  = const Type*,
         typename... Options>
class DFixedTable
    : public DTableBase<DFixedTable<Type,
                                    Rows,
                                    Cols,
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
    using base_type = DTableBase<DFixedTable,
                                 Type,
                                 SizeType,
                                 DifferenceType>;

    // the flat, row-major cell store; std::array<_,0> is well-formed.
    using storage_type = std::array<Type, (Rows * Cols)>;

public:
    // --- member types ---

    using value_type      = Type;
    using cell_type       = Type;
    using size_type       = SizeType;
    using difference_type = DifferenceType;
    using reference       = Type&;
    using const_reference = const Type&;
    using pointer         = Type*;
    using const_pointer   = const Type*;

    // cell iteration: a mutable cursor and its const face.
    using iterator        = Iterator;
    using const_iterator  = ConstIterator;

    // writable subtable T[r] and projection T[*,c], plus their const faces
    // (the const faces are inherited from table_base and re-exported here).
    using row_type           = internal::basic_row_view<Type>;
    using const_row_type     = typename base_type::const_row_type;
    using column_type        = internal::basic_column_view<Type>;
    using const_column_type  = typename base_type::const_column_type;
    using row_iterator       = internal::row_cursor<Type>;
    using const_row_iterator = typename base_type::const_row_iterator;

    // --- axis positions (the first few axes, then the ones that follow) ---

    static constexpr DContainerLifetime      lifetime      =
        DContainerLifetime::mutable_storage;
    static constexpr DContainerStorageKind   storage_kind  =
        DContainerStorageKind::static_storage;
    static constexpr DMutability              mutability_grade =
        DMutability::element_mutable;
    static constexpr DContainerOrdering      ordering      =
        DContainerOrdering::ordered;
    static constexpr DContainerBounds        bounds        =
        DContainerBounds::bounded;
    static constexpr DContainerIterability   iterability   =
        DContainerIterability::iterable;
    static constexpr DContainerMultiplicity  multiplicity_grade =
        DContainerMultiplicity::multi;   // m = infinity; cells keyed by
                                         // position
    static constexpr DContainerStructure     structure     =
        DContainerStructure::hierarchical;  // uniformly nested; depth = rank =
                                            // 2

    // Iterability stage sub-axis: structure is compile-time-expressible but the
    // contents are filled at runtime, so the cursor is statically evaluable
    // while the values are not (the "fixed array, runtime fill" row).
    static constexpr bool compile_time_iterable = true;
    static constexpr bool compile_time_values   = false;

    // Boundedness: a fixed capacity kappa = R*C < infinity. `extent` is the
    // djinterp compile-time fixed-capacity signal; the domain is left free.
    static constexpr size_type extent = static_cast<size_type>(Rows * Cols);
    static constexpr size_type max_cells = extent;

    static constexpr size_type row_extent    = static_cast<size_type>(Rows);
    static constexpr size_type column_extent = static_cast<size_type>(Cols);

    // --- construction ---

    // default: value-initializes every cell to Type{}.
    constexpr
    DFixedTable()
        : m_cells{}
    {}

    // element-wise: exactly R*C cell values in row-major order. Constrained to
    // two-or-more cells so it never shadows the copy, move, or array forms.
    template<typename... Cells,
             typename = typename std::enable_if<
                 ( (sizeof...(Cells) == (Rows * Cols)) &&
                   (sizeof...(Cells) >= 2) )>::type>
    constexpr
    DFixedTable(
        Cells&&... _cells
    )
        : m_cells{ { static_cast<Type>(static_cast<Cells&&>(_cells))... } }
    {}

    // from a flat, row-major std::array of the exact cell count.
    explicit constexpr
    DFixedTable(
        const storage_type& _cells
    )
        : m_cells(_cells)
    {}

    constexpr
    DFixedTable(
        const DFixedTable&
    ) = default;

    constexpr
    DFixedTable(
        DFixedTable&&
    ) = default;

    DFixedTable& operator=(
        const DFixedTable&
    ) = default;

    DFixedTable& operator=(
        DFixedTable&&
    ) = default;

    ~DFixedTable() = default;

    // filled
    //   factory: a table with every cell equal to _value.
    static
    DJINTERP_TABLE_MUT_CONSTEXPR DFixedTable filled(
        const Type& _value
    )
    {
        DFixedTable t;
        t.fill(_value);

        return t;
    }

    // --- table_base hooks (contiguous row-major buffer + the two extents) ---

    D_NODISCARD
    DJINTERP_TABLE_MUT_CONSTEXPR pointer data() noexcept
    {
        return m_cells.data();
    }

    D_NODISCARD constexpr
    const_pointer data() const noexcept
    {
        return m_cells.data();
    }

    D_NODISCARD static constexpr
    size_type rows() noexcept
    {
        return row_extent;
    }

    D_NODISCARD static constexpr
    size_type cols() noexcept
    {
        return column_extent;
    }

    // --- boundedness accessors (fixed capacity kappa = R*C) ---

    D_NODISCARD static constexpr
    size_type capacity() noexcept
    {
        return extent;
    }

    D_NODISCARD static constexpr
    size_type max_size() noexcept
    {
        return extent;
    }

    // full - a fixed-shape table is always exactly full (size == capacity).
    D_NODISCARD constexpr
    bool full() const noexcept
    {
        return true;
    }

    // --- writable cell access (element mutation, I_T left fixed) ---

    // re-export the const observers table_base supplies so declaring the
    // non-const overloads below does not hide them.
    using base_type::at;
    using base_type::operator();
    using base_type::operator[];
    using base_type::row;
    using base_type::column;
    using base_type::begin;
    using base_type::end;
    using base_type::row_begin;
    using base_type::row_end;

    // operator() - unchecked writable cell at (_r, _c), row-major.
    D_NODISCARD DJINTERP_TABLE_MUT_CONSTEXPR reference operator()(
        size_type _r,
        size_type _c
    )
    {
        return m_cells[(_r * Cols) + _c];
    }

    // at - checked writable cell; throws std::out_of_range off the domain.
    D_NODISCARD
    DJINTERP_TABLE_MUT_CONSTEXPR reference at(
        size_type _r,
        size_type _c
    )
    {
        // reject an index outside the rectangular domain I_T
        if (!this->contains(_r, _c))
        {
            internal::container_fail<std::out_of_range>("fixed_table::at");
        }

        return m_cells[(_r * Cols) + _c];
    }

    // --- writable subtable and projection ---

    // row / operator[] - the writable rank-1 subtable T[r].
    D_NODISCARD
    DJINTERP_TABLE_MUT_CONSTEXPR row_type row(
        size_type _r
    )
    {
        return row_type(m_cells.data() + (_r * Cols), Cols);
    }

    D_NODISCARD
    DJINTERP_TABLE_MUT_CONSTEXPR row_type operator[](
        size_type _r
    )
    {
        return row(_r);
    }

    // column - the writable projection T[*,c] (strided).
    D_NODISCARD
    DJINTERP_TABLE_MUT_CONSTEXPR column_type column(
        size_type _c
    )
    {
        return column_type(m_cells.data() + _c,
                           Rows,
                           static_cast<difference_type>(Cols));
    }

    // --- writable cell and row iteration ---

    D_NODISCARD
    DJINTERP_TABLE_MUT_CONSTEXPR iterator begin() noexcept
    {
        return m_cells.data();
    }

    D_NODISCARD
    DJINTERP_TABLE_MUT_CONSTEXPR iterator end() noexcept
    {
        return m_cells.data() + (Rows * Cols);
    }

    D_NODISCARD
    DJINTERP_TABLE_MUT_CONSTEXPR row_iterator row_begin() noexcept
    {
        return row_iterator(m_cells.data(), 0, Cols);
    }

    D_NODISCARD
    DJINTERP_TABLE_MUT_CONSTEXPR row_iterator row_end() noexcept
    {
        return row_iterator(m_cells.data(),
                            static_cast<difference_type>(Rows),
                            Cols);
    }

    // --- whole-grid mutation (shape-preserving) ---

    // fill
    //   writes _value into every cell, leaving I_T fixed.
    DJINTERP_TABLE_MUT_CONSTEXPR void fill(
        const Type& _value
    )
    {
        // overwrite every cell in row-major order
        for (std::size_t i = 0; i < (Rows * Cols); ++i)
        {
            m_cells[i] = _value;
        }

        return;
    }

    // swap
    //   exchanges the cells of two same-shape tables.
    DJINTERP_TABLE_MUT_CONSTEXPR void swap(
        DFixedTable& _other
    ) noexcept
    {
        m_cells.swap(_other.m_cells);

        return;
    }

    // --- sortedness: impose comparator order on the rows (shape-preserving)
    // ---

    // sort_rows
    //   stably reorders the rows so consecutive rows are non-decreasing under
    // _cmp(const_row_type a, const_row_type b) - the sorted overlay on the
    // row dimension (relational ORDER BY). It permutes which values sit at
    // existing positions and leaves I_T (the R x C shape) fixed, so it is pure
    // element mutation, within reach of an element-mutable table.
    template<typename RowCompare>
    void sort_rows(
        RowCompare _cmp
    )
    {
        // a table with no rows or a single row is trivially in order
        if (Rows < 2)
        {
            return;
        }

        const DFixedTable& cself = *this;

        // build and stably sort a row-index permutation by the comparator
        std::array<size_type, Rows> perm{};
        for (size_type i = 0; i < Rows; ++i)
        {
            perm[i] = i;
        }

        std::stable_sort(perm.begin(), perm.end(),
            [&cself, &_cmp](size_type _a, size_type _b)
            {
                return _cmp(cself.row(_a), cself.row(_b));
            });

        // materialize the reordered grid, then adopt it (I_T unchanged)
        storage_type reordered{};
        for (size_type i = 0; i < Rows; ++i)
        {
            const size_type src = perm[i] * static_cast<size_type>(Cols);
            const size_type dst = i       * static_cast<size_type>(Cols);

            for (size_type c = 0; c < Cols; ++c)
            {
                reordered[dst + c] = m_cells[src + c];
            }
        }

        m_cells = reordered;

        return;
    }

    // --- transformation (source; same-type map may run in place) ---

    // map
    //   the functorial mapping mu_f: applies _fn to every cell and returns a
    // same-shape fixed_table over the image type sigma = f(tau). Size and
    // arrangement are preserved exactly; a non-monotone or non-injective _fn
    // may break sortedness or uniqueness. A fixed_table is a transform SOURCE
    // when the element type changes (its fixed inline store cannot hold a
    // re-typed image in place), so the retyped result is built fresh here.
    template<typename Fn>
    D_NODISCARD constexpr
    DFixedTable<
        clean_t<decltype(std::declval<Fn&>()(std::declval<const Type&>()))>,
        Rows,
        Cols>
    map(
        Fn _fn
    ) const
    {
        using mapped_cell =
            clean_t<decltype(std::declval<Fn&>()(std::declval<const Type&>()))>;

        std::array<mapped_cell, (Rows * Cols)> out{};

        for (std::size_t i = 0; i < (Rows * Cols); ++i)
        {
            out[i] = _fn(m_cells[i]);
        }

        return DFixedTable<mapped_cell, Rows, Cols>(out);
    }

    // map_inplace
    //   the element-preserving mapping mu_f with sigma = tau, applied in
    // place: each cell is overwritten by its image. This is the native, shape-
    // and size-preserving transform an element-mutable fixed grid supports
    // without building a new container; only the values change, so I_T stays
    // fixed.
    template<typename Fn>
    DJINTERP_TABLE_MUT_CONSTEXPR void map_inplace(
        Fn _fn
    )
    {
        // the rewrite must be closed on the element type (result assignable to
        // tau)
        for (std::size_t i = 0; i < (Rows * Cols); ++i)
        {
            m_cells[i] = static_cast<Type>(_fn(m_cells[i]));
        }

        return;
    }

    // --- serialization (Serialization: shape + cells, under the serial
    // options) ---

    // encode_into_e / decode_e
    //   the parameterised member enc_tau / dec_tau: the SHAPE (rows then cols,
    // each a length field per <L,E>) and the cells (each a leaf under
    // enc_tau<E>). This is where the container-serial options reach a table's
    // own bytes.
    template<DSerialEndian E,
             DSerialLength L,
             typename      Sink>
    void encode_into_e(
        Sink& _sink
    ) const
    {
        internal::put_length<L, E>(_sink,
                                   static_cast<re_std::uint64_t>(rows()));
        internal::put_length<L, E>(_sink,
                                   static_cast<re_std::uint64_t>(cols()));

        for (const_pointer p = data(); p != (data() + this->size()); ++p)
        {
            encode_leaf_into<E>(_sink, *p);
        }

        return;
    }

    template<DSerialEndian E,
             DSerialLength L>
    static
    DDecodeResult<DFixedTable> decode_e(
        DByteReader& _reader
    )
    {
        re_std::uint64_t _r = 0;
        re_std::uint64_t _c = 0;

        if (!internal::get_length<L, E>(_reader, _r))
        {
            return decode_failure<DFixedTable>();
        }
        if (!internal::get_length<L, E>(_reader, _c))
        {
            return decode_failure<DFixedTable>();
        }

        // the stream's shape must match this type's fixed shape
        if ( (_r != static_cast<re_std::uint64_t>(Rows)) ||
             (_c != static_cast<re_std::uint64_t>(Cols)) )
        {
            return decode_failure<DFixedTable>();
        }

        storage_type _cells{};
        for (std::size_t i = 0; i < (Rows * Cols); ++i)
        {
            DDecodeResult<Type> _cell = decode_leaf<E, Type>(_reader);
            if (!_cell.m_ok) { return decode_failure<DFixedTable>(); }

            _cells[i] = static_cast<Type&&>(_cell.m_value);
        }

        return decode_success(DFixedTable(_cells));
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
    DDecodeResult<DFixedTable> decode(
        DByteReader& _reader
    )
    {
        return decode_e<DSerialEndian::big, DSerialLength::u64>(_reader);
    }

private:
    storage_type m_cells;
};


//==============================================================================
// 3.  AXIS CONFORMANCE
//==============================================================================
// The framework's classifiers must agree with the declared positions
// (representative instantiation).

namespace table_axis_conformance
{
    using DFixedTableProbe = DFixedTable<int, 2, 3>;

    // Iterability: iterable, and non-const (element-mutable -> settable
    // cursor).
    static_assert(is_iterable_container_v<DFixedTableProbe>,
                  "fixed_table must classify as iterable.");
    static_assert(iteration_mode_of<DFixedTableProbe>::value
                      == DIterationMode::non_const,
                  "fixed_table iteration must be non-const (element-mutable).");

    // Boundedness: fixed capacity kappa = R*C < infinity.
    static_assert(is_bounded_container_v<DFixedTableProbe>,
                  "fixed_table must classify as bounded.");
    static_assert(!is_unbounded_container_v<DFixedTableProbe>,
                  "fixed_table must not classify as unbounded.");

    // Multiplicity: comparator-less, position-keyed -> sequence (m = infinity).
    static_assert(multiplicity_kind_of<DFixedTableProbe>::value
                      == DMultiplicityKind::sequence,
                  "fixed_table must classify as a sequence (m = infinity).");

    // Sortedness / Ordering: ordered, and order-dependent (not sorted in
    // itself).
    static_assert(is_ordered_container_v<DFixedTableProbe>,
                  "fixed_table must classify as ordered.");
    static_assert(sortedness_of<DFixedTableProbe>::value
                      == DSortedness::order_dependent,
                  "fixed_table must classify as order-dependent (unsorted).");

    // Structure: uniformly nested (rank-2) -> hierarchical.
    static_assert(is_hierarchical_container_v<DFixedTableProbe>,
                  "fixed_table must classify as hierarchical (uniformly "
                  "nested).");
    static_assert(!is_flat_container_v<DFixedTableProbe>,
                  "fixed_table must not classify as flat.");
    static_assert(structure_kind_of<DFixedTableProbe>::value
                      == DStructureKind::hierarchical,
                  "fixed_table structure_kind must be hierarchical.");

    // Filterability and Transformability (composite, detection-only): a
    // filter/transform SOURCE. No cell-level build (push_back), so a re-typed
    // image or a selection is built in a fresh container; a same-type map may
    // still run in place (map_inplace), a native shape-preserving rewrite.
    // Verified out-of-band (see the note in static_table.hpp).
}


//==============================================================================
// 4.  make_fixed_table / EQUALITY / SWAP
//==============================================================================

// make_fixed_table
//   function: builds a fixed_table<Type, Rows, Cols> from R*C cell values
// given in row-major order, deducing the cell type from the first argument.
template<std::size_t Rows,
         std::size_t Cols,
         typename    First,
         typename... Rest>
D_NODISCARD constexpr
DFixedTable<clean_t<First>, Rows, Cols>
make_fixed_table(
    First&&   _first,
    Rest&&... _rest
)
{
    static_assert(((1 + sizeof...(Rest)) == (Rows * Cols)),
                  "make_fixed_table: the number of cell values must equal "
                  "Rows * Cols.");

    return DFixedTable<clean_t<First>, Rows, Cols>(
        static_cast<First&&>(_first),
        static_cast<Rest&&>(_rest)...);
}

// operator== / operator!=
//   compares two fixed_tables cell-by-cell after a shape check.
template<typename    Type,
         std::size_t Rows,
         std::size_t Cols,
         typename    D,
         typename    S,
         typename    I,
         typename    CI,
         typename... O>
D_NODISCARD constexpr
bool
operator==(
    const DFixedTable<Type, Rows, Cols, D, S, I, CI, O...>& _a,
    const DFixedTable<Type, Rows, Cols, D, S, I, CI, O...>& _b
)
{
    return _a.content_equals(_b);
}

template<typename    Type,
         std::size_t Rows,
         std::size_t Cols,
         typename    D,
         typename    S,
         typename    I,
         typename    CI,
         typename... O>
D_NODISCARD constexpr
bool
operator!=(
    const DFixedTable<Type, Rows, Cols, D, S, I, CI, O...>& _a,
    const DFixedTable<Type, Rows, Cols, D, S, I, CI, O...>& _b
)
{
    return !(_a == _b);
}

// swap
//   free swap for two same-shape fixed_tables.
template<typename    Type,
         std::size_t Rows,
         std::size_t Cols,
         typename    D,
         typename    S,
         typename    I,
         typename    CI,
         typename... O>
DJINTERP_TABLE_MUT_CONSTEXPR void
swap(
    DFixedTable<Type, Rows, Cols, D, S, I, CI, O...>& _a,
    DFixedTable<Type, Rows, Cols, D, S, I, CI, O...>& _b
) noexcept
{
    _a.swap(_b);

    return;
}

NS_END  // djinterp

#undef DJINTERP_TABLE_MUT_CONSTEXPR

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_TABLE_FIXED_TABLE_HPP
