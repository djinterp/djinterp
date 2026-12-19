/*******************************************************************************
* djinterp [db]                                        database_table_render.hpp
*
* The database target of the container render fold, for the tables core/db
* holds: a DDatabaseTable seen as the tabular template, and the fold's two
* directions through it.
*   A container renders to a store through the tabular template Theta =
* { table, row, cell, key, foreign-ref } (containers.tex, "Database
* serializability" and "The table"), folding twice:
*
*       container  --enc_T-->  Theta  --[[.]]_D-->  store
*
* This header is enc_T's half for a DDatabaseTable, and for every vendor's
* table, each of which derives from it: DRelationalTableView presents one
* to Theta, as the read surface the table already has - rows(), cols(),
* cell(), get_schema(), key_columns() - without copying it. [[.]]_D, the
* store's half, is the table's own write path: the vendor's layer spells
* each column's type and every change to the table (d_<vendor>_create_table
* and the rest, through the faces), quote_identifier (database.hpp) quotes
* its names, and commit() writes its rows. So store_table, for a DDatabaseTable,
* is its commit(), and load_table, the adjoint direction, its refresh().
*   A DDatabaseTable is not a table_base: table_base<Derived, Type> is a
* CRTP mixin over one contiguous buffer of one type of cell, row by row,
* reached through data(), and a DDatabaseTable holds rows apart, each a
* vector of values typed by column. A relational table is the rank-2,
* column-typed projection of the general container table, blind to the
* order of its rows, and enters the fold through the tabular template
* rather than the contiguous one.
*   A container that is not a DDatabaseTable - one table-shaped, to be
* written into a new table - needs the container serial layer's encoder,
* which this header does not yet see: store_table and load_table refuse one at
* compile time, and the fold's binding, table_traits, is compiled only when
* that layer defines DJINTERP_HAVE_CONTAINER_TABLE_RENDER.
*
* HOW TO USE
* ----------
*     DSqliteTable<> scores(db, "scores");
*     scores.refresh();
*     const DRelationalTableView<DSqliteTable<>> seen =
*         make_relational_table_view(scores);
*     for (std::size_t r = 0; r < seen.rows(); ++r)
*         ...  // seen.cell(r, c), for each column
*
*   The container render fold reaches a DDatabaseTable through this view;
* store_table is the table's commit(), and load_table its refresh().
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   C++17, below which the header compiles to nothing; it has no knob of its
* own.
*
*
* path:      /inc/djinterp/modules/db/cpp/database_table_render.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.29
*                                                            revised: 2026.12.18
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DETECTION
    ---------
    1.  Database tables
         1.  is_database_table
         2.  is_database_table_v
2.  THE TABULAR TEMPLATE
    --------------------
    1.  The view
         1.  DRelationalTableView
         2.  make_relational_table_view
3.  THE STORE TARGET
    ----------------
    1.  The fold's two directions
         1.  store_table
         2.  load_table
4.  THE FOLD'S BINDING
    ------------------
    1.  table_traits
*/

#ifndef DJINTERP_DB_DATABASE_TABLE_RENDER_HPP
#define DJINTERP_DB_DATABASE_TABLE_RENDER_HPP 1

// djinterp
#include "../../../env/env.h"  // D_ENV_LANG_IS_CPP17_OR_HIGHER: the floor

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>      // std::size_t
#include <memory>       // std::addressof
#include <string>       // std::string
#include <type_traits>  // std::true_type, std::false_type,
                        // std::remove_reference_t, std::remove_cv_t,
                        // std::is_const_v, std::is_convertible_v,
                        // std::enable_if_t
#include <utility>      // std::declval
#include <vector>       // std::vector
// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root
#include "./database.hpp"             // DFieldType, DResult,
                                      // store_table, load_table
#include "./database_table.hpp"       // DDatabaseTable, DTableSchema,
                                      // DColumnInfo


NS_DJINTERP
NS_DB


//==============================================================================
// 1.  DETECTION
//==============================================================================

NS_INTERNAL

    // database_table_base_test - std::true_type for a pointer to any
    // DDatabaseTable<Connection, ValueType, Config>, a vendor's table
    // converting to its base; std::false_type for anything else
    template<typename Connection,
             typename ValueType,
             typename Config>
    std::true_type database_table_base_test(
        const DDatabaseTable<Connection, ValueType, Config>*
    );

    std::false_type database_table_base_test(
        ...
    );

    template<typename Type>
    using is_database_table_impl =
        decltype(database_table_base_test(
            std::declval<std::remove_reference_t<Type>*>()));

NS_END  // internal

// 1.1    Database tables
//------------------------------------------------------------------------------
// 1.1.1
// is_database_table
//   trait: whether Type, its references and qualifiers aside, is a
// DDatabaseTable, or derives from one publicly - every vendor's table,
// DMysqlCommonTable among them, with no trait of its own.
template<typename Type>
struct is_database_table
    : internal::is_database_table_impl<Type>
{};

// 1.1.2
// is_database_table_v
//   constant: is_database_table<Type>::value.
template<typename Type>
inline constexpr bool is_database_table_v = is_database_table<Type>::value;


//==============================================================================
// 2.  THE TABULAR TEMPLATE
//==============================================================================

// 2.1    The view
//------------------------------------------------------------------------------
// 2.1.1
// DRelationalTableView
//   class template: a DDatabaseTable, or a vendor's, seen as the tabular
// template, Theta. It owns nothing and copies nothing: each member reads the
// table it views, which must outlive it, as the table now is. Theta's nodes
// are:
//     table        table_name(), and the extent, rows() by cols()
//     row          a row's index, from 0 to rows()
//     cell         cell(row, col), the value the cache holds
//     key          the primary key, as the table's commit() takes it:
//                  primary_key_columns(), or, where it names none, the
//                  columns marked is_primary_key
//     foreign-ref  foreign_ref_of(col), the reference the column notes
// Each member fails as the table's own does.
//
// Usage:
//     DSqliteTable<> scores(db, "scores");
//
//     scores.refresh();
//
//     const DRelationalTableView<DSqliteTable<>> seen =
//         make_relational_table_view(scores);
//
//     for (std::size_t r = 0; r < seen.rows(); ++r)
//     {
//         ...                         // seen.cell(r, c), for each column
//     }
template<typename Table>
class DRelationalTableView
{
    static_assert(is_database_table_v<Table>,
                  "DRelationalTableView views a DDatabaseTable, or a table "
                  "deriving from one; a document, key-value or wide-column "
                  "store is not a relational table");

public:
    using table_type  = Table;
    using size_type   = std::size_t;
    using value_type  = typename Table::value_type;
    using schema_type = DTableSchema;
    using column_type = DColumnInfo;

    // DForeignRef - a foreign-ref node: the table and column a column
    // refers to, engaged only where it refers to one
    struct DForeignRef
    {
        bool        m_engaged = false;
        std::string m_target_table;
        std::string m_target_column;
    };

    // old name, until 0.9.0-rc.1
    using foreign_ref = DForeignRef;

    explicit DRelationalTableView(
        const Table& _table
    ) noexcept
        : m_table(std::addressof(_table))
    {}

    // table_name - the table node's name, without its schema
    const std::string& table_name() const noexcept
    {
        return m_table->get_schema().m_table_name;
    }

    // rows, cols - the extent: the rows the cache holds, and the columns
    // the schema describes
    size_type rows() const noexcept
    {
        return m_table->rows();
    }

    size_type cols() const noexcept
    {
        return m_table->cols();
    }

    // cell - a cell node, unchecked, as the table's const cell(): the value
    // the cache holds, read from the database (a value of the column's type,
    // or NULL) or set by the program (what it was set to, which the database
    // converts or refuses when it is committed)
    const value_type& cell(
        size_type _row,
        size_type _col
    ) const
    {
        return m_table->cell(_row, _col);
    }

    // column_name, column_field_type - a column's name, and its type as
    // DFieldType names it; the vendor's layer spells the type for its
    // database (each connection's sql_type_name names it), so the view
    // speaks no vendor's dialect
    const std::string& column_name(
        size_type _col
    ) const
    {
        return m_table->get_schema().m_columns[_col].m_name;
    }

    DFieldType column_field_type(
        size_type _col
    ) const
    {
        return m_table->get_schema().m_columns[_col].m_type;
    }

    /**
     * @brief Says whether a column is one of the primary key's, as the
     *        table's commit() takes the key.
     *
     * @note A relational table is blind to the order of its rows; a fold
     *       that must give them back in order adds a column that numbers
     *       them, before rendering.
     *
     * @param[in] _col  the column's index, which must be one of the table's.
     * @return whether the key holds it.
     */
    bool is_primary_key_column(
        size_type _col
    ) const
    {
        const schema_type& schema = m_table->get_schema();

        // the column marked, where the key names no column
        if (schema.m_primary_key_columns.empty())
        {
            return schema.m_columns[_col].m_is_primary_key;
        }

        // otherwise among those it names
        for (const std::string& name : schema.m_primary_key_columns)
        {
            if (name == schema.m_columns[_col].m_name)
            {
                return true;
            }
        }

        return false;
    }

    // primary_key_columns - the key's columns by name, in the key's order;
    // fails as the table's key_columns(), D_DB_MISMATCH for a key that names
    // a column the table lacks
    D_NODISCARD DResult<std::vector<std::string>> primary_key_columns() const
    {
        DResult<std::vector<size_type>> keys = m_table->key_columns();
        std::vector<std::string>        names;

        if (!keys)
        {
            return internal::fail(std::move(keys.error()));
        }

        for (const size_type column : *keys)
        {
            names.push_back(m_table->get_schema().m_columns[column].m_name);
        }

        return names;
    }

    // has_primary_key - whether the table has a key, which makes its
    // commit() differential, rather than the replacing of the rows read
    bool has_primary_key() const noexcept
    {
        const schema_type& schema = m_table->get_schema();

        if (!schema.m_primary_key_columns.empty())
        {
            return true;
        }

        for (const column_type& column : schema.m_columns)
        {
            if (column.m_is_primary_key)
            {
                return true;
            }
        }

        return false;
    }

    // foreign_ref_of - a column's foreign-ref node, from the reference its
    // DColumnInfo notes (a program's note, which fetch_schema() leaves as
    // it was)
    DForeignRef foreign_ref_of(
        size_type _col
    ) const
    {
        const column_type& column = m_table->get_schema().m_columns[_col];
        DForeignRef        reference;

        if (column.m_foreign_table.has_value())
        {
            reference.m_engaged       = true;
            reference.m_target_table  = column.m_foreign_table.value();
            reference.m_target_column =
                column.m_foreign_column.value_or(std::string());
        }

        return reference;
    }

    // table - the table viewed
    const Table& table() const noexcept
    {
        return *m_table;
    }

private:
    const Table* m_table;
};

// old name, until 0.9.0-rc.1
template<typename Table>
using relational_table_view = DRelationalTableView<Table>;

// 2.1.2
// make_relational_table_view
//   function template: a DRelationalTableView of a table, its type
// deduced.
template<typename Table>
DRelationalTableView<Table> make_relational_table_view(
    const Table& _table
) noexcept
{
    return DRelationalTableView<Table>(_table);
}


//==============================================================================
// 3.  THE STORE TARGET
//==============================================================================
// The definitions of database.hpp's declarations. For a DDatabaseTable the
// store is the database its connection reaches, and the connection given
// must be the table's own: a table bound to another is refused, with
// D_DB_INVALID_ARGUMENT, before anything is read or written, and one bound
// to none is refused as its own members refuse it.

NS_INTERNAL

    // refuse_other_store - a query failure, D_DB_INVALID_ARGUMENT, for a
    // table bound to a connection other than the one given; a connection of
    // a kind the table cannot bind to does not compile
    template<typename Connection,
             typename Table>
    DResult<void> refuse_other_store(
        const Connection& _connection,
        const Table&      _table,
        const char*       _caller
    )
    {
        using bound_type = typename Table::connection_type;

        static_assert(std::is_convertible_v<const Connection*,
                                            const bound_type*>,
                      "the connection is not of the kind the table binds to");

        const bound_type* store = std::addressof(_connection);

        if ( (_table.get_connection() != nullptr) &&
             (_table.get_connection() != store) )
        {
            return fail(DFailureKind::query,
                        D_DB_INVALID_ARGUMENT,
                        std::string(_caller) + ": the table is bound to "
                        "another connection");
        }

        return DResult<void>();
    }

NS_END  // internal

// 3.1    The fold's two directions
//------------------------------------------------------------------------------
// 3.1.1
// store_table
//   function template: renders a table-shaped container into the store
// behind a connection, through Theta. A DDatabaseTable, bound to that
// connection, is committed: its commit(), the vendor's own where it has one
// (DPostgresTable's COPY among them), writes its changes as one unit. It is
// taken by a forwarding reference, and refused at compile time when const:
// a commit changes the table, which then compares with what it wrote. Any
// other container needs the container serial layer, and is refused at
// compile time.
//
// Usage:
//     scores.update_cell(0, "points", DValue(42));
//     store_table(db, scores);                   // scores.commit()
template<typename Connection,
         typename RenderableTable>
DResult<void> store_table(
    Connection&       _connection,
    RenderableTable&& _table
)
{
    using table_type = std::remove_reference_t<RenderableTable>;

    if constexpr (is_database_table_v<table_type>)
    {
        static_assert(!std::is_const_v<table_type>,
                      "store_table commits a DDatabaseTable, which changes it: "
                      "pass it non-const");

        DResult<void> ours = internal::refuse_other_store(_connection,
                                                          _table,
                                                          "store_table");

        // the table's own connection, then its commit
        if (!ours)
        {
            return ours;
        }

        return _table.commit();
    }
    else
    {
        static_assert(is_database_table_v<table_type>,
                      "store_table renders a container other than a "
                      "DDatabaseTable through the container serial layer's "
                      "encoder, enc_T, which is not available; give "
                      "store_table a DDatabaseTable bound to the "
                      "connection");

        return DResult<void>();
    }
}

// 3.1.2
// load_table
//   function template: the adjoint direction, a table-shaped container
// filled from the store behind a connection, through Theta. A
// DDatabaseTable, bound to that connection, is refreshed: its refresh()
// reads the rows its query selects, the columns too where it knows none,
// replacing what the cache held. Any other container needs the container
// serial layer, and is refused at compile time.
template<typename Connection,
         typename RenderableTable>
DResult<void> load_table(
    Connection&      _connection,
    RenderableTable& _table
)
{
    if constexpr (is_database_table_v<RenderableTable>)
    {
        static_assert(!std::is_const_v<RenderableTable>,
                      "load_table refreshes a DDatabaseTable, which changes "
                      "it: pass it non-const");

        DResult<void> ours = internal::refuse_other_store(_connection,
                                                          _table,
                                                          "load_table");

        // the table's own connection, then its refresh
        if (!ours)
        {
            return ours;
        }

        return _table.refresh();
    }
    else
    {
        static_assert(is_database_table_v<RenderableTable>,
                      "load_table fills a container other than a "
                      "DDatabaseTable through the container serial layer's "
                      "decoder, the adjoint of enc_T, which is not "
                      "available; give load_table a DDatabaseTable bound to "
                      "the connection");

        return DResult<void>();
    }
}


//==============================================================================
// 4.  THE FOLD'S BINDING
//==============================================================================
// The container render fold chooses the tabular encoder through the
// customization point table_traits<Type>, which the container serial layer
// declares (core/container/serial/table_render.hpp, for one). Its primary
// template, and the fold's entry point, are that layer's to spell, so the
// specialization that binds a DDatabaseTable to DRelationalTableView is
// compiled only when the layer announces itself, defining
// DJINTERP_HAVE_CONTAINER_TABLE_RENDER; until then this header stands on
// its own.

#if defined(DJINTERP_HAVE_CONTAINER_TABLE_RENDER)

// 4.1
// table_traits
//   struct template: a DDatabaseTable's binding to the fold - renderable,
// through DRelationalTableView.
template<typename Table>
struct table_traits<Table,
                    std::enable_if_t<is_database_table_v<Table>>>
{
    static constexpr bool is_renderable = true;

    using view_type = DRelationalTableView<Table>;

    // view - the table, seen as the tabular template
    static
    view_type view(
        const Table& _table
    ) noexcept
    {
        return view_type(_table);
    }
};

#endif  // DJINTERP_HAVE_CONTAINER_TABLE_RENDER

NS_END  // db
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER

#endif  // DJINTERP_DB_DATABASE_TABLE_RENDER_HPP
