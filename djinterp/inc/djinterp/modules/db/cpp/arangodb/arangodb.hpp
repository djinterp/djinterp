/*******************************************************************************
* djinterp [db]                                                     arangodb.hpp
*
* djinterp ArangoDB connection module:
*   This header provides the ArangoDB-specific connection implementation
* and associated data type infrastructure for the djinterp database
* module, including:
*   - VelocyPack value type enumeration (ArangoDB's native binary format)
*   - VelocyPack-to-field_type mapping
*   - collection type enumeration (document vs edge)
*   - compile-time feature availability gated on version AND edition
*     (Community vs Enterprise) via D_ENV_ARANGO_* macros
*   - ArangoDB-specific connection configuration (endpoint URL, database
*     name, authentication method, VelocyStream vs HTTP/2, cursor batch
*     size)
*   - the concrete DArangoConnection CRTP leaf class with AQL execution,
*     document CRUD, collection management, graph traversals, streaming
*     transactions, cursor iteration, index management, ArangoSearch
*     view management, and database-level operations
*   - version-gated methods for schema validation (3.7+), computed
*     values (3.10+), search highlighting (3.11+), and MDI indexes
*     (3.12+)
*
*   ArangoDB is fundamentally different from SQL-based databases:
*   - multi-model: documents + graphs + key-value in one engine
*   - schema-free: JSON documents with optional schema validation
*   - AQL: native query language (not SQL)
*   - HTTP REST API: all operations via HTTP (or deprecated VST)
*   - collections: documents stored in collections, not tables
*   - edges: special _from/_to collections for graph relationships
*   - _key/_id/_rev: system attributes on every document
*   - VelocyPack: binary JSON-compatible format for wire and storage
*
*   LAYER DIAGRAM:
*     DArangoConnection (this file)
*       -> DDatabaseConnection<DArangoConnection, DDatabaseType::arangodb>
*         -> DConnectionTemplate<DArangoConnection, DDatabaseType::arangodb>
*           -> DConnection<DArangoConnection>
*
*   Note: ArangoDB uses execute_aql() instead of execute_query() for its
* native query language. The generic execute_query() is mapped to
* execute_aql() internally so the CRTP chain remains satisfied.
*
*   PORTABILITY:
*   This header requires C++17 or later. It does not include ArangoDB
* client headers; concrete _impl methods in arangodb.cpp would use the
* fuerte driver or direct HTTP calls.
*
*   DETECTION:
*   Also carries the ArangoDB capability-detection traits and C++20 concepts
* (trailing sections), folded in from arango_traits.hpp / arango_concepts.hpp;
* detection now lives with the connection. The connection concept is capitalized
* (Arango_connection) to avoid the class clash; concepts gated on concept
* support.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/db/cpp/arangodb/arangodb.hpp"
*     using namespace djinterp::db;
*     DFieldType t = arangodb::vpack_type_to_field_type(
*         arangodb::DVpackType::type_null);
*     static_assert(!arangodb::is_arango_connection<int>::value, "");
*
*   Out of the stable set: a preview. DArangoConnection and its configuration
* are declared, and no source defines the connection's operations yet, so a
* program that calls one compiles and does not link; a program uses the type
* mapping, the traits and the C++20 concepts. The connection's interface may
* change before its operations have code.
*
* OPTIONS
* -------
*   DArangoConnectConfig, which a connection will take: the endpoint, the
* database, the account or a JWT, the authentication method, the cursor batch
* size, the timeouts, VelocyStream, TLS verification and extra headers.
*
* CONFIGURATION
* -------------
*   C++17. Its capabilities read env_arangodb.h, whose detection a program asks
* for with D_CFG_ENV_USING_ARANGODB (cfg_env_arangodb.h); the sections it gates
* are left out without it.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/modules/db/cpp/arangodb/arangodb.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.06
*                                                            revised: 2026.12.29
*******************************************************************************/

#ifndef DJINTERP_DB_ARANGODB_HPP
#define DJINTERP_DB_ARANGODB_HPP 1

// djinterp
#include "../../../../env/env.h"  // D_ENV_LANG_IS_CPP17_OR_HIGHER: the floor
// re_std
#include "../../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint8_t,
                                                          // uint32_t, uint16_t,
                                                          // int64_t

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// djinterp
#include "../../../../cpp/djinterp.hpp"           // framework root
#include "../db_common.hpp"                       // NS_ARANGODB
#include "../../../../cpp/meta/type_utility.hpp"  // clean_t, DSelf
#include "../../env/arangodb/env_arangodb.h"      // D_ENV_ARANGO_*
#include "../database_connection.hpp"             // DDatabaseConnection,
                                                  // DConnectionConfig,
                                                  // DDatabaseType
#include "./arangodb_codes.hpp"                   // its enums' values


NS_DJINTERP
NS_DB
NS_ARANGODB


//==============================================================================
// 1.  VELOCYPACK VALUE TYPES
//==============================================================================
// ArangoDB stores and transmits data in VelocyPack (VPack), a compact
// binary format that is a superset of JSON. Every VPack value has a
// type tag. These are declared here so that VelocyPack headers do not
// need to be included.
//
// Source: VelocyPack specification and velocypack/velocypack-common.h.

// DVpackType
//   enumeration: VelocyPack value types. Values: arangodb_codes.hpp, 1.
enum class DVpackType : re_std::uint8_t
{
    type_none        = D_VPACK_TYPE_NONE_V,
    type_null        = D_VPACK_TYPE_NULL_V,
    type_bool_false  = D_VPACK_TYPE_BOOL_FALSE_V,
    type_bool_true   = D_VPACK_TYPE_BOOL_TRUE_V,
    type_double      = D_VPACK_TYPE_DOUBLE_V,
    type_utc_date    = D_VPACK_TYPE_UTC_DATE_V,
    type_external    = D_VPACK_TYPE_EXTERNAL_V,
    type_min_key     = D_VPACK_TYPE_MIN_KEY_V,
    type_max_key     = D_VPACK_TYPE_MAX_KEY_V,
    type_int         = D_VPACK_TYPE_INT_V,
    type_uint        = D_VPACK_TYPE_UINT_V,
    type_small_int   = D_VPACK_TYPE_SMALL_INT_V,
    type_string      = D_VPACK_TYPE_STRING_V,
    type_long_string = D_VPACK_TYPE_LONG_STRING_V,
    type_binary      = D_VPACK_TYPE_BINARY_V,
    type_bcd         = D_VPACK_TYPE_BCD_V,
    type_array       = D_VPACK_TYPE_ARRAY_V,
    type_object      = D_VPACK_TYPE_OBJECT_V,
    type_custom      = D_VPACK_TYPE_CUSTOM_V
};


//==============================================================================
// 2.  COLLECTION TYPES
//==============================================================================

// DArangoCollectionType
//   enumeration: ArangoDB collection types.
// value 2 = document collection, value 3 = edge collection.
// These match the integer values used in the ArangoDB REST API.
enum class DArangoCollectionType : int
{
    document = 2,
    edge     = 3
};


//==============================================================================
// 3.  TYPE MAPPING
//==============================================================================

// vpack_type_to_field_type
//   function: maps a VelocyPack value type to the generic djinterp
// DFieldType. Because ArangoDB is schema-free and JSON-based, many
// VPack types map to string or custom.
inline
DFieldType vpack_type_to_field_type(
    DVpackType _vpack
) noexcept
{
    switch (_vpack)
    {
        case DVpackType::type_null:
            return DFieldType::null;

        case DVpackType::type_bool_false:
        case DVpackType::type_bool_true:
            return DFieldType::boolean;

        case DVpackType::type_int:
        case DVpackType::type_uint:
        case DVpackType::type_small_int:
            return DFieldType::big_integer;

        case DVpackType::type_double:
            return DFieldType::floating_point;

        case DVpackType::type_bcd:
            return DFieldType::decimal;

        case DVpackType::type_string:
        case DVpackType::type_long_string:
            return DFieldType::string;

        case DVpackType::type_binary:
            return DFieldType::binary;

        case DVpackType::type_utc_date:
            return DFieldType::timestamp;

        case DVpackType::type_array:
            return DFieldType::array;

        case DVpackType::type_object:
            return DFieldType::json;

        case DVpackType::type_none:
        case DVpackType::type_external:
        case DVpackType::type_min_key:
        case DVpackType::type_max_key:
        case DVpackType::type_custom:
        default:
            return DFieldType::custom;
    }
}

// field_type_to_arango_json
//   function: returns the conventional JSON type name for a given
// DFieldType as it would appear in ArangoDB schema validation
// definitions.
inline
const char* field_type_to_arango_json(
    DFieldType _type
) noexcept
{
    switch (_type)
    {
        case DFieldType::null:           return "null";
        case DFieldType::boolean:        return "boolean";
        case DFieldType::integer:
        case DFieldType::big_integer:    return "integer";
        case DFieldType::floating_point:
        case DFieldType::decimal:        return "number";
        case DFieldType::string:
        case DFieldType::date:
        case DFieldType::time:
        case DFieldType::datetime:
        case DFieldType::timestamp:
        case DFieldType::uuid:
        case DFieldType::xml:            return "string";
        case DFieldType::binary:         return "string";
        case DFieldType::json:           return "object";
        case DFieldType::array:          return "array";
        case DFieldType::custom:
        default:                         return "string";
    }
}


//==============================================================================
// 4.  FEATURE SUPPORT (compile-time, version × edition gated)
//==============================================================================

// arango_type_support
//   struct: compile-time data type and model availability flags.
struct arango_type_support
{
#if D_ENV_ARANGO_DETECTED

    // multi-model
    static constexpr bool has_document_collections =
    #if D_ENV_ARANGO_HAS_DOCUMENT_COLLECTIONS
        true;
    #else
        false;
    #endif
    static constexpr bool has_edge_collections =
    #if D_ENV_ARANGO_HAS_EDGE_COLLECTIONS
        true;
    #else
        false;
    #endif
    static constexpr bool has_named_graphs =
    #if D_ENV_ARANGO_HAS_NAMED_GRAPHS
        true;
    #else
        false;
    #endif

    // schema
    static constexpr bool has_schema_validation =
    #if D_ENV_ARANGO_HAS_SCHEMA_VALIDATION
        true;
    #else
        false;
    #endif
    static constexpr bool has_computed_values =
    #if D_ENV_ARANGO_HAS_COMPUTED_VALUES
        true;
    #else
        false;
    #endif
    static constexpr bool has_key_generators =
    #if D_ENV_ARANGO_HAS_KEY_GENERATORS
        true;
    #else
        false;
    #endif

    // protocol
    static constexpr bool has_velocypack =
    #if D_ENV_ARANGO_HAS_VELOCYPACK
        true;
    #else
        false;
    #endif
    static constexpr bool has_http2 =
    #if D_ENV_ARANGO_HAS_HTTP2
        true;
    #else
        false;
    #endif
    static constexpr bool has_vst_protocol =
    #if D_ENV_ARANGO_HAS_VST_PROTOCOL
        true;
    #else
        false;
    #endif

#else
    static constexpr bool has_document_collections = false;
    static constexpr bool has_edge_collections     = false;
    static constexpr bool has_named_graphs         = false;
    static constexpr bool has_schema_validation    = false;
    static constexpr bool has_computed_values      = false;
    static constexpr bool has_key_generators       = false;
    static constexpr bool has_velocypack           = false;
    static constexpr bool has_http2                = false;
    static constexpr bool has_vst_protocol         = false;
#endif
};

// arango_feature_support
//   struct: compile-time feature availability flags.
struct arango_feature_support
{
#if D_ENV_ARANGO_DETECTED

    // AQL
    static constexpr bool has_aql =
    #if D_ENV_ARANGO_HAS_AQL
        true;
    #else
        false;
    #endif
    static constexpr bool has_aql_window =
    #if D_ENV_ARANGO_HAS_AQL_WINDOW
        true;
    #else
        false;
    #endif
    static constexpr bool has_aql_k_paths =
    #if D_ENV_ARANGO_HAS_AQL_K_PATHS
        true;
    #else
        false;
    #endif
    static constexpr bool has_aql_all_shortest_paths =
    #if D_ENV_ARANGO_HAS_AQL_ALL_SHORTEST_PATHS
        true;
    #else
        false;
    #endif
    static constexpr bool has_aql_late_materialization =
    #if D_ENV_ARANGO_HAS_AQL_LATE_MATERIALIZATION
        true;
    #else
        false;
    #endif
    static constexpr bool has_aql_insert_update =
    #if D_ENV_ARANGO_HAS_AQL_INSERT_UPDATE
        true;
    #else
        false;
    #endif

    // search
    static constexpr bool has_arangosearch =
    #if D_ENV_ARANGO_HAS_ARANGOSEARCH
        true;
    #else
        false;
    #endif
    static constexpr bool has_search_alias_views =
    #if D_ENV_ARANGO_HAS_SEARCH_ALIAS_VIEWS
        true;
    #else
        false;
    #endif
    static constexpr bool has_analyzers =
    #if D_ENV_ARANGO_HAS_ANALYZERS
        true;
    #else
        false;
    #endif
    static constexpr bool has_nested_search =
    #if D_ENV_ARANGO_HAS_NESTED_SEARCH
        true;
    #else
        false;
    #endif
    static constexpr bool has_search_highlight =
    #if D_ENV_ARANGO_HAS_SEARCH_HIGHLIGHT
        true;
    #else
        false;
    #endif

    // indexes
    static constexpr bool has_index_inverted =
    #if D_ENV_ARANGO_HAS_INDEX_INVERTED
        true;
    #else
        false;
    #endif
    static constexpr bool has_index_mdi =
    #if D_ENV_ARANGO_HAS_INDEX_MDI
        true;
    #else
        false;
    #endif
    static constexpr bool has_index_mdi_prefixed =
    #if D_ENV_ARANGO_HAS_INDEX_MDI_PREFIXED
        true;
    #else
        false;
    #endif
    static constexpr bool has_index_ttl =
    #if D_ENV_ARANGO_HAS_INDEX_TTL
        true;
    #else
        false;
    #endif
    static constexpr bool has_stored_values =
    #if D_ENV_ARANGO_HAS_STORED_VALUES
        true;
    #else
        false;
    #endif
    static constexpr bool has_cache_on_index =
    #if D_ENV_ARANGO_HAS_CACHE_ON_INDEX
        true;
    #else
        false;
    #endif

    // graph (enterprise)
    static constexpr bool has_smart_graphs =
    #if D_ENV_ARANGO_HAS_SMART_GRAPHS
        true;
    #else
        false;
    #endif
    static constexpr bool has_enterprise_graphs =
    #if D_ENV_ARANGO_HAS_ENTERPRISE_GRAPHS
        true;
    #else
        false;
    #endif
    static constexpr bool has_satellite_graphs =
    #if D_ENV_ARANGO_HAS_SATELLITE_GRAPHS
        true;
    #else
        false;
    #endif
    static constexpr bool has_pregel =
    #if D_ENV_ARANGO_HAS_PREGEL
        true;
    #else
        false;
    #endif

    // transactions
    static constexpr bool has_streaming_trx =
    #if D_ENV_ARANGO_HAS_STREAMING_TRX
        true;
    #else
        false;
    #endif
    static constexpr bool has_cluster_trx =
    #if D_ENV_ARANGO_HAS_CLUSTER_TRX
        true;
    #else
        false;
    #endif

    // clustering
    static constexpr bool has_oneshard =
    #if D_ENV_ARANGO_HAS_ONESHARD
        true;
    #else
        false;
    #endif
    static constexpr bool has_satellite_collections =
    #if D_ENV_ARANGO_HAS_SATELLITE_COLLECTIONS
        true;
    #else
        false;
    #endif
    static constexpr bool has_smart_joins =
    #if D_ENV_ARANGO_HAS_SMART_JOINS
        true;
    #else
        false;
    #endif
    static constexpr bool has_dc2dc_repl =
    #if D_ENV_ARANGO_HAS_DC2DC_REPL
        true;
    #else
        false;
    #endif

    // security
    static constexpr bool has_encryption_at_rest =
    #if D_ENV_ARANGO_HAS_ENCRYPTION_AT_REST
        true;
    #else
        false;
    #endif
    static constexpr bool has_audit_log =
    #if D_ENV_ARANGO_HAS_AUDIT_LOG
        true;
    #else
        false;
    #endif
    static constexpr bool has_auth_ldap =
    #if D_ENV_ARANGO_HAS_AUTH_LDAP
        true;
    #else
        false;
    #endif

    // backup
    static constexpr bool has_hot_backup =
    #if D_ENV_ARANGO_HAS_HOT_BACKUP
        true;
    #else
        false;
    #endif

    // foxx
    static constexpr bool has_foxx =
    #if D_ENV_ARANGO_HAS_FOXX
        true;
    #else
        false;
    #endif

    // edition
    static constexpr bool is_enterprise =
    #if D_ENV_ARANGO_IS_ENTERPRISE
        true;
    #else
        false;
    #endif

    // composite
    static constexpr bool has_modern_search =
    #if D_ENV_ARANGO_HAS_MODERN_SEARCH
        true;
    #else
        false;
    #endif
    static constexpr bool has_modern_aql =
    #if D_ENV_ARANGO_HAS_MODERN_AQL
        true;
    #else
        false;
    #endif
    static constexpr bool has_modern_graph =
    #if D_ENV_ARANGO_HAS_MODERN_GRAPH
        true;
    #else
        false;
    #endif
    static constexpr bool is_fully_modern =
    #if D_ENV_ARANGO_IS_FULLY_MODERN
        true;
    #else
        false;
    #endif

#else
    static constexpr bool has_aql                      = false;
    static constexpr bool has_aql_window               = false;
    static constexpr bool has_aql_k_paths              = false;
    static constexpr bool has_aql_all_shortest_paths   = false;
    static constexpr bool has_aql_late_materialization  = false;
    static constexpr bool has_aql_insert_update        = false;
    static constexpr bool has_arangosearch             = false;
    static constexpr bool has_search_alias_views       = false;
    static constexpr bool has_analyzers                = false;
    static constexpr bool has_nested_search            = false;
    static constexpr bool has_search_highlight         = false;
    static constexpr bool has_index_inverted           = false;
    static constexpr bool has_index_mdi                = false;
    static constexpr bool has_index_mdi_prefixed       = false;
    static constexpr bool has_index_ttl                = false;
    static constexpr bool has_stored_values            = false;
    static constexpr bool has_cache_on_index           = false;
    static constexpr bool has_smart_graphs             = false;
    static constexpr bool has_enterprise_graphs        = false;
    static constexpr bool has_satellite_graphs         = false;
    static constexpr bool has_pregel                   = false;
    static constexpr bool has_streaming_trx            = false;
    static constexpr bool has_cluster_trx              = false;
    static constexpr bool has_oneshard                 = false;
    static constexpr bool has_satellite_collections    = false;
    static constexpr bool has_smart_joins              = false;
    static constexpr bool has_dc2dc_repl               = false;
    static constexpr bool has_encryption_at_rest       = false;
    static constexpr bool has_audit_log                = false;
    static constexpr bool has_auth_ldap                = false;
    static constexpr bool has_hot_backup               = false;
    static constexpr bool has_foxx                     = false;
    static constexpr bool is_enterprise                = false;
    static constexpr bool has_modern_search            = false;
    static constexpr bool has_modern_aql               = false;
    static constexpr bool has_modern_graph             = false;
    static constexpr bool is_fully_modern              = false;
#endif
};


//==============================================================================
// 5.  VERSION INFORMATION
//==============================================================================

// DArangoVersionInfo
//   struct: compile-time version decomposition.
// ArangoDB uses semantic versioning (MAJOR.MINOR.PATCH) encoded as
// MAJOR*10000 + MINOR*100 + PATCH.
struct DArangoVersionInfo
{
#if D_ENV_ARANGO_DETECTED
    static constexpr bool          detected = true;
    static constexpr re_std::uint32_t id       = D_ENV_ARANGO_VERSION_ID;
    static constexpr re_std::uint16_t major    = D_ENV_ARANGO_VERSION_MAJOR;
    static constexpr re_std::uint16_t minor    = D_ENV_ARANGO_VERSION_MINOR;
    static constexpr re_std::uint16_t patch    = D_ENV_ARANGO_VERSION_PATCH;
    static constexpr const char*   string   = D_ENV_ARANGO_VERSION_STRING;
#else
    static constexpr bool          detected = false;
    static constexpr re_std::uint32_t id       = 0;
    static constexpr re_std::uint16_t major    = 0;
    static constexpr re_std::uint16_t minor    = 0;
    static constexpr re_std::uint16_t patch    = 0;
    static constexpr const char*   string   = "not detected";
#endif

    static constexpr
    bool at_least(
        re_std::uint16_t _major,
        re_std::uint16_t _minor,
        re_std::uint16_t _patch
    ) noexcept
    {
        return id >= (_major * 10000u + _minor * 100u + _patch);
    }
};


//==============================================================================
// 6.  ARANGODB CONNECTION CONFIGURATION
//==============================================================================

// DArangoAuthMethod
//   enumeration: authentication methods for ArangoDB HTTP API.
enum class DArangoAuthMethod : re_std::uint8_t
{
    none     = 0,       // no authentication
    basic    = 1,       // HTTP Basic
    jwt      = 2        // JWT token
};

// DArangoConnectConfig
//   struct: ArangoDB-specific connection configuration.
// ArangoDB uses HTTP endpoints instead of host:port with a wire
// protocol. The endpoint URL includes the scheme (http:// or
// https://) and port (default 8529).
struct DArangoConnectConfig
{
    std::string           m_endpoint;
    std::string           m_database_name;
    std::string           m_username;
    std::string           m_password;
    std::string           m_jwt_token;
    DArangoAuthMethod    m_auth_method;
    std::size_t           m_cursor_batch_size;
    int                   m_connect_timeout_seconds;
    int                   m_request_timeout_seconds;
    bool                  m_use_vst;
    bool                  m_verify_ssl;

    std::map<std::string, std::string> m_extra_headers;

    DArangoConnectConfig()
        : m_endpoint("http://localhost:8529")
        , m_database_name("_system")
        , m_auth_method(DArangoAuthMethod::basic)
        , m_cursor_batch_size(1000)
        , m_connect_timeout_seconds(10)
        , m_request_timeout_seconds(300)
        , m_use_vst(false)
        , m_verify_ssl(true)
    {}

    explicit DArangoConnectConfig(const std::string& _endpoint)
        : m_endpoint(_endpoint)
        , m_database_name("_system")
        , m_auth_method(DArangoAuthMethod::basic)
        , m_cursor_batch_size(1000)
        , m_connect_timeout_seconds(10)
        , m_request_timeout_seconds(300)
        , m_use_vst(false)
        , m_verify_ssl(true)
    {}

    // with_jwt
    //   function: factory for JWT-authenticated connection.
    static
    DArangoConnectConfig with_jwt(
        const std::string& _endpoint,
        const std::string& _token
    )
    {
        DArangoConnectConfig config(_endpoint);

        config.m_auth_method = DArangoAuthMethod::jwt;
        config.m_jwt_token   = _token;

        return config;
    }

    // with_credentials
    //   function: factory for basic-auth connection.
    static
    DArangoConnectConfig with_credentials(
        const std::string& _endpoint,
        const std::string& _user,
        const std::string& _password,
        const std::string& _database = "_system"
    )
    {
        DArangoConnectConfig config(_endpoint);

        config.m_username      = _user;
        config.m_password      = _password;
        config.m_database_name = _database;

        return config;
    }
};


//==============================================================================
// 7.  ARANGODB CONNECTION
//==============================================================================

// DArangoConnection
//   class: concrete ArangoDB connection implementation.
// This is the CRTP leaf class; _impl methods are defined in
// arangodb.cpp which uses the fuerte driver or direct HTTP calls.
//
// ArangoDB is multi-model (documents, graphs, key-value) and uses
// AQL instead of SQL. The generic execute_query() is mapped to
// execute_aql() internally to satisfy the CRTP connection interface.
//
// Usage:
//   DArangoConnection conn;
//   conn.connect(DArangoConnectConfig::with_credentials(
//       "http://localhost:8529", "root", "", "mydb"));
//   auto result = conn.execute_aql("FOR d IN myCollection RETURN d");
class DArangoConnection
    : public DDatabaseConnection<DArangoConnection,
                                 DDatabaseType::arangodb>
{
public:
    using base_type       = DDatabaseConnection<
        DArangoConnection, DDatabaseType::arangodb>;
    using type_support    = arango_type_support;
    using feature_support = arango_feature_support;
    using version_info    = DArangoVersionInfo;

    DArangoConnection()
        : base_type()
    {}

    explicit DArangoConnection(const DConnectionConfig& _config)
        : base_type(_config)
    {}

    explicit DArangoConnection(const DArangoConnectConfig& _config)
        : base_type()
        , m_arango_config(_config)
    {
        // map arango endpoint into the generic config
        this->m_config.m_host     = _config.m_endpoint;
        this->m_config.m_database = _config.m_database_name;
        this->m_config.m_username = _config.m_username;
        this->m_config.m_password = _config.m_password;
    }

    ~DArangoConnection() = default;

    // disable copying
    DArangoConnection(
        const DArangoConnection&
    ) = delete;
    DArangoConnection& operator=(
        const DArangoConnection&
    ) = delete;

    // enable moving
    DArangoConnection(
        DArangoConnection&&
    ) noexcept = default;
    DArangoConnection& operator=(
        DArangoConnection&&
    ) noexcept = default;

    // -----------------------------------------------------------------
    // AQL execution
    // -----------------------------------------------------------------

    // execute_aql
    //   function: executes an AQL query and returns the result as a
    // JSON string (or VelocyPack if configured).
    D_NODISCARD DResult<std::string> execute_aql(
        const std::string& _aql
    )
    {
        return this->run_guarded(
            [this, &_aql]()
            {
                return self().execute_aql_impl(_aql);
            });
    }

    // execute_aql (with bind variables)
    //   function: executes an AQL query with named bind variables.
    D_NODISCARD DResult<std::string> execute_aql(
        const std::string&                        _aql,
        const std::map<std::string, std::string>& _bind_vars
    )
    {
        return this->run_guarded(
            [this, &_aql, &_bind_vars]()
            {
                return self().execute_aql_bind_impl(_aql, _bind_vars);
            });
    }

    // explain_aql
    //   function: returns the execution plan for an AQL query
    // without running it.
    D_NODISCARD DResult<std::string> explain_aql(
        const std::string& _aql
    ) const
    {
        return this->ask_guarded(
            [this, &_aql]()
            {
                return self().explain_aql_impl(_aql);
            });
    }

    // -----------------------------------------------------------------
    // document CRUD
    // -----------------------------------------------------------------

    // insert_document
    //   function: inserts a JSON document into a collection.
    // returns the document key (_key).
    D_NODISCARD DResult<std::string> insert_document(
        const std::string& _collection,
        const std::string& _json_document
    )
    {
        return this->run_guarded(
            [this, &_collection, &_json_document]()
            {
                return self().insert_document_impl(_collection,
                                           _json_document);
            });
    }

    // get_document
    //   function: retrieves a document by collection and key.
    // returns the document as a JSON string.
    D_NODISCARD DResult<std::string> get_document(
        const std::string& _collection,
        const std::string& _key
    ) const
    {
        return this->ask_guarded(
            [this, &_collection, &_key]()
            {
                return self().get_document_impl(_collection, _key);
            });
    }

    // update_document
    //   function: partially updates a document (merge patch).
    D_NODISCARD DResult<void> update_document(
        const std::string& _collection,
        const std::string& _key,
        const std::string& _json_patch
    )
    {
        return this->run_guarded(
            [this, &_collection, &_key, &_json_patch]()
            {
                return self().update_document_impl(_collection,
                                                   _key,
                                                   _json_patch);
            });
    }

    // replace_document
    //   function: fully replaces a document.
    D_NODISCARD DResult<void> replace_document(
        const std::string& _collection,
        const std::string& _key,
        const std::string& _json_document
    )
    {
        return this->run_guarded(
            [this, &_collection, &_key, &_json_document]()
            {
                return self().replace_document_impl(_collection, _key,
                                     _json_document);
            });
    }

    // remove_document
    //   function: removes a document by key.
    D_NODISCARD DResult<void> remove_document(
        const std::string& _collection,
        const std::string& _key
    )
    {
        return this->run_guarded(
            [this, &_collection, &_key]()
            {
                return self().remove_document_impl(_collection, _key);
            });
    }

    // -----------------------------------------------------------------
    // collection management
    // -----------------------------------------------------------------

    // create_collection
    //   function: creates a new collection.
    D_NODISCARD DResult<void> create_collection(
        const std::string&     _name,
        DArangoCollectionType  _type = DArangoCollectionType::document
    )
    {
        return this->run_guarded(
            [this, &_name, _type]()
            {
                return self().create_collection_impl(_name,
                                      static_cast<int>(_type));
            });
    }

    // drop_collection
    //   function: drops a collection.
    D_NODISCARD DResult<void> drop_collection(
        const std::string& _name
    )
    {
        return this->run_guarded(
            [this, &_name]()
            {
                return self().drop_collection_impl(_name);
            });
    }

    // has_collection
    //   function: tests whether a collection exists.
    D_NODISCARD DResult<bool> has_collection(
        const std::string& _name
    ) const
    {
        return this->ask_guarded(
            [this, &_name]()
            {
                return self().has_collection_impl(_name);
            });
    }

    // list_collections
    //   function: returns all collection names in the current
    // database.
    D_NODISCARD DResult<std::vector<std::string>> list_collections() const
    {
        return this->ask_guarded(
            [this]()
            {
                return self().list_collections_impl();
            });
    }

    // -----------------------------------------------------------------
    // graph operations
    // -----------------------------------------------------------------

    // create_graph
    //   function: creates a named graph with the given edge
    // definition (provided as a JSON string).
    D_NODISCARD DResult<void> create_graph(
        const std::string& _name
    )
    {
        return this->run_guarded(
            [this, &_name]()
            {
                return self().create_graph_impl(_name);
            });
    }

    // traverse
    //   function: performs a graph traversal from the given start
    // vertex, up to the given depth. Returns the result as JSON.
    D_NODISCARD DResult<std::string> traverse(
        const std::string& _graph_name,
        const std::string& _start_vertex,
        int                _max_depth
    )
    {
        return this->run_guarded(
            [this, &_graph_name, &_start_vertex, _max_depth]()
            {
                return self().traverse_impl(_graph_name,
                                     _start_vertex,
                                     _max_depth);
            });
    }

    // shortest_path
    //   function: finds the shortest path between two vertices
    // in a named graph. Returns the result as JSON.
    D_NODISCARD DResult<std::string> shortest_path(
        const std::string& _graph_name,
        const std::string& _from,
        const std::string& _to
    )
    {
        return this->run_guarded(
            [this, &_graph_name, &_from, &_to]()
            {
                return self().shortest_path_impl(_graph_name, _from, _to);
            });
    }

    // -----------------------------------------------------------------
    // streaming transactions
    // -----------------------------------------------------------------

    // begin_stream_trx
    //   function: begins a streaming transaction over the listed
    // collections. Returns a transaction ID.
    D_NODISCARD DResult<std::string> begin_stream_trx(
        const std::vector<std::string>& _collections
    )
    {
        return this->run_guarded(
            [this, &_collections]()
            {
                return self().begin_stream_trx_impl(_collections);
            });
    }

    // commit_trx
    //   function: commits a streaming transaction by ID.
    D_NODISCARD DResult<void> commit_trx(
        const std::string& _trx_id
    )
    {
        return this->run_guarded(
            [this, &_trx_id]()
            {
                return self().commit_trx_impl(_trx_id);
            });
    }

    // abort_trx
    //   function: aborts a streaming transaction by ID.
    D_NODISCARD DResult<void> abort_trx(
        const std::string& _trx_id
    )
    {
        return this->run_guarded(
            [this, &_trx_id]()
            {
                return self().abort_trx_impl(_trx_id);
            });
    }

    // -----------------------------------------------------------------
    // cursor iteration
    // -----------------------------------------------------------------

    // create_cursor
    //   function: creates a server-side cursor for an AQL query.
    // Returns a cursor ID for batch iteration.
    D_NODISCARD DResult<std::string> create_cursor(
        const std::string& _aql
    )
    {
        return this->run_guarded(
            [this, &_aql]()
            {
                return self().create_cursor_impl(_aql);
            });
    }

    // next_batch
    //   function: retrieves the next batch of results from a cursor.
    // Returns the batch as JSON.
    D_NODISCARD DResult<std::string> next_batch(
        const std::string& _cursor_id
    )
    {
        return this->run_guarded(
            [this, &_cursor_id]()
            {
                return self().next_batch_impl(_cursor_id);
            });
    }

    // -----------------------------------------------------------------
    // index management
    // -----------------------------------------------------------------

    // create_index
    //   function: creates an index on a collection. The index
    // definition is provided as a JSON string.
    D_NODISCARD DResult<void> create_index(
        const std::string& _collection,
        const std::string& _index_def_json
    )
    {
        return this->run_guarded(
            [this, &_collection, &_index_def_json]()
            {
                return self().create_index_impl(_collection, _index_def_json);
            });
    }

    // list_indexes
    //   function: returns the indexes on a collection as JSON.
    D_NODISCARD DResult<std::string> list_indexes(
        const std::string& _collection
    ) const
    {
        return this->ask_guarded(
            [this, &_collection]()
            {
                return self().list_indexes_impl(_collection);
            });
    }

    // -----------------------------------------------------------------
    // view management (ArangoSearch)
    // -----------------------------------------------------------------

    // create_view
    //   function: creates an ArangoSearch View with the given
    // definition (JSON string).
    D_NODISCARD DResult<void> create_view(
        const std::string& _name,
        const std::string& _view_def_json
    )
    {
        return this->run_guarded(
            [this, &_name, &_view_def_json]()
            {
                return self().create_view_impl(_name, _view_def_json);
            });
    }

    // -----------------------------------------------------------------
    // database-level operations
    // -----------------------------------------------------------------

    // current_database
    //   function: returns the name of the current database.
    std::string current_database() const
    {
        return self().current_database_impl();
    }

    // list_databases
    //   function: returns the names of all accessible databases.
    D_NODISCARD DResult<std::vector<std::string>> list_databases() const
    {
        return this->ask_guarded(
            [this]()
            {
                return self().list_databases_impl();
            });
    }

    // -----------------------------------------------------------------
    // feature queries (compile-time)
    // -----------------------------------------------------------------

    static constexpr
    bool supports_arangosearch() noexcept
    {
        return feature_support::has_arangosearch;
    }

    static constexpr
    bool supports_streaming_trx() noexcept
    {
        return feature_support::has_streaming_trx;
    }

    static constexpr
    bool supports_smart_graphs() noexcept
    {
        return feature_support::has_smart_graphs;
    }

    static constexpr
    bool supports_inverted_index() noexcept
    {
        return feature_support::has_index_inverted;
    }

    static constexpr
    bool supports_aql_window() noexcept
    {
        return feature_support::has_aql_window;
    }

    static constexpr
    bool supports_schema_validation() noexcept
    {
        return type_support::has_schema_validation;
    }

    static constexpr
    bool supports_modern_search() noexcept
    {
        return feature_support::has_modern_search;
    }

    static constexpr
    bool is_enterprise() noexcept
    {
        return feature_support::is_enterprise;
    }

    // -----------------------------------------------------------------
    // type mapping
    // -----------------------------------------------------------------

    static
    DFieldType map_vpack_type(
        DVpackType _vpack
    ) noexcept
    {
        return vpack_type_to_field_type(_vpack);
    }

    static
    const char* json_type_name(
        DFieldType _type
    ) noexcept
    {
        return field_type_to_arango_json(_type);
    }

    // -----------------------------------------------------------------
    // configuration
    // -----------------------------------------------------------------

    const DArangoConnectConfig& get_arango_config() const noexcept
    {
        return m_arango_config;
    }

    void set_arango_config(
        const DArangoConnectConfig& _config
    )
    {
        m_arango_config     = _config;
        this->m_config.m_host     = _config.m_endpoint;
        this->m_config.m_database = _config.m_database_name;
        this->m_config.m_username = _config.m_username;
        this->m_config.m_password = _config.m_password;
    }

    // -----------------------------------------------------------------
    // _impl methods (defined in arangodb.cpp)
    // -----------------------------------------------------------------

    DResult<void> connect_impl();
    void disconnect_impl();
    bool is_connected_impl() const;
    bool ping_impl() const;

    // generic execute_query/execute_update map to AQL
    auto execute_query_impl(
        const std::string& _query
    ) -> DResult<std::unique_ptr< DResultSet<struct DArangoResultSetImpl>>>;
    DResult<re_std::int64_t> execute_update_impl(
        const std::string& _query
    );
    DResult<bool> execute_impl(
        const std::string& _query
    );

    std::string get_server_version_impl() const;
    std::string get_last_error_impl() const;
    int get_last_error_code_impl() const;
    DResult<re_std::int64_t> get_last_insert_id_impl() const;
    re_std::int64_t get_affected_rows_impl() const;

    // ArangoDB-specific _impl methods
    DResult<std::string> execute_aql_impl(
        const std::string& _aql
    );
    DResult<std::string> execute_aql_bind_impl(
        const std::string&                        _aql,
        const std::map<std::string, std::string>& _bind_vars
    );
    DResult<std::string> explain_aql_impl(
        const std::string& _aql
    ) const;
    DResult<std::string> insert_document_impl(
        const std::string& _collection,
        const std::string& _json
    );
    DResult<std::string> get_document_impl(
        const std::string& _collection,
        const std::string& _key
    ) const;
    DResult<void> update_document_impl(
        const std::string& _collection,
        const std::string& _key,
        const std::string& _json
    );
    DResult<void> replace_document_impl(
        const std::string& _collection,
        const std::string& _key,
        const std::string& _json
    );
    DResult<void> remove_document_impl(
        const std::string& _collection,
        const std::string& _key
    );
    DResult<void> create_collection_impl(
        const std::string& _name,
        int                _type
    );
    DResult<void> drop_collection_impl(
        const std::string& _name
    );
    DResult<bool> has_collection_impl(
        const std::string& _name
    ) const;
    DResult<std::vector<std::string>> list_collections_impl() const;
    DResult<void> create_graph_impl(
        const std::string& _name
    );
    DResult<std::string> traverse_impl(
        const std::string& _graph,
        const std::string& _start,
        int                _depth
    );
    DResult<std::string> shortest_path_impl(
        const std::string& _graph,
        const std::string& _from,
        const std::string& _to
    );
    DResult<std::string> begin_stream_trx_impl(
        const std::vector<std::string>& _collections
    );
    DResult<void> commit_trx_impl(
        const std::string& _trx_id
    );
    DResult<void> abort_trx_impl(
        const std::string& _trx_id
    );
    DResult<std::string> create_cursor_impl(
        const std::string& _aql
    );
    DResult<std::string> next_batch_impl(
        const std::string& _cursor_id
    );
    DResult<void> create_index_impl(
        const std::string& _collection,
        const std::string& _index_def
    );
    DResult<std::string> list_indexes_impl(
        const std::string& _collection
    ) const;
    DResult<void> create_view_impl(
        const std::string& _name,
        const std::string& _view_def
    );
    std::string current_database_impl() const;
    DResult<std::vector<std::string>> list_databases_impl() const;

    // transaction _impl (for the generic CRTP chain)
    DResult<void> begin_transaction_impl();
    DResult<void> commit_impl();
    DResult<void> rollback_impl();

    // version-gated methods

#if D_ENV_ARANGO_DETECTED
    #if D_ENV_ARANGO_HAS_SCHEMA_VALIDATION
    // set_collection_schema
    //   function: sets JSON Schema validation on a collection.
    // Available since ArangoDB 3.7.
    D_NODISCARD DResult<void> set_collection_schema(
        const std::string& _collection,
        const std::string& _schema_json
    );
    #endif

    #if D_ENV_ARANGO_HAS_COMPUTED_VALUES
    // set_computed_values
    //   function: configures computed values on a collection.
    // Available since ArangoDB 3.10.
    D_NODISCARD DResult<void> set_computed_values(
        const std::string& _collection,
        const std::string& _config_json
    );
    #endif

    #if D_ENV_ARANGO_HAS_SEARCH_HIGHLIGHT
    // search_highlight
    //   function: executes an AQL SEARCH query with highlighting.
    // Available since ArangoDB 3.11.
    D_NODISCARD DResult<std::string> search_highlight(
        const std::string& _aql
    );
    #endif

    #if D_ENV_ARANGO_HAS_INDEX_MDI_PREFIXED
    // create_mdi_prefixed_index
    //   function: creates a prefixed multi-dimensional index.
    // Available since ArangoDB 3.12.
    D_NODISCARD DResult<void> create_mdi_prefixed_index(
        const std::string& _collection,
        const std::string& _index_def
    );
    #endif

    #if D_ENV_ARANGO_HAS_HOT_BACKUP
    // create_hot_backup / restore_hot_backup
    //   functions: cluster-wide hot backup. Enterprise only, 3.5.1+.
    D_NODISCARD DResult<std::string> create_hot_backup();
    D_NODISCARD DResult<void> restore_hot_backup(
        const std::string& _backup_id
    );
    #endif
#endif  // D_ENV_ARANGO_DETECTED

private:
    DArangoConnectConfig m_arango_config;

    DArangoConnection& self()
    {
        return *this;
    }

    const DArangoConnection& self() const
    {
        return *this;
    }
};


//==============================================================================
// 8.  FORWARD DECLARATIONS
//==============================================================================

// DArangoResultSetImpl
//   struct: forward declaration of the ArangoDB result set
// implementation.
// forward declarations
struct DArangoResultSetImpl;

// ===========================================================================
//                   CAPABILITY DETECTION (traits & concepts)
// ===========================================================================
//   Folded in from the former arango_traits.hpp / arango_concepts.hpp so
// detection lives with the connection it describes. Traits build at C++17;
// concepts under C++20.


//==============================================================================
// 9.  EXPRESSION DETECTORS
//==============================================================================

// -------------------------------------------------------------------------
// A.  AQL execution
// -------------------------------------------------------------------------

// arango_execute_aql_t
//   detector: execute_aql(const std::string&) method.
template<typename Type>
using arango_execute_aql_t = decltype(std::declval<Type&>().execute_aql(
                                 std::declval<const std::string&>()));

// arango_explain_aql_t
//   detector: explain_aql(const std::string&) const method.
template<typename Type>
using arango_explain_aql_t = decltype(std::declval<const Type&>().explain_aql(
                                 std::declval<const std::string&>()));

// -------------------------------------------------------------------------
// B.  document CRUD
// -------------------------------------------------------------------------

// arango_insert_document_t
//   detector: insert_document(const std::string&, const std::string&)
// method.
template<typename Type>
using arango_insert_document_t = decltype(std::declval<Type&>().insert_document(
                                     std::declval<const std::string&>(),
                                     std::declval<const std::string&>()));

// arango_get_document_t
//   detector: get_document(const std::string&, const std::string&)
// const method.
template<typename Type>
using arango_get_document_t = decltype(std::declval<const Type&>().get_document(
                                  std::declval<const std::string&>(),
                                  std::declval<const std::string&>()));

// arango_update_document_t
//   detector: update_document(const std::string&, const std::string&,
// const std::string&) method.
template<typename Type>
using arango_update_document_t = decltype(std::declval<Type&>().update_document(
                                     std::declval<const std::string&>(),
                                     std::declval<const std::string&>(),
                                     std::declval<const std::string&>()));

// arango_replace_document_t
//   detector: replace_document(const std::string&, const std::string&,
// const std::string&) method.
template<typename Type>
using arango_replace_document_t =
    decltype(std::declval<Type&>().replace_document(
        std::declval<const std::string&>(),
        std::declval<const std::string&>(),
        std::declval<const std::string&>()));

// arango_remove_document_t
//   detector: remove_document(const std::string&, const std::string&)
// method.
template<typename Type>
using arango_remove_document_t = decltype(std::declval<Type&>().remove_document(
                                     std::declval<const std::string&>(),
                                     std::declval<const std::string&>()));

// -------------------------------------------------------------------------
// C.  collection management
// -------------------------------------------------------------------------

// arango_create_collection_t
//   detector: create_collection(const std::string&, int) method.
template<typename Type>
using arango_create_collection_t =
    decltype(std::declval<Type&>().create_collection(
        std::declval<const std::string&>(),
        std::declval<int>()));

// arango_drop_collection_t
//   detector: drop_collection(const std::string&) method.
template<typename Type>
using arango_drop_collection_t = decltype(std::declval<Type&>().drop_collection(
                                     std::declval<const std::string&>()));

// arango_has_collection_t
//   detector: has_collection(const std::string&) const method.
template<typename Type>
using arango_has_collection_t =
    decltype(std::declval<const Type&>().has_collection(
        std::declval<const std::string&>()));

// arango_list_collections_t
//   detector: list_collections() const method.
template<typename Type>
using arango_list_collections_t =
    decltype(std::declval<const Type&>().list_collections());

// -------------------------------------------------------------------------
// D.  graph operations
// -------------------------------------------------------------------------

// arango_create_graph_t
//   detector: create_graph(const std::string&) method.
template<typename Type>
using arango_create_graph_t = decltype(std::declval<Type&>().create_graph(
                                  std::declval<const std::string&>()));

// arango_traverse_t
//   detector: traverse(const std::string&, const std::string&, int)
// method.
template<typename Type>
using arango_traverse_t = decltype(std::declval<Type&>().traverse(
                              std::declval<const std::string&>(),
                              std::declval<const std::string&>(),
                              std::declval<int>()));

// arango_shortest_path_t
//   detector: shortest_path(const std::string&, const std::string&,
// const std::string&) method.
template<typename Type>
using arango_shortest_path_t = decltype(std::declval<Type&>().shortest_path(
                                   std::declval<const std::string&>(),
                                   std::declval<const std::string&>(),
                                   std::declval<const std::string&>()));

// -------------------------------------------------------------------------
// E.  streaming transactions
// -------------------------------------------------------------------------

// arango_begin_stream_trx_t
//   detector: begin_stream_trx(const std::vector<std::string>&) method.
template<typename Type>
using arango_begin_stream_trx_t =
    decltype(std::declval<Type&>().begin_stream_trx(
        std::declval<const std::vector<std::string>&>()));

// arango_commit_trx_t
//   detector: commit_trx(const std::string&) method.
template<typename Type>
using arango_commit_trx_t = decltype(std::declval<Type&>().commit_trx(
                                std::declval<const std::string&>()));

// arango_abort_trx_t
//   detector: abort_trx(const std::string&) method.
template<typename Type>
using arango_abort_trx_t = decltype(std::declval<Type&>().abort_trx(
                               std::declval<const std::string&>()));

// -------------------------------------------------------------------------
// F.  cursor
// -------------------------------------------------------------------------

// arango_create_cursor_t
//   detector: create_cursor(const std::string&) method.
template<typename Type>
using arango_create_cursor_t = decltype(std::declval<Type&>().create_cursor(
                                   std::declval<const std::string&>()));

// arango_next_batch_t
//   detector: next_batch(const std::string&) method.
template<typename Type>
using arango_next_batch_t = decltype(std::declval<Type&>().next_batch(
                                std::declval<const std::string&>()));

// -------------------------------------------------------------------------
// G.  index management
// -------------------------------------------------------------------------

// arango_create_index_t
//   detector: create_index(const std::string&, const std::string&)
// method.
template<typename Type>
using arango_create_index_t = decltype(std::declval<Type&>().create_index(
                                  std::declval<const std::string&>(),
                                  std::declval<const std::string&>()));

// arango_list_indexes_t
//   detector: list_indexes(const std::string&) const method.
template<typename Type>
using arango_list_indexes_t = decltype(std::declval<const Type&>().list_indexes(
                                  std::declval<const std::string&>()));

// -------------------------------------------------------------------------
// H.  database-level operations
// -------------------------------------------------------------------------

// arango_current_database_t
//   detector: current_database() const method.
template<typename Type>
using arango_current_database_t =
    decltype(std::declval<const Type&>().current_database());

// arango_list_databases_t
//   detector: list_databases() const method.
template<typename Type>
using arango_list_databases_t =
    decltype(std::declval<const Type&>().list_databases());

// -------------------------------------------------------------------------
// I.  view management
// -------------------------------------------------------------------------

// arango_create_view_t
//   detector: create_view(const std::string&, const std::string&) method.
template<typename Type>
using arango_create_view_t = decltype(std::declval<Type&>().create_view(
                                 std::declval<const std::string&>(),
                                 std::declval<const std::string&>()));


//==============================================================================
// 10. TAGGED CAPABILITY TRAITS (struct-based)
//==============================================================================

// has_arango_aql
//   trait: checks if type Type supports AQL execution.
template<typename Type>
struct has_arango_aql : djinterp::conjunction<
    is_detected<arango_execute_aql_t, clean_t<Type>>,
    is_detected<arango_explain_aql_t, clean_t<Type>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    constexpr bool has_arango_aql_v = has_arango_aql<clean_t<Type>>::value;
#endif

// has_arango_document_crud
//   trait: checks if type Type supports document CRUD
// (insert + get + update + replace + remove).
template<typename Type>
struct has_arango_document_crud : djinterp::conjunction<
    is_detected<arango_insert_document_t, clean_t<Type>>,
    is_detected<arango_get_document_t, clean_t<Type>>,
    is_detected<arango_update_document_t, clean_t<Type>>,
    is_detected<arango_replace_document_t, clean_t<Type>>,
    is_detected<arango_remove_document_t, clean_t<Type>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    constexpr bool has_arango_document_crud_v =
        has_arango_document_crud<clean_t<Type>>::value;
#endif

// has_arango_collections
//   trait: checks if type Type supports collection management.
template<typename Type>
struct has_arango_collections : djinterp::conjunction<
    is_detected<arango_create_collection_t, clean_t<Type>>,
    is_detected<arango_drop_collection_t, clean_t<Type>>,
    is_detected<arango_has_collection_t, clean_t<Type>>,
    is_detected<arango_list_collections_t, clean_t<Type>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    constexpr bool has_arango_collections_v =
        has_arango_collections<clean_t<Type>>::value;
#endif

// has_arango_graph
//   trait: checks if type Type supports graph operations.
template<typename Type>
struct has_arango_graph : djinterp::conjunction<
    is_detected<arango_create_graph_t, clean_t<Type>>,
    is_detected<arango_traverse_t, clean_t<Type>>,
    is_detected<arango_shortest_path_t, clean_t<Type>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    constexpr bool has_arango_graph_v = has_arango_graph<clean_t<Type>>::value;
#endif

// has_arango_stream_trx
//   trait: checks if type Type supports streaming transactions.
template<typename Type>
struct has_arango_stream_trx : djinterp::conjunction<
    is_detected<arango_begin_stream_trx_t, clean_t<Type>>,
    is_detected<arango_commit_trx_t, clean_t<Type>>,
    is_detected<arango_abort_trx_t, clean_t<Type>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    constexpr bool has_arango_stream_trx_v =
        has_arango_stream_trx<clean_t<Type>>::value;
#endif

// has_arango_cursor
//   trait: checks if type Type supports cursor-based iteration.
template<typename Type>
struct has_arango_cursor : djinterp::conjunction<
    is_detected<arango_create_cursor_t, clean_t<Type>>,
    is_detected<arango_next_batch_t, clean_t<Type>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    constexpr bool has_arango_cursor_v =
        has_arango_cursor<clean_t<Type>>::value;
#endif

// has_arango_indexes
//   trait: checks if type Type supports index management.
template<typename Type>
struct has_arango_indexes : djinterp::conjunction<
    is_detected<arango_create_index_t, clean_t<Type>>,
    is_detected<arango_list_indexes_t, clean_t<Type>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    constexpr bool has_arango_indexes_v =
        has_arango_indexes<clean_t<Type>>::value;
#endif

// has_arango_database_ops
//   trait: checks if type Type supports database-level operations.
template<typename Type>
struct has_arango_database_ops : djinterp::conjunction<
    is_detected<arango_current_database_t, clean_t<Type>>,
    is_detected<arango_list_databases_t, clean_t<Type>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    constexpr bool has_arango_database_ops_v =
        has_arango_database_ops<clean_t<Type>>::value;
#endif

// has_arango_views
//   trait: checks if type Type supports view management.
template<typename Type>
struct has_arango_views : is_detected<arango_create_view_t, clean_t<Type>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    constexpr bool has_arango_views_v =
        has_arango_views<clean_t<Type>>::value;
#endif

// is_arango_connection
//   trait: compound trait verifying type Type implements an ArangoDB
// connection interface (connection + AQL + documents + collections +
// cursors).
template<typename Type>
struct is_arango_connection : djinterp::conjunction<
    has_connect<clean_t<Type>>,
    has_disconnect<clean_t<Type>>,
    has_arango_aql<clean_t<Type>>,
    has_arango_document_crud<clean_t<Type>>,
    has_arango_collections<clean_t<Type>>,
    has_arango_cursor<clean_t<Type>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    constexpr bool is_arango_connection_v =
        is_arango_connection<clean_t<Type>>::value;
#endif


//==============================================================================
// 11. TAGLESS CAPABILITY TRAITS (constexpr bool)
//==============================================================================

// -------------------------------------------------------------------------
// A.  individual capability tags
// -------------------------------------------------------------------------

template<typename Type, typename = void>
constexpr bool arango_can_execute_aql = false;

template<typename Type>
constexpr bool arango_can_execute_aql<Type,
    std::void_t<arango_execute_aql_t<Type>>> = true;

template<typename Type, typename = void>
constexpr bool arango_can_insert_document = false;

template<typename Type>
constexpr bool arango_can_insert_document<Type,
    std::void_t<arango_insert_document_t<Type>>> = true;

template<typename Type, typename = void>
constexpr bool arango_can_get_document = false;

template<typename Type>
constexpr bool arango_can_get_document<Type,
    std::void_t<arango_get_document_t<Type>>> = true;

template<typename Type, typename = void>
constexpr bool arango_can_replace_document = false;

template<typename Type>
constexpr bool arango_can_replace_document<Type,
    std::void_t<arango_replace_document_t<Type>>> = true;

template<typename Type, typename = void>
constexpr bool arango_can_traverse = false;

template<typename Type>
constexpr bool arango_can_traverse<Type,
    std::void_t<arango_traverse_t<Type>>> = true;

template<typename Type, typename = void>
constexpr bool arango_can_create_collection = false;

template<typename Type>
constexpr bool arango_can_create_collection<Type,
    std::void_t<arango_create_collection_t<Type>>> = true;

template<typename Type, typename = void>
constexpr bool arango_can_stream_trx = false;

template<typename Type>
constexpr bool arango_can_stream_trx<Type,
    std::void_t<arango_begin_stream_trx_t<Type>>> = true;

template<typename Type, typename = void>
constexpr bool arango_can_create_view = false;

template<typename Type>
constexpr bool arango_can_create_view<Type,
    std::void_t<arango_create_view_t<Type>>> = true;

template<typename Type, typename = void>
constexpr bool arango_can_create_index = false;

template<typename Type>
constexpr bool arango_can_create_index<Type,
    std::void_t<arango_create_index_t<Type>>> = true;

template<typename Type, typename = void>
constexpr bool arango_can_list_databases = false;

template<typename Type>
constexpr bool arango_can_list_databases<Type,
    std::void_t<arango_list_databases_t<Type>>> = true;

// -------------------------------------------------------------------------
// B.  compound capability tags
// -------------------------------------------------------------------------

// arango_does_document_crud
//   tagless trait: true if Type supports full document CRUD.
template<typename Type, typename = void>
constexpr bool arango_does_document_crud = false;

template<typename Type>
constexpr bool arango_does_document_crud<Type, std::void_t<
    arango_insert_document_t<Type>,
    arango_get_document_t<Type>,
    arango_update_document_t<Type>,
    arango_replace_document_t<Type>,
    arango_remove_document_t<Type>>> = true;

// arango_does_graph
//   tagless trait: true if Type supports graph operations.
template<typename Type, typename = void>
constexpr bool arango_does_graph = false;

template<typename Type>
constexpr bool arango_does_graph<Type, std::void_t<
    arango_create_graph_t<Type>,
    arango_traverse_t<Type>,
    arango_shortest_path_t<Type>>> = true;

// arango_does_stream_trx
//   tagless trait: true if Type supports streaming transactions.
template<typename Type, typename = void>
constexpr bool arango_does_stream_trx = false;

template<typename Type>
constexpr bool arango_does_stream_trx<Type, std::void_t<
    arango_begin_stream_trx_t<Type>,
    arango_commit_trx_t<Type>,
    arango_abort_trx_t<Type>>> = true;

// arango_does_database_ops
//   tagless trait: true if Type supports database-level operations.
template<typename Type, typename = void>
constexpr bool arango_does_database_ops = false;

template<typename Type>
constexpr bool arango_does_database_ops<Type, std::void_t<
    arango_current_database_t<Type>,
    arango_list_databases_t<Type>>> = true;

// arango_is_full_connection
//   tagless trait: true if Type satisfies the complete ArangoDB
// connection interface.
template<typename Type>
constexpr bool arango_is_full_connection =
    ( can_connect<clean_t<Type>>                &&
      can_disconnect<clean_t<Type>>             &&
      arango_can_execute_aql<clean_t<Type>>     &&
      arango_does_document_crud<clean_t<Type>>  &&
      arango_can_create_collection<clean_t<Type>> );


//==============================================================================
// 12. SFINAE HELPERS
//==============================================================================

template<typename Type>
using enable_if_arango_connection =
    typename std::enable_if<is_arango_connection<clean_t<Type>>::value>::type;

template<typename Type>
using enable_if_has_arango_graph =
    typename std::enable_if<has_arango_graph<clean_t<Type>>::value>::type;

template<typename Type>
using enable_if_has_arango_stream_trx =
    typename std::enable_if<has_arango_stream_trx<clean_t<Type>>::value>::type;

template<typename Type>
using enable_if_has_arango_database_ops =
    typename std::enable_if<
        has_arango_database_ops<clean_t<Type>>::value>::type;


//==============================================================================
// 13. C++20 CONCEPTS
//==============================================================================
//   The ArangoDB classification concepts, folded in from the former
// arango_concepts.hpp. The connection concept is capitalized
// (Arango_connection) so it does not collide with the DArangoConnection class.
// Gated on concept support; traits build at the C++17 baseline.

#if D_ENV_CPP_FEATURE_LANG_CONCEPTS

// ===========================================================================
// A.   Core ArangoDB Connection Concepts
// ===========================================================================

// Arango_connection
//   concept: constrains types implementing the ArangoDB connection
// interface.
template<typename Type>
concept Arango_connection = is_arango_connection<clean_t<Type>>::value;

// non_arango_connection
//   concept: constrains types that do not implement the ArangoDB
// connection interface.
template<typename Type>
concept non_arango_connection = !Arango_connection<Type>;

// aql_connection
//   concept: constrains types supporting AQL execution and explanation.
template<typename Type>
concept aql_connection = has_arango_aql<clean_t<Type>>::value;

// document_connection
//   concept: constrains types supporting full document CRUD.
template<typename Type>
concept document_connection = has_arango_document_crud<clean_t<Type>>::value;

// collection_connection
//   concept: constrains types supporting collection management.
template<typename Type>
concept collection_connection = has_arango_collections<clean_t<Type>>::value;

// cursor_connection
//   concept: constrains types supporting cursor-based iteration.
template<typename Type>
concept cursor_connection = has_arango_cursor<clean_t<Type>>::value;

// ===========================================================================
// B.  ArangoDB Capability Concepts
// ===========================================================================

// graph_connection
//   concept: constrains types supporting graph operations.
template<typename Type>
concept graph_connection = has_arango_graph<clean_t<Type>>::value;

// stream_transaction_connection
//   concept: constrains types supporting streaming transactions.
template<typename Type>
concept stream_transaction_connection =
has_arango_stream_trx<clean_t<Type>>::value;

// index_connection
//   concept: constrains types supporting index management.
template<typename Type>
concept index_connection = has_arango_indexes<clean_t<Type>>::value;

// database_ops_connection
//   concept: constrains types supporting database-level operations.
template<typename Type>
concept database_ops_connection = has_arango_database_ops<clean_t<Type>>::value;

// view_connection
//   concept: constrains types supporting view management.
template<typename Type>
concept view_connection = has_arango_views<clean_t<Type>>::value;

// aql_executable_connection
//   concept: constrains types exposing execute_aql(const string&).
template<typename Type>
concept aql_executable_connection = arango_can_execute_aql<clean_t<Type>>;

// aql_explainable_connection
//   concept: constrains types exposing explain_aql(const string&) const.
template<typename Type>
concept aql_explainable_connection =
    is_detected<arango_explain_aql_t, clean_t<Type>>::value;

// document_insert_connection
//   concept: constrains types exposing insert_document().
template<typename Type>
concept document_insert_connection =
    arango_can_insert_document<clean_t<Type>>;

// document_get_connection
//   concept: constrains types exposing get_document().
template<typename Type>
concept document_get_connection = arango_can_get_document<clean_t<Type>>;

// document_update_connection
//   concept: constrains types exposing update_document().
template<typename Type>
concept document_update_connection =
    is_detected<arango_update_document_t, clean_t<Type>>::value;

// document_replace_connection
//   concept: constrains types exposing replace_document().
template<typename Type>
concept document_replace_connection =
    arango_can_replace_document<clean_t<Type>>;

// document_remove_connection
//   concept: constrains types exposing remove_document().
template<typename Type>
concept document_remove_connection =
    is_detected<arango_remove_document_t, clean_t<Type>>::value;

// collection_create_connection
//   concept: constrains types exposing create_collection().
template<typename Type>
concept collection_create_connection =
    arango_can_create_collection<clean_t<Type>>;

// collection_drop_connection
//   concept: constrains types exposing drop_collection().
template<typename Type>
concept collection_drop_connection =
    is_detected<arango_drop_collection_t, clean_t<Type>>::value;

// has_collection_query
//   concept: constrains types exposing has_collection().
template<typename Type>
concept has_collection_query =
    is_detected<arango_has_collection_t, clean_t<Type>>::value;

// collection_name_query
//   concept: constrains types exposing list_collections().
template<typename Type>
concept collection_name_query =
    is_detected<arango_list_collections_t, clean_t<Type>>::value;

// graph_create_connection
//   concept: constrains types exposing create_graph().
template<typename Type>
concept graph_create_connection =
    is_detected<arango_create_graph_t, clean_t<Type>>::value;

// graph_traversal_connection
//   concept: constrains types exposing traverse().
template<typename Type>
concept graph_traversal_connection = arango_can_traverse<clean_t<Type>>;

// shortest_path_connection
//   concept: constrains types exposing shortest_path().
template<typename Type>
concept shortest_path_connection =
    is_detected<arango_shortest_path_t, clean_t<Type>>::value;

// stream_transaction_begin_connection
//   concept: constrains types exposing begin_stream_trx().
template<typename Type>
concept stream_transaction_begin_connection =
    arango_can_stream_trx<clean_t<Type>>;

// stream_transaction_commit_connection
//   concept: constrains types exposing commit_trx().
template<typename Type>
concept stream_transaction_commit_connection =
    is_detected<arango_commit_trx_t, clean_t<Type>>::value;

// stream_transaction_abort_connection
//   concept: constrains types exposing abort_trx().
template<typename Type>
concept stream_transaction_abort_connection =
    is_detected<arango_abort_trx_t, clean_t<Type>>::value;

// cursor_create_connection
//   concept: constrains types exposing create_cursor().
template<typename Type>
concept cursor_create_connection =
    is_detected<arango_create_cursor_t, clean_t<Type>>::value;

// cursor_batch_connection
//   concept: constrains types exposing next_batch().
template<typename Type>
concept cursor_batch_connection =
    is_detected<arango_next_batch_t, clean_t<Type>>::value;

// index_create_connection
//   concept: constrains types exposing create_index().
template<typename Type>
concept index_create_connection =
    arango_can_create_index<clean_t<Type>>;

// index_query_connection
//   concept: constrains types exposing list_indexes().
template<typename Type>
concept index_query_connection =
    is_detected<arango_list_indexes_t, clean_t<Type>>::value;

// current_database_query
//   concept: constrains types exposing current_database().
template<typename Type>
concept current_database_query =
    is_detected<arango_current_database_t, clean_t<Type>>::value;

// list_databases_query
//   concept: constrains types exposing list_databases().
template<typename Type>
concept list_databases_query =
    arango_can_list_databases<clean_t<Type>>;

// view_create_connection
//   concept: constrains types exposing create_view().
template<typename Type>
concept view_create_connection =
    arango_can_create_view<clean_t<Type>>;


//==============================================================================
// 100. Tagless ArangoDB Capability Concepts
//==============================================================================

// arango_document_crud_connection
//   concept: constrains types satisfying the tagless full document-CRUD
// capability set.
template<typename Type>
concept arango_document_crud_connection =
    arango_does_document_crud<clean_t<Type>>;

// arango_graph_capable_connection
//   concept: constrains types satisfying the tagless graph capability set.
template<typename Type>
concept arango_graph_capable_connection =
    arango_does_graph<clean_t<Type>>;

// arango_stream_transaction_capable_connection
//   concept: constrains types satisfying the tagless streaming-transaction
// capability set.
template<typename Type>
concept arango_stream_transaction_capable_connection =
    arango_does_stream_trx<clean_t<Type>>;

// arango_database_ops_capable_connection
//   concept: constrains types satisfying the tagless database-operations
// capability set.
template<typename Type>
concept arango_database_ops_capable_connection =
    arango_does_database_ops<clean_t<Type>>;

// full_arango_connection
//   concept: constrains types satisfying the tagless complete ArangoDB
// connection capability set.
template<typename Type>
concept full_arango_connection =
    arango_is_full_connection<clean_t<Type>>;

#endif  // D_ENV_CPP_FEATURE_LANG_CONCEPTS

NS_END  // arangodb
NS_END  // db
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_DB_ARANGODB_HPP
