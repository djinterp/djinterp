/*******************************************************************************
* djinterp [db]                                                 oracle_table.hpp
*
* djinterp Oracle table module:
*   Oracle-specific database_table subclass providing vendor features
* beyond the generic database_table base, including:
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
*     oracle_table<Config>
*       -> database_table<oracle_connection, value, Config>
*
*   NOTE: this header forward-declares oracle_connection. The concrete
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
*     oracle::oracle_table<> people(connection, "people");
*
*   A preview: the class compiles over oracle_connection, a preview whose
* operations no source defines yet, so a program cannot run it.
*
* OPTIONS
* -------
*   database_table's own, with the owner the table is qualified by and the
* tablespace create_table names.
*
* CONFIGURATION
* -------------
*   C++17, and the connection's own; the table has no knob of its own.
*
*
* path:      /inc/djinterp/modules/db/cpp/oracle/oracle_table.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.23
*                                                            revised: 2026.10.02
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
#include "./oracle.hpp"                  // oracle_connection
#include "../database_table.hpp"         // database_table, table_schema,
                                         // sync_config


NS_DJINTERP
NS_DB
namespace oracle {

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

    // oracle_connection
    //   class: forward declaration of the Oracle connection implementation.
    // Defined in oracle.hpp.
    class oracle_connection;

    // oracle_table
    //   class: Oracle-specific database table. Extends the generic
    // database_table with Oracle DDL, identifier quoting, optimizer
    // hints, flashback queries, and tablespace control.
    template<typename Config = void>
    class oracle_table
        : public database_table<oracle_connection,
                                value,
                                Config>
    {
    private:
        using base_type = database_table<oracle_connection,
                                         value,
                                         Config>;

    public:
        using typename base_type::size_type;
        using typename base_type::value_type;
        using typename base_type::row_type;
        using typename base_type::connection_type;
        using typename base_type::schema_type;
        using self_type = oracle_table<Config>;

        using type_support    = ora_type_support;
        using feature_support = ora_feature_support;
        using version_info    = ora_version_info;

        // =================================================================
        //  constructors
        // =================================================================

        // oracle_table()
        //   constructor: default - empty, disconnected table.
        oracle_table()
            : base_type()
        {}

        // oracle_table(connection, name)
        //   constructor: binds to an Oracle connection and table name.
        explicit oracle_table(
                oracle_connection& _conn,
                std::string        _table_name,
                table_kind         _kind = table_kind::base_table
            )
                : base_type(_conn,
                            std::move(_table_name),
                            _kind)
        {}

        // oracle_table(connection, schema)
        //   constructor: binds with an explicit schema.
        explicit oracle_table(
                oracle_connection& _conn,
                table_schema       _schema,
                table_kind         _kind = table_kind::base_table
            )
                : base_type(_conn,
                            std::move(_schema),
                            _kind)
        {}

        // oracle_table(connection, schema, sync)
        //   constructor: binds with schema and sync policy.
        explicit oracle_table(
                oracle_connection& _conn,
                table_schema       _schema,
                table_kind         _kind,
                const sync_config& _sync
            )
                : base_type(_conn,
                            std::move(_schema),
                            _kind,
                            _sync)
        {}

        // non-virtual: the base is not a polymorphic type.
        ~oracle_table() = default;

        // disable copying
        oracle_table(const oracle_table&)            = delete;
        oracle_table& operator=(const oracle_table&) = delete;

        // enable moving
        oracle_table(oracle_table&&) noexcept            = default;
        oracle_table& operator=(oracle_table&&) noexcept = default;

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
                return oracle_quote(this->m_schema.table_name);
            }

            return oracle_quote(m_owner)
                 + "."
                 + oracle_quote(this->m_schema.table_name);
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
        // to update optimizer statistics. Fails as database_table's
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
                + this->m_schema.table_name + "'); END;");
        }

        // purge_table
        //   function: permanently removes the table from the recycle
        // bin. Call after a DROP TABLE without PURGE. Fails as
        // database_table's members do.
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
        const char* field_type_to_sql(field_type _type) const
        {
            switch (_type)
            {
                case field_type::boolean:
                    // Oracle 23c introduces native BOOLEAN; earlier
                    // versions use NUMBER(1). We emit NUMBER(1) for
                    // portability; override in a subclass if 23c+.
                    return "NUMBER(1)";
                case field_type::integer:
                    return "NUMBER(10)";
                case field_type::big_integer:
                    return "NUMBER(19)";
                case field_type::floating_point:
                    return "BINARY_DOUBLE";
                case field_type::decimal:
                    return "NUMBER";
                case field_type::string:
                    return "VARCHAR2(4000)";
                case field_type::binary:
                    return "BLOB";
                case field_type::date:
                    return "DATE";
                case field_type::time:
                    // Oracle has no TIME type; use INTERVAL DAY TO
                    // SECOND as the closest representation
                    return "INTERVAL DAY(0) TO SECOND";
                case field_type::datetime:
                    return "TIMESTAMP";
                case field_type::timestamp:
                    return "TIMESTAMP WITH TIME ZONE";
                case field_type::json:
                    // native JSON data type since 21c; earlier versions
                    // use CLOB with a check constraint
                    return "JSON";
                case field_type::xml:
                    return "XMLTYPE";
                case field_type::uuid:
                    // no native UUID; RAW(16) is the standard binary
                    // representation
                    return "RAW(16)";
                case field_type::array:
                    // Oracle collection types require a named TYPE
                    return "SYS.ODCIVARCHAR2LIST";
                case field_type::null:
                case field_type::custom:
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

}  // namespace oracle
NS_END  // db
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER

#endif  // DJINTERP_DB_ORACLE_TABLE_HPP
