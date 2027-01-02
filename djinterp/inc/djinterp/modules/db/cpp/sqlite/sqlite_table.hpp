/*******************************************************************************
* djinterp [db]                                                 sqlite_table.hpp
*
* A table of an SQLite database held in memory: DDatabaseTable over an
* DSqliteConnection, with what SQLite adds.
*   DSqliteTable is DDatabaseTable<DSqliteConnection> - the cache, refresh,
* commit and the table's operations, through the SQLite layer - and adds:
* the attached database the table lives in, under the name ATTACH gave it;
* STRICT tables (SQLite 3.37.0) and WITHOUT ROWID tables (3.8.2), which
* create_table makes; and upkeep: ANALYZE of the table, VACUUM of its
* database, and REINDEX of the table's indexes.
*   SQLite types its values as they are stored, not as a column declares
* them, unless the table is STRICT; the layer declares each column as
* sqlite_schema.h tabulates, and a value is read back as stored.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/db/cpp/sqlite/sqlite_table.hpp"
*     using namespace djinterp::db;
*     sqlite::DSqliteTable<> people(db, "people");
*     people.set_strict(true);
*     people.refresh();
*     people.update_cell(0, 1, DValue(std::string("Ada")));
*     people.commit();
*     people.analyze_table();
*
* OPTIONS
* -------
*   set_attach_alias names the attached database the table lives in; set_strict
* and set_without_rowid shape the table create_table makes. DDatabaseTable's
* own: its filter, order, limit and DSyncConfig.
*
* CONFIGURATION
* -------------
*   C++17, and the connection's own; the table has no knob of its own.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/modules/db/cpp/sqlite/sqlite_table.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.23
*                                                            revised: 2026.12.31
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  IDENTIFIERS
    -----------
    1.  Quoting
         1.  sqlite_quote
2.  SQLITE TABLE
    ------------
    1.  The class
         1.  DSqliteTable
*/

#ifndef DJINTERP_DB_SQLITE_TABLE_HPP
#define DJINTERP_DB_SQLITE_TABLE_HPP 1

// djinterp
#include "../../../../env/env.h"  // D_ENV_LANG_IS_CPP17_OR_HIGHER: the floor

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <string>   // std::string
#include <utility>  // std::move
// djinterp
#include "../../../../cpp/djinterp.hpp"  // framework root
#include "../database_table.hpp"         // DDatabaseTable, DTableSchema,
                                         // DSyncConfig
#include "./sqlite.hpp"                  // DSqliteConnection, D_SQLITE_STRICT,
                                         // D_SQLITE_WITHOUT_ROWID


NS_DJINTERP
NS_DB
NS_SQLITE


//==============================================================================
// 1.  IDENTIFIERS
//==============================================================================

// 1.1    Quoting
//------------------------------------------------------------------------------
// 1.1.1
// sqlite_quote
//   function: an identifier quoted as SQLite and the standard quote one, in
// double quotes, each double quote inside doubled; as quote_identifier(name,
// DDatabaseType::sqlite) quotes it, but for a NUL, which this keeps.
inline
std::string
sqlite_quote(
    const std::string& _id
)
{
    std::string quoted;

    quoted.reserve(_id.size() + 2u);
    quoted += '"';

    // each double quote doubled
    for (const char c : _id)
    {
        if (c == '"')
        {
            quoted += '"';
        }

        quoted += c;
    }

    quoted += '"';

    return quoted;
}


//==============================================================================
// 2.  SQLITE TABLE
//==============================================================================

// 2.1    The class
//------------------------------------------------------------------------------
// 2.1.1
// DSqliteTable
//   class template: a table of an SQLite database, as the banner describes.
// The attached database is the table's schema (set_schema_name), "main" or
// "" for the database the connection opened, "temp" for its temporary one.
// STRICT and WITHOUT ROWID apply to the next create_table; a library older
// than either refuses it, with D_DB_UNSUPPORTED. Each member fails as
// DDatabaseTable's do. Not copyable; movable.
//
// Usage:
//     DSqliteTable<> notes(db, schema);  // a DTableSchema with a key
//
//     notes.set_strict(true);
//     notes.create_table();             // CREATE TABLE ... STRICT
template<typename Config = void>
class DSqliteTable : public DDatabaseTable<DSqliteConnection, DValue, Config>
{
private:
    using base_type = DDatabaseTable<DSqliteConnection, DValue, Config>;

public:
    using typename base_type::size_type;
    using typename base_type::value_type;
    using typename base_type::row_type;
    using typename base_type::connection_type;
    using typename base_type::schema_type;
    using self_type = DSqliteTable<Config>;

    using client_capabilities = sqlite_client_capabilities;
    using version_info        = DSqliteVersionInfo;

    // type_support - client_capabilities, by its former name (2026.10.21),
    // for one release
    using type_support [[deprecated("client_capabilities")]] =
        sqlite_client_capabilities;

    // construction - as DDatabaseTable's
    DSqliteTable()
        : base_type(),
          m_without_rowid(false),
          m_strict(false)
    {}

    explicit
    DSqliteTable(
        DSqliteConnection& _conn,
        std::string        _table_name,
        DTableKind         _kind = DTableKind::base_table
    )
        : base_type(_conn,
                    std::move(_table_name),
                    _kind),
          m_without_rowid(false),
          m_strict(false)
    {}

    explicit
    DSqliteTable(
        DSqliteConnection& _conn,
        DTableSchema       _schema,
        DTableKind         _kind = DTableKind::base_table
    )
        : base_type(_conn,
                    std::move(_schema),
                    _kind),
          m_without_rowid(false),
          m_strict(false)
    {}

    explicit
    DSqliteTable(
        DSqliteConnection& _conn,
        DTableSchema       _schema,
        DTableKind         _kind,
        const DSyncConfig& _sync
    )
        : base_type(_conn,
                    std::move(_schema),
                    _kind,
                    _sync),
          m_without_rowid(false),
          m_strict(false)
    {}

    ~DSqliteTable() = default;

    DSqliteTable(
        const DSqliteTable& _other
    ) = delete;

    DSqliteTable& operator=(
        const DSqliteTable& _other
    ) = delete;

    DSqliteTable(
        DSqliteTable&& _other
    ) noexcept = default;

    DSqliteTable& operator=(
        DSqliteTable&& _other
    ) noexcept = default;

    // attached database - the name ATTACH gave the database the table lives
    // in, "" for the one the connection opened: the table's schema
    void set_attach_alias(
        std::string _alias
    )
    {
        this->set_schema_name(std::move(_alias));

        return;
    }

    const std::string& get_attach_alias() const noexcept
    {
        return this->schema_name();
    }

    // qualified_table_name - the table's name for SQL, as qualified_name()
    D_NODISCARD DResult<std::string> qualified_table_name() const
    {
        return this->qualified_name();
    }

    // table options - for the next create_table: WITHOUT ROWID, which needs
    // a primary key, from SQLite 3.8.2; STRICT, which holds each column to
    // its declared type, from 3.37.0
    void set_without_rowid(
        bool _enabled
    ) noexcept
    {
        m_without_rowid = _enabled;

        return;
    }

    bool is_without_rowid() const noexcept
    {
        return m_without_rowid;
    }

    void set_strict(
        bool _enabled
    ) noexcept
    {
        m_strict = _enabled;

        return;
    }

    bool is_strict() const noexcept
    {
        return m_strict;
    }

    /**
     * @brief Creates the table the schema describes, as DDatabaseTable's
     *        create_table does, STRICT and WITHOUT ROWID as set.
     *
     * @param[in] _if_not_exists  whether a table already there is a success.
     * @return nothing; a failure as DDatabaseTable's create_table, and a
     *         query failure, D_DB_UNSUPPORTED, for an option the library is
     *         too old for.
     */
    D_NODISCARD DResult<void> create_table(
        bool _if_not_exists = true
    )
    {
        return this->create_table_with(
                   ((_if_not_exists) ? D_DB_IF_NOT_EXISTS : 0u) |
                   ((m_strict) ? D_SQLITE_STRICT : 0u) |
                   ((m_without_rowid) ? D_SQLITE_WITHOUT_ROWID : 0u));
    }

    // upkeep - ANALYZE of the table, for the query planner's statistics;
    // VACUUM of the database it lives in, which rebuilds the file and cannot
    // run inside a transaction (the layer refuses a schema's VACUUM before
    // SQLite 3.15.0, D_DB_UNSUPPORTED); REINDEX of the table's indexes. Each
    // fails as DDatabaseTable's members do.
    D_NODISCARD DResult<void> analyze_table()
    {
        DResult<std::string> name = this->m_connected_name("analyze_table");

        // an open connection, and a name for the table
        if (!name)
        {
            return internal::fail(std::move(name.error()));
        }

        return this->m_connection->execute("ANALYZE " + *name);
    }

    D_NODISCARD DResult<void> vacuum_database()
    {
        DResult<void> ready = this->validate_connected("vacuum_database");

        // an open connection
        if (!ready)
        {
            return ready;
        }

        return this->m_connection->run_layer(
                   "vacuum",
                   [this](face::DSqlite& _db) -> int
                   {
                       return _db.vacuum(this->layer_scope());
                   });
    }

    D_NODISCARD DResult<void> reindex_table()
    {
        DResult<std::string> name = this->m_connected_name("reindex_table");

        // an open connection, and a name for the table
        if (!name)
        {
            return internal::fail(std::move(name.error()));
        }

        return this->m_connection->execute("REINDEX " + *name);
    }

protected:
    bool m_without_rowid;
    bool m_strict;
};

NS_END  // sqlite
NS_END  // db
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_DB_SQLITE_TABLE_HPP
