/*******************************************************************************
* djinterp [db]                                              cassandra_table.hpp
*
* djinterp Apache Cassandra typed table wrapper:
*   This header provides a thin, typed wrapper over a single Cassandra
* keyspace.table. It is the Cassandra companion to DRedisTable /
* DDynamodbTable — standalone, NOT inheriting from DDatabaseTable<>.
*
* RATIONALE — WHY STANDALONE (a borderline case):
*   Cassandra IS table-based and exposes a SQL-like query language (CQL),
* so on the surface it is the closest of the recent non-relational
* additions to the relational DDatabaseTable<> charter (which targets
* MySQL, MariaDB, PostgreSQL, SQLite, and Oracle). However:
*
*     - CQL has no JOIN — every query is single-table.
*     - CQL has no OFFSET — pagination uses an opaque paging-state
*       token returned by the coordinator (the cursor approach), not
*       an integer offset.
*     - schema introspection lives under system_schema.* rather than
*       the SQL-standard INFORMATION_SCHEMA.
*     - identifier quoting is "double-quoted" but the conventions
*       around case sensitivity and folding differ.
*     - the primary key model is split — partition columns determine
*       physical placement and clustering columns determine in-
*       partition row ordering, which has no analogue in the
*       DDatabaseTable<> contract.
*     - ALLOW FILTERING vs key-driven access is a fundamental
*       efficiency/safety distinction not present in the SQL family.
*
*   Given the gap on JOIN / OFFSET / INFORMATION_SCHEMA and the split
* partition/clustering key model, this wrapper is provided as a
* standalone class rather than a DDatabaseTable<> leaf — consistent
* with the recent DRedisTable and DDynamodbTable additions. If a
* future refactor pushes the DDatabaseTable<> contract to admit
* table-based-but-not-relational vendors, this class is the strongest
* candidate to migrate first; the public method names already mirror
* the DDatabaseTable<> surface (set_row / get_row / delete_row /
* has_row / refresh / commit / clear_table).
*
* CAPABILITIES:
*   - holds a DCassandraConnection*, target keyspace, table name, and
*     full primary-key schema (partition columns + optional clustering
*     columns)
*   - per-table default consistency level
*   - row CRUD via the underlying connection (insert_row,
*     select_rows, update_row, delete_row, has_row)
*   - field-level get/set helpers
*   - lightweight transaction helpers (insert_if_not_exists,
*     update_if, delete_if)
*   - enumeration via the connection's execute_paged /
*     fetch_next_page cursor (Cassandra's only scan idiom)
*   - in-memory cache for read-mostly workloads, with refresh()
*     (paged scan into cache) and commit() (batched INSERT)
*   - clear_table() via the native CQL TRUNCATE TABLE statement
*   - compile-time feature queries (LWT, materialized views, UDF,
*     vector search) reflecting the underlying server's capabilities
*
* USAGE:
*   DCassandraConnection conn;
*   conn.connect(DCassandraConnectConfig{ ... });
*
*   // partition key only (single-column partition)
*   DCassandraTable<> users{ &conn, "app", "users", {"id"}, {} };
*
*   row r = { {"id", value{re_std::int64_t{1}}},
*             {"name", value{std::string{"teer"}}} };
*   users.set_row(r);
*   auto loaded = users.get_row({ {"id", value{re_std::int64_t{1}}} });
*
*   // partition + clustering (event log)
*   DCassandraTable<> events{
*       &conn,
*       "app",
*       "events",
*       {"user_id"},
*       {"event_time"}
*   };
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/db/cpp/cassandra/cassandra_table.hpp"
*     using namespace djinterp::db;
*     cassandra::DCassandraTable<> people(connection, "people");
*
*   Out of the stable set: a preview. The class compiles over
* DCassandraConnection, a preview whose operations no source defines yet, so a
* program that calls it compiles and does not link. Its interface may change
* before the connection's operations have code.
*
* OPTIONS
* -------
*   set_partition_keys and set_clustering_keys name the table's key;
* select_by_partition reads one partition.
*
* CONFIGURATION
* -------------
*   C++17, and the connection's own; the table has no knob of its own.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/modules/db/cpp/cassandra/cassandra_table.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.28
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CASSANDRA COMPOSITE-KEY UTILITIES
    ---------------------------------
2.  CASSANDRA TABLE
    ---------------
*/

#ifndef DJINTERP_DB_CASSANDRA_TABLE_HPP
#define DJINTERP_DB_CASSANDRA_TABLE_HPP 1

// djinterp
#include "../../../../env/env.h"  // D_ENV_LANG_IS_CPP17_OR_HIGHER: the floor

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <chrono>     // std::chrono::system_clock, std::chrono::duration_cast,
                      // std::chrono::milliseconds
#include <map>        // std::map
#include <optional>   // std::optional, std::nullopt
#include <sstream>    // std::ostringstream
#include <stdexcept>  // std::invalid_argument
#include <string>     // std::string, std::to_string
#include <utility>    // std::move
#include <variant>    // std::visit, std::monostate
#include <vector>     // std::vector
// djinterp
#include "../../../../cpp/djinterp.hpp"  // framework root
#include "../db_failure.hpp"             // DFailure, DResult,
                                         // broken_precondition
#include "./cassandra.hpp"               // DCassandraConnection; through it,
                                         // DRow, DValue
// re_std
#include "../../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::int32_t,
                                                          // int64_t, uint8_t


NS_DJINTERP
NS_DB
NS_CASSANDRA

    // =========================================================================
    // 1.  CASSANDRA COMPOSITE-KEY UTILITIES
    // =========================================================================

    // cassandra_value_to_key_string
    //   function: serializes a value into a stable string for use as
    // an in-memory cache key segment. This is a textual representation
    // only — it never touches CQL bind variables or the wire format.
    inline
    std::string
    cassandra_value_to_key_string(
        const DValue& _v
    )
    {
        // value_to_key
        //   functor: writes one alternative of value; one overload per
        // alternative, in the variant's order.
        struct value_to_key
        {
            std::ostringstream& m_oss;

            void operator()(
                std::monostate /*_none*/
            ) const
            {
                m_oss << "<null>";

                return;
            }

            void operator()(
                bool _b
            ) const
            {
                m_oss << (_b ? "true" : "false");

                return;
            }

            void operator()(
                re_std::int32_t _i
            ) const
            {
                m_oss << _i;

                return;
            }

            void operator()(
                re_std::int64_t _i
            ) const
            {
                m_oss << _i;

                return;
            }

            void operator()(
                double _d
            ) const
            {
                m_oss << _d;

                return;
            }

            void operator()(
                const std::string& _s
            ) const
            {
                m_oss << _s;

                return;
            }

            void operator()(
                const std::vector<re_std::uint8_t>& _blob
            ) const
            {
                m_oss << "<blob:" << _blob.size() << ">";

                return;
            }

            void operator()(
                const std::chrono::system_clock::time_point& _time
            ) const
            {
                // milliseconds since the epoch, as cql_literal_for writes it
                m_oss << std::chrono::duration_cast<std::chrono::milliseconds>(
                             _time.time_since_epoch()).count();

                return;
            }
        };

        std::ostringstream oss;

        std::visit(value_to_key{oss},
                   _v);

        return oss.str();
    }

    // =========================================================================
    // 2.  CASSANDRA TABLE
    // =========================================================================

    // DCassandraTable
    //   class: typed wrapper over one Cassandra keyspace.table. The
    // Config template parameter is reserved for future ABI-stable
    // customization (e.g. row cache policy, alternative key encoders)
    // and is unused by the default instantiation.
    template<typename Config = void>
    class DCassandraTable
    {
    public:
        using connection_type = DCassandraConnection;
        using paged_result    = DCassandraConnection::paged_result;
        using cache_type      = std::map<std::string, DRow>;

        // -------------------------------------------------------------
        // constructors
        // -------------------------------------------------------------

        DCassandraTable()
            : m_connection(nullptr),
              m_keyspace(),
              m_table_name(),
              m_partition_keys(),
              m_clustering_keys(),
              m_separator("#"),
              m_consistency(DCassandraConsistencyLevel::local_quorum),
              m_cache()
        {}

        DCassandraTable(
            connection_type*   _connection,
            const std::string& _keyspace,
            const std::string& _table_name
        )
            : m_connection(_connection),
              m_keyspace(_keyspace),
              m_table_name(_table_name),
              m_partition_keys(),
              m_clustering_keys(),
              m_separator("#"),
              m_consistency(DCassandraConsistencyLevel::local_quorum),
              m_cache()
        {}

        DCassandraTable(
            connection_type*                _connection,
            const std::string&              _keyspace,
            const std::string&              _table_name,
            const std::vector<std::string>& _partition_keys,
            const std::vector<std::string>& _clustering_keys
        )
            : m_connection(_connection),
              m_keyspace(_keyspace),
              m_table_name(_table_name),
              m_partition_keys(_partition_keys),
              m_clustering_keys(_clustering_keys),
              m_separator("#"),
              m_consistency(DCassandraConsistencyLevel::local_quorum),
              m_cache()
        {}

        ~DCassandraTable() = default;

        DCassandraTable(
            const DCassandraTable& _other
        ) = default;

        DCassandraTable& operator=(
            const DCassandraTable& _other
        ) = default;

        DCassandraTable(
            DCassandraTable&& _other
        ) noexcept = default;

        DCassandraTable& operator=(
            DCassandraTable&& _other
        ) noexcept = default;

        // -------------------------------------------------------------
        // connection accessors
        // -------------------------------------------------------------

        // get_connection
        //   function: returns the underlying Cassandra connection
        // pointer.
        connection_type* get_connection() const noexcept
        {
            return m_connection;
        }

        // set_connection
        //   function: replaces the underlying Cassandra connection
        // pointer. Does not modify the cache.
        void set_connection(
            connection_type* _connection
        ) noexcept
        {
            m_connection = _connection;

            return;
        }

        // is_connected
        //   function: true if the wrapper has a non-null connection
        // pointer and the connection reports connected.
        bool is_connected() const
        {
            return ( (m_connection != nullptr) &&
                     ( m_connection->is_connected() ) );
        }

        // -------------------------------------------------------------
        // identity accessors
        // -------------------------------------------------------------

        const std::string& keyspace() const noexcept
        {
            return m_keyspace;
        }

        void set_keyspace(
            const std::string& _keyspace
        )
        {
            m_keyspace = _keyspace;

            return;
        }

        const std::string& table_name() const noexcept
        {
            return m_table_name;
        }

        void set_table_name(
            const std::string& _table_name
        )
        {
            m_table_name = _table_name;

            return;
        }

        // qualified_name
        //   function: returns "<keyspace>.<table_name>" suitable for
        // direct embedding in CQL.
        std::string qualified_name() const
        {
            return m_keyspace + "." + m_table_name;
        }

        // -------------------------------------------------------------
        // key schema accessors
        // -------------------------------------------------------------

        const std::vector<std::string>& partition_keys() const noexcept
        {
            return m_partition_keys;
        }

        void set_partition_keys(
            const std::vector<std::string>& _partition_keys
        )
        {
            m_partition_keys = _partition_keys;

            return;
        }

        const std::vector<std::string>& clustering_keys() const noexcept
        {
            return m_clustering_keys;
        }

        void set_clustering_keys(
            const std::vector<std::string>& _clustering_keys
        )
        {
            m_clustering_keys = _clustering_keys;

            return;
        }

        // has_clustering_keys
        //   function: true if this table's primary key has clustering
        // columns (i.e. multiple rows per partition).
        bool has_clustering_keys() const noexcept
        {
            return ( ! m_clustering_keys.empty() );
        }

        // is_single_partition_column
        //   function: true if the partition key is one column.
        bool is_single_partition_column() const noexcept
        {
            return (m_partition_keys.size() == 1);
        }

        // -------------------------------------------------------------
        // consistency level
        // -------------------------------------------------------------

        DCassandraConsistencyLevel consistency() const noexcept
        {
            return m_consistency;
        }

        void set_consistency(
            DCassandraConsistencyLevel _level
        ) noexcept
        {
            m_consistency = _level;

            return;
        }

        // -------------------------------------------------------------
        // composite-key helpers
        // -------------------------------------------------------------

        // build_key
        //   function: composes a row of key columns from a vector of
        // (partition + clustering) values matching the table's key
        // schema. A value count other than the key schema's width breaks
        // a precondition, std::invalid_argument.
        DRow build_key(
            const std::vector<DValue>& _key_values
        ) const
        {
            const std::size_t expected =
                m_partition_keys.size() + m_clustering_keys.size();

            if (_key_values.size() != expected)
            {
                internal::broken_precondition(
                    DPrecondition::invalid_argument,
                    "DCassandraTable::build_key: value count does "
                    "not match the table's key schema width");
            }

            DRow out;

            std::size_t index = 0;

            for (const auto& col : m_partition_keys)
            {
                out.emplace(col,
                            _key_values[index]);

                ++index;
            }

            for (const auto& col : m_clustering_keys)
            {
                out.emplace(col,
                            _key_values[index]);

                ++index;
            }

            return out;
        }

        // build_partition_key
        //   function: composes a row containing only the partition-key
        // columns from a vector of partition values; another count breaks
        // a precondition, std::invalid_argument.
        DRow build_partition_key(
            const std::vector<DValue>& _partition_values
        ) const
        {
            if (_partition_values.size() != m_partition_keys.size())
            {
                internal::broken_precondition(
                    DPrecondition::invalid_argument,
                    "DCassandraTable::build_partition_key: value "
                    "count does not match the partition-key width");
            }

            DRow out;

            for (std::size_t i = 0; i < m_partition_keys.size(); ++i)
            {
                out.emplace(m_partition_keys[i],
                            _partition_values[i]);
            }

            return out;
        }

        // key_from_row
        //   function: extracts the key columns (partition +
        // clustering) from a full row.
        DRow key_from_row(
            const DRow& _row
        ) const
        {
            DRow out;

            for (const auto& col : m_partition_keys)
            {
                auto it = _row.find(col);

                if (it != _row.end())
                {
                    out.emplace(col,
                                it->second);
                }
            }

            for (const auto& col : m_clustering_keys)
            {
                auto it = _row.find(col);

                if (it != _row.end())
                {
                    out.emplace(col,
                                it->second);
                }
            }

            return out;
        }

        // -------------------------------------------------------------
        // row CRUD - each fails as the connection's operations do, a
        // connection failure when the table has no open connection
        // -------------------------------------------------------------

        // set_row
        //   function: INSERT (or UPSERT, since Cassandra INSERT is
        // upsert by default) the row.
        D_NODISCARD DResult<bool> set_row(
            const DRow& _row
        )
        {
            DResult<void> ready = validate_connected("set_row");

            if (!ready)
            {
                return internal::fail(std::move(ready.error()));
            }

            DResult<bool> ok = m_connection->insert_row(m_keyspace,
                                                        m_table_name,
                                                        _row);

            if ( (ok) &&
                 (*ok) )
            {
                m_cache[cache_key_for(_row)] = _row;
            }

            return ok;
        }

        // get_row
        //   function: SELECT one row by its full primary key.
        // _key must contain values for every partition-key column and
        // every clustering-key column.
        D_NODISCARD DResult<std::optional<DRow>> get_row(
            const DRow& _key
        ) const
        {
            DResult<void> ready = validate_connected("get_row");

            if (!ready)
            {
                return internal::fail(std::move(ready.error()));
            }

            const std::string cql =
                "SELECT * FROM " + qualified_name() +
                " WHERE " + build_where_clause(_key);

            DResult<DResultRows> rows = m_connection->select_rows(cql);

            if (!rows)
            {
                return internal::fail(std::move(rows.error()));
            }

            if (rows->empty())
            {
                return std::optional<DRow>();
            }

            return std::optional<DRow>(std::move(rows->front()));
        }

        // update_row
        //   function: UPDATE _updates WHERE _key.
        D_NODISCARD DResult<bool> update_row(
            const DRow& _key,
            const DRow& _updates
        )
        {
            DResult<void> ready = validate_connected("update_row");

            if (!ready)
            {
                return internal::fail(std::move(ready.error()));
            }

            DResult<bool> ok = m_connection->update_row(m_keyspace,
                                                        m_table_name,
                                                        _key,
                                                        _updates);

            if ( (ok) &&
                 (*ok) )
            {
                const std::string ck = cache_key_for(_key);

                auto it = m_cache.find(ck);

                if (it != m_cache.end())
                {
                    for (const auto& kv : _updates)
                    {
                        it->second[kv.first] = kv.second;
                    }
                }
            }

            return ok;
        }

        // delete_row
        //   function: DELETE WHERE _key.
        D_NODISCARD DResult<bool> delete_row(
            const DRow& _key
        )
        {
            DResult<void> ready = validate_connected("delete_row");

            if (!ready)
            {
                return internal::fail(std::move(ready.error()));
            }

            DResult<bool> ok = m_connection->delete_row(m_keyspace,
                                                        m_table_name,
                                                        _key);

            if ( (ok) &&
                 (*ok) )
            {
                m_cache.erase(cache_key_for(_key));
            }

            return ok;
        }

        // has_row
        //   function: SELECT-based existence check WHERE _key.
        D_NODISCARD DResult<bool> has_row(
            const DRow& _key
        ) const
        {
            DResult<void> ready = validate_connected("has_row");

            if (!ready)
            {
                return internal::fail(std::move(ready.error()));
            }

            return m_connection->has_row(m_keyspace,
                                         m_table_name,
                                         _key);
        }

        // -------------------------------------------------------------
        // field-level helpers
        // -------------------------------------------------------------

        // get_field
        //   function: returns one column of the row matching _key.
        // Returns std::nullopt if the row or the field is absent.
        D_NODISCARD DResult<std::optional<DValue>> get_field(
            const DRow&        _key,
            const std::string& _field
        ) const
        {
            DResult<std::optional<DRow>> r = get_row(_key);

            if (!r)
            {
                return internal::fail(std::move(r.error()));
            }

            if ( ! r->has_value() )
            {
                return std::optional<DValue>();
            }

            auto it = (*r)->find(_field);

            if (it == (*r)->end())
            {
                return std::optional<DValue>();
            }

            return std::optional<DValue>(it->second);
        }

        // set_field
        //   function: UPDATE one column of the row matching _key.
        D_NODISCARD DResult<bool> set_field(
            const DRow&        _key,
            const std::string& _field,
            const DValue&      _value
        )
        {
            DRow updates;
            updates.emplace(_field,
                            _value);

            return update_row(_key,
                              updates);
        }

        // -------------------------------------------------------------
        // lightweight transactions (LWT / Paxos)
        // -------------------------------------------------------------

        // set_row_if_not_exists
        //   function: INSERT ... IF NOT EXISTS - false if a row with
        // the same primary key already exists.
        D_NODISCARD DResult<bool> set_row_if_not_exists(
            const DRow& _row
        )
        {
            DResult<void> ready = validate_connected("set_row_if_not_exists");

            if (!ready)
            {
                return internal::fail(std::move(ready.error()));
            }

            DResult<bool> ok = m_connection->insert_if_not_exists(m_keyspace,
                                                                  m_table_name,
                                                                  _row);

            if ( (ok) &&
                 (*ok) )
            {
                m_cache[cache_key_for(_row)] = _row;
            }

            return ok;
        }

        // update_row_if
        //   function: UPDATE ... IF <condition> - Paxos-coordinated
        // conditional update.
        D_NODISCARD DResult<bool> update_row_if(
            const DRow&        _key,
            const DRow&        _updates,
            const std::string& _condition
        )
        {
            DResult<void> ready = validate_connected("update_row_if");

            if (!ready)
            {
                return internal::fail(std::move(ready.error()));
            }

            return m_connection->update_if(m_keyspace,
                                           m_table_name,
                                           _key,
                                           _updates,
                                           _condition);
        }

        // delete_row_if
        //   function: DELETE ... IF <condition> - Paxos-coordinated
        // conditional delete.
        D_NODISCARD DResult<bool> delete_row_if(
            const DRow&        _key,
            const std::string& _condition
        )
        {
            DResult<void> ready = validate_connected("delete_row_if");

            if (!ready)
            {
                return internal::fail(std::move(ready.error()));
            }

            return m_connection->delete_if(m_keyspace,
                                           m_table_name,
                                           _key,
                                           _condition);
        }

        // -------------------------------------------------------------
        // enumeration
        // -------------------------------------------------------------

        // select_all
        //   function: full-table scan via the paged-cursor idiom. The
        // wrapper loops through every page produced by execute_paged
        // / fetch_next_page until the paging-state is empty. _limit
        // applies a CQL LIMIT to the underlying query (0 = unbounded
        // - use with caution on large partitions).
        D_NODISCARD DResult<DResultRows> select_all(
            int _page_size = 5000,
            int _limit     = 0
        ) const
        {
            DResult<void> ready = validate_connected("select_all");

            if (!ready)
            {
                return internal::fail(std::move(ready.error()));
            }

            std::string cql =
                "SELECT * FROM " + qualified_name();

            if (_limit > 0)
            {
                cql += " LIMIT " + std::to_string(_limit);
            }

            DResultRows accum;

            DResult<paged_result> page =
                m_connection->execute_paged(cql,
                                            _page_size);

            // each page, until the paging-state is empty or a page fails
            while (page)
            {
                for (auto& r : page->first)
                {
                    accum.push_back(std::move(r));
                }

                if ( ! page->second.has_value() )
                {
                    return accum;
                }

                page = const_cast<connection_type*>(m_connection)
                       ->fetch_next_page(*page->second);
            }

            return internal::fail(std::move(page.error()));
        }

        // select_by_partition
        //   function: SELECT all rows under a given partition key
        // (efficient: hits one replica set).
        D_NODISCARD DResult<DResultRows> select_by_partition(
            const DRow& _partition_key
        ) const
        {
            DResult<void> ready = validate_connected("select_by_partition");

            if (!ready)
            {
                return internal::fail(std::move(ready.error()));
            }

            const std::string cql =
                "SELECT * FROM " + qualified_name() +
                " WHERE " + build_where_clause(_partition_key);

            return m_connection->select_rows(cql);
        }

        // -------------------------------------------------------------
        // bulk operations
        // -------------------------------------------------------------

        // refresh
        //   function: paged scan of the table into the in-memory
        // cache, discarding prior cache contents. Returns the number
        // of rows cached; on failure the cache is as it was.
        D_NODISCARD DResult<std::size_t> refresh(
            int _page_size = 5000
        )
        {
            DResult<DResultRows> rows = select_all(_page_size,
                                                   0);

            if (!rows)
            {
                return internal::fail(std::move(rows.error()));
            }

            m_cache.clear();

            for (auto& r : *rows)
            {
                const std::string k = cache_key_for(r);
                m_cache.emplace(k,
                                std::move(r));
            }

            return m_cache.size();
        }

        // commit
        //   function: writes every cached row back to the table via a
        // single batched dispatch. Returns the number of rows
        // committed. The batch type defaults to UNLOGGED - LOGGED
        // batches cross partitions atomically but at a substantial
        // throughput cost.
        D_NODISCARD DResult<std::size_t> commit(
            DCassandraBatchType _batch_type = DCassandraBatchType::unlogged
        )
        {
            DResult<void> ready = validate_connected("commit");

            if (!ready)
            {
                return internal::fail(std::move(ready.error()));
            }

            if (m_cache.empty())
            {
                return std::size_t{ 0 };
            }

            ready = m_connection->batch_start(static_cast<int>(_batch_type));

            std::size_t count = 0;

            for (const auto& kv : m_cache)
            {
                if (!ready)
                {
                    break;
                }

                ready =
                    m_connection->batch_add(build_insert_statement(kv.second));

                ++count;
            }

            if (!ready)
            {
                return internal::fail(std::move(ready.error()));
            }

            DResult<DResultRows> executed = m_connection->batch_execute();

            if (!executed)
            {
                return internal::fail(std::move(executed.error()));
            }

            return count;
        }

        // clear_table
        //   function: TRUNCATE TABLE - deletes every row in the table
        // and purges the cache. Note: TRUNCATE in Cassandra requires
        // all nodes to be reachable and is a heavy operation; consider
        // DROP + CREATE for fresh-table workflows.
        D_NODISCARD DResult<bool> clear_table()
        {
            DResult<void> ready = validate_connected("clear_table");

            if (!ready)
            {
                return internal::fail(std::move(ready.error()));
            }

            const std::string cql =
                "TRUNCATE TABLE " + qualified_name();

            DResult<DResultRows> truncated = m_connection->execute_cql(cql);

            if (!truncated)
            {
                return internal::fail(std::move(truncated.error()));
            }

            m_cache.clear();

            return true;
        }

        // -------------------------------------------------------------
        // cache access
        // -------------------------------------------------------------

        const cache_type& cache() const noexcept
        {
            return m_cache;
        }

        void clear_cache() noexcept
        {
            m_cache.clear();

            return;
        }

        std::size_t cached_size() const noexcept
        {
            return m_cache.size();
        }

        // -------------------------------------------------------------
        // compile-time feature queries
        // -------------------------------------------------------------

        static constexpr bool supports_lwt() noexcept
        {
            return DCassandraConnection::supports_lwt();
        }

        static constexpr bool supports_materialized_views() noexcept
        {
            return DCassandraConnection::supports_materialized_views();
        }

        static constexpr bool supports_udf() noexcept
        {
            return DCassandraConnection::supports_udf();
        }

        static constexpr bool supports_vector_search() noexcept
        {
            return DCassandraConnection::supports_vector_search();
        }

    protected:

        // -------------------------------------------------------------
        // protected helpers
        // -------------------------------------------------------------

        // validate_connected
        //   function: a connection failure when the underlying
        // connection is null or not connected.
        DResult<void> validate_connected(
            const char* _op
        ) const
        {
            if (m_connection == nullptr)
            {
                return internal::fail(DFailureKind::connection,
                                      0,
                                      std::string{"DCassandraTable::"} +
                                          _op + ": no connection bound");
            }

            if ( ! m_connection->is_connected() )
            {
                return internal::fail(DFailureKind::connection,
                                      0,
                                      std::string{"DCassandraTable::"} +
                                          _op + ": connection is not open");
            }

            return DResult<void>();
        }

        // cache_key_for
        //   function: composes the in-memory cache key string for a
        // row by concatenating partition-column values, then
        // clustering-column values, separated by m_separator.
        std::string cache_key_for(
            const DRow& _row
        ) const
        {
            std::string out;

            bool first = true;

            for (const auto& col : m_partition_keys)
            {
                if ( ! first )
                {
                    out += m_separator;
                }

                first = false;

                auto it = _row.find(col);

                if (it != _row.end())
                {
                    out += cassandra_value_to_key_string(it->second);
                }
                else
                {
                    out += "<missing>";
                }
            }

            for (const auto& col : m_clustering_keys)
            {
                out += m_separator;

                auto it = _row.find(col);

                if (it != _row.end())
                {
                    out += cassandra_value_to_key_string(it->second);
                }
                else
                {
                    out += "<missing>";
                }
            }

            return out;
        }

        // build_where_clause
        //   function: builds a CQL `col1 = ? AND col2 = ?` fragment
        // for the columns present in _key, using textual rendering of
        // each value via cql_literal_for. This is a fallback used by
        // get_row / select_by_partition; production paths should
        // prefer prepared statements at the connection layer.
        std::string build_where_clause(
            const DRow& _key
        ) const
        {
            std::ostringstream oss;

            bool first = true;

            for (const auto& kv : _key)
            {
                if ( ! first )
                {
                    oss << " AND ";
                }

                first = false;

                oss << kv.first
                    << " = "
                    << cql_literal_for(kv.second);
            }

            return oss.str();
        }

        // build_insert_statement
        //   function: builds a CQL INSERT INTO statement for the row
        // suitable for use inside a batch.
        std::string build_insert_statement(
            const DRow& _row
        ) const
        {
            std::ostringstream cols;
            std::ostringstream vals;

            bool first = true;

            for (const auto& kv : _row)
            {
                if ( ! first )
                {
                    cols << ", ";
                    vals << ", ";
                }

                first = false;

                cols << kv.first;
                vals << cql_literal_for(kv.second);
            }

            std::ostringstream oss;
            oss << "INSERT INTO " << qualified_name()
                << " ("  << cols.str() << ")"
                << " VALUES (" << vals.str() << ")";

            return oss.str();
        }

        // cql_literal_for
        //   function: produces a CQL literal fragment for a value.
        // Strings/UUIDs/dates are single-quoted (with internal single
        // quotes doubled); blobs are emitted as 0x-prefixed hex; nulls
        // map to the CQL `NULL` keyword.
        std::string cql_literal_for(
            const DValue& _v
        ) const
        {
            // value_to_cql
            //   functor: writes one alternative of value as a CQL literal;
            // one overload per alternative, in the variant's order.
            struct value_to_cql
            {
                std::ostringstream& m_oss;

                void operator()(
                    std::monostate /*_none*/
                ) const
                {
                    m_oss << "NULL";

                    return;
                }

                void operator()(
                    bool _b
                ) const
                {
                    m_oss << (_b ? "true" : "false");

                    return;
                }

                void operator()(
                    re_std::int32_t _i
                ) const
                {
                    m_oss << _i;

                    return;
                }

                void operator()(
                    re_std::int64_t _i
                ) const
                {
                    m_oss << _i;

                    return;
                }

                void operator()(
                    double _d
                ) const
                {
                    m_oss << _d;

                    return;
                }

                void operator()(
                    const std::string& _s
                ) const
                {
                    m_oss << '\'';

                    // a quote inside a CQL string is written twice
                    for (char c : _s)
                    {
                        if (c == '\'')
                        {
                            m_oss << "''";
                        }
                        else
                        {
                            m_oss << c;
                        }
                    }

                    m_oss << '\'';

                    return;
                }

                void operator()(
                    const std::vector<re_std::uint8_t>& _blob
                ) const
                {
                    static const char digits[] = "0123456789abcdef";

                    m_oss << "0x";

                    // a CQL blob literal: two hex digits per byte
                    for (re_std::uint8_t byte : _blob)
                    {
                        m_oss << digits[byte >> 4] << digits[byte & 0x0F];
                    }

                    return;
                }

                void operator()(
                    const std::chrono::system_clock::time_point& _time
                ) const
                {
                    // CQL takes a timestamp as milliseconds since the epoch
                    m_oss << std::chrono::duration_cast<
                               std::chrono::milliseconds>(
                                 _time.time_since_epoch()).count();

                    return;
                }
            };

            std::ostringstream oss;

            std::visit(value_to_cql{oss},
                       _v);

            return oss.str();
        }

    private:

        connection_type*                m_connection;
        std::string                     m_keyspace;
        std::string                     m_table_name;
        std::vector<std::string>        m_partition_keys;
        std::vector<std::string>        m_clustering_keys;
        std::string                     m_separator;
        DCassandraConsistencyLevel      m_consistency;
        cache_type                      m_cache;
    };

NS_END  // cassandra
NS_END  // db
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_DB_CASSANDRA_TABLE_HPP
