/*******************************************************************************
* djinterp [db]                                                 oracle_table.hpp
*
* djinterp Oracle table module:
*   Oracle-specific DDatabaseTable subclass providing vendor features
* beyond the generic DDatabaseTable base, including:
*   - Oracle-native type mappings (NUMBER, VARCHAR2, RAW, CLOB, BLOB,
*     TIMESTAMP WITH TIME ZONE, NCHAR, NVARCHAR2, native JSON since 21c)
*   - double-quote identifier quoting (SQL-standard)
*   - schema (owner) qualification (owner.table)
*   - tablespace assignment for CREATE TABLE
*   - optimizer hint injection ( SELECT /+ ... / )
*   - flashback query helpers (AS OF SCN / AS OF TIMESTAMP)
*   - GATHER_TABLE_STATS and ANALYZE maintenance
*   - PURGE and recyclebin-aware drop
*
*   LAYER DIAGRAM:
*     DOracleTable<Config>
*       -> DDatabaseTable<DOracleConnection, value, Config>
*
*   NOTE: this header forward-declares DOracleConnection. The concrete
* class definition lives in oracle.hpp. Include oracle.hpp before
* constructing instances.
*
*   PORTABILITY:
*   Requires C++17 or later.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/db/cpp/oracle/oracle_table.hpp"
*     using namespace djinterp::db;
*     oracle::DOracleTable<> people(connection, "people");
*
*   Out of the stable set: a preview. The class compiles over DOracleConnection,
* a preview whose operations no source defines yet, so a program that calls it
* compiles and does not link. Its interface may change before the connection's
* operations have code.
*
* OPTIONS
* -------
*   DDatabaseTable's own, with the owner the table is qualified by and the
* tablespace create_table names.
*
* CONFIGURATION
* -------------
*   C++17, and the connection's own; the table has no knob of its own.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/modules/db/cpp/oracle/oracle_table.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.23
*                                                            revised: 2026.12.29
*******************************************************************************/

#ifndef DJINTERP_DB_ORACLE_TABLE_HPP
#define DJINTERP_DB_ORACLE_TABLE_HPP 1

// djinterp
#include "../../../../env/env.h"  // D_ENV_LANG_IS_CPP17_OR_HIGHER: the floor
// re_std
#include "../../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint64_t

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// djinterp
#include "../../../../cpp/djinterp.hpp"  // framework root
#include "./oracle.hpp"                  // DOracleConnection
#include "../database_table.hpp"         // DDatabaseTable, DTableSchema,
                                         // DSyncConfig


NS_DJINTERP
NS_DB
NS_ORACLE

    // =========================================================================
    // I.   ORACLE IDENTIFIER QUOTING
    // =========================================================================

    // oracle_quote
    //   function: wraps an identifier in double quotes for Oracle SQL.
    // Oracle identifiers are case-sensitive when quoted. Escapes
    // embedded double quotes by doubling them.
    inline
    std::string oracle_quote(
        const std::string& _id
    )
    {
        std::string result;
        result.reserve(_id.size() + 2);
        result += '"';

        for (char c : _id)
        {
            if (c == '"')
            {
                result += "\"\"";
            }
            else
            {
                result += c;
            }
        }

        result += '"';

        return result;
    }

    // =========================================================================
    // II.  ORACLE TABLE
    // =========================================================================

    // DOracleConnection
    //   class: forward declaration of the Oracle connection implementation.
    // Defined in oracle.hpp.
    // forward declarations
    class DOracleConnection;

    // DOracleTable
    //   class: Oracle-specific database table. Extends the generic
    // DDatabaseTable with Oracle DDL, identifier quoting, optimizer
    // hints, flashback queries, and tablespace control.
    template<typename Config = void>
    class DOracleTable
        : public DDatabaseTable<DOracleConnection,
                                DValue,
                                Config>
    {
    private:
        using base_type = DDatabaseTable<DOracleConnection,
                                         DValue,
                                         Config>;

    public:
        using typename base_type::size_type;
        using typename base_type::value_type;
        using typename base_type::row_type;
        using typename base_type::connection_type;
        using typename base_type::schema_type;
        using self_type = DOracleTable<Config>;

        using type_support    = ora_type_support;
        using feature_support = ora_feature_support;
        using version_info    = DOraVersionInfo;

        // =================================================================
        //  constructors
        // =================================================================

        // DOracleTable()
        //   constructor: default - empty, disconnected table.
        DOracleTable()
            : base_type()
        {}

        // DOracleTable(connection, name)
        //   constructor: binds to an Oracle connection and table name.
        explicit DOracleTable(
                DOracleConnection& _conn,
                std::string        _table_name,
                DTableKind         _kind = DTableKind::base_table
            )
                : base_type(_conn,
                            std::move(_table_name),
                            _kind)
        {}

        // DOracleTable(connection, schema)
        //   constructor: binds with an explicit schema.
        explicit DOracleTable(
                DOracleConnection& _conn,
                DTableSchema       _schema,
                DTableKind         _kind = DTableKind::base_table
            )
                : base_type(_conn,
                            std::move(_schema),
                            _kind)
        {}

        // DOracleTable(connection, schema, sync)
        //   constructor: binds with schema and sync policy.
        explicit DOracleTable(
                DOracleConnection& _conn,
                DTableSchema       _schema,
                DTableKind         _kind,
                const DSyncConfig& _sync
            )
                : base_type(_conn,
                            std::move(_schema),
                            _kind,
                            _sync)
        {}

        // non-virtual: the base is not a polymorphic type.
        ~DOracleTable() = default;

        // disable copying
        DOracleTable(const DOracleTable&)            = delete;
        DOracleTable& operator=(const DOracleTable&) = delete;

        // enable moving
        DOracleTable(DOracleTable&&) noexcept            = default;
        DOracleTable& operator=(DOracleTable&&) noexcept = default;

        // =================================================================
        //  owner (schema) qualification
        // =================================================================

        // set_owner
        //   function: sets the Oracle schema (owner) to which the table
        // belongs. Produces owner.table qualification in generated SQL.
        void set_owner(std::string _owner)
        {
            m_owner = std::move(_owner);

            return;
        }

        // get_owner
        //   function: returns the configured owner name.
        const std::string& get_owner() const noexcept
        {
            return m_owner;
        }

        // qualified_table_name
        //   function: returns the fully-qualified, double-quoted table
        // identifier suitable for use in generated SQL.
        std::string qualified_table_name() const
        {
            if (m_owner.empty())
            {
                return oracle_quote(this->m_schema.m_table_name);
            }

            return oracle_quote(m_owner)
                 + "."
                 + oracle_quote(this->m_schema.m_table_name);
        }

        // =================================================================
        //  tablespace assignment
        // =================================================================

        // set_tablespace
        //   function: sets the tablespace clause appended to CREATE
        // TABLE statements emitted by this instance.
        void set_tablespace(std::string _tablespace)
        {
            m_tablespace = std::move(_tablespace);

            return;
        }

        // get_tablespace
        //   function: returns the configured tablespace name, if any.
        const std::string& get_tablespace() const noexcept
        {
            return m_tablespace;
        }

        // =================================================================
        //  optimizer hint support
        // =================================================================

        // set_optimizer_hint
        //   function: sets an Oracle optimizer hint string injected into
        // SELECT queries as /*+ ... */. The hint should not include the
        // comment delimiters.
        void set_optimizer_hint(std::string _hint)
        {
            m_optimizer_hint = std::move(_hint);

            return;
        }

        // clear_optimizer_hint
        //   function: removes any active optimizer hint.
        void clear_optimizer_hint() noexcept
        {
            m_optimizer_hint.clear();

            return;
        }

        // get_optimizer_hint
        //   function: returns the current optimizer hint, if any.
        const std::string& get_optimizer_hint() const noexcept
        {
            return m_optimizer_hint;
        }

        // =================================================================
        //  flashback query support
        // =================================================================

        // refresh_as_of_scn
        //   function: refreshes the local cache with data as it existed
        // at the specified system change number (SCN). Requires undo
        // retention to cover that SCN. Fails as refresh() does.
        D_NODISCARD DResult<void> refresh_as_of_scn(re_std::uint64_t _scn)
        {
            return m_refresh_flashback("refresh_as_of_scn",
                                       " AS OF SCN " + std::to_string(_scn));
        }

        // refresh_as_of_timestamp
        //   function: refreshes the local cache with data as of the
        // given SQL timestamp expression (e.g. TO_TIMESTAMP('...')).
        // Passed through verbatim. Fails as refresh() does.
        D_NODISCARD DResult<void> refresh_as_of_timestamp(
            const std::string& _ts_expr)
        {
            return m_refresh_flashback("refresh_as_of_timestamp",
                                       " AS OF TIMESTAMP " + _ts_expr);
        }

        // =================================================================
        //  Oracle maintenance operations
        // =================================================================

        // gather_table_stats
        //   function: runs DBMS_STATS.GATHER_TABLE_STATS for this table
        // to update optimizer statistics. Fails as DDatabaseTable's
        // members do.
        D_NODISCARD DResult<void> gather_table_stats()
        {
            DResult<void> ready =
                this->validate_connected("gather_table_stats");

            if (!ready)
            {
                return ready;
            }

            std::string owner = m_owner.empty()
                              ? "USER"
                              : ("'" + m_owner + "'");

            return this->m_connection->execute(
                "BEGIN DBMS_STATS.GATHER_TABLE_STATS("
                + owner + ", '"
                + this->m_schema.m_table_name + "'); END;");
        }

        // purge_table
        //   function: permanently removes the table from the recycle
        // bin. Call after a DROP TABLE without PURGE. Fails as
        // DDatabaseTable's members do.
        D_NODISCARD DResult<void> purge_table()
        {
            DResult<void> ready = this->validate_connected("purge_table");

            if (!ready)
            {
                return ready;
            }

            return this->m_connection->execute(
                "PURGE TABLE " + qualified_table_name());
        }

    private:

        // m_refresh_flashback
        //   helper: a refresh through a flashback clause after the
        // table's name, which the table forgets as the call ends, however
        // it ends.
        DResult<void> m_refresh_flashback(
            const char*        _caller,
            const std::string& _clause)
        {
            // forgetter
            //   struct: clears the clause after the table's name as it
            // goes.
            struct forgetter
            {
                std::string& m_suffix;
                std::string& m_clause;

                ~forgetter()
                {
                    m_suffix.clear();
                    m_clause.clear();
                }
            };

            DResult<void> ready = this->validate_connected(_caller);

            if (!ready)
            {
                return ready;
            }

            m_flashback_clause   = _clause;
            this->m_table_suffix = _clause;

            const forgetter forgetting{ this->m_table_suffix,
                                        m_flashback_clause };

            this->invalidate();

            return this->refresh();
        }

    protected:

        // =================================================================
        //  protected helpers (concrete — not overrides)
        // =================================================================

        // field_type_to_sql
        //   function: concrete vendor type mapping for Oracle. Uses Oracle-
        // native types (NUMBER, VARCHAR2, RAW, CLOB, TIMESTAMP WITH
        // TIME ZONE) rather than the defaults.
        const char* field_type_to_sql(DFieldType _type) const
        {
            switch (_type)
            {
                case DFieldType::boolean:
                    // Oracle 23c introduces native BOOLEAN; earlier
                    // versions use NUMBER(1). We emit NUMBER(1) for
                    // portability; override in a subclass if 23c+.
                    return "NUMBER(1)";
                case DFieldType::integer:
                    return "NUMBER(10)";
                case DFieldType::big_integer:
                    return "NUMBER(19)";
                case DFieldType::floating_point:
                    return "BINARY_DOUBLE";
                case DFieldType::decimal:
                    return "NUMBER";
                case DFieldType::string:
                    return "VARCHAR2(4000)";
                case DFieldType::binary:
                    return "BLOB";
                case DFieldType::date:
                    return "DATE";
                case DFieldType::time:
                    // Oracle has no TIME type; use INTERVAL DAY TO
                    // SECOND as the closest representation
                    return "INTERVAL DAY(0) TO SECOND";
                case DFieldType::datetime:
                    return "TIMESTAMP";
                case DFieldType::timestamp:
                    return "TIMESTAMP WITH TIME ZONE";
                case DFieldType::json:
                    // native JSON data type since 21c; earlier versions
                    // use CLOB with a check constraint
                    return "JSON";
                case DFieldType::xml:
                    return "XMLTYPE";
                case DFieldType::uuid:
                    // no native UUID; RAW(16) is the standard binary
                    // representation
                    return "RAW(16)";
                case DFieldType::array:
                    // Oracle collection types require a named TYPE
                    return "SYS.ODCIVARCHAR2LIST";
                case DFieldType::null:
                case DFieldType::custom:
                default:
                    // common types defer to the connection's type mapping
                    return field_type_to_oracle_sql(_type);
            }
        }

        // =================================================================
        //  protected members
        // =================================================================

        std::string m_owner;
        std::string m_tablespace;
        std::string m_optimizer_hint;
        std::string m_flashback_clause;
    };

NS_END  // oracle
NS_END  // db
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_DB_ORACLE_TABLE_HPP
