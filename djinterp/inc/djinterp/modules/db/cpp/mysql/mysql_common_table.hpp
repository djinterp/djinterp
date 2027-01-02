/*******************************************************************************
* djinterp [db]                                           mysql_common_table.hpp
*
* What a table of a MariaDB or a MySQL database adds to DDatabaseTable, for
* both servers: the base of DMariadbTable and DMysqlTable.
*   DMysqlCommonTable<Connection> is DDatabaseTable<Connection> - the
* cache, refresh, commit and the table's operations, through the MariaDB
* layer, which serves both servers through either client - and adds the
* storage engine a create_table uses, MODIFY COLUMN, and SHOW CREATE TABLE.
* Its database is the table's schema (set_schema_name), "" for the
* connection's current one.
*   Both servers commit any open transaction before a statement that changes
* a table's definition; create_table, drop_table, truncate_table, the alter_
* members and the engine's setting cannot be rolled back.
*
* HOW TO USE
* ----------
*     mariadb::DMariadbTable<> people(db, "people");  // or DMysqlTable
*     people.set_engine("InnoDB");
*     people.create_table();
*     people.alter_modify_column(column);
*
*   A program uses a leaf, mariadb_table.hpp's or mysql_table.hpp's; this header
* is what the two share.
*
* OPTIONS
* -------
*   set_engine names the storage engine create_table uses. DDatabaseTable's own:
* its schema, filter, order, limit and DSyncConfig.
*
* CONFIGURATION
* -------------
*   C++17, and the connection's own; the table has no knob of its own. A change
* to a table's definition commits any open transaction, on both servers.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/modules/db/cpp/mysql/mysql_common_table.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.20
*                                                            revised: 2026.12.31
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  IDENTIFIERS
    -----------
    1.  Quoting
         1.  backtick_quote
2.  MYSQL-FAMILY TABLE
    ------------------
    1.  The class
         1.  DMysqlCommonTable
*/

#ifndef DJINTERP_DB_MYSQL_COMMON_TABLE_HPP
#define DJINTERP_DB_MYSQL_COMMON_TABLE_HPP 1

// djinterp
#include "../../../../env/env.h"  // D_ENV_LANG_IS_CPP17_OR_HIGHER: the floor

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <algorithm>  // std::find
#include <cstddef>    // std::size_t
#include <optional>   // std::optional
#include <string>     // std::string
#include <utility>    // std::move
#include <vector>     // std::vector
// djinterp
#include "../../../../cpp/djinterp.hpp"  // framework root
#include "../database_table.hpp"         // DDatabaseTable, DTableSchema,
                                         // DSyncConfig
#include "./mysql_common.hpp"            // DMysqlCommonConnection,
                                         // face::DMariadb


NS_DJINTERP
NS_DB
NS_MYSQL


//==============================================================================
// 1.  IDENTIFIERS
//==============================================================================

// 1.1    Quoting
//------------------------------------------------------------------------------
// 1.1.1
// backtick_quote
//   function: an identifier quoted as MariaDB and MySQL quote one, in
// backticks, each backtick inside doubled.
inline
std::string
backtick_quote(
    const std::string& _id
)
{
    std::string quoted;

    quoted.reserve(_id.size() + 2u);
    quoted += '`';

    // each backtick doubled
    for (const char c : _id)
    {
        if (c == '`')
        {
            quoted += '`';
        }

        quoted += c;
    }

    quoted += '`';

    return quoted;
}


//==============================================================================
// 2.  MYSQL-FAMILY TABLE
//==============================================================================

// 2.1    The class
//------------------------------------------------------------------------------
// 2.1.1
// DMysqlCommonTable
//   class template: a table of a MariaDB or a MySQL database, as the banner
// describes, over Connection, DMariadbConnection or DMysqlConnection. The
// engine is the server's default until set_engine names one, which
// create_table then uses for the one statement, the session's own default
// put back after. Each member fails as DDatabaseTable's do. Not copyable;
// movable.
template<typename Connection,
         typename ValueType = DValue,
         typename Config    = void>
class DMysqlCommonTable : public DDatabaseTable<Connection, ValueType, Config>
{
private:
    using base_type = DDatabaseTable<Connection, ValueType, Config>;

public:
    using typename base_type::size_type;
    using typename base_type::value_type;
    using typename base_type::row_type;
    using typename base_type::connection_type;
    using typename base_type::schema_type;
    using self_type = DMysqlCommonTable<Connection, ValueType, Config>;

    // construction - as DDatabaseTable's
    DMysqlCommonTable()
        : base_type(),
          m_engine()
    {}

    explicit
    DMysqlCommonTable(
        Connection& _conn,
        std::string _table_name,
        DTableKind  _kind = DTableKind::base_table
    )
        : base_type(_conn,
                    std::move(_table_name),
                    _kind),
          m_engine()
    {}

    explicit
    DMysqlCommonTable(
        Connection&  _conn,
        DTableSchema _schema,
        DTableKind   _kind = DTableKind::base_table
    )
        : base_type(_conn,
                    std::move(_schema),
                    _kind),
          m_engine()
    {}

    explicit
    DMysqlCommonTable(
        Connection&        _conn,
        DTableSchema       _schema,
        DTableKind         _kind,
        const DSyncConfig& _sync
    )
        : base_type(_conn,
                    std::move(_schema),
                    _kind,
                    _sync),
          m_engine()
    {}

    ~DMysqlCommonTable() = default;

    DMysqlCommonTable(
        const DMysqlCommonTable& _other
    ) = delete;

    DMysqlCommonTable& operator=(
        const DMysqlCommonTable& _other
    ) = delete;

    DMysqlCommonTable(
        DMysqlCommonTable&& _other
    ) noexcept = default;

    DMysqlCommonTable& operator=(
        DMysqlCommonTable&& _other
    ) noexcept = default;

    // engine - the storage engine create_table uses, "" for the server's
    // default
    const std::string& get_engine() const noexcept
    {
        return m_engine;
    }

    void set_engine(
        std::string _engine
    )
    {
        m_engine = std::move(_engine);

        return;
    }

    /**
     * @brief Creates the table the schema describes, as DDatabaseTable's
     *        create_table does, with the engine set_engine named.
     *
     * @param[in] _if_not_exists  whether a table already there is a success.
     * @return nothing; a failure as DDatabaseTable's create_table; a query
     *         failure with the server's error number for an engine it does
     *         not have, and D_DB_INVALID_ARGUMENT for one holding a NUL.
     * @post The session's default engine is what it was, whether the table
     *       was created or not.
     */
    D_NODISCARD DResult<void> create_table(
        bool _if_not_exists = true
    )
    {
        // restorer
        //   struct: puts the session's default engine back as it goes, as it
        // was before create_table named another - a failure returned, or,
        // where exceptions are on, std::bad_alloc passing through, among the
        // ways out; the first failure is the one reported.
        struct restorer
        {
            DMysqlCommonTable&  m_table;
            const std::string&  m_previous;

            ~restorer()
            {
                static_cast<void>(m_table.m_set_default_engine(m_previous));
            }
        };

        const unsigned flags = (_if_not_exists) ? D_DB_IF_NOT_EXISTS : 0u;

        // the server's engine, unless one was named
        if (m_engine.empty())
        {
            return this->create_table_with(flags);
        }

        DResult<void> ready = this->validate_connected("create_table");

        // an open connection, and an engine the client reads whole
        if (ready)
        {
            ready = db::internal::refuse_nul(m_engine,
                                             "DMysqlCommonTable::create_table",
                                             "the engine");
        }

        if (!ready)
        {
            return ready;
        }

        std::string previous;

        // the session's default, kept, then the engine named
        ready = this->m_connection->ask_layer(
                    "create_table",
                    [&previous](const auto& _db) -> int
                    {
                        return _db.get_variable("default_storage_engine",
                                                previous);
                    });

        if (!ready)
        {
            return ready;
        }

        ready = m_set_default_engine(m_engine);

        if (!ready)
        {
            return ready;
        }

        const restorer restoring{ *this, previous };

        return this->create_table_with(flags);
    }

    /**
     * @brief Redefines a column of the table, through the layer, as MODIFY
     *        COLUMN does, and the schema with it; a cache that was read is
     *        read again, for the values the new type gave.
     *
     * @note An attribute left out of the description - a default, NOT NULL,
     *       AUTO_INCREMENT - is dropped. The column keeps its place, and the
     *       keys and indexes it is part of.
     *
     * @param[in] _column  the column's new description, by its name.
     * @return nothing; a failure as DDatabaseTable's alter_add_column. A
     *         column the schema lacks breaks a precondition,
     *         std::out_of_range.
     */
    D_NODISCARD DResult<void> alter_modify_column(
        const DColumnInfo& _column
    )
    {
        DResult<void> ready = this->m_changeable("alter_modify_column");

        // an open connection, a table that changes, and nothing in the cache
        // that reading it again would lose
        if (ready)
        {
            ready = this->validate_clean("alter_modify_column");
        }

        if (!ready)
        {
            return ready;
        }

        const size_type                 col    =
            this->resolve_column(_column.m_name,
                                 "alter_modify_column");
        DResult<std::vector<size_type>> listed = this->key_columns();

        if (!listed)
        {
            return db::internal::fail(std::move(listed.error()));
        }

        const bool            key       =
            (std::find(listed->begin(),
                       listed->end(),
                       col) != listed->end());
        DResult<dj_db_column> described =
            db::internal::to_layer_column(_column,
                                          key,
                                          "DMysqlCommonTable::"
                                          "alter_modify_column");

        if (!described)
        {
            return db::internal::fail(std::move(described.error()));
        }

        ready = this->m_connection->run_layer(
            "modify_column",
            [this, &described](auto& _db) -> int
            {
                return _db.modify_column(this->layer_scope(),
                                         face::DStringArg(this->table_name()),
                                         *described);
            });

        if (!ready)
        {
            return ready;
        }

        // the description, the key as it was
        this->m_schema.m_columns[col]                = _column;
        this->m_schema.m_columns[col].m_is_primary_key = key;

        // what the new definition made of the values
        if (this->m_loaded)
        {
            return this->refresh();
        }

        return DResult<void>();
    }

    /**
     * @brief The statement that would create the table as it is, as SHOW
     *        CREATE TABLE writes it.
     *
     * @return the statement; a failure as DDatabaseTable's members'.
     */
    D_NODISCARD DResult<std::string> show_create_table() const
    {
        DResult<std::string> name = this->m_connected_name("show_create_table");

        // an open connection, and a name for the table
        if (!name)
        {
            return name;
        }

        DResult<DBufferedResultSet> shown =
            this->m_connection->execute_query("SHOW CREATE TABLE " + *name);

        if (!shown)
        {
            return db::internal::fail(std::move(shown.error()));
        }

        // the statement, the row's second column
        if (shown->next())
        {
            DResult<std::optional<std::string>> statement =
                shown->get_string(static_cast<std::size_t>(1));

            if (!statement)
            {
                return db::internal::fail(std::move(statement.error()));
            }

            return statement->value_or(std::string());
        }

        return std::string();
    }

protected:
    std::string m_engine;

private:
    // m_set_default_engine - the session's default storage engine, the
    // name given as a quoted string, which the server reads as the engine's
    DResult<void> m_set_default_engine(
        const std::string& _engine
    )
    {
        return this->m_connection->run_layer(
                   "create_table",
                   [&_engine](auto& _db) -> int
                   {
                       const std::string quoted = _db.quote_literal(_engine);

                       // quoting fails only for want of memory
                       if (quoted.empty())
                       {
                           return D_DB_INVALID_ARGUMENT;
                       }

                       return _db.set_variable("default_storage_engine",
                                               quoted);
                   });
    }
};

NS_END  // mysql
NS_END  // db
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_DB_MYSQL_COMMON_TABLE_HPP
