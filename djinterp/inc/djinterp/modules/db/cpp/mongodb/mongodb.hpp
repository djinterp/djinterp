/*******************************************************************************
* djinterp [db]                                                      mongodb.hpp
*
* djinterp MongoDB connection module:
*   The MongoDB connection, DMongoConnection, over the MongoDB layer's C++
* face (modules/db/cpp/mongodb/mongodb_face.hpp), whose handle - the layer's
* struct dj_mongodb, around the driver's client - it holds: every operation is
* the layer's, and core/db adds failures as values, result sets that outlive
* their query, and cursors and change streams that close with the
* connection.
*   MongoDB has no query language: execute_query, execute_update and execute
* take a command, a document in Extended JSON ({"find": "orders", "filter":
* {...}}, {"serverStatus": 1}), and a document comes back as a row of one
* column, "document", of DFieldType::json. Beside the operations every
* connection has, it inserts, finds, updates, replaces, deletes, counts and
* aggregates documents, writes many at once, reads a query a page at a time
* and watches changes as they happen, keeps files in GridFS, and manages
* databases, collections, views and indexes, each one call of the layer on
* the connection's current database. Filters, documents, pipelines and
* options are Extended JSON too, an empty string standing for none.
*   Transactions need a replica set, a sharded cluster or a load balancer
* (supports_transactions); they have no isolation levels and no savepoints,
* and there are no prepared statements, so the connection has no prepare
* and no stream_query (B6), and refuses the operations that do not block,
* since the driver has none (the audit's 11.26.6).
*     DMongoConnection (this file)
*       -> DDatabaseConnection<DMongoConnection, DDatabaseType::mongodb>
*         -> DConnectionTemplate<DMongoConnection, DDatabaseType::mongodb>
*           -> DConnection<DMongoConnection>
*   With it, BSON's types and how they map to DFieldType, and what the
* driver's header and the target server env names have, at compile time
* from env_mongodb.h: the client's capabilities. What the server connected
* can do, the connection's supports_* members ask at run time. The members
* are defined in mongodb.cpp. The header needs C++17 and includes no client
* header: env_mongodb.h includes mongoc.h only where a program asks for
* env's detection (D_CFG_ENV_USING_MONGODB). Its trailing sections carry
* MongoDB's capability-detection traits and C++20 concepts.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/db/cpp/mongodb/mongodb.hpp"
*     using namespace djinterp::db;
*     mongodb::DMongoConnection db("mongodb://localhost/shop");
*     db.connect();
*     db.insert_one("orders", "{\"n\": 7}");
*     auto found = db.find("orders", "{\"n\": 7}");
*     auto stats = db.execute_query("{\"collStats\": \"orders\"}");
*     db.disconnect();
*
*   Link mongodb.cpp, database.cpp and the MongoDB layer.
*
* OPTIONS
* -------
*   DMongoConnectConfig: a connection string, the app name, the authentication
* source and mechanism, the replica set, the read concern, write concern and
* read preference, retries, compressors, the stable API, and any other option.
*
* CONFIGURATION
* -------------
*   C++17. The client's capabilities read env_mongodb.h, whose detection a
* program asks for with D_CFG_ENV_USING_MONGODB (cfg_env_mongodb.h); without it
* each reads false. D_CFG_ENV_MONGO_SERVER_VERSION names the server's version
* for them. The layer's knobs set up each connection.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/modules/db/cpp/mongodb/mongodb.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.03.26
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  BSON TYPES
    ----------
    1.  The codes
         1.  DBsonType
    2.  To and from DFieldType
         1.  bson_type_to_field_type
         2.  field_type_to_bson_type_name
2.  CLIENT CAPABILITIES
    -------------------
    1.  Compile-time capabilities
         1.  mongo_client_capabilities
         2.  mongo_type_support
         3.  mongo_feature_support
3.  VERSION INFORMATION
    -------------------
    1.  The versions
         1.  DMongoVersionInfo
4.  SETTINGS
    --------
    1.  Concerns and preferences
         1.  DMongoReadConcern
         2.  DMongoWriteConcern
         3.  DMongoReadPreference
    2.  Documents
         1.  DMongoDocumentFormat
    3.  Deployments
         1.  DMongoTopology
    4.  Authentication
         1.  DMongoAuthMechanism
5.  CONNECTION CONFIGURATION
    ------------------------
    1.  The configuration
         1.  DMongoConnectConfig
6.  MONGODB CONNECTION
    ------------------
    1.  Results
         1.  DMongoWriteResult
         2.  DMongoValidation
    2.  The layer
         1.  DMongodbLayer
    3.  Cursors and change streams
         1.  DMongoCursor
         2.  DMongoChangeStream
    4.  The class
         1.  DMongoConnection
7.  EXPRESSION DETECTORS
    --------------------
    1.  Documents
    2.  Finding and aggregating
    3.  Collections
    4.  Change streams and cursors
    5.  Many writes at once
    6.  GridFS
    7.  Indexes
    8.  Transactions
    9.  Concerns
8.  TAGGED CAPABILITY TRAITS
    ------------------------
    1.  Traits
         1.  has_mongo_document_crud
         2.  has_mongo_collections
         3.  has_mongo_change_streams
         4.  has_mongo_gridfs
         5.  has_mongo_transactions
         6.  has_mongo_indexes
         7.  is_mongo_connection
9.  TAGLESS CAPABILITY TRAITS
    -------------------------
    1.  Individual capabilities
    2.  Compound capabilities
10. SFINAE HELPERS
    --------------
    1.  enable_if helpers
11. C++20 CONCEPTS
    --------------
    1.  Connection concepts
    2.  Capability concepts
    3.  Tagless capability concepts
    4.  Former names
*/

#ifndef DJINTERP_DB_MONGODB_HPP
#define DJINTERP_DB_MONGODB_HPP 1

// djinterp
#include "../../../../env/env.h"  // D_ENV_LANG_IS_CPP17_OR_HIGHER: the floor
// re_std
#include "../../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint8_t,
                                                          // uint16_t, uint32_t,
                                                          // int64_t

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>      // std::size_t
#include <map>          // std::map
#include <memory>       // std::shared_ptr, std::unique_ptr
#include <optional>     // std::optional
#include <string>       // std::string
#include <type_traits>  // std::enable_if
#include <utility>      // std::declval
#include <vector>       // std::vector
// djinterp
#include "../../../../cpp/djinterp.hpp"           // framework root
#include "../db_common.hpp"                       // NS_MONGODB
#include "mongodb_face.hpp"                       // face::DMongodb, the layer
#include "./mongodb_codes.hpp"                    // its enums' values
#include "../../env/mongodb/env_mongodb.h"        // D_ENV_MONGO_*
#include "../../../../cpp/meta/type_utility.hpp"  // clean_t
#include "../db_failure.hpp"                      // DFailure, DResult
#include "../database_connection.hpp"             // DDatabaseConnection;
                                                  // through database.hpp,
                                                  // has_connect, can_connect
#include "../database_statement.hpp"              // DFailureKind,
                                                  // DBufferedResultSet,
                                                  // internal::session


NS_DJINTERP
NS_DB
NS_MONGODB


//==============================================================================
// 1.  BSON TYPES
//==============================================================================
// BSON (Binary JSON) is MongoDB's own format for documents. Every value has
// a type byte the BSON specification defines, stable across every release,
// as libbson's bson_type_t names them (bsonspec.org).

// 1.1    The codes
//------------------------------------------------------------------------------
// 1.1.1
// DBsonType
//   enum: the BSON specification's type codes. Values: mongodb_codes.hpp, 1.
enum class DBsonType : re_std::uint8_t
{
    type_eod        = D_BSON_TYPE_EOD_V,
    type_double     = D_BSON_TYPE_DOUBLE_V,
    type_utf8       = D_BSON_TYPE_UTF8_V,
    type_document   = D_BSON_TYPE_DOCUMENT_V,
    type_array      = D_BSON_TYPE_ARRAY_V,
    type_binary     = D_BSON_TYPE_BINARY_V,
    type_undefined  = D_BSON_TYPE_UNDEFINED_V,
    type_oid        = D_BSON_TYPE_OID_V,
    type_bool       = D_BSON_TYPE_BOOL_V,
    type_date_time  = D_BSON_TYPE_DATE_TIME_V,
    type_null       = D_BSON_TYPE_NULL_V,
    type_regex      = D_BSON_TYPE_REGEX_V,
    type_dbpointer  = D_BSON_TYPE_DBPOINTER_V,
    type_code       = D_BSON_TYPE_CODE_V,
    type_symbol     = D_BSON_TYPE_SYMBOL_V,
    type_codewscope = D_BSON_TYPE_CODEWSCOPE_V,
    type_int32      = D_BSON_TYPE_INT32_V,
    type_timestamp  = D_BSON_TYPE_TIMESTAMP_V,
    type_int64      = D_BSON_TYPE_INT64_V,
    type_decimal128 = D_BSON_TYPE_DECIMAL128_V,
    type_maxkey     = D_BSON_TYPE_MAXKEY_V,
    type_minkey     = D_BSON_TYPE_MINKEY_V
};

// 1.2    To and from DFieldType
//------------------------------------------------------------------------------
// 1.2.1
// bson_type_to_field_type
//   function: a BSON type as the generic DFieldType: an ObjectId as uuid, a
// document as json, a type DFieldType has no word for as custom.
inline
DFieldType bson_type_to_field_type(
    DBsonType _bson
) noexcept
{
    switch (_bson)
    {
        case DBsonType::type_double:
            return DFieldType::floating_point;

        case DBsonType::type_utf8:
        case DBsonType::type_code:
        case DBsonType::type_symbol:
        case DBsonType::type_regex:
            return DFieldType::string;

        case DBsonType::type_document:
            return DFieldType::json;

        case DBsonType::type_array:
            return DFieldType::array;

        case DBsonType::type_binary:
            return DFieldType::binary;

        case DBsonType::type_oid:
            return DFieldType::uuid;

        case DBsonType::type_bool:
            return DFieldType::boolean;

        case DBsonType::type_date_time:
            return DFieldType::timestamp;

        case DBsonType::type_null:
            return DFieldType::null;

        case DBsonType::type_int32:
            return DFieldType::integer;

        case DBsonType::type_int64:
        case DBsonType::type_timestamp:
            return DFieldType::big_integer;

        case DBsonType::type_decimal128:
            return DFieldType::decimal;

        case DBsonType::type_eod:
        case DBsonType::type_undefined:
        case DBsonType::type_dbpointer:
        case DBsonType::type_codewscope:
        case DBsonType::type_maxkey:
        case DBsonType::type_minkey:
        default:
            return DFieldType::custom;
    }
}

// 1.2.2
// field_type_to_bson_type_name
//   function: the BSON type name a DFieldType maps to, as $type and
// $jsonSchema's bsonType spell it; "string" for a type with none.
inline
const char* field_type_to_bson_type_name(
    DFieldType _type
) noexcept
{
    switch (_type)
    {
        case DFieldType::null:           return "null";
        case DFieldType::boolean:        return "bool";
        case DFieldType::integer:        return "int";
        case DFieldType::big_integer:    return "long";
        case DFieldType::floating_point: return "double";
        case DFieldType::decimal:        return "decimal";
        case DFieldType::string:         return "string";
        case DFieldType::binary:         return "binData";
        case DFieldType::date:
        case DFieldType::time:
        case DFieldType::datetime:
        case DFieldType::timestamp:      return "date";
        case DFieldType::json:           return "object";
        case DFieldType::uuid:           return "objectId";
        case DFieldType::xml:            return "string";
        case DFieldType::array:          return "array";
        case DFieldType::custom:
        default:                         return "string";
    }
}


//==============================================================================
// 2.  CLIENT CAPABILITIES
//==============================================================================
// What env_mongodb.h found the driver's and libbson's headers to have, and
// what the target server version and edition configured for env have
// (D_CFG_ENV_MONGO_SERVER_VERSION), at compile time - the client's
// capabilities: BSON's types, the server's features by its release, and the
// driver's own. Every flag is false unless a program asks for env's
// detection (D_CFG_ENV_USING_MONGODB) or supplies its results, and a
// server-gated one too unless a target server is configured. What the server
// connected has, DMongoConnection's supports_* members ask at run time.

// 2.1    Compile-time capabilities
//------------------------------------------------------------------------------
// 2.1.1
// mongo_client_capabilities
//   struct: compile-time BSON type, server feature, driver and edition
// flags, as env_mongodb.h gives them.
struct mongo_client_capabilities
{
#if D_ENV_MONGO_BSON_DETECTED

    // BSON types (libbson's)
    static constexpr bool has_bson = true;

    static constexpr bool has_double =
    #if D_ENV_MONGO_HAS_BSON_DOUBLE
        true;
    #else
        false;
    #endif

    static constexpr bool has_string =
    #if D_ENV_MONGO_HAS_BSON_STRING
        true;
    #else
        false;
    #endif

    static constexpr bool has_document =
    #if D_ENV_MONGO_HAS_BSON_DOCUMENT
        true;
    #else
        false;
    #endif

    static constexpr bool has_array =
    #if D_ENV_MONGO_HAS_BSON_ARRAY
        true;
    #else
        false;
    #endif

    static constexpr bool has_binary =
    #if D_ENV_MONGO_HAS_BSON_BINARY
        true;
    #else
        false;
    #endif

    static constexpr bool has_objectid =
    #if D_ENV_MONGO_HAS_BSON_OBJECTID
        true;
    #else
        false;
    #endif

    static constexpr bool has_bool =
    #if D_ENV_MONGO_HAS_BSON_BOOL
        true;
    #else
        false;
    #endif

    static constexpr bool has_datetime =
    #if D_ENV_MONGO_HAS_BSON_DATETIME
        true;
    #else
        false;
    #endif

    static constexpr bool has_int32 =
    #if D_ENV_MONGO_HAS_BSON_INT32
        true;
    #else
        false;
    #endif

    static constexpr bool has_int64 =
    #if D_ENV_MONGO_HAS_BSON_INT64
        true;
    #else
        false;
    #endif

    static constexpr bool has_decimal128 =
    #if D_ENV_MONGO_HAS_BSON_DECIMAL128
        true;
    #else
        false;
    #endif

    static constexpr bool has_regex =
    #if D_ENV_MONGO_HAS_BSON_REGEX
        true;
    #else
        false;
    #endif

    static constexpr bool has_null =
    #if D_ENV_MONGO_HAS_BSON_NULL
        true;
    #else
        false;
    #endif

#else

    static constexpr bool has_bson = false;
    static constexpr bool has_double     = false;
    static constexpr bool has_string     = false;
    static constexpr bool has_document   = false;
    static constexpr bool has_array      = false;
    static constexpr bool has_binary     = false;
    static constexpr bool has_objectid   = false;
    static constexpr bool has_bool       = false;
    static constexpr bool has_datetime   = false;
    static constexpr bool has_int32      = false;
    static constexpr bool has_int64      = false;
    static constexpr bool has_decimal128 = false;
    static constexpr bool has_regex      = false;
    static constexpr bool has_null       = false;

#endif  // D_ENV_MONGO_BSON_DETECTED

#if D_ENV_MONGO_DETECTED

    // aggregation (the server's)
    static constexpr bool has_agg_lookup =
    #if D_ENV_MONGO_HAS_AGG_LOOKUP
        true;
    #else
        false;
    #endif

    static constexpr bool has_agg_graph_lookup =
    #if D_ENV_MONGO_HAS_AGG_GRAPH_LOOKUP
        true;
    #else
        false;
    #endif

    static constexpr bool has_agg_merge =
    #if D_ENV_MONGO_HAS_AGG_MERGE
        true;
    #else
        false;
    #endif

    static constexpr bool has_agg_union_with =
    #if D_ENV_MONGO_HAS_AGG_UNION_WITH
        true;
    #else
        false;
    #endif

    static constexpr bool has_agg_set_window_fields =
    #if D_ENV_MONGO_HAS_AGG_SET_WINDOW_FIELDS
        true;
    #else
        false;
    #endif

    static constexpr bool has_agg_densify =
    #if D_ENV_MONGO_HAS_AGG_DENSIFY
        true;
    #else
        false;
    #endif

    static constexpr bool has_agg_fill =
    #if D_ENV_MONGO_HAS_AGG_FILL
        true;
    #else
        false;
    #endif

    // transactions (the server's)
    static constexpr bool has_replica_set_txn =
    #if D_ENV_MONGO_HAS_REPLICA_SET_TXN
        true;
    #else
        false;
    #endif

    static constexpr bool has_distributed_txn =
    #if D_ENV_MONGO_HAS_DISTRIBUTED_TXN
        true;
    #else
        false;
    #endif

    static constexpr bool has_retryable_writes =
    #if D_ENV_MONGO_HAS_RETRYABLE_WRITES
        true;
    #else
        false;
    #endif

    static constexpr bool has_causal_consistency =
    #if D_ENV_MONGO_HAS_CAUSAL_CONSISTENCY
        true;
    #else
        false;
    #endif

    // change streams (the server's)
    static constexpr bool has_change_streams =
    #if D_ENV_MONGO_HAS_CHANGE_STREAMS
        true;
    #else
        false;
    #endif

    static constexpr bool has_change_streams_cluster =
    #if D_ENV_MONGO_HAS_CHANGE_STREAMS_CLUSTER
        true;
    #else
        false;
    #endif

    static constexpr bool has_change_streams_pre_post =
    #if D_ENV_MONGO_HAS_CHANGE_STREAMS_PRE_POST_IMAGE
        true;
    #else
        false;
    #endif

    // indexes (the server's)
    static constexpr bool has_index_wildcard =
    #if D_ENV_MONGO_HAS_INDEX_WILDCARD
        true;
    #else
        false;
    #endif

    static constexpr bool has_index_clustered =
    #if D_ENV_MONGO_HAS_INDEX_CLUSTERED
        true;
    #else
        false;
    #endif

    static constexpr bool has_index_columnstore =
    #if D_ENV_MONGO_HAS_INDEX_COLUMNSTORE
        true;
    #else
        false;
    #endif

    static constexpr bool has_collation =
    #if D_ENV_MONGO_HAS_COLLATION
        true;
    #else
        false;
    #endif

    // collections, sharding and security (the server's, and its edition's)
    static constexpr bool has_time_series =
    #if D_ENV_MONGO_HAS_TIME_SERIES
        true;
    #else
        false;
    #endif

    static constexpr bool has_resharding =
    #if D_ENV_MONGO_HAS_RESHARDING
        true;
    #else
        false;
    #endif

    static constexpr bool has_csfle =
    #if D_ENV_MONGO_HAS_CSFLE
        true;
    #else
        false;
    #endif

    static constexpr bool has_queryable_encryption =
    #if D_ENV_MONGO_HAS_QUERYABLE_ENCRYPTION
        true;
    #else
        false;
    #endif

    static constexpr bool has_versioned_api_server =
    #if D_ENV_MONGO_HAS_VERSIONED_API_SERVER
        true;
    #else
        false;
    #endif

    // queries (the server's)
    static constexpr bool has_schema_validation =
    #if D_ENV_MONGO_HAS_SCHEMA_VALIDATION
        true;
    #else
        false;
    #endif

    static constexpr bool has_update_pipeline =
    #if D_ENV_MONGO_HAS_UPDATE_PIPELINE
        true;
    #else
        false;
    #endif

    static constexpr bool has_bulk_write_command =
    #if D_ENV_MONGO_HAS_BULK_WRITE_COMMAND
        true;
    #else
        false;
    #endif

    // the driver's
    static constexpr bool has_session_api =
    #if D_ENV_MONGO_HAS_SESSION_API
        true;
    #else
        false;
    #endif

    static constexpr bool has_transaction_api =
    #if D_ENV_MONGO_HAS_TRANSACTION_API
        true;
    #else
        false;
    #endif

    static constexpr bool has_gridfs_bucket =
    #if D_ENV_MONGO_HAS_GRIDFS_BUCKET
        true;
    #else
        false;
    #endif

    static constexpr bool has_versioned_api_driver =
    #if D_ENV_MONGO_HAS_VERSIONED_API
        true;
    #else
        false;
    #endif

    // the edition, and Atlas
    static constexpr bool is_enterprise =
    #if D_ENV_MONGO_IS_ENTERPRISE
        true;
    #else
        false;
    #endif

    static constexpr bool is_atlas =
    #if D_ENV_MONGO_IS_ATLAS
        true;
    #else
        false;
    #endif

    static constexpr bool has_atlas_search =
    #if D_ENV_MONGO_HAS_ATLAS_SEARCH
        true;
    #else
        false;
    #endif

    static constexpr bool has_atlas_vector_search =
    #if D_ENV_MONGO_HAS_ATLAS_VECTOR_SEARCH
        true;
    #else
        false;
    #endif

    // compound
    static constexpr bool has_modern_transactions =
    #if D_ENV_MONGO_HAS_MODERN_TRANSACTIONS
        true;
    #else
        false;
    #endif

    static constexpr bool has_modern_aggregation =
    #if D_ENV_MONGO_HAS_MODERN_AGGREGATION
        true;
    #else
        false;
    #endif

    static constexpr bool is_fully_modern =
    #if D_ENV_MONGO_IS_FULLY_MODERN
        true;
    #else
        false;
    #endif

#else

    static constexpr bool has_agg_lookup              = false;
    static constexpr bool has_agg_graph_lookup        = false;
    static constexpr bool has_agg_merge               = false;
    static constexpr bool has_agg_union_with          = false;
    static constexpr bool has_agg_set_window_fields   = false;
    static constexpr bool has_agg_densify             = false;
    static constexpr bool has_agg_fill                = false;
    static constexpr bool has_replica_set_txn         = false;
    static constexpr bool has_distributed_txn         = false;
    static constexpr bool has_retryable_writes        = false;
    static constexpr bool has_causal_consistency      = false;
    static constexpr bool has_change_streams          = false;
    static constexpr bool has_change_streams_cluster  = false;
    static constexpr bool has_change_streams_pre_post = false;
    static constexpr bool has_index_wildcard          = false;
    static constexpr bool has_index_clustered         = false;
    static constexpr bool has_index_columnstore       = false;
    static constexpr bool has_collation               = false;
    static constexpr bool has_time_series             = false;
    static constexpr bool has_resharding              = false;
    static constexpr bool has_csfle                   = false;
    static constexpr bool has_queryable_encryption    = false;
    static constexpr bool has_versioned_api_server    = false;
    static constexpr bool has_schema_validation       = false;
    static constexpr bool has_update_pipeline         = false;
    static constexpr bool has_bulk_write_command      = false;
    static constexpr bool has_session_api             = false;
    static constexpr bool has_transaction_api         = false;
    static constexpr bool has_gridfs_bucket           = false;
    static constexpr bool has_versioned_api_driver    = false;
    static constexpr bool is_enterprise               = false;
    static constexpr bool is_atlas                    = false;
    static constexpr bool has_atlas_search            = false;
    static constexpr bool has_atlas_vector_search     = false;
    static constexpr bool has_modern_transactions     = false;
    static constexpr bool has_modern_aggregation      = false;
    static constexpr bool is_fully_modern             = false;

#endif  // D_ENV_MONGO_DETECTED
};

// 2.1.2
// mongo_type_support
//   type: mongo_client_capabilities, by its former name (2026.10.28), for
// one release; it held the BSON types.
using mongo_type_support [[deprecated("mongo_client_capabilities")]] =
    mongo_client_capabilities;

// 2.1.3
// mongo_feature_support
//   type: mongo_client_capabilities, by its former name (2026.10.28), for
// one release; it held the features.
using mongo_feature_support [[deprecated("mongo_client_capabilities")]] =
    mongo_client_capabilities;


//==============================================================================
// 3.  VERSION INFORMATION
//==============================================================================

// 3.1    The versions
//------------------------------------------------------------------------------
// 3.1.1
// DMongoVersionInfo
//   struct: the two versions env tracks, each MAJOR*10000 + MINOR*100 +
// PATCH: the driver's, from its header, and the target server's, as
// configured for env (0 for none); the server connected is the connection's
// to ask (get_server_version, server_version_number).
struct DMongoVersionInfo
{
#if D_ENV_MONGO_DRIVER_DETECTED
    static constexpr bool             driver_detected = true;
    static constexpr re_std::uint32_t driver_id       =
        D_ENV_MONGO_DRIVER_VERSION_ID;
    static constexpr re_std::uint16_t driver_major    =
        D_ENV_MONGO_DRIVER_MAJOR;
    static constexpr re_std::uint16_t driver_minor    =
        D_ENV_MONGO_DRIVER_MINOR;
    static constexpr re_std::uint16_t driver_patch    =
        D_ENV_MONGO_DRIVER_PATCH;
    static constexpr const char*      driver_string   =
        D_ENV_MONGO_DRIVER_VERSION_STRING;
#else
    static constexpr bool             driver_detected = false;
    static constexpr re_std::uint32_t driver_id       = 0;
    static constexpr re_std::uint16_t driver_major    = 0;
    static constexpr re_std::uint16_t driver_minor    = 0;
    static constexpr re_std::uint16_t driver_patch    = 0;
    static constexpr const char*      driver_string   = "not detected";
#endif  // D_ENV_MONGO_DRIVER_DETECTED

    // the target server, as configured
    static constexpr re_std::uint32_t server_id    =
        D_ENV_MONGO_SERVER_VERSION_ID;
    static constexpr re_std::uint16_t server_major =
        D_ENV_MONGO_SERVER_MAJOR;
    static constexpr re_std::uint16_t server_minor =
        D_ENV_MONGO_SERVER_MINOR;
    static constexpr bool             server_known =
        (D_ENV_MONGO_SERVER_VERSION_ID > 0);

    // server_at_least, driver_at_least - whether the configured target
    // server, or the driver's header, is at a version or later
    static constexpr
    bool server_at_least(
        re_std::uint16_t _major,
        re_std::uint16_t _minor,
        re_std::uint16_t _patch
    ) noexcept
    {
        return server_id >= (_major * 10000u + _minor * 100u + _patch);
    }

    static constexpr
    bool driver_at_least(
        re_std::uint16_t _major,
        re_std::uint16_t _minor,
        re_std::uint16_t _patch
    ) noexcept
    {
        return driver_id >= (_major * 10000u + _minor * 100u + _patch);
    }
};


//==============================================================================
// 4.  SETTINGS
//==============================================================================

// 4.1    Concerns and preferences
//------------------------------------------------------------------------------
// 4.1.1
// DMongoReadConcern
//   enum: the read concern's levels: how current and how durable what a
// read sees must be.
enum class DMongoReadConcern : re_std::uint8_t
{
    local        = 0,  // the member's own data
    available    = 1,  // as local, without checking a sharded cluster's
                       // ownership of the documents
    majority     = 2,  // what a majority of members acknowledged
    linearizable = 3,  // the latest majority-acknowledged data, at the
                       // primary
    snapshot     = 4   // a point in time, in a transaction or from 5.0
};

// 4.1.2
// DMongoWriteConcern
//   enum: the write concerns for a count of members: one, or a majority. A
// write concern the enum cannot say - journalled, a tag set, a time limit
// - is set as JSON; one of no acknowledgement, w: 0, the layer refuses,
// since it reports what every write did.
enum class DMongoWriteConcern : re_std::uint8_t
{
    acknowledged = 1,  // w: 1, the primary alone
    majority     = 2   // w: "majority"
};

// 4.1.3
// DMongoReadPreference
//   enum: the read preference's modes: which members a read may use.
enum class DMongoReadPreference : re_std::uint8_t
{
    primary             = 0,
    primary_preferred   = 1,
    secondary           = 2,
    secondary_preferred = 3,
    nearest             = 4
};

// 4.2    Documents
//------------------------------------------------------------------------------
// 4.2.1
// DMongoDocumentFormat
//   enum: how the layer writes the documents it returns
// (dj_mongodb_document_format): canonical Extended JSON, every value's type
// written out, which reads back the same; relaxed, numbers as JSON writes
// them, an int64 that fits 32 bits reading back as an int32; or BSON's
// bytes, a column of DFieldType::binary.
enum class DMongoDocumentFormat : re_std::uint8_t
{
    canonical = 0,
    relaxed   = 1,
    bson      = 2
};

// 4.3    Deployments
//------------------------------------------------------------------------------
// 4.3.1
// DMongoTopology
//   enum: what a connection reached, as the server it selected first
// described itself (dj_mongodb_topology).
enum class DMongoTopology : re_std::uint8_t
{
    unknown       = 0,  // not connected, or a server that did not say
    standalone    = 1,  // one mongod, no replica set
    replica_set   = 2,  // a member of a replica set
    sharded       = 3,  // a mongos, in front of shards
    load_balanced = 4   // a load balancer, in front of mongos
};

// 4.4    Authentication
//------------------------------------------------------------------------------
// 4.4.1
// DMongoAuthMechanism
//   enum: how the connection signs in; none leaves it to the driver, which
// negotiates SCRAM with the server where a user is given.
enum class DMongoAuthMechanism : re_std::uint8_t
{
    none          = 0,
    scram_sha_1   = 1,  // SCRAM-SHA-1
    scram_sha_256 = 2,  // SCRAM-SHA-256
    x509          = 3,  // MONGODB-X509, the client's certificate
    ldap          = 4,  // PLAIN, through LDAP (Enterprise)
    kerberos      = 5,  // GSSAPI (Enterprise)
    oidc          = 6,  // MONGODB-OIDC (7.0, Atlas and Enterprise; the
                        // driver's from 2.0)
    aws           = 7   // MONGODB-AWS, AWS's credentials
};


//==============================================================================
// 5.  CONNECTION CONFIGURATION
//==============================================================================

// 5.1    The configuration
//------------------------------------------------------------------------------
// 5.1.1
// DMongoConnectConfig
//   struct: MongoDB's settings, beside the generic ones in base. A
// connection string says where - one host or several, mongodb:// or
// mongodb+srv:// - and then base's host and port are not read; without one,
// they are. base's user, password and database, where given, replace the
// string's; its connect_timeout is the socket's, its read_timeout the
// reply's (0: as long as it takes); enable_ssl insists on TLS, ssl_ca names
// the authorities, ssl_cert the client's certificate and its key, one PEM
// file - ssl_key, a key apart, is refused - and verify_ssl false accepts
// a certificate no authority signed, or for another host. base's charset,
// schema, write_timeout and max_packet_size have no meaning for MongoDB, and
// are not read. Each optional setting left empty is the deployment's, the
// driver's or the layer's default; base's custom_options, then
// m_extra_options, are passed as a connection string's options, by name.
struct DMongoConnectConfig
{
    DConnectionConfig                    m_base;
    std::string                          m_connection_uri;
    std::string                          m_app_name;        // "": the layer's
    std::string                          m_auth_source;     // "": the driver's
                                                          // rule
    std::string                          m_replica_set;     // "": none needed
    DMongoAuthMechanism                 m_auth_mechanism;  // none
    std::optional<DMongoReadConcern>    m_read_concern;
    std::optional<DMongoWriteConcern>   m_write_concern;
    std::optional<DMongoReadPreference> m_read_preference;
    std::optional<int>                   m_server_selection_timeout_ms;
    std::optional<bool>                  m_retry_reads;     // the driver's: on
    std::optional<bool>                  m_retry_writes;    // the driver's: on
    std::string                          m_compressors;     // "zstd,snappy"
    std::string                          m_stable_api_version;  // "": none;
                                                              // "1" (5.0)
    bool                                 m_stable_api_strict;   // false
    bool                                 m_direct_connection;   // false
    bool                                 m_load_balanced;       // false

    std::map<std::string, std::string> m_extra_options;

    // construction - the defaults (localhost, 27017); a generic
    // configuration; or a connection string alone
    DMongoConnectConfig()
        : m_auth_mechanism(DMongoAuthMechanism::none),
          m_stable_api_strict(false),
          m_direct_connection(false),
          m_load_balanced(false)
    {
        m_base.m_host = "localhost";
        m_base.m_port = 27017;
    }

    explicit DMongoConnectConfig(
        const DConnectionConfig& _base
    )
        : m_base(_base),
          m_auth_mechanism(DMongoAuthMechanism::none),
          m_stable_api_strict(false),
          m_direct_connection(false),
          m_load_balanced(false)
    {}

    explicit DMongoConnectConfig(
        const std::string& _uri
    )
        : m_connection_uri(_uri),
          m_auth_mechanism(DMongoAuthMechanism::none),
          m_stable_api_strict(false),
          m_direct_connection(false),
          m_load_balanced(false)
    {
        // the string alone says where
        m_base.m_host.clear();
        m_base.m_port = 0;
    }

    // with_replica_set - a replica set's connection string, and the
    // database to use
    static
    DMongoConnectConfig with_replica_set(
        const std::string& _uri,
        const std::string& _database
    )
    {
        DMongoConnectConfig config(_uri);

        config.m_base.m_database = _database;

        return config;
    }

    // with_tls - a connection string, TLS insisted on, and the authorities
    // that vouch for the server's certificate
    static
    DMongoConnectConfig with_tls(
        const std::string& _uri,
        const std::string& _ca_file
    )
    {
        DMongoConnectConfig config(_uri);

        config.m_base.m_enable_ssl = true;
        config.m_base.m_ssl_ca     = _ca_file;

        return config;
    }

    // with_atlas - an Atlas cluster's mongodb+srv:// string, which implies
    // TLS, and the database to use
    static
    DMongoConnectConfig with_atlas(
        const std::string& _srv_uri,
        const std::string& _database
    )
    {
        DMongoConnectConfig config(_srv_uri);

        config.m_base.m_database   = _database;
        config.m_base.m_enable_ssl = true;

        return config;
    }
};


//==============================================================================
// 6.  MONGODB CONNECTION
//==============================================================================

// 6.1    Results
//------------------------------------------------------------------------------
// 6.1.1
// DMongoWriteResult
//   struct: what a write did, as the server counted it
// (dj_mongodb_write_counts): documents inserted; matched by an update's
// filter; changed by it, one it matched and left as it was not counted;
// deleted; and inserted by an upsert, none having matched.
struct DMongoWriteResult
{
    re_std::int64_t m_inserted = 0;
    re_std::int64_t m_matched  = 0;
    re_std::int64_t m_modified = 0;
    re_std::int64_t m_deleted  = 0;
    re_std::int64_t m_upserted = 0;
};

// 6.1.2
// DMongoValidation
//   struct: what validate found of a collection: whether it is sound, and
// the server's report, as canonical Extended JSON.
struct DMongoValidation
{
    bool        m_valid = false;
    std::string m_report;
};

// 6.2    The layer
//------------------------------------------------------------------------------
// 6.2.1
// DMongodbLayer
//   struct: the MongoDB layer, as DDatabaseConnection takes a layer (its
// run_layer and ask_layer). It has no prepared statements, so it names no
// statement_face, and DPreparedStatement and DStreamingResultSet are never
// made of it. A result means the connection was lost when it is the
// driver's failure to reach the deployment (d_mongodb_result_is_unreachable)
// - a connection that broke or could not be made, or no server to use in
// the time the driver waits for one - which leaves the connection in error
// until reconnect(), though the driver would try again by itself.
struct DMongodbLayer
{
    using handle_type = struct ::dj_mongodb*;

    // holds_connection - false: a cursor or a change stream reads through
    // the connection while it runs other operations
    static constexpr bool holds_connection = false;

    // connection_lost - whether a result means the connection was lost, as
    // the description above says
    static
    bool connection_lost(
        int _result
    ) noexcept
    {
        return face::DMongodb::result_is_unreachable(_result);
    }

    /**
     * @brief Describes a failed call of the MongoDB layer, as fail does.
     *
     * @note The handle keeps the message of its latest failure, until the
     *       next; a failure the handle did not record - one before there
     *       was a handle, or one of a NULL handle - has the result's own
     *       description.
     *
     * @param[in] _db         the handle the call ran on; may be `NULL`.
     * @param[in] _operation  the operation's name.
     * @param[in] _result     the call's result.
     * @return "MongoDB", the operation, and the failure, in the words of the
     *         server, the driver or the layer; then the code: the server's,
     *         and its name ("11000, DuplicateKey"), the driver's, libbson's
     *         or the layer's domain and code, or db_common.h's number.
     * @throws std::bad_alloc when memory runs out.
     */
    static
    std::string describe(
        handle_type _db,
        const char* _operation,
        int         _result
    );

    /**
     * @brief The failure for a failed call already described.
     *
     * @param[in] _kind     the failure's kind, unless `_result` means the
     *                      connection was lost.
     * @param[in] _message  the failure, as describe gives it.
     * @param[in] _result   the call's result.
     * @return a connection failure for a lost connection, otherwise one of
     *         `_kind`, with `_message` and `_result` as its code.
     */
    static
    DFailure fail_as(
        DFailureKind _kind,
        std::string  _message,
        int          _result
    );

    /**
     * @brief The failure for a failed call of the MongoDB layer.
     *
     * @param[in] _db         the handle the call ran on; may be `NULL`.
     * @param[in] _kind       the failure's kind, unless `_result` means the
     *                        connection was lost.
     * @param[in] _operation  the operation's name, for the message.
     * @param[in] _result     the call's result.
     * @return a connection failure for a lost connection, otherwise one of
     *         `_kind`, with `_result` - the server's code, the driver's,
     *         libbson's or the layer's packed, or a negative D_DB_* - as its
     *         code, and describe's message.
     */
    static
    DFailure fail(
        handle_type  _db,
        DFailureKind _kind,
        const char*  _operation,
        int          _result
    );
};

// forward declarations
// 6.3    Cursors and change streams
//------------------------------------------------------------------------------
class DMongoConnection;

// 6.3.1
// DMongoCursor
//   class: a query's documents, read a page at a time as the server sends
// them (mongodb_cursor.h): a find's, an aggregation's, or a command's whose
// reply holds a cursor, as DMongoConnection's find_cursor,
// aggregate_cursor and command_cursor open them. Each page is a
// DBufferedResultSet of documents, one column, "document"; a page shorter
// than the size asked for, none possibly, says the documents are done. A
// cursor opened in a transaction belongs to it: once the transaction ends,
// a read of it fails as a query, D_MONGODB_ERROR_TRANSACTION_CURSOR. It
// belongs to its connection's session: closing the connection closes it,
// and a read of a closed cursor fails as a query, D_DB_INVALID_ARGUMENT. A
// failure is described as the connection's operations describe theirs, a
// lost connection marking the connection lost. Not copyable or movable: the
// session knows it by its address, and the connection hands it out as
// std::unique_ptr.
class DMongoCursor
{
public:
    /**
     * @brief Closes the cursor, unless the connection closed it already.
     */
    ~DMongoCursor();

    DMongoCursor(
        const DMongoCursor&
    ) = delete;
    DMongoCursor& operator=(
        const DMongoCursor&
    ) = delete;
    DMongoCursor(
        DMongoCursor&&
    ) = delete;
    DMongoCursor& operator=(
        DMongoCursor&&
    ) = delete;

    /**
     * @brief Reads the next page of documents.
     *
     * @param[in] _max  the most documents the page holds; 1 or more.
     * @return the page, held apart from the cursor: `_max` documents, or
     *         fewer at the end, none once the cursor is done. A query
     *         failure, D_DB_INVALID_ARGUMENT, for a closed cursor or a `_max`
     *         of 0, and the server's code for a batch it could not send,
     *         which ends the cursor; a connection failure where the
     *         deployment cannot be reached.
     */
    D_NODISCARD DResult<DBufferedResultSet> fetch(
        std::size_t _max
    );

    // state - whether the cursor is open, and whether its documents are
    // done: true once a page came back short, or the cursor closed
    bool is_open() const noexcept;
    bool is_done() const noexcept;

    /**
     * @brief Closes the cursor, which the server then forgets.
     *
     * @post The cursor is closed: a read fails as a query.
     */
    void close() noexcept;

private:
    friend class DMongoConnection;

    // made by the connection, which has opened the driver's cursor
    DMongoCursor(
        std::shared_ptr<internal::session> _session,
        struct ::dj_mongodb*               _db,
        face::DMongodbCursor&&             _cursor
    );

    // m_closed - the session closing the cursor, as the connection closes
    static
    void m_closed(
        void* _cursor
    ) noexcept;

    std::shared_ptr<internal::session> m_session;
    struct ::dj_mongodb*                m_db;
    face::DMongodbCursor               m_cursor;
};

// 6.3.2
// DMongoChangeStream
//   class: the changes made to a collection, a database or a whole
// deployment, as they happen (mongodb_cursor.h), as DMongoConnection's
// watch_collection, watch_database and watch_deployment open them. Each
// fetch waits for events as long as the options' maxAwaitTimeMS - the
// server's own wait, a second, without one - and returns those that
// arrived, none when none did, each a document of one column, "document".
// The stream resumes by itself after a failure the driver can resume from;
// its resume token says where it is, for a stream opened later to start
// after ("resumeAfter" or "startAfter" among its options). It belongs to its
// connection's session as a cursor does, and fails as a cursor does. Not
// copyable or movable.
class DMongoChangeStream
{
public:
    /**
     * @brief Closes the stream, unless the connection closed it already.
     */
    ~DMongoChangeStream();

    DMongoChangeStream(
        const DMongoChangeStream&
    ) = delete;
    DMongoChangeStream& operator=(
        const DMongoChangeStream&
    ) = delete;
    DMongoChangeStream(
        DMongoChangeStream&&
    ) = delete;
    DMongoChangeStream& operator=(
        DMongoChangeStream&&
    ) = delete;

    /**
     * @brief Reads the events that arrive, waiting as the options said.
     *
     * @param[in] _max  the most events to read; 1 or more.
     * @return the events, held apart from the stream; none when none
     *         arrived in the wait. A query failure, D_DB_INVALID_ARGUMENT,
     *         for a closed stream or a `_max` of 0, and the server's code,
     *         or the driver's, for a failure the stream could not resume
     *         from, which ends it; a connection failure where the deployment
     *         cannot be reached.
     */
    D_NODISCARD DResult<DBufferedResultSet> fetch(
        std::size_t _max
    );

    /**
     * @brief Says where the stream is: the resume token of the last event
     *        read, or of the latest batch the server sent.
     *
     * @return the token, a document, as canonical Extended JSON;
     *         std::nullopt before the stream has one. A query failure,
     *         D_DB_INVALID_ARGUMENT, for a closed stream.
     */
    D_NODISCARD DResult<std::optional<std::string>> resume_token() const;

    // is_open - whether the stream is open
    bool is_open() const noexcept;

    /**
     * @brief Closes the stream.
     *
     * @post The stream is closed: a read fails as a query.
     */
    void close() noexcept;

private:
    friend class DMongoConnection;

    // made by the connection, which has opened the driver's stream
    DMongoChangeStream(
        std::shared_ptr<internal::session> _session,
        struct ::dj_mongodb*               _db,
        face::DMongodbChangeStream&&       _stream
    );

    // m_closed - the session closing the stream, as the connection closes
    static
    void m_closed(
        void* _stream
    ) noexcept;

    std::shared_ptr<internal::session> m_session;
    struct ::dj_mongodb*                m_db;
    face::DMongodbChangeStream        m_stream;
};

// 6.4    The class
//------------------------------------------------------------------------------
// 6.4.1
// DMongoConnection
//   class: a connection to a MongoDB deployment, through the driver, over
// the MongoDB layer's face, which it holds and which closes the connection
// when it goes. Connecting gives the layer what DMongoConnectConfig names,
// a connection string first, the settings after it, and pings the server;
// a connection is either open with all of it or not open. execute_query,
// execute_update and execute run a command on the current database, as the
// banner says: execute_query returns its cursor's documents, every batch,
// or its reply as one row for a command without one, and execute_update
// the documents it wrote.
//   Every other member is one call of the layer on the current database,
// which the configuration's database, or the connection string's, names
// first, and use_database changes; a filter, a document, an update, a
// pipeline or options is Extended JSON, and an empty string means none -
// every document, for a filter - where the layer takes none. Documents come
// back as the document format writes them, canonical Extended JSON unless
// set otherwise. Each write records what it changed, which
// get_affected_rows() then answers.
//   Transactions run in the connection's own session, on a replica set, a
// sharded cluster or a load balancer: begin_transaction, commit and
// rollback, and begin_transaction with options - readConcern,
// writeConcern, readPreference, maxCommitTimeMS. A failure inside one
// fails it on the server: everything but a rollback then fails,
// in_failed_transaction() saying so. There is no auto-commit mode to turn
// off: outside a transaction every write stands on its own.
//   A member fails as the operations do (database_connection.hpp): a
// connection failure when the connection is not open, or a failure lost it,
// and otherwise the failure its contract names, with the layer's result -
// the server's code as it sent it, the driver's, libbson's or the layer's
// packed above every code a server uses, or a negative D_DB_* - as its code;
// text holding a NUL is refused first, a query failure,
// D_DB_INVALID_ARGUMENT. Not copyable; movable.
//
// Usage:
//   DMongoConnection conn("mongodb://db.example/shop?replicaSet=rs0");
//   if (auto opened = conn.connect(); !opened)
//   {
//       // opened.error().m_kind, .m_code, .m_message
//   }
//   conn.insert_one("orders", R"({"item": "pen", "qty": 3})");
//   auto found = conn.find("orders", R"({"qty": {"$gt": 1}})");
class DMongoConnection
    : public DDatabaseConnection<DMongoConnection, DDatabaseType::mongodb>
{
public:
    using base_type           = DDatabaseConnection<DMongoConnection,
                                                    DDatabaseType::mongodb>;
    using layer_type          = DMongodbLayer;
    using client_capabilities = mongo_client_capabilities;
    using version_info        = DMongoVersionInfo;

    // type_support, feature_support - client_capabilities, by their former
    // names (2026.10.28), for one release
    using type_support [[deprecated("client_capabilities")]] =
        mongo_client_capabilities;
    using feature_support [[deprecated("client_capabilities")]] =
        mongo_client_capabilities;

    // the base's begin_transaction, beside the one with options below
    using base_type::begin_transaction;

    // construction - with DMongoConnectConfig's defaults (localhost,
    // 27017); with a generic configuration; with a MongoDB one; or with a
    // connection string alone. Nothing connects before connect()
    DMongoConnection();
    explicit
    DMongoConnection(
        const DConnectionConfig& _config
    );
    explicit
    DMongoConnection(
        const DMongoConnectConfig& _config
    );
    explicit
    DMongoConnection(
        const std::string& _uri
    );

    /**
     * @brief Closes the connection, its cursors and change streams first.
     */
    ~DMongoConnection();

    DMongoConnection(
        const DMongoConnection&
    ) = delete;
    DMongoConnection& operator=(
        const DMongoConnection&
    ) = delete;

    DMongoConnection(
        DMongoConnection&&
    ) noexcept = default;
    DMongoConnection& operator=(
        DMongoConnection&&
    ) noexcept = default;

    /**
     * @brief Opens the connection over a client a program made with the
     *        driver's own calls (d_mongodb_adopt), as connect() opens one
     *        from the configuration, which then names only the database.
     *
     * @note The client must read failures in the driver's second error API,
     *       or never have been set to an error API; it is pinged, as a
     *       connect pings. A reconnect() connects from the configuration.
     *
     * @param[in] _native  the mongoc_client_t*.
     * @param[in] _owned   whether closing the connection destroys the client
     *                     as well.
     * @return nothing; a connection failure, D_DB_INVALID_ARGUMENT, for a
     *         NULL client, or one set to the first error API, and the
     *         server's or the driver's code when the server cannot be
     *         reached; as connect() otherwise. On failure the client is the
     *         program's, whatever `_owned` said.
     */
    D_NODISCARD DResult<void> adopt(
        void* _native,
        bool  _owned
    );

    /**
     * @brief Runs a command on a database, and returns its reply.
     *
     * @param[in] _command   the command, as Extended JSON.
     * @param[in] _database  the database; "" for the current one.
     * @return the reply, as the document format writes it; a query failure
     *         with the server's code when it refuses the command, or the
     *         reply reports a write's failure, and libbson's code, packed,
     *         for text that is not JSON.
     */
    D_NODISCARD DResult<std::string> run_command(
        const std::string& _command,
        const std::string& _database = ""
    );

    // 6.4.1.1  Documents
    //   mongodb_document.h, on the current database. Each fails as a query
    //   with the server's code for a write or a read it refuses (11000 for a
    //   duplicate key, 121 for a document its validator refuses), libbson's
    //   for text that is not JSON, and D_DB_INVALID_ARGUMENT for JSON of the
    //   wrong shape or no collection.

    /**
     * @brief Inserts a document, given an ObjectId as its _id where it has
     *        none.
     *
     * @param[in] _collection  the collection, made if it is not there.
     * @param[in] _document    the document.
     * @return the document's _id, as Extended JSON: {"$oid": "..."} for one
     *         the layer made; a failure as the section says.
     */
    D_NODISCARD DResult<std::string> insert_one(
        const std::string& _collection,
        const std::string& _document
    );

    /**
     * @brief Inserts the documents of a JSON array, in its order.
     *
     * @param[in] _collection  the collection.
     * @param[in] _documents   the documents, a JSON array.
     * @param[in] _ordered     whether to stop at the first that fails;
     *                         otherwise every one is tried, and the first
     *                         failure returned.
     * @return how many went in; a failure as the section says, after those
     *         before it went in, which get_affected_rows() then counts.
     */
    D_NODISCARD DResult<re_std::int64_t> insert_many(
        const std::string& _collection,
        const std::string& _documents,
        bool               _ordered = true
    );

    // finding - the documents a filter matches, a find's options among
    // them (sort, projection, skip, limit, hint, collation, ...): every one,
    // a row each; the first in the options' sort, std::nullopt for none; and
    // every one beside its _id, as d_mongodb_find_keyed returns them, both
    // canonical whatever the document format
    D_NODISCARD DResult<DBufferedResultSet> find(
        const std::string& _collection,
        const std::string& _filter = "",
        const std::string& _options = ""
    );
    D_NODISCARD DResult<std::optional<std::string>> find_one(
        const std::string& _collection,
        const std::string& _filter = "",
        const std::string& _options = ""
    );
    D_NODISCARD DResult<DBufferedResultSet> find_keyed(
        const std::string& _collection,
        const std::string& _filter = "",
        const std::string& _options = ""
    );

    // updating and replacing - the first document the filter matches, or
    // every one, with update operators ({"$set": ...}) or a pipeline; or the
    // first replaced by a document without operators; the options an
    // update's (upsert, arrayFilters, collation, hint, let, comment). Each
    // returns what it did
    D_NODISCARD DResult<DMongoWriteResult> update_one(
        const std::string& _collection,
        const std::string& _filter,
        const std::string& _update,
        const std::string& _options = ""
    );
    D_NODISCARD DResult<DMongoWriteResult> update_many(
        const std::string& _collection,
        const std::string& _filter,
        const std::string& _update,
        const std::string& _options = ""
    );
    D_NODISCARD DResult<DMongoWriteResult> replace_one(
        const std::string& _collection,
        const std::string& _filter,
        const std::string& _replacement,
        const std::string& _options = ""
    );

    // deleting - the first document the filter matches, or every one; the
    // options a delete's. Each returns how many it deleted
    D_NODISCARD DResult<re_std::int64_t> delete_one(
        const std::string& _collection,
        const std::string& _filter,
        const std::string& _options = ""
    );
    D_NODISCARD DResult<re_std::int64_t> delete_many(
        const std::string& _collection,
        const std::string& _filter,
        const std::string& _options = ""
    );

    // counting - the documents a filter matches, exactly (skip, limit,
    // hint, collation among the options); and the collection's documents
    // as its metadata counts them, quickly, which a transaction refuses
    // (D_DB_UNSUPPORTED). A collection that is not there has none
    D_NODISCARD DResult<re_std::int64_t> count_documents(
        const std::string& _collection,
        const std::string& _filter = "",
        const std::string& _options = ""
    ) const;
    D_NODISCARD DResult<re_std::int64_t> estimated_document_count(
        const std::string& _collection,
        const std::string& _options = ""
    ) const;

    // distinct, aggregating - a field's values among the documents a
    // filter matches, a row each, one column, "value"; and a pipeline's
    // documents, the pipeline a JSON array of stages, on a collection, or
    // on the database for a collection of "" ($currentOp, $documents)
    D_NODISCARD DResult<DBufferedResultSet> distinct(
        const std::string& _collection,
        const std::string& _field,
        const std::string& _filter = "",
        const std::string& _options = ""
    );
    D_NODISCARD DResult<DBufferedResultSet> aggregate(
        const std::string& _collection,
        const std::string& _pipeline,
        const std::string& _options = ""
    );

    // finding and modifying - the first document the filter matches,
    // updated, replaced or deleted in one step, and returned as it was, or
    // as it became with "returnDocument": "after" among the options;
    // std::nullopt where none matched and none was upserted
    D_NODISCARD DResult<std::optional<std::string>> find_one_and_update(
        const std::string& _collection,
        const std::string& _filter,
        const std::string& _update,
        const std::string& _options = ""
    );
    D_NODISCARD DResult<std::optional<std::string>> find_one_and_replace(
        const std::string& _collection,
        const std::string& _filter,
        const std::string& _replacement,
        const std::string& _options = ""
    );
    D_NODISCARD DResult<std::optional<std::string>> find_one_and_delete(
        const std::string& _collection,
        const std::string& _filter,
        const std::string& _options = ""
    );

    /**
     * @brief Sends many writes to a collection, in as few commands as the
     *        server allows.
     *
     * @param[in] _collection  the collection.
     * @param[in] _operations  the writes, a JSON array of models as the
     *                         drivers write them: {"insertOne": {"document":
     *                         ...}}, {"updateOne" or "updateMany": {"filter",
     *                         "update", ...}}, {"replaceOne": {"filter",
     *                         "replacement", ...}}, {"deleteOne" or
     *                         "deleteMany": {"filter", ...}}.
     * @param[in] _ordered     whether to stop at the first that fails.
     * @param[in] _options     bypassDocumentValidation, comment, let,
     *                         writeConcern; or "".
     * @return what the writes did; a failure as the section says, with the
     *         first write error's code, after the writes before it were made;
     *         the server's whole reply then holds every error
     *         (get_error_reply).
     */
    D_NODISCARD DResult<DMongoWriteResult> bulk_write(
        const std::string& _collection,
        const std::string& _operations,
        bool               _ordered = true,
        const std::string& _options = ""
    );

    /**
     * @brief Sends many writes, to any collections of any databases, as the
     *        server's one bulkWrite command (8.0; driver 1.28).
     *
     * @param[in] _operations  the writes, as bulk_write's, each with a
     *                         "namespace", "db.collection", beside its
     *                         fields.
     * @param[in] _ordered     whether to stop at the first that fails.
     * @param[in] _options     as bulk_write's; or "".
     * @return what the writes did; a failure as bulk_write's, and
     *         D_DB_UNSUPPORTED before server 8.0 or driver 1.28
     *         (supports_bulk_write).
     */
    D_NODISCARD DResult<DMongoWriteResult> client_bulk_write(
        const std::string& _operations,
        bool               _ordered = true,
        const std::string& _options = ""
    );

    // 6.4.1.2  Cursors and change streams
    //   mongodb_cursor.h. Each returns what it opened, which belongs to the
    //   connection's session (DMongoCursor); a change stream needs a
    //   replica set or a sharded cluster (supports_change_streams), and
    //   fails as a query, D_DB_UNSUPPORTED, on a standalone server.

    // cursors - a find, an aggregation, or any command whose reply holds a
    // cursor, read a page at a time
    D_NODISCARD DResult<std::unique_ptr<DMongoCursor>> find_cursor(
        const std::string& _collection,
        const std::string& _filter = "",
        const std::string& _options = ""
    );
    D_NODISCARD DResult<std::unique_ptr<DMongoCursor>> aggregate_cursor(
        const std::string& _collection,
        const std::string& _pipeline,
        const std::string& _options = ""
    );
    D_NODISCARD DResult<std::unique_ptr<DMongoCursor>> command_cursor(
        const std::string& _command
    );

    // change streams - a collection's, the current database's, or the whole
    // deployment's changes, a pipeline of $match and $project stages
    // filtering them, and the options a stream's (fullDocument,
    // resumeAfter, startAfter, startAtOperationTime, maxAwaitTimeMS,
    // batchSize)
    D_NODISCARD DResult<std::unique_ptr<DMongoChangeStream>> watch_collection(
        const std::string& _collection,
        const std::string& _pipeline = "",
        const std::string& _options = ""
    );
    D_NODISCARD DResult<std::unique_ptr<DMongoChangeStream>> watch_database(
        const std::string& _pipeline = "",
        const std::string& _options = ""
    );
    D_NODISCARD DResult<std::unique_ptr<DMongoChangeStream>> watch_deployment(
        const std::string& _pipeline = "",
        const std::string& _options = ""
    );

    // 6.4.1.3  Databases, collections, views and indexes
    //   mongodb_database.h and mongodb_schema.h; a name is the database's,
    //   the collection's, the view's or the index's own. Each fails as a
    //   query with the server's code when it refuses (48 for a collection
    //   there already, 26 for one that is not), and D_DB_INVALID_ARGUMENT for
    //   an empty name.

    // databases - whether the deployment has one of the name (MongoDB has
    // no empty database: one exists from its first collection); dropping
    // one, a database not there a success with _if_exists; the names; and
    // making one current, which the configuration then names
    D_NODISCARD DResult<bool> has_database(
        const std::string& _name
    ) const;
    D_NODISCARD DResult<void> drop_database(
        const std::string& _name,
        bool               _if_exists = true
    );
    D_NODISCARD DResult<std::vector<std::string>> list_databases() const;
    D_NODISCARD DResult<void> use_database(
        const std::string& _name
    );

    // collections - whether the current database has one of the name, a
    // view not counting; making one with the create command's options
    // ({"capped": true, "size": 4096}, {"timeseries": {...}}, {"validator":
    // {...}}), one there a success with _if_not_exists; dropping one, its
    // indexes with it, or a view; renaming one within the database, a
    // collection there under the new name dropped first with _drop_target;
    // the names, views left out; and what listCollections says of one (its
    // type, options, info and _id index), canonical
    D_NODISCARD DResult<bool> has_collection(
        const std::string& _name
    ) const;
    D_NODISCARD DResult<void> create_collection(
        const std::string& _name,
        const std::string& _options = "",
        bool               _if_not_exists = true
    );
    D_NODISCARD DResult<void> drop_collection(
        const std::string& _name,
        bool               _if_exists = true
    );
    D_NODISCARD DResult<void> rename_collection(
        const std::string& _from,
        const std::string& _to,
        bool               _drop_target = false
    );
    D_NODISCARD DResult<std::vector<std::string>> list_collections() const;
    D_NODISCARD DResult<std::string> get_collection_info(
        const std::string& _name
    ) const;

    // views - whether there is one of the name; making one of a collection
    // or a view, over a pipeline, with a collation among the options; one
    // there a success with _if_not_exists; dropping one, never a
    // collection; and the names
    D_NODISCARD DResult<bool> has_view(
        const std::string& _name
    ) const;
    D_NODISCARD DResult<void> create_view(
        const std::string& _name,
        const std::string& _source,
        const std::string& _pipeline,
        const std::string& _options = "",
        bool               _if_not_exists = true
    );
    D_NODISCARD DResult<void> drop_view(
        const std::string& _name,
        bool               _if_exists = true
    );
    D_NODISCARD DResult<std::vector<std::string>> list_views() const;

    // indexes - whether a collection has one of the name; building one
    // over keys ({"qty": 1}), unique or not, with createIndexes' options,
    // the collection made if it is not there, one of the name there a
    // success with _if_not_exists (whatever its keys); dropping one; the
    // names, "_id_" first; and each one's description, a row each
    D_NODISCARD DResult<bool> has_index(
        const std::string& _collection,
        const std::string& _name
    ) const;
    D_NODISCARD DResult<void> create_index(
        const std::string& _collection,
        const std::string& _name,
        const std::string& _keys,
        bool               _unique = false,
        const std::string& _options = "",
        bool               _if_not_exists = true
    );
    D_NODISCARD DResult<void> drop_index(
        const std::string& _collection,
        const std::string& _name,
        bool               _if_exists = true
    );
    D_NODISCARD DResult<std::vector<std::string>> list_indexes(
        const std::string& _collection
    ) const;
    D_NODISCARD DResult<DBufferedResultSet> describe_indexes(
        const std::string& _collection
    ) const;

    // 6.4.1.4  Transactions
    /**
     * @brief Begins a transaction with options of its own.
     *
     * @param[in] _options  readConcern, writeConcern, readPreference,
     *                      maxCommitTimeMS, as JSON; "" for the connection's
     *                      concerns and preference.
     * @return nothing; a transaction failure, D_DB_UNSUPPORTED, where the
     *         deployment has no transactions, and the layer's result for one
     *         already open or options it cannot read; as every operation
     *         when the connection is not open.
     */
    D_NODISCARD DResult<void> begin_transaction(
        const std::string& _options
    );

    // in_failed_transaction - whether the open transaction failed on the
    // server, so that only a rollback is left; false outside one
    bool in_failed_transaction() const noexcept;

    // 6.4.1.5  GridFS
    //   mongodb_gridfs.h: files kept as chunks in a bucket, "fs" for a
    //   bucket of "", of the current database. An _id is Extended JSON, as
    //   an upload returns it. Each fails as a query, D_DB_NOT_FOUND, for no
    //   file of the _id, and with the server's or the driver's code
    //   otherwise.

    // uploading - bytes, or a file of the client's, under a file name, with
    // metadata, as JSON; each returns the file's _id
    D_NODISCARD DResult<std::string> gridfs_upload(
        const std::string&                  _filename,
        const std::vector<re_std::uint8_t>& _data,
        const std::string&                  _metadata = "",
        const std::string&                  _bucket = ""
    );
    D_NODISCARD DResult<std::string> gridfs_upload_file(
        const std::string& _filename,
        const std::string& _path,
        const std::string& _metadata = "",
        const std::string& _bucket = ""
    );

    // downloading and deleting - a file's bytes, or into a file of the
    // client's; and the file, its chunks with it
    D_NODISCARD DResult<std::vector<re_std::uint8_t>> gridfs_download(
        const std::string& _id,
        const std::string& _bucket = ""
    );
    D_NODISCARD DResult<void> gridfs_download_file(
        const std::string& _id,
        const std::string& _path,
        const std::string& _bucket = ""
    );
    D_NODISCARD DResult<void> gridfs_delete(
        const std::string& _id,
        const std::string& _bucket = ""
    );

    // finding - the newest file of a name, std::nullopt for none; and the
    // files' descriptions a filter matches, a row each
    D_NODISCARD DResult<std::optional<std::string>> gridfs_find_id(
        const std::string& _filename,
        const std::string& _bucket = ""
    );
    D_NODISCARD DResult<DBufferedResultSet> gridfs_find(
        const std::string& _filter = "",
        const std::string& _options = "",
        const std::string& _bucket = ""
    );

    // 6.4.1.6  Upkeep
    //   mongodb_maintenance.h: a collection's size in bytes, its documents
    //   and indexes as stored; the current database's; compacting a
    //   collection, which a replica set's primary runs only when forced, as
    //   the layer forces it; and validating one, the full checks with
    //   _full
    D_NODISCARD DResult<re_std::int64_t> get_collection_size(
        const std::string& _collection
    ) const;
    D_NODISCARD DResult<re_std::int64_t> get_database_size() const;
    D_NODISCARD DResult<void> compact(
        const std::string& _collection
    );
    D_NODISCARD DResult<DMongoValidation> validate(
        const std::string& _collection,
        bool               _full = false
    ) const;

    // 6.4.1.7  Settings
    //   mongodb_settings.h: the connection's defaults, which the document
    //   members, the cursors and the transactions follow and their options
    //   may replace for one operation; commands run as written. Each is
    //   given and read back as MongoDB writes it in a command, as JSON -
    //   {"level": "majority"}, {"w": "majority", "j": true}, {"mode":
    //   "secondaryPreferred", "maxStalenessSeconds": 120} - "" setting the
    //   deployment's own default, which reads back as "{}" (a read
    //   preference as primary's); or as its enum. Each fails as a query,
    //   D_DB_INVALID_ARGUMENT, for JSON that is not the setting, a level, a
    //   mode or a w of no such name, and a w of 0
    D_NODISCARD DResult<void> set_read_concern(
        const std::string& _concern
    );
    D_NODISCARD DResult<void> set_read_concern(
        DMongoReadConcern _level
    );
    D_NODISCARD DResult<std::string> get_read_concern() const;
    D_NODISCARD DResult<void> set_write_concern(
        const std::string& _concern
    );
    D_NODISCARD DResult<void> set_write_concern(
        DMongoWriteConcern _concern
    );
    D_NODISCARD DResult<std::string> get_write_concern() const;
    D_NODISCARD DResult<void> set_read_preference(
        const std::string& _preference
    );
    D_NODISCARD DResult<void> set_read_preference(
        DMongoReadPreference _mode
    );
    D_NODISCARD DResult<std::string> get_read_preference() const;

    // document format and time limit - how the documents returned are
    // written, canonical until set; and the maxTimeMS each read whose options
    // name none is given, 0 for none, a negative one refused. Read back while
    // the connection is not open, canonical and 0
    D_NODISCARD DResult<void> set_document_format(
        DMongoDocumentFormat _format
    );
    DMongoDocumentFormat get_document_format() const noexcept;
    D_NODISCARD DResult<void> set_max_time_ms(
        re_std::int64_t _milliseconds
    );
    re_std::int64_t get_max_time_ms() const noexcept;

    // 6.4.1.8  The server, the driver and errors
    //   What the server connected said of itself when the connection opened,
    //   read with no round trip: 0, false, "" and unknown while the
    //   connection is not open.

    // the server - its version's number, MAJOR*10000 + MINOR*100 + PATCH,
    // whether it is at a version or later, the newest wire protocol it
    // speaks, what the connection reached, and the replica set's name
    unsigned long server_version_number() const noexcept;
    bool server_at_least(
        unsigned _major,
        unsigned _minor,
        unsigned _patch = 0u
    ) const noexcept;
    int server_wire_version() const noexcept;
    DMongoTopology get_server_topology() const noexcept;
    std::string get_replica_set_name() const;

    // feature queries - what the server connected, its deployment and the
    // driver can do (d_mongodb_supports): multi-document transactions (a
    // replica set from 4.0, a sharded cluster from 4.2, a load balancer);
    // change streams (not standalone); time series collections (5.0);
    // clustered collections (5.3); a declared API version (5.0, driver
    // 1.18); reads at a point in time outside a transaction (5.0, not
    // standalone); change events carrying a document as it was (6.0, not
    // standalone); one bulk write across collections (8.0, driver 1.28);
    // hidden indexes (4.4); wildcard indexes (4.2). client_capabilities
    // answers for the headers, at compile time
    bool supports_transactions() const noexcept;
    bool supports_change_streams() const noexcept;
    bool supports_time_series() const noexcept;
    bool supports_clustered_collections() const noexcept;
    bool supports_stable_api() const noexcept;
    bool supports_snapshot_reads() const noexcept;
    bool supports_pre_post_images() const noexcept;
    bool supports_bulk_write() const noexcept;
    bool supports_hidden_indexes() const noexcept;
    bool supports_wildcard_indexes() const noexcept;

    // the driver - its version as the program loaded it, its number, and
    // libbson's version; "" and 0 in a build without the driver
    static
    std::string get_client_version();
    static
    unsigned long get_client_version_number() noexcept;
    static
    std::string get_bson_version();

    /**
     * @brief Sets the most verbose level of the driver's log the layer
     *        passes on, for the whole process (d_mongodb_set_log_level).
     *
     * @param[in] _level  0 (errors) to 6 (traces), or -1 for nothing.
     * @return nothing; a query failure, D_DB_INVALID_ARGUMENT, for a level
     *         outside -1 to 6, and D_DB_UNSUPPORTED in a build without the
     *         driver.
     */
    D_NODISCARD static
    DResult<void> set_log_level(
        int _level
    );
    static
    int get_log_level() noexcept;

    // the latest failure, beyond its message and code - the server's name
    // for its code ("DuplicateKey"), "" for none; whether the server or the
    // driver labelled it so ("TransientTransactionError",
    // "RetryableWriteError"), which says whether a transaction may be tried
    // again; and the server's whole reply to the request, which holds each
    // write error of a bulk write and the key a duplicate repeated,
    // std::nullopt where there was none. Each reads the handle's latest
    // failure, whichever member met it; "", false and std::nullopt while the
    // connection is not open. A label holding a NUL is a query failure,
    // D_DB_INVALID_ARGUMENT, and the reply fails only where memory runs out
    std::string get_error_name() const;
    D_NODISCARD DResult<bool> has_error_label(
        const std::string& _label
    ) const;
    D_NODISCARD DResult<std::optional<std::string>> get_error_reply() const;

    /**
     * @brief Hands back the _id of the document the latest insert_one gave
     *        the server, or the latest upsert inserted.
     *
     * @return the _id as Extended JSON; std::nullopt where no insert has
     *         happened on the connection, or the latest wrote no new
     *         document. get_last_insert_id() answers the same as a number,
     *         where it is an integer. As every operation when the connection
     *         is not open.
     */
    D_NODISCARD DResult<std::optional<std::string>>
    get_last_inserted_id() const;

    // native_client - the driver's mongoc_client_t*, for its own calls,
    // nullptr while the connection is not open: cast it where mongoc.h is
    // included; it stays the connection's, never to be destroyed
    void* get_native_client() const noexcept;

    // the operations that do not block - refused, D_DB_UNSUPPORTED, since
    // the driver has none (the audit's 11.26.6; database_connection.hpp)

    // type mapping - a BSON type as DFieldType, and a DFieldType as the
    // BSON type name $type and $jsonSchema spell, as section 1 maps them
    static
    DFieldType map_bson_type(
        DBsonType _bson
    ) noexcept
    {
        return bson_type_to_field_type(_bson);
    }

    static
    const char* bson_type_name(
        DFieldType _type
    ) noexcept
    {
        return field_type_to_bson_type_name(_type);
    }

    // configuration - the MongoDB settings, base among them as the
    // connection's generic configuration now is, which connect(config)
    // replaces; setting them replaces the generic configuration with
    // theirs, for the next connect
    DMongoConnectConfig get_mongo_config() const;
    void set_mongo_config(
        const DMongoConnectConfig& _config
    );

    // get_face - the MongoDB layer's face, for the layer's other calls -
    // its f forms, a cursor's own options; closing or replacing the handle
    // through it is the connection's to do, not the face's
    face::DMongodb& get_face() noexcept;
    const face::DMongodb& get_face() const noexcept;

    // hooks (mongodb.cpp) - DDatabaseConnection calls these, programs the
    // operations they implement, whose contracts they keep
    DResult<void> connect_impl();
    void disconnect_impl() noexcept;
    bool is_connected_impl() const noexcept;
    bool ping_impl() const noexcept;
    DResult<face::DRows> execute_query_impl(
        const std::string& _command
    );
    DResult<re_std::int64_t> execute_update_impl(
        const std::string& _command
    );
    std::string get_server_version_impl() const;
    DResult<re_std::int64_t> get_last_insert_id_impl() const;
    DResult<void> begin_transaction_impl();
    DResult<void> commit_impl();
    DResult<void> rollback_impl();
    bool in_transaction_impl() const noexcept;
    struct ::dj_mongodb* native_handle_impl() const noexcept;

private:
    // DAdoption
    //   struct: a client adopt() hands connect_impl, in place of the
    // configuration's.
    struct DAdoption
    {
        void* m_native;
        bool  m_owned;
    };

    /**
     * @brief Describes a failure of the MongoDB layer, as DMongodbLayer::fail
     *        does.
     *
     * @param[in] _result     the call's result.
     * @param[in] _kind       a failure's kind, unless it lost the connection.
     * @param[in] _operation  the operation's name, for the message.
     * @return nothing for 0; otherwise DMongodbLayer::fail's failure.
     */
    DResult<void> m_check(
        int          _result,
        DFailureKind _kind,
        const char*  _operation
    ) const;

    // m_wrote - what the latest write changed, as get_affected_rows() then
    // answers
    void m_wrote() noexcept;

    // m_supports - the layer's answer for the server connected; false
    // while the connection is not open
    bool m_supports(
        dj_mongodb_feature _feature
    ) const noexcept;

    // m_document - the first row's document, as text or as bytes;
    // std::nullopt for no row
    static
    std::optional<std::string> m_document(
        const face::DRows& _rows
    );

    /**
     * @brief A find-and-modify's document, what it changed recorded first.
     *
     * @param[in] _result     the call's result.
     * @param[in] _found      the rows it wrote.
     * @param[in] _operation  the operation's name, for a failure.
     * @return the document; std::nullopt for none. m_check's failure,
     *         unless `_result` is 0 or D_DB_NOT_FOUND.
     */
    DResult<std::optional<std::string>> m_modified(
        int                _result,
        const face::DRows& _found,
        const char*        _operation
    );

    // m_cursor, m_stream - what a call opened, enrolled in the session
    std::unique_ptr<DMongoCursor> m_cursor(
        face::DMongodbCursor&& _opened
    );
    std::unique_ptr<DMongoChangeStream> m_stream(
        face::DMongodbChangeStream&& _opened
    );

    // m_connect - the handle the configuration names, opened into
    // `_opened`; a connection failure where it cannot be
    DResult<void> m_connect(
        face::DMongodb& _opened
    );

    DMongoConnectConfig        m_mongo_config;
    face::DMongodb             m_db;
    std::optional<DAdoption>   m_adopting;
};


//==============================================================================
// 7.  EXPRESSION DETECTORS
//==============================================================================
// Sections 7 to 11, once mongo_traits.hpp and mongo_concepts.hpp, detect
// which of DMongoConnection's members a type has: as traits from C++17, and
// as concepts from C++20, which forward to the traits. Each detector is the
// member's call, its text arguments a const std::string& each (2026.10.28:
// MongoDB's transactions are begin_transaction, commit and rollback, its
// many writes bulk_write, its concerns JSON, and an index takes a name, as
// the layer's do; start_session, which no member is, went).

// 7.1    Documents
//------------------------------------------------------------------------------
// mongo_insert_one_t
//   detector: insert_one(collection, document).
template<typename T>
using mongo_insert_one_t = decltype(std::declval<T&>().insert_one(
                               std::declval<const std::string&>(),
                               std::declval<const std::string&>()));

// mongo_find_one_t
//   detector: find_one(collection, filter).
template<typename T>
using mongo_find_one_t = decltype(std::declval<T&>().find_one(
                             std::declval<const std::string&>(),
                             std::declval<const std::string&>()));

// mongo_update_one_t
//   detector: update_one(collection, filter, update).
template<typename T>
using mongo_update_one_t = decltype(std::declval<T&>().update_one(
                               std::declval<const std::string&>(),
                               std::declval<const std::string&>(),
                               std::declval<const std::string&>()));

// mongo_delete_one_t
//   detector: delete_one(collection, filter).
template<typename T>
using mongo_delete_one_t = decltype(std::declval<T&>().delete_one(
                               std::declval<const std::string&>(),
                               std::declval<const std::string&>()));

// mongo_replace_one_t
//   detector: replace_one(collection, filter, replacement).
template<typename T>
using mongo_replace_one_t = decltype(std::declval<T&>().replace_one(
                                std::declval<const std::string&>(),
                                std::declval<const std::string&>(),
                                std::declval<const std::string&>()));

// 7.2    Finding and aggregating
//------------------------------------------------------------------------------
// mongo_find_t
//   detector: find(collection, filter).
template<typename T>
using mongo_find_t = decltype(std::declval<T&>().find(
                         std::declval<const std::string&>(),
                         std::declval<const std::string&>()));

// mongo_count_documents_t
//   detector: count_documents(collection, filter), const.
template<typename T>
using mongo_count_documents_t =
    decltype(std::declval<const T&>().count_documents(
        std::declval<const std::string&>(),
        std::declval<const std::string&>()));

// mongo_aggregate_t
//   detector: aggregate(collection, pipeline).
template<typename T>
using mongo_aggregate_t = decltype(std::declval<T&>().aggregate(
                              std::declval<const std::string&>(),
                              std::declval<const std::string&>()));

// 7.3    Collections
//------------------------------------------------------------------------------
// mongo_create_collection_t
//   detector: create_collection(name).
template<typename T>
using mongo_create_collection_t = decltype(std::declval<T&>().create_collection(
                                      std::declval<const std::string&>()));

// mongo_drop_collection_t
//   detector: drop_collection(name).
template<typename T>
using mongo_drop_collection_t = decltype(std::declval<T&>().drop_collection(
                                    std::declval<const std::string&>()));

// mongo_has_collection_t
//   detector: has_collection(name), const.
template<typename T>
using mongo_has_collection_t = decltype(std::declval<const T&>().has_collection(
                                   std::declval<const std::string&>()));

// mongo_list_collections_t
//   detector: list_collections(), const.
template<typename T>
using mongo_list_collections_t =
    decltype(std::declval<const T&>().list_collections());

// 7.4    Change streams and cursors
//------------------------------------------------------------------------------
// mongo_watch_collection_t
//   detector: watch_collection(collection).
template<typename T>
using mongo_watch_collection_t = decltype(std::declval<T&>().watch_collection(
                                     std::declval<const std::string&>()));

// mongo_watch_database_t
//   detector: watch_database().
template<typename T>
using mongo_watch_database_t = decltype(std::declval<T&>().watch_database());

// mongo_find_cursor_t
//   detector: find_cursor(collection).
template<typename T>
using mongo_find_cursor_t = decltype(std::declval<T&>().find_cursor(
                                std::declval<const std::string&>()));

// 7.5    Many writes at once
//------------------------------------------------------------------------------
// mongo_bulk_write_t
//   detector: bulk_write(collection, operations).
template<typename T>
using mongo_bulk_write_t = decltype(std::declval<T&>().bulk_write(
                               std::declval<const std::string&>(),
                               std::declval<const std::string&>()));

// 7.6    GridFS
//------------------------------------------------------------------------------
// mongo_gridfs_upload_t
//   detector: gridfs_upload(filename, bytes).
template<typename T>
using mongo_gridfs_upload_t =
    decltype(std::declval<T&>().gridfs_upload(
        std::declval<const std::string&>(),
        std::declval<const std::vector<re_std::uint8_t>&>()));

// mongo_gridfs_download_t
//   detector: gridfs_download(id).
template<typename T>
using mongo_gridfs_download_t = decltype(std::declval<T&>().gridfs_download(
                                    std::declval<const std::string&>()));

// 7.7    Indexes
//------------------------------------------------------------------------------
// mongo_create_index_t
//   detector: create_index(collection, name, keys).
template<typename T>
using mongo_create_index_t = decltype(std::declval<T&>().create_index(
                                 std::declval<const std::string&>(),
                                 std::declval<const std::string&>(),
                                 std::declval<const std::string&>()));

// mongo_list_indexes_t
//   detector: list_indexes(collection), const.
template<typename T>
using mongo_list_indexes_t = decltype(std::declval<const T&>().list_indexes(
                                 std::declval<const std::string&>()));

// 7.8    Transactions
//------------------------------------------------------------------------------
// mongo_begin_transaction_t
//   detector: begin_transaction().
template<typename T>
using mongo_begin_transaction_t =
    decltype(std::declval<T&>().begin_transaction());

// mongo_commit_t
//   detector: commit().
template<typename T>
using mongo_commit_t = decltype(std::declval<T&>().commit());

// mongo_rollback_t
//   detector: rollback().
template<typename T>
using mongo_rollback_t = decltype(std::declval<T&>().rollback());

// 7.9    Concerns
//------------------------------------------------------------------------------
// mongo_set_read_concern_t
//   detector: set_read_concern(concern).
template<typename T>
using mongo_set_read_concern_t = decltype(std::declval<T&>().set_read_concern(
                                     std::declval<const std::string&>()));

// mongo_set_write_concern_t
//   detector: set_write_concern(concern).
template<typename T>
using mongo_set_write_concern_t = decltype(std::declval<T&>().set_write_concern(
                                      std::declval<const std::string&>()));


//==============================================================================
// 8.  TAGGED CAPABILITY TRAITS
//==============================================================================

// 8.1    Traits
//------------------------------------------------------------------------------
// 8.1.1
// has_mongo_document_crud
//   trait: whether T inserts, finds, updates and deletes documents.
template<typename T>
struct has_mongo_document_crud
    : djinterp::conjunction<is_detected<mongo_insert_one_t, clean_t<T>>,
                            is_detected<mongo_find_one_t, clean_t<T>>,
                            is_detected<mongo_update_one_t, clean_t<T>>,
                            is_detected<mongo_delete_one_t, clean_t<T>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename T>
    constexpr bool has_mongo_document_crud_v =
        has_mongo_document_crud<clean_t<T>>::value;
#endif  // D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES

// 8.1.2
// has_mongo_collections
//   trait: whether T makes, drops, finds and lists collections.
template<typename T>
struct has_mongo_collections
    : djinterp::conjunction<is_detected<mongo_create_collection_t, clean_t<T>>,
                            is_detected<mongo_drop_collection_t, clean_t<T>>,
                            is_detected<mongo_has_collection_t, clean_t<T>>,
                            is_detected<mongo_list_collections_t, clean_t<T>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename T>
    constexpr bool has_mongo_collections_v =
        has_mongo_collections<clean_t<T>>::value;
#endif  // D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES

// 8.1.3
// has_mongo_change_streams
//   trait: whether T watches a collection and a database.
template<typename T>
struct has_mongo_change_streams
    : djinterp::conjunction<is_detected<mongo_watch_collection_t, clean_t<T>>,
                            is_detected<mongo_watch_database_t, clean_t<T>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename T>
    constexpr bool has_mongo_change_streams_v =
        has_mongo_change_streams<clean_t<T>>::value;
#endif  // D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES

// 8.1.4
// has_mongo_gridfs
//   trait: whether T uploads and downloads GridFS files.
template<typename T>
struct has_mongo_gridfs
    : djinterp::conjunction<is_detected<mongo_gridfs_upload_t, clean_t<T>>,
                            is_detected<mongo_gridfs_download_t, clean_t<T>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename T>
    constexpr bool has_mongo_gridfs_v = has_mongo_gridfs<clean_t<T>>::value;
#endif  // D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES

// 8.1.5
// has_mongo_transactions
//   trait: whether T begins, commits and rolls back transactions.
template<typename T>
struct has_mongo_transactions
    : djinterp::conjunction<is_detected<mongo_begin_transaction_t, clean_t<T>>,
                            is_detected<mongo_commit_t, clean_t<T>>,
                            is_detected<mongo_rollback_t, clean_t<T>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename T>
    constexpr bool has_mongo_transactions_v =
        has_mongo_transactions<clean_t<T>>::value;
#endif  // D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES

// 8.1.6
// has_mongo_indexes
//   trait: whether T builds and lists indexes.
template<typename T>
struct has_mongo_indexes
    : djinterp::conjunction<is_detected<mongo_create_index_t, clean_t<T>>,
                            is_detected<mongo_list_indexes_t, clean_t<T>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename T>
    constexpr bool has_mongo_indexes_v = has_mongo_indexes<clean_t<T>>::value;
#endif  // D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES

// 8.1.7
// is_mongo_connection
//   trait: whether T is a MongoDB connection: it connects and disconnects, has
// document CRUD and collections, and aggregates.
template<typename T>
struct is_mongo_connection
    : djinterp::conjunction<has_connect<clean_t<T>>,
                            has_disconnect<clean_t<T>>,
                            has_mongo_document_crud<clean_t<T>>,
                            has_mongo_collections<clean_t<T>>,
                            is_detected<mongo_aggregate_t, clean_t<T>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename T>
    constexpr bool is_mongo_connection_v =
        is_mongo_connection<clean_t<T>>::value;
#endif  // D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES


//==============================================================================
// 9.  TAGLESS CAPABILITY TRAITS
//==============================================================================

// 9.1    Individual capabilities
//------------------------------------------------------------------------------
// mongo_can_insert, ... - whether T has the member each detector names
template<typename T, typename = void>
constexpr bool mongo_can_insert = false;

template<typename T>
constexpr bool mongo_can_insert<T,
                          std::void_t<mongo_insert_one_t<T>>> = true;

template<typename T, typename = void>
constexpr bool mongo_can_find = false;

template<typename T>
constexpr bool mongo_can_find<T,
                          std::void_t<mongo_find_t<T>>> = true;

template<typename T, typename = void>
constexpr bool mongo_can_aggregate = false;

template<typename T>
constexpr bool mongo_can_aggregate<T,
                          std::void_t<mongo_aggregate_t<T>>> = true;

template<typename T, typename = void>
constexpr bool mongo_can_watch = false;

template<typename T>
constexpr bool mongo_can_watch<T,
                          std::void_t<mongo_watch_collection_t<T>>> = true;

template<typename T, typename = void>
constexpr bool mongo_can_bulk_write = false;

template<typename T>
constexpr bool mongo_can_bulk_write<T,
                          std::void_t<mongo_bulk_write_t<T>>> = true;

template<typename T, typename = void>
constexpr bool mongo_can_gridfs = false;

template<typename T>
constexpr bool mongo_can_gridfs<T,
                          std::void_t<mongo_gridfs_upload_t<T>>> = true;

template<typename T, typename = void>
constexpr bool mongo_can_transact = false;

template<typename T>
constexpr bool mongo_can_transact<T,
                          std::void_t<mongo_begin_transaction_t<T>>> = true;

template<typename T, typename = void>
constexpr bool mongo_can_create_collection = false;

template<typename T>
constexpr bool mongo_can_create_collection<T,
                          std::void_t<mongo_create_collection_t<T>>> = true;

// 9.2    Compound capabilities
//------------------------------------------------------------------------------
// mongo_does_document_crud, ... - whether T has every member of a group
template<typename T, typename = void>
constexpr bool mongo_does_document_crud = false;

template<typename T>
constexpr bool mongo_does_document_crud<T,
                          std::void_t<mongo_insert_one_t<T>,
                                      mongo_find_one_t<T>,
                                      mongo_update_one_t<T>,
                                      mongo_delete_one_t<T>>> = true;

template<typename T, typename = void>
constexpr bool mongo_does_change_streams = false;

template<typename T>
constexpr bool mongo_does_change_streams<T,
                          std::void_t<mongo_watch_collection_t<T>,
                                      mongo_watch_database_t<T>>> = true;

template<typename T, typename = void>
constexpr bool mongo_does_transactions = false;

template<typename T>
constexpr bool mongo_does_transactions<T,
                          std::void_t<mongo_begin_transaction_t<T>,
                                      mongo_commit_t<T>,
                                      mongo_rollback_t<T>>> = true;

// mongo_is_full_connection - whether T connects, disconnects, has document
// CRUD, aggregates and makes collections
template<typename T>
constexpr bool mongo_is_full_connection =
    ( (can_connect<clean_t<T>>)               &&
      (can_disconnect<clean_t<T>>)            &&
      (mongo_does_document_crud<clean_t<T>>)  &&
      (mongo_can_aggregate<clean_t<T>>)       &&
      (mongo_can_create_collection<clean_t<T>>) );


//==============================================================================
// 10. SFINAE HELPERS
//==============================================================================

// 10.1   enable_if helpers
//------------------------------------------------------------------------------
// enable_if_mongo_connection, ... - void where T has what the trait of the
// name says, and no type otherwise
template<typename T>
using enable_if_mongo_connection =
    typename std::enable_if<is_mongo_connection<clean_t<T>>::value>::type;

template<typename T>
using enable_if_has_mongo_transactions =
    typename std::enable_if<has_mongo_transactions<clean_t<T>>::value>::type;

template<typename T>
using enable_if_has_mongo_change_streams =
    typename std::enable_if<
        has_mongo_change_streams<clean_t<T>>::value>::type;

template<typename T>
using enable_if_has_mongo_gridfs =
    typename std::enable_if<has_mongo_gridfs<clean_t<T>>::value>::type;


//==============================================================================
// 11. C++20 CONCEPTS
//==============================================================================
// Each concept forwards to a trait or a tagless capability above. They live
// in db::mongodb::concepts, where a concept may take the name of the class it
// constrains; each former name in db::mongodb forwards to its concept for one
// release (2026.10.28, as PostgreSQL's did on 2026.10.21). They exist where
// the compiler has concepts; the traits serve at C++17 without them.

#if D_ENV_CPP_FEATURE_LANG_CONCEPTS

namespace concepts
{

// 11.1   Connection concepts
//------------------------------------------------------------------------------
// DMongoConnection
//   concept: constrains types implementing the MongoDB connection interface.
template<typename Type>
concept mongo_connection =
    is_mongo_connection<clean_t<Type>>::value;

// mongodb_connection
//   concept: constrains DMongoConnection, by the layer's name for the vendor.
template<typename Type>
concept mongodb_connection =
    mongo_connection<Type>;

// non_mongo_connection
//   concept: constrains types that do not implement the MongoDB connection
// interface.
template<typename Type>
concept non_mongo_connection =
    !mongo_connection<Type>;

// mongo_document_connection
//   concept: constrains MongoDB connections with document CRUD.
template<typename Type>
concept mongo_document_connection =
    has_mongo_document_crud<clean_t<Type>>::value;

// mongo_collection_connection
//   concept: constrains MongoDB connections that manage collections.
template<typename Type>
concept mongo_collection_connection =
    has_mongo_collections<clean_t<Type>>::value;

// mongo_aggregation_connection
//   concept: constrains MongoDB connections that aggregate.
template<typename Type>
concept mongo_aggregation_connection =
    is_detected<mongo_aggregate_t, clean_t<Type>>::value;

// mongo_change_stream_connection
//   concept: constrains MongoDB connections that watch changes.
template<typename Type>
concept mongo_change_stream_connection =
    has_mongo_change_streams<clean_t<Type>>::value;

// mongo_gridfs_connection
//   concept: constrains MongoDB connections with GridFS.
template<typename Type>
concept mongo_gridfs_connection =
    has_mongo_gridfs<clean_t<Type>>::value;

// mongo_transaction_connection
//   concept: constrains MongoDB connections with transactions.
template<typename Type>
concept mongo_transaction_connection =
    has_mongo_transactions<clean_t<Type>>::value;

// mongo_index_connection
//   concept: constrains MongoDB connections that manage indexes.
template<typename Type>
concept mongo_index_connection =
    has_mongo_indexes<clean_t<Type>>::value;

// 11.2   Capability concepts
//------------------------------------------------------------------------------
// mongo_insert_connection
//   concept: constrains types exposing insert_one().
template<typename Type>
concept mongo_insert_connection =
    is_detected<mongo_insert_one_t, clean_t<Type>>::value;

// mongo_find_one_connection
//   concept: constrains types exposing find_one().
template<typename Type>
concept mongo_find_one_connection =
    is_detected<mongo_find_one_t, clean_t<Type>>::value;

// mongo_update_one_connection
//   concept: constrains types exposing update_one().
template<typename Type>
concept mongo_update_one_connection =
    is_detected<mongo_update_one_t, clean_t<Type>>::value;

// mongo_delete_one_connection
//   concept: constrains types exposing delete_one().
template<typename Type>
concept mongo_delete_one_connection =
    is_detected<mongo_delete_one_t, clean_t<Type>>::value;

// mongo_replace_one_connection
//   concept: constrains types exposing replace_one().
template<typename Type>
concept mongo_replace_one_connection =
    is_detected<mongo_replace_one_t, clean_t<Type>>::value;

// mongo_create_collection_connection
//   concept: constrains types exposing create_collection().
template<typename Type>
concept mongo_create_collection_connection =
    is_detected<mongo_create_collection_t, clean_t<Type>>::value;

// mongo_drop_collection_connection
//   concept: constrains types exposing drop_collection().
template<typename Type>
concept mongo_drop_collection_connection =
    is_detected<mongo_drop_collection_t, clean_t<Type>>::value;

// mongo_collection_query_connection
//   concept: constrains types exposing has_collection().
template<typename Type>
concept mongo_collection_query_connection =
    is_detected<mongo_has_collection_t, clean_t<Type>>::value;

// mongo_collection_list_connection
//   concept: constrains types exposing list_collections().
template<typename Type>
concept mongo_collection_list_connection =
    is_detected<mongo_list_collections_t, clean_t<Type>>::value;

// mongo_watch_collection_connection
//   concept: constrains types exposing watch_collection().
template<typename Type>
concept mongo_watch_collection_connection =
    is_detected<mongo_watch_collection_t, clean_t<Type>>::value;

// mongo_watch_database_connection
//   concept: constrains types exposing watch_database().
template<typename Type>
concept mongo_watch_database_connection =
    is_detected<mongo_watch_database_t, clean_t<Type>>::value;

// mongo_cursor_connection
//   concept: constrains types exposing find_cursor().
template<typename Type>
concept mongo_cursor_connection =
    is_detected<mongo_find_cursor_t, clean_t<Type>>::value;

// mongo_bulk_write_connection
//   concept: constrains types exposing bulk_write().
template<typename Type>
concept mongo_bulk_write_connection =
    is_detected<mongo_bulk_write_t, clean_t<Type>>::value;

// mongo_gridfs_upload_connection
//   concept: constrains types exposing gridfs_upload().
template<typename Type>
concept mongo_gridfs_upload_connection =
    is_detected<mongo_gridfs_upload_t, clean_t<Type>>::value;

// mongo_gridfs_download_connection
//   concept: constrains types exposing gridfs_download().
template<typename Type>
concept mongo_gridfs_download_connection =
    is_detected<mongo_gridfs_download_t, clean_t<Type>>::value;

// mongo_create_index_connection
//   concept: constrains types exposing create_index().
template<typename Type>
concept mongo_create_index_connection =
    is_detected<mongo_create_index_t, clean_t<Type>>::value;

// mongo_list_indexes_connection
//   concept: constrains types exposing list_indexes().
template<typename Type>
concept mongo_list_indexes_connection =
    is_detected<mongo_list_indexes_t, clean_t<Type>>::value;

// mongo_begin_transaction_connection
//   concept: constrains types exposing begin_transaction().
template<typename Type>
concept mongo_begin_transaction_connection =
    is_detected<mongo_begin_transaction_t, clean_t<Type>>::value;

// mongo_commit_connection
//   concept: constrains types exposing commit().
template<typename Type>
concept mongo_commit_connection =
    is_detected<mongo_commit_t, clean_t<Type>>::value;

// mongo_rollback_connection
//   concept: constrains types exposing rollback().
template<typename Type>
concept mongo_rollback_connection =
    is_detected<mongo_rollback_t, clean_t<Type>>::value;

// mongo_read_concern_connection
//   concept: constrains types exposing set_read_concern().
template<typename Type>
concept mongo_read_concern_connection =
    is_detected<mongo_set_read_concern_t, clean_t<Type>>::value;

// mongo_write_concern_connection
//   concept: constrains types exposing set_write_concern().
template<typename Type>
concept mongo_write_concern_connection =
    is_detected<mongo_set_write_concern_t, clean_t<Type>>::value;

// mongo_find_connection
//   concept: constrains types exposing find().
template<typename Type>
concept mongo_find_connection =
    is_detected<mongo_find_t, clean_t<Type>>::value;

// mongo_count_documents_connection
//   concept: constrains types exposing count_documents().
template<typename Type>
concept mongo_count_documents_connection =
    is_detected<mongo_count_documents_t, clean_t<Type>>::value;

// 11.3   Tagless capability concepts
//------------------------------------------------------------------------------
// mongo_insertable_connection
//   concept: constrains types for which mongo_can_insert holds.
template<typename Type>
concept mongo_insertable_connection =
    mongo_can_insert<clean_t<Type>>;

// mongo_findable_connection
//   concept: constrains types for which mongo_can_find holds.
template<typename Type>
concept mongo_findable_connection =
    mongo_can_find<clean_t<Type>>;

// mongo_aggregating_connection
//   concept: constrains types for which mongo_can_aggregate holds.
template<typename Type>
concept mongo_aggregating_connection =
    mongo_can_aggregate<clean_t<Type>>;

// mongo_watchable_connection
//   concept: constrains types for which mongo_can_watch holds.
template<typename Type>
concept mongo_watchable_connection =
    mongo_can_watch<clean_t<Type>>;

// mongo_bulk_writable_connection
//   concept: constrains types for which mongo_can_bulk_write holds.
template<typename Type>
concept mongo_bulk_writable_connection =
    mongo_can_bulk_write<clean_t<Type>>;

// mongo_gridfs_capable_connection
//   concept: constrains types for which mongo_can_gridfs holds.
template<typename Type>
concept mongo_gridfs_capable_connection =
    mongo_can_gridfs<clean_t<Type>>;

// mongo_transactable_connection
//   concept: constrains types for which mongo_can_transact holds.
template<typename Type>
concept mongo_transactable_connection =
    mongo_can_transact<clean_t<Type>>;

// mongo_collection_creating_connection
//   concept: constrains types for which mongo_can_create_collection holds.
template<typename Type>
concept mongo_collection_creating_connection =
    mongo_can_create_collection<clean_t<Type>>;

// mongo_crud_connection
//   concept: constrains types for which mongo_does_document_crud holds.
template<typename Type>
concept mongo_crud_connection =
    mongo_does_document_crud<clean_t<Type>>;

// mongo_streaming_connection
//   concept: constrains types for which mongo_does_change_streams holds.
template<typename Type>
concept mongo_streaming_connection =
    mongo_does_change_streams<clean_t<Type>>;

// mongo_transactional_connection
//   concept: constrains types for which mongo_does_transactions holds.
template<typename Type>
concept mongo_transactional_connection =
    mongo_does_transactions<clean_t<Type>>;

// mongo_full_connection
//   concept: constrains types for which mongo_is_full_connection holds.
template<typename Type>
concept mongo_full_connection =
    mongo_is_full_connection<clean_t<Type>>;

}  // namespace concepts

// 11.4   Former names
//------------------------------------------------------------------------------
// Mongo_connection
//   concept: concepts::mongo_connection, by its former name, for one release.
template<typename Type>
concept Mongo_connection =
    concepts::mongo_connection<Type>;

// non_mongo_connection
//   concept: concepts::non_mongo_connection, by its former name, for one
// release.
template<typename Type>
concept non_mongo_connection =
    concepts::non_mongo_connection<Type>;

// mongo_document_connection
//   concept: concepts::mongo_document_connection, by its former name, for one
// release.
template<typename Type>
concept mongo_document_connection =
    concepts::mongo_document_connection<Type>;

// mongo_collection_connection
//   concept: concepts::mongo_collection_connection, by its former name, for one
// release.
template<typename Type>
concept mongo_collection_connection =
    concepts::mongo_collection_connection<Type>;

// mongo_aggregation_connection
//   concept: concepts::mongo_aggregation_connection, by its former name, for
// one release.
template<typename Type>
concept mongo_aggregation_connection =
    concepts::mongo_aggregation_connection<Type>;

// mongo_change_stream_connection
//   concept: concepts::mongo_change_stream_connection, by its former name, for
// one release.
template<typename Type>
concept mongo_change_stream_connection =
    concepts::mongo_change_stream_connection<Type>;

// mongo_gridfs_connection
//   concept: concepts::mongo_gridfs_connection, by its former name, for one
// release.
template<typename Type>
concept mongo_gridfs_connection =
    concepts::mongo_gridfs_connection<Type>;

// mongo_transaction_connection
//   concept: concepts::mongo_transaction_connection, by its former name, for
// one release.
template<typename Type>
concept mongo_transaction_connection =
    concepts::mongo_transaction_connection<Type>;

// mongo_index_connection
//   concept: concepts::mongo_index_connection, by its former name, for one
// release.
template<typename Type>
concept mongo_index_connection =
    concepts::mongo_index_connection<Type>;

// mongo_insert_connection
//   concept: concepts::mongo_insert_connection, by its former name, for one
// release.
template<typename Type>
concept mongo_insert_connection =
    concepts::mongo_insert_connection<Type>;

// mongo_find_one_connection
//   concept: concepts::mongo_find_one_connection, by its former name, for one
// release.
template<typename Type>
concept mongo_find_one_connection =
    concepts::mongo_find_one_connection<Type>;

// mongo_update_one_connection
//   concept: concepts::mongo_update_one_connection, by its former name, for one
// release.
template<typename Type>
concept mongo_update_one_connection =
    concepts::mongo_update_one_connection<Type>;

// mongo_delete_one_connection
//   concept: concepts::mongo_delete_one_connection, by its former name, for one
// release.
template<typename Type>
concept mongo_delete_one_connection =
    concepts::mongo_delete_one_connection<Type>;

// mongo_replace_one_connection
//   concept: concepts::mongo_replace_one_connection, by its former name, for
// one release.
template<typename Type>
concept mongo_replace_one_connection =
    concepts::mongo_replace_one_connection<Type>;

// mongo_create_collection_connection
//   concept: concepts::mongo_create_collection_connection, by its former name,
// for one release.
template<typename Type>
concept mongo_create_collection_connection =
    concepts::mongo_create_collection_connection<Type>;

// mongo_drop_collection_connection
//   concept: concepts::mongo_drop_collection_connection, by its former name,
// for one release.
template<typename Type>
concept mongo_drop_collection_connection =
    concepts::mongo_drop_collection_connection<Type>;

// mongo_collection_query_connection
//   concept: concepts::mongo_collection_query_connection, by its former name,
// for one release.
template<typename Type>
concept mongo_collection_query_connection =
    concepts::mongo_collection_query_connection<Type>;

// mongo_collection_list_connection
//   concept: concepts::mongo_collection_list_connection, by its former name,
// for one release.
template<typename Type>
concept mongo_collection_list_connection =
    concepts::mongo_collection_list_connection<Type>;

// mongo_watch_collection_connection
//   concept: concepts::mongo_watch_collection_connection, by its former name,
// for one release.
template<typename Type>
concept mongo_watch_collection_connection =
    concepts::mongo_watch_collection_connection<Type>;

// mongo_watch_database_connection
//   concept: concepts::mongo_watch_database_connection, by its former name, for
// one release.
template<typename Type>
concept mongo_watch_database_connection =
    concepts::mongo_watch_database_connection<Type>;

// mongo_bulk_write_connection
//   concept: concepts::mongo_bulk_write_connection, by its former name, for one
// release.
template<typename Type>
concept mongo_bulk_write_connection =
    concepts::mongo_bulk_write_connection<Type>;

// mongo_gridfs_upload_connection
//   concept: concepts::mongo_gridfs_upload_connection, by its former name, for
// one release.
template<typename Type>
concept mongo_gridfs_upload_connection =
    concepts::mongo_gridfs_upload_connection<Type>;

// mongo_gridfs_download_connection
//   concept: concepts::mongo_gridfs_download_connection, by its former name,
// for one release.
template<typename Type>
concept mongo_gridfs_download_connection =
    concepts::mongo_gridfs_download_connection<Type>;

// mongo_create_index_connection
//   concept: concepts::mongo_create_index_connection, by its former name, for
// one release.
template<typename Type>
concept mongo_create_index_connection =
    concepts::mongo_create_index_connection<Type>;

// mongo_list_indexes_connection
//   concept: concepts::mongo_list_indexes_connection, by its former name, for
// one release.
template<typename Type>
concept mongo_list_indexes_connection =
    concepts::mongo_list_indexes_connection<Type>;

// mongo_read_concern_connection
//   concept: concepts::mongo_read_concern_connection, by its former name, for
// one release.
template<typename Type>
concept mongo_read_concern_connection =
    concepts::mongo_read_concern_connection<Type>;

// mongo_write_concern_connection
//   concept: concepts::mongo_write_concern_connection, by its former name, for
// one release.
template<typename Type>
concept mongo_write_concern_connection =
    concepts::mongo_write_concern_connection<Type>;

// mongo_find_connection
//   concept: concepts::mongo_find_connection, by its former name, for one
// release.
template<typename Type>
concept mongo_find_connection =
    concepts::mongo_find_connection<Type>;

// mongo_count_documents_connection
//   concept: concepts::mongo_count_documents_connection, by its former name,
// for one release.
template<typename Type>
concept mongo_count_documents_connection =
    concepts::mongo_count_documents_connection<Type>;

// mongo_start_transaction_connection
//   concept: concepts::mongo_begin_transaction_connection, by its former name
// before the renames of 3.2, for one release.
template<typename Type>
concept mongo_start_transaction_connection =
    concepts::mongo_begin_transaction_connection<Type>;

// mongo_commit_transaction_connection
//   concept: concepts::mongo_commit_connection, by its former name before the
// renames of 3.2, for one release.
template<typename Type>
concept mongo_commit_transaction_connection =
    concepts::mongo_commit_connection<Type>;

// mongo_abort_transaction_connection
//   concept: concepts::mongo_rollback_connection, by its former name before the
// renames of 3.2, for one release.
template<typename Type>
concept mongo_abort_transaction_connection =
    concepts::mongo_rollback_connection<Type>;

// mongo_insertable_connection
//   concept: concepts::mongo_insertable_connection, by its former name, for one
// release.
template<typename Type>
concept mongo_insertable_connection =
    concepts::mongo_insertable_connection<Type>;

// mongo_findable_connection
//   concept: concepts::mongo_findable_connection, by its former name, for one
// release.
template<typename Type>
concept mongo_findable_connection =
    concepts::mongo_findable_connection<Type>;

// mongo_aggregating_connection
//   concept: concepts::mongo_aggregating_connection, by its former name, for
// one release.
template<typename Type>
concept mongo_aggregating_connection =
    concepts::mongo_aggregating_connection<Type>;

// mongo_watchable_connection
//   concept: concepts::mongo_watchable_connection, by its former name, for one
// release.
template<typename Type>
concept mongo_watchable_connection =
    concepts::mongo_watchable_connection<Type>;

// mongo_bulk_writable_connection
//   concept: concepts::mongo_bulk_writable_connection, by its former name, for
// one release.
template<typename Type>
concept mongo_bulk_writable_connection =
    concepts::mongo_bulk_writable_connection<Type>;

// mongo_gridfs_capable_connection
//   concept: concepts::mongo_gridfs_capable_connection, by its former name, for
// one release.
template<typename Type>
concept mongo_gridfs_capable_connection =
    concepts::mongo_gridfs_capable_connection<Type>;

// mongo_transactable_connection
//   concept: concepts::mongo_transactable_connection, by its former name, for
// one release.
template<typename Type>
concept mongo_transactable_connection =
    concepts::mongo_transactable_connection<Type>;

// mongo_collection_creating_connection
//   concept: concepts::mongo_collection_creating_connection, by its former
// name, for one release.
template<typename Type>
concept mongo_collection_creating_connection =
    concepts::mongo_collection_creating_connection<Type>;

// mongo_crud_connection
//   concept: concepts::mongo_crud_connection, by its former name, for one
// release.
template<typename Type>
concept mongo_crud_connection =
    concepts::mongo_crud_connection<Type>;

// mongo_streaming_connection
//   concept: concepts::mongo_streaming_connection, by its former name, for one
// release.
template<typename Type>
concept mongo_streaming_connection =
    concepts::mongo_streaming_connection<Type>;

// mongo_transactional_connection
//   concept: concepts::mongo_transactional_connection, by its former name, for
// one release.
template<typename Type>
concept mongo_transactional_connection =
    concepts::mongo_transactional_connection<Type>;

// mongo_full_connection
//   concept: concepts::mongo_full_connection, by its former name, for one
// release.
template<typename Type>
concept mongo_full_connection =
    concepts::mongo_full_connection<Type>;

#endif  // D_ENV_CPP_FEATURE_LANG_CONCEPTS

NS_END  // mongodb
NS_END  // db
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_DB_MONGODB_HPP
