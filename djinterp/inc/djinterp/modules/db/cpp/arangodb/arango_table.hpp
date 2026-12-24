/*******************************************************************************
* djinterp [db]                                                 arango_table.hpp
*
* djinterp ArangoDB table module:
*   ArangoDB-specific DDatabaseTable subclass providing a tabular
* projection over an ArangoDB collection. ArangoDB is a multi-model
* database (document, key/value, graph), and this module treats the
* collection as the table analogue:
*   - each collection maps to one logical table
*   - each document maps to one row, with _key / _id / _rev as system
*     columns
*   - schema type describes the client-side projection; the collection
*     itself remains schema-less unless a schema validator is installed
*   - refresh() issues an AQL query (FOR doc IN collection RETURN doc)
*     with client-side filter/sort/limit clauses, or a custom AQL if one
*     is set
*   - edge-collection awareness: when collection_kind is edge, _from and
*     _to are preserved and exposed as first-class columns
*
*   Vendor features beyond the generic DDatabaseTable base:
*   - document / edge collection kind distinction
*   - AQL binding and custom AQL refresh
*   - wait-for-sync and synchronous-replication hints on commit
*   - stream-transaction participation
*   - named graph awareness for edge collections
*   - return-new / return-old flags on commit-generated writes
*
*   LAYER DIAGRAM:
*     DArangoTable<Config>
*       -> DDatabaseTable<DArangoConnection, value, Config>
*
*   NOTE: this header forward-declares DArangoConnection. The concrete
* class definition lives in arangodb.hpp. Include arangodb.hpp before
* constructing instances.
*
*   PORTABILITY:
*   Requires C++17 or later.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/db/cpp/arangodb/arango_table.hpp"
*     using namespace djinterp::db;
*     arangodb::DArangoTable<> people(connection, "people");
*
*   Out of the stable set: a preview. The class compiles over DArangoConnection,
* a preview whose operations no source defines yet, so a program that calls it
* compiles and does not link. Its interface may change before the connection's
* operations have code.
*
* OPTIONS
* -------
*   DDatabaseTable's own, and the collection's system columns: _key, _id and
* _rev.
*
* CONFIGURATION
* -------------
*   C++17, and the connection's own; the table has no knob of its own.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/modules/db/cpp/arangodb/arango_table.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.23
*                                                            revised: 2026.12.29
*******************************************************************************/

#ifndef DJINTERP_DB_ARANGODB_ARANGO_TABLE_HPP
#define DJINTERP_DB_ARANGODB_ARANGO_TABLE_HPP 1

// djinterp
#include "../../../../env/env.h"  // D_ENV_LANG_IS_CPP17_OR_HIGHER: the floor
// re_std
#include "../../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::int64_t

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// djinterp
#include "../../../../cpp/djinterp.hpp"  // framework root
#include "./arangodb.hpp"                // DArangoConnection
#include "../database_table.hpp"         // DDatabaseTable, DTableSchema,
                                         // DSyncConfig


NS_DJINTERP
NS_DB
NS_ARANGODB

    // =========================================================================
    // I.   ARANGODB COLLECTION KIND
    // =========================================================================

    // DArangoCollectionKind
    //   enumeration: distinguishes document collections (vertices /
    // plain documents) from edge collections (graph edges with _from
    // and _to system attributes).
    enum class DArangoCollectionKind
    {
        document,
        edge
    };

    // =========================================================================
    // II.  ARANGO TABLE
    // =========================================================================

    // DArangoConnection
    //   class: forward declaration of the ArangoDB connection
    // implementation. Defined in arangodb.hpp.
    // forward declarations
    class DArangoConnection;

    // DArangoTable
    //   class: ArangoDB-collection-backed database table. Supports
    // both document and edge collections, with AQL-backed refresh and
    // graph-aware edge handling.
    template<typename Config = void>
    class DArangoTable
        : public DDatabaseTable<DArangoConnection,
                                DValue,
                                Config>
    {
    private:
        using base_type = DDatabaseTable<DArangoConnection,
                                         DValue,
                                         Config>;

    public:
        using typename base_type::size_type;
        using typename base_type::value_type;
        using typename base_type::row_type;
        using typename base_type::connection_type;
        using typename base_type::schema_type;
        using self_type = DArangoTable<Config>;

        using type_support    = arango_type_support;
        using feature_support = arango_feature_support;
        using version_info    = DArangoVersionInfo;

        // =================================================================
        //  constructors
        // =================================================================

        // DArangoTable()
        //   constructor: default - empty, disconnected table.
        DArangoTable()
            : base_type()
            , m_collection_kind(DArangoCollectionKind::document)
            , m_wait_for_sync(false)
            , m_return_new(false)
            , m_return_old(false)
        {}

        // DArangoTable(connection, name)
        //   constructor: binds to an ArangoDB connection and
        // collection name.
        explicit DArangoTable(
                DArangoConnection& _conn,
                std::string        _collection_name,
                DTableKind         _kind = DTableKind::base_table
            )
                : base_type(_conn,
                            std::move(_collection_name),
                            _kind)
                , m_collection_kind(DArangoCollectionKind::document)
                , m_wait_for_sync(false)
                , m_return_new(false)
                , m_return_old(false)
        {}

        // DArangoTable(connection, schema)
        //   constructor: binds with an explicit projection schema.
        explicit DArangoTable(
                DArangoConnection& _conn,
                DTableSchema       _schema,
                DTableKind         _kind = DTableKind::base_table
            )
                : base_type(_conn,
                            std::move(_schema),
                            _kind)
                , m_collection_kind(DArangoCollectionKind::document)
                , m_wait_for_sync(false)
                , m_return_new(false)
                , m_return_old(false)
        {}

        // DArangoTable(connection, schema, sync)
        //   constructor: binds with schema and sync policy.
        explicit DArangoTable(
                DArangoConnection& _conn,
                DTableSchema       _schema,
                DTableKind         _kind,
                const DSyncConfig& _sync
            )
                : base_type(_conn,
                            std::move(_schema),
                            _kind,
                            _sync)
                , m_collection_kind(DArangoCollectionKind::document)
                , m_wait_for_sync(false)
                , m_return_new(false)
                , m_return_old(false)
        {}

        ~DArangoTable() = default;

        // disable copying
        DArangoTable(const DArangoTable&)            = delete;
        DArangoTable& operator=(const DArangoTable&) = delete;

        // enable moving
        DArangoTable(DArangoTable&&) noexcept            = default;
        DArangoTable& operator=(DArangoTable&&) noexcept = default;

        // =================================================================
        //  collection identity and kind
        // =================================================================

        // collection_name
        //   function: returns the collection name. Alias for the
        // base table_name for ArangoDB idiom.
        const std::string& collection_name() const noexcept
        {
            return this->m_schema.m_table_name;
        }

        // set_collection_kind
        //   function: marks this table as backing a document or edge
        // collection. Edge collections require _from and _to system
        // attributes on every document.
        void set_collection_kind(DArangoCollectionKind _kind) noexcept
        {
            m_collection_kind = _kind;

            return;
        }

        // get_collection_kind
        //   function: returns the configured collection kind.
        DArangoCollectionKind get_collection_kind() const noexcept
        {
            return m_collection_kind;
        }

        // is_edge_collection
        //   function: returns whether this table backs an edge
        // collection.
        bool is_edge_collection() const noexcept
        {
            return (m_collection_kind == DArangoCollectionKind::edge);
        }

        // =================================================================
        //  AQL binding and custom refresh
        // =================================================================

        // set_aql_query
        //   function: sets a custom AQL query used in place of the
        // default "FOR doc IN <collection> RETURN doc" on refresh.
        // Empty clears and reverts to the default.
        void set_aql_query(std::string _aql)
        {
            m_custom_aql = std::move(_aql);

            return;
        }

        // clear_aql_query
        //   function: removes any configured custom AQL.
        void clear_aql_query() noexcept
        {
            m_custom_aql.clear();

            return;
        }

        // get_aql_query
        //   function: returns the configured custom AQL, if any.
        const std::string& get_aql_query() const noexcept
        {
            return m_custom_aql;
        }

        // uses_custom_aql
        //   function: returns whether refresh uses a custom AQL query.
        bool uses_custom_aql() const noexcept
        {
            return !m_custom_aql.empty();
        }

        // set_bind_var_json
        //   function: sets bind variables (as a JSON object) for the
        // configured AQL query. e.g. '{"status": "active", "limit": 100}'.
        void set_bind_var_json(std::string _bind_json)
        {
            m_bind_var_json = std::move(_bind_json);

            return;
        }

        // get_bind_var_json
        //   function: returns the configured bind variables JSON.
        const std::string& get_bind_var_json() const noexcept
        {
            return m_bind_var_json;
        }

        // =================================================================
        //  graph awareness
        // =================================================================

        // set_graph_name
        //   function: associates this table with a named graph.
        // Meaningful only for edge collections participating in a named
        // graph; enables the connection to use graph APIs in preference
        // to raw edge operations.
        void set_graph_name(std::string _graph)
        {
            m_graph_name = std::move(_graph);

            return;
        }

        // get_graph_name
        //   function: returns the associated graph name, if any.
        const std::string& get_graph_name() const noexcept
        {
            return m_graph_name;
        }

        // =================================================================
        //  write modifiers
        // =================================================================

        // set_wait_for_sync
        //   function: configures whether commit operations block until
        // the write is synchronized to disk. Enabling this trades
        // throughput for durability.
        void set_wait_for_sync(bool _enabled) noexcept
        {
            m_wait_for_sync = _enabled;

            return;
        }

        // waits_for_sync
        //   function: returns whether commit waits for disk
        // synchronization.
        bool waits_for_sync() const noexcept
        {
            return m_wait_for_sync;
        }

        // set_return_new
        //   function: configures commit writes to return the newly
        // written document content (useful when server-side computed
        // attributes are in play).
        void set_return_new(bool _enabled) noexcept
        {
            m_return_new = _enabled;

            return;
        }

        // set_return_old
        //   function: configures commit writes to return the previous
        // version of modified or removed documents.
        void set_return_old(bool _enabled) noexcept
        {
            m_return_old = _enabled;

            return;
        }

        // =================================================================
        //  ArangoDB-specific operations
        // =================================================================

        // document_count
        //   function: returns the total count of documents in the
        // backing collection (unfiltered). Each of these operations fails
        // as DDatabaseTable's members do.
        D_NODISCARD DResult<re_std::int64_t> document_count()
        {
            DResult<void> ready = this->validate_connected("document_count");

            if (!ready)
            {
                return internal::fail(std::move(ready.error()));
            }

            return this->m_connection->collection_count(
                collection_name());
        }

        // truncate_collection
        //   function: removes all documents from the collection,
        // preserving indexes and collection metadata.
        D_NODISCARD DResult<void> truncate_collection()
        {
            DResult<void> ready =
                this->validate_connected("truncate_collection");

            if (!ready)
            {
                return ready;
            }

            return this->m_connection->truncate_collection(
                collection_name());
        }

        // drop_collection
        //   function: drops the backing collection. Analogous to
        // DROP TABLE.
        D_NODISCARD DResult<void> drop_collection()
        {
            DResult<void> ready = this->validate_connected("drop_collection");

            if (!ready)
            {
                return ready;
            }

            return this->m_connection->drop_collection(collection_name());
        }

        // create_index
        //   function: creates an ArangoDB index on the backing
        // collection. _index_json is the full index definition
        // document (e.g. '{"type": "persistent", "fields": ["name"]}').
        D_NODISCARD DResult<void> create_index(const std::string& _index_json)
        {
            DResult<void> ready = this->validate_connected("create_index");

            if (!ready)
            {
                return ready;
            }

            return this->m_connection->create_index(collection_name(),
                                                    _index_json);
        }

    protected:

        // =================================================================
        //  protected overrides
        // =================================================================

        // field_type_to_sql
        //   function: ArangoDB has no DDL in the SQL sense; the return
        // value here describes the VelocyPack / JSON type used for
        // schema-validator construction. Maps DFieldType to
        // ArangoDB schema-validator type names.
        const char* field_type_to_sql(DFieldType _type) const
        {
            switch (_type)
            {
                case DFieldType::boolean:
                    return "boolean";
                case DFieldType::integer:
                case DFieldType::big_integer:
                    return "integer";
                case DFieldType::floating_point:
                case DFieldType::decimal:
                    return "number";
                case DFieldType::string:
                    return "string";
                case DFieldType::binary:
                    // VelocyPack has a binary type; in JSON-schema
                    // validator syntax it maps to string with a format
                    return "string";
                case DFieldType::date:
                case DFieldType::datetime:
                case DFieldType::timestamp:
                    // ArangoDB stores dates as ISO-8601 strings by
                    // convention
                    return "string";
                case DFieldType::time:
                    return "string";
                case DFieldType::json:
                    return "object";
                case DFieldType::xml:
                    return "string";
                case DFieldType::uuid:
                    return "string";
                case DFieldType::array:
                    return "array";
                case DFieldType::null:
                    return "null";
                case DFieldType::custom:
                default:
                    // a document may hold anything: its own type is object
                    return "object";
            }
        }

        // =================================================================
        //  protected members
        // =================================================================

        std::string            m_custom_aql;
        std::string            m_bind_var_json;
        std::string            m_graph_name;
        DArangoCollectionKind  m_collection_kind;
        bool                   m_wait_for_sync;
        bool                   m_return_new;
        bool                   m_return_old;
    };

NS_END  // arangodb
NS_END  // db
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_DB_ARANGODB_ARANGO_TABLE_HPP
