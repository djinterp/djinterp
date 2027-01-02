/*******************************************************************************
* djinterp [db]                                                  neo4j_table.hpp
*
* The nodes of a Neo4j database that have a label, held in memory as a table:
* read, changed in place, and written back.
*   DNeo4jTable binds one label, of the database a DNeo4jConnection uses, to a
* cache of its nodes: a row is a node, and a column a property, which is null in
* the row of a node that does not have it. refresh() reads the nodes, every one,
* or those a predicate, an order and a page select, and commit() writes back
* what changed: a node the cache no longer holds is deleted, a cell that changed
* is set, one that became null has its property removed, and a row the cache
* never read is created; no other node, and no other property, is touched.
*   commit() writes as one unit, in a transaction of its own; inside one the
* program began, it is part of that one. Neo4j has no savepoints, so a failure
* there leaves the program's transaction failed, to be rolled back. The cache
* takes a commit that went well as done: a program that rolls its transaction
* back afterwards reads the table again.
*   Neo4j names a node with an element id, and may give the id to another node
* once the first is deleted. So a commit finds a node by its id and by the
* properties it was read with, and holds its lock while it looks: where another
* session has changed or deleted a node since, the commit fails, D_DB_NOT_FOUND,
* with nothing written, and refresh() reads what is there now.
*   A label has no columns of its own, so the table's are the properties its
* nodes were read with, and those a program adds. A cell is a DValue: a property
* of a type that has none, a date, a point or a list, reads as text, as value_of
* has it, and is written only where a program changes it, as what it was changed
* to.
*   The table is Neo4j's own, not DDatabaseTable, whose statements are SQL's.
* Its members keep DDatabaseTable's names where they mean the same.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/db/cpp/neo4j/neo4j_table.hpp"
*     using namespace djinterp::db;
*     neo4j::DNeo4jTable<> people(db, "Person");
*     people.set_where("n.born > $year", { { "year", 1800 } });
*     people.set_order("n.name");
*     people.refresh();
*     people.update_cell(0, "name", std::string("Ada Lovelace"));
*     people.insert_row_by_name({ { "name", std::string("Alan") },
*                                 { "born", 1912 } });
*     people.commit();
*
* OPTIONS
* -------
*   set_where, set_order, set_limit and set_offset choose the nodes refresh()
* reads; set_detach, whether a node deleted takes its relationships with it.
*
* CONFIGURATION
* -------------
*   C++17, and the connection's own; the table has no knob of its own.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/modules/db/cpp/neo4j/neo4j_table.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  ROWS
    ----
    1.  The cache's rows
         1.  DNeo4jRow
2.  NEO4J TABLE
    -----------
    1.  The class
         1.  DNeo4jTable
*/

#ifndef DJINTERP_DB_NEO4J_TABLE_HPP
#define DJINTERP_DB_NEO4J_TABLE_HPP 1

// djinterp
#include "../../../../env/env.h"  // D_ENV_LANG_IS_CPP17_OR_HIGHER: the floor

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <algorithm>  // std::find, std::min
#include <cmath>      // std::isnan
#include <cstddef>    // std::size_t, std::ptrdiff_t
#include <deque>      // std::deque
#include <map>        // std::map
#include <optional>   // std::optional, std::nullopt
#include <set>        // std::set
#include <string>     // std::string, std::to_string
#include <utility>    // std::move, std::swap
#include <vector>     // std::vector
// djinterp
#include "../../../../cpp/djinterp.hpp"  // framework root
#include "../db_failure.hpp"             // DFailure, DResult,
                                         // broken_precondition
#include "../database.hpp"               // DValue, DParameterMap, DTransaction
#include "./neo4j.hpp"                   // DNeo4jConnection, value_arg,
                                         // value_of, parameters_of
// re_std
#include "../../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::int64_t


NS_DJINTERP
NS_DB
NS_NEO4J


//==============================================================================
// 1.  ROWS
//==============================================================================

// 1.1    The cache's rows
//------------------------------------------------------------------------------
// 1.1.1
// DNeo4jRow
//   struct: one row of a DNeo4jTable's cache: the element id of the node it was
// read as, "" for one the cache never read, which a commit creates; and its
// cells, one for each of the table's columns.
struct DNeo4jRow
{
    std::string         m_id;
    std::vector<DValue> m_cells;
};


//==============================================================================
// 2.  NEO4J TABLE
//==============================================================================

// 2.1    The class
//------------------------------------------------------------------------------
// 2.1.1
// DNeo4jTable
//   class template: a label's nodes, and a cache of them, as the banner
// describes. It holds a pointer to the connection, which must outlive it, and
// every exchange with the database goes through it. Config is carried for what
// builds on the table (config_type), and read by nothing here.
//   Access is checked: a row or a column past the end breaks a precondition,
// std::out_of_range where exceptions are on, the program ended where they are
// off (db_failure.hpp). Every member that reaches the database returns its
// failure as the connection's operations do, a connection failure when the
// table has no open connection. Not copyable; movable, the table moved from
// bound to no connection and holding nothing.
//
// Usage:
//     DNeo4jTable<> people(db, "Person");
//
//     if (DResult<void> read = people.refresh(); !read)
//     {
//         // read.error().m_kind, .m_code, .m_message
//     }
//     people.remove_row(3);
//     people.update_cell(0, "email", DValue());   // the property removed
//     people.commit();                            // both, or neither
template<typename Config = void>
class DNeo4jTable
{
public:
    using self_type       = DNeo4jTable<Config>;
    using config_type     = Config;
    using connection_type = DNeo4jConnection;
    using value_type      = DValue;
    using row_type        = DNeo4jRow;
    using size_type       = std::size_t;
    using storage_type    = std::vector<DNeo4jRow>;
    using const_iterator  = typename storage_type::const_iterator;

    // construction - bound to no connection; or to a connection and a label.
    // Nothing is read: refresh() reads the nodes
    DNeo4jTable()
        : m_connection(nullptr),
          m_detach(false),
          m_dirty(false),
          m_stale(true)
    {}

    DNeo4jTable(
        DNeo4jConnection& _connection,
        std::string       _label
    )
        : m_connection(&_connection),
          m_label(std::move(_label)),
          m_detach(false),
          m_dirty(false),
          m_stale(true)
    {}

    ~DNeo4jTable() = default;

    DNeo4jTable(
        const DNeo4jTable& _other
    ) = delete;

    DNeo4jTable& operator=(
        const DNeo4jTable& _other
    ) = delete;

    DNeo4jTable(
        DNeo4jTable&& _other
    ) noexcept
        : DNeo4jTable()
    {
        swap(_other);
    }

    DNeo4jTable& operator=(
        DNeo4jTable&& _other
    ) noexcept
    {
        // the other left as a table made new
        if (this != &_other)
        {
            DNeo4jTable taken(std::move(_other));

            swap(taken);
        }

        return *this;
    }

    // swap - the two tables trade all they hold
    void swap(
        DNeo4jTable& _other
    ) noexcept
    {
        std::swap(m_connection,
                  _other.m_connection);
        m_label.swap(_other.m_label);
        m_where.swap(_other.m_where);
        m_parameters.swap(_other.m_parameters);
        m_order.swap(_other.m_order);
        std::swap(m_limit,
                  _other.m_limit);
        std::swap(m_offset,
                  _other.m_offset);
        std::swap(m_detach,
                  _other.m_detach);
        std::swap(m_dirty,
                  _other.m_dirty);
        std::swap(m_stale,
                  _other.m_stale);
        m_columns.swap(_other.m_columns);
        m_rows.swap(_other.m_rows);
        m_read.swap(_other.m_read);

        return;
    }

    // capacity - the rows the cache holds, size() and rows() both, and the
    // columns
    D_NODISCARD size_type size() const noexcept
    {
        return m_rows.size();
    }

    D_NODISCARD size_type rows() const noexcept
    {
        return m_rows.size();
    }

    D_NODISCARD size_type cols() const noexcept
    {
        return m_columns.size();
    }

    D_NODISCARD bool empty() const noexcept
    {
        return m_rows.empty();
    }

    // access - a row, by its place; the element id of the node it was read as,
    // "" for a new one; a copy of its cells; and a cell, by its row and its
    // column's place or name
    D_NODISCARD const DNeo4jRow& at(
        size_type _row
    ) const
    {
        m_check_row(_row,
                    "at");

        return m_rows[_row];
    }

    D_NODISCARD const DNeo4jRow& operator[](
        size_type _row
    ) const
    {
        return at(_row);
    }

    D_NODISCARD const std::string& id(
        size_type _row
    ) const
    {
        return at(_row).m_id;
    }

    D_NODISCARD std::vector<DValue> get_row(
        size_type _row
    ) const
    {
        return at(_row).m_cells;
    }

    D_NODISCARD const DValue& cell(
        size_type _row,
        size_type _column
    ) const
    {
        m_check_column(_column,
                       "cell");

        return at(_row).m_cells[_column];
    }

    D_NODISCARD const DValue& cell_by_name(
        size_type          _row,
        const std::string& _column
    ) const
    {
        return at(_row).m_cells[m_resolve(_column,
                                          "cell_by_name")];
    }

    // iteration - over the rows, which change through the members below alone
    D_NODISCARD const_iterator begin() const noexcept
    {
        return m_rows.cbegin();
    }

    D_NODISCARD const_iterator end() const noexcept
    {
        return m_rows.cend();
    }

    // columns - a column's name, by its place; its place, by its name, or
    // nothing where there is none; and every name, in their order
    D_NODISCARD const std::string& column_name(
        size_type _column
    ) const
    {
        m_check_column(_column,
                       "column_name");

        return m_columns[_column];
    }

    D_NODISCARD std::optional<size_type> column_index(
        const std::string& _name
    ) const
    {
        const auto found = std::find(m_columns.begin(),
                                     m_columns.end(),
                                     _name);

        if (found == m_columns.end())
        {
            return std::nullopt;
        }

        return static_cast<size_type>(found - m_columns.begin());
    }

    D_NODISCARD const std::vector<std::string>& column_names() const noexcept
    {
        return m_columns;
    }

    /**
     * @brief Adds a column, null in every row.
     *
     * @note Nothing is written for it: Neo4j has no null property.
     *
     * @param[in] _name  the property's name.
     * @return its place: that of the column already there under the name, where
     *         one is.
     */
    size_type add_column(
        std::string _name
    )
    {
        const std::optional<size_type> there = column_index(_name);

        if (there.has_value())
        {
            return *there;
        }

        m_columns.push_back(std::move(_name));

        for (DNeo4jRow& row : m_rows)
        {
            row.m_cells.resize(m_columns.size());
        }

        return (m_columns.size() - 1u);
    }

    // remove_column - a column taken out, by its place or its name; a commit
    // then removes the property from each node that was read with it, and from
    // no other
    void remove_column(
        size_type _column
    )
    {
        m_check_column(_column,
                       "remove_column");

        const std::ptrdiff_t place = static_cast<std::ptrdiff_t>(_column);

        for (DNeo4jRow& row : m_rows)
        {
            row.m_cells.erase(row.m_cells.begin() + place);
        }

        m_columns.erase(m_columns.begin() + place);
        m_dirty = true;

        return;
    }

    void remove_column(
        const std::string& _column
    )
    {
        remove_column(m_resolve(_column,
                                "remove_column"));

        return;
    }

    // changing the cache - a cell given a value, null being none; a row added,
    // its place returned, its cells in the columns' order, those not given
    // null, or by the columns' names, a column added for a name there is none
    // for; one removed, whose node a commit then deletes; and every one
    // removed. Nothing reaches the database before commit()
    void update_cell(
        size_type _row,
        size_type _column,
        DValue    _value
    )
    {
        m_check_row(_row,
                    "update_cell");
        m_check_column(_column,
                       "update_cell");
        m_rows[_row].m_cells[_column] = std::move(_value);
        m_dirty                       = true;

        return;
    }

    void update_cell(
        size_type          _row,
        const std::string& _column,
        DValue             _value
    )
    {
        update_cell(_row,
                    m_resolve(_column,
                              "update_cell"),
                    std::move(_value));

        return;
    }

    size_type insert_row(
        std::vector<DValue> _cells = std::vector<DValue>()
    )
    {
        // no more cells than there are columns to hold them
        if (_cells.size() > m_columns.size())
        {
            m_check_column(_cells.size() - 1u,
                           "insert_row");
        }

        _cells.resize(m_columns.size());
        m_rows.push_back({ std::string(), std::move(_cells) });
        m_dirty = true;

        return (m_rows.size() - 1u);
    }

    size_type insert_row_by_name(
        const DParameterMap& _properties
    )
    {
        std::vector<size_type> places;

        places.reserve(_properties.size());

        for (const auto& property : _properties)
        {
            places.push_back(add_column(property.first));
        }

        const size_type      row   = insert_row();
        std::vector<DValue>& cells = m_rows[row].m_cells;
        size_type            next  = 0u;

        for (const auto& property : _properties)
        {
            cells[places[next]] = property.second;
            ++next;
        }

        return row;
    }

    void remove_row(
        size_type _row
    )
    {
        m_check_row(_row,
                    "remove_row");
        m_rows.erase(m_rows.begin() + static_cast<std::ptrdiff_t>(_row));
        m_dirty = true;

        return;
    }

    void clear() noexcept
    {
        m_dirty = ( (m_dirty) ||
                    (!m_rows.empty()) );
        m_rows.clear();

        return;
    }

    // the connection - nullptr for none; binding another forgets what was read:
    // the rows are then new, for the new connection's database
    D_NODISCARD DNeo4jConnection* get_connection() const noexcept
    {
        return m_connection;
    }

    void set_connection(
        DNeo4jConnection* _connection
    )
    {
        m_connection = _connection;
        m_forget_read();

        return;
    }

    D_NODISCARD bool is_connected() const noexcept
    {
        return ( (m_connection) &&
                 (m_connection->is_connected()) );
    }

    // the label - setting another forgets what was read, as set_connection does
    D_NODISCARD const std::string& table_name() const noexcept
    {
        return m_label;
    }

    void set_table_name(
        std::string _label
    )
    {
        m_label = std::move(_label);
        m_forget_read();

        return;
    }

    /**
     * @brief Sets which nodes refresh() reads, and row_count_remote() counts.
     *
     * @note The predicate is Cypher, sent as it is: a value of a user's goes
     *       into a parameter, not into the text.
     *
     * @param[in] _where       a Cypher predicate of the node `n`, `n.born >
     *                         $year`; "" for every node of the label.
     * @param[in] _parameters  the predicate's parameters, by name.
     */
    void set_where(
        std::string   _where,
        DParameterMap _parameters = DParameterMap()
    )
    {
        m_where      = std::move(_where);
        m_parameters = std::move(_parameters);
        m_stale      = true;

        return;
    }

    D_NODISCARD const std::string& get_where() const noexcept
    {
        return m_where;
    }

    // the order - what comes after ORDER BY, "n.name, n.born DESC", "" for none
    void set_order(
        std::string _order
    )
    {
        m_order = std::move(_order);
        m_stale = true;

        return;
    }

    D_NODISCARD const std::string& get_order() const noexcept
    {
        return m_order;
    }

    // the page - how many nodes refresh() reads at most, and how many of the
    // order's first it passes over
    void set_limit(
        std::optional<size_type> _limit
    )
    {
        m_limit = _limit;
        m_stale = true;

        return;
    }

    D_NODISCARD std::optional<size_type> get_limit() const noexcept
    {
        return m_limit;
    }

    void set_offset(
        std::optional<size_type> _offset
    )
    {
        m_offset = _offset;
        m_stale  = true;

        return;
    }

    D_NODISCARD std::optional<size_type> get_offset() const noexcept
    {
        return m_offset;
    }

    // detach - whether a node the table deletes takes its relationships with
    // it; false until set, and the server then refuses to delete a node that
    // has any
    void set_detach(
        bool _detach
    ) noexcept
    {
        m_detach = _detach;

        return;
    }

    D_NODISCARD bool is_detaching() const noexcept
    {
        return m_detach;
    }

    // state - whether the cache was changed since it was read or written; and
    // whether it may be behind its query: never read, or its query changed
    // since
    D_NODISCARD bool is_dirty() const noexcept
    {
        return m_dirty;
    }

    D_NODISCARD bool is_stale() const noexcept
    {
        return m_stale;
    }

    /**
     * @brief Adds a column for each property the label's nodes have, in the
     *        order of their names.
     *
     * @note It reads every node of the label. refresh() alone adds the
     *       properties of those it reads.
     *
     * @return nothing; or the failure of DNeo4jConnection::list_properties.
     */
    D_NODISCARD DResult<void> fetch_schema()
    {
        DResult<void> ready = m_ready("fetch_schema");

        if (!ready)
        {
            return ready;
        }

        DResult<std::vector<std::string>> names =
            m_connection->list_properties(m_label);

        // the names, once they are read
        if (!names)
        {
            return internal::fail(std::move(names.error()));
        }

        for (std::string& name : *names)
        {
            (void)add_column(std::move(name));
        }

        return DResult<void>();
    }

    /**
     * @brief Reads the nodes the query selects into the cache, in place of what
     *        it held.
     *
     * @return nothing; a connection failure when the table has no open
     *         connection; a query failure, with the server's code, for a
     *         predicate or an order it refuses.
     * @post On success the cache holds the nodes, a column for each property
     *       they have after the columns it had, and is neither dirty nor stale.
     *       On failure it is as it was.
     */
    D_NODISCARD DResult<void> refresh()
    {
        DResult<void> ready = m_ready("refresh");

        if (!ready)
        {
            return ready;
        }

        std::vector<DWritten> read;
        const std::string     cypher = m_select();

        ready = m_connection->run_layer(
                    "refresh",
                    [this, &cypher, &read](
                face::DNeo4j& _db
                    )
                    {
                        return m_run(_db,
                                     cypher,
                                     parameters_of(m_parameters),
                                     2u,
                                     read);
                    });

        if (!ready)
        {
            return ready;
        }

        m_rows.clear();
        m_read.clear();
        m_add_columns(read);

        for (DWritten& node : read)
        {
            m_rows.push_back({ node.m_id, m_cells_of(node.m_properties) });
            m_read[node.m_id] = std::move(node.m_properties);
        }

        m_dirty = false;
        m_stale = false;

        return DResult<void>();
    }

    /**
     * @brief Writes the cache's changes, as the banner describes: the nodes
     *        deleted, those changed, then the new ones.
     *
     * @return nothing; a connection failure when the table has no open
     *         connection; a query failure, D_DB_NOT_FOUND, where a node to be
     *         written is not as it was read; the server's code for a write it
     *         refused, a constraint's or, without set_detach(true), a delete's;
     *         or a transaction failure where the unit cannot begin or end.
     * @post On success the cache holds what the database does for each row
     *       written, with a new node's id, and is not dirty. On failure nothing
     *       is written, but for what the program's own transaction still has to
     *       roll back, and the cache is as it was.
     */
    D_NODISCARD DResult<void> commit()
    {
        DResult<void> ready = m_ready("commit");

        if (!ready)
        {
            return ready;
        }

        DWork deleted;
        DWork changed;
        DWork created;

        m_plan(deleted,
               changed,
               created);

        // nothing to write
        if ( (deleted.m_items.empty())  &&
             (changed.m_items.empty())  &&
             (created.m_items.empty()) )
        {
            m_dirty = false;

            return DResult<void>();
        }

        std::vector<DWritten> written;

        ready = m_in_unit([this, &deleted, &changed, &created, &written]()
                          {
                              DResult<void> done = m_write(m_delete_text(),
                                                           deleted,
                                                           nullptr);

                              done = (done) ? m_write(m_change_text(),
                                                      changed,
                                                      &written)
                                            : std::move(done);

                              return (done) ? m_write(m_create_text(),
                                                      created,
                                                      &written)
                                            : std::move(done);
                          });

        if (!ready)
        {
            return ready;
        }

        m_settle(deleted,
                 written);

        return DResult<void>();
    }

    // asking the database - whether a node has the label; and how many nodes
    // the predicate selects, the page aside
    D_NODISCARD DResult<bool> exists() const
    {
        DResult<void> ready = m_ready("exists");

        if (!ready)
        {
            return internal::fail(std::move(ready.error()));
        }

        return m_connection->has_label(m_label);
    }

    D_NODISCARD DResult<re_std::int64_t> row_count_remote() const
    {
        DResult<void> ready = m_ready("row_count_remote");

        if (!ready)
        {
            return internal::fail(std::move(ready.error()));
        }

        DResult<DBufferedResultSet> counted =
            m_connection->execute_query("MATCH " + m_pattern() +
                                            m_predicate() + "RETURN count(n)",
                                        m_parameters);

        // the count, once there is one
        if (!counted)
        {
            return internal::fail(std::move(counted.error()));
        }

        (void)counted->next();

        const DResult<std::optional<re_std::int64_t>> count =
            counted->get_long(static_cast<size_type>(0));

        return (count) ? DResult<re_std::int64_t>(count->value_or(0))
                       : internal::fail(count.error());
    }

    // the label itself - every node with it given another in its place, the
    // table's from then on, its constraints and indexes left on the old one;
    // and every node with it deleted, the cache emptied: in one unit, or, with
    // set_detach(true), as DNeo4jConnection::delete_nodes deletes them
    D_NODISCARD DResult<void> rename_table(
        const std::string& _new_label
    )
    {
        DResult<void> ready = m_ready("rename_table");

        ready = (ready) ? internal::refuse_nul(_new_label,
                                               "DNeo4jTable::rename_table",
                                               "the new label")
                        : std::move(ready);

        if (!ready)
        {
            return ready;
        }

        const std::string renamed = face::DNeo4j::quote_identifier(_new_label);
        DResult<re_std::int64_t> done = m_connection->execute_update(
            "MATCH " + m_pattern() + " SET n:" + renamed + " REMOVE n:" +
            face::DNeo4j::quote_identifier(m_label));

        if (!done)
        {
            return internal::fail(std::move(done.error()));
        }

        m_label = _new_label;

        return DResult<void>();
    }

    D_NODISCARD DResult<void> truncate_table()
    {
        DResult<void> ready = m_ready("truncate_table");

        if (!ready)
        {
            return ready;
        }

        // with their relationships, the layer deletes them some thousands at a
        // time, however many there are; without, together
        DResult<re_std::int64_t> done =
            (m_detach) ? m_connection->delete_nodes(m_label)
                       : m_connection->execute_update("MATCH " + m_pattern() +
                                                      m_delete());

        if (!done)
        {
            return internal::fail(std::move(done.error()));
        }

        m_rows.clear();
        m_read.clear();
        m_dirty = false;

        return DResult<void>();
    }

    /**
     * @brief Drops the label's constraints and indexes, then deletes every node
     *        with it, as truncate_table does.
     *
     * @note It is not one unit: what a failure comes after is done.
     *
     * @return nothing; a connection failure when the table has no open
     *         connection; a transaction failure, D_DB_UNSUPPORTED, inside a
     *         transaction, which Neo4j lets change its schema or its data, not
     *         both; or the failure of what was refused.
     */
    D_NODISCARD DResult<void> drop_table()
    {
        DResult<void> ready = m_ready("drop_table");

        if (!ready)
        {
            return ready;
        }

        if (m_connection->in_transaction())
        {
            return internal::fail(DFailureKind::transaction,
                                  D_DB_UNSUPPORTED,
                                  "DNeo4jTable::drop_table: a transaction "
                                  "cannot change both the schema and the "
                                  "data");
        }

        DResult<std::vector<std::string>> names =
            m_connection->list_constraints(m_label);

        // an index that a constraint made goes with it
        for (std::size_t i = 0u;
             ( (names) &&
               (i < names->size()) );
             ++i)
        {
            ready = m_connection->drop_constraint((*names)[i]);

            if (!ready)
            {
                return ready;
            }
        }

        names = (names) ? m_connection->list_indexes(m_label)
                        : std::move(names);

        for (std::size_t i = 0u;
             ( (names) &&
               (i < names->size()) );
             ++i)
        {
            ready = m_connection->drop_index((*names)[i]);

            if (!ready)
            {
                return ready;
            }
        }

        // the names, both times
        if (!names)
        {
            return internal::fail(std::move(names.error()));
        }

        return truncate_table();
    }

private:
    // DWritten
    //   struct: a node as the database holds it: the row it is, where a commit
    // wrote it, its element id, and its properties, a map.
    struct DWritten
    {
        size_type         m_row = 0u;
        std::string       m_id;
        face::DNeo4jValue m_properties;
    };

    // DWork
    //   struct: what one of a commit's statements writes: for each row a map of
    // what the statement asks of it, and the entries those maps are made of,
    // which borrow the cache's texts.
    struct DWork
    {
        std::deque<std::vector<struct ::dj_neo4j_entry>> m_entries;
        std::vector<struct ::dj_neo4j_value>             m_items;
        std::vector<std::string>                         m_ids;
    };

    // batch_rows - how many rows one statement writes at most
    static constexpr size_type batch_rows = 1000u;

    // m_ready - a connection failure unless the table is bound to an open
    // connection; a query failure for a text of the table's with a NUL in it,
    // which the layer would end it at
    DResult<void> m_ready(
        const char* _operation
    ) const
    {
        const std::string named = std::string("DNeo4jTable::") + _operation;

        if (!is_connected())
        {
            return internal::fail(DFailureKind::connection,
                                  0,
                                  named + ": no open connection");
        }

        DResult<void> clean = internal::refuse_nul(m_label,
                                                   named.c_str(),
                                                   "the label");

        clean = (clean) ? internal::refuse_nul(m_where,
                                               named.c_str(),
                                               "the predicate")
                        : std::move(clean);
        clean = (clean) ? internal::refuse_nul(m_order,
                                               named.c_str(),
                                               "the order")
                        : std::move(clean);

        for (std::size_t i = 0u;
             ( (clean) &&
               (i < m_columns.size()) );
             ++i)
        {
            clean = internal::refuse_nul(m_columns[i],
                                         named.c_str(),
                                         "a property's name");
        }

        return clean;
    }

    // m_check_row, m_check_column, m_resolve - a row or a column that is not
    // there breaks a precondition, std::out_of_range; m_resolve returns the
    // place of one named
    void m_check_row(
        size_type   _row,
        const char* _operation
    ) const
    {
        if (_row >= m_rows.size())
        {
            internal::broken_precondition(
                DPrecondition::out_of_range,
                std::string("DNeo4jTable::") + _operation + ": no row " +
                    std::to_string(_row));
        }

        return;
    }

    void m_check_column(
        size_type   _column,
        const char* _operation
    ) const
    {
        if (_column >= m_columns.size())
        {
            internal::broken_precondition(
                DPrecondition::out_of_range,
                std::string("DNeo4jTable::") + _operation + ": no column " +
                    std::to_string(_column));
        }

        return;
    }

    size_type m_resolve(
        const std::string& _column,
        const char*        _operation
    ) const
    {
        const std::optional<size_type> place = column_index(_column);

        if (!place.has_value())
        {
            internal::broken_precondition(
                DPrecondition::out_of_range,
                std::string("DNeo4jTable::") + _operation + ": no column '" +
                    _column + "'");
        }

        return *place;
    }

    // the statements - the node, as a pattern; the predicate; what deletes a
    // node; refresh()'s; and commit()'s three. A line ends each clause of the
    // program's, which a comment may end
    std::string m_pattern() const
    {
        return "(n:" + face::DNeo4j::quote_identifier(m_label) + ")";
    }

    std::string m_predicate() const
    {
        return (m_where.empty()) ? std::string(" ")
                                 : " WHERE " + m_where + "\n";
    }

    std::string m_delete() const
    {
        return (m_detach) ? " DETACH DELETE n"
                          : " DELETE n";
    }

    std::string m_select() const
    {
        std::string cypher = "MATCH " + m_pattern() + m_predicate() +
                             "RETURN elementId(n), properties(n)";

        if (!m_order.empty())
        {
            cypher += " ORDER BY " + m_order + "\n";
        }

        if (m_offset.has_value())
        {
            cypher += " SKIP " + std::to_string(*m_offset);
        }

        if (m_limit.has_value())
        {
            cypher += " LIMIT " + std::to_string(*m_limit);
        }

        return cypher;
    }

    // m_find_text - each row's node, found as it was read: by its id, then,
    // under its lock, which setting nothing takes, by its properties
    std::string m_find_text() const
    {
        return "UNWIND $rows AS row MATCH " + m_pattern() +
               " WHERE elementId(n) = row.id SET n += {} WITH n, row"
               " WHERE size(keys(n)) = row.size AND"
               " all(k IN keys(row.was) WHERE n[k] = row.was[k])";
    }

    std::string m_delete_text() const
    {
        return m_find_text() + m_delete() + " RETURN row.id";
    }

    std::string m_change_text() const
    {
        return m_find_text() +
               " SET n += row.set RETURN elementId(n), properties(n), row.i";
    }

    std::string m_create_text() const
    {
        return "UNWIND $rows AS row CREATE " + m_pattern() +
               " SET n = row.set RETURN elementId(n), properties(n), row.i";
    }

    /**
     * @brief Runs a statement, and keeps the nodes it returns.
     *
     * @param[in]     _db          the handle.
     * @param[in]     _cypher      the statement, which returns a node's id, and
     *                             may return its properties and its row.
     * @param[in]     _parameters  its parameters.
     * @param[in]     _columns     how many of the three it returns.
     * @param[in,out] _nodes       receives the nodes, after those there.
     * @return 0; the layer's result; or m_take's.
     */
    int m_run(
        face::DNeo4j&                    _db,
        const std::string&               _cypher,
        const face::DNeo4jParametersArg& _parameters,
        std::size_t                      _columns,
        std::vector<DWritten>&           _nodes
    ) const
    {
        face::DNeo4jCursor             cursor;
        const struct ::dj_neo4j_value* record = nullptr;
        int                            result = _db.query_cursor(cursor,
                                                                 _cypher,
                                                                 _parameters);

        result = (result == 0) ? cursor.next(record)
                               : result;

        while ( (result == 0) &&
                (record) )
        {
            DWritten node;

            result = (cursor.column_count() == _columns)
                         ? m_take(record,
                                  _columns,
                                  node)
                         : D_DB_MISMATCH;
            _nodes.push_back(std::move(node));
            result = (result == 0) ? cursor.next(record)
                                   : result;
        }

        return result;
    }

    /**
     * @brief Reads a record as a node. What it holds is the server's to say, so
     *        each part is held to what was asked for.
     *
     * @param[in]  _record   the record: an id; properties, where there are two
     *                       columns or more; and a row, where there are three.
     * @param[in]  _columns  how many there are.
     * @param[out] _node     receives the node.
     * @return 0; D_DB_MISMATCH for a record that is something else, or whose
     *         row is none of the cache's; or D_NEO4J_LAYER_NO_MEMORY.
     */
    int m_take(
        const struct ::dj_neo4j_value* _record,
        std::size_t                    _columns,
        DWritten&                      _node
    ) const
    {
        re_std::int64_t row    = 0;
        int             result =
            face::DNeo4jValueView(_record[0]).to_text(_node.m_id);

        if ( (result == 0) &&
             (_columns > 1u) )
        {
            result = (_record[1].type == D_NEO4J_TYPE_MAP)
                         ? _node.m_properties.copy(_record[1])
                         : D_DB_MISMATCH;
        }

        if ( (result == 0) &&
             (_columns > 2u) )
        {
            result      = face::DNeo4jValueView(_record[2]).to_int64(row);
            _node.m_row = static_cast<size_type>(row);
            result      = ( (result == 0) &&
                            (_node.m_row >= m_rows.size()) ) ? D_DB_MISMATCH
                                                             : result;
        }

        return ( (result == 0) &&
                 (_node.m_id.empty()) ) ? D_DB_MISMATCH
                                        : result;
    }

    // m_add_columns - a column for each property the nodes have and the table
    // does not, in the order of their names
    void m_add_columns(
        const std::vector<DWritten>& _nodes
    )
    {
        std::set<std::string> names;

        for (const DWritten& node : _nodes)
        {
            const struct ::dj_neo4j_value* const map = node.m_properties.core();

            for (std::size_t i = 0u; i < map->size; ++i)
            {
                names.insert(map->as.entries[i].key);
            }
        }

        for (const std::string& name : names)
        {
            (void)add_column(name);
        }

        return;
    }

    // m_cells_of - a node's properties, as a row's cells
    std::vector<DValue> m_cells_of(
        const face::DNeo4jValue& _properties
    ) const
    {
        std::vector<DValue> cells;

        cells.reserve(m_columns.size());

        for (const std::string& column : m_columns)
        {
            cells.push_back(value_of(_properties.view().find(column)));
        }

        return cells;
    }

    // m_is_same - whether two values are one to Neo4j: an int32 is the INTEGER
    // it is written as, and a NaN itself
    static bool m_is_same(
        const DValue& _a,
        const DValue& _b
    )
    {
        return face::DNeo4jValueView(value_arg(_a)).equal(value_arg(_b));
    }

    // m_is_itself - whether Cypher's `=` finds a value equal to itself, which
    // it does not find a NaN, or a list that holds one
    static bool m_is_itself(
        const struct ::dj_neo4j_value& _value
    ) noexcept
    {
        if (_value.type == D_NEO4J_TYPE_FLOAT)
        {
            return (!std::isnan(_value.as.real));
        }

        if (_value.type != D_NEO4J_TYPE_LIST)
        {
            return true;
        }

        for (std::size_t i = 0u; i < _value.size; ++i)
        {
            if (!m_is_itself(_value.as.items[i]))
            {
                return false;
            }
        }

        return true;
    }

    /**
     * @brief What a statement is told of a node, to find it as it was read: its
     *        id, its properties, and how many there are.
     *
     * @param[in]     _id    the id, which outlives the work.
     * @param[in]     _read  the properties it was read with, which do too.
     * @param[in,out] _work  the work.
     * @return the entries, for a map that says no more, or more.
     */
    static std::vector<struct ::dj_neo4j_entry> m_found_as(
        const std::string&       _id,
        const face::DNeo4jValue& _read,
        DWork&                   _work
    )
    {
        const struct ::dj_neo4j_value* const map = _read.core();
        std::vector<struct ::dj_neo4j_entry> was;

        // what the server's own comparison can hold it to
        for (std::size_t i = 0u; i < map->size; ++i)
        {
            if (m_is_itself(map->as.entries[i].value))
            {
                was.push_back(map->as.entries[i]);
            }
        }

        _work.m_entries.push_back(std::move(was));

        const std::vector<struct ::dj_neo4j_entry>& kept =
            _work.m_entries.back();

        return {
            { "id", face::DNeo4jValueArg(_id) },
            { "size", d_neo4j_value_integer(
                          static_cast<re_std::int64_t>(map->size)) },
            { "was", d_neo4j_value_map(kept.data(),
                                       kept.size()) }
        };
    }

    // m_add - a map of what a statement is told of a row, put with the others
    static void m_add(
        std::vector<struct ::dj_neo4j_entry> _told,
        DWork&                               _work
    )
    {
        _work.m_entries.push_back(std::move(_told));

        const std::vector<struct ::dj_neo4j_entry>& kept =
            _work.m_entries.back();

        _work.m_items.push_back(d_neo4j_value_map(kept.data(),
                                                  kept.size()));

        return;
    }

    // m_changes - what differs between a row and what it was read as: each cell
    // that changed, and a null for each property whose column is gone; for a
    // new row, whose `_read` is nullptr, each cell that is not null
    std::vector<struct ::dj_neo4j_entry> m_changes(
        const DNeo4jRow&         _row,
        const face::DNeo4jValue* _read
    ) const
    {
        std::vector<struct ::dj_neo4j_entry> changes;

        for (std::size_t i = 0u; i < m_columns.size(); ++i)
        {
            const DValue was = (_read)
                                   ? value_of(_read->view().find(m_columns[i]))
                                   : DValue();

            if (!m_is_same(_row.m_cells[i],
                           was))
            {
                changes.push_back({ m_columns[i].c_str(),
                                    value_arg(_row.m_cells[i]) });
            }
        }

        const std::size_t read = (_read) ? _read->core()->size
                                         : 0u;

        for (std::size_t i = 0u; i < read; ++i)
        {
            const char* const name = _read->core()->as.entries[i].key;

            if (!column_index(name).has_value())
            {
                changes.push_back({ name, d_neo4j_value_null() });
            }
        }

        return changes;
    }

    /**
     * @brief Plans a commit: the nodes to delete, those to change, and those to
     *        create.
     *
     * @param[out] _deleted  the nodes read, and no longer held.
     * @param[out] _changed  the rows that differ from what they were read as.
     * @param[out] _created  the rows that were never read.
     */
    void m_plan(
        DWork& _deleted,
        DWork& _changed,
        DWork& _created
    ) const
    {
        std::set<std::string> held;

        for (std::size_t i = 0u; i < m_rows.size(); ++i)
        {
            const DNeo4jRow& row  = m_rows[i];
            const auto       read = m_read.find(row.m_id);
            const bool       is_new = (read == m_read.end());

            std::vector<struct ::dj_neo4j_entry> changes =
                m_changes(row,
                          (is_new) ? nullptr
                                   : &read->second);

            held.insert(row.m_id);

            // a row as it was read
            if ( (!is_new) &&
                 (changes.empty()) )
            {
                continue;
            }

            DWork& work = (is_new) ? _created
                                   : _changed;

            work.m_entries.push_back(std::move(changes));

            const std::vector<struct ::dj_neo4j_entry>& set =
                work.m_entries.back();
            std::vector<struct ::dj_neo4j_entry>        told;

            if (!is_new)
            {
                told = m_found_as(read->first,
                                  read->second,
                                  work);
            }

            told.push_back({ "i", d_neo4j_value_integer(
                                      static_cast<re_std::int64_t>(i)) });
            told.push_back({ "set", d_neo4j_value_map(set.data(),
                                                      set.size()) });
            m_add(std::move(told),
                  work);
        }

        for (const auto& node : m_read)
        {
            if (held.find(node.first) == held.end())
            {
                m_add(m_found_as(node.first,
                                 node.second,
                                 _deleted),
                      _deleted);
                _deleted.m_ids.push_back(node.first);
            }
        }

        return;
    }

    // m_in_unit - what `_write` writes, as one unit: inside the program's
    // transaction, as part of it; else in one of its own, rolled back as the
    // guard goes unless it is committed
    template<typename Write>
    DResult<void> m_in_unit(
        const Write& _write
    )
    {
        if (m_connection->in_transaction())
        {
            return _write();
        }

        DTransaction<DNeo4jConnection> unit(*m_connection);

        // a unit begun, or the failure to begin one
        if (!unit.result())
        {
            return unit.result();
        }

        DResult<void> written = _write();

        return (written) ? unit.commit()
                         : std::move(written);
    }

    /**
     * @brief Runs one of a commit's statements over its rows, a batch at a
     *        time.
     *
     * @param[in]     _cypher   the statement, which returns a record for each
     *                          row it found.
     * @param[in]     _work     the rows.
     * @param[in,out] _written  receives the nodes as they now are; nullptr for
     *                          ones that are gone.
     * @return nothing; the layer's failure; or a query failure, D_DB_NOT_FOUND,
     *         where a row was not found.
     */
    DResult<void> m_write(
        const std::string&     _cypher,
        const DWork&           _work,
        std::vector<DWritten>* _written
    )
    {
        const size_type all = _work.m_items.size();

        for (size_type first = 0u; first < all; first += batch_rows)
        {
            const size_type             count = (std::min)(batch_rows,
                                                           all - first);
            const struct ::dj_neo4j_value rows =
                d_neo4j_value_list(&_work.m_items[first],
                                   count);
            std::vector<DWritten>       found;

            DResult<void> ran = m_connection->run_layer(
                                    "commit",
                                    [this, &_cypher, &rows, &found, _written](
                    face::DNeo4j& _db
                                    )
                                    {
                                        return m_run(_db,
                                                     _cypher,
                                                     { { "rows", rows } },
                                                     (_written) ? 3u
                                                                : 1u,
                                                     found);
                                    });

            if (!ran)
            {
                return ran;
            }

            if (found.size() < count)
            {
                return internal::fail(
                           DFailureKind::query,
                           D_DB_NOT_FOUND,
                           "DNeo4jTable::commit: " +
                               std::to_string(count - found.size()) +
                               " node(s) were changed or deleted since they "
                               "were read");
            }

            for (std::size_t i = 0u;
                 ( (_written) &&
                   (i < found.size()) );
                 ++i)
            {
                _written->push_back(std::move(found[i]));
            }
        }

        return DResult<void>();
    }

    // m_settle - the cache, once it is written: each row as the database has
    // it, and what was deleted forgotten
    void m_settle(
        const DWork&           _deleted,
        std::vector<DWritten>& _written
    )
    {
        for (const std::string& id : _deleted.m_ids)
        {
            m_read.erase(id);
        }

        for (DWritten& node : _written)
        {
            m_rows[node.m_row].m_id    = node.m_id;
            m_rows[node.m_row].m_cells = m_cells_of(node.m_properties);
            m_read[node.m_id]          = std::move(node.m_properties);
        }

        m_dirty = false;

        return;
    }

    // m_forget_read - the rows no longer stand for any node read: a commit
    // creates each
    void m_forget_read() noexcept
    {
        for (DNeo4jRow& row : m_rows)
        {
            row.m_id.clear();
        }

        m_read.clear();
        m_stale = true;
        m_dirty = ( (m_dirty) ||
                    (!m_rows.empty()) );

        return;
    }

    DNeo4jConnection*                        m_connection;
    std::string                              m_label;
    std::string                              m_where;
    DParameterMap                            m_parameters;
    std::string                              m_order;
    std::optional<size_type>                 m_limit;
    std::optional<size_type>                 m_offset;
    bool                                     m_detach;
    bool                                     m_dirty;
    bool                                     m_stale;
    std::vector<std::string>                 m_columns;
    storage_type                             m_rows;
    std::map<std::string, face::DNeo4jValue> m_read;  // a node's properties, as
                                                      // read, by its id
};

NS_END  // neo4j
NS_END  // db
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_DB_NEO4J_TABLE_HPP
