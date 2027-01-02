/*******************************************************************************
* djinterp [db]                                                mariadb_table.hpp
*
* A table of a MariaDB database held in memory: DMysqlCommonTable over a
* DMariadbConnection, with what MariaDB adds.
*   DMariadbTable is DMysqlCommonTable<DMariadbConnection> - database_
* table's cache, refresh, commit and table operations, the engine, MODIFY
* COLUMN and SHOW CREATE TABLE - and adds: system-versioned tables (MariaDB
* 10.3.4), read as they stood at a point in time, between two, or in every
* version; INSERT and DELETE that return the rows they wrote or removed
* (10.5.0); a Galera cluster's causal reads after a commit; and what the
* server supports, asked of it.
*   What a server supports depends on its version, which the layer reads
* when the connection opens: the has_ members ask it, never the headers.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/db/cpp/mariadb/mariadb_table.hpp"
*     using namespace djinterp::db;
*     mariadb::DMariadbTable<> prices(db, "prices");
*     prices.refresh_as_of(std::chrono::system_clock::now() -
*                          std::chrono::hours(24));
*     prices.set_galera_sync_on_commit(true);
*     prices.commit();
*
* OPTIONS
* -------
*   set_galera_sync_on_commit makes the reads after a commit causal on a Galera
* cluster. refresh_as_of and refresh_between read a system-versioned table, from
* MariaDB 10.3.4; insert_row_returning and delete_returning need 10.5.
*
* CONFIGURATION
* -------------
*   C++17, and the connection's own; the table has no knob of its own.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/modules/db/cpp/mariadb/mariadb_table.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.20
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  MARIADB TABLE
    -------------
    1.  The class
         1.  DMariadbTable
*/

#ifndef DJINTERP_DB_MARIADB_TABLE_HPP
#define DJINTERP_DB_MARIADB_TABLE_HPP 1

// djinterp
#include "../../../../env/env.h"  // D_ENV_LANG_IS_CPP17_OR_HIGHER: the floor

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <chrono>    // std::chrono::system_clock, microseconds
#include <optional>  // std::optional
#include <set>       // std::set
#include <string>    // std::string, std::to_string
#include <utility>   // std::move
#include <vector>    // std::vector
// djinterp
#include "../../../../cpp/djinterp.hpp"     // framework root
#include "../mysql/mysql_common_table.hpp"  // DMysqlCommonTable
#include "./mariadb.hpp"                    // DMariadbConnection


NS_DJINTERP
NS_DB
NS_MARIADB


//==============================================================================
// 1.  MARIADB TABLE
//==============================================================================

// 1.1    The class
//------------------------------------------------------------------------------
// 1.1.1
// DMariadbTable
//   class template: a table of a MariaDB database, as the banner describes.
// A refresh from the table's history reads rows that are not the table's
// own, so a commit refuses them until a plain refresh() reads the table
// again. Each member fails as DDatabaseTable's do; one the server is too
// old for, a query failure, D_DB_UNSUPPORTED. Not copyable; movable.
//
// Usage:
//     DMariadbTable<> prices(db, "prices");
//
//     prices.fetch_schema();             // and whether it is versioned
//     prices.refresh_as_of(yesterday);   // the rows as they stood then
template<typename Config = void>
class DMariadbTable
    : public mysql::DMysqlCommonTable<DMariadbConnection, DValue, Config>
{
private:
    using base_type =
        mysql::DMysqlCommonTable<DMariadbConnection, DValue, Config>;

public:
    using typename base_type::size_type;
    using typename base_type::value_type;
    using typename base_type::row_type;
    using typename base_type::connection_type;
    using typename base_type::schema_type;
    using self_type = DMariadbTable<Config>;

    using client_capabilities = mariadb_client_capabilities;
    using version_info        = DMariadbVersionInfo;

    // type_support, feature_support - client_capabilities, by their former
    // names (2026.10.21), for one release
    using type_support [[deprecated("client_capabilities")]] =
        mariadb_client_capabilities;
    using feature_support [[deprecated("client_capabilities")]] =
        mariadb_client_capabilities;

    // construction - as DDatabaseTable's
    DMariadbTable()
        : base_type(),
          m_system_versioned(),
          m_galera_sync_on_commit(false)
    {}

    explicit
    DMariadbTable(
        DMariadbConnection& _conn,
        std::string         _table_name,
        DTableKind          _kind = DTableKind::base_table
    )
        : base_type(_conn,
                    std::move(_table_name),
                    _kind),
          m_system_versioned(),
          m_galera_sync_on_commit(false)
    {}

    explicit
    DMariadbTable(
        DMariadbConnection& _conn,
        DTableSchema        _schema,
        DTableKind          _kind = DTableKind::base_table
    )
        : base_type(_conn,
                    std::move(_schema),
                    _kind),
          m_system_versioned(),
          m_galera_sync_on_commit(false)
    {}

    explicit
    DMariadbTable(
        DMariadbConnection& _conn,
        DTableSchema        _schema,
        DTableKind          _kind,
        const DSyncConfig&  _sync
    )
        : base_type(_conn,
                    std::move(_schema),
                    _kind,
                    _sync),
          m_system_versioned(),
          m_galera_sync_on_commit(false)
    {}

    ~DMariadbTable() = default;

    DMariadbTable(
        const DMariadbTable& _other
    ) = delete;

    DMariadbTable& operator=(
        const DMariadbTable& _other
    ) = delete;

    DMariadbTable(
        DMariadbTable&& _other
    ) noexcept = default;

    DMariadbTable& operator=(
        DMariadbTable&& _other
    ) noexcept = default;

    /**
     * @brief Describes the table's columns, as DDatabaseTable's
     *        fetch_schema does, and finds out whether it is system-versioned.
     *
     * @return nothing; a failure as DDatabaseTable's fetch_schema.
     */
    D_NODISCARD DResult<void> fetch_schema()
    {
        DResult<void> described = base_type::fetch_schema();

        // the columns, then whether the table keeps a history
        if (!described)
        {
            return described;
        }

        return m_detect_system_versioning();
    }

    // is_system_versioned - whether the table keeps its rows' history, as
    // the server answered when fetch_schema or a refresh from the history
    // last asked; false before either
    bool is_system_versioned() const noexcept
    {
        return m_system_versioned.value_or(false);
    }

    /**
     * @brief Reads into the cache the rows the query selects as they stood
     *        at a point in time, from the table's history.
     *
     * @param[in] _when  the point in time.
     * @return nothing; a failure as refresh()'s; a query failure,
     *         D_DB_UNSUPPORTED, for a table that keeps no history.
     * @post As refresh(), but commit() refuses the cache until a plain
     *       refresh() reads the table again.
     */
    D_NODISCARD DResult<void> refresh_as_of(
        std::chrono::system_clock::time_point _when
    )
    {
        return m_refresh_history("refresh_as_of",
                                 " FOR SYSTEM_TIME AS OF TIMESTAMP " +
                                     m_point_sql(_when));
    }

    // refresh_as_of - as above, the point given as SQL: a TIMESTAMP literal,
    // an expression, or TRANSACTION and a transaction's id, as written
    D_NODISCARD DResult<void> refresh_as_of(
        const std::string& _point_sql
    )
    {
        return m_refresh_history("refresh_as_of",
                                 " FOR SYSTEM_TIME AS OF " + _point_sql);
    }

    /**
     * @brief Reads into the cache every version of the rows the query
     *        selects that stood at any time from `_from` to `_to`, both
     *        included.
     *
     * @param[in] _from  the first point in time.
     * @param[in] _to    the last.
     * @return nothing; a failure as refresh_as_of's.
     * @post As refresh_as_of.
     */
    D_NODISCARD DResult<void> refresh_between(
        std::chrono::system_clock::time_point _from,
        std::chrono::system_clock::time_point _to
    )
    {
        return m_refresh_history("refresh_between",
                                 " FOR SYSTEM_TIME BETWEEN TIMESTAMP " +
                                     m_point_sql(_from) + " AND TIMESTAMP " +
                                     m_point_sql(_to));
    }

    // refresh_between - as above, the points given as SQL, as written
    D_NODISCARD DResult<void> refresh_between(
        const std::string& _from_sql,
        const std::string& _to_sql
    )
    {
        return m_refresh_history("refresh_between",
                                 " FOR SYSTEM_TIME BETWEEN " + _from_sql +
                                     " AND " + _to_sql);
    }

    // refresh_all_versions - every version of the rows the query selects,
    // current and past; as refresh_as_of
    D_NODISCARD DResult<void> refresh_all_versions()
    {
        return m_refresh_history("refresh_all_versions",
                                 " FOR SYSTEM_TIME ALL");
    }

    /**
     * @brief Inserts a row into the table at once, and returns it as the
     *        table holds it, with what the database filled in: a NULL left
     *        to it, as commit() leaves one, a default, a trigger's change.
     *
     * @note A cache that stands for the table's rows takes the row; one the
     *       table was not read for is left as it is. Without a primary key, a
     *       cache that was read is read again, which it must not need to
     *       lose changes for.
     *
     * @param[in] _row  the row, a cell for each column.
     * @return the row as the table holds it; a failure as commit()'s; a
     *         query failure, D_DB_UNSUPPORTED, before MariaDB 10.5.0, and
     *         while a cache without a key that was read holds changes not
     *         yet committed.
     */
    D_NODISCARD DResult<row_type> insert_row_returning(
        const row_type& _row
    )
    {
        DResult<void> ready = this->m_changeable("insert_row_returning");

        // an open connection, a table that changes, a row of its width, and
        // a server with RETURNING
        if (ready)
        {
            ready = this->check_row_width(_row,
                                          "insert_row_returning");
        }

        if (ready)
        {
            ready = m_require_returning("insert_row_returning");
        }

        if (!ready)
        {
            return db::internal::fail(std::move(ready.error()));
        }

        DResult<std::vector<size_type>> listed = this->key_columns();

        if (!listed)
        {
            return db::internal::fail(std::move(listed.error()));
        }

        const std::vector<size_type> keys = std::move(*listed);

        // a cache without a key is read again after, so it must hold nothing
        // to lose
        if ( (keys.empty()) &&
             (this->m_loaded) )
        {
            ready = this->validate_clean("insert_row_returning");

            if (!ready)
            {
                return db::internal::fail(std::move(ready.error()));
            }
        }

        std::vector<bool> written(this->cols());
        size_type         number = 0;

        for (size_type c = 0; c < this->cols(); ++c)
        {
            written[c] = !this->left_to_database(_row[c],
                                                 c,
                                                 keys);
        }

        DResult<std::string> sql = this->insert_sql(written);

        if (!sql)
        {
            return db::internal::fail(std::move(sql.error()));
        }

        auto statement = this->m_connection->prepare(*sql + " RETURNING " +
                                                     m_column_list());

        if (!statement)
        {
            return db::internal::fail(std::move(statement.error()));
        }

        for (size_type c = 0;
             ( (ready) &&
               (c < this->cols()) );
             ++c)
        {
            if (written[c])
            {
                ready = this->bind_value(**statement,
                                         ++number,
                                         _row[c]);
            }
        }

        if (!ready)
        {
            return db::internal::fail(std::move(ready.error()));
        }

        DResult<DBufferedResultSet> returned =
            (*statement)->execute_query();
        row_type                     result;

        if (!returned)
        {
            return db::internal::fail(std::move(returned.error()));
        }

        // the row the table holds, cell by cell
        if (returned->next())
        {
            result.reserve(this->cols());

            for (size_type c = 0; c < this->cols(); ++c)
            {
                result.push_back(returned->get_value(c));
            }
        }

        ready = m_after_write(keys,
                              [this, &result]() -> void
                              {
                                  base_type::adopt_read_row(result);
                                  this->m_data.push_back(result);
                                  this->m_original.push_back(result);

                                  return;
                              });

        if (!ready)
        {
            return db::internal::fail(std::move(ready.error()));
        }

        return result;
    }

    /**
     * @brief Deletes from the table at once the rows a condition selects, and
     *        returns them as they were.
     *
     * @note With a primary key, the rows of the deleted keys leave a cache
     *       that stands for the table's rows; without one, a cache that was
     *       read is read again, as for insert_row_returning.
     *
     * @param[in] _where  the condition, SQL as a WHERE clause's, without the
     *                    keyword.
     * @return the rows deleted; a failure as insert_row_returning's.
     */
    D_NODISCARD DResult<std::vector<row_type>> delete_returning(
        const std::string& _where
    )
    {
        DResult<void> ready = this->m_changeable("delete_returning");

        // an open connection, a table that changes, and a server with
        // RETURNING
        if (ready)
        {
            ready = m_require_returning("delete_returning");
        }

        if (!ready)
        {
            return db::internal::fail(std::move(ready.error()));
        }

        DResult<std::vector<size_type>> listed = this->key_columns();

        if (!listed)
        {
            return db::internal::fail(std::move(listed.error()));
        }

        const std::vector<size_type> keys = std::move(*listed);

        if ( (keys.empty()) &&
             (this->m_loaded) )
        {
            ready = this->validate_clean("delete_returning");

            if (!ready)
            {
                return db::internal::fail(std::move(ready.error()));
            }
        }

        DResult<std::string> name = this->qualified_name();

        if (!name)
        {
            return db::internal::fail(std::move(name.error()));
        }

        DResult<DBufferedResultSet> returned =
            this->m_connection->execute_query("DELETE FROM " + *name +
                                              " WHERE " + _where +
                                              " RETURNING " +
                                              m_column_list());
        std::vector<row_type>        deleted;

        if (!returned)
        {
            return db::internal::fail(std::move(returned.error()));
        }

        while (returned->next())
        {
            row_type record;

            record.reserve(this->cols());

            for (size_type c = 0; c < this->cols(); ++c)
            {
                record.push_back(returned->get_value(c));
            }

            deleted.push_back(std::move(record));
        }

        ready = m_after_write(keys,
                              [this, &deleted, &keys]() -> void
                              {
                                  m_forget_keys(deleted,
                                                keys);

                                  return;
                              });

        if (!ready)
        {
            return db::internal::fail(std::move(ready.error()));
        }

        return deleted;
    }

    // Galera - whether a commit then makes the session's reads wait until
    // the cluster has applied what came before them (wsrep_sync_wait = 1), so
    // that a refresh on any node sees the commit; a server without Galera
    // has no such setting, and the commit is as any other
    void set_galera_sync_on_commit(
        bool _enabled
    ) noexcept
    {
        m_galera_sync_on_commit = _enabled;

        return;
    }

    bool is_galera_sync_on_commit() const noexcept
    {
        return m_galera_sync_on_commit;
    }

    /**
     * @brief Writes the cache's changes to the table, as DDatabaseTable's
     *        commit does, then, where Galera's causal reads are asked for,
     *        turns them on for the session.
     *
     * @return nothing; a failure as DDatabaseTable's commit; and the
     *         failure of setting wsrep_sync_wait, but for its absence (1193).
     */
    D_NODISCARD DResult<void> commit()
    {
        DResult<void> committed = base_type::commit();

        // causal reads, where the server has Galera
        if ( (committed)                &&
             (m_galera_sync_on_commit)  &&
             (this->is_connected()) )
        {
            committed = this->m_connection->run_layer(
                "commit",
                [](face::DMariadb& _db) -> int
                {
                    const int result = _db.set_variable("wsrep_sync_wait",
                                                        "1");

                    // no Galera, no setting
                    return (result == 1193) ? 0 : result;
                });
        }

        return committed;
    }

    // support - what the connected server can do, as its version says:
    // RETURNING (10.5.0), system versioning (10.3.4), sequences (10.3.0),
    // the INET6 type (10.5.0) and the UUID type (10.7.0); false while the
    // table has no open connection
    bool has_returning_support() const noexcept
    {
        return m_supports(D_MARIADB_FEATURE_RETURNING);
    }

    bool has_system_versioning_support() const noexcept
    {
        return m_supports(D_MARIADB_FEATURE_SYSTEM_VERSIONING);
    }

    bool has_sequences_support() const noexcept
    {
        return m_supports(D_MARIADB_FEATURE_SEQUENCES);
    }

    bool has_inet6_type_support() const noexcept
    {
        return m_supports(D_MARIADB_FEATURE_INET6);
    }

    bool has_uuid_type_support() const noexcept
    {
        return m_supports(D_MARIADB_FEATURE_UUID);
    }

protected:
    std::optional<bool> m_system_versioned;
    bool                m_galera_sync_on_commit;

private:
    // m_supports - the layer's answer for the connected server
    bool m_supports(
        dj_mariadb_feature _feature
    ) const noexcept
    {
        return ( (this->is_connected()) &&
                 (this->m_connection->get_face().supports(_feature)) );
    }

    // m_require_returning - a query failure, D_DB_UNSUPPORTED, before
    // MariaDB 10.5.0
    DResult<void> m_require_returning(
        const char* _caller
    ) const
    {
        if (!has_returning_support())
        {
            return db::internal::fail(DFailureKind::query,
                                      D_DB_UNSUPPORTED,
                                      std::string("DMariadbTable::") +
                                          _caller + ": RETURNING needs "
                                          "MariaDB 10.5.0 or later");
        }

        return DResult<void>();
    }

    // m_detect_system_versioning - whether the table keeps its rows'
    // history, by asking for it: a table that keeps none, or a server too old
    // for the clause, refuses the query; a failure of another kind is
    // returned, the answer still unknown
    DResult<void> m_detect_system_versioning()
    {
        DResult<std::string> name = this->qualified_name();

        if (!name)
        {
            return db::internal::fail(std::move(name.error()));
        }

        DResult<DBufferedResultSet> asked =
            this->m_connection->execute_query("SELECT 1 FROM " + *name +
                                              " FOR SYSTEM_TIME ALL "
                                              "WHERE 1=0");

        // the query's refusal is the answer
        if ( (!asked) &&
             (asked.error().m_kind != DFailureKind::query) )
        {
            return db::internal::fail(std::move(asked.error()));
        }

        m_system_versioned = asked.has_value();

        return DResult<void>();
    }

    // m_refresh_history - a refresh from the table's history, through the
    // clause after its name, which the table forgets as the call ends
    DResult<void> m_refresh_history(
        const char*        _caller,
        const std::string& _clause
    )
    {
        // forgetter
        //   struct: clears the clause after the table's name as it goes - a
        // failure returned, or, where exceptions are on, std::bad_alloc
        // passing through, among the ways out.
        struct forgetter
        {
            std::string& m_suffix;

            ~forgetter()
            {
                m_suffix.clear();
            }
        };

        DResult<void> ready = this->validate_connected(_caller);

        // an open connection, and whether the table keeps a history, asked
        // once
        if ( (ready) &&
             (!m_system_versioned.has_value()) )
        {
            ready = m_detect_system_versioning();
        }

        if (!ready)
        {
            return ready;
        }

        if (!m_system_versioned.value_or(false))
        {
            return db::internal::fail(DFailureKind::query,
                                      D_DB_UNSUPPORTED,
                                      std::string("DMariadbTable::") +
                                          _caller + ": the table is not "
                                          "system-versioned");
        }

        this->m_table_suffix = _clause;

        const forgetter forgetting{ this->m_table_suffix };

        return this->refresh();
    }

    // m_point_sql - a point in time as the session reads one: the moment
    // from the Unix epoch, which FROM_UNIXTIME gives in the session's time
    // zone, to the microsecond
    static std::string m_point_sql(
        std::chrono::system_clock::time_point _when
    )
    {
        const long long micros = static_cast<long long>(
            std::chrono::duration_cast<std::chrono::microseconds>(
                _when.time_since_epoch()).count());
        const long long whole    = (micros >= 0) ? (micros / 1000000)
                                                 : -((-micros) / 1000000);
        std::string     fraction = std::to_string(((micros >= 0) ? micros
                                                                 : -micros) %
                                                  1000000);

        fraction.insert(0,
                        6u - fraction.size(),
                        '0');

        return "FROM_UNIXTIME(" + std::string((micros < 0) ? "-" : "") +
               std::to_string((whole >= 0) ? whole : -whole) + "." + fraction +
               ")";
    }

    // m_column_list - the schema's columns, by name, for RETURNING
    std::string m_column_list() const
    {
        std::string columns;

        for (size_type c = 0; c < this->cols(); ++c)
        {
            columns += (c > 0) ? ", " : "";
            columns +=
                mysql::backtick_quote(this->get_schema().m_columns[c].m_name);
        }

        return columns;
    }

    // m_after_write - the cache after a row was written at once: changed by
    // the key where the cache stands for the table's rows, read again
    // without one, and left as it is where it was never read; refresh()'s
    // failure
    template<typename Function>
    DResult<void> m_after_write(
        const std::vector<size_type>& _keys,
        Function&&                    _by_key
    )
    {
        // a cache the table was not read for stands for nothing written
        if (!this->m_loaded)
        {
            return DResult<void>();
        }

        if (_keys.empty())
        {
            return this->refresh();
        }

        _by_key();

        return DResult<void>();
    }

    // m_forget_keys - the cache's rows of the keys given, and the rows read
    // of them, removed
    void m_forget_keys(
        const std::vector<row_type>&  _rows,
        const std::vector<size_type>& _keys
    )
    {
        std::set<row_type> gone;

        for (const row_type& record : _rows)
        {
            row_type key;

            if (this->key_of(record,
                             _keys,
                             key))
            {
                gone.insert(std::move(key));
            }
        }

        // each row held, the cache's and the read ones
        for (typename base_type::storage_type* rows :
             { &this->m_data, &this->m_original })
        {
            typename base_type::storage_type kept;

            for (row_type& record : *rows)
            {
                row_type key;

                if ( (!this->key_of(record,
                                    _keys,
                                    key)) ||
                     (gone.find(key) == gone.end()) )
                {
                    kept.push_back(std::move(record));
                }
            }

            rows->swap(kept);
        }

        return;
    }
};

NS_END  // mariadb
NS_END  // db
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_DB_MARIADB_TABLE_HPP
