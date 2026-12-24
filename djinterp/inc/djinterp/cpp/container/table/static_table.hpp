/*******************************************************************************
* djinterp [container]                                          static_table.hpp
*
* DStaticTable: a compile-time constant table of R x C cells.
*   static_table - the compile-time-constant member of the table trio. A rank-2,
* rectangular, cell-homogeneous table whose two extents R and C are fixed by the
* type and whose whole value is a static constant: the cells are determined at c
* (compile time), so the object is denotable as a constexpr value and every cell
* read is a constant expression.
*   Its place on the first few axes (Part I, in order):
*     - Lifetime  : constexpr_storage - the value is fixed at compile time.
*     - Storage   : static_storage    - an inline std::array, no allocation.
*     - Mutability: immutable         - only const observation; no cell may be
*                                        overwritten and no row or column added,
*                                        so I_T and every v_i are frozen.
*   It is ordered (row-major = lexicographic on multi-indices), bounded (|T| =
* R*C is a compile-time constant), and iterable. It is the table analogue of a
* `constexpr std::array` lifted to two coordinates.
*   Relation to the siblings. fixed_table relaxes Mutability to element_mutable
* (writable cells, frozen shape); table relaxes Storage to dynamic and
* Mutability to fully_mutable (rows and columns may be added and removed). All
* three inherit the read-only surface from table_base.
*   Note on cell types. The primary template is cell-homogeneous - one Type for
* every cell, the leading case (a grid of numbers, a matrix over a ring). The
* axis-typed (column-typed relational) table, whose rows are heterogeneous
* records, is the RowType specialisation noted at the foot of this header; it is
* not built here.
*   Portability. C++14 baseline.
*
* HOW TO USE
* ----------
*   Include it and declare a constexpr DStaticTable<T, R, C> from its cells;
* every cell read is a constant expression.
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
* path:      /inc/djinterp/cpp/container/table/static_table.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.04
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  is_static_table (detection trait)
    ---------------------------------
2.  static_table (class)
    --------------------
3.  AXIS CONFORMANCE
    ----------------
4.  make_static_table / EQUALITY
    ----------------------------
*/

#ifndef DJINTERP_CONTAINER_TABLE_STATIC_TABLE_HPP
#define DJINTERP_CONTAINER_TABLE_STATIC_TABLE_HPP 1

// FLOOR, FOR NOW: below C++14 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP14_OR_HIGHER

// std
#include <array>        // std::array
#include <cstddef>      // std::size_t, std::ptrdiff_t
#include <type_traits>  // std::enable_if, std::false_type, std::true_type
#include <utility>      // std::declval
// djinterp
#include "../../djinterp.hpp"                      // framework root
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


NS_DJINTERP


//==============================================================================
// 1.  is_static_table (detection trait)
//==============================================================================

// DStaticTable (fwd)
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
class DStaticTable;

// is_static_table
//   trait: true when Type (after stripping cv/ref) is a specialization of
// static_table.
NS_INTERNAL

    template<typename Type>
    struct is_static_table_impl : std::false_type
    {};

    template<typename    T,
             std::size_t R,
             std::size_t C,
             typename    D,
             typename    S,
             typename    I,
             typename    CI,
             typename... O>
    struct is_static_table_impl<DStaticTable<T, R, C, D, S, I, CI, O...>>
        : std::true_type
    {};

NS_END  // internal

template<typename Type>
struct is_static_table : internal::is_static_table_impl<clean_t<Type>>
{};

#if D_ENV_CPP_FEATURE_LANG_INLINE_VARIABLES
// is_static_table_v
//   value: variable-template shorthand for is_static_table<Type>::value.
template<typename Type>
inline constexpr bool is_static_table_v = is_static_table<Type>::value;
#endif


//==============================================================================
// 2.  static_table (class)
//==============================================================================

// DStaticTable
//   class: a compile-time-constant rank-2 cell-homogeneous table of Rows by
// Cols cells, stored row-major in an inline std::array. Immutable: it exposes
// only the const surface inherited from table_base.
template<typename    Type,
         std::size_t Rows,
         std::size_t Cols,
         typename    DifferenceType = std::ptrdiff_t,
         typename    SizeType       = std::size_t,
         typename    Iterator       = const Type*,
         typename    ConstIterator  = const Type*,
         typename... Options>
class DStaticTable
    : public DTableBase<DStaticTable<Type,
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
    using base_type = DTableBase<DStaticTable,
                                 Type,
                                 SizeType,
                                 DifferenceType>;

    // the flat, row-major cell store; std::array<_,0> is well-formed, so a
    // zero-extent table is legal.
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

    // immutability collapses the two cell-iterator faces onto one const
    // cursor; both are still named for a uniform iterator surface across the
    // trio.
    using iterator        = Iterator;
    using const_iterator  = ConstIterator;

    // --- axis positions (the first few axes, then the ones that follow) ---

    static constexpr DContainerLifetime      lifetime      =
        DContainerLifetime::constexpr_storage;
    static constexpr DContainerStorageKind   storage_kind  =
        DContainerStorageKind::static_storage;
    static constexpr DMutability              mutability_grade =
        DMutability::immutable;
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

    // Iterability stage sub-axis: structure AND contents are compile-time-
    // expressible, so the whole traversal - cursor and values alike - is
    // static (the "fixed array of constants" row of the Iterability table).
    static constexpr bool compile_time_iterable = true;
    static constexpr bool compile_time_values   = true;

    // Boundedness: a fixed capacity kappa = R*C < infinity. `extent` is the
    // djinterp compile-time fixed-capacity signal the bounded-container trait
    // reads; the domain is left free (no value interval).
    static constexpr size_type extent = static_cast<size_type>(Rows * Cols);
    static constexpr size_type max_cells = extent;

    // the two compile-time extents (m_1 + 1, m_2 + 1).
    static constexpr size_type row_extent    = static_cast<size_type>(Rows);
    static constexpr size_type column_extent = static_cast<size_type>(Cols);

    // --- construction ---

    // default: value-initializes every cell to Type{}.
    constexpr
    DStaticTable()
        : m_cells{}
    {}

    // element-wise: exactly R*C cell values in row-major order, e.g.
    //   static_table<int,2,3>{ 1,2,3, 4,5,6 }. Constrained to two-or-more
    // cells so it never shadows the copy, move, or std::array constructors; a
    // 1x1 table uses `filled` or the array form.
    template<typename... Cells,
             typename = typename std::enable_if<
                 ( (sizeof...(Cells) == (Rows * Cols)) &&
                   (sizeof...(Cells) >= 2) )>::type>
    constexpr
    DStaticTable(
        Cells&&... _cells
    )
        : m_cells{ { static_cast<Type>(static_cast<Cells&&>(_cells))... } }
    {}

    // from a flat, row-major std::array of the exact cell count.
    explicit constexpr
    DStaticTable(
        const storage_type& _cells
    )
        : m_cells(_cells)
    {}

    constexpr
    DStaticTable(
        const DStaticTable&
    ) = default;

    constexpr
    DStaticTable(
        DStaticTable&&
    ) = default;

    DStaticTable& operator=(
        const DStaticTable&
    ) = default;

    DStaticTable& operator=(
        DStaticTable&&
    ) = default;

    ~DStaticTable() = default;

    // filled
    //   factory: a table with every cell equal to _value. A named factory, not
    // a constructor, so a single-argument fill never competes with the
    // element-wise constructor.
    static constexpr
    DStaticTable filled(
        const Type& _value
    )
    {
        DStaticTable t;

        // write the fill value into every cell
        for (std::size_t i = 0; i < (Rows * Cols); ++i)
        {
            t.m_cells[i] = _value;
        }

        return t;
    }

    // --- table_base hooks (contiguous row-major buffer + the two extents) ---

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

    // capacity - the fixed cap on |T|; equal to size for a fixed-shape table.
    D_NODISCARD static constexpr
    size_type capacity() noexcept
    {
        return extent;
    }

    // max_size - the largest |T| the type can ever hold (also R*C).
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

    // --- transformation (source only: image built in a fresh table) ---

    // map
    //   the functorial mapping mu_f: applies _fn to every cell and returns a
    // same-shape static_table over the image type sigma = f(tau).  Size and
    // arrangement are preserved exactly (|mu_f| = |T|, positions unmoved); a
    // non-monotone or non-injective _fn may break sortedness or uniqueness, per
    // the axis.  static_table is a transform SOURCE - its fixed inline store
    // cannot receive a re-typed image in place - so the result is built fresh;
    // being compile-time iterable, a constexpr _fn makes this a functional
    // transformation at stage c (a new constant).
    template<typename Fn>
    D_NODISCARD constexpr
    DStaticTable<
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

        // rewrite each cell by its image, in row-major order
        for (std::size_t i = 0; i < (Rows * Cols); ++i)
        {
            out[i] = _fn(m_cells[i]);
        }

        return DStaticTable<mapped_cell, Rows, Cols>(out);
    }

    // --- serialization (Serialization: shape + cells, under the serial
    // options) ---

    // encode_into_e
    //   the parameterised member enc_tau: writes the SHAPE - rows then cols,
    // each a length field per <L, E> (put_length) - then the cells in
    // row-major order, each a leaf under enc_tau<E> (encode_leaf_into). This
    // is where the container-serial options (byte order E, count width L)
    // actually reach a table's own bytes; the non-parameterised member below
    // fixes the default.
    template<DSerialEndian E,
             DSerialLength L,
             typename      Sink>
    void encode_into_e(
        Sink& _sink
    ) const
    {
        // shape: a nested container encodes its shape (the two extents), each a
        // length field in the chosen width and byte order
        internal::put_length<L, E>(_sink,
                                   static_cast<re_std::uint64_t>(rows()));
        internal::put_length<L, E>(_sink,
                                   static_cast<re_std::uint64_t>(cols()));

        // cells, row-major, each a leaf in the chosen byte order
        for (const_pointer p = data(); p != (data() + this->size()); ++p)
        {
            encode_leaf_into<E>(_sink, *p);
        }

        return;
    }

    // decode_e
    //   the parameterised member dec_tau: reads the shape (per <L,E>),
    // checks it matches this fixed R x C type, then reads R*C cells (per
    // enc_tau<E>) and rebuilds - a fresh object equal at the serialised level.
    template<DSerialEndian E,
             DSerialLength L>
    static
    DDecodeResult<DStaticTable> decode_e(
        DByteReader& _reader
    )
    {
        re_std::uint64_t _r = 0;
        re_std::uint64_t _c = 0;

        if (!internal::get_length<L, E>(_reader, _r))
        {
            return decode_failure<DStaticTable>();
        }
        if (!internal::get_length<L, E>(_reader, _c))
        {
            return decode_failure<DStaticTable>();
        }

        // the stream's shape must match this type's fixed shape
        if ( (_r != static_cast<re_std::uint64_t>(Rows)) ||
             (_c != static_cast<re_std::uint64_t>(Cols)) )
        {
            return decode_failure<DStaticTable>();
        }

        // R*C cells, row-major; the first short/invalid cell fails the decode
        storage_type _cells{};
        for (std::size_t i = 0; i < (Rows * Cols); ++i)
        {
            DDecodeResult<Type> _cell = decode_leaf<E, Type>(_reader);
            if (!_cell.m_ok) { return decode_failure<DStaticTable>(); }

            _cells[i] = static_cast<Type&&>(_cell.m_value);
        }

        return decode_success(DStaticTable(_cells));
    }

    // encode_into / decode
    //   the foundational member surface: the default encoding (big-endian
    // scalars, an 8-byte count), delegating to the parameterised pair. This is
    // what the leaf member surface and the option front ends observe - a
    // member encoder owns its byte layout and so is endian-agnostic to the
    // generic recursion, so encode_using<E,L,F>(t) yields THIS default; call
    // encode_into_e<E,L> directly for another (endian, length).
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
    DDecodeResult<DStaticTable> decode(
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
// The framework's own structural classifiers must agree with the axis positions
// declared above (checked on a representative instantiation, since a
// self-detecting static_assert needs a complete type).

namespace table_axis_conformance
{
    using DStaticTableProbe = DStaticTable<int, 2, 3>;

    // Iterability: iterable, and const-only (immutable -> no settable cursor).
    static_assert(is_iterable_container_v<DStaticTableProbe>,
                  "static_table must classify as iterable.");
    static_assert(iteration_mode_of<DStaticTableProbe>::value
                      == DIterationMode::const_only,
                  "static_table iteration must be const-only (immutable).");

    // Boundedness: fixed capacity kappa = R*C < infinity.
    static_assert(is_bounded_container_v<DStaticTableProbe>,
                  "static_table must classify as bounded.");
    static_assert(!is_unbounded_container_v<DStaticTableProbe>,
                  "static_table must not classify as unbounded.");

    // Multiplicity: comparator-less, position-keyed -> sequence (m = infinity).
    static_assert(multiplicity_kind_of<DStaticTableProbe>::value
                      == DMultiplicityKind::sequence,
                  "static_table must classify as a sequence (m = infinity).");

    // Sortedness / Ordering: ordered, and order-dependent (not sorted in
    // itself).
    static_assert(is_ordered_container_v<DStaticTableProbe>,
                  "static_table must classify as ordered.");
    static_assert(sortedness_of<DStaticTableProbe>::value
                      == DSortedness::order_dependent,
                  "static_table must classify as order-dependent (unsorted).");

    // Structure: uniformly nested (rank-2), so hierarchical - the opt-in tag
    // overrides the flat-storage depth heuristic.
    static_assert(is_hierarchical_container_v<DStaticTableProbe>,
                  "static_table must classify as hierarchical (uniformly "
                  "nested).");
    static_assert(!is_flat_container_v<DStaticTableProbe>,
                  "static_table must not classify as flat.");
    static_assert(structure_kind_of<DStaticTableProbe>::value
                      == DStructureKind::hierarchical,
                  "static_table structure_kind must be hierarchical.");

    // Filterability and Transformability (composite, detection-only): a
    // filter/transform SOURCE. Readable and mappable/testable, but its fixed
    // inline store has no cell-level build (push_back), so an image or
    // selection is built in a fresh container. Verified out-of-band against
    // container_{filter,transform}_traits (is_*_source true, is_container_*
    // false, is_*_input_only true); not asserted here because those two
    // headers clash and the filter cluster requires C++17.
}


//==============================================================================
// 4.  make_static_table / EQUALITY
//==============================================================================

// make_static_table
//   function: builds a static_table<Type, Rows, Cols> from R*C cell values
// given in row-major order, deducing the cell type from the first argument.
template<std::size_t Rows,
         std::size_t Cols,
         typename    First,
         typename... Rest>
D_NODISCARD constexpr
DStaticTable<clean_t<First>, Rows, Cols>
make_static_table(
    First&&   _first,
    Rest&&... _rest
)
{
    static_assert(((1 + sizeof...(Rest)) == (Rows * Cols)),
                  "make_static_table: the number of cell values must equal "
                  "Rows * Cols.");

    return DStaticTable<clean_t<First>, Rows, Cols>(
        static_cast<First&&>(_first),
        static_cast<Rest&&>(_rest)...);
}

// operator== / operator!=
//   compares two static_tables cell-by-cell after a shape check (positional
// identity: cell (r,c) against cell (r,c)).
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
    const DStaticTable<Type, Rows, Cols, D, S, I, CI, O...>& _a,
    const DStaticTable<Type, Rows, Cols, D, S, I, CI, O...>& _b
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
    const DStaticTable<Type, Rows, Cols, D, S, I, CI, O...>& _a,
    const DStaticTable<Type, Rows, Cols, D, S, I, CI, O...>& _b
)
{
    return !(_a == _b);
}

NS_END  // djinterp

// RowType (axis-typed / column-typed relational) extension - NOT built here.
//
//   The column-typed relational table of the formal definition (k = 2, S = {2},
// cell type tau_{r,c} = tau_c fixed by the column) is the heterogeneous-row
// case: a row is a record, not a run of one cell type.  That specialisation
// takes a RowType (a tuple/record describing the columns) in place of the
// cell-homogeneous Type here, and its column projection returns a
// single-column-typed view.  It layers on the tuple's dependent (record) form
// and belongs with the Overlays axis (keying a coordinate); it is a planned
// sibling, deliberately outside this cell-homogeneous module.

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_TABLE_STATIC_TABLE_HPP
