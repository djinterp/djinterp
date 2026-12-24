/*******************************************************************************
* djinterp [db]                                                     dynamodb.hpp
*
* djinterp DynamoDB connection module:
*   This header provides the Amazon DynamoDB-specific connection
* implementation and associated data type infrastructure for the djinterp
* database module, including:
*   - DynamoDB attribute type enumeration (S, N, B, BOOL, NULL, M, L,
*     SS, NS, BS)
*   - attribute-type-to-field_type mapping (one rung above the wire
*     descriptor)
*   - compile-time type and feature availability via D_ENV_DYNAMODB_*
*     macros covering attribute types, transactions, PartiQL, streams,
*     global tables, on-demand capacity, PITR, DAX, and encryption
*   - DynamoDB-specific connection configuration (AWS region, endpoint
*     override, credential profile, DAX cluster endpoint, default read
*     consistency, retry policy, capacity mode)
*   - the concrete DDynamodbConnection CRTP leaf class with item
*     operations, batch operations, query/scan, transactions, PartiQL,
*     conditional writes, table management, secondary indexes, Streams,
*     TTL management, backup / PITR, diagnostics, global tables, and
*     resource tagging
*   - feature-gated method declarations for transactions, PartiQL,
*     Streams, and global tables
*
*   DynamoDB is a managed key-value / document store, not a relational
* database. There is no SQL dialect (PartiQL aside), no server-side
* joins, and no INFORMATION_SCHEMA. Every operation is a request against
* the control plane (table administration) or data plane (item access)
* over a fleet of tables holding schemaless items keyed by a partition
* key plus an optional sort key. The connection surface mirrors the
* AWS SDK for C++ client (Aws::DynamoDB::DynamoDBClient) rather than any
* SQL connection idiom.
*
*   LAYER DIAGRAM:
*     DDynamodbConnection (this file)
*       -> DDatabaseConnection<DDynamodbConnection, DDatabaseType::dynamodb>
*         -> DConnectionTemplate<DDynamodbConnection,
*                                DDatabaseType::dynamodb>
*           -> DConnection<DDynamodbConnection>
*
*   NOTE: DDatabaseType::dynamodb must be present in the DDatabaseType
* enumeration in database.hpp (e.g. dynamodb = 0x0F). The corresponding
* db_traits<DDatabaseType::dynamodb> specialization supplies the default
* endpoint/port metadata.
*
*   PORTABILITY:
*   This header requires C++17 or later. It does not include the AWS SDK
* headers; the concrete _impl method definitions in dynamodb.cpp include
* <aws/dynamodb/DynamoDBClient.h> and related headers.
*
*   DETECTION:
*   Also carries this database's capability-detection traits and C++20 concepts
* (trailing sections), folded in from dynamodb_traits.hpp and the matching
* *_concepts.hpp; detection now lives with the connection. Concepts gated on
* concept support.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/db/cpp/dynamodb/dynamodb.hpp"
*     using namespace djinterp::db;
*     DFieldType t = dynamodb::dynamodb_attribute_type_to_field_type(
*         dynamodb::DDynamodbAttributeType::number);
*     static_assert(!dynamodb::is_dynamodb_connection<int>::value, "");
*
*   Out of the stable set: a preview. DDynamodbConnection and its configuration
* are declared, and no source defines the connection's operations yet, so a
* program that calls one compiles and does not link; a program uses the type
* mapping, the traits and the C++20 concepts. The connection's interface may
* change before its operations have code.
*
* OPTIONS
* -------
*   DDynamodbConnectConfig, which a connection will take: the region, an
* endpoint override, a DAX endpoint, the profile and session token, the read
* consistency, the capacity mode, retries, the request timeout and tags.
*
* CONFIGURATION
* -------------
*   C++17. Its capabilities read env_dynamodb.h, whose detection a program asks
* for with D_CFG_ENV_USING_DYNAMODB and D_CFG_ENV_DYNAMODB_TARGET
* (cfg_env_dynamodb.h); the sections it gates are left out without it.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/modules/db/cpp/dynamodb/dynamodb.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.28
*                                                            revised: 2026.12.29
*******************************************************************************/

#ifndef DJINTERP_DB_DYNAMODB_HPP
#define DJINTERP_DB_DYNAMODB_HPP 1

// djinterp
#include "../../../../env/env.h"  // D_ENV_LANG_IS_CPP17_OR_HIGHER: the floor

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <chrono>    // std::chrono::milliseconds
#include <map>       // std::map
#include <memory>    // std::unique_ptr
#include <optional>  // std::optional
#include <string>    // std::string
#include <vector>    // std::vector
// djinterp
#include "../../../../cpp/djinterp.hpp"           // framework root
#include "../db_common.hpp"                       // NS_DYNAMODB
#include "../../../../cpp/meta/type_utility.hpp"  // clean_t, DSelf
#include "../../env/dynamodb/env_dynamodb.h"      // D_ENV_DYNAMODB_*
#include "../database_connection.hpp"             // DDatabaseConnection,
                                                  // DConnectionConfig,
                                                  // DDatabaseType
// re_std
#include "../../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint16_t,
                                                          // uint32_t, uint8_t


NS_DJINTERP
NS_DB
NS_DYNAMODB


//==============================================================================
// 1.  DYNAMODB ATTRIBUTE TYPE ENUMERATION
//==============================================================================
// DynamoDB describes every attribute value with a single-letter type
// descriptor on the wire. Unlike SQL OIDs these are not numeric identifiers;
// the values below are djinterp-local enumerators mapping onto those
// descriptors. The concrete connection's marshalling code in dynamodb.cpp
// translates between this enum and the AWS SDK's AttributeValue type.

// DDynamodbAttributeType
//   enumeration: DynamoDB attribute value descriptors.
enum class DDynamodbAttributeType : re_std::uint16_t
{
    // -----------------------------------------------------------------
    // none / missing
    // -----------------------------------------------------------------
    none        = 0x00,

    // -----------------------------------------------------------------
    // scalar types
    // -----------------------------------------------------------------
    string      = 0x01,     // "S"    — UTF-8 string
    number      = 0x02,     // "N"    — number (sent as a string)
    binary      = 0x03,     // "B"    — binary blob
    boolean     = 0x04,     // "BOOL" — boolean
    null_value  = 0x05,     // "NULL" — explicit null

    // -----------------------------------------------------------------
    // document types
    // -----------------------------------------------------------------
    map         = 0x10,     // "M"    — nested attribute map
    list        = 0x11,     // "L"    — ordered list of values

    // -----------------------------------------------------------------
    // set types
    // -----------------------------------------------------------------
    string_set  = 0x20,     // "SS"   — set of strings
    number_set  = 0x21,     // "NS"   — set of numbers
    binary_set  = 0x22,     // "BS"   — set of binary blobs

    // -----------------------------------------------------------------
    // sentinel: not a recognised descriptor
    // -----------------------------------------------------------------
    unknown     = 0xFF
};


//==============================================================================
// 2.  ATTRIBUTE-TYPE-TO-FIELD_TYPE MAPPING
//==============================================================================

// dynamodb_attribute_type_to_field_type
//   function: maps a DynamoDB attribute type to the generic djinterp
// DFieldType. Aggregate types (map, list, sets) have no single field-
// level mapping and resolve to DFieldType::custom.
inline
DFieldType dynamodb_attribute_type_to_field_type(
    DDynamodbAttributeType _type
) noexcept
{
    switch (_type)
    {
        case DDynamodbAttributeType::none:
        case DDynamodbAttributeType::null_value:
            return DFieldType::null;

        case DDynamodbAttributeType::string:
            return DFieldType::string;

        case DDynamodbAttributeType::number:
            // DynamoDB numbers carry up to 38 digits of precision and
            // are transmitted as strings; expose as decimal so callers
            // do not silently lose precision to a binary double.
            return DFieldType::decimal;

        case DDynamodbAttributeType::binary:
        case DDynamodbAttributeType::binary_set:
            return DFieldType::binary;

        case DDynamodbAttributeType::boolean:
            return DFieldType::boolean;

        case DDynamodbAttributeType::map:
            // maps are JSON-like documents.
            return DFieldType::json;

        case DDynamodbAttributeType::list:
        case DDynamodbAttributeType::string_set:
        case DDynamodbAttributeType::number_set:
            return DFieldType::array;

        case DDynamodbAttributeType::unknown:
        default:
            return DFieldType::custom;
    }
}

// dynamodb_attribute_type_from_descriptor
//   function: maps the wire descriptor ("S", "N", "B", "BOOL",
// "NULL", "M", "L", "SS", "NS", "BS") to DDynamodbAttributeType.
inline
DDynamodbAttributeType dynamodb_attribute_type_from_descriptor(
    const std::string& _descriptor
) noexcept
{
    if (_descriptor == "S")
    {
        return DDynamodbAttributeType::string;
    }

    if (_descriptor == "N")
    {
        return DDynamodbAttributeType::number;
    }

    if (_descriptor == "B")
    {
        return DDynamodbAttributeType::binary;
    }

    if (_descriptor == "BOOL")
    {
        return DDynamodbAttributeType::boolean;
    }

    if (_descriptor == "NULL")
    {
        return DDynamodbAttributeType::null_value;
    }

    if (_descriptor == "M")
    {
        return DDynamodbAttributeType::map;
    }

    if (_descriptor == "L")
    {
        return DDynamodbAttributeType::list;
    }

    if (_descriptor == "SS")
    {
        return DDynamodbAttributeType::string_set;
    }

    if (_descriptor == "NS")
    {
        return DDynamodbAttributeType::number_set;
    }

    if (_descriptor == "BS")
    {
        return DDynamodbAttributeType::binary_set;
    }

    return DDynamodbAttributeType::unknown;
}

// field_type_to_dynamodb_descriptor
//   function: returns the closest DynamoDB attribute descriptor for a
// given DFieldType. Used by the table layer when laying out item
// attributes.
inline
const char* field_type_to_dynamodb_descriptor(
    DFieldType _type
) noexcept
{
    switch (_type)
    {
        case DFieldType::null:           return "NULL";
        case DFieldType::boolean:        return "BOOL";
        case DFieldType::integer:        return "N";
        case DFieldType::big_integer:    return "N";
        case DFieldType::floating_point: return "N";
        case DFieldType::decimal:        return "N";
        case DFieldType::string:         return "S";
        case DFieldType::binary:         return "B";
        case DFieldType::date:           return "S";
        case DFieldType::time:           return "S";
        case DFieldType::datetime:       return "S";
        case DFieldType::timestamp:      return "N";
        case DFieldType::json:           return "M";
        case DFieldType::xml:            return "S";
        case DFieldType::uuid:           return "S";
        case DFieldType::array:          return "L";
        case DFieldType::custom:
        default:                         return "S";
    }
}


//==============================================================================
// 3.  FEATURE SUPPORT (compile-time, version-gated)
//==============================================================================

// dynamodb_type_support
//   struct: compile-time attribute type availability flags gated by
// D_ENV_DYNAMODB_* macros. The scalar/document/set descriptors have
// been stable since the 2012-08-10 API version, so they are reported
// available whenever DynamoDB support is detected.
struct dynamodb_type_support
{
#if D_ENV_DYNAMODB_DETECTED

    static constexpr bool has_string        = true;
    static constexpr bool has_number        = true;
    static constexpr bool has_binary        = true;
    static constexpr bool has_boolean       = true;
    static constexpr bool has_null          = true;
    static constexpr bool has_map           = true;
    static constexpr bool has_list          = true;
    static constexpr bool has_string_set    = true;
    static constexpr bool has_number_set    = true;
    static constexpr bool has_binary_set    = true;

#else
    static constexpr bool has_string        = false;
    static constexpr bool has_number        = false;
    static constexpr bool has_binary        = false;
    static constexpr bool has_boolean       = false;
    static constexpr bool has_null          = false;
    static constexpr bool has_map           = false;
    static constexpr bool has_list          = false;
    static constexpr bool has_string_set    = false;
    static constexpr bool has_number_set    = false;
    static constexpr bool has_binary_set    = false;
#endif  // D_ENV_DYNAMODB_DETECTED
};

// dynamodb_feature_support
//   struct: compile-time service feature availability flags.
struct dynamodb_feature_support
{
#if D_ENV_DYNAMODB_DETECTED

    // core data-plane operations (always present)
    static constexpr bool has_item_ops      = true;
    static constexpr bool has_query_scan    = true;
    static constexpr bool has_batch_ops     = true;

    // conditional writes (condition expressions)
    static constexpr bool has_conditional_writes =
    #if D_ENV_DYNAMODB_HAS_CONDITIONAL_WRITES
        true;
    #else
        false;
    #endif

    // transactions (TransactWriteItems / TransactGetItems)
    static constexpr bool has_transactions =
    #if D_ENV_DYNAMODB_HAS_TRANSACTIONS
        true;
    #else
        false;
    #endif

    // PartiQL
    static constexpr bool has_partiql =
    #if D_ENV_DYNAMODB_HAS_PARTIQL
        true;
    #else
        false;
    #endif

    // DynamoDB Streams
    static constexpr bool has_streams =
    #if D_ENV_DYNAMODB_HAS_STREAMS
        true;
    #else
        false;
    #endif

    // secondary indexes (GSI / LSI)
    static constexpr bool has_global_secondary_indexes =
    #if D_ENV_DYNAMODB_HAS_GSI
        true;
    #else
        false;
    #endif

    static constexpr bool has_local_secondary_indexes =
    #if D_ENV_DYNAMODB_HAS_LSI
        true;
    #else
        false;
    #endif

    // global tables (multi-region replication)
    static constexpr bool has_global_tables =
    #if D_ENV_DYNAMODB_HAS_GLOBAL_TABLES
        true;
    #else
        false;
    #endif

    // on-demand (pay-per-request) capacity mode
    static constexpr bool has_on_demand_capacity =
    #if D_ENV_DYNAMODB_HAS_ON_DEMAND
        true;
    #else
        false;
    #endif

    // time-to-live
    static constexpr bool has_ttl =
    #if D_ENV_DYNAMODB_HAS_TTL
        true;
    #else
        false;
    #endif

    // on-demand backup
    static constexpr bool has_backup =
    #if D_ENV_DYNAMODB_HAS_BACKUP
        true;
    #else
        false;
    #endif

    // point-in-time recovery
    static constexpr bool has_pitr =
    #if D_ENV_DYNAMODB_HAS_PITR
        true;
    #else
        false;
    #endif

    // DynamoDB Accelerator (DAX) in-memory cache
    static constexpr bool has_dax =
    #if D_ENV_DYNAMODB_HAS_DAX
        true;
    #else
        false;
    #endif

    // server-side encryption at rest
    static constexpr bool has_encryption_at_rest =
    #if D_ENV_DYNAMODB_HAS_ENCRYPTION
        true;
    #else
        false;
    #endif

    // strongly consistent reads
    static constexpr bool has_strong_consistency =
    #if D_ENV_DYNAMODB_HAS_STRONG_CONSISTENCY
        true;
    #else
        false;
    #endif

    // resource tagging
    static constexpr bool has_tagging =
    #if D_ENV_DYNAMODB_HAS_TAGGING
        true;
    #else
        false;
    #endif

#else
    static constexpr bool has_item_ops                 = false;
    static constexpr bool has_query_scan               = false;
    static constexpr bool has_batch_ops                = false;
    static constexpr bool has_conditional_writes       = false;
    static constexpr bool has_transactions             = false;
    static constexpr bool has_partiql                  = false;
    static constexpr bool has_streams                  = false;
    static constexpr bool has_global_secondary_indexes = false;
    static constexpr bool has_local_secondary_indexes  = false;
    static constexpr bool has_global_tables            = false;
    static constexpr bool has_on_demand_capacity       = false;
    static constexpr bool has_ttl                      = false;
    static constexpr bool has_backup                   = false;
    static constexpr bool has_pitr                     = false;
    static constexpr bool has_dax                      = false;
    static constexpr bool has_encryption_at_rest       = false;
    static constexpr bool has_strong_consistency       = false;
    static constexpr bool has_tagging                  = false;
#endif  // D_ENV_DYNAMODB_DETECTED
};


//==============================================================================
// 4.  DYNAMODB API VERSION INFORMATION
//==============================================================================
// DynamoDB is a managed service: there is no on-premises server version to
// query. What is versioned is the service API contract (date-stamped, e.g.
// "2012-08-10") and the AWS SDK build in use. This struct exposes that
// metadata in the same shape as the other vendors' version_info structs.

// DDynamodbVersionInfo
//   struct: compile-time API / SDK version metadata.
struct DDynamodbVersionInfo
{
#if D_ENV_DYNAMODB_DETECTED
    static constexpr bool             detected    = true;
    static constexpr const char*      api_version = D_ENV_DYNAMODB_API_VERSION;
    static constexpr re_std::uint32_t sdk_id      =
        D_ENV_DYNAMODB_SDK_VERSION_ID;
    static constexpr re_std::uint16_t sdk_major   =
        D_ENV_DYNAMODB_SDK_VERSION_MAJOR;
    static constexpr re_std::uint16_t sdk_minor   =
        D_ENV_DYNAMODB_SDK_VERSION_MINOR;
    static constexpr re_std::uint16_t sdk_patch   =
        D_ENV_DYNAMODB_SDK_VERSION_PATCH;
    static constexpr const char*      sdk_string  =
        D_ENV_DYNAMODB_SDK_VERSION_STRING;
#else
    static constexpr bool          detected    = false;
    static constexpr const char*   api_version = "not detected";
    static constexpr re_std::uint32_t sdk_id      = 0;
    static constexpr re_std::uint16_t sdk_major   = 0;
    static constexpr re_std::uint16_t sdk_minor   = 0;
    static constexpr re_std::uint16_t sdk_patch   = 0;
    static constexpr const char*   sdk_string  = "not detected";
#endif

    // sdk_at_least
    //   function: returns true if the detected AWS SDK build is at
    // least (major, minor, patch).
    static constexpr
    bool sdk_at_least(
        re_std::uint16_t _major,
        re_std::uint16_t _minor,
        re_std::uint16_t _patch
    ) noexcept
    {
        return sdk_id >= (_major * 10000u + _minor * 100u + _patch);
    }
};


//==============================================================================
// 5.  DYNAMODB MODE / CONSISTENCY ENUMERATIONS
//==============================================================================

// DDynamodbCapacityMode
//   enumeration: table throughput billing mode.
enum class DDynamodbCapacityMode : re_std::uint8_t
{
    provisioned = 0,    // fixed RCU / WCU
    on_demand   = 1     // pay-per-request
};

// DDynamodbReadConsistency
//   enumeration: read consistency model for reads that support it.
enum class DDynamodbReadConsistency : re_std::uint8_t
{
    eventual = 0,       // eventually consistent (default, cheaper)
    strong   = 1        // strongly consistent
};

// DDynamodbEndpointMode
//   enumeration: which endpoint the connection targets.
enum class DDynamodbEndpointMode : re_std::uint8_t
{
    standard = 0,       // regional DynamoDB endpoint
    dax      = 1,       // DynamoDB Accelerator (DAX) cluster
    local    = 2        // DynamoDB Local (dev/test)
};

// DDynamodbReturnValues
//   enumeration: ReturnValues option controlling what a write returns.
enum class DDynamodbReturnValues : re_std::uint8_t
{
    none        = 0,    // NONE
    all_old     = 1,    // ALL_OLD
    updated_old = 2,    // UPDATED_OLD
    all_new     = 3,    // ALL_NEW
    updated_new = 4     // UPDATED_NEW
};


//==============================================================================
// 6.  DYNAMODB CONNECTION CONFIGURATION
//==============================================================================

// DDynamodbConnectConfig
//   struct: DynamoDB-specific connection configuration extending the
// generic DConnectionConfig with AWS region, endpoint override,
// credential profile, DAX endpoint, retry policy, capacity mode, and
// default read consistency.
struct DDynamodbConnectConfig
{
    DConnectionConfig           m_base;

    // AWS region (e.g. "us-east-1"). Required for the standard endpoint.
    std::string                 m_region;

    // optional explicit endpoint override (DynamoDB Local, VPC endpoint,
    // FIPS endpoint, etc.); when empty the SDK derives it from region.
    std::string                 m_endpoint_override;

    // endpoint topology
    DDynamodbEndpointMode      m_endpoint_mode;

    // DAX cluster endpoint (used when m_endpoint_mode == dax).
    std::string                 m_dax_endpoint;

    // credentials — when m_use_profile is true, m_profile_name selects a
    // named profile from the shared credentials file; otherwise the
    // base.m_username / base.m_password fields carry the access key id and
    // secret access key respectively.
    bool                        m_use_profile;
    std::string                 m_profile_name;
    std::string                 m_session_token;

    // default read consistency for reads that accept it.
    DDynamodbReadConsistency   m_default_consistency;

    // default capacity mode for tables created through this connection.
    DDynamodbCapacityMode      m_default_capacity_mode;

    // retry policy
    int                         m_max_retries;
    std::chrono::milliseconds   m_request_timeout;

    // optional tagging applied to created resources.
    std::map<std::string, std::string> m_default_tags;

    DDynamodbConnectConfig()
        : m_region("us-east-1")
        , m_endpoint_mode(DDynamodbEndpointMode::standard)
        , m_use_profile(false)
        , m_default_consistency(DDynamodbReadConsistency::eventual)
        , m_default_capacity_mode(DDynamodbCapacityMode::on_demand)
        , m_max_retries(3)
        , m_request_timeout(std::chrono::milliseconds(10000))
    {
        // DynamoDB is reached over HTTPS; host/port in the generic
        // config are informational and overridden by region/endpoint.
        m_base.m_host        = "dynamodb.us-east-1.amazonaws.com";
        m_base.m_port        = 443;
        m_base.m_enable_ssl  = true;
    }

    explicit DDynamodbConnectConfig(const DConnectionConfig& _base)
        : m_base(_base)
        , m_region("us-east-1")
        , m_endpoint_mode(DDynamodbEndpointMode::standard)
        , m_use_profile(false)
        , m_default_consistency(DDynamodbReadConsistency::eventual)
        , m_default_capacity_mode(DDynamodbCapacityMode::on_demand)
        , m_max_retries(3)
        , m_request_timeout(std::chrono::milliseconds(10000))
    {
        if (m_base.m_port == 0)
        {
            m_base.m_port = 443;
        }
    }
};


//==============================================================================
// 7.  DYNAMODB CONNECTION
//==============================================================================

// DDynamodbConnection
//   class: concrete DynamoDB connection implementation via the AWS SDK
// for C++ (or equivalent). This is the CRTP leaf class; _impl methods
// are defined in dynamodb.cpp which includes the AWS SDK headers.
//
// Usage:
//   DDynamodbConnection conn;
//   conn.connect(DDynamodbConnectConfig{...});
//   DDynamodbItem item = { {"id", value{std::string{"42"}}},
//                          {"name", value{std::string{"teer"}}} };
//   conn.put_item("users", item);
//   auto got = conn.get_item("users", {{"id", value{std::string{"42"}}}});
// DDynamodbItem
//   type: one DynamoDB item, its attributes by name - the row of the
// key-value model, as the usage above builds it.
using DDynamodbItem = DRow;

// DDynamodbKey
//   type: an item's primary key - its partition key attribute and, for a
// composite key, its sort key attribute - by name.
using DDynamodbKey = DRow;

class DDynamodbConnection
    : public DDatabaseConnection<DDynamodbConnection,
                                 DDatabaseType::dynamodb>
{
public:
    using base_type       = DDatabaseConnection<
        DDynamodbConnection, DDatabaseType::dynamodb>;
    using type_support    = dynamodb_type_support;
    using feature_support = dynamodb_feature_support;
    using version_info    = DDynamodbVersionInfo;

    // item_type / key_type
    //   types: convenience aliases re-exporting the trait-layer item
    // and key representations.
    using item_type   = DDynamodbItem;
    using key_type    = DDynamodbKey;

    // scan_page / query_page
    //   types: a page of results plus the LastEvaluatedKey cursor for
    // continuation (empty optional indicates the final page).
    using result_page = std::pair<std::vector<DDynamodbItem>,
                                  std::optional<DDynamodbKey>>;

    DDynamodbConnection()
        : base_type()
    {}

    explicit DDynamodbConnection(const DConnectionConfig& _config)
        : base_type(_config)
    {}

    explicit DDynamodbConnection(const DDynamodbConnectConfig& _config)
        : base_type(_config.m_base),
          m_dynamodb_config(_config)
    {}

    ~DDynamodbConnection() = default;

    // disable copying
    DDynamodbConnection(
        const DDynamodbConnection&
    ) = delete;
    DDynamodbConnection& operator=(
        const DDynamodbConnection&
    ) = delete;

    // enable moving
    DDynamodbConnection(
        DDynamodbConnection&&
    ) noexcept = default;
    DDynamodbConnection& operator=(
        DDynamodbConnection&&
    ) noexcept = default;

    // -----------------------------------------------------------------
    // item operations
    // -----------------------------------------------------------------

    // put_item
    //   function: PutItem — writes (or replaces) a single item.
    D_NODISCARD DResult<bool> put_item(
        const std::string&   _table,
        const DDynamodbItem& _item
    )
    {
        return this->run_guarded(
            [this, &_table, _item]()
            {
                return self().put_item_impl(_table, _item);
            });
    }

    // get_item
    //   function: GetItem — reads a single item by primary key.
    D_NODISCARD DResult<std::optional<DDynamodbItem>> get_item(
        const std::string&  _table,
        const DDynamodbKey& _key
    ) const
    {
        return this->ask_guarded(
            [this, &_table, _key]()
            {
                return self().get_item_impl(_table, _key);
            });
    }

    // update_item
    //   function: UpdateItem — mutates attributes of an existing item.
    D_NODISCARD DResult<bool> update_item(
        const std::string&   _table,
        const DDynamodbKey&  _key,
        const DDynamodbItem& _updates
    )
    {
        return this->run_guarded(
            [this, &_table, _key, &_updates]()
            {
                return self().update_item_impl(_table, _key, _updates);
            });
    }

    // delete_item
    //   function: DeleteItem — removes a single item by primary key.
    D_NODISCARD DResult<bool> delete_item(
        const std::string&  _table,
        const DDynamodbKey& _key
    )
    {
        return this->run_guarded(
            [this, &_table, _key]()
            {
                return self().delete_item_impl(_table, _key);
            });
    }

    // -----------------------------------------------------------------
    // batch operations
    // -----------------------------------------------------------------

    // batch_get_item
    //   function: BatchGetItem — reads up to 100 items in one call.
    D_NODISCARD DResult<std::vector<DDynamodbItem>> batch_get_item(
        const std::string&               _table,
        const std::vector<DDynamodbKey>& _keys
    ) const
    {
        return this->ask_guarded(
            [this, &_table, &_keys]()
            {
                return self().batch_get_item_impl(_table, _keys);
            });
    }

    // batch_write_item
    //   function: BatchWriteItem — writes up to 25 items in one call.
    D_NODISCARD DResult<bool> batch_write_item(
        const std::string&                _table,
        const std::vector<DDynamodbItem>& _items
    )
    {
        return this->run_guarded(
            [this, &_table, &_items]()
            {
                return self().batch_write_item_impl(_table, _items);
            });
    }

    // -----------------------------------------------------------------
    // query and scan
    // -----------------------------------------------------------------

    // query
    //   function: Query — partition-key-bounded retrieval with an
    // optional sort-key condition expression. Returns one page plus a
    // continuation cursor.
    D_NODISCARD DResult<result_page> query(
        const std::string& _table,
        const std::string& _key_condition
    ) const
    {
        return this->ask_guarded(
            [this, &_table, &_key_condition]()
            {
                return self().query_impl(_table, _key_condition);
            });
    }

    // scan
    //   function: Scan — full-table sequential read. Returns one page
    // plus a continuation cursor. Expensive; prefer query().
    D_NODISCARD DResult<result_page> scan(
        const std::string& _table
    ) const
    {
        return this->ask_guarded(
            [this, &_table]()
            {
                return self().scan_impl(_table);
            });
    }

    // -----------------------------------------------------------------
    // transactions
    // -----------------------------------------------------------------

    // transact_write_items
    //   function: TransactWriteItems — all-or-nothing write of up to
    // 100 items.
    D_NODISCARD DResult<bool> transact_write_items(
        const std::vector<DDynamodbItem>& _items
    )
    {
        return this->run_guarded(
            [this, &_items]()
            {
                return self().transact_write_items_impl(_items);
            });
    }

    // transact_get_items
    //   function: TransactGetItems — consistent snapshot read of up to
    // 100 items.
    D_NODISCARD DResult<std::vector<DDynamodbItem>> transact_get_items(
        const std::vector<DDynamodbKey>& _keys
    ) const
    {
        return this->ask_guarded(
            [this, &_keys]()
            {
                return self().transact_get_items_impl(_keys);
            });
    }

    // -----------------------------------------------------------------
    // PartiQL
    // -----------------------------------------------------------------

    // execute_statement
    //   function: ExecuteStatement — a single PartiQL statement.
    auto execute_statement(
        const std::string& _statement
    )
    {
        return this->run_guarded(
            [this, &_statement]()
            {
                return self().execute_statement_impl(_statement);
            });
    }

    // batch_execute_statement
    //   function: BatchExecuteStatement — multiple PartiQL statements.
    auto batch_execute_statement(
        const std::vector<std::string>& _statements
    )
    {
        return this->run_guarded(
            [this, &_statements]()
            {
                return self().batch_execute_statement_impl(_statements);
            });
    }

    // execute_transaction
    //   function: ExecuteTransaction — transactional PartiQL statements.
    auto execute_transaction(
        const std::vector<std::string>& _statements
    )
    {
        return this->run_guarded(
            [this, &_statements]()
            {
                return self().execute_transaction_impl(_statements);
            });
    }

    // -----------------------------------------------------------------
    // conditional writes
    // -----------------------------------------------------------------

    // put_item_conditional
    //   function: PutItem with a ConditionExpression. Returns false if
    // the condition fails (ConditionalCheckFailed).
    D_NODISCARD DResult<bool> put_item_conditional(
        const std::string&   _table,
        const DDynamodbItem& _item,
        const std::string&   _condition
    )
    {
        return this->run_guarded(
            [this, &_table, _item, &_condition]()
            {
                return self().put_item_conditional_impl(_table,
                                                _item,
                                                _condition);
            });
    }

    // delete_item_conditional
    //   function: DeleteItem with a ConditionExpression. Returns false
    // if the condition fails.
    D_NODISCARD DResult<bool> delete_item_conditional(
        const std::string&  _table,
        const DDynamodbKey& _key,
        const std::string&  _condition
    )
    {
        return this->run_guarded(
            [this, &_table, _key, &_condition]()
            {
                return self().delete_item_conditional_impl(_table,
                                                   _key,
                                                   _condition);
            });
    }

    // -----------------------------------------------------------------
    // table management (control plane)
    // -----------------------------------------------------------------

    // create_table
    //   function: CreateTable. An empty _sort_key denotes a simple
    // (partition-only) key schema.
    D_NODISCARD DResult<bool> create_table(
        const std::string& _table,
        const std::string& _partition_key,
        const std::string& _sort_key
    )
    {
        return this->run_guarded(
            [this, &_table, &_partition_key, &_sort_key]()
            {
                return self().create_table_impl(_table,
                                        _partition_key,
                                        _sort_key);
            });
    }

    // drop_table
    //   function: DeleteTable.
    D_NODISCARD DResult<bool> drop_table(
        const std::string& _table
    )
    {
        return this->run_guarded(
            [this, &_table]()
            {
                return self().drop_table_impl(_table);
            });
    }

    // describe_table
    //   function: DescribeTable — returns the table description block.
    D_NODISCARD DResult<std::string> describe_table(
        const std::string& _table
    ) const
    {
        return this->ask_guarded(
            [this, &_table]()
            {
                return self().describe_table_impl(_table);
            });
    }

    // update_table
    //   function: UpdateTable — throughput / billing / index changes
    // expressed as a JSON spec string.
    D_NODISCARD DResult<bool> update_table(
        const std::string& _table,
        const std::string& _spec
    )
    {
        return this->run_guarded(
            [this, &_table, &_spec]()
            {
                return self().update_table_impl(_table, _spec);
            });
    }

    // list_tables
    //   function: ListTables — returns the table names in the account
    // and region.
    D_NODISCARD DResult<std::vector<std::string>> list_tables() const
    {
        return this->ask_guarded(
            [this]()
            {
                return self().list_tables_impl();
            });
    }

    // -----------------------------------------------------------------
    // secondary indexes
    // -----------------------------------------------------------------

    // create_global_secondary_index
    //   function: UpdateTable with a GSI create action.
    D_NODISCARD DResult<bool> create_global_secondary_index(
        const std::string& _table,
        const std::string& _index,
        const std::string& _partition_key
    )
    {
        return this->run_guarded(
            [this, &_table, &_index, &_partition_key]()
            {
                return self().create_global_secondary_index_impl(_table,
                                                         _index,
                                                         _partition_key);
            });
    }

    // delete_global_secondary_index
    //   function: UpdateTable with a GSI delete action.
    D_NODISCARD DResult<bool> delete_global_secondary_index(
        const std::string& _table,
        const std::string& _index
    )
    {
        return this->run_guarded(
            [this, &_table, &_index]()
            {
                return self().delete_global_secondary_index_impl(_table,
                                                        _index);
            });
    }

    // query_index
    //   function: Query against a secondary index. Returns one page
    // plus a continuation cursor.
    D_NODISCARD DResult<result_page> query_index(
        const std::string& _table,
        const std::string& _index,
        const std::string& _key_condition
    ) const
    {
        return this->ask_guarded(
            [this, &_table, &_index, &_key_condition]()
            {
                return self().query_index_impl(_table, _index, _key_condition);
            });
    }

    // -----------------------------------------------------------------
    // DynamoDB Streams
    // -----------------------------------------------------------------

    // describe_stream
    //   function: DescribeStream.
    D_NODISCARD DResult<std::string> describe_stream(
        const std::string& _stream_arn
    ) const
    {
        return this->ask_guarded(
            [this, &_stream_arn]()
            {
                return self().describe_stream_impl(_stream_arn);
            });
    }

    // get_shard_iterator
    //   function: GetShardIterator.
    D_NODISCARD DResult<std::string> get_shard_iterator(
        const std::string& _stream_arn,
        const std::string& _shard_id
    ) const
    {
        return this->ask_guarded(
            [this, &_stream_arn, &_shard_id]()
            {
                return self().get_shard_iterator_impl(_stream_arn, _shard_id);
            });
    }

    // get_records
    //   function: GetRecords — reads stream records for a shard
    // iterator.
    D_NODISCARD DResult<std::vector<DDynamodbItem>> get_records(
        const std::string& _shard_iterator
    ) const
    {
        return this->ask_guarded(
            [this, &_shard_iterator]()
            {
                return self().get_records_impl(_shard_iterator);
            });
    }

    // list_streams
    //   function: ListStreams — stream ARNs for a table.
    D_NODISCARD DResult<std::vector<std::string>> list_streams(
        const std::string& _table
    ) const
    {
        return this->ask_guarded(
            [this, &_table]()
            {
                return self().list_streams_impl(_table);
            });
    }

    // -----------------------------------------------------------------
    // TTL management
    // -----------------------------------------------------------------

    // update_time_to_live
    //   function: UpdateTimeToLive — enables/disables a TTL attribute.
    D_NODISCARD DResult<bool> update_time_to_live(
        const std::string& _table,
        const std::string& _attribute,
        bool               _enabled
    )
    {
        return this->run_guarded(
            [this, &_table, &_attribute, _enabled]()
            {
                return self().update_time_to_live_impl(_table,
                                              _attribute,
                                              _enabled);
            });
    }

    // describe_time_to_live
    //   function: DescribeTimeToLive — TTL configuration status.
    D_NODISCARD DResult<std::string> describe_time_to_live(
        const std::string& _table
    ) const
    {
        return this->ask_guarded(
            [this, &_table]()
            {
                return self().describe_time_to_live_impl(_table);
            });
    }

    // -----------------------------------------------------------------
    // backup / point-in-time recovery
    // -----------------------------------------------------------------

    // create_backup
    //   function: CreateBackup — on-demand backup; returns the backup
    // ARN.
    D_NODISCARD DResult<std::string> create_backup(
        const std::string& _table,
        const std::string& _backup_name
    )
    {
        return this->run_guarded(
            [this, &_table, &_backup_name]()
            {
                return self().create_backup_impl(_table, _backup_name);
            });
    }

    // restore_table_from_backup
    //   function: RestoreTableFromBackup.
    D_NODISCARD DResult<bool> restore_table_from_backup(
        const std::string& _table,
        const std::string& _backup_arn
    )
    {
        return this->run_guarded(
            [this, &_table, &_backup_arn]()
            {
                return self().restore_table_from_backup_impl(_table,
                                                    _backup_arn);
            });
    }

    // describe_continuous_backups
    //   function: DescribeContinuousBackups — PITR status.
    D_NODISCARD DResult<std::string> describe_continuous_backups(
        const std::string& _table
    ) const
    {
        return this->ask_guarded(
            [this, &_table]()
            {
                return self().describe_continuous_backups_impl(_table);
            });
    }

    // -----------------------------------------------------------------
    // diagnostics
    // -----------------------------------------------------------------

    // describe_limits
    //   function: DescribeLimits — account/table capacity limits.
    D_NODISCARD DResult<std::string> describe_limits() const
    {
        return this->ask_guarded(
            [this]()
            {
                return self().describe_limits_impl();
            });
    }

    // describe_endpoints
    //   function: DescribeEndpoints — regional endpoint discovery.
    D_NODISCARD DResult<std::string> describe_endpoints() const
    {
        return this->ask_guarded(
            [this]()
            {
                return self().describe_endpoints_impl();
            });
    }

    // table_status
    //   function: convenience accessor over DescribeTable returning the
    // table state (CREATING / ACTIVE / UPDATING / DELETING).
    D_NODISCARD DResult<std::string> table_status(
        const std::string& _table
    ) const
    {
        return this->ask_guarded(
            [this, &_table]()
            {
                return self().table_status_impl(_table);
            });
    }

    // -----------------------------------------------------------------
    // global tables
    // -----------------------------------------------------------------

    // create_global_table
    //   function: CreateGlobalTable — multi-region replication.
    D_NODISCARD DResult<bool> create_global_table(
        const std::string&              _table,
        const std::vector<std::string>& _regions
    )
    {
        return this->run_guarded(
            [this, &_table, &_regions]()
            {
                return self().create_global_table_impl(_table, _regions);
            });
    }

    // describe_global_table
    //   function: DescribeGlobalTable.
    D_NODISCARD DResult<std::string> describe_global_table(
        const std::string& _table
    ) const
    {
        return this->ask_guarded(
            [this, &_table]()
            {
                return self().describe_global_table_impl(_table);
            });
    }

    // update_global_table
    //   function: UpdateGlobalTable — add/remove replica regions.
    D_NODISCARD DResult<bool> update_global_table(
        const std::string&              _table,
        const std::vector<std::string>& _regions
    )
    {
        return this->run_guarded(
            [this, &_table, &_regions]()
            {
                return self().update_global_table_impl(_table, _regions);
            });
    }

    // -----------------------------------------------------------------
    // resource tagging
    // -----------------------------------------------------------------

    // tag_resource
    //   function: TagResource.
    D_NODISCARD DResult<bool> tag_resource(
        const std::string&                        _arn,
        const std::map<std::string, std::string>& _tags
    )
    {
        return this->run_guarded(
            [this, &_arn, &_tags]()
            {
                return self().tag_resource_impl(_arn, _tags);
            });
    }

    // untag_resource
    //   function: UntagResource.
    D_NODISCARD DResult<bool> untag_resource(
        const std::string&              _arn,
        const std::vector<std::string>& _keys
    )
    {
        return this->run_guarded(
            [this, &_arn, &_keys]()
            {
                return self().untag_resource_impl(_arn, _keys);
            });
    }

    // list_tags_of_resource
    //   function: ListTagsOfResource.
    D_NODISCARD DResult<std::map<std::string, std::string>>
    list_tags_of_resource(
        const std::string& _arn
    ) const
    {
        return this->ask_guarded(
            [this, &_arn]()
            {
                return self().list_tags_of_resource_impl(_arn);
            });
    }

    // -----------------------------------------------------------------
    // feature queries (compile-time)
    // -----------------------------------------------------------------

    static constexpr
    bool supports_transactions() noexcept
    {
        return feature_support::has_transactions;
    }

    static constexpr
    bool supports_partiql() noexcept
    {
        return feature_support::has_partiql;
    }

    static constexpr
    bool supports_streams() noexcept
    {
        return feature_support::has_streams;
    }

    static constexpr
    bool supports_global_tables() noexcept
    {
        return feature_support::has_global_tables;
    }

    static constexpr
    bool supports_on_demand_capacity() noexcept
    {
        return feature_support::has_on_demand_capacity;
    }

    static constexpr
    bool supports_ttl() noexcept
    {
        return feature_support::has_ttl;
    }

    static constexpr
    bool supports_backup() noexcept
    {
        return feature_support::has_backup;
    }

    static constexpr
    bool supports_pitr() noexcept
    {
        return feature_support::has_pitr;
    }

    static constexpr
    bool supports_dax() noexcept
    {
        return feature_support::has_dax;
    }

    static constexpr
    bool supports_strong_consistency() noexcept
    {
        return feature_support::has_strong_consistency;
    }

    // -----------------------------------------------------------------
    // data type mapping
    // -----------------------------------------------------------------

    static
    DFieldType map_type(
        DDynamodbAttributeType _type
    ) noexcept
    {
        return dynamodb_attribute_type_to_field_type(_type);
    }

    static
    DDynamodbAttributeType type_from_descriptor(
        const std::string& _descriptor
    ) noexcept
    {
        return dynamodb_attribute_type_from_descriptor(_descriptor);
    }

    static
    const char* native_descriptor(
        DFieldType _type
    ) noexcept
    {
        return field_type_to_dynamodb_descriptor(_type);
    }

    // -----------------------------------------------------------------
    // DynamoDB-specific configuration
    // -----------------------------------------------------------------

    // get_dynamodb_config
    //   function: returns the DynamoDB-specific configuration.
    const DDynamodbConnectConfig& get_dynamodb_config() const noexcept
    {
        return m_dynamodb_config;
    }

    // set_dynamodb_config
    //   function: replaces the DynamoDB-specific configuration. Must be
    // called before connect().
    void set_dynamodb_config(
        const DDynamodbConnectConfig& _config
    )
    {
        m_dynamodb_config = _config;
        this->m_config    = _config.m_base;
    }

    // get_default_consistency / set_default_consistency
    //   functions: read/modify the default read consistency.
    DDynamodbReadConsistency get_default_consistency() const noexcept
    {
        return m_dynamodb_config.m_default_consistency;
    }

    void set_default_consistency(
        DDynamodbReadConsistency _c
    ) noexcept
    {
        m_dynamodb_config.m_default_consistency = _c;

        return;
    }

    // -----------------------------------------------------------------
    // _impl methods (defined in dynamodb.cpp)
    // -----------------------------------------------------------------

    DResult<void> connect_impl();
    void disconnect_impl();
    bool is_connected_impl() const;
    bool ping_impl() const;
    std::string get_server_version_impl() const;
    std::string get_last_error_impl() const;
    int get_last_error_code_impl() const;

    // item operations
    DResult<bool> put_item_impl(
        const std::string&   _table,
        const DDynamodbItem& _item
    );
    DResult<std::optional<DDynamodbItem>> get_item_impl(
        const std::string&  _table,
        const DDynamodbKey& _key
    ) const;
    DResult<bool> update_item_impl(
        const std::string&   _table,
        const DDynamodbKey&  _key,
        const DDynamodbItem& _updates
    );
    DResult<bool> delete_item_impl(
        const std::string&  _table,
        const DDynamodbKey& _key
    );

    // batch operations
    DResult<std::vector<DDynamodbItem>> batch_get_item_impl(
        const std::string&               _table,
        const std::vector<DDynamodbKey>& _keys
    ) const;
    DResult<bool> batch_write_item_impl(
        const std::string&                _table,
        const std::vector<DDynamodbItem>& _items
    );

    // query and scan
    DResult<result_page> query_impl(
        const std::string& _table,
        const std::string& _key_condition
    ) const;
    DResult<result_page> scan_impl(
        const std::string& _table
    ) const;

    // transactions
    DResult<bool> transact_write_items_impl(
        const std::vector<DDynamodbItem>& _items
    );
    DResult<std::vector<DDynamodbItem>> transact_get_items_impl(
        const std::vector<DDynamodbKey>& _keys
    ) const;

    // PartiQL
    auto execute_statement_impl(
        const std::string& _statement
    ) -> DResult<std::unique_ptr< DResultSet<struct DDynamodbResultSetImpl>>>;
    auto batch_execute_statement_impl(
        const std::vector<std::string>& _statements
    ) -> DResult<std::unique_ptr< DResultSet<struct DDynamodbResultSetImpl>>>;
    auto execute_transaction_impl(
        const std::vector<std::string>& _statements
    ) -> DResult<std::unique_ptr< DResultSet<struct DDynamodbResultSetImpl>>>;

    // conditional writes
    DResult<bool> put_item_conditional_impl(
        const std::string&   _table,
        const DDynamodbItem& _item,
        const std::string&   _condition
    );
    DResult<bool> delete_item_conditional_impl(
        const std::string&  _table,
        const DDynamodbKey& _key,
        const std::string&  _condition
    );

    // table management
    DResult<bool> create_table_impl(
        const std::string& _table,
        const std::string& _partition_key,
        const std::string& _sort_key
    );
    DResult<bool> drop_table_impl(
        const std::string& _table
    );
    DResult<std::string> describe_table_impl(
        const std::string& _table
    ) const;
    DResult<bool> update_table_impl(
        const std::string& _table,
        const std::string& _spec
    );
    DResult<std::vector<std::string>> list_tables_impl() const;

    // secondary indexes
    DResult<bool> create_global_secondary_index_impl(
        const std::string& _table,
        const std::string& _index,
        const std::string& _partition_key
    );
    DResult<bool> delete_global_secondary_index_impl(
        const std::string& _table,
        const std::string& _index
    );
    DResult<result_page> query_index_impl(
        const std::string& _table,
        const std::string& _index,
        const std::string& _key_condition
    ) const;

    // streams
    DResult<std::string> describe_stream_impl(
        const std::string& _stream_arn
    ) const;
    DResult<std::string> get_shard_iterator_impl(
        const std::string& _stream_arn,
        const std::string& _shard_id
    ) const;
    DResult<std::vector<DDynamodbItem>> get_records_impl(
        const std::string& _shard_iterator
    ) const;
    DResult<std::vector<std::string>> list_streams_impl(
        const std::string& _table
    ) const;

    // TTL management
    DResult<bool> update_time_to_live_impl(
        const std::string& _table,
        const std::string& _attribute,
        bool               _enabled
    );
    DResult<std::string> describe_time_to_live_impl(
        const std::string& _table
    ) const;

    // backup / PITR
    DResult<std::string> create_backup_impl(
        const std::string& _table,
        const std::string& _backup_name
    );
    DResult<bool> restore_table_from_backup_impl(
        const std::string& _table,
        const std::string& _backup_arn
    );
    DResult<std::string> describe_continuous_backups_impl(
        const std::string& _table
    ) const;

    // diagnostics
    DResult<std::string> describe_limits_impl() const;
    DResult<std::string> describe_endpoints_impl() const;
    DResult<std::string> table_status_impl(
        const std::string& _table
    ) const;

    // global tables
    DResult<bool> create_global_table_impl(
        const std::string&              _table,
        const std::vector<std::string>& _regions
    );
    DResult<std::string> describe_global_table_impl(
        const std::string& _table
    ) const;
    DResult<bool> update_global_table_impl(
        const std::string&              _table,
        const std::vector<std::string>& _regions
    );

    // tagging
    DResult<bool> tag_resource_impl(
        const std::string&                        _arn,
        const std::map<std::string, std::string>& _tags
    );
    DResult<bool> untag_resource_impl(
        const std::string&              _arn,
        const std::vector<std::string>& _keys
    );
    DResult<std::map<std::string, std::string>> list_tags_of_resource_impl(
        const std::string& _arn
    ) const;

    // -----------------------------------------------------------------
    // feature-gated methods
    // -----------------------------------------------------------------

#if D_ENV_DYNAMODB_DETECTED

    #if D_ENV_DYNAMODB_HAS_ON_DEMAND
    // set_billing_mode
    //   function: switches a table between provisioned and on-demand
    // capacity. Requires on-demand capacity support.
    D_NODISCARD DResult<bool> set_billing_mode(
        const std::string&     _table,
        DDynamodbCapacityMode  _mode
    );
    #endif

    #if D_ENV_DYNAMODB_HAS_ENCRYPTION
    // enable_encryption
    //   function: enables server-side encryption at rest with an
    // optional KMS key ARN (empty -> AWS-owned key).
    D_NODISCARD DResult<bool> enable_encryption(
        const std::string& _table,
        const std::string& _kms_key_arn
    );
    #endif

#endif  // D_ENV_DYNAMODB_DETECTED

private:
    DDynamodbConnectConfig m_dynamodb_config;

    DDynamodbConnection& self()
    {
        return *this;
    }

    const DDynamodbConnection& self() const
    {
        return *this;
    }
};


//==============================================================================
// 8.  FORWARD DECLARATIONS
//==============================================================================

// DDynamodbResultSetImpl
//   struct: forward declaration of the DynamoDB result set
// implementation (used by the PartiQL surface).
// forward declarations
struct DDynamodbResultSetImpl;

// ===========================================================================
//                   CAPABILITY DETECTION (traits & concepts)
// ===========================================================================
//   Folded in from the former dynamodb_traits.hpp / dynamodb_concepts.hpp
// so detection lives with the connection it describes. Traits build at C++17;
// concepts appear under C++20.


//==============================================================================
// 0.  DYNAMODB ITEM / KEY TYPE ALIASES
//==============================================================================
// DynamoDB items are schemaless attribute maps. At this abstraction layer an
// attribute value is represented by the generic djinterp `value` variant
// (from database.hpp); the wire-level distinction between DynamoDB's S / N /
// B / BOOL / NULL / M / L / SS / NS / BS descriptors is reconstructed by the
// concrete connection's marshalling code in dynamodb.cpp.

// DDynamodbItem
//   type: a DynamoDB item as a map of attribute name to value.
using DDynamodbItem = std::map<std::string, DValue>;

// DDynamodbKey
//   type: a DynamoDB primary key (partition key, plus optional sort key)
// as a map of attribute name to value.
using DDynamodbKey = std::map<std::string, DValue>;


//==============================================================================
// 9.  EXPRESSION DETECTORS
//==============================================================================

// -------------------------------------------------------------------------
// A.  item operations
// -------------------------------------------------------------------------

// dynamodb_put_item_t
//   detector: put_item(table, item) method.
// wraps PutItem — writes (or replaces) a single item.
template<typename Type>
using dynamodb_put_item_t = decltype(std::declval<Type&>().put_item(
                                std::declval<const std::string&>(),
                                std::declval<const DDynamodbItem&>()));

// dynamodb_get_item_t
//   detector: get_item(table, key) const method.
// wraps GetItem — reads a single item by primary key.
template<typename Type>
using dynamodb_get_item_t = decltype(std::declval<const Type&>().get_item(
                                std::declval<const std::string&>(),
                                std::declval<const DDynamodbKey&>()));

// dynamodb_update_item_t
//   detector: update_item(table, key, updates) method.
// wraps UpdateItem — mutates attributes of an existing item.
template<typename Type>
using dynamodb_update_item_t = decltype(std::declval<Type&>().update_item(
                                   std::declval<const std::string&>(),
                                   std::declval<const DDynamodbKey&>(),
                                   std::declval<const DDynamodbItem&>()));

// dynamodb_delete_item_t
//   detector: delete_item(table, key) method.
// wraps DeleteItem — removes a single item by primary key.
template<typename Type>
using dynamodb_delete_item_t = decltype(std::declval<Type&>().delete_item(
                                   std::declval<const std::string&>(),
                                   std::declval<const DDynamodbKey&>()));

// -------------------------------------------------------------------------
// B.  batch operations
// -------------------------------------------------------------------------

// dynamodb_batch_get_item_t
//   detector: batch_get_item(table, keys) const method.
// wraps BatchGetItem — reads up to 100 items in one round-trip.
template<typename Type>
using dynamodb_batch_get_item_t =
    decltype(std::declval<const Type&>().batch_get_item(
        std::declval<const std::string&>(),
        std::declval<const std::vector<DDynamodbKey>&>()));

// dynamodb_batch_write_item_t
//   detector: batch_write_item(table, items) method.
// wraps BatchWriteItem — writes/deletes up to 25 items in one
// round-trip.
template<typename Type>
using dynamodb_batch_write_item_t =
    decltype(std::declval<Type&>().batch_write_item(
        std::declval<const std::string&>(),
        std::declval<const std::vector<DDynamodbItem>&>()));

// -------------------------------------------------------------------------
// C.  query and scan
// -------------------------------------------------------------------------

// dynamodb_query_t
//   detector: query(table, key_condition) const method.
// wraps Query — partition-key-bounded retrieval with an optional
// sort-key condition expression.
template<typename Type>
using dynamodb_query_t = decltype(std::declval<const Type&>().query(
                             std::declval<const std::string&>(),
                             std::declval<const std::string&>()));

// dynamodb_scan_t
//   detector: scan(table) const method.
// wraps Scan — full-table sequential read (expensive; prefer query).
template<typename Type>
using dynamodb_scan_t = decltype(std::declval<const Type&>().scan(
                            std::declval<const std::string&>()));

// -------------------------------------------------------------------------
// D.  transactions
// -------------------------------------------------------------------------

// dynamodb_transact_write_items_t
//   detector: transact_write_items(items) method.
// wraps TransactWriteItems — all-or-nothing write of up to 100 items.
template<typename Type>
using dynamodb_transact_write_items_t =
    decltype(std::declval<Type&>().transact_write_items(
        std::declval<const std::vector<DDynamodbItem>&>()));

// dynamodb_transact_get_items_t
//   detector: transact_get_items(keys) const method.
// wraps TransactGetItems — consistent snapshot read of up to 100 items.
template<typename Type>
using dynamodb_transact_get_items_t =
    decltype(std::declval<const Type&>().transact_get_items(
        std::declval<const std::vector<DDynamodbKey>&>()));

// -------------------------------------------------------------------------
// E.  PartiQL
// -------------------------------------------------------------------------

// dynamodb_execute_statement_t
//   detector: execute_statement(statement) method.
// wraps ExecuteStatement — a single PartiQL statement.
template<typename Type>
using dynamodb_execute_statement_t =
    decltype(std::declval<Type&>().execute_statement(
        std::declval<const std::string&>()));

// dynamodb_batch_execute_statement_t
//   detector: batch_execute_statement(statements) method.
// wraps BatchExecuteStatement — multiple PartiQL statements.
template<typename Type>
using dynamodb_batch_execute_statement_t =
    decltype(std::declval<Type&>().batch_execute_statement(
        std::declval<const std::vector<std::string>&>()));

// dynamodb_execute_transaction_t
//   detector: execute_transaction(statements) method.
// wraps ExecuteTransaction — transactional PartiQL statements.
template<typename Type>
using dynamodb_execute_transaction_t =
    decltype(std::declval<Type&>().execute_transaction(
        std::declval<const std::vector<std::string>&>()));

// -------------------------------------------------------------------------
// F.  conditional writes
// -------------------------------------------------------------------------

// dynamodb_put_item_conditional_t
//   detector: put_item_conditional(table, item, condition) method.
// wraps PutItem with a ConditionExpression.
template<typename Type>
using dynamodb_put_item_conditional_t =
    decltype(std::declval<Type&>().put_item_conditional(
        std::declval<const std::string&>(),
        std::declval<const DDynamodbItem&>(),
        std::declval<const std::string&>()));

// dynamodb_delete_item_conditional_t
//   detector: delete_item_conditional(table, key, condition) method.
// wraps DeleteItem with a ConditionExpression.
template<typename Type>
using dynamodb_delete_item_conditional_t =
    decltype(std::declval<Type&>().delete_item_conditional(
        std::declval<const std::string&>(),
        std::declval<const DDynamodbKey&>(),
        std::declval<const std::string&>()));

// -------------------------------------------------------------------------
// G.  table management (control plane)
// -------------------------------------------------------------------------

// dynamodb_create_table_t
//   detector: create_table(table, partition_key, sort_key) method.
// wraps CreateTable. An empty sort_key denotes a simple (partition-only)
// key schema.
template<typename Type>
using dynamodb_create_table_t = decltype(std::declval<Type&>().create_table(
                                    std::declval<const std::string&>(),
                                    std::declval<const std::string&>(),
                                    std::declval<const std::string&>()));

// dynamodb_drop_table_t
//   detector: drop_table(table) method.
// wraps DeleteTable.
template<typename Type>
using dynamodb_drop_table_t = decltype(std::declval<Type&>().drop_table(
                                  std::declval<const std::string&>()));

// dynamodb_describe_table_t
//   detector: describe_table(table) const method.
// wraps DescribeTable.
template<typename Type>
using dynamodb_describe_table_t =
    decltype(std::declval<const Type&>().describe_table(
        std::declval<const std::string&>()));

// dynamodb_update_table_t
//   detector: update_table(table, spec) method.
// wraps UpdateTable — throughput / billing / index changes.
template<typename Type>
using dynamodb_update_table_t = decltype(std::declval<Type&>().update_table(
                                    std::declval<const std::string&>(),
                                    std::declval<const std::string&>()));

// dynamodb_list_tables_t
//   detector: list_tables() const method.
// wraps ListTables.
template<typename Type>
using dynamodb_list_tables_t =
    decltype(std::declval<const Type&>().list_tables());

// -------------------------------------------------------------------------
// H.  secondary indexes
// -------------------------------------------------------------------------

// dynamodb_create_gsi_t
//   detector: create_global_secondary_index(table, index, partition_key)
// method. wraps UpdateTable with a GSI create action.
template<typename Type>
using dynamodb_create_gsi_t =
    decltype(std::declval<Type&>().create_global_secondary_index(
        std::declval<const std::string&>(),
        std::declval<const std::string&>(),
        std::declval<const std::string&>()));

// dynamodb_delete_gsi_t
//   detector: delete_global_secondary_index(table, index) method.
// wraps UpdateTable with a GSI delete action.
template<typename Type>
using dynamodb_delete_gsi_t =
    decltype(std::declval<Type&>().delete_global_secondary_index(
        std::declval<const std::string&>(),
        std::declval<const std::string&>()));

// dynamodb_query_index_t
//   detector: query_index(table, index, key_condition) const method.
// wraps Query against a secondary index.
template<typename Type>
using dynamodb_query_index_t = decltype(std::declval<const Type&>().query_index(
                                   std::declval<const std::string&>(),
                                   std::declval<const std::string&>(),
                                   std::declval<const std::string&>()));

// -------------------------------------------------------------------------
// I.  DynamoDB Streams
// -------------------------------------------------------------------------

// dynamodb_describe_stream_t
//   detector: describe_stream(stream_arn) const method.
// wraps DescribeStream.
template<typename Type>
using dynamodb_describe_stream_t =
    decltype(std::declval<const Type&>().describe_stream(
        std::declval<const std::string&>()));

// dynamodb_get_shard_iterator_t
//   detector: get_shard_iterator(stream_arn, shard_id) const method.
// wraps GetShardIterator.
template<typename Type>
using dynamodb_get_shard_iterator_t =
    decltype(std::declval<const Type&>().get_shard_iterator(
        std::declval<const std::string&>(),
        std::declval<const std::string&>()));

// dynamodb_get_records_t
//   detector: get_records(shard_iterator) const method.
// wraps GetRecords.
template<typename Type>
using dynamodb_get_records_t = decltype(std::declval<const Type&>().get_records(
                                   std::declval<const std::string&>()));

// dynamodb_list_streams_t
//   detector: list_streams(table) const method.
// wraps ListStreams.
template<typename Type>
using dynamodb_list_streams_t =
    decltype(std::declval<const Type&>().list_streams(
        std::declval<const std::string&>()));

// -------------------------------------------------------------------------
// J.  TTL management
// -------------------------------------------------------------------------

// dynamodb_update_ttl_t
//   detector: update_time_to_live(table, attribute, enabled) method.
// wraps UpdateTimeToLive.
template<typename Type>
using dynamodb_update_ttl_t =
    decltype(std::declval<Type&>().update_time_to_live(
        std::declval<const std::string&>(),
        std::declval<const std::string&>(),
        std::declval<bool>()));

// dynamodb_describe_ttl_t
//   detector: describe_time_to_live(table) const method.
// wraps DescribeTimeToLive.
template<typename Type>
using dynamodb_describe_ttl_t =
    decltype(std::declval<const Type&>().describe_time_to_live(
        std::declval<const std::string&>()));

// -------------------------------------------------------------------------
// K.  backup / point-in-time recovery
// -------------------------------------------------------------------------

// dynamodb_create_backup_t
//   detector: create_backup(table, backup_name) method.
// wraps CreateBackup — on-demand backup.
template<typename Type>
using dynamodb_create_backup_t = decltype(std::declval<Type&>().create_backup(
                                     std::declval<const std::string&>(),
                                     std::declval<const std::string&>()));

// dynamodb_restore_from_backup_t
//   detector: restore_table_from_backup(table, backup_arn) method.
// wraps RestoreTableFromBackup.
template<typename Type>
using dynamodb_restore_from_backup_t =
    decltype(std::declval<Type&>().restore_table_from_backup(
        std::declval<const std::string&>(),
        std::declval<const std::string&>()));

// dynamodb_describe_continuous_backups_t
//   detector: describe_continuous_backups(table) const method.
// wraps DescribeContinuousBackups — point-in-time recovery status.
template<typename Type>
using dynamodb_describe_continuous_backups_t =
    decltype(std::declval<const Type&>().describe_continuous_backups(
        std::declval<const std::string&>()));

// -------------------------------------------------------------------------
// L.  diagnostics
// -------------------------------------------------------------------------

// dynamodb_describe_limits_t
//   detector: describe_limits() const method.
// wraps DescribeLimits — account/table capacity limits.
template<typename Type>
using dynamodb_describe_limits_t =
    decltype(std::declval<const Type&>().describe_limits());

// dynamodb_describe_endpoints_t
//   detector: describe_endpoints() const method.
// wraps DescribeEndpoints — regional endpoint discovery.
template<typename Type>
using dynamodb_describe_endpoints_t =
    decltype(std::declval<const Type&>().describe_endpoints());

// dynamodb_table_status_t
//   detector: table_status(table) const method.
// convenience accessor over DescribeTable returning the table state
// (CREATING / ACTIVE / UPDATING / DELETING).
template<typename Type>
using dynamodb_table_status_t =
    decltype(std::declval<const Type&>().table_status(
        std::declval<const std::string&>()));

// -------------------------------------------------------------------------
// M.  global tables
// -------------------------------------------------------------------------

// dynamodb_create_global_table_t
//   detector: create_global_table(table, regions) method.
// wraps CreateGlobalTable — multi-region replication.
template<typename Type>
using dynamodb_create_global_table_t =
    decltype(std::declval<Type&>().create_global_table(
        std::declval<const std::string&>(),
        std::declval<const std::vector<std::string>&>()));

// dynamodb_describe_global_table_t
//   detector: describe_global_table(table) const method.
// wraps DescribeGlobalTable.
template<typename Type>
using dynamodb_describe_global_table_t =
    decltype(std::declval<const Type&>().describe_global_table(
        std::declval<const std::string&>()));

// dynamodb_update_global_table_t
//   detector: update_global_table(table, regions) method.
// wraps UpdateGlobalTable — add/remove replica regions.
template<typename Type>
using dynamodb_update_global_table_t =
    decltype(std::declval<Type&>().update_global_table(
        std::declval<const std::string&>(),
        std::declval<const std::vector<std::string>&>()));

// -------------------------------------------------------------------------
// N.  resource tagging
// -------------------------------------------------------------------------

// dynamodb_tag_resource_t
//   detector: tag_resource(arn, tags) method.
// wraps TagResource.
template<typename Type>
using dynamodb_tag_resource_t =
    decltype(std::declval<Type&>().tag_resource(
        std::declval<const std::string&>(),
        std::declval<const std::map<std::string, std::string>&>()));

// dynamodb_untag_resource_t
//   detector: untag_resource(arn, keys) method.
// wraps UntagResource.
template<typename Type>
using dynamodb_untag_resource_t =
    decltype(std::declval<Type&>().untag_resource(
        std::declval<const std::string&>(),
        std::declval<const std::vector<std::string>&>()));

// dynamodb_list_tags_of_resource_t
//   detector: list_tags_of_resource(arn) const method.
// wraps ListTagsOfResource.
template<typename Type>
using dynamodb_list_tags_of_resource_t =
    decltype(std::declval<const Type&>().list_tags_of_resource(
        std::declval<const std::string&>()));


//==============================================================================
// 10. TAGGED CAPABILITY TRAITS (struct-based)
//==============================================================================

// has_dynamodb_item_ops
//   trait: checks if type Type supports core item operations
// (put_item + get_item + update_item + delete_item).
template<typename Type>
struct has_dynamodb_item_ops : djinterp::conjunction<
    is_detected<dynamodb_put_item_t, clean_t<Type>>,
    is_detected<dynamodb_get_item_t, clean_t<Type>>,
    is_detected<dynamodb_update_item_t, clean_t<Type>>,
    is_detected<dynamodb_delete_item_t, clean_t<Type>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    constexpr bool has_dynamodb_item_ops_v =
        has_dynamodb_item_ops<clean_t<Type>>::value;
#endif

// has_dynamodb_batch_ops
//   trait: checks if type Type supports batch operations
// (batch_get_item + batch_write_item).
template<typename Type>
struct has_dynamodb_batch_ops : djinterp::conjunction<
    is_detected<dynamodb_batch_get_item_t, clean_t<Type>>,
    is_detected<dynamodb_batch_write_item_t, clean_t<Type>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    constexpr bool has_dynamodb_batch_ops_v =
        has_dynamodb_batch_ops<clean_t<Type>>::value;
#endif

// has_dynamodb_query_scan
//   trait: checks if type Type supports query and scan
// (query + scan).
template<typename Type>
struct has_dynamodb_query_scan : djinterp::conjunction<
    is_detected<dynamodb_query_t, clean_t<Type>>,
    is_detected<dynamodb_scan_t, clean_t<Type>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    constexpr bool has_dynamodb_query_scan_v =
        has_dynamodb_query_scan<clean_t<Type>>::value;
#endif

// has_dynamodb_transactions
//   trait: checks if type Type supports transactions
// (transact_write_items + transact_get_items).
template<typename Type>
struct has_dynamodb_transactions : djinterp::conjunction<
    is_detected<dynamodb_transact_write_items_t, clean_t<Type>>,
    is_detected<dynamodb_transact_get_items_t, clean_t<Type>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    constexpr bool has_dynamodb_transactions_v =
        has_dynamodb_transactions<clean_t<Type>>::value;
#endif

// has_dynamodb_partiql
//   trait: checks if type Type supports PartiQL
// (execute_statement + batch_execute_statement + execute_transaction).
template<typename Type>
struct has_dynamodb_partiql : djinterp::conjunction<
    is_detected<dynamodb_execute_statement_t, clean_t<Type>>,
    is_detected<dynamodb_batch_execute_statement_t, clean_t<Type>>,
    is_detected<dynamodb_execute_transaction_t, clean_t<Type>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    constexpr bool has_dynamodb_partiql_v =
        has_dynamodb_partiql<clean_t<Type>>::value;
#endif

// has_dynamodb_conditional_writes
//   trait: checks if type Type supports conditional writes
// (put_item_conditional + delete_item_conditional).
template<typename Type>
struct has_dynamodb_conditional_writes : djinterp::conjunction<
    is_detected<dynamodb_put_item_conditional_t, clean_t<Type>>,
    is_detected<dynamodb_delete_item_conditional_t, clean_t<Type>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    constexpr bool has_dynamodb_conditional_writes_v =
        has_dynamodb_conditional_writes<clean_t<Type>>::value;
#endif

// has_dynamodb_table_management
//   trait: checks if type Type supports table management
// (create_table + drop_table + describe_table + update_table +
// list_tables).
template<typename Type>
struct has_dynamodb_table_management : djinterp::conjunction<
    is_detected<dynamodb_create_table_t, clean_t<Type>>,
    is_detected<dynamodb_drop_table_t, clean_t<Type>>,
    is_detected<dynamodb_describe_table_t, clean_t<Type>>,
    is_detected<dynamodb_update_table_t, clean_t<Type>>,
    is_detected<dynamodb_list_tables_t, clean_t<Type>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    constexpr bool has_dynamodb_table_management_v =
        has_dynamodb_table_management<clean_t<Type>>::value;
#endif

// has_dynamodb_secondary_indexes
//   trait: checks if type Type supports secondary index operations
// (create_gsi + delete_gsi + query_index).
template<typename Type>
struct has_dynamodb_secondary_indexes : djinterp::conjunction<
    is_detected<dynamodb_create_gsi_t, clean_t<Type>>,
    is_detected<dynamodb_delete_gsi_t, clean_t<Type>>,
    is_detected<dynamodb_query_index_t, clean_t<Type>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    constexpr bool has_dynamodb_secondary_indexes_v =
        has_dynamodb_secondary_indexes<clean_t<Type>>::value;
#endif

// has_dynamodb_streams
//   trait: checks if type Type supports DynamoDB Streams
// (describe_stream + get_shard_iterator + get_records + list_streams).
template<typename Type>
struct has_dynamodb_streams : djinterp::conjunction<
    is_detected<dynamodb_describe_stream_t, clean_t<Type>>,
    is_detected<dynamodb_get_shard_iterator_t, clean_t<Type>>,
    is_detected<dynamodb_get_records_t, clean_t<Type>>,
    is_detected<dynamodb_list_streams_t, clean_t<Type>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    constexpr bool has_dynamodb_streams_v =
        has_dynamodb_streams<clean_t<Type>>::value;
#endif

// has_dynamodb_ttl_management
//   trait: checks if type Type supports TTL management
// (update_time_to_live + describe_time_to_live).
template<typename Type>
struct has_dynamodb_ttl_management : djinterp::conjunction<
    is_detected<dynamodb_update_ttl_t, clean_t<Type>>,
    is_detected<dynamodb_describe_ttl_t, clean_t<Type>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    constexpr bool has_dynamodb_ttl_management_v =
        has_dynamodb_ttl_management<clean_t<Type>>::value;
#endif

// has_dynamodb_backup
//   trait: checks if type Type supports backup / PITR operations
// (create_backup + restore_from_backup + describe_continuous_backups).
template<typename Type>
struct has_dynamodb_backup : djinterp::conjunction<
    is_detected<dynamodb_create_backup_t, clean_t<Type>>,
    is_detected<dynamodb_restore_from_backup_t, clean_t<Type>>,
    is_detected<dynamodb_describe_continuous_backups_t, clean_t<Type>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    constexpr bool has_dynamodb_backup_v =
        has_dynamodb_backup<clean_t<Type>>::value;
#endif

// has_dynamodb_diagnostics
//   trait: checks if type Type supports diagnostics
// (describe_limits + describe_endpoints + table_status).
template<typename Type>
struct has_dynamodb_diagnostics : djinterp::conjunction<
    is_detected<dynamodb_describe_limits_t, clean_t<Type>>,
    is_detected<dynamodb_describe_endpoints_t, clean_t<Type>>,
    is_detected<dynamodb_table_status_t, clean_t<Type>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    constexpr bool has_dynamodb_diagnostics_v =
        has_dynamodb_diagnostics<clean_t<Type>>::value;
#endif

// has_dynamodb_global_tables
//   trait: checks if type Type supports global table operations
// (create_global_table + describe_global_table + update_global_table).
template<typename Type>
struct has_dynamodb_global_tables : djinterp::conjunction<
    is_detected<dynamodb_create_global_table_t, clean_t<Type>>,
    is_detected<dynamodb_describe_global_table_t, clean_t<Type>>,
    is_detected<dynamodb_update_global_table_t, clean_t<Type>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    constexpr bool has_dynamodb_global_tables_v =
        has_dynamodb_global_tables<clean_t<Type>>::value;
#endif

// has_dynamodb_tagging
//   trait: checks if type Type supports resource tagging
// (tag_resource + untag_resource + list_tags_of_resource).
template<typename Type>
struct has_dynamodb_tagging : djinterp::conjunction<
    is_detected<dynamodb_tag_resource_t, clean_t<Type>>,
    is_detected<dynamodb_untag_resource_t, clean_t<Type>>,
    is_detected<dynamodb_list_tags_of_resource_t, clean_t<Type>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    constexpr bool has_dynamodb_tagging_v =
        has_dynamodb_tagging<clean_t<Type>>::value;
#endif

// is_dynamodb_connection
//   trait: compound trait verifying type Type implements a DynamoDB
// connection interface (item ops + query/scan + table management +
// diagnostics).
template<typename Type>
struct is_dynamodb_connection : djinterp::conjunction<
    has_dynamodb_item_ops<clean_t<Type>>,
    has_dynamodb_query_scan<clean_t<Type>>,
    has_dynamodb_table_management<clean_t<Type>>,
    has_dynamodb_diagnostics<clean_t<Type>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    constexpr bool is_dynamodb_connection_v =
        is_dynamodb_connection<clean_t<Type>>::value;
#endif


//==============================================================================
// 11. TAGLESS CAPABILITY TRAITS (constexpr bool)
//==============================================================================

// -------------------------------------------------------------------------
// A.  individual capability tags
// -------------------------------------------------------------------------

// dynamodb_can_put_item
//   tagless trait: true if Type has put_item().
template<typename Type,
         typename = void>
constexpr bool dynamodb_can_put_item = false;

template<typename Type>
constexpr bool dynamodb_can_put_item<Type,
    std::void_t<dynamodb_put_item_t<Type>>> = true;

// dynamodb_can_get_item
//   tagless trait: true if Type has get_item().
template<typename Type,
         typename = void>
constexpr bool dynamodb_can_get_item = false;

template<typename Type>
constexpr bool dynamodb_can_get_item<Type,
    std::void_t<dynamodb_get_item_t<Type>>> = true;

// dynamodb_can_update_item
//   tagless trait: true if Type has update_item().
template<typename Type,
         typename = void>
constexpr bool dynamodb_can_update_item = false;

template<typename Type>
constexpr bool dynamodb_can_update_item<Type,
    std::void_t<dynamodb_update_item_t<Type>>> = true;

// dynamodb_can_delete_item
//   tagless trait: true if Type has delete_item().
template<typename Type,
         typename = void>
constexpr bool dynamodb_can_delete_item = false;

template<typename Type>
constexpr bool dynamodb_can_delete_item<Type,
    std::void_t<dynamodb_delete_item_t<Type>>> = true;

// dynamodb_can_batch_write
//   tagless trait: true if Type has batch_write_item().
template<typename Type,
         typename = void>
constexpr bool dynamodb_can_batch_write = false;

template<typename Type>
constexpr bool dynamodb_can_batch_write<Type,
    std::void_t<dynamodb_batch_write_item_t<Type>>> = true;

// dynamodb_can_query
//   tagless trait: true if Type has query().
template<typename Type,
         typename = void>
constexpr bool dynamodb_can_query = false;

template<typename Type>
constexpr bool dynamodb_can_query<Type,
    std::void_t<dynamodb_query_t<Type>>> = true;

// dynamodb_can_scan
//   tagless trait: true if Type has scan().
template<typename Type,
         typename = void>
constexpr bool dynamodb_can_scan = false;

template<typename Type>
constexpr bool dynamodb_can_scan<Type,
    std::void_t<dynamodb_scan_t<Type>>> = true;

// dynamodb_can_transact_write
//   tagless trait: true if Type has transact_write_items().
template<typename Type,
         typename = void>
constexpr bool dynamodb_can_transact_write = false;

template<typename Type>
constexpr bool dynamodb_can_transact_write<Type,
    std::void_t<dynamodb_transact_write_items_t<Type>>> = true;

// dynamodb_can_execute_statement
//   tagless trait: true if Type has execute_statement().
template<typename Type,
         typename = void>
constexpr bool dynamodb_can_execute_statement = false;

template<typename Type>
constexpr bool dynamodb_can_execute_statement<Type,
    std::void_t<dynamodb_execute_statement_t<Type>>> = true;

// dynamodb_can_put_conditional
//   tagless trait: true if Type has put_item_conditional().
template<typename Type,
         typename = void>
constexpr bool dynamodb_can_put_conditional = false;

template<typename Type>
constexpr bool dynamodb_can_put_conditional<Type,
    std::void_t<dynamodb_put_item_conditional_t<Type>>> = true;

// dynamodb_can_create_table
//   tagless trait: true if Type has create_table().
template<typename Type,
         typename = void>
constexpr bool dynamodb_can_create_table = false;

template<typename Type>
constexpr bool dynamodb_can_create_table<Type,
    std::void_t<dynamodb_create_table_t<Type>>> = true;

// dynamodb_can_query_index
//   tagless trait: true if Type has query_index().
template<typename Type,
         typename = void>
constexpr bool dynamodb_can_query_index = false;

template<typename Type>
constexpr bool dynamodb_can_query_index<Type,
    std::void_t<dynamodb_query_index_t<Type>>> = true;

// dynamodb_can_get_records
//   tagless trait: true if Type has get_records().
template<typename Type,
         typename = void>
constexpr bool dynamodb_can_get_records = false;

template<typename Type>
constexpr bool dynamodb_can_get_records<Type,
    std::void_t<dynamodb_get_records_t<Type>>> = true;

// dynamodb_can_update_ttl
//   tagless trait: true if Type has update_time_to_live().
template<typename Type,
         typename = void>
constexpr bool dynamodb_can_update_ttl = false;

template<typename Type>
constexpr bool dynamodb_can_update_ttl<Type,
    std::void_t<dynamodb_update_ttl_t<Type>>> = true;

// dynamodb_can_create_backup
//   tagless trait: true if Type has create_backup().
template<typename Type,
         typename = void>
constexpr bool dynamodb_can_create_backup = false;

template<typename Type>
constexpr bool dynamodb_can_create_backup<Type,
    std::void_t<dynamodb_create_backup_t<Type>>> = true;

// dynamodb_can_create_global_table
//   tagless trait: true if Type has create_global_table().
template<typename Type,
         typename = void>
constexpr bool dynamodb_can_create_global_table = false;

template<typename Type>
constexpr bool dynamodb_can_create_global_table<Type,
    std::void_t<dynamodb_create_global_table_t<Type>>> = true;

// -------------------------------------------------------------------------
// B.  compound capability tags
// -------------------------------------------------------------------------

// dynamodb_does_item_ops
//   tagless trait: true if Type supports the full item-operation
// surface.
template<typename Type,
         typename = void>
constexpr bool dynamodb_does_item_ops = false;

template<typename Type>
constexpr bool dynamodb_does_item_ops<Type, std::void_t<
    dynamodb_put_item_t<Type>,
    dynamodb_get_item_t<Type>,
    dynamodb_update_item_t<Type>,
    dynamodb_delete_item_t<Type>>> = true;

// dynamodb_does_batch_ops
//   tagless trait: true if Type supports the full batch-operation
// surface.
template<typename Type,
         typename = void>
constexpr bool dynamodb_does_batch_ops = false;

template<typename Type>
constexpr bool dynamodb_does_batch_ops<Type, std::void_t<
    dynamodb_batch_get_item_t<Type>,
    dynamodb_batch_write_item_t<Type>>> = true;

// dynamodb_does_query_scan
//   tagless trait: true if Type supports the full query/scan surface.
template<typename Type,
         typename = void>
constexpr bool dynamodb_does_query_scan = false;

template<typename Type>
constexpr bool dynamodb_does_query_scan<Type, std::void_t<
    dynamodb_query_t<Type>,
    dynamodb_scan_t<Type>>> = true;

// dynamodb_does_transactions
//   tagless trait: true if Type supports the full transaction surface.
template<typename Type,
         typename = void>
constexpr bool dynamodb_does_transactions = false;

template<typename Type>
constexpr bool dynamodb_does_transactions<Type, std::void_t<
    dynamodb_transact_write_items_t<Type>,
    dynamodb_transact_get_items_t<Type>>> = true;

// dynamodb_does_partiql
//   tagless trait: true if Type supports the full PartiQL surface.
template<typename Type,
         typename = void>
constexpr bool dynamodb_does_partiql = false;

template<typename Type>
constexpr bool dynamodb_does_partiql<Type, std::void_t<
    dynamodb_execute_statement_t<Type>,
    dynamodb_batch_execute_statement_t<Type>,
    dynamodb_execute_transaction_t<Type>>> = true;

// dynamodb_does_conditional_writes
//   tagless trait: true if Type supports the full conditional-write
// surface.
template<typename Type,
         typename = void>
constexpr bool dynamodb_does_conditional_writes = false;

template<typename Type>
constexpr bool dynamodb_does_conditional_writes<Type, std::void_t<
    dynamodb_put_item_conditional_t<Type>,
    dynamodb_delete_item_conditional_t<Type>>> = true;

// dynamodb_does_table_management
//   tagless trait: true if Type supports the full table-management
// surface.
template<typename Type,
         typename = void>
constexpr bool dynamodb_does_table_management = false;

template<typename Type>
constexpr bool dynamodb_does_table_management<Type, std::void_t<
    dynamodb_create_table_t<Type>,
    dynamodb_drop_table_t<Type>,
    dynamodb_describe_table_t<Type>,
    dynamodb_update_table_t<Type>,
    dynamodb_list_tables_t<Type>>> = true;

// dynamodb_does_secondary_indexes
//   tagless trait: true if Type supports the full secondary-index
// surface.
template<typename Type,
         typename = void>
constexpr bool dynamodb_does_secondary_indexes = false;

template<typename Type>
constexpr bool dynamodb_does_secondary_indexes<Type, std::void_t<
    dynamodb_create_gsi_t<Type>,
    dynamodb_delete_gsi_t<Type>,
    dynamodb_query_index_t<Type>>> = true;

// dynamodb_does_streams
//   tagless trait: true if Type supports the full Streams surface.
template<typename Type,
         typename = void>
constexpr bool dynamodb_does_streams = false;

template<typename Type>
constexpr bool dynamodb_does_streams<Type, std::void_t<
    dynamodb_describe_stream_t<Type>,
    dynamodb_get_shard_iterator_t<Type>,
    dynamodb_get_records_t<Type>,
    dynamodb_list_streams_t<Type>>> = true;

// dynamodb_does_ttl_management
//   tagless trait: true if Type supports the full TTL-management
// surface.
template<typename Type,
         typename = void>
constexpr bool dynamodb_does_ttl_management = false;

template<typename Type>
constexpr bool dynamodb_does_ttl_management<Type, std::void_t<
    dynamodb_update_ttl_t<Type>,
    dynamodb_describe_ttl_t<Type>>> = true;

// dynamodb_does_backup
//   tagless trait: true if Type supports the full backup/PITR surface.
template<typename Type,
         typename = void>
constexpr bool dynamodb_does_backup = false;

template<typename Type>
constexpr bool dynamodb_does_backup<Type, std::void_t<
    dynamodb_create_backup_t<Type>,
    dynamodb_restore_from_backup_t<Type>,
    dynamodb_describe_continuous_backups_t<Type>>> = true;

// dynamodb_does_diagnostics
//   tagless trait: true if Type supports the full diagnostics surface.
template<typename Type,
         typename = void>
constexpr bool dynamodb_does_diagnostics = false;

template<typename Type>
constexpr bool dynamodb_does_diagnostics<Type, std::void_t<
    dynamodb_describe_limits_t<Type>,
    dynamodb_describe_endpoints_t<Type>,
    dynamodb_table_status_t<Type>>> = true;

// dynamodb_does_global_tables
//   tagless trait: true if Type supports the full global-table surface.
template<typename Type,
         typename = void>
constexpr bool dynamodb_does_global_tables = false;

template<typename Type>
constexpr bool dynamodb_does_global_tables<Type, std::void_t<
    dynamodb_create_global_table_t<Type>,
    dynamodb_describe_global_table_t<Type>,
    dynamodb_update_global_table_t<Type>>> = true;

// dynamodb_does_tagging
//   tagless trait: true if Type supports the full resource-tagging
// surface.
template<typename Type,
         typename = void>
constexpr bool dynamodb_does_tagging = false;

template<typename Type>
constexpr bool dynamodb_does_tagging<Type, std::void_t<
    dynamodb_tag_resource_t<Type>,
    dynamodb_untag_resource_t<Type>,
    dynamodb_list_tags_of_resource_t<Type>>> = true;

// dynamodb_is_full_connection
//   tagless trait: true if Type satisfies the complete DynamoDB
// connection interface (item ops + query/scan + table management +
// diagnostics + batch ops).
template<typename Type>
constexpr bool dynamodb_is_full_connection =
    ( dynamodb_does_item_ops<clean_t<Type>>          &&
      dynamodb_does_query_scan<clean_t<Type>>        &&
      dynamodb_does_table_management<clean_t<Type>>  &&
      dynamodb_does_diagnostics<clean_t<Type>>       &&
      dynamodb_does_batch_ops<clean_t<Type>> );


//==============================================================================
// 12. SFINAE HELPERS
//==============================================================================

// enable_if_dynamodb_connection
//   type: SFINAE helper for DynamoDB connection constraints.
template<typename Type>
using enable_if_dynamodb_connection =
    typename std::enable_if<is_dynamodb_connection<clean_t<Type>>::value>::type;

// enable_if_has_dynamodb_transactions
//   type: SFINAE helper for DynamoDB transaction constraints.
template<typename Type>
using enable_if_has_dynamodb_transactions =
    typename std::enable_if<
        has_dynamodb_transactions<clean_t<Type>>::value>::type;

// enable_if_has_dynamodb_partiql
//   type: SFINAE helper for DynamoDB PartiQL constraints.
template<typename Type>
using enable_if_has_dynamodb_partiql =
    typename std::enable_if<has_dynamodb_partiql<clean_t<Type>>::value>::type;

// enable_if_has_dynamodb_streams
//   type: SFINAE helper for DynamoDB Streams constraints.
template<typename Type>
using enable_if_has_dynamodb_streams =
    typename std::enable_if<has_dynamodb_streams<clean_t<Type>>::value>::type;

// enable_if_has_dynamodb_global_tables
//   type: SFINAE helper for DynamoDB global table constraints.
template<typename Type>
using enable_if_has_dynamodb_global_tables =
    typename std::enable_if<
        has_dynamodb_global_tables<clean_t<Type>>::value>::type;


//==============================================================================
// 13. C++20 CONCEPTS
//==============================================================================
//   The DynamoDB classification concepts, folded in from the former
// dynamodb_concepts.hpp. Each forwards to a trait / tagless capability declared
// above. Gated on concept support so the traits remain usable at the C++17
// baseline (matching functor.hpp / monoid.hpp).

#if D_ENV_CPP_FEATURE_LANG_CONCEPTS

// =============================================================================
// A.   Core DynamoDB Connection Concepts
// =============================================================================

// Dynamodb_connection
//   concept: constrains types implementing the DynamoDB connection
// interface. Suffixed with `_c` to avoid clashing with the
// `DDynamodbConnection` class type.
template<typename Type>
concept Dynamodb_connection =
    is_dynamodb_connection<clean_t<Type>>::value;

// non_dynamodb_connection
//   concept: constrains types that do not implement the DynamoDB
// connection interface.
template<typename Type>
concept non_dynamodb_connection =
    !Dynamodb_connection<Type>;

// dynamodb_item_ops_connection
//   concept: constrains DynamoDB connections supporting core item
// operations (PutItem / GetItem / UpdateItem / DeleteItem).
template<typename Type>
concept dynamodb_item_ops_connection =
    has_dynamodb_item_ops<clean_t<Type>>::value;

// dynamodb_batch_connection
//   concept: constrains DynamoDB connections supporting batch
// operations (BatchGetItem / BatchWriteItem).
template<typename Type>
concept dynamodb_batch_connection =
    has_dynamodb_batch_ops<clean_t<Type>>::value;

// dynamodb_query_scan_connection
//   concept: constrains DynamoDB connections supporting query and
// scan (Query / Scan).
template<typename Type>
concept dynamodb_query_scan_connection =
    has_dynamodb_query_scan<clean_t<Type>>::value;

// dynamodb_transactional_connection
//   concept: constrains DynamoDB connections supporting transactions
// (TransactWriteItems / TransactGetItems).
template<typename Type>
concept dynamodb_transactional_connection =
    has_dynamodb_transactions<clean_t<Type>>::value;

// dynamodb_partiql_connection
//   concept: constrains DynamoDB connections supporting PartiQL
// (ExecuteStatement / BatchExecuteStatement / ExecuteTransaction).
template<typename Type>
concept dynamodb_partiql_connection =
    has_dynamodb_partiql<clean_t<Type>>::value;

// dynamodb_conditional_connection
//   concept: constrains DynamoDB connections supporting conditional
// writes (condition-expression PutItem / DeleteItem).
template<typename Type>
concept dynamodb_conditional_connection =
    has_dynamodb_conditional_writes<clean_t<Type>>::value;

// dynamodb_table_admin_connection
//   concept: constrains DynamoDB connections supporting table
// management (CreateTable / DeleteTable / DescribeTable / UpdateTable /
// ListTables).
template<typename Type>
concept dynamodb_table_admin_connection =
    has_dynamodb_table_management<clean_t<Type>>::value;

// dynamodb_indexable_connection
//   concept: constrains DynamoDB connections supporting secondary
// index operations.
template<typename Type>
concept dynamodb_indexable_connection =
    has_dynamodb_secondary_indexes<clean_t<Type>>::value;

// dynamodb_stream_connection
//   concept: constrains DynamoDB connections supporting DynamoDB
// Streams.
template<typename Type>
concept dynamodb_stream_connection =
    has_dynamodb_streams<clean_t<Type>>::value;

// dynamodb_ttl_connection
//   concept: constrains DynamoDB connections supporting TTL
// management.
template<typename Type>
concept dynamodb_ttl_connection =
    has_dynamodb_ttl_management<clean_t<Type>>::value;

// dynamodb_backup_connection
//   concept: constrains DynamoDB connections supporting backup /
// point-in-time recovery operations.
template<typename Type>
concept dynamodb_backup_connection =
    has_dynamodb_backup<clean_t<Type>>::value;

// dynamodb_diagnostics_connection
//   concept: constrains DynamoDB connections supporting diagnostics
// (DescribeLimits / DescribeEndpoints / table status).
template<typename Type>
concept dynamodb_diagnostics_connection =
    has_dynamodb_diagnostics<clean_t<Type>>::value;

// dynamodb_global_table_connection
//   concept: constrains DynamoDB connections supporting global table
// operations.
template<typename Type>
concept dynamodb_global_table_connection =
    has_dynamodb_global_tables<clean_t<Type>>::value;

// dynamodb_taggable_connection
//   concept: constrains DynamoDB connections supporting resource
// tagging.
template<typename Type>
concept dynamodb_taggable_connection =
    has_dynamodb_tagging<clean_t<Type>>::value;

// =============================================================================
// B.  DynamoDB Capability Concepts
// =============================================================================

// dynamodb_put_capable_connection
//   concept: constrains types exposing put_item(table, item).
template<typename Type>
concept dynamodb_put_capable_connection =
    dynamodb_can_put_item<clean_t<Type>>;

// dynamodb_get_capable_connection
//   concept: constrains types exposing get_item(table, key).
template<typename Type>
concept dynamodb_get_capable_connection =
    dynamodb_can_get_item<clean_t<Type>>;

// dynamodb_update_capable_connection
//   concept: constrains types exposing update_item(table, key, updates).
template<typename Type>
concept dynamodb_update_capable_connection =
    dynamodb_can_update_item<clean_t<Type>>;

// dynamodb_delete_capable_connection
//   concept: constrains types exposing delete_item(table, key).
template<typename Type>
concept dynamodb_delete_capable_connection =
    dynamodb_can_delete_item<clean_t<Type>>;

// dynamodb_batch_write_capable_connection
//   concept: constrains types exposing batch_write_item(table, items).
template<typename Type>
concept dynamodb_batch_write_capable_connection =
    dynamodb_can_batch_write<clean_t<Type>>;

// dynamodb_queryable_connection
//   concept: constrains types exposing query(table, key_condition).
template<typename Type>
concept dynamodb_queryable_connection =
    dynamodb_can_query<clean_t<Type>>;

// dynamodb_scannable_connection
//   concept: constrains types exposing scan(table).
template<typename Type>
concept dynamodb_scannable_connection =
    dynamodb_can_scan<clean_t<Type>>;

// dynamodb_transact_write_capable_connection
//   concept: constrains types exposing transact_write_items(items).
template<typename Type>
concept dynamodb_transact_write_capable_connection =
    dynamodb_can_transact_write<clean_t<Type>>;

// dynamodb_statement_capable_connection
//   concept: constrains types exposing execute_statement(statement).
template<typename Type>
concept dynamodb_statement_capable_connection =
    dynamodb_can_execute_statement<clean_t<Type>>;

// dynamodb_conditional_put_connection
//   concept: constrains types exposing put_item_conditional(...).
template<typename Type>
concept dynamodb_conditional_put_connection =
    dynamodb_can_put_conditional<clean_t<Type>>;

// dynamodb_table_creatable_connection
//   concept: constrains types exposing create_table(...).
template<typename Type>
concept dynamodb_table_creatable_connection =
    dynamodb_can_create_table<clean_t<Type>>;

// dynamodb_index_queryable_connection
//   concept: constrains types exposing query_index(table, index, cond).
template<typename Type>
concept dynamodb_index_queryable_connection =
    dynamodb_can_query_index<clean_t<Type>>;

// dynamodb_records_readable_connection
//   concept: constrains types exposing get_records(shard_iterator).
template<typename Type>
concept dynamodb_records_readable_connection =
    dynamodb_can_get_records<clean_t<Type>>;

// dynamodb_ttl_updatable_connection
//   concept: constrains types exposing update_time_to_live(...).
template<typename Type>
concept dynamodb_ttl_updatable_connection =
    dynamodb_can_update_ttl<clean_t<Type>>;

// dynamodb_backup_creatable_connection
//   concept: constrains types exposing create_backup(table, name).
template<typename Type>
concept dynamodb_backup_creatable_connection =
    dynamodb_can_create_backup<clean_t<Type>>;

// dynamodb_global_table_creatable_connection
//   concept: constrains types exposing create_global_table(table, regions).
template<typename Type>
concept dynamodb_global_table_creatable_connection =
    dynamodb_can_create_global_table<clean_t<Type>>;


//==============================================================================
// 100. Tagless DynamoDB Capability Concepts
//==============================================================================

// dynamodb_item_addressable
//   concept: constrains types satisfying the full tagless item-
// operation capability set.
template<typename Type>
concept dynamodb_item_addressable =
    dynamodb_does_item_ops<clean_t<Type>>;

// dynamodb_batch_capable
//   concept: constrains types satisfying the full tagless batch-
// operation capability set.
template<typename Type>
concept dynamodb_batch_capable =
    dynamodb_does_batch_ops<clean_t<Type>>;

// dynamodb_query_scannable
//   concept: constrains types satisfying the full tagless query/scan
// capability set.
template<typename Type>
concept dynamodb_query_scannable =
    dynamodb_does_query_scan<clean_t<Type>>;

// dynamodb_transactional
//   concept: constrains types satisfying the full tagless transaction
// capability set.
template<typename Type>
concept dynamodb_transactional =
    dynamodb_does_transactions<clean_t<Type>>;

// dynamodb_partiql_capable
//   concept: constrains types satisfying the full tagless PartiQL
// capability set.
template<typename Type>
concept dynamodb_partiql_capable =
    dynamodb_does_partiql<clean_t<Type>>;

// dynamodb_conditional_capable
//   concept: constrains types satisfying the full tagless conditional-
// write capability set.
template<typename Type>
concept dynamodb_conditional_capable =
    dynamodb_does_conditional_writes<clean_t<Type>>;

// dynamodb_table_manageable
//   concept: constrains types satisfying the full tagless table-
// management capability set.
template<typename Type>
concept dynamodb_table_manageable =
    dynamodb_does_table_management<clean_t<Type>>;

// dynamodb_index_manageable
//   concept: constrains types satisfying the full tagless secondary-
// index capability set.
template<typename Type>
concept dynamodb_index_manageable =
    dynamodb_does_secondary_indexes<clean_t<Type>>;

// dynamodb_stream_capable
//   concept: constrains types satisfying the full tagless Streams
// capability set.
template<typename Type>
concept dynamodb_stream_capable =
    dynamodb_does_streams<clean_t<Type>>;

// dynamodb_ttl_manageable
//   concept: constrains types satisfying the full tagless TTL-
// management capability set.
template<typename Type>
concept dynamodb_ttl_manageable =
    dynamodb_does_ttl_management<clean_t<Type>>;

// dynamodb_backup_capable
//   concept: constrains types satisfying the full tagless backup/PITR
// capability set.
template<typename Type>
concept dynamodb_backup_capable =
    dynamodb_does_backup<clean_t<Type>>;

// dynamodb_diagnostic_capable
//   concept: constrains types satisfying the full tagless diagnostics
// capability set.
template<typename Type>
concept dynamodb_diagnostic_capable =
    dynamodb_does_diagnostics<clean_t<Type>>;

// dynamodb_global_table_capable
//   concept: constrains types satisfying the full tagless global-table
// capability set.
template<typename Type>
concept dynamodb_global_table_capable =
    dynamodb_does_global_tables<clean_t<Type>>;

// dynamodb_taggable
//   concept: constrains types satisfying the full tagless resource-
// tagging capability set.
template<typename Type>
concept dynamodb_taggable =
    dynamodb_does_tagging<clean_t<Type>>;

// dynamodb_full_connection
//   concept: constrains types satisfying the complete tagless
// DynamoDB connection capability set.
template<typename Type>
concept dynamodb_full_connection =
    dynamodb_is_full_connection<clean_t<Type>>;

#endif  // D_ENV_CPP_FEATURE_LANG_CONCEPTS

NS_END  // dynamodb
NS_END  // db
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_DB_DYNAMODB_HPP
