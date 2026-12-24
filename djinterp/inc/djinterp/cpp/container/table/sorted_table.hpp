/*******************************************************************************
* djinterp [container]                                          sorted_table.hpp
*
* DSortedTable: a table kept sorted on a key column.
*   sorted_table - the first overlay on the table backing (Overlays: containers
* as restriction bundles). An overlay is a bundle of restrictions a container is
* held to, riding on any backing and preserved by every exposed operation. This
* one imposes, over a `DTable` of rows:
*     sorted  (sequence-level)  the rows are kept in non-decreasing order of a
*                               designated key column under a cell comparator -
*                               the restriction varsigma of the vocabulary.
*     and, optionally, a second restriction composing with it:
*     unique keys (static)      mu_1 on the key-equivalence E_key: each key
*                               value occurs at most once, so a repeated key is
*                               an assignment, not a new row. With this the
*                               overlay is {varsigma, mu_1^{E_key}} - the sorted
*                               map on rows; without it, {varsigma} - the sorted
*                               sequence of rows, keys free to repeat.
*   Preservation. Every mutator maintains the bundle: insert places (or, when
* keys are unique, replaces) a row at its sorted position, and erase removes
* without disturbing the order of the rest. Direct cell mutation is therefore
* not exposed - overwriting a key cell could break varsigma - so the surface is
* read-only cells plus order-preserving structural change, the discipline an
* overlay demands.
*   Backing independence. The overlay names no backing beyond delegating to a
* `DTable`; its identity is the restriction set, not the store. It reports the
* sorted invariant through the framework's opt-in `sorted_invariant` marker, so
* the Sortedness classifier reads it as `sorted` rather than the bare table's
* `order_dependent` - the axis note "a sorted table is the overlay" made real.
*   Key / value. This overlay keys on a column of a cell-homogeneous table (Key
* = the key cell's type = tau); the fully general keyed relational table, whose
* value type is a heterogeneous Key x Val record (RowType), is the eta overlay
* layered on the tuple's dependent form, a planned sibling.
*   Portability. C++17 (inherits the table backing and the options surface).
*
* HOW TO USE
* ----------
*   Include it and declare a DSortedTable<T, KeyCol, CellCompare, UniqueKeys>;
* insert places each row at its sorted position, erase keeps the order, and
* cells are read-only.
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
* path:      /inc/djinterp/cpp/container/table/sorted_table.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.05
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  is_sorted_table (detection trait)
    ---------------------------------
2.  sorted_table (class)
    --------------------
3.  make_sorted_table
    -----------------
4.  AXIS / OVERLAY CONFORMANCE
    --------------------------
*/

#ifndef DJINTERP_CONTAINER_TABLE_SORTED_TABLE_HPP
#define DJINTERP_CONTAINER_TABLE_SORTED_TABLE_HPP 1

// FLOOR, FOR NOW: below C++14 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP14_OR_HIGHER

// std
#include <algorithm>         // std::copy
#include <cstddef>           // std::size_t, std::ptrdiff_t
#include <functional>        // std::less
#include <initializer_list>  // std::initializer_list
#include <type_traits>       // std::false_type, std::true_type
// djinterp
#include "../../djinterp.hpp"        // framework root
#include "./table.hpp"               // DTable backing (+ hierarchical tag)
#include "../container_options.hpp"  // axis enums, options base


NS_DJINTERP


//==============================================================================
// 1.  is_sorted_table (detection trait)
//==============================================================================

// forward declarations
// DSortedTable (fwd)
template<typename    Type,
         std::size_t KeyCol,
         typename    CellCompare,
         bool        UniqueKeys,
         typename    SizeType,
         typename    DifferenceType,
         typename... Options>
class DSortedTable;

// is_sorted_table
//   trait: true when Type (after stripping cv/ref) is a specialization of
// sorted_table.
NS_INTERNAL

    template<typename Type>
    struct is_sorted_table_impl : std::false_type
    {};

    template<typename    T,
             std::size_t K,
             typename    C,
             bool        U,
             typename    S,
             typename    D,
             typename... O>
    struct is_sorted_table_impl<DSortedTable<T, K, C, U, S, D, O...>>
        : std::true_type
    {};

NS_END  // internal

template<typename Type>
struct is_sorted_table : internal::is_sorted_table_impl<clean_t<Type>>
{};

#if D_ENV_CPP_FEATURE_LANG_INLINE_VARIABLES
template<typename Type>
inline constexpr bool is_sorted_table_v = is_sorted_table<Type>::value;
#endif


//==============================================================================
// 2.  sorted_table (class)
//==============================================================================

// DSortedTable
//   class: a table whose rows are held sorted by column KeyCol under
// CellCompare, optionally with unique keys. Wraps a `DTable` backing and
// exposes a read-only cell surface plus order-preserving structural mutation.
template<typename    Type,
         std::size_t KeyCol         = 0,
         typename    CellCompare    = std::less<Type>,
         bool        UniqueKeys     = false,
         typename    SizeType       = std::size_t,
         typename    DifferenceType = std::ptrdiff_t,
         typename... Options>
class DSortedTable
    : public DOptionsContainerBase<Options...>
{
private:
    using backing_type = DTable<Type, DifferenceType, SizeType>;

    // void_result, index_result
    //   type: what a mutator that can fail returns: nothing, or the index a
    // row took, on success; on failure, a dj_table_status, as the backing
    // table's do.
    using void_result  = typename backing_type::void_result;
    using index_result = re_std::expected<SizeType, dj_table_status>;

public:
    // --- 1. member types and overlay / axis markers ---

    using value_type       = Type;
    using cell_type        = Type;
    using size_type        = SizeType;
    using difference_type  = DifferenceType;
    using reference        = const Type&;   // cells are read-only under
                                            // varsigma
    using const_reference  = const Type&;
    using pointer          = const Type*;
    using const_pointer    = const Type*;
    using key_compare      = CellCompare;

    using const_iterator     = typename backing_type::const_iterator;
    using const_row_type     = typename backing_type::const_row_type;
    using const_row_iterator = typename backing_type::const_row_iterator;

    // what from_rows and make_sorted_table return: the sorted table, or a
    // dj_table_status.
    using sorted_result = re_std::expected<DSortedTable, dj_table_status>;

    // element / structure vocabulary (delegated from the backing).
    using element_type       = Type;
    using structure_category = DHierarchical;   // uniformly nested, like the
                                                // backing

    // npos - "no such row" sentinel for the key queries.
    static constexpr size_type npos = static_cast<size_type>(-1);

    // overlay markers (the restriction bundle this container wears).
    static constexpr bool      sorted_invariant = true;        // varsigma
    static constexpr bool      unique_keys      = UniqueKeys;  // mu_1^{E_key}?
    static constexpr size_type key_column       =
        static_cast<size_type>(KeyCol);

    // axis positions.
    static constexpr DContainerLifetime      lifetime      =
        DContainerLifetime::mutable_storage;
    static constexpr DContainerStorageKind   storage_kind  =
        DContainerStorageKind::dynamic_storage;
    static constexpr DContainerOrdering      ordering      =
        DContainerOrdering::sorted;             // the overlay makes it sorted
    static constexpr DContainerBounds        bounds        =
        DContainerBounds::unbounded;
    static constexpr DContainerIterability   iterability   =
        DContainerIterability::iterable;
    static constexpr DContainerMultiplicity  multiplicity_grade =
        UniqueKeys ? DContainerMultiplicity::unique
                    : DContainerMultiplicity::multi;
    static constexpr DContainerStructure     structure     =
        DContainerStructure::hierarchical;
    static constexpr size_type               rank  = static_cast<size_type>(2);
    static constexpr size_type               depth = static_cast<size_type>(2);

    // --- 2. construction ---

    DSortedTable()
        : m_base(),
          m_cmp()
    {}

    explicit
    DSortedTable(
        CellCompare _cmp
    )
        : m_base(),
          m_cmp(_cmp)
    {}

    DSortedTable(
        const DSortedTable&
    ) = default;

    DSortedTable(
        DSortedTable&&
    ) = default;

    DSortedTable& operator=(
        const DSortedTable&
    ) = default;

    DSortedTable& operator=(
        DSortedTable&&
    ) = default;

    ~DSortedTable() = default;

    // from_rows
    //   factory: a sorted table from nested rows, each inserted at its sorted
    // position, so any input order yields the sorted invariant: the table, or
    // D_TABLE_STATUS_SHAPE when a row does not reach the key column or its
    // width differs from the first's. It is the one way to build a sorted
    // table from rows.
    D_NODISCARD static
    sorted_result from_rows(
        std::initializer_list<std::initializer_list<Type>> _rows
    )
    {
        DSortedTable result;

        // insert row by row; each insert restores varsigma
        for (const std::initializer_list<Type>& r : _rows)
        {
            index_result placed = result.insert(r);

            if (!placed)
            {
                return re_std::unexpected<dj_table_status>(placed.error());
            }
        }

        return static_cast<DSortedTable&&>(result);
    }

    // --- 3. read surface (delegated, const) ---

    D_NODISCARD
    size_type rows() const noexcept
    {
        return m_base.rows();
    }

    D_NODISCARD
    size_type cols() const noexcept
    {
        return m_base.cols();
    }

    D_NODISCARD
    size_type row_count() const noexcept
    {
        return m_base.row_count();
    }

    D_NODISCARD
    size_type column_count() const noexcept
    {
        return m_base.column_count();
    }

    D_NODISCARD
    size_type size() const noexcept
    {
        return m_base.size();
    }

    D_NODISCARD
    bool empty() const noexcept
    {
        return m_base.empty();
    }

    // unchecked / checked cell reads, delegated to the backing.
    D_NODISCARD const_reference operator()(
        size_type _r,
        size_type _c
    ) const
    {
        return m_base(_r, _c);
    }

    D_NODISCARD
    const_reference at(
        size_type _r,
        size_type _c
    ) const
    {
        return m_base.at(_r, _c);
    }

    // the rank-1 subtable T[r] (read-only row view).
    D_NODISCARD
    const_row_type row(
        size_type _r
    ) const
    {
        return m_base.row(_r);
    }

    D_NODISCARD
    const_row_type operator[](
        size_type _r
    ) const
    {
        return m_base[_r];
    }

    // cell and row const-iteration, in sorted (row-major) order.
    D_NODISCARD
    const_iterator begin() const noexcept
    {
        return m_base.begin();
    }

    D_NODISCARD
    const_iterator end() const noexcept
    {
        return m_base.end();
    }

    D_NODISCARD
    const_iterator cbegin() const noexcept
    {
        return m_base.cbegin();
    }

    D_NODISCARD
    const_iterator cend() const noexcept
    {
        return m_base.cend();
    }

    D_NODISCARD
    const_row_iterator row_begin() const noexcept
    {
        return m_base.row_begin();
    }

    D_NODISCARD
    const_row_iterator row_end() const noexcept
    {
        return m_base.row_end();
    }

    // is_sorted - true by construction; the overlay maintains varsigma.
    D_NODISCARD
    bool is_sorted() const noexcept
    {
        return true;
    }

    // base - the underlying table backing (read-only), for interop.
    D_NODISCARD
    const backing_type& base() const noexcept
    {
        return m_base;
    }

    // --- 4. key queries (binary search over the sorted order) ---

    // key_at - the key cell of row _r (its value in the key column).
    D_NODISCARD
    const_reference key_at(
        size_type _r
    ) const
    {
        return m_base.row(_r)[key_column];
    }

    // lower_bound - index of the first row whose key is not less than _key.
    D_NODISCARD
    size_type lower_bound(
        const Type& _key
    ) const
    {
        size_type lo = 0;
        size_type hi = m_base.rows();

        // binary search: narrow to the first non-less key
        while (lo < hi)
        {
            const size_type mid = lo + ((hi - lo) / 2);

            if (m_cmp(key_at(mid), _key))
            {
                lo = mid + 1;
            }
            else
            {
                hi = mid;
            }
        }

        return lo;
    }

    // upper_bound - index of the first row whose key is greater than _key.
    D_NODISCARD
    size_type upper_bound(
        const Type& _key
    ) const
    {
        size_type lo = 0;
        size_type hi = m_base.rows();

        // binary search: narrow to the first greater key
        while (lo < hi)
        {
            const size_type mid = lo + ((hi - lo) / 2);

            if (m_cmp(_key, key_at(mid)))
            {
                hi = mid;
            }
            else
            {
                lo = mid + 1;
            }
        }

        return lo;
    }

    /**
     * @brief Whether two tables have the same shape and the same cells in it.
     *
     * @note    Cells are compared by Type's ==, and not by the order the rows
     *          are kept in, which may find two keys equivalent that are not
     *          equal.
     *
     * @param[in] _other  the other table.
     * @return `true` if every cell equals the other's in its place.
     */
    D_NODISCARD
    bool operator==(
        const DSortedTable& _other
    ) const
    {
        return (m_base == _other.m_base);
    }

    /**
     * @brief Whether two tables differ in shape or in a cell.
     *
     * @param[in] _other  the other table.
     * @return `true` if they are not equal.
     */
    D_NODISCARD
    bool operator!=(
        const DSortedTable& _other
    ) const
    {
        return !(*this == _other);
    }

    // find - index of a row whose key is equivalent to _key, or npos.
    D_NODISCARD
    size_type find(
        const Type& _key
    ) const
    {
        const size_type pos = lower_bound(_key);

        // equivalent under the comparator: neither key is less than the other
        if ( (pos < m_base.rows()) &&
             (!m_cmp(_key, key_at(pos))) )
        {
            return pos;
        }

        return npos;
    }

    // contains_key - whether any row carries a key equivalent to _key.
    D_NODISCARD
    bool contains_key(
        const Type& _key
    ) const
    {
        return (find(_key) != npos);
    }

    // count_key - how many rows carry a key equivalent to _key (0 or 1 when
    // keys are unique).
    D_NODISCARD
    size_type count_key(
        const Type& _key
    ) const
    {
        return (upper_bound(_key) - lower_bound(_key));
    }

    // --- 5. structural mutation (invariant-preserving) ---

    // insert - place _row at its sorted position. When keys are unique and an
    // equivalent key is present, the existing row is replaced (map
    // assignment); when keys may repeat, the row goes after any equal keys, so
    // equal keys keep their insertion order (as keyed_table and std::multiset
    // do). Returns the index the row occupies. varsigma (and, if set,
    // mu_1^{E_key}) is preserved.
    // A row is checked before anything moves, so a refused row leaves the
    // table as it was: it must reach the key column, and it must match the
    // width (which an empty table adopts from its first row); either failure
    // is D_TABLE_STATUS_SHAPE.
    D_NODISCARD
    index_result insert(
        std::initializer_list<Type> _row
    )
    {
        // a row without the key column has no key to place it by
        if (static_cast<size_type>(_row.size()) <= key_column)
        {
            return re_std::unexpected<dj_table_status>(D_TABLE_STATUS_SHAPE);
        }

        if ( ( (m_base.rows() != 0) ||
               (m_base.cols() != 0) ) &&
             (static_cast<size_type>(_row.size()) != m_base.cols()) )
        {
            return re_std::unexpected<dj_table_status>(D_TABLE_STATUS_SHAPE);
        }

        // the key value governs placement; copy it before the buffer moves
        const Type key = *(_row.begin() + static_cast<std::ptrdiff_t>(KeyCol));

        // unique keys look for an equivalent row at the lower bound; repeated
        // keys go to the upper bound, after their equals
        const size_type pos = UniqueKeys ? lower_bound(key)
                                         : upper_bound(key);

        // unique-key overlay: an equivalent key already present is overwritten
        // in place (no allocation, and the row keeps its sorted position)
        if ( UniqueKeys             &&
             (pos < m_base.rows())  &&
             (!m_cmp(key, key_at(pos))) )
        {
            std::copy(_row.begin(), _row.end(), m_base.row(pos).begin());

            return pos;
        }

        // the row was checked above, and pos is a position the table has
        const void_result inserted = m_base.insert_row(pos, _row);

        if (!inserted)
        {
            return re_std::unexpected<dj_table_status>(inserted.error());
        }

        return pos;
    }

    // erase_at - remove the row at index _r, or fail with
    // D_TABLE_STATUS_DOMAIN when there is none.
    D_NODISCARD
    void_result erase_at(
        size_type _r
    )
    {
        return m_base.erase_row(_r);
    }

    // erase_key - remove every row whose key is equivalent to _key; returns
    // the number removed (0 or 1 when keys are unique).
    size_type erase_key(
        const Type& _key
    )
    {
        const size_type lo = lower_bound(_key);
        const size_type hi = upper_bound(_key);
        const size_type n  = (hi - lo);

        // the equivalent keys occupy the contiguous run [lo, hi)
        for (size_type i = 0; i < n; ++i)
        {
            // row lo is there while the run lasts, so this cannot fail
            static_cast<void>(m_base.erase_row(lo));
        }

        return n;
    }

    // clear - drop all rows.
    void clear() noexcept
    {
        m_base.clear();

        return;
    }

private:
    backing_type m_base;   // the sorted row store (invariant: sorted by
                           // key_column)
    CellCompare m_cmp;    // the cell comparator applied to the key column
};


//==============================================================================
// 3.  make_sorted_table
//==============================================================================

// make_sorted_table
//   function: DSortedTable<Type, KeyCol>::from_rows, deducing the cell type
// from the rows: the sorted table, or the status from_rows gives.
template<std::size_t KeyCol = 0,
         typename    Type>
D_NODISCARD
typename DSortedTable<Type, KeyCol>::sorted_result
make_sorted_table(
    std::initializer_list<std::initializer_list<Type>> _rows
)
{
    return DSortedTable<Type, KeyCol>::from_rows(_rows);
}


//==============================================================================
// 4.  AXIS / OVERLAY CONFORMANCE
//==============================================================================
// The framework's Sortedness classifier must read the overlay's invariant as
// `sorted` (representative instantiation).

namespace table_axis_conformance
{
    using DSortedTableProbe = DSortedTable<int>;

    static_assert(is_iterable_container_v<DSortedTableProbe>,
                  "sorted_table must classify as iterable.");
    static_assert(is_ordered_container_v<DSortedTableProbe>,
                  "sorted_table must classify as ordered.");
    static_assert(sortedness_of<DSortedTableProbe>::value ==
                      DSortedness::sorted,
                  "sorted_table must classify as SORTED (the varsigma "
                  "overlay).");
}

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_TABLE_SORTED_TABLE_HPP
