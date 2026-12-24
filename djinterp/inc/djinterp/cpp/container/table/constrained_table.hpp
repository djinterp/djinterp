/*******************************************************************************
* djinterp [container]                                     constrained_table.hpp
*
* DConstrainedTable: a table held to a row cap and a cell domain.
*   constrained_table - the bag-level conjunction overlay over a table backing
* (Overlays: containers as restriction bundles). It bundles the two bag-level
* restrictions of the vocabulary, both blind to order and construction:
*     capacity gamma_kappa (bag-level)  at most kappa rows: |c| is capped, and
*                                       an insertion past the cap is refused,
*                                       not admitted (the overlay is preserved,
*                                       not merely tested).
*     domain delta_I (bag-level)        every cell lies in a closed interval
*                                       [lo, hi]: a value outside the domain is
*                                       refused. The domain is optional - a
*                                       constrained_table may carry only the
*                                       capacity restriction.
*   The bundle is {gamma_kappa} or {gamma_kappa, delta_I}, and adding delta_I
* strictly strengthens it (a smaller extension) exactly when some value would
* lie outside I. Both being bag-level, the overlay is order-blind: it observes a
* container only through its bag of cells and treats permutations alike.
*   Preservation. push_row admits a row only when it keeps the container within
* the cap and (when a domain is set) every cell lies in the interval; otherwise
* it refuses - throwing, or, in the try_ form, reporting failure. Removal is
* unconstrained (dropping rows keeps both restrictions), and neither ceiling nor
* domain is ever silently broken. This is the shape of a bounded source under an
* operation that must respect the ceiling.
*   Classification. A fixed cap with no growth accessor makes the framework read
* the container as bounded (capacity present, no reserve). Cf. a fixed-capacity
* unique buffer {mu_1^E, gamma_kappa} or an interval set {mu_1^E, delta_I}:
* those add a multiplicity/order restriction on top of these same bag-level
* bounds.
*   Portability. C++17 (inherits the table backing and the options surface). The
* domain restriction requires Type to be ordered (operator<).
*
* HOW TO USE
* ----------
*   Include it and declare a DConstrainedTable<T, MaxRows>, giving the
* constructor a closed interval [lo, hi] if the cells have a domain; push_row
* refuses a row that breaks either bound, and try_push_row reports it instead of
* throwing.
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
* path:      /inc/djinterp/cpp/container/table/constrained_table.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.05
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  is_constrained_table (detection trait)
    --------------------------------------
2.  constrained_table (class)
    -------------------------
3.  make_constrained_table
    ----------------------
4.  AXIS / OVERLAY CONFORMANCE
    --------------------------
*/

#ifndef DJINTERP_CONTAINER_TABLE_CONSTRAINED_TABLE_HPP
#define DJINTERP_CONTAINER_TABLE_CONSTRAINED_TABLE_HPP 1

// FLOOR, FOR NOW: below C++14 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP14_OR_HIGHER

// std
#include <cstddef>           // std::size_t, std::ptrdiff_t
#include <initializer_list>  // std::initializer_list
#include <type_traits>       // std::false_type, std::true_type
// djinterp
#include "../../djinterp.hpp"        // framework root
#include "./table.hpp"               // DTable backing (+ hierarchical tag)
#include "../container_options.hpp"  // axis enums, options base


NS_DJINTERP


//==============================================================================
// 1.  is_constrained_table (detection trait)
//==============================================================================

// forward declarations
// DConstrainedTable (fwd)
template<typename    Type,
         std::size_t MaxRows,
         typename    SizeType,
         typename    DifferenceType,
         typename... Options>
class DConstrainedTable;

// is_constrained_table
//   trait: true when Type (after stripping cv/ref) is a specialization of
// constrained_table.
NS_INTERNAL

    template<typename Type>
    struct is_constrained_table_impl : std::false_type
    {};

    template<typename    T,
             std::size_t M,
             typename    S,
             typename    D,
             typename... O>
    struct is_constrained_table_impl<DConstrainedTable<T, M, S, D, O...>>
        : std::true_type
    {};

NS_END  // internal

template<typename Type>
struct is_constrained_table : internal::is_constrained_table_impl<clean_t<Type>>
{};

#if D_ENV_CPP_FEATURE_LANG_INLINE_VARIABLES
template<typename Type>
inline constexpr bool is_constrained_table_v =
    is_constrained_table<Type>::value;
#endif


//==============================================================================
// 2.  constrained_table (class)
//==============================================================================

// DConstrainedTable
//   class: a table capped at MaxRows rows and, optionally, with cells
// confined to a closed interval. Wraps a `DTable` backing, delegates the read
// surface, and admits rows only when they keep both restrictions.
template<typename    Type,
         std::size_t MaxRows,
         typename    SizeType       = std::size_t,
         typename    DifferenceType = std::ptrdiff_t,
         typename... Options>
class DConstrainedTable
    : public DOptionsContainerBase<Options...>
{
private:
    using backing_type = DTable<Type, DifferenceType, SizeType>;

    // void_result
    //   type: what a mutator that can fail returns: on failure, a
    // dj_table_status, as the backing table's do.
    using void_result = typename backing_type::void_result;

public:
    // --- 1. member types and overlay / axis markers ---

    using value_type       = Type;
    using cell_type        = Type;
    using size_type        = SizeType;
    using difference_type  = DifferenceType;
    using reference        = const Type&;   // cells read-only; growth is
                                            // checked
    using const_reference  = const Type&;
    using pointer          = const Type*;
    using const_pointer    = const Type*;

    using const_iterator     = typename backing_type::const_iterator;
    using const_row_type     = typename backing_type::const_row_type;
    using const_row_iterator = typename backing_type::const_row_iterator;

    using element_type       = Type;
    using structure_category = DHierarchical;

    // overlay markers (the restriction bundle this container wears).
    static constexpr bool      bounded_overlay = true;  // gamma_kappa
    static constexpr size_type max_row_capacity =
        static_cast<size_type>(MaxRows);

    // axis positions.
    static constexpr DContainerLifetime      lifetime      =
        DContainerLifetime::mutable_storage;
    static constexpr DContainerStorageKind   storage_kind  =
        DContainerStorageKind::dynamic_storage;
    static constexpr DContainerOrdering      ordering      =
        DContainerOrdering::ordered;
    static constexpr DContainerBounds        bounds        =
        DContainerBounds::bounded;              // the capacity overlay caps |c|
    static constexpr DContainerIterability   iterability   =
        DContainerIterability::iterable;
    static constexpr DContainerMultiplicity  multiplicity_grade =
        DContainerMultiplicity::multi;
    static constexpr DContainerStructure     structure     =
        DContainerStructure::hierarchical;
    static constexpr size_type               rank  = static_cast<size_type>(2);
    static constexpr size_type               depth = static_cast<size_type>(2);

    // --- 2. construction ---

    // capacity only: {gamma_kappa}, no domain restriction.
    DConstrainedTable()
        : m_base(),
          m_has_domain(false),
          m_lo(),
          m_hi()
    {}

    // capacity and domain: {gamma_kappa, delta_I} with I = [_lo, _hi].
    DConstrainedTable(
        const Type& _lo,
        const Type& _hi
    )
        : m_base(),
          m_has_domain(true),
          m_lo(_lo),
          m_hi(_hi)
    {}

    DConstrainedTable(
        const DConstrainedTable&
    ) = default;

    DConstrainedTable(
        DConstrainedTable&&
    ) = default;

    DConstrainedTable& operator=(
        const DConstrainedTable&
    ) = default;

    DConstrainedTable& operator=(
        DConstrainedTable&&
    ) = default;

    ~DConstrainedTable() = default;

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

    D_NODISCARD
    const backing_type& base() const noexcept
    {
        return m_base;
    }

    // --- 4. restriction queries (capacity / domain) ---

    // max_rows - the capacity ceiling kappa, in rows.
    D_NODISCARD static constexpr
    size_type max_rows() noexcept
    {
        return max_row_capacity;
    }

    // full - true when the row cap is reached (no further row is admissible).
    D_NODISCARD
    bool full() const noexcept
    {
        return (m_base.rows() >= max_row_capacity);
    }

    // capacity - the ceiling as a cell count (kappa rows times the width).
    D_NODISCARD
    size_type capacity() const noexcept
    {
        return (max_row_capacity * m_base.cols());
    }

    // has_domain - whether the delta_I restriction is active.
    D_NODISCARD
    bool has_domain() const noexcept
    {
        return m_has_domain;
    }

    D_NODISCARD
    const Type& domain_low() const noexcept
    {
        return m_lo;
    }

    D_NODISCARD
    const Type& domain_high() const noexcept
    {
        return m_hi;
    }

    // in_domain - whether _value lies in the closed interval [lo, hi] (always
    // true when no domain is set).
    D_NODISCARD
    bool in_domain(
        const Type& _value
    ) const
    {
        // no domain restriction admits every value
        if (!m_has_domain)
        {
            return true;
        }

        // closed interval membership: lo <= value <= hi
        return ( !(_value < m_lo) &&
                 !(m_hi < _value) );
    }

    // --- 5. structural mutation (restriction-preserving) ---

    // try_push_row - append _row iff it keeps the bundle: the cap is not yet
    // reached AND (when a domain is set) every cell lies in the interval.
    // Returns whether the row was admitted; never breaks a restriction.
    D_NODISCARD
    bool try_push_row(
        std::initializer_list<Type> _row
    )
    {
        // gamma_kappa: refuse once the ceiling is reached
        if (full())
        {
            return false;
        }

        // delta_I: refuse a row carrying any out-of-domain cell
        if (m_has_domain)
        {
            for (const Type& cell : _row)
            {
                if (!in_domain(cell))
                {
                    return false;
                }
            }
        }

        // a row of another width is refused by the backing table
        return static_cast<bool>(m_base.push_row(_row));
    }

    // push_row - append _row, or fail where a restriction would be broken:
    // D_TABLE_STATUS_CAPACITY past the cap, D_TABLE_STATUS_DOMAIN for a cell
    // outside the domain, D_TABLE_STATUS_SHAPE for a row of another width.
    // A refused row changes nothing.
    D_NODISCARD
    void_result push_row(
        std::initializer_list<Type> _row
    )
    {
        // gamma_kappa
        if (full())
        {
            return re_std::unexpected<dj_table_status>(
                D_TABLE_STATUS_CAPACITY);
        }

        // delta_I
        if (m_has_domain)
        {
            for (const Type& cell : _row)
            {
                if (!in_domain(cell))
                {
                    return re_std::unexpected<dj_table_status>(
                        D_TABLE_STATUS_DOMAIN);
                }
            }
        }

        return m_base.push_row(_row);
    }

    // erase_row - remove the row at index _r (removal keeps both
    // restrictions), or fail with D_TABLE_STATUS_DOMAIN when there is none.
    D_NODISCARD
    void_result erase_row(
        size_type _r
    )
    {
        return m_base.erase_row(_r);
    }

    // pop_row - remove the last row.
    void pop_row()
    {
        m_base.pop_row();

        return;
    }

    // clear - drop all rows.
    void clear() noexcept
    {
        m_base.clear();

        return;
    }

private:
    backing_type m_base;        // the row store, held within the cap
    bool         m_has_domain;  // whether delta_I is active
    Type         m_lo;          // domain lower bound (inclusive)
    Type         m_hi;          // domain upper bound (inclusive)
};


//==============================================================================
// 3.  make_constrained_table
//==============================================================================

// make_constrained_table
//   function: a capacity-only constrained_table<Type, MaxRows>.
template<std::size_t MaxRows,
         typename    Type>
D_NODISCARD
DConstrainedTable<Type, MaxRows>
make_constrained_table()
{
    return DConstrainedTable<Type, MaxRows>();
}

// make_domain_table
//   function: a constrained_table<Type, MaxRows> with domain [_lo, _hi].
template<std::size_t MaxRows,
         typename    Type>
D_NODISCARD
DConstrainedTable<Type, MaxRows>
make_domain_table(
    const Type& _lo,
    const Type& _hi
)
{
    return DConstrainedTable<Type, MaxRows>(_lo, _hi);
}


//==============================================================================
// 4.  AXIS / OVERLAY CONFORMANCE
//==============================================================================
// A fixed cap with no growth accessor must read as bounded (representative
// instantiation).

namespace table_axis_conformance
{
    using DConstrainedTableProbe = DConstrainedTable<int, 4>;

    static_assert(is_iterable_container_v<DConstrainedTableProbe>,
                  "constrained_table must classify as iterable.");
    static_assert(is_bounded_container_v<DConstrainedTableProbe>,
                  "constrained_table must classify as bounded (capacity "
                  "overlay).");
    static_assert(!is_unbounded_container_v<DConstrainedTableProbe>,
                  "constrained_table must not classify as unbounded.");
}

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_TABLE_CONSTRAINED_TABLE_HPP
