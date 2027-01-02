/*******************************************************************************
* djinterp [utility]                                             table_index.hpp
*
* Database-style secondary indices over the columns of a table of rows.
*
*   A table gives primary access by its key column. A caller that needs fast
* retrieval by some other column (every row whose column 2 equals X, say)
* instantiates a table_index over that column. The index keeps a side structure
* that maps the column's values back to the rows' positions, so a lookup need
* not read the table, at the cost of one structure per index.
*
*   The strategy is chosen at compile time, by a tag.
*
*     - linear_index_strategy - no acceleration: a flat list of pairs, a
*                               column's value and a row's offset. Builds in
*                               O(N); lookup is O(N). Asks only for equality
*                               of the column's type, so it is a baseline to
*                               measure by, and an index for a type that can be
*                               neither ordered nor hashed.
*     - sorted_index_strategy - the pairs sorted by value, searched by halves.
*                               Builds in O(N log N); lookup is O(log N) and
*                               the matches. The column's type needs
*                               operator<, a total order.
*     - hashed_index_strategy - the values hashed. Builds in O(N); lookup is
*                               O(1) on average and the matches. The column's
*                               type needs a std::hash.
*
*   Uniqueness is the second tag. Under unique_index a value of the column maps
* to at most one row, and a duplicate is refused when it is inserted; under
* non_unique_index it may map to many, and every match is kept. The two differ
* in how they insert and in what they let a caller ask. The linear strategy has
* the non-unique form only.
*
*   Rows are kept as offsets (std::size_t) into the table's container, not as
* iterators. An offset survives the reallocation of a std::vector, say, but a
* caller must tell the index when rows are reordered or removed.
*
*   The index does not watch the table. That would need the table to know of its
* indices, and couple the two too tightly. A caller drives the upkeep instead,
* through rebuild and the three hooks, and a wrapper that owns a table and its
* indices can call them for it.
*
*   Columns are addressed by position, the Column template parameter, through
* lookup_row_column_type_t and lookup_column_of of lookup_traits.hpp, so an
* index may cover any column, one that no lookup by key ever reads included.
*
* HOW TO USE
* ----------
*   A table is any type with a row_type, size(), begin(), end() and a
* container() that its rows can be subscripted in. Name the column, and ask:
*
*     auto by_name = make_hashed_index<1>(people);
*
*     std::vector<std::size_t> rows = by_name.find_all("Ada");
*
*   Then tell the index of each change, after the table has made it:
*
*     by_name.on_insert(i);    // a row was added at the end, at offset i
*     by_name.on_erase(i);     // the row at i went, and those after moved up
*     by_name.on_modify(i);    // the row at i has another value in the column
*     by_name.rebuild();       // anything else, or many changes at once
*
*   The index keeps a pointer to the table, which must outlive it and must not
* move.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. The strategy and the
* uniqueness are template parameters.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/cpp/util/table_index.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.23
*                                                            revised: 2027.01.01
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  STRATEGY TAGS
    -------------
    1.  Strategies
         1.  linear_index_strategy
         2.  sorted_index_strategy
         3.  hashed_index_strategy
2.  UNIQUENESS TAGS
    ---------------
    1.  One row a value, or many
         1.  unique_index
         2.  non_unique_index
3.  INDEX CAPABILITY TRAITS
    -----------------------
    1.  Whether a type is a tag
         1.  is_index_strategy
         2.  is_index_strategy_v
         3.  is_index_uniqueness
         4.  is_index_uniqueness_v
4.  INDEX STORAGE PRIMITIVES
    ------------------------
    1.  A value and its row
         1.  index_entry
5.  TABLE INDEX
    -----------
    1.  Primary template
         1.  table_index
    2.  Linear, non-unique
    3.  Sorted, non-unique
    4.  Sorted, unique
    5.  Hashed, non-unique
    6.  Hashed, unique
6.  CONVENIENCE FACTORIES
    ---------------------
    1.  Deducing the table
         1.  make_linear_index
         2.  make_sorted_index
         3.  make_unique_sorted_index
         4.  make_hashed_index
         5.  make_unique_hashed_index
*/

#ifndef DJINTERP_UTIL_TABLE_INDEX_HPP
#define DJINTERP_UTIL_TABLE_INDEX_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
// djinterp
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <algorithm>      // std::lower_bound, std::remove, std::sort
#include <cstddef>        // std::size_t
#include <functional>     // std::hash
#include <type_traits>    // std::integral_constant, std::is_same
#include <unordered_map>  // std::unordered_map
#include <utility>        // std::make_pair
#include <vector>         // std::vector
// djinterp
#include "../djinterp.hpp"           // framework root
#include "../meta/type_traits.hpp"   // clean_t
#include "lookup/lookup_traits.hpp"  // lookup_column_of,
                                     // lookup_row_column_type_t


NS_DJINTERP


//==============================================================================
// 1.  STRATEGY TAGS
//==============================================================================

// 1.1    Strategies
//------------------------------------------------------------------------------
// 1.1.1
// linear_index_strategy
//   tag: no acceleration. The index is a flat vector of entries, and a lookup
// is O(N).
struct linear_index_strategy
{};

// 1.1.2
// sorted_index_strategy
//   tag: the entries kept sorted by column_value, and searched by halves. The
// column's type needs operator<.
struct sorted_index_strategy
{};

// 1.1.3
// hashed_index_strategy
//   tag: the rows kept in an unordered_map whose key is the column's value, and
// found in O(1) on average. The column's type needs a std::hash, the library's
// or a specialization of its own.
struct hashed_index_strategy
{};


//==============================================================================
// 2.  UNIQUENESS TAGS
//==============================================================================

// 2.1    One row a value, or many
//------------------------------------------------------------------------------
// 2.1.1
// unique_index
//   tag: each value of the column maps to at most one row. Inserting a
// duplicate is reported as a failure: the hook returns false, and the index
// does not change.
struct unique_index
{};

// 2.1.2
// non_unique_index
//   tag: a value of the column may map to many rows, and find_all gives every
// one.
struct non_unique_index
{};


//==============================================================================
// 3.  INDEX CAPABILITY TRAITS
//==============================================================================

// 3.1    Whether a type is a tag
//------------------------------------------------------------------------------
// 3.1.1
// is_index_strategy
//   trait: true iff Type is one of the strategy tags.
template<typename Type>
struct is_index_strategy
    : std::integral_constant<bool,
        ( std::is_same<clean_t<Type>, linear_index_strategy>::value  ||
          std::is_same<clean_t<Type>, sorted_index_strategy>::value  ||
          std::is_same<clean_t<Type>, hashed_index_strategy>::value )>
{};

// 3.1.2
// is_index_strategy_v
//   constant: is_index_strategy's value.
template<typename Type>
inline constexpr bool is_index_strategy_v =
    is_index_strategy<Type>::value;

// 3.1.3
// is_index_uniqueness
//   trait: true iff Type is one of the uniqueness tags.
template<typename Type>
struct is_index_uniqueness
    : std::integral_constant<bool,
        ( std::is_same<clean_t<Type>, unique_index>::value ||
          std::is_same<clean_t<Type>, non_unique_index>::value )>
{};

// 3.1.4
// is_index_uniqueness_v
//   constant: is_index_uniqueness's value.
template<typename Type>
inline constexpr bool is_index_uniqueness_v =
    is_index_uniqueness<Type>::value;


//==============================================================================
// 4.  INDEX STORAGE PRIMITIVES
//==============================================================================

// 4.1    A value and its row
//------------------------------------------------------------------------------
// 4.1.1
// index_entry
//   struct: a value of the column and the offset of a row that holds it, the
// element of the linear and sorted strategies. The hashed ones keep the value
// as the map's key and the offset as what it maps to, and do not use it.
//   Entries compare by value alone, and row_offset is a payload that no
// comparison reads, so a vector of entries can go to std::lower_bound as it is.
template<typename ColumnType>
struct index_entry
{
    using column_type = ColumnType;

    ColumnType  column_value;
    std::size_t row_offset;

    index_entry() = default;

    // from a value and the offset of its row, the value copied or moved
    D_CONSTEXPR
    index_entry(
        const ColumnType& _cv,
        std::size_t       _ro
    )
        : column_value(_cv),
          row_offset(_ro)
    {}

    D_CONSTEXPR
    index_entry(
        ColumnType&& _cv,
        std::size_t  _ro
    )
        : column_value(static_cast<ColumnType&&>(_cv)),
          row_offset(_ro)
    {}

    // by the value alone
    D_CONSTEXPR
    bool operator<(
        const index_entry& _other
    ) const
    {
        return (column_value < _other.column_value);
    }

    D_CONSTEXPR
    bool operator==(
        const index_entry& _other
    ) const
    {
        return (column_value == _other.column_value);
    }
};


//==============================================================================
// 5.  TABLE INDEX
//==============================================================================

// 5.1    Primary template
//------------------------------------------------------------------------------
// 5.1.1
// table_index
//   class: a secondary index over one column of a table. Declared here and
// defined nowhere: only the forms below may be used.
//   Table is the table's type, with a row_type, size(), begin(), end() and a
// container() whose subscripts are the offsets the index keeps. Column is the
// position of the column, which may be any that the row's type has; its type
// is lookup_row_column_type_t<row_type, Column>. Strategy is one of section
// 1's tags, and Uniqueness one of section 2's.
template<typename    Table,
         std::size_t Column,
         typename    Strategy   = sorted_index_strategy,
         typename    Uniqueness = non_unique_index>
class table_index;

// 5.2    Linear, non-unique
//------------------------------------------------------------------------------
// table_index, linear and non-unique
//   class: a flat list of entries, searched from its start in O(N). The
// column's type needs only equality.
template<typename    Table,
         std::size_t Column>
class table_index<Table, Column,
                  linear_index_strategy,
                  non_unique_index>
{
public:
    using table_type   = Table;
    using row_type     = typename Table::row_type;
    using column_type  =
        lookup_row_column_type_t<row_type, Column>;
    using entry_type   = index_entry<column_type>;
    using storage_type = std::vector<entry_type>;
    using size_type    = std::size_t;

    static constexpr std::size_t column_index = Column;

    /**
     * @brief Builds the index from the table as it stands.
     *
     * @warning The index keeps a pointer to the table, which must outlive it
     *          and must not move.
     *
     * @param[in] _table  the table.
     */
    explicit
    table_index(
        Table& _table
    )
        : m_table(&_table)
    {
        rebuild();
    }

    /**
     * @brief Counts the rows that the index holds.
     *
     * @return how many.
     */
    D_CONSTEXPR
    size_type size() const D_NOEXCEPT
    {
        return m_entries.size();
    }

    /**
     * @brief Tells whether the index holds no row.
     *
     * @return `true` if it holds none.
     */
    D_CONSTEXPR
    bool empty() const D_NOEXCEPT
    {
        return m_entries.empty();
    }

    /**
     * @brief Finds the first row that has a value in the column.
     *
     * @param[in] _cv  the column's value.
     * @return the row's offset, or size_type(-1) when no row has the value.
     */
    size_type find_first(
        const column_type& _cv
    ) const
    {
        for (auto it = m_entries.begin();
             it != m_entries.end();
             ++it)
        {
            if (it->column_value == _cv)
            {
                return it->row_offset;
            }
        }

        return static_cast<size_type>(-1);
    }

    /**
     * @brief Finds every row that has a value in the column.
     *
     * @param[in] _cv  the column's value.
     * @return their offsets, in no particular order; none when no row has the
     *         value.
     */
    std::vector<size_type> find_all(
        const column_type& _cv
    ) const
    {
        std::vector<size_type> result;

        for (auto it = m_entries.begin();
             it != m_entries.end();
             ++it)
        {
            if (it->column_value == _cv)
            {
                result.push_back(it->row_offset);
            }
        }

        return result;
    }

    /**
     * @brief Tells whether a row has a value in the column.
     *
     * @param[in] _cv  the column's value.
     * @return `true` if one does.
     */
    bool contains(
        const column_type& _cv
    ) const
    {
        return (find_first(_cv) !=
                static_cast<size_type>(-1));
    }

    /**
     * @brief Builds the index again from the table as it stands.
     *
     * @note For a change that the hooks below do not describe, or for many at
     *       once.
     */
    void rebuild()
    {
        m_entries.clear();
        m_entries.reserve(m_table->size());

        size_type i = 0;

        for (auto it = m_table->begin();
             it != m_table->end();
             ++it)
        {
            m_entries.push_back(
                entry_type(
                    lookup_column_of<Column>(*it),
                    i));

            ++i;
        }

        return;
    }

    /**
     * @brief Adds a row that the table has just put at its end.
     *
     * @param[in] _i  the row's offset.
     */
    void on_insert(
        size_type _i
    )
    {
        // fetch the row's indexed column value
        auto& row = m_table->container()[_i];

        m_entries.push_back(
            entry_type(lookup_column_of<Column>(row), _i));

        return;
    }

    /**
     * @brief Drops a row that the table has just removed, and lowers the
     *        offsets of the rows after it by one.
     *
     * @param[in] _i  the offset the row had.
     */
    void on_erase(
        size_type _i
    )
    {
        // remove all entries pointing at _i; shift entries above _i down
        auto write = m_entries.begin();

        for (auto read = m_entries.begin();
             read != m_entries.end();
             ++read)
        {
            if (read->row_offset == _i)
            {
                // drop this entry
                continue;
            }

            *write = *read;

            if (write->row_offset > _i)
            {
                --write->row_offset;
            }

            ++write;
        }

        m_entries.erase(write, m_entries.end());

        return;
    }

    /**
     * @brief Takes in a row's new value in the column, in place of the old.
     *
     * @param[in] _i  the row's offset.
     */
    void on_modify(
        size_type _i
    )
    {
        auto& row = m_table->container()[_i];

        // the entries stand in the rows' order, which find_first rests on, so
        // the value changes where it is
        for (auto it = m_entries.begin();
             it != m_entries.end();
             ++it)
        {
            if (it->row_offset == _i)
            {
                it->column_value = lookup_column_of<Column>(row);

                break;
            }
        }

        return;
    }

private:
    Table*       m_table;
    storage_type m_entries;
};

// 5.3    Sorted, non-unique
//------------------------------------------------------------------------------
// table_index, sorted and non-unique
//   class: a sorted list of entries, searched in O(log N) and the matches. The
// column's type needs operator<.
template<typename    Table,
         std::size_t Column>
class table_index<Table, Column,
                  sorted_index_strategy,
                  non_unique_index>
{
public:
    using table_type   = Table;
    using row_type     = typename Table::row_type;
    using column_type  =
        lookup_row_column_type_t<row_type, Column>;
    using entry_type   = index_entry<column_type>;
    using storage_type = std::vector<entry_type>;
    using size_type    = std::size_t;

    static constexpr std::size_t column_index = Column;

    /**
     * @brief Builds the index from the table as it stands.
     *
     * @warning The index keeps a pointer to the table, which must outlive it
     *          and must not move.
     *
     * @param[in] _table  the table.
     */
    explicit
    table_index(
        Table& _table
    )
        : m_table(&_table)
    {
        rebuild();
    }

    /**
     * @brief Counts the rows that the index holds.
     *
     * @return how many.
     */
    D_CONSTEXPR
    size_type size() const D_NOEXCEPT
    {
        return m_entries.size();
    }

    /**
     * @brief Tells whether the index holds no row.
     *
     * @return `true` if it holds none.
     */
    D_CONSTEXPR
    bool empty() const D_NOEXCEPT
    {
        return m_entries.empty();
    }

    /**
     * @brief Finds the first row that has a value in the column.
     *
     * @param[in] _cv  the column's value.
     * @return the row's offset, or size_type(-1) when no row has the value.
     */
    size_type find_first(
        const column_type& _cv
    ) const
    {
        entry_type probe(_cv, 0);

        auto it = std::lower_bound(
            m_entries.begin(),
            m_entries.end(),
            probe);

        if ( (it != m_entries.end()) &&
             (it->column_value == _cv) )
        {
            // walk back to the smallest row_offset among ties
            size_type best = it->row_offset;

            for (auto walk = it;
                 (walk != m_entries.end()) &&
                 (walk->column_value == _cv);
                 ++walk)
            {
                if (walk->row_offset < best)
                {
                    best = walk->row_offset;
                }
            }

            return best;
        }

        return static_cast<size_type>(-1);
    }

    /**
     * @brief Finds every row that has a value in the column.
     *
     * @param[in] _cv  the column's value.
     * @return their offsets, in no particular order; none when no row has the
     *         value.
     */
    std::vector<size_type> find_all(
        const column_type& _cv
    ) const
    {
        std::vector<size_type> result;

        entry_type probe(_cv, 0);

        auto lo = std::lower_bound(
            m_entries.begin(),
            m_entries.end(),
            probe);

        // collect contiguous run of matches
        for (auto it = lo;
             (it != m_entries.end()) &&
             (it->column_value == _cv);
             ++it)
        {
            result.push_back(it->row_offset);
        }

        return result;
    }

    /**
     * @brief Tells whether a row has a value in the column.
     *
     * @param[in] _cv  the column's value.
     * @return `true` if one does.
     */
    bool contains(
        const column_type& _cv
    ) const
    {
        entry_type probe(_cv, 0);

        auto it = std::lower_bound(
            m_entries.begin(),
            m_entries.end(),
            probe);

        return ( (it != m_entries.end()) &&
                 (it->column_value == _cv) );
    }

    /**
     * @brief Builds the index again from the table as it stands.
     *
     * @note For a change that the hooks below do not describe, or for many at
     *       once.
     */
    void rebuild()
    {
        m_entries.clear();
        m_entries.reserve(m_table->size());

        size_type i = 0;

        for (auto it = m_table->begin();
             it != m_table->end();
             ++it)
        {
            m_entries.push_back(
                entry_type(
                    lookup_column_of<Column>(*it),
                    i));

            ++i;
        }

        std::sort(m_entries.begin(), m_entries.end());

        return;
    }

    /**
     * @brief Adds a row that the table has just put at its end.
     *
     * @param[in] _i  the row's offset.
     */
    void on_insert(
        size_type _i
    )
    {
        auto& row = m_table->container()[_i];

        entry_type fresh(lookup_column_of<Column>(row), _i);

        // insert in sorted position
        auto pos = std::lower_bound(
            m_entries.begin(),
            m_entries.end(),
            fresh);

        m_entries.insert(pos, fresh);

        return;
    }

    /**
     * @brief Drops a row that the table has just removed, and lowers the
     *        offsets of the rows after it by one.
     *
     * @param[in] _i  the offset the row had.
     */
    void on_erase(
        size_type _i
    )
    {
        auto write = m_entries.begin();

        for (auto read = m_entries.begin();
             read != m_entries.end();
             ++read)
        {
            if (read->row_offset == _i)
            {
                continue;
            }

            *write = *read;

            if (write->row_offset > _i)
            {
                --write->row_offset;
            }

            ++write;
        }

        m_entries.erase(write, m_entries.end());

        // the values are in order as they were, so nothing is sorted again
        return;
    }

    /**
     * @brief Takes in a row's new value in the column, in place of the old.
     *
     * @param[in] _i  the row's offset.
     */
    void on_modify(
        size_type _i
    )
    {
        auto new_end = std::remove_if(
            m_entries.begin(),
            m_entries.end(),
            [_i](const entry_type& _e) -> bool
            {
                return (_e.row_offset == _i);
            });

        m_entries.erase(new_end, m_entries.end());

        on_insert(_i);

        return;
    }

private:
    Table*       m_table;
    storage_type m_entries;
};

// 5.4    Sorted, unique
//------------------------------------------------------------------------------
// table_index, sorted and unique
//   class: the sorted form, refusing a value of the column that the index
// already has.
template<typename    Table,
         std::size_t Column>
class table_index<Table, Column,
                  sorted_index_strategy,
                  unique_index>
{
public:
    using table_type   = Table;
    using row_type     = typename Table::row_type;
    using column_type  =
        lookup_row_column_type_t<row_type, Column>;
    using entry_type   = index_entry<column_type>;
    using storage_type = std::vector<entry_type>;
    using size_type    = std::size_t;

    static constexpr std::size_t column_index = Column;

    /**
     * @brief Builds the index from the table as it stands.
     *
     * @warning The index keeps a pointer to the table, which must outlive it
     *          and must not move.
     *
     * @param[in] _table  the table.
     */
    explicit
    table_index(
        Table& _table
    )
        : m_table(&_table)
    {
        rebuild();
    }

    /**
     * @brief Counts the rows that the index holds.
     *
     * @return how many.
     */
    D_CONSTEXPR
    size_type size() const D_NOEXCEPT
    {
        return m_entries.size();
    }

    /**
     * @brief Tells whether the index holds no row.
     *
     * @return `true` if it holds none.
     */
    D_CONSTEXPR
    bool empty() const D_NOEXCEPT
    {
        return m_entries.empty();
    }

    /**
     * @brief Finds the row that has a value in the column.
     *
     * @param[in] _cv  the column's value.
     * @return the row's offset, or size_type(-1) when no row has the value.
     */
    size_type find(
        const column_type& _cv
    ) const
    {
        entry_type probe(_cv, 0);

        auto it = std::lower_bound(
            m_entries.begin(),
            m_entries.end(),
            probe);

        if ( (it != m_entries.end()) &&
             (it->column_value == _cv) )
        {
            return it->row_offset;
        }

        return static_cast<size_type>(-1);
    }

    /**
     * @brief Tells whether a row has a value in the column.
     *
     * @param[in] _cv  the column's value.
     * @return `true` if one does.
     */
    bool contains(
        const column_type& _cv
    ) const
    {
        return (find(_cv) != static_cast<size_type>(-1));
    }

    /**
     * @brief Builds the index again from the table as it stands.
     *
     * @note Where rows share a value the index keeps the first of them.
     *
     * @return how many rows were left out for having a value that another has;
     *         0 says that the table's column was unique.
     */
    size_type rebuild()
    {
        m_entries.clear();
        m_entries.reserve(m_table->size());

        size_type i           = 0;
        size_type dup_dropped = 0;

        // gather all entries, sort, then strip duplicates
        for (auto it = m_table->begin();
             it != m_table->end();
             ++it)
        {
            m_entries.push_back(
                entry_type(
                    lookup_column_of<Column>(*it),
                    i));

            ++i;
        }

        // rows of one value in the table's order, so that the first is kept
        std::sort(
            m_entries.begin(),
            m_entries.end(),
            [](const entry_type& _lhs,
               const entry_type& _rhs) -> bool
            {
                if (_lhs < _rhs)
                {
                    return true;
                }

                return ( (!(_rhs < _lhs)) &&
                         (_lhs.row_offset < _rhs.row_offset) );
            });

        // count and remove duplicates
        auto write = m_entries.begin();

        for (auto read = m_entries.begin();
             read != m_entries.end();
             ++read)
        {
            if ( (write != m_entries.begin()) &&
                 ((write - 1)->column_value == read->column_value) )
            {
                ++dup_dropped;
                continue;
            }

            *write = *read;
            ++write;
        }

        m_entries.erase(write, m_entries.end());

        return dup_dropped;
    }

    /**
     * @brief Adds a row that the table has just put at its end.
     *
     * @param[in] _i  the row's offset.
     * @return `true` if the row was added; `false`, and the index as it was,
     *         when the index already has its value.
     */
    bool on_insert(
        size_type _i
    )
    {
        auto& row = m_table->container()[_i];

        entry_type fresh(lookup_column_of<Column>(row), _i);

        auto pos = std::lower_bound(
            m_entries.begin(),
            m_entries.end(),
            fresh);

        // reject duplicates
        if ( (pos != m_entries.end()) &&
             (pos->column_value == fresh.column_value) )
        {
            return false;
        }

        m_entries.insert(pos, fresh);

        return true;
    }

    /**
     * @brief Drops a row that the table has just removed, and lowers the
     *        offsets of the rows after it by one.
     *
     * @note A row that was left out for having the same value is not taken in
     *       its place; rebuild does that.
     *
     * @param[in] _i  the offset the row had.
     */
    void on_erase(
        size_type _i
    )
    {
        auto write = m_entries.begin();

        for (auto read = m_entries.begin();
             read != m_entries.end();
             ++read)
        {
            if (read->row_offset == _i)
            {
                continue;
            }

            *write = *read;

            if (write->row_offset > _i)
            {
                --write->row_offset;
            }

            ++write;
        }

        m_entries.erase(write, m_entries.end());

        return;
    }

    /**
     * @brief Takes in a row's new value in the column, in place of the old.
     *
     * @param[in] _i  the row's offset.
     * @return `true` if the new value was added; `false`, and the row no longer
     *         in the index, when another row has the value.
     */
    bool on_modify(
        size_type _i
    )
    {
        auto new_end = std::remove_if(
            m_entries.begin(),
            m_entries.end(),
            [_i](const entry_type& _e) -> bool
            {
                return (_e.row_offset == _i);
            });

        m_entries.erase(new_end, m_entries.end());

        return on_insert(_i);
    }

private:
    Table*       m_table;
    storage_type m_entries;
};

// 5.5    Hashed, non-unique
//------------------------------------------------------------------------------
// table_index, hashed and non-unique
//   class: a map from a value to the offsets of its rows, searched in O(1) on
// average. The column's type needs a std::hash.
template<typename    Table,
         std::size_t Column>
class table_index<Table, Column,
                  hashed_index_strategy,
                  non_unique_index>
{
public:
    using table_type   = Table;
    using row_type     = typename Table::row_type;
    using column_type  =
        lookup_row_column_type_t<row_type, Column>;
    using bucket_type  = std::vector<std::size_t>;
    using storage_type =
        std::unordered_map<column_type, bucket_type>;
    using size_type    = std::size_t;

    static constexpr std::size_t column_index = Column;

    /**
     * @brief Builds the index from the table as it stands.
     *
     * @warning The index keeps a pointer to the table, which must outlive it
     *          and must not move.
     *
     * @param[in] _table  the table.
     */
    explicit
    table_index(
        Table& _table
    )
        : m_table(&_table)
    {
        rebuild();
    }

    /**
     * @brief Counts the rows that the index holds.
     *
     * @return how many.
     */
    D_CONSTEXPR
    size_type size() const D_NOEXCEPT
    {
        // total number of indexed rows, summed across buckets
        size_type total = 0;

        for (auto it = m_buckets.begin();
             it != m_buckets.end();
             ++it)
        {
            total += it->second.size();
        }

        return total;
    }

    /**
     * @brief Tells whether the index holds no row.
     *
     * @return `true` if it holds none.
     */
    D_CONSTEXPR
    bool empty() const D_NOEXCEPT
    {
        return m_buckets.empty();
    }

    /**
     * @brief Finds the first row that has a value in the column.
     *
     * @param[in] _cv  the column's value.
     * @return the row's offset, or size_type(-1) when no row has the value.
     */
    size_type find_first(
        const column_type& _cv
    ) const
    {
        auto it = m_buckets.find(_cv);

        if ( (it == m_buckets.end()) ||
             it->second.empty() )
        {
            return static_cast<size_type>(-1);
        }

        // return the smallest offset in the bucket
        size_type best = it->second.front();

        for (auto v = it->second.begin();
             v != it->second.end();
             ++v)
        {
            if (*v < best)
            {
                best = *v;
            }
        }

        return best;
    }

    /**
     * @brief Finds every row that has a value in the column.
     *
     * @param[in] _cv  the column's value.
     * @return their offsets, in no particular order; none when no row has the
     *         value.
     */
    std::vector<size_type> find_all(
        const column_type& _cv
    ) const
    {
        auto it = m_buckets.find(_cv);

        if (it == m_buckets.end())
        {
            return std::vector<size_type>{};
        }

        return it->second;
    }

    /**
     * @brief Tells whether a row has a value in the column.
     *
     * @param[in] _cv  the column's value.
     * @return `true` if one does.
     */
    bool contains(
        const column_type& _cv
    ) const
    {
        auto it = m_buckets.find(_cv);

        return ( (it != m_buckets.end()) &&
                 (!it->second.empty()) );
    }

    /**
     * @brief Builds the index again from the table as it stands.
     *
     * @note For a change that the hooks below do not describe, or for many at
     *       once.
     */
    void rebuild()
    {
        m_buckets.clear();

        size_type i = 0;

        for (auto it = m_table->begin();
             it != m_table->end();
             ++it)
        {
            m_buckets[lookup_column_of<Column>(*it)]
                .push_back(i);

            ++i;
        }

        return;
    }

    /**
     * @brief Adds a row that the table has just put at its end.
     *
     * @param[in] _i  the row's offset.
     */
    void on_insert(
        size_type _i
    )
    {
        auto& row = m_table->container()[_i];

        m_buckets[lookup_column_of<Column>(row)]
            .push_back(_i);

        return;
    }

    /**
     * @brief Drops a row that the table has just removed, and lowers the
     *        offsets of the rows after it by one.
     *
     * @param[in] _i  the offset the row had.
     */
    void on_erase(
        size_type _i
    )
    {
        // walk every bucket; drop _i, shift greater offsets down
        for (auto it = m_buckets.begin();
             it != m_buckets.end();
             /* in-loop */ )
        {
            auto& bucket = it->second;

            auto write = bucket.begin();

            for (auto read = bucket.begin();
                 read != bucket.end();
                 ++read)
            {
                if (*read == _i)
                {
                    continue;
                }

                *write = (*read > _i) ? (*read - 1) : *read;
                ++write;
            }

            bucket.erase(write, bucket.end());

            if (bucket.empty())
            {
                it = m_buckets.erase(it);
            }
            else
            {
                ++it;
            }
        }

        return;
    }

    /**
     * @brief Takes in a row's new value in the column, in place of the old.
     *
     * @param[in] _i  the row's offset.
     */
    void on_modify(
        size_type _i
    )
    {
        // remove _i from every bucket it might be in
        for (auto it = m_buckets.begin();
             it != m_buckets.end();
             /* in-loop */ )
        {
            auto& bucket = it->second;

            auto new_end = std::remove(
                bucket.begin(),
                bucket.end(),
                _i);

            bucket.erase(new_end, bucket.end());

            if (bucket.empty())
            {
                it = m_buckets.erase(it);
            }
            else
            {
                ++it;
            }
        }

        on_insert(_i);

        return;
    }

private:
    Table*       m_table;
    storage_type m_buckets;
};

// 5.6    Hashed, unique
//------------------------------------------------------------------------------
// table_index, hashed and unique
//   class: a map from a value to the offset of its one row, refusing a value
// that the index already has.
template<typename    Table,
         std::size_t Column>
class table_index<Table, Column,
                  hashed_index_strategy,
                  unique_index>
{
public:
    using table_type   = Table;
    using row_type     = typename Table::row_type;
    using column_type  =
        lookup_row_column_type_t<row_type, Column>;
    using storage_type =
        std::unordered_map<column_type, std::size_t>;
    using size_type    = std::size_t;

    static constexpr std::size_t column_index = Column;

    /**
     * @brief Builds the index from the table as it stands.
     *
     * @warning The index keeps a pointer to the table, which must outlive it
     *          and must not move.
     *
     * @param[in] _table  the table.
     */
    explicit
    table_index(
        Table& _table
    )
        : m_table(&_table)
    {
        rebuild();
    }

    /**
     * @brief Counts the rows that the index holds.
     *
     * @return how many.
     */
    D_CONSTEXPR
    size_type size() const D_NOEXCEPT
    {
        return m_map.size();
    }

    /**
     * @brief Tells whether the index holds no row.
     *
     * @return `true` if it holds none.
     */
    D_CONSTEXPR
    bool empty() const D_NOEXCEPT
    {
        return m_map.empty();
    }

    /**
     * @brief Finds the row that has a value in the column.
     *
     * @param[in] _cv  the column's value.
     * @return the row's offset, or size_type(-1) when no row has the value.
     */
    size_type find(
        const column_type& _cv
    ) const
    {
        auto it = m_map.find(_cv);

        if (it == m_map.end())
        {
            return static_cast<size_type>(-1);
        }

        return it->second;
    }

    /**
     * @brief Tells whether a row has a value in the column.
     *
     * @param[in] _cv  the column's value.
     * @return `true` if one does.
     */
    bool contains(
        const column_type& _cv
    ) const
    {
        return (m_map.find(_cv) != m_map.end());
    }

    /**
     * @brief Builds the index again from the table as it stands.
     *
     * @note Where rows share a value the index keeps the first of them.
     *
     * @return how many rows were left out for having a value that another has;
     *         0 says that the table's column was unique.
     */
    size_type rebuild()
    {
        m_map.clear();

        size_type i           = 0;
        size_type dup_dropped = 0;

        for (auto it = m_table->begin();
             it != m_table->end();
             ++it)
        {
            const auto& cv = lookup_column_of<Column>(*it);

            // first occurrence wins; duplicates dropped
            auto inserted = m_map.insert(std::make_pair(cv, i));

            if (!inserted.second)
            {
                ++dup_dropped;
            }

            ++i;
        }

        return dup_dropped;
    }

    /**
     * @brief Adds a row that the table has just put at its end.
     *
     * @param[in] _i  the row's offset.
     * @return `true` if the row was added; `false`, and the index as it was,
     *         when the index already has its value.
     */
    bool on_insert(
        size_type _i
    )
    {
        auto& row = m_table->container()[_i];

        auto inserted =
            m_map.insert(std::make_pair(lookup_column_of<Column>(row), _i));

        return inserted.second;
    }

    /**
     * @brief Drops a row that the table has just removed, and lowers the
     *        offsets of the rows after it by one.
     *
     * @note A row that was left out for having the same value is not taken in
     *       its place; rebuild does that.
     *
     * @param[in] _i  the offset the row had.
     */
    void on_erase(
        size_type _i
    )
    {
        // remove the single entry pointing at _i, shift others down
        for (auto it = m_map.begin();
             it != m_map.end();
             /* in-loop */ )
        {
            if (it->second == _i)
            {
                it = m_map.erase(it);
                continue;
            }

            if (it->second > _i)
            {
                --it->second;
            }

            ++it;
        }

        return;
    }

    /**
     * @brief Takes in a row's new value in the column, in place of the old.
     *
     * @param[in] _i  the row's offset.
     * @return `true` if the new value was added; `false`, and the row no longer
     *         in the index, when another row has the value.
     */
    bool on_modify(
        size_type _i
    )
    {
        // drop the existing entry for _i
        for (auto it = m_map.begin();
             it != m_map.end();
             /* in-loop */ )
        {
            if (it->second == _i)
            {
                it = m_map.erase(it);
            }
            else
            {
                ++it;
            }
        }

        return on_insert(_i);
    }

private:
    Table*       m_table;
    storage_type m_map;
};


//==============================================================================
// 6.  CONVENIENCE FACTORIES
//==============================================================================

// 6.1    Deducing the table
//------------------------------------------------------------------------------
// 6.1.1
/**
 * @brief Makes a linear, non-unique index over a column of a table.
 *
 * @warning The index keeps a pointer to the table, which must outlive it and
 *          must not move.
 *
 * @tparam    Column  the column's position.
 * @tparam    Table   the table's type, deduced.
 * @param[in] _table  the table.
 * @return the index.
 */
template<std::size_t Column,
         typename    Table>
table_index<Table, Column,
            linear_index_strategy, non_unique_index>
make_linear_index(
    Table& _table
)
{
    return table_index<Table, Column,
                       linear_index_strategy,
                       non_unique_index>(_table);
}

// 6.1.2
/**
 * @brief Makes a sorted, non-unique index over a column of a table.
 *
 * @warning The index keeps a pointer to the table, which must outlive it and
 *          must not move.
 *
 * @tparam    Column  the column's position.
 * @tparam    Table   the table's type, deduced.
 * @param[in] _table  the table.
 * @return the index.
 */
template<std::size_t Column,
         typename    Table>
table_index<Table, Column,
            sorted_index_strategy, non_unique_index>
make_sorted_index(
    Table& _table
)
{
    return table_index<Table, Column,
                       sorted_index_strategy,
                       non_unique_index>(_table);
}

// 6.1.3
/**
 * @brief Makes a sorted, unique index over a column of a table.
 *
 * @warning The index keeps a pointer to the table, which must outlive it and
 *          must not move.
 *
 * @tparam    Column  the column's position.
 * @tparam    Table   the table's type, deduced.
 * @param[in] _table  the table.
 * @return the index.
 */
template<std::size_t Column,
         typename    Table>
table_index<Table, Column,
            sorted_index_strategy, unique_index>
make_unique_sorted_index(
    Table& _table
)
{
    return table_index<Table, Column,
                       sorted_index_strategy,
                       unique_index>(_table);
}

// 6.1.4
/**
 * @brief Makes a hashed, non-unique index over a column of a table.
 *
 * @warning The index keeps a pointer to the table, which must outlive it and
 *          must not move.
 *
 * @tparam    Column  the column's position.
 * @tparam    Table   the table's type, deduced.
 * @param[in] _table  the table.
 * @return the index.
 */
template<std::size_t Column,
         typename    Table>
table_index<Table, Column,
            hashed_index_strategy, non_unique_index>
make_hashed_index(
    Table& _table
)
{
    return table_index<Table, Column,
                       hashed_index_strategy,
                       non_unique_index>(_table);
}

// 6.1.5
/**
 * @brief Makes a hashed, unique index over a column of a table.
 *
 * @warning The index keeps a pointer to the table, which must outlive it and
 *          must not move.
 *
 * @tparam    Column  the column's position.
 * @tparam    Table   the table's type, deduced.
 * @param[in] _table  the table.
 * @return the index.
 */
template<std::size_t Column,
         typename    Table>
table_index<Table, Column,
            hashed_index_strategy, unique_index>
make_unique_hashed_index(
    Table& _table
)
{
    return table_index<Table, Column,
                       hashed_index_strategy,
                       unique_index>(_table);
}

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_UTIL_TABLE_INDEX_HPP
