/*******************************************************************************
* djinterp [db]                                                    db2_table.hpp
*
* djinterp IBM Db2 table module:
*   Db2-specific DDatabaseTable subclass adding vendor features on top of
* the generic relational DDatabaseTable base, including:
*   - schema-qualified, SQL-standard double-quoted table naming
*   - RUNSTATS statistics maintenance (via SYSPROC.ADMIN_CMD)
*   - REORG table / index reorganization (via SYSPROC.ADMIN_CMD)
*   - SET INTEGRITY check-pending resolution
*   - MERGE upsert convenience forwarding to the connection
*   - system-period temporal querying (FOR SYSTEM_TIME AS OF), gated by
*     server feature availability
*
*   Db2 is a full relational SQL database, so — unlike the recent
* non-relational additions (DRedisTable / DDynamodbTable /
* DCassandraTable, which are standalone) — this wrapper is a genuine
* subclass of the shared relational DDatabaseTable template, exactly as
* DPostgresTable and DMariadbTable are.
*
*   LAYER DIAGRAM:
*     DDb2Table<Config>
*       -> DDatabaseTable<DDb2Connection, value, Config>
*
*   DESIGN NOTE — NO VIRTUAL OVERRIDES:
*   The current DDatabaseTable base is a CONCRETE, non-polymorphic
* template: it declares no `virtual` members and exposes no override
* hooks ("templates everywhere, virtual nowhere"). Vendor variation
* flows through (a) the DDb2Connection template argument, which carries
* the dialect via get_database_type(), and (b) the dialect-aware free
* helpers (quote_identifier, dialect_format_limit_offset) that switch on
* DDatabaseType. This subclass therefore ADDS new, concrete Db2-specific
* methods rather than overriding base behaviour, and its destructor is
* non-virtual to match the base. Db2 SQL-type name mapping lives on
* DDb2Connection (field_type_to_db2_native), not as a table override.
*
*   PORTABILITY:
*   Requires C++17 or later.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/db/cpp/db2/db2_table.hpp"
*     using namespace djinterp::db;
*     db2::DDb2Table<> people(connection, "people");
*
*   Out of the stable set: a preview. The class compiles over DDb2Connection, a
* preview whose operations no source defines yet, so a program that calls it
* compiles and does not link. Its interface may change before the connection's
* operations have code.
*
* OPTIONS
* -------
*   DDatabaseTable's own; RUNSTATS, REORG and SET INTEGRITY go through
* SYSPROC.ADMIN_CMD.
*
* CONFIGURATION
* -------------
*   C++17, and the connection's own; the table has no knob of its own.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/modules/db/cpp/db2/db2_table.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.28
*                                                            revised: 2026.12.30
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DB2 TABLE
    ---------
*/

#ifndef DJINTERP_DB_DB2_TABLE_HPP
#define DJINTERP_DB_DB2_TABLE_HPP 1

// djinterp
#include "../../../../env/env.h"  // D_ENV_LANG_IS_CPP17_OR_HIGHER: the floor
// re_std
#include "../../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::int64_t

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <string>   // std::string
#include <utility>  // std::move
// djinterp
#include "../../../../cpp/djinterp.hpp"  // framework root
#include "./db2.hpp"                     // DDb2Connection, db2_type_support
#include "../database_table.hpp"         // DDatabaseTable, DTableSchema,
                                         // DSyncConfig


NS_DJINTERP
NS_DB
NS_DB2


//==============================================================================
// 1.  DB2 TABLE
//==============================================================================

    // DDb2Table
    //   class: IBM Db2-specific database table. Extends the generic
    // DDatabaseTable with schema qualification, RUNSTATS / REORG
    // maintenance, SET INTEGRITY, MERGE upsert, and temporal querying.
    template<typename Config = void>
    class DDb2Table
        : public DDatabaseTable<DDb2Connection,
                                DValue,
                                Config>
    {
    private:
        using base_type = DDatabaseTable<DDb2Connection,
                                         DValue,
                                         Config>;

    public:
        using typename base_type::size_type;
        using typename base_type::value_type;
        using typename base_type::row_type;
        using typename base_type::connection_type;
        using typename base_type::schema_type;
        using self_type = DDb2Table<Config>;

        using type_support    = db2_type_support;
        using feature_support = db2_feature_support;
        using version_info    = DDb2VersionInfo;

        // =================================================================
        //  constructors
        // =================================================================

        // DDb2Table()
        //   constructor: default - empty, disconnected table.
        DDb2Table()
            : base_type()
        {}

        // DDb2Table(connection, name)
        //   constructor: binds to a Db2 connection and table name.
        explicit
        DDb2Table(
            DDb2Connection& _conn,
            std::string     _table_name,
            DTableKind      _kind = DTableKind::base_table
        )
            : base_type(_conn,
                        std::move(_table_name),
                        _kind)
        {}

        // DDb2Table(connection, schema)
        //   constructor: binds with an explicit schema.
        explicit
        DDb2Table(
            DDb2Connection& _conn,
            DTableSchema    _schema,
            DTableKind      _kind = DTableKind::base_table
        )
            : base_type(_conn,
                        std::move(_schema),
                        _kind)
        {}

        // DDb2Table(connection, schema, kind, sync)
        //   constructor: binds with schema and sync policy.
        explicit
        DDb2Table(
            DDb2Connection&    _conn,
            DTableSchema       _schema,
            DTableKind         _kind,
            const DSyncConfig& _sync
        )
            : base_type(_conn,
                        std::move(_schema),
                        _kind,
                        _sync)
        {}

        // ~DDb2Table()
        //   destructor: non-virtual to match the concrete base (the base
        // is not a polymorphic type).
        ~DDb2Table() = default;

        // disable copying
        DDb2Table(
            const DDb2Table& _other
        ) = delete;

        DDb2Table& operator=(
            const DDb2Table& _other
        ) = delete;

        // enable moving
        DDb2Table(
            DDb2Table&& _other
        ) noexcept = default;

        DDb2Table& operator=(
            DDb2Table&& _other
        ) noexcept = default;

        // =================================================================
        //  schema qualification
        // =================================================================

        // set_schema_name
        //   function: sets the Db2 schema to which the table belongs.
        // Produces "SCHEMA"."TABLE" qualification in generated SQL.
        void set_schema_name(
            std::string _schema_name
        )
        {
            m_schema_name = std::move(_schema_name);

            return;
        }

        // get_schema_name
        //   function: returns the configured schema name, or empty
        // string if unqualified (defaulting to CURRENT SCHEMA).
        const std::string& get_schema_name() const noexcept
        {
            return m_schema_name;
        }

        // qualified_table_name
        //   function: returns the fully-qualified, double-quoted table
        // identifier suitable for use in generated SQL. Uses the shared
        // dialect-aware quote_identifier helper with the Db2 dialect; a
        // name holding a NUL is a query failure, D_DB_INVALID_ARGUMENT.
        D_NODISCARD DResult<std::string> qualified_table_name() const
        {
            DResult<std::string> table =
                quote_identifier(this->m_schema.m_table_name,
                                 DDatabaseType::db2);

            if ( (!table) ||
                 (m_schema_name.empty()) )
            {
                return table;
            }

            DResult<std::string> schema = quote_identifier(m_schema_name,
                                                           DDatabaseType::db2);

            if (!schema)
            {
                return schema;
            }

            return *schema + "." + *table;
        }

        // =================================================================
        //  Db2 maintenance operations
        // =================================================================

        // runstats
        //   function: updates table and index statistics for the query
        // optimizer. Routed through SYSPROC.ADMIN_CMD, the supported way
        // to invoke RUNSTATS over an SQL connection. Each maintenance
        // operation fails as DDatabaseTable's members do.
        D_NODISCARD DResult<void> runstats()
        {
            return m_admin_cmd("runstats",
                               "RUNSTATS ON TABLE ",
                               " WITH DISTRIBUTION AND DETAILED INDEXES ALL");
        }

        // reorg_table
        //   function: physically reorganizes the table to reclaim space
        // and restore clustering. Routed through SYSPROC.ADMIN_CMD.
        D_NODISCARD DResult<void> reorg_table()
        {
            return m_admin_cmd("reorg_table",
                               "REORG TABLE ",
                               "");
        }

        // reorg_indexes
        //   function: reorganizes all indexes defined on the table.
        // Routed through SYSPROC.ADMIN_CMD.
        D_NODISCARD DResult<void> reorg_indexes()
        {
            return m_admin_cmd("reorg_indexes",
                               "REORG INDEXES ALL FOR TABLE ",
                               "");
        }

        // set_integrity_checked
        //   function: resolves a check-pending state (e.g. after a LOAD
        // or ALTER) by bringing the table back online with integrity
        // checking. Plain SQL, no ADMIN_CMD needed.
        D_NODISCARD DResult<void> set_integrity_checked()
        {
            DResult<std::string> name =
                m_connected_table_name("set_integrity_checked");

            if (!name)
            {
                return internal::fail(std::move(name.error()));
            }

            return this->m_connection->execute("SET INTEGRITY FOR " + *name +
                                               " IMMEDIATE CHECKED");
        }

        // =================================================================
        //  MERGE upsert
        // =================================================================

        // merge_upsert
        //   function: executes a MERGE INTO statement targeting this
        // table, forwarding to the connection's merge(). The caller
        // supplies the USING / ON / WHEN clauses; this method prepends
        // the MERGE INTO <qualified table> header. Returns the number of
        // affected rows, or the failure.
        D_NODISCARD DResult<re_std::int64_t> merge_upsert(
            const std::string& _using_on_when
        )
        {
            DResult<std::string> name = m_connected_table_name("merge_upsert");

            if (!name)
            {
                return internal::fail(std::move(name.error()));
            }

            return this->m_connection->merge("MERGE INTO " + *name + " " +
                                             _using_on_when);
        }

        // =================================================================
        //  temporal querying
        // =================================================================

#if D_ENV_DB2_DETECTED
    #if D_ENV_DB2_HAS_TEMPORAL_TABLES

        // build_system_time_as_of
        //   function: builds a SELECT against this table with a
        // FOR SYSTEM_TIME AS OF <timestamp> clause for system-period
        // temporal querying. Available since Db2 10.1. Returns the SQL
        // text, or the failure of quoting; execute it through the
        // connection or the base refresh path with a custom WHERE as
        // needed.
        D_NODISCARD DResult<std::string> build_system_time_as_of(
            const std::string& _timestamp
        ) const
        {
            DResult<std::string> name    = qualified_table_name();
            DResult<std::string> literal =
                this->m_connection->escape_literal(_timestamp);

            if (!name)
            {
                return name;
            }

            if (!literal)
            {
                return literal;
            }

            return "SELECT * FROM " + *name + " FOR SYSTEM_TIME AS OF " +
                   *literal;
        }

    #endif  // D_ENV_DB2_HAS_TEMPORAL_TABLES
#endif  // D_ENV_DB2_DETECTED

        // =================================================================
        //  compile-time feature queries
        // =================================================================

        static constexpr bool supports_merge() noexcept
        {
            return DDb2Connection::supports_merge();
        }

        static constexpr bool supports_temporal_tables() noexcept
        {
            return DDb2Connection::supports_temporal_tables();
        }

        static constexpr bool supports_column_organized() noexcept
        {
            return DDb2Connection::supports_column_organized();
        }

        static constexpr bool supports_purexml() noexcept
        {
            return DDb2Connection::supports_purexml();
        }

    protected:

        // =================================================================
        //  protected helpers
        // =================================================================

        // m_connected_table_name
        //   helper: validate_connected, then qualified_table_name().
        DResult<std::string> m_connected_table_name(
            const char* _caller
        ) const
        {
            DResult<void> ready = this->validate_connected(_caller);

            if (!ready)
            {
                return internal::fail(std::move(ready.error()));
            }

            return qualified_table_name();
        }

        // m_admin_cmd
        //   helper: runs a command on the table through
        // SYSPROC.ADMIN_CMD, the table's name between `_before` and
        // `_after`.
        DResult<void> m_admin_cmd(
            const char*        _caller,
            const std::string& _before,
            const std::string& _after
        )
        {
            DResult<std::string> name = m_connected_table_name(_caller);

            if (!name)
            {
                return internal::fail(std::move(name.error()));
            }

            return this->m_connection->execute(
                       "CALL SYSPROC.ADMIN_CMD('" +
                       escape_admin_arg(_before + *name + _after) + "')");
        }

        // escape_admin_arg
        //   helper: escapes a command string for embedding inside the
        // single-quoted SYSPROC.ADMIN_CMD argument by doubling embedded
        // single quotes.
        static std::string escape_admin_arg(
            const std::string& _cmd
        )
        {
            std::string out;
            out.reserve(_cmd.size());

            for (char c : _cmd)
            {
                if (c == '\'')
                {
                    out += "''";
                }
                else
                {
                    out += c;
                }
            }

            return out;
        }

        // =================================================================
        //  protected members
        // =================================================================

        std::string m_schema_name;
    };

NS_END  // db2
NS_END  // db
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_DB_DB2_TABLE_HPP
