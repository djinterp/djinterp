/*******************************************************************************
* djinterp [db]                                                    cassandra.hpp
*
* djinterp Apache Cassandra connection module:
*   This header provides the Cassandra-specific connection implementation
* and associated data type infrastructure for the djinterp database
* module, including:
*   - Cassandra native CQL data type enumeration (ascii, bigint, blob,
*     boolean, counter, date, decimal, double, duration, float, inet,
*     int, smallint, text/varchar, time, timestamp, timeuuid, tinyint,
*     uuid, varint, list, set, map, tuple, frozen, UDT, vector)
*   - DCassandraType-to-field_type mapping (one rung above the CQL
*     wire format)
*   - compile-time type and feature availability via D_ENV_CASSANDRA_*
*     macros covering protocol versions, LWT, UDTs, materialized views,
*     UDF/UDA, SASI indexes, virtual tables, audit logging, vector
*     search, authentication, and encryption
*   - Cassandra-specific connection configuration (contact points,
*     local data centre, default consistency, authentication
*     credentials, protocol version, compression, SSL/TLS, token-aware
*     routing, speculative execution)
*   - the concrete DCassandraConnection CRTP leaf class with CQL
*     execution, asynchronous execution, batch operations, keyspace
*     and table management, data operations, lightweight transactions,
*     UDTs, materialized views, secondary indexes, consistency level
*     and tracing control, cluster topology, UDF/UDA, and paged
*     execution
*   - version-gated method declarations for materialized views (3.0+),
*     UDF/UDA (2.2+), virtual tables (4.0+), vector search (5.0+),
*     and audit logging (4.0+)
*
*   Cassandra is a wide-column / partitioned-row store with a SQL-like
* query language (CQL). Unlike SQL back-ends it has no JOIN support, no
* OFFSET clause (paging proceeds via an opaque paging state token), and
* its schema introspection lives under `system_schema.*` rather than
* `INFORMATION_SCHEMA`. The connection surface mirrors the underlying
* DataStax C driver (CassSession, CassStatement, CassFuture, CassResult)
* rather than any relational SQL connection idiom.
*
*   LAYER DIAGRAM:
*     DCassandraConnection (this file)
*       -> DDatabaseConnection<DCassandraConnection,
*                              DDatabaseType::cassandra>
*         -> DConnectionTemplate<DCassandraConnection,
*                                DDatabaseType::cassandra>
*           -> DConnection<DCassandraConnection>
*
*   PORTABILITY:
*   This header requires C++17 or later. It does not include the DataStax
* C driver header; the concrete _impl method definitions in cassandra.cpp
* include <cassandra.h>.
*
*   DETECTION:
*   Also carries this database's capability-detection traits and C++20 concepts
* (trailing sections), folded in from cassandra_traits.hpp and the matching
* *_concepts.hpp; detection now lives with the connection. Concepts gated on
* concept support.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/db/cpp/cassandra/cassandra.hpp"
*     using namespace djinterp::db;
*     DFieldType t = cassandra::cassandra_type_to_field_type(
*         cassandra::DCassandraType::bigint);
*     static_assert(!cassandra::is_cassandra_connection<int>::value, "");
*
*   Out of the stable set: a preview. DCassandraConnection and its configuration
* are declared, and no source defines the connection's operations yet, so a
* program that calls one compiles and does not link; a program uses the type
* mapping, the traits and the C++20 concepts. The connection's interface may
* change before its operations have code.
*
* OPTIONS
* -------
*   DCassandraConnectConfig, which a connection will take: the contact points,
* the local data center, the default keyspace, the consistency levels, the
* protocol version, compression, TLS, routing, speculative execution and the
* page size.
*
* CONFIGURATION
* -------------
*   C++17. Its capabilities read env_cassandra.h, whose detection a program asks
* for with D_CFG_ENV_USING_CASSANDRA and D_CFG_ENV_CASS_SERVER_VERSION
* (cfg_env_cassandra.h); the sections it gates are left out without it.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/modules/db/cpp/cassandra/cassandra.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.28
*                                                            revised: 2026.12.29
*******************************************************************************/

#ifndef DJINTERP_DB_CASSANDRA_HPP
#define DJINTERP_DB_CASSANDRA_HPP 1

// djinterp
#include "../../../../env/env.h"  // D_ENV_LANG_IS_CPP17_OR_HIGHER: the floor

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <chrono>    // std::chrono::milliseconds
#include <optional>  // std::optional
#include <string>    // std::string
#include <vector>    // std::vector
// djinterp
#include "../../../../cpp/djinterp.hpp"           // framework root
#include "../db_common.hpp"                       // NS_CASSANDRA
#include "../../../../cpp/meta/type_utility.hpp"  // clean_t, DSelf
#include "../../env/cassandra/env_cassandra.h"    // D_ENV_CASSANDRA_*
#include "../database_connection.hpp"             // DDatabaseConnection,
                                                  // DConnectionConfig,
                                                  // DDatabaseType
#include "./cassandra_codes.hpp"                  // its enums' values
// re_std
#include "../../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint16_t,
                                                          // uint32_t, uint8_t


NS_DJINTERP
NS_DB
NS_CASSANDRA


//==============================================================================
// 1.  CASSANDRA NATIVE CQL TYPE ENUMERATION
//==============================================================================
// Cassandra identifies every column value by a CQL native type. These are
// returned by the DataStax driver as CASS_VALUE_TYPE_* enumerators and are
// also recorded under system_schema.columns. The enumerators below mirror
// those wire types at the djinterp abstraction layer.

// DCassandraType
//   enumeration: native CQL data types.
enum class DCassandraType : re_std::uint16_t
{
    // -----------------------------------------------------------------
    // none / missing
    // -----------------------------------------------------------------
    none         = 0x00,

    // -----------------------------------------------------------------
    // scalar types
    // -----------------------------------------------------------------
    ascii        = 0x01,    // US-ASCII text
    bigint       = 0x02,    // 64-bit signed integer
    blob         = 0x03,    // arbitrary bytes
    boolean      = 0x04,    // true / false
    counter      = 0x05,    // distributed 64-bit counter
    date         = 0x06,    // date (no time)
    decimal      = 0x07,    // arbitrary-precision decimal
    double_      = 0x08,    // 64-bit IEEE-754
    duration     = 0x09,    // months / days / nanoseconds tuple
    float_       = 0x0A,    // 32-bit IEEE-754
    inet         = 0x0B,    // IPv4 or IPv6 address
    int_         = 0x0C,    // 32-bit signed integer
    smallint     = 0x0D,    // 16-bit signed integer
    text         = 0x0E,    // UTF-8 text (alias varchar)
    time         = 0x0F,    // time of day (no date)
    timestamp    = 0x10,    // milliseconds since UNIX epoch
    timeuuid     = 0x11,    // type-1 UUID
    tinyint      = 0x12,    // 8-bit signed integer
    uuid         = 0x13,    // type-4 UUID
    varint       = 0x14,    // arbitrary-precision integer

    // -----------------------------------------------------------------
    // collection types
    // -----------------------------------------------------------------
    list         = 0x20,    // ordered, possibly non-unique
    set          = 0x21,    // unordered, unique
    map          = 0x22,    // key -> value mapping
    tuple        = 0x23,    // heterogeneous fixed-size tuple
    frozen       = 0x24,    // immutable wrapper marker
    udt          = 0x25,    // user-defined type instance

    // -----------------------------------------------------------------
    // Cassandra 5.0+ vector search
    // -----------------------------------------------------------------
    vector       = 0x30,    // fixed-dimension float vector

    // -----------------------------------------------------------------
    // sentinel: not a recognised type
    // -----------------------------------------------------------------
    unknown      = 0xFF
};


//==============================================================================
// 2.  CASSANDRA-TYPE-TO-FIELD_TYPE MAPPING
//==============================================================================

// cassandra_type_to_field_type
//   function: maps a Cassandra native type to the generic djinterp
// DFieldType. Composite types (list, set, map, tuple, udt, vector)
// have no single field-level mapping at this layer and resolve to
// DFieldType::array or DFieldType::custom.
inline
DFieldType cassandra_type_to_field_type(
    DCassandraType _type
) noexcept
{
    switch (_type)
    {
        case DCassandraType::none:
            return DFieldType::null;

        case DCassandraType::ascii:
        case DCassandraType::text:
            return DFieldType::string;

        case DCassandraType::tinyint:
        case DCassandraType::smallint:
        case DCassandraType::int_:
            return DFieldType::integer;

        case DCassandraType::bigint:
        case DCassandraType::counter:
        case DCassandraType::varint:
            return DFieldType::big_integer;

        case DCassandraType::float_:
        case DCassandraType::double_:
            return DFieldType::floating_point;

        case DCassandraType::decimal:
            return DFieldType::decimal;

        case DCassandraType::boolean:
            return DFieldType::boolean;

        case DCassandraType::blob:
            return DFieldType::binary;

        case DCassandraType::date:
            return DFieldType::date;

        case DCassandraType::time:
            return DFieldType::time;

        case DCassandraType::timestamp:
            return DFieldType::timestamp;

        case DCassandraType::uuid:
        case DCassandraType::timeuuid:
            return DFieldType::uuid;

        case DCassandraType::inet:
            // IPv4 / IPv6 addresses arrive textually after the driver
            // formats them; expose as string.
            return DFieldType::string;

        case DCassandraType::duration:
            // duration is a (months, days, nanos) triplet without a
            // single field-level analogue.
            return DFieldType::custom;

        case DCassandraType::list:
        case DCassandraType::set:
        case DCassandraType::vector:
            return DFieldType::array;

        case DCassandraType::map:
        case DCassandraType::tuple:
        case DCassandraType::frozen:
        case DCassandraType::udt:
            return DFieldType::custom;

        case DCassandraType::unknown:
        default:
            return DFieldType::custom;
    }
}

// DCassandraTypeName
//   struct: a name cassandra_type_from_name reads, and the
// DCassandraType it names.
struct DCassandraTypeName
{
    const char*    m_name;  // the name
    DCassandraType m_type;  // what it names
};

// cassandra_type_names
//   constant: the names cassandra_type_from_name matches whole.
inline constexpr DCassandraTypeName cassandra_type_names[] =
{
    { "ascii",      DCassandraType::ascii },
    { "bigint",     DCassandraType::bigint },
    { "blob",       DCassandraType::blob },
    { "boolean",    DCassandraType::boolean },
    { "counter",    DCassandraType::counter },
    { "date",       DCassandraType::date },
    { "decimal",    DCassandraType::decimal },
    { "double",     DCassandraType::double_ },
    { "duration",   DCassandraType::duration },
    { "float",      DCassandraType::float_ },
    { "inet",       DCassandraType::inet },
    { "int",        DCassandraType::int_ },
    { "smallint",   DCassandraType::smallint },
    { "text",       DCassandraType::text },
    { "varchar",    DCassandraType::text },
    { "time",       DCassandraType::time },
    { "timestamp",  DCassandraType::timestamp },
    { "timeuuid",   DCassandraType::timeuuid },
    { "tinyint",    DCassandraType::tinyint },
    { "uuid",       DCassandraType::uuid },
    { "varint",     DCassandraType::varint }
};

// cassandra_type_prefixes
//   constant: the keywords cassandra_type_from_name matches at the start of a
// name, once no whole name has matched.
inline constexpr DCassandraTypeName cassandra_type_prefixes[] =
{
    { "list",       DCassandraType::list },
    { "set",        DCassandraType::set },
    { "map",        DCassandraType::map },
    { "tuple",      DCassandraType::tuple },
    { "frozen",     DCassandraType::frozen },
    { "vector",     DCassandraType::vector }
};

// cassandra_type_from_name
//   function: maps the CQL type name ("ascii", "bigint", ...) to
// DCassandraType. Collection types are recognised by their outer
// keyword only; the element types are not parsed here.
inline
DCassandraType cassandra_type_from_name(
    const std::string& _name
) noexcept
{
    for (const DCassandraTypeName& entry : cassandra_type_names)
    {
        if (_name == entry.m_name)
        {
            return entry.m_type;
        }
    }

    for (const DCassandraTypeName& entry : cassandra_type_prefixes)
    {
        if (_name.rfind(entry.m_name, 0) == 0)
        {
            return entry.m_type;
        }
    }

    return DCassandraType::unknown;
}

// field_type_to_cassandra_native
//   function: returns the closest Cassandra native CQL type name for a
// given DFieldType. Used by the table layer when generating column
// definitions.
inline
const char* field_type_to_cassandra_native(
    DFieldType _type
) noexcept
{
    switch (_type)
    {
        case DFieldType::null:           return "text";
        case DFieldType::boolean:        return "boolean";
        case DFieldType::integer:        return "int";
        case DFieldType::big_integer:    return "bigint";
        case DFieldType::floating_point: return "double";
        case DFieldType::decimal:        return "decimal";
        case DFieldType::string:         return "text";
        case DFieldType::binary:         return "blob";
        case DFieldType::date:           return "date";
        case DFieldType::time:           return "time";
        case DFieldType::datetime:       return "timestamp";
        case DFieldType::timestamp:      return "timestamp";
        case DFieldType::json:           return "text";
        case DFieldType::xml:            return "text";
        case DFieldType::uuid:           return "uuid";
        case DFieldType::array:          return "list<text>";
        case DFieldType::custom:
        default:                         return "text";
    }
}


//==============================================================================
// 3.  FEATURE SUPPORT (compile-time, version-gated)
//==============================================================================

// cassandra_type_support
//   struct: compile-time native CQL type availability flags gated by
// D_ENV_CASSANDRA_* macros. Scalar / collection types have been stable
// since the 2.0 era; the more recent additions (duration since 3.10,
// vector since 5.0) are reported behind their own gates.
struct cassandra_type_support
{
#if D_ENV_CASSANDRA_DETECTED

    // core scalars (all supported releases)
    static constexpr bool has_ascii        = true;
    static constexpr bool has_bigint       = true;
    static constexpr bool has_blob         = true;
    static constexpr bool has_boolean      = true;
    static constexpr bool has_counter      = true;
    static constexpr bool has_decimal      = true;
    static constexpr bool has_double       = true;
    static constexpr bool has_float        = true;
    static constexpr bool has_inet         = true;
    static constexpr bool has_int          = true;
    static constexpr bool has_text         = true;
    static constexpr bool has_timestamp    = true;
    static constexpr bool has_uuid         = true;
    static constexpr bool has_timeuuid     = true;
    static constexpr bool has_varint       = true;

    // newer fixed-width integers (2.2+)
    static constexpr bool has_tinyint      = true;
    static constexpr bool has_smallint     = true;

    // calendar types (2.2+)
    static constexpr bool has_date         = true;
    static constexpr bool has_time         = true;

    // collections
    static constexpr bool has_list         = true;
    static constexpr bool has_set          = true;
    static constexpr bool has_map          = true;
    static constexpr bool has_tuple        = true;
    static constexpr bool has_frozen       = true;

    // duration (3.10+)
    static constexpr bool has_duration =
    #if D_ENV_CASSANDRA_HAS_DURATION
        true;
    #else
        false;
    #endif

    // user-defined types (2.1+)
    static constexpr bool has_udt =
    #if D_ENV_CASSANDRA_HAS_UDT
        true;
    #else
        false;
    #endif

    // vector (5.0+)
    static constexpr bool has_vector =
    #if D_ENV_CASSANDRA_HAS_VECTOR
        true;
    #else
        false;
    #endif

#else
    static constexpr bool has_ascii        = false;
    static constexpr bool has_bigint       = false;
    static constexpr bool has_blob         = false;
    static constexpr bool has_boolean      = false;
    static constexpr bool has_counter      = false;
    static constexpr bool has_decimal      = false;
    static constexpr bool has_double       = false;
    static constexpr bool has_float        = false;
    static constexpr bool has_inet         = false;
    static constexpr bool has_int          = false;
    static constexpr bool has_text         = false;
    static constexpr bool has_timestamp    = false;
    static constexpr bool has_uuid         = false;
    static constexpr bool has_timeuuid     = false;
    static constexpr bool has_varint       = false;
    static constexpr bool has_tinyint      = false;
    static constexpr bool has_smallint     = false;
    static constexpr bool has_date         = false;
    static constexpr bool has_time         = false;
    static constexpr bool has_list         = false;
    static constexpr bool has_set          = false;
    static constexpr bool has_map          = false;
    static constexpr bool has_tuple        = false;
    static constexpr bool has_frozen       = false;
    static constexpr bool has_duration     = false;
    static constexpr bool has_udt          = false;
    static constexpr bool has_vector       = false;
#endif  // D_ENV_CASSANDRA_DETECTED
};

// cassandra_feature_support
//   struct: compile-time server feature availability flags.
struct cassandra_feature_support
{
#if D_ENV_CASSANDRA_DETECTED

    // protocol versions (the driver negotiates the highest supported)
    static constexpr bool has_protocol_v3 =
    #if D_ENV_CASSANDRA_HAS_PROTOCOL_V3
        true;
    #else
        false;
    #endif

    static constexpr bool has_protocol_v4 =
    #if D_ENV_CASSANDRA_HAS_PROTOCOL_V4
        true;
    #else
        false;
    #endif

    static constexpr bool has_protocol_v5 =
    #if D_ENV_CASSANDRA_HAS_PROTOCOL_V5
        true;
    #else
        false;
    #endif

    // batch (always available; modes vary)
    static constexpr bool has_batch        = true;
    static constexpr bool has_batch_logged = true;
    static constexpr bool has_batch_counter =
    #if D_ENV_CASSANDRA_HAS_COUNTERS
        true;
    #else
        false;
    #endif

    // lightweight transactions / Paxos (2.0+)
    static constexpr bool has_lwt =
    #if D_ENV_CASSANDRA_HAS_LWT
        true;
    #else
        false;
    #endif

    // materialized views (3.0+, experimental in 4.0+)
    static constexpr bool has_materialized_views =
    #if D_ENV_CASSANDRA_HAS_MATERIALIZED_VIEWS
        true;
    #else
        false;
    #endif

    // SASI indexes (3.4+, experimental)
    static constexpr bool has_sasi_indexes =
    #if D_ENV_CASSANDRA_HAS_SASI_INDEXES
        true;
    #else
        false;
    #endif

    // user-defined functions (2.2+)
    static constexpr bool has_udf =
    #if D_ENV_CASSANDRA_HAS_UDF
        true;
    #else
        false;
    #endif

    // user-defined aggregates (2.2+)
    static constexpr bool has_uda =
    #if D_ENV_CASSANDRA_HAS_UDA
        true;
    #else
        false;
    #endif

    // virtual tables (4.0+)
    static constexpr bool has_virtual_tables =
    #if D_ENV_CASSANDRA_HAS_VIRTUAL_TABLES
        true;
    #else
        false;
    #endif

    // audit logging (4.0+)
    static constexpr bool has_audit_logging =
    #if D_ENV_CASSANDRA_HAS_AUDIT_LOGGING
        true;
    #else
        false;
    #endif

    // vector search (5.0+)
    static constexpr bool has_vector_search =
    #if D_ENV_CASSANDRA_HAS_VECTOR
        true;
    #else
        false;
    #endif

    // counters
    static constexpr bool has_counters =
    #if D_ENV_CASSANDRA_HAS_COUNTERS
        true;
    #else
        false;
    #endif

    // wire compression (LZ4 / Snappy)
    static constexpr bool has_compression =
    #if D_ENV_CASSANDRA_HAS_COMPRESSION
        true;
    #else
        false;
    #endif

    // authentication (PlainText / DSE / Kerberos)
    static constexpr bool has_authentication =
    #if D_ENV_CASSANDRA_HAS_AUTH
        true;
    #else
        false;
    #endif

    // role-based access control (2.2+)
    static constexpr bool has_rbac =
    #if D_ENV_CASSANDRA_HAS_RBAC
        true;
    #else
        false;
    #endif

    // SSL / TLS
    static constexpr bool has_tls =
    #if D_ENV_CASSANDRA_HAS_TLS
        true;
    #else
        false;
    #endif

    // token-aware routing (driver-side load balancing)
    static constexpr bool has_token_aware =
    #if D_ENV_CASSANDRA_HAS_TOKEN_AWARE
        true;
    #else
        false;
    #endif

    // speculative execution
    static constexpr bool has_speculative_execution =
    #if D_ENV_CASSANDRA_HAS_SPECULATIVE_EXECUTION
        true;
    #else
        false;
    #endif

    // paging (paging state cursor)
    static constexpr bool has_paging       = true;

    // request tracing
    static constexpr bool has_tracing      = true;

#else
    static constexpr bool has_protocol_v3            = false;
    static constexpr bool has_protocol_v4            = false;
    static constexpr bool has_protocol_v5            = false;
    static constexpr bool has_batch                  = false;
    static constexpr bool has_batch_logged           = false;
    static constexpr bool has_batch_counter          = false;
    static constexpr bool has_lwt                    = false;
    static constexpr bool has_materialized_views     = false;
    static constexpr bool has_sasi_indexes           = false;
    static constexpr bool has_udf                    = false;
    static constexpr bool has_uda                    = false;
    static constexpr bool has_virtual_tables         = false;
    static constexpr bool has_audit_logging          = false;
    static constexpr bool has_vector_search          = false;
    static constexpr bool has_counters               = false;
    static constexpr bool has_compression            = false;
    static constexpr bool has_authentication         = false;
    static constexpr bool has_rbac                   = false;
    static constexpr bool has_tls                    = false;
    static constexpr bool has_token_aware            = false;
    static constexpr bool has_speculative_execution  = false;
    static constexpr bool has_paging                 = false;
    static constexpr bool has_tracing                = false;
#endif  // D_ENV_CASSANDRA_DETECTED
};


//==============================================================================
// 4.  CASSANDRA VERSION INFORMATION
//==============================================================================

// DCassandraVersionInfo
//   struct: compile-time version decomposition.
struct DCassandraVersionInfo
{
#if D_ENV_CASSANDRA_DETECTED
    static constexpr bool          detected = true;
    static constexpr re_std::uint32_t id       = D_ENV_CASSANDRA_VERSION_ID;
    static constexpr re_std::uint16_t major    = D_ENV_CASSANDRA_VERSION_MAJOR;
    static constexpr re_std::uint16_t minor    = D_ENV_CASSANDRA_VERSION_MINOR;
    static constexpr re_std::uint16_t patch    = D_ENV_CASSANDRA_VERSION_PATCH;
    static constexpr const char*   string   = D_ENV_CASSANDRA_VERSION_STRING;
#else
    static constexpr bool          detected = false;
    static constexpr re_std::uint32_t id       = 0;
    static constexpr re_std::uint16_t major    = 0;
    static constexpr re_std::uint16_t minor    = 0;
    static constexpr re_std::uint16_t patch    = 0;
    static constexpr const char*   string   = "not detected";
#endif

    // at_least
    //   function: returns true if the detected Cassandra version is at
    // least (major, minor, patch).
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
// 5.  CASSANDRA MODE / CONSISTENCY ENUMERATIONS
//==============================================================================

// DCassandraConsistencyLevel
//   enumeration: CQL request consistency levels.
enum class DCassandraConsistencyLevel : re_std::uint8_t
{
    any           = 0x00,
    one           = 0x01,
    two           = 0x02,
    three         = 0x03,
    quorum        = 0x04,
    all           = 0x05,
    local_quorum  = 0x06,
    each_quorum   = 0x07,
    serial        = 0x08,
    local_serial  = 0x09,
    local_one     = 0x0A
};

// DCassandraBatchType
//   enumeration: CQL batch dispatch type.
enum class DCassandraBatchType : re_std::uint8_t
{
    logged   = 0,       // atomic group
    unlogged = 1,       // best-effort group
    counter  = 2        // counter-only batch
};

// DCassandraProtocolVersion
//   enumeration: native protocol version negotiated with the
// coordinator. Values: cassandra_codes.hpp, 1.
enum class DCassandraProtocolVersion : re_std::uint8_t
{
    auto_negotiate = D_CASSANDRA_PROTOCOL_VERSION_AUTO_NEGOTIATE_V,
    v3             = D_CASSANDRA_PROTOCOL_VERSION_V3_V,
    v4             = D_CASSANDRA_PROTOCOL_VERSION_V4_V,
    v5             = D_CASSANDRA_PROTOCOL_VERSION_V5_V
};

// DCassandraCompression
//   enumeration: wire-level compression algorithm.
enum class DCassandraCompression : re_std::uint8_t
{
    none   = 0,
    lz4    = 1,
    snappy = 2
};


//==============================================================================
// 6.  CASSANDRA CONNECTION CONFIGURATION
//==============================================================================

// DCassandraConnectConfig
//   struct: Cassandra-specific connection configuration extending the
// generic DConnectionConfig with contact points, local data centre,
// default consistency, authentication, protocol version, compression,
// SSL/TLS, token-aware routing, and speculative execution.
struct DCassandraConnectConfig
{
    DConnectionConfig             m_base;

    // contact points — seed nodes the driver bootstraps against.
    std::vector<std::string>      m_contact_points;

    // local data centre (for DC-aware load balancing).
    std::string                   m_local_dc;

    // default keyspace to USE on session start.
    std::string                   m_default_keyspace;

    // default request consistency.
    DCassandraConsistencyLevel   m_default_consistency;

    // default serial consistency for LWT.
    DCassandraConsistencyLevel   m_default_serial_consistency;

    // native protocol version preference.
    DCassandraProtocolVersion    m_protocol_version;

    // wire compression.
    DCassandraCompression         m_compression;

    // SSL/TLS — when enabled the driver verifies the peer using
    // base.m_ssl_ca / base.m_ssl_cert / base.m_ssl_key.
    bool                          m_enable_tls;

    // load balancing
    bool                          m_enable_token_aware_routing;
    bool                          m_enable_latency_aware_routing;

    // speculative execution (issues an extra request when the first is
    // slow).
    bool                          m_enable_speculative_execution;
    int                           m_speculative_max_executions;
    std::chrono::milliseconds     m_speculative_delay;

    // request paging default page size.
    int                           m_default_page_size;

    // request timeout (separate from connect_timeout in base).
    std::chrono::milliseconds     m_request_timeout;

    // connection pool tuning
    int                           m_core_connections_per_host;
    int                           m_max_connections_per_host;

    DCassandraConnectConfig()
        : m_default_consistency(DCassandraConsistencyLevel::local_quorum)
        , m_default_serial_consistency(
              DCassandraConsistencyLevel::local_serial)
        , m_protocol_version(DCassandraProtocolVersion::auto_negotiate)
        , m_compression(DCassandraCompression::lz4)
        , m_enable_tls(false)
        , m_enable_token_aware_routing(true)
        , m_enable_latency_aware_routing(false)
        , m_enable_speculative_execution(false)
        , m_speculative_max_executions(2)
        , m_speculative_delay(std::chrono::milliseconds(500))
        , m_default_page_size(5000)
        , m_request_timeout(std::chrono::milliseconds(12000))
        , m_core_connections_per_host(1)
        , m_max_connections_per_host(2)
    {
        m_base.m_host = "localhost";
        m_base.m_port = 9042;
    }

    explicit DCassandraConnectConfig(const DConnectionConfig& _base)
        : m_base(_base)
        , m_default_consistency(DCassandraConsistencyLevel::local_quorum)
        , m_default_serial_consistency(
              DCassandraConsistencyLevel::local_serial)
        , m_protocol_version(DCassandraProtocolVersion::auto_negotiate)
        , m_compression(DCassandraCompression::lz4)
        , m_enable_tls(false)
        , m_enable_token_aware_routing(true)
        , m_enable_latency_aware_routing(false)
        , m_enable_speculative_execution(false)
        , m_speculative_max_executions(2)
        , m_speculative_delay(std::chrono::milliseconds(500))
        , m_default_page_size(5000)
        , m_request_timeout(std::chrono::milliseconds(12000))
        , m_core_connections_per_host(1)
        , m_max_connections_per_host(2)
    {
        if (m_base.m_port == 0)
        {
            m_base.m_port = 9042;
        }
    }
};


//==============================================================================
// 7.  CASSANDRA CONNECTION
//==============================================================================

// DCassandraConnection
//   class: concrete Cassandra connection implementation via the DataStax
// C driver (or equivalent). This is the CRTP leaf class; _impl methods
// are defined in cassandra.cpp which includes <cassandra.h>.
//
// Usage:
//   DCassandraConnection conn;
//   conn.connect(DCassandraConnectConfig{...});
//   conn.use_keyspace("app");
//   row r = { {"id", value{re_std::int64_t{1}}},
//             {"name", value{std::string{"teer"}}} };
//   conn.insert_row("app", "users", r);
//   auto rows = conn.select_rows("SELECT * FROM users WHERE id=1");
class DCassandraConnection
    : public DDatabaseConnection<DCassandraConnection,
                                 DDatabaseType::cassandra>
{
public:
    using base_type       = DDatabaseConnection<
        DCassandraConnection, DDatabaseType::cassandra>;
    using type_support    = cassandra_type_support;
    using feature_support = cassandra_feature_support;
    using version_info    = DCassandraVersionInfo;

    // paged_result
    //   type: one page of rows plus an opaque paging state cursor
    // (empty optional indicates the final page).
    using paged_result    = std::pair<DResultRows,
                                      std::optional<std::string>>;

    DCassandraConnection()
        : base_type()
    {}

    explicit DCassandraConnection(const DConnectionConfig& _config)
        : base_type(_config)
    {}

    explicit DCassandraConnection(
            const DCassandraConnectConfig& _config
        )
        : base_type(_config.m_base),
          m_cassandra_config(_config)
    {}

    ~DCassandraConnection() = default;

    // disable copying
    DCassandraConnection(
        const DCassandraConnection&
    ) = delete;
    DCassandraConnection& operator=(
        const DCassandraConnection&
    ) = delete;

    // enable moving
    DCassandraConnection(
        DCassandraConnection&&
    ) noexcept = default;
    DCassandraConnection& operator=(
        DCassandraConnection&&
    ) noexcept = default;

    // -----------------------------------------------------------------
    // CQL execution
    // -----------------------------------------------------------------

    // execute_cql
    //   function: executes a single CQL statement (DDL or DML) and
    // returns the result rows (empty for statements that produce none).
    D_NODISCARD DResult<DResultRows> execute_cql(
        const std::string& _cql
    )
    {
        return this->run_guarded(
            [this, &_cql]()
            {
                return self().execute_cql_impl(_cql);
            });
    }

    // prepare_cql
    //   function: prepares a CQL statement and returns an opaque
    // identifier usable with execute_prepared().
    D_NODISCARD DResult<std::string> prepare_cql(
        const std::string& _cql
    )
    {
        return this->run_guarded(
            [this, &_cql]()
            {
                return self().prepare_cql_impl(_cql);
            });
    }

    // execute_prepared
    //   function: executes a previously prepared statement with named
    // bind parameters.
    D_NODISCARD DResult<DResultRows> execute_prepared(
        const std::string&   _query_id,
        const DParameterMap& _params
    )
    {
        return this->run_guarded(
            [this, &_query_id, &_params]()
            {
                return self().execute_prepared_impl(_query_id, _params);
            });
    }

    // ping
    //   function: issues a no-op query against system.local to verify
    // liveness; returns true on success.
    bool ping() const
    {
        return self().ping_impl();
    }

    // -----------------------------------------------------------------
    // asynchronous execution
    // -----------------------------------------------------------------

    // async_execute
    //   function: submits a statement asynchronously and returns a
    // future identifier the caller can resolve later.
    D_NODISCARD DResult<std::string> async_execute(
        const std::string& _cql
    )
    {
        return this->run_guarded(
            [this, &_cql]()
            {
                return self().async_execute_impl(_cql);
            });
    }

    // async_prepare
    //   function: submits a prepare asynchronously and returns a
    // future identifier the caller can resolve later.
    D_NODISCARD DResult<std::string> async_prepare(
        const std::string& _cql
    )
    {
        return this->run_guarded(
            [this, &_cql]()
            {
                return self().async_prepare_impl(_cql);
            });
    }

    // -----------------------------------------------------------------
    // batch operations
    // -----------------------------------------------------------------

    // batch_start
    //   function: begins a batch of the given type. _type is one of
    // DCassandraBatchType values cast to int.
    D_NODISCARD DResult<void> batch_start(
        int _type
    )
    {
        return this->run_guarded(
            [this, _type]()
            {
                return self().batch_start_impl(_type);
            });
    }

    // batch_add
    //   function: appends a CQL statement to the pending batch.
    D_NODISCARD DResult<void> batch_add(
        const std::string& _cql
    )
    {
        return this->run_guarded(
            [this, &_cql]()
            {
                return self().batch_add_impl(_cql);
            });
    }

    // batch_execute
    //   function: dispatches the pending batch.
    D_NODISCARD DResult<DResultRows> batch_execute()
    {
        return this->run_guarded(
            [this]()
            {
                return self().batch_execute_impl();
            });
    }

    // batch_discard
    //   function: drops the pending batch without dispatching.
    D_NODISCARD DResult<void> batch_discard()
    {
        return this->run_guarded(
            [this]()
            {
                return self().batch_discard_impl();
            });
    }

    // -----------------------------------------------------------------
    // keyspace management
    // -----------------------------------------------------------------

    // create_keyspace
    //   function: CREATE KEYSPACE.
    D_NODISCARD DResult<bool> create_keyspace(
        const std::string& _name,
        const std::string& _replication_spec
    )
    {
        return this->run_guarded(
            [this, &_name, &_replication_spec]()
            {
                return self().create_keyspace_impl(_name, _replication_spec);
            });
    }

    // drop_keyspace
    //   function: DROP KEYSPACE.
    D_NODISCARD DResult<bool> drop_keyspace(
        const std::string& _name
    )
    {
        return this->run_guarded(
            [this, &_name]()
            {
                return self().drop_keyspace_impl(_name);
            });
    }

    // use_keyspace
    //   function: USE <keyspace> — sets the session's default
    // keyspace.
    D_NODISCARD DResult<void> use_keyspace(
        const std::string& _name
    )
    {
        return this->run_guarded(
            [this, &_name]()
            {
                return self().use_keyspace_impl(_name);
            });
    }

    // list_keyspaces
    //   function: queries system_schema.keyspaces.
    D_NODISCARD DResult<std::vector<std::string>> list_keyspaces() const
    {
        return this->ask_guarded(
            [this]()
            {
                return self().list_keyspaces_impl();
            });
    }

    // -----------------------------------------------------------------
    // table management
    // -----------------------------------------------------------------

    // create_table
    //   function: CREATE TABLE. _schema_spec is a CQL column-definition
    // fragment.
    D_NODISCARD DResult<bool> create_table(
        const std::string& _keyspace,
        const std::string& _table,
        const std::string& _schema_spec
    )
    {
        return this->run_guarded(
            [this, &_keyspace, &_table, &_schema_spec]()
            {
                return self().create_table_impl(_keyspace,
                                        _table,
                                        _schema_spec);
            });
    }

    // drop_table
    //   function: DROP TABLE.
    D_NODISCARD DResult<bool> drop_table(
        const std::string& _keyspace,
        const std::string& _table
    )
    {
        return this->run_guarded(
            [this, &_keyspace, &_table]()
            {
                return self().drop_table_impl(_keyspace, _table);
            });
    }

    // alter_table
    //   function: ALTER TABLE.
    D_NODISCARD DResult<bool> alter_table(
        const std::string& _keyspace,
        const std::string& _table,
        const std::string& _alter_spec
    )
    {
        return this->run_guarded(
            [this, &_keyspace, &_table, &_alter_spec]()
            {
                return self().alter_table_impl(_keyspace, _table, _alter_spec);
            });
    }

    // describe_table
    //   function: queries system_schema.tables / system_schema.columns
    // for the table description block.
    D_NODISCARD DResult<std::string> describe_table(
        const std::string& _keyspace,
        const std::string& _table
    ) const
    {
        return this->ask_guarded(
            [this, &_keyspace, &_table]()
            {
                return self().describe_table_impl(_keyspace, _table);
            });
    }

    // list_tables
    //   function: queries system_schema.tables for the given keyspace.
    D_NODISCARD DResult<std::vector<std::string>> list_tables(
        const std::string& _keyspace
    ) const
    {
        return this->ask_guarded(
            [this, &_keyspace]()
            {
                return self().list_tables_impl(_keyspace);
            });
    }

    // -----------------------------------------------------------------
    // data operations (CRUD)
    // -----------------------------------------------------------------

    // insert_row
    //   function: builds and executes an INSERT INTO from a row map.
    D_NODISCARD DResult<bool> insert_row(
        const std::string&  _keyspace,
        const std::string&  _table,
        const DRow&         _row
    )
    {
        return this->run_guarded(
            [this, &_keyspace, &_table, &_row]()
            {
                return self().insert_row_impl(_keyspace, _table, _row);
            });
    }

    // select_rows
    //   function: executes a SELECT and returns the result rows.
    D_NODISCARD DResult<DResultRows> select_rows(
        const std::string& _cql
    ) const
    {
        return this->ask_guarded(
            [this, &_cql]()
            {
                return self().select_rows_impl(_cql);
            });
    }

    // update_row
    //   function: builds and executes an UPDATE. _key carries the
    // primary key columns; _updates carries the non-key columns to
    // mutate.
    D_NODISCARD DResult<bool> update_row(
        const std::string&  _keyspace,
        const std::string&  _table,
        const DRow&         _key,
        const DRow&         _updates
    )
    {
        return this->run_guarded(
            [this, &_keyspace, &_table, &_key, &_updates]()
            {
                return self().update_row_impl(_keyspace,
                                      _table,
                                      _key,
                                      _updates);
            });
    }

    // delete_row
    //   function: builds and executes a DELETE.
    D_NODISCARD DResult<bool> delete_row(
        const std::string&  _keyspace,
        const std::string&  _table,
        const DRow&         _key
    )
    {
        return this->run_guarded(
            [this, &_keyspace, &_table, &_key]()
            {
                return self().delete_row_impl(_keyspace, _table, _key);
            });
    }

    // has_row
    //   function: returns true if a row matching the given key exists.
    D_NODISCARD DResult<bool> has_row(
        const std::string&  _keyspace,
        const std::string&  _table,
        const DRow&         _key
    ) const
    {
        return this->ask_guarded(
            [this, &_keyspace, &_table, &_key]()
            {
                return self().has_row_impl(_keyspace, _table, _key);
            });
    }

    // -----------------------------------------------------------------
    // lightweight transactions (LWT / Paxos)
    // -----------------------------------------------------------------

    // insert_if_not_exists
    //   function: INSERT ... IF NOT EXISTS. Returns false when an
    // existing row blocks the insert.
    D_NODISCARD DResult<bool> insert_if_not_exists(
        const std::string&  _keyspace,
        const std::string&  _table,
        const DRow&         _row
    )
    {
        return this->run_guarded(
            [this, &_keyspace, &_table, &_row]()
            {
                return self().insert_if_not_exists_impl(_keyspace,
                                                _table,
                                                _row);
            });
    }

    // update_if
    //   function: UPDATE ... IF <condition>. Returns false when the
    // condition fails.
    D_NODISCARD DResult<bool> update_if(
        const std::string&  _keyspace,
        const std::string&  _table,
        const DRow&         _key,
        const DRow&         _updates,
        const std::string&  _condition
    )
    {
        return this->run_guarded(
            [this, &_keyspace, &_table, &_key, &_updates, &_condition]()
            {
                return self().update_if_impl(_keyspace,
                                     _table,
                                     _key,
                                     _updates,
                                     _condition);
            });
    }

    // delete_if
    //   function: DELETE ... IF <condition>. Returns false when the
    // condition fails.
    D_NODISCARD DResult<bool> delete_if(
        const std::string&  _keyspace,
        const std::string&  _table,
        const DRow&         _key,
        const std::string&  _condition
    )
    {
        return this->run_guarded(
            [this, &_keyspace, &_table, &_key, &_condition]()
            {
                return self().delete_if_impl(_keyspace,
                                     _table,
                                     _key,
                                     _condition);
            });
    }

    // -----------------------------------------------------------------
    // user-defined types (UDT)
    // -----------------------------------------------------------------

    // create_type
    //   function: CREATE TYPE.
    D_NODISCARD DResult<bool> create_type(
        const std::string& _keyspace,
        const std::string& _type_def
    )
    {
        return this->run_guarded(
            [this, &_keyspace, &_type_def]()
            {
                return self().create_type_impl(_keyspace, _type_def);
            });
    }

    // drop_type
    //   function: DROP TYPE.
    D_NODISCARD DResult<bool> drop_type(
        const std::string& _keyspace,
        const std::string& _type_name
    )
    {
        return this->run_guarded(
            [this, &_keyspace, &_type_name]()
            {
                return self().drop_type_impl(_keyspace, _type_name);
            });
    }

    // alter_type
    //   function: ALTER TYPE.
    D_NODISCARD DResult<bool> alter_type(
        const std::string& _keyspace,
        const std::string& _type_name,
        const std::string& _alter_spec
    )
    {
        return this->run_guarded(
            [this, &_keyspace, &_type_name, &_alter_spec]()
            {
                return self().alter_type_impl(_keyspace,
                                      _type_name,
                                      _alter_spec);
            });
    }

    // -----------------------------------------------------------------
    // materialized views
    // -----------------------------------------------------------------

    // create_materialized_view
    //   function: CREATE MATERIALIZED VIEW.
    D_NODISCARD DResult<bool> create_materialized_view(
        const std::string& _keyspace,
        const std::string& _view,
        const std::string& _base_table,
        const std::string& _definition
    )
    {
        return this->run_guarded(
            [this, &_keyspace, &_view, &_base_table, &_definition]()
            {
                return self().create_materialized_view_impl(_keyspace,
                                                    _view,
                                                    _base_table,
                                                    _definition);
            });
    }

    // drop_materialized_view
    //   function: DROP MATERIALIZED VIEW.
    D_NODISCARD DResult<bool> drop_materialized_view(
        const std::string& _keyspace,
        const std::string& _view
    )
    {
        return this->run_guarded(
            [this, &_keyspace, &_view]()
            {
                return self().drop_materialized_view_impl(_keyspace, _view);
            });
    }

    // -----------------------------------------------------------------
    // secondary indexes
    // -----------------------------------------------------------------

    // create_index
    //   function: CREATE INDEX.
    D_NODISCARD DResult<bool> create_index(
        const std::string& _keyspace,
        const std::string& _table,
        const std::string& _index_name,
        const std::string& _column
    )
    {
        return this->run_guarded(
            [this, &_keyspace, &_table, &_index_name, &_column]()
            {
                return self().create_index_impl(_keyspace,
                                        _table,
                                        _index_name,
                                        _column);
            });
    }

    // drop_index
    //   function: DROP INDEX.
    D_NODISCARD DResult<bool> drop_index(
        const std::string& _keyspace,
        const std::string& _index_name
    )
    {
        return this->run_guarded(
            [this, &_keyspace, &_index_name]()
            {
                return self().drop_index_impl(_keyspace, _index_name);
            });
    }

    // -----------------------------------------------------------------
    // consistency level and tracing
    // -----------------------------------------------------------------

    // set_consistency
    //   function: sets the request consistency level for subsequent
    // statements. _level is one of DCassandraConsistencyLevel values
    // cast to int.
    D_NODISCARD DResult<void> set_consistency(
        int _level
    )
    {
        return this->run_guarded(
            [this, _level]()
            {
                return self().set_consistency_impl(_level);
            });
    }

    // get_consistency
    //   function: returns the current request consistency level.
    int get_consistency() const
    {
        return self().get_consistency_impl();
    }

    // set_tracing
    //   function: enables / disables tracing for subsequent statements.
    D_NODISCARD DResult<void> set_tracing(
        bool _enabled
    )
    {
        return this->run_guarded(
            [this, _enabled]()
            {
                return self().set_tracing_impl(_enabled);
            });
    }

    // get_last_trace
    //   function: returns the trace events recorded for the most recent
    // traced statement.
    D_NODISCARD DResult<std::string> get_last_trace() const
    {
        return this->ask_guarded(
            [this]()
            {
                return self().get_last_trace_impl();
            });
    }

    // -----------------------------------------------------------------
    // cluster topology
    // -----------------------------------------------------------------

    // cluster_name
    //   function: returns the cluster name (system.local::cluster_name).
    std::string cluster_name() const
    {
        return self().cluster_name_impl();
    }

    // partitioner
    //   function: returns the partitioner (Murmur3Partitioner by
    // default).
    std::string partitioner() const
    {
        return self().partitioner_impl();
    }

    // local_node
    //   function: returns the coordinator node row from system.local.
    DRow local_node() const
    {
        return self().local_node_impl();
    }

    // peers
    //   function: returns the peer rows from system.peers.
    DResultRows peers() const
    {
        return self().peers_impl();
    }

    // -----------------------------------------------------------------
    // user-defined functions and aggregates (UDF / UDA)
    // -----------------------------------------------------------------

    // create_function
    //   function: CREATE FUNCTION.
    D_NODISCARD DResult<bool> create_function(
        const std::string& _keyspace,
        const std::string& _function_def
    )
    {
        return this->run_guarded(
            [this, &_keyspace, &_function_def]()
            {
                return self().create_function_impl(_keyspace, _function_def);
            });
    }

    // drop_function
    //   function: DROP FUNCTION.
    D_NODISCARD DResult<bool> drop_function(
        const std::string& _keyspace,
        const std::string& _function_name
    )
    {
        return this->run_guarded(
            [this, &_keyspace, &_function_name]()
            {
                return self().drop_function_impl(_keyspace, _function_name);
            });
    }

    // create_aggregate
    //   function: CREATE AGGREGATE.
    D_NODISCARD DResult<bool> create_aggregate(
        const std::string& _keyspace,
        const std::string& _aggregate_def
    )
    {
        return this->run_guarded(
            [this, &_keyspace, &_aggregate_def]()
            {
                return self().create_aggregate_impl(_keyspace,
                                            _aggregate_def);
            });
    }

    // drop_aggregate
    //   function: DROP AGGREGATE.
    D_NODISCARD DResult<bool> drop_aggregate(
        const std::string& _keyspace,
        const std::string& _aggregate_name
    )
    {
        return this->run_guarded(
            [this, &_keyspace, &_aggregate_name]()
            {
                return self().drop_aggregate_impl(_keyspace, _aggregate_name);
            });
    }

    // -----------------------------------------------------------------
    // paging
    // -----------------------------------------------------------------

    // execute_paged
    //   function: executes a SELECT with a paging-size hint; returns
    // the first page plus an opaque paging state continuation.
    D_NODISCARD DResult<paged_result> execute_paged(
        const std::string& _cql,
        int                _page_size
    ) const
    {
        return this->ask_guarded(
            [this, &_cql, _page_size]()
            {
                return self().execute_paged_impl(_cql, _page_size);
            });
    }

    // fetch_next_page
    //   function: continues a paged result by submitting a previously
    // returned paging state.
    D_NODISCARD DResult<paged_result> fetch_next_page(
        const std::string& _paging_state
    )
    {
        return this->run_guarded(
            [this, &_paging_state]()
            {
                return self().fetch_next_page_impl(_paging_state);
            });
    }

    // -----------------------------------------------------------------
    // feature queries (compile-time)
    // -----------------------------------------------------------------

    static constexpr
    bool supports_lwt() noexcept
    {
        return feature_support::has_lwt;
    }

    static constexpr
    bool supports_materialized_views() noexcept
    {
        return feature_support::has_materialized_views;
    }

    static constexpr
    bool supports_udf() noexcept
    {
        return feature_support::has_udf;
    }

    static constexpr
    bool supports_uda() noexcept
    {
        return feature_support::has_uda;
    }

    static constexpr
    bool supports_udt() noexcept
    {
        return type_support::has_udt;
    }

    static constexpr
    bool supports_virtual_tables() noexcept
    {
        return feature_support::has_virtual_tables;
    }

    static constexpr
    bool supports_vector_search() noexcept
    {
        return feature_support::has_vector_search;
    }

    static constexpr
    bool supports_audit_logging() noexcept
    {
        return feature_support::has_audit_logging;
    }

    static constexpr
    bool supports_compression() noexcept
    {
        return feature_support::has_compression;
    }

    static constexpr
    bool supports_authentication() noexcept
    {
        return feature_support::has_authentication;
    }

    static constexpr
    bool supports_tls() noexcept
    {
        return feature_support::has_tls;
    }

    static constexpr
    bool supports_protocol_v5() noexcept
    {
        return feature_support::has_protocol_v5;
    }

    // -----------------------------------------------------------------
    // data type mapping
    // -----------------------------------------------------------------

    static
    DFieldType map_type(
        DCassandraType _type
    ) noexcept
    {
        return cassandra_type_to_field_type(_type);
    }

    static
    DCassandraType type_from_name(
        const std::string& _name
    ) noexcept
    {
        return cassandra_type_from_name(_name);
    }

    static
    const char* native_type_name(
        DFieldType _type
    ) noexcept
    {
        return field_type_to_cassandra_native(_type);
    }

    // -----------------------------------------------------------------
    // Cassandra-specific configuration
    // -----------------------------------------------------------------

    // get_cassandra_config
    //   function: returns the Cassandra-specific configuration.
    const DCassandraConnectConfig& get_cassandra_config() const noexcept
    {
        return m_cassandra_config;
    }

    // set_cassandra_config
    //   function: replaces the Cassandra-specific configuration. Must
    // be called before connect().
    void set_cassandra_config(
        const DCassandraConnectConfig& _config
    )
    {
        m_cassandra_config = _config;
        this->m_config     = _config.m_base;
    }

    // -----------------------------------------------------------------
    // _impl methods (defined in cassandra.cpp)
    // -----------------------------------------------------------------

    DResult<void> connect_impl();
    void disconnect_impl();
    bool is_connected_impl() const;
    bool ping_impl() const;
    std::string get_server_version_impl() const;
    std::string get_last_error_impl() const;
    int get_last_error_code_impl() const;

    // CQL execution
    DResult<DResultRows> execute_cql_impl(
        const std::string& _cql
    );
    DResult<std::string> prepare_cql_impl(
        const std::string& _cql
    );
    DResult<DResultRows> execute_prepared_impl(
        const std::string&   _query_id,
        const DParameterMap& _params
    );

    // async
    DResult<std::string> async_execute_impl(
        const std::string& _cql
    );
    DResult<std::string> async_prepare_impl(
        const std::string& _cql
    );

    // batch
    DResult<void> batch_start_impl(
        int _type
    );
    DResult<void> batch_add_impl(
        const std::string& _cql
    );
    DResult<DResultRows> batch_execute_impl();
    DResult<void> batch_discard_impl();

    // keyspace
    DResult<bool> create_keyspace_impl(
        const std::string& _name,
        const std::string& _replication_spec
    );
    DResult<bool> drop_keyspace_impl(
        const std::string& _name
    );
    DResult<void> use_keyspace_impl(
        const std::string& _name
    );
    DResult<std::vector<std::string>> list_keyspaces_impl() const;

    // table
    DResult<bool> create_table_impl(
        const std::string& _keyspace,
        const std::string& _table,
        const std::string& _schema_spec
    );
    DResult<bool> drop_table_impl(
        const std::string& _keyspace,
        const std::string& _table
    );
    DResult<bool> alter_table_impl(
        const std::string& _keyspace,
        const std::string& _table,
        const std::string& _alter_spec
    );
    DResult<std::string> describe_table_impl(
        const std::string& _keyspace,
        const std::string& _table
    ) const;
    DResult<std::vector<std::string>> list_tables_impl(
        const std::string& _keyspace
    ) const;

    // CRUD
    DResult<bool> insert_row_impl(
        const std::string&  _keyspace,
        const std::string&  _table,
        const DRow&         _row
    );
    DResult<DResultRows> select_rows_impl(
        const std::string& _cql
    ) const;
    DResult<bool> update_row_impl(
        const std::string&  _keyspace,
        const std::string&  _table,
        const DRow&         _key,
        const DRow&         _updates
    );
    DResult<bool> delete_row_impl(
        const std::string&  _keyspace,
        const std::string&  _table,
        const DRow&         _key
    );
    DResult<bool> has_row_impl(
        const std::string&  _keyspace,
        const std::string&  _table,
        const DRow&         _key
    ) const;

    // LWT
    DResult<bool> insert_if_not_exists_impl(
        const std::string&  _keyspace,
        const std::string&  _table,
        const DRow&         _row
    );
    DResult<bool> update_if_impl(
        const std::string&  _keyspace,
        const std::string&  _table,
        const DRow&         _key,
        const DRow&         _updates,
        const std::string&  _condition
    );
    DResult<bool> delete_if_impl(
        const std::string&  _keyspace,
        const std::string&  _table,
        const DRow&         _key,
        const std::string&  _condition
    );

    // UDT
    DResult<bool> create_type_impl(
        const std::string& _keyspace,
        const std::string& _type_def
    );
    DResult<bool> drop_type_impl(
        const std::string& _keyspace,
        const std::string& _type_name
    );
    DResult<bool> alter_type_impl(
        const std::string& _keyspace,
        const std::string& _type_name,
        const std::string& _alter_spec
    );

    // materialized views
    DResult<bool> create_materialized_view_impl(
        const std::string& _keyspace,
        const std::string& _view,
        const std::string& _base_table,
        const std::string& _definition
    );
    DResult<bool> drop_materialized_view_impl(
        const std::string& _keyspace,
        const std::string& _view
    );

    // secondary indexes
    DResult<bool> create_index_impl(
        const std::string& _keyspace,
        const std::string& _table,
        const std::string& _index_name,
        const std::string& _column
    );
    DResult<bool> drop_index_impl(
        const std::string& _keyspace,
        const std::string& _index_name
    );

    // consistency / tracing
    DResult<void> set_consistency_impl(
        int _level
    );
    int get_consistency_impl() const;
    DResult<void> set_tracing_impl(
        bool _enabled
    );
    DResult<std::string> get_last_trace_impl() const;

    // topology
    std::string cluster_name_impl() const;
    std::string partitioner_impl() const;
    DRow local_node_impl() const;
    DResultRows peers_impl() const;

    // UDF / UDA
    DResult<bool> create_function_impl(
        const std::string& _keyspace,
        const std::string& _function_def
    );
    DResult<bool> drop_function_impl(
        const std::string& _keyspace,
        const std::string& _function_name
    );
    DResult<bool> create_aggregate_impl(
        const std::string& _keyspace,
        const std::string& _aggregate_def
    );
    DResult<bool> drop_aggregate_impl(
        const std::string& _keyspace,
        const std::string& _aggregate_name
    );

    // paging
    DResult<paged_result> execute_paged_impl(
        const std::string& _cql,
        int                _page_size
    ) const;
    DResult<paged_result> fetch_next_page_impl(
        const std::string& _paging_state
    );

    // -----------------------------------------------------------------
    // version-gated methods
    // -----------------------------------------------------------------

#if D_ENV_CASSANDRA_DETECTED

    #if D_ENV_CASSANDRA_HAS_MATERIALIZED_VIEWS
    // list_materialized_views
    //   function: queries system_schema.views. Available since
    // Cassandra 3.0.
    D_NODISCARD DResult<std::vector<std::string>> list_materialized_views(
        const std::string& _keyspace
    ) const;
    #endif

    #if D_ENV_CASSANDRA_HAS_VIRTUAL_TABLES
    // query_virtual_table
    //   function: queries a virtual table from system_views /
    // system_virtual_schema. Available since Cassandra 4.0.
    D_NODISCARD DResult<DResultRows> query_virtual_table(
        const std::string& _virtual_keyspace,
        const std::string& _virtual_table
    ) const;
    #endif

    #if D_ENV_CASSANDRA_HAS_VECTOR
    // ann_search
    //   function: vector approximate-nearest-neighbour search via the
    // ORDER BY <vector_col> ANN OF ... clause. Available since
    // Cassandra 5.0.
    D_NODISCARD DResult<DResultRows> ann_search(
        const std::string&        _keyspace,
        const std::string&        _table,
        const std::string&        _column,
        const std::vector<float>& _query_vector,
        int                       _limit
    ) const;
    #endif

    #if D_ENV_CASSANDRA_HAS_AUDIT_LOGGING
    // configure_audit_logging
    //   function: ALTER SYSTEM ... AUDIT — runtime audit-logging
    // configuration. Available since Cassandra 4.0.
    D_NODISCARD DResult<bool> configure_audit_logging(
        const std::string& _spec
    );
    #endif

#endif  // D_ENV_CASSANDRA_DETECTED

private:
    DCassandraConnectConfig m_cassandra_config;

    DCassandraConnection& self()
    {
        return *this;
    }

    const DCassandraConnection& self() const
    {
        return *this;
    }
};


//==============================================================================
// 8.  FORWARD DECLARATIONS
//==============================================================================

// DCassandraResultSetImpl
//   struct: forward declaration of the Cassandra result set
// implementation (wraps CassResult / CassIterator from the DataStax
// driver).
// forward declarations
struct DCassandraResultSetImpl;

// ===========================================================================
//                   CAPABILITY DETECTION (traits & concepts)
// ===========================================================================
//   Folded in from the former cassandra_traits.hpp / cassandra_concepts.hpp
// so detection lives with the connection it describes. Traits build at C++17;
// concepts appear under C++20.


//==============================================================================
// 9.  EXPRESSION DETECTORS
//==============================================================================

// -------------------------------------------------------------------------
// A.  CQL execution
// -------------------------------------------------------------------------

// cassandra_execute_cql_t
//   detector: execute_cql(const std::string&) method.
// wraps cass_session_execute() with a simple statement.
template<typename Type>
using cassandra_execute_cql_t = decltype(std::declval<Type&>().execute_cql(
                                    std::declval<const std::string&>()));

// cassandra_prepare_cql_t
//   detector: prepare_cql(const std::string&) method.
// wraps cass_session_prepare() — returns a handle to a prepared
// statement.
template<typename Type>
using cassandra_prepare_cql_t = decltype(std::declval<Type&>().prepare_cql(
                                    std::declval<const std::string&>()));

// cassandra_execute_prepared_t
//   detector: execute_prepared(query_id, params) method.
// executes a previously-prepared statement with a named parameter map.
template<typename Type>
using cassandra_execute_prepared_t =
    decltype(std::declval<Type&>().execute_prepared(
        std::declval<const std::string&>(),
        std::declval<const DParameterMap&>()));

// cassandra_ping_t
//   detector: ping() const method.
// issues a no-op statement against system.local to verify liveness.
template<typename Type>
using cassandra_ping_t = decltype(std::declval<const Type&>().ping());

// -------------------------------------------------------------------------
// B.  asynchronous execution
// -------------------------------------------------------------------------

// cassandra_async_execute_t
//   detector: async_execute(const std::string&) method.
// wraps cass_session_execute() returning a future-like handle.
template<typename Type>
using cassandra_async_execute_t = decltype(std::declval<Type&>().async_execute(
                                      std::declval<const std::string&>()));

// cassandra_async_prepare_t
//   detector: async_prepare(const std::string&) method.
// wraps cass_session_prepare() returning a future-like handle.
template<typename Type>
using cassandra_async_prepare_t = decltype(std::declval<Type&>().async_prepare(
                                      std::declval<const std::string&>()));

// -------------------------------------------------------------------------
// C.  batch operations
// -------------------------------------------------------------------------

// cassandra_batch_start_t
//   detector: batch_start(int) method.
// begins a batch (LOGGED / UNLOGGED / COUNTER).
template<typename Type>
using cassandra_batch_start_t = decltype(std::declval<Type&>().batch_start(
                                    std::declval<int>()));

// cassandra_batch_add_t
//   detector: batch_add(const std::string&) method.
// appends a CQL statement to the pending batch.
template<typename Type>
using cassandra_batch_add_t = decltype(std::declval<Type&>().batch_add(
                                  std::declval<const std::string&>()));

// cassandra_batch_execute_t
//   detector: batch_execute() method.
// dispatches the pending batch atomically (LOGGED) or as a best-effort
// group (UNLOGGED).
template<typename Type>
using cassandra_batch_execute_t =
    decltype(std::declval<Type&>().batch_execute());

// cassandra_batch_discard_t
//   detector: batch_discard() method.
// drops the pending batch without dispatching.
template<typename Type>
using cassandra_batch_discard_t =
    decltype(std::declval<Type&>().batch_discard());

// -------------------------------------------------------------------------
// D.  keyspace management
// -------------------------------------------------------------------------

// cassandra_create_keyspace_t
//   detector: create_keyspace(name, replication_spec) method.
// CREATE KEYSPACE — replication_spec is a CQL fragment such as
// {'class':'NetworkTopologyStrategy','dc1':3}.
template<typename Type>
using cassandra_create_keyspace_t =
    decltype(std::declval<Type&>().create_keyspace(
        std::declval<const std::string&>(),
        std::declval<const std::string&>()));

// cassandra_drop_keyspace_t
//   detector: drop_keyspace(name) method.
// DROP KEYSPACE.
template<typename Type>
using cassandra_drop_keyspace_t = decltype(std::declval<Type&>().drop_keyspace(
                                      std::declval<const std::string&>()));

// cassandra_use_keyspace_t
//   detector: use_keyspace(name) method.
// USE <keyspace> — sets the session's default keyspace.
template<typename Type>
using cassandra_use_keyspace_t = decltype(std::declval<Type&>().use_keyspace(
                                     std::declval<const std::string&>()));

// cassandra_list_keyspaces_t
//   detector: list_keyspaces() const method.
// queries system_schema.keyspaces.
template<typename Type>
using cassandra_list_keyspaces_t =
    decltype(std::declval<const Type&>().list_keyspaces());

// -------------------------------------------------------------------------
// E.  table management (schema)
// -------------------------------------------------------------------------

// cassandra_create_table_t
//   detector: create_table(keyspace, table, schema_spec) method.
// CREATE TABLE — schema_spec is a CQL column-definition fragment.
template<typename Type>
using cassandra_create_table_t = decltype(std::declval<Type&>().create_table(
                                     std::declval<const std::string&>(),
                                     std::declval<const std::string&>(),
                                     std::declval<const std::string&>()));

// cassandra_drop_table_t
//   detector: drop_table(keyspace, table) method.
// DROP TABLE.
template<typename Type>
using cassandra_drop_table_t = decltype(std::declval<Type&>().drop_table(
                                   std::declval<const std::string&>(),
                                   std::declval<const std::string&>()));

// cassandra_alter_table_t
//   detector: alter_table(keyspace, table, alter_spec) method.
// ALTER TABLE — adds/drops/renames columns or changes options.
template<typename Type>
using cassandra_alter_table_t = decltype(std::declval<Type&>().alter_table(
                                    std::declval<const std::string&>(),
                                    std::declval<const std::string&>(),
                                    std::declval<const std::string&>()));

// cassandra_describe_table_t
//   detector: describe_table(keyspace, table) const method.
// queries system_schema.tables + system_schema.columns.
template<typename Type>
using cassandra_describe_table_t =
    decltype(std::declval<const Type&>().describe_table(
        std::declval<const std::string&>(),
        std::declval<const std::string&>()));

// cassandra_list_tables_t
//   detector: list_tables(keyspace) const method.
// queries system_schema.tables for a keyspace.
template<typename Type>
using cassandra_list_tables_t =
    decltype(std::declval<const Type&>().list_tables(
        std::declval<const std::string&>()));

// -------------------------------------------------------------------------
// F.  data operations (CRUD)
// -------------------------------------------------------------------------

// cassandra_insert_row_t
//   detector: insert_row(keyspace, table, row) method.
// builds and executes an INSERT INTO from a row map.
template<typename Type>
using cassandra_insert_row_t = decltype(std::declval<Type&>().insert_row(
                                   std::declval<const std::string&>(),
                                   std::declval<const std::string&>(),
                                   std::declval<const DRow&>()));

// cassandra_select_rows_t
//   detector: select_rows(cql) const method.
// executes a SELECT and returns the result rows.
template<typename Type>
using cassandra_select_rows_t =
    decltype(std::declval<const Type&>().select_rows(
        std::declval<const std::string&>()));

// cassandra_update_row_t
//   detector: update_row(keyspace, table, key, updates) method.
// builds and executes an UPDATE.
template<typename Type>
using cassandra_update_row_t = decltype(std::declval<Type&>().update_row(
                                   std::declval<const std::string&>(),
                                   std::declval<const std::string&>(),
                                   std::declval<const DRow&>(),
                                   std::declval<const DRow&>()));

// cassandra_delete_row_t
//   detector: delete_row(keyspace, table, key) method.
// builds and executes a DELETE.
template<typename Type>
using cassandra_delete_row_t = decltype(std::declval<Type&>().delete_row(
                                   std::declval<const std::string&>(),
                                   std::declval<const std::string&>(),
                                   std::declval<const DRow&>()));

// cassandra_has_row_t
//   detector: has_row(keyspace, table, key) const method.
// SELECT COUNT(*) WHERE <key> — note Cassandra COUNTs are bounded.
template<typename Type>
using cassandra_has_row_t = decltype(std::declval<const Type&>().has_row(
                                std::declval<const std::string&>(),
                                std::declval<const std::string&>(),
                                std::declval<const DRow&>()));

// -------------------------------------------------------------------------
// G.  lightweight transactions (LWT / Paxos)
// -------------------------------------------------------------------------

// cassandra_insert_if_not_exists_t
//   detector: insert_if_not_exists(keyspace, table, row) method.
// INSERT ... IF NOT EXISTS (Paxos-coordinated).
template<typename Type>
using cassandra_insert_if_not_exists_t =
    decltype(std::declval<Type&>().insert_if_not_exists(
        std::declval<const std::string&>(),
        std::declval<const std::string&>(),
        std::declval<const DRow&>()));

// cassandra_update_if_t
//   detector: update_if(keyspace, table, key, updates, condition) method.
// UPDATE ... IF <condition>.
template<typename Type>
using cassandra_update_if_t = decltype(std::declval<Type&>().update_if(
                                  std::declval<const std::string&>(),
                                  std::declval<const std::string&>(),
                                  std::declval<const DRow&>(),
                                  std::declval<const DRow&>(),
                                  std::declval<const std::string&>()));

// cassandra_delete_if_t
//   detector: delete_if(keyspace, table, key, condition) method.
// DELETE ... IF <condition>.
template<typename Type>
using cassandra_delete_if_t = decltype(std::declval<Type&>().delete_if(
                                  std::declval<const std::string&>(),
                                  std::declval<const std::string&>(),
                                  std::declval<const DRow&>(),
                                  std::declval<const std::string&>()));

// -------------------------------------------------------------------------
// H.  user-defined types (UDT)
// -------------------------------------------------------------------------

// cassandra_create_type_t
//   detector: create_type(keyspace, type_def) method.
// CREATE TYPE.
template<typename Type>
using cassandra_create_type_t = decltype(std::declval<Type&>().create_type(
                                    std::declval<const std::string&>(),
                                    std::declval<const std::string&>()));

// cassandra_drop_type_t
//   detector: drop_type(keyspace, type_name) method.
// DROP TYPE.
template<typename Type>
using cassandra_drop_type_t = decltype(std::declval<Type&>().drop_type(
                                  std::declval<const std::string&>(),
                                  std::declval<const std::string&>()));

// cassandra_alter_type_t
//   detector: alter_type(keyspace, type_name, alter_spec) method.
// ALTER TYPE.
template<typename Type>
using cassandra_alter_type_t = decltype(std::declval<Type&>().alter_type(
                                   std::declval<const std::string&>(),
                                   std::declval<const std::string&>(),
                                   std::declval<const std::string&>()));

// -------------------------------------------------------------------------
// I.  materialized views
// -------------------------------------------------------------------------

// cassandra_create_mv_t
//   detector: create_materialized_view(keyspace, view, base_table,
// definition) method. CREATE MATERIALIZED VIEW.
template<typename Type>
using cassandra_create_mv_t =
    decltype(std::declval<Type&>().create_materialized_view(
        std::declval<const std::string&>(),
        std::declval<const std::string&>(),
        std::declval<const std::string&>(),
        std::declval<const std::string&>()));

// cassandra_drop_mv_t
//   detector: drop_materialized_view(keyspace, view) method.
// DROP MATERIALIZED VIEW.
template<typename Type>
using cassandra_drop_mv_t =
    decltype(std::declval<Type&>().drop_materialized_view(
        std::declval<const std::string&>(),
        std::declval<const std::string&>()));

// -------------------------------------------------------------------------
// J.  secondary indexes
// -------------------------------------------------------------------------

// cassandra_create_index_t
//   detector: create_index(keyspace, table, index_name, column) method.
// CREATE INDEX.
template<typename Type>
using cassandra_create_index_t = decltype(std::declval<Type&>().create_index(
                                     std::declval<const std::string&>(),
                                     std::declval<const std::string&>(),
                                     std::declval<const std::string&>(),
                                     std::declval<const std::string&>()));

// cassandra_drop_index_t
//   detector: drop_index(keyspace, index_name) method.
// DROP INDEX.
template<typename Type>
using cassandra_drop_index_t = decltype(std::declval<Type&>().drop_index(
                                   std::declval<const std::string&>(),
                                   std::declval<const std::string&>()));

// -------------------------------------------------------------------------
// K.  consistency level and tracing
// -------------------------------------------------------------------------

// cassandra_set_consistency_t
//   detector: set_consistency(int) method.
// sets the request consistency level (ANY / ONE / QUORUM /
// LOCAL_QUORUM / ALL / etc.).
template<typename Type>
using cassandra_set_consistency_t =
    decltype(std::declval<Type&>().set_consistency(
        std::declval<int>()));

// cassandra_get_consistency_t
//   detector: get_consistency() const method.
// returns the current consistency level.
template<typename Type>
using cassandra_get_consistency_t =
    decltype(std::declval<const Type&>().get_consistency());

// cassandra_set_tracing_t
//   detector: set_tracing(bool) method.
// enables/disables request tracing for subsequent statements.
template<typename Type>
using cassandra_set_tracing_t = decltype(std::declval<Type&>().set_tracing(
                                    std::declval<bool>()));

// cassandra_get_trace_t
//   detector: get_last_trace() const method.
// returns the trace events for the most recent traced statement.
template<typename Type>
using cassandra_get_trace_t =
    decltype(std::declval<const Type&>().get_last_trace());

// -------------------------------------------------------------------------
// L.  cluster topology
// -------------------------------------------------------------------------

// cassandra_cluster_name_t
//   detector: cluster_name() const method.
// queries system.local for the cluster name.
template<typename Type>
using cassandra_cluster_name_t =
    decltype(std::declval<const Type&>().cluster_name());

// cassandra_partitioner_t
//   detector: partitioner() const method.
// returns the configured partitioner (Murmur3Partitioner by default).
template<typename Type>
using cassandra_partitioner_t =
    decltype(std::declval<const Type&>().partitioner());

// cassandra_local_node_t
//   detector: local_node() const method.
// returns details of the coordinator node from system.local.
template<typename Type>
using cassandra_local_node_t =
    decltype(std::declval<const Type&>().local_node());

// cassandra_peers_t
//   detector: peers() const method.
// returns the peer nodes from system.peers.
template<typename Type>
using cassandra_peers_t = decltype(std::declval<const Type&>().peers());

// -------------------------------------------------------------------------
// M.  user-defined functions and aggregates (UDF / UDA)
// -------------------------------------------------------------------------

// cassandra_create_function_t
//   detector: create_function(keyspace, function_def) method.
// CREATE FUNCTION.
template<typename Type>
using cassandra_create_function_t =
    decltype(std::declval<Type&>().create_function(
        std::declval<const std::string&>(),
        std::declval<const std::string&>()));

// cassandra_drop_function_t
//   detector: drop_function(keyspace, function_name) method.
// DROP FUNCTION.
template<typename Type>
using cassandra_drop_function_t = decltype(std::declval<Type&>().drop_function(
                                      std::declval<const std::string&>(),
                                      std::declval<const std::string&>()));

// cassandra_create_aggregate_t
//   detector: create_aggregate(keyspace, aggregate_def) method.
// CREATE AGGREGATE.
template<typename Type>
using cassandra_create_aggregate_t =
    decltype(std::declval<Type&>().create_aggregate(
        std::declval<const std::string&>(),
        std::declval<const std::string&>()));

// cassandra_drop_aggregate_t
//   detector: drop_aggregate(keyspace, aggregate_name) method.
// DROP AGGREGATE.
template<typename Type>
using cassandra_drop_aggregate_t =
    decltype(std::declval<Type&>().drop_aggregate(
        std::declval<const std::string&>(),
        std::declval<const std::string&>()));

// -------------------------------------------------------------------------
// N.  paging
// -------------------------------------------------------------------------

// cassandra_execute_paged_t
//   detector: execute_paged(cql, page_size) const method.
// executes a SELECT with a paging-size hint; returns the first page
// plus an opaque paging state.
template<typename Type>
using cassandra_execute_paged_t =
    decltype(std::declval<const Type&>().execute_paged(
        std::declval<const std::string&>(),
        std::declval<int>()));

// cassandra_fetch_next_page_t
//   detector: fetch_next_page(paging_state) method.
// continues a paged result by submitting a previously-returned paging
// state.
template<typename Type>
using cassandra_fetch_next_page_t =
    decltype(std::declval<Type&>().fetch_next_page(
        std::declval<const std::string&>()));


//==============================================================================
// 10. TAGGED CAPABILITY TRAITS (struct-based)
//==============================================================================

// has_cassandra_cql_execution
//   trait: checks if type Type supports core CQL execution
// (execute_cql + prepare_cql + execute_prepared).
template<typename Type>
struct has_cassandra_cql_execution : djinterp::conjunction<
    is_detected<cassandra_execute_cql_t, clean_t<Type>>,
    is_detected<cassandra_prepare_cql_t, clean_t<Type>>,
    is_detected<cassandra_execute_prepared_t, clean_t<Type>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    constexpr bool has_cassandra_cql_execution_v =
        has_cassandra_cql_execution<clean_t<Type>>::value;
#endif

// has_cassandra_async
//   trait: checks if type Type supports asynchronous execution
// (async_execute + async_prepare).
template<typename Type>
struct has_cassandra_async : djinterp::conjunction<
    is_detected<cassandra_async_execute_t, clean_t<Type>>,
    is_detected<cassandra_async_prepare_t, clean_t<Type>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    constexpr bool has_cassandra_async_v =
        has_cassandra_async<clean_t<Type>>::value;
#endif

// has_cassandra_batch
//   trait: checks if type Type supports batch operations
// (batch_start + batch_add + batch_execute + batch_discard).
template<typename Type>
struct has_cassandra_batch : djinterp::conjunction<
    is_detected<cassandra_batch_start_t, clean_t<Type>>,
    is_detected<cassandra_batch_add_t, clean_t<Type>>,
    is_detected<cassandra_batch_execute_t, clean_t<Type>>,
    is_detected<cassandra_batch_discard_t, clean_t<Type>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    constexpr bool has_cassandra_batch_v =
        has_cassandra_batch<clean_t<Type>>::value;
#endif

// has_cassandra_keyspace_management
//   trait: checks if type Type supports keyspace management
// (create_keyspace + drop_keyspace + use_keyspace + list_keyspaces).
template<typename Type>
struct has_cassandra_keyspace_management : djinterp::conjunction<
    is_detected<cassandra_create_keyspace_t, clean_t<Type>>,
    is_detected<cassandra_drop_keyspace_t, clean_t<Type>>,
    is_detected<cassandra_use_keyspace_t, clean_t<Type>>,
    is_detected<cassandra_list_keyspaces_t, clean_t<Type>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    constexpr bool has_cassandra_keyspace_management_v =
        has_cassandra_keyspace_management<clean_t<Type>>::value;
#endif

// has_cassandra_table_management
//   trait: checks if type Type supports table management
// (create_table + drop_table + alter_table + describe_table +
// list_tables).
template<typename Type>
struct has_cassandra_table_management : djinterp::conjunction<
    is_detected<cassandra_create_table_t, clean_t<Type>>,
    is_detected<cassandra_drop_table_t, clean_t<Type>>,
    is_detected<cassandra_alter_table_t, clean_t<Type>>,
    is_detected<cassandra_describe_table_t, clean_t<Type>>,
    is_detected<cassandra_list_tables_t, clean_t<Type>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    constexpr bool has_cassandra_table_management_v =
        has_cassandra_table_management<clean_t<Type>>::value;
#endif

// has_cassandra_data_ops
//   trait: checks if type Type supports core data operations
// (insert_row + select_rows + update_row + delete_row + has_row).
template<typename Type>
struct has_cassandra_data_ops : djinterp::conjunction<
    is_detected<cassandra_insert_row_t, clean_t<Type>>,
    is_detected<cassandra_select_rows_t, clean_t<Type>>,
    is_detected<cassandra_update_row_t, clean_t<Type>>,
    is_detected<cassandra_delete_row_t, clean_t<Type>>,
    is_detected<cassandra_has_row_t, clean_t<Type>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    constexpr bool has_cassandra_data_ops_v =
        has_cassandra_data_ops<clean_t<Type>>::value;
#endif

// has_cassandra_lwt
//   trait: checks if type Type supports lightweight transactions
// (insert_if_not_exists + update_if + delete_if).
template<typename Type>
struct has_cassandra_lwt : djinterp::conjunction<
    is_detected<cassandra_insert_if_not_exists_t, clean_t<Type>>,
    is_detected<cassandra_update_if_t, clean_t<Type>>,
    is_detected<cassandra_delete_if_t, clean_t<Type>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    constexpr bool has_cassandra_lwt_v =
        has_cassandra_lwt<clean_t<Type>>::value;
#endif

// has_cassandra_udt
//   trait: checks if type Type supports user-defined types
// (create_type + drop_type + alter_type).
template<typename Type>
struct has_cassandra_udt : djinterp::conjunction<
    is_detected<cassandra_create_type_t, clean_t<Type>>,
    is_detected<cassandra_drop_type_t, clean_t<Type>>,
    is_detected<cassandra_alter_type_t, clean_t<Type>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    constexpr bool has_cassandra_udt_v =
        has_cassandra_udt<clean_t<Type>>::value;
#endif

// has_cassandra_materialized_views
//   trait: checks if type Type supports materialized views
// (create_materialized_view + drop_materialized_view).
template<typename Type>
struct has_cassandra_materialized_views : djinterp::conjunction<
    is_detected<cassandra_create_mv_t, clean_t<Type>>,
    is_detected<cassandra_drop_mv_t, clean_t<Type>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    constexpr bool has_cassandra_materialized_views_v =
        has_cassandra_materialized_views<clean_t<Type>>::value;
#endif

// has_cassandra_secondary_indexes
//   trait: checks if type Type supports secondary indexes
// (create_index + drop_index).
template<typename Type>
struct has_cassandra_secondary_indexes : djinterp::conjunction<
    is_detected<cassandra_create_index_t, clean_t<Type>>,
    is_detected<cassandra_drop_index_t, clean_t<Type>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    constexpr bool has_cassandra_secondary_indexes_v =
        has_cassandra_secondary_indexes<clean_t<Type>>::value;
#endif

// has_cassandra_consistency
//   trait: checks if type Type supports consistency level control
// (set_consistency + get_consistency).
template<typename Type>
struct has_cassandra_consistency : djinterp::conjunction<
    is_detected<cassandra_set_consistency_t, clean_t<Type>>,
    is_detected<cassandra_get_consistency_t, clean_t<Type>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    constexpr bool has_cassandra_consistency_v =
        has_cassandra_consistency<clean_t<Type>>::value;
#endif

// has_cassandra_tracing
//   trait: checks if type Type supports request tracing
// (set_tracing + get_last_trace).
template<typename Type>
struct has_cassandra_tracing : djinterp::conjunction<
    is_detected<cassandra_set_tracing_t, clean_t<Type>>,
    is_detected<cassandra_get_trace_t, clean_t<Type>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    constexpr bool has_cassandra_tracing_v =
        has_cassandra_tracing<clean_t<Type>>::value;
#endif

// has_cassandra_topology
//   trait: checks if type Type supports cluster topology queries
// (cluster_name + partitioner + local_node + peers).
template<typename Type>
struct has_cassandra_topology : djinterp::conjunction<
    is_detected<cassandra_cluster_name_t, clean_t<Type>>,
    is_detected<cassandra_partitioner_t, clean_t<Type>>,
    is_detected<cassandra_local_node_t, clean_t<Type>>,
    is_detected<cassandra_peers_t, clean_t<Type>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    constexpr bool has_cassandra_topology_v =
        has_cassandra_topology<clean_t<Type>>::value;
#endif

// has_cassandra_udf
//   trait: checks if type Type supports user-defined functions and
// aggregates (create_function + drop_function + create_aggregate +
// drop_aggregate).
template<typename Type>
struct has_cassandra_udf : djinterp::conjunction<
    is_detected<cassandra_create_function_t, clean_t<Type>>,
    is_detected<cassandra_drop_function_t, clean_t<Type>>,
    is_detected<cassandra_create_aggregate_t, clean_t<Type>>,
    is_detected<cassandra_drop_aggregate_t, clean_t<Type>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    constexpr bool has_cassandra_udf_v =
        has_cassandra_udf<clean_t<Type>>::value;
#endif

// has_cassandra_paging
//   trait: checks if type Type supports paged execution
// (execute_paged + fetch_next_page).
template<typename Type>
struct has_cassandra_paging : djinterp::conjunction<
    is_detected<cassandra_execute_paged_t, clean_t<Type>>,
    is_detected<cassandra_fetch_next_page_t, clean_t<Type>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    constexpr bool has_cassandra_paging_v =
        has_cassandra_paging<clean_t<Type>>::value;
#endif

// is_cassandra_connection
//   trait: compound trait verifying type Type implements a Cassandra
// connection interface (CQL execution + data ops + table management +
// topology).
template<typename Type>
struct is_cassandra_connection : djinterp::conjunction<
    has_cassandra_cql_execution<clean_t<Type>>,
    has_cassandra_data_ops<clean_t<Type>>,
    has_cassandra_table_management<clean_t<Type>>,
    has_cassandra_topology<clean_t<Type>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    constexpr bool is_cassandra_connection_v =
        is_cassandra_connection<clean_t<Type>>::value;
#endif


//==============================================================================
// 11. TAGLESS CAPABILITY TRAITS (constexpr bool)
//==============================================================================

// -------------------------------------------------------------------------
// A.  individual capability tags
// -------------------------------------------------------------------------

// cassandra_can_execute_cql
//   tagless trait: true if Type has execute_cql().
template<typename Type,
         typename = void>
constexpr bool cassandra_can_execute_cql = false;

template<typename Type>
constexpr bool cassandra_can_execute_cql<Type,
    std::void_t<cassandra_execute_cql_t<Type>>> = true;

// cassandra_can_prepare
//   tagless trait: true if Type has prepare_cql().
template<typename Type,
         typename = void>
constexpr bool cassandra_can_prepare = false;

template<typename Type>
constexpr bool cassandra_can_prepare<Type,
    std::void_t<cassandra_prepare_cql_t<Type>>> = true;

// cassandra_can_execute_prepared
//   tagless trait: true if Type has execute_prepared().
template<typename Type,
         typename = void>
constexpr bool cassandra_can_execute_prepared = false;

template<typename Type>
constexpr bool cassandra_can_execute_prepared<Type,
    std::void_t<cassandra_execute_prepared_t<Type>>> = true;

// cassandra_can_async_execute
//   tagless trait: true if Type has async_execute().
template<typename Type,
         typename = void>
constexpr bool cassandra_can_async_execute = false;

template<typename Type>
constexpr bool cassandra_can_async_execute<Type,
    std::void_t<cassandra_async_execute_t<Type>>> = true;

// cassandra_can_batch
//   tagless trait: true if Type has batch_start().
template<typename Type,
         typename = void>
constexpr bool cassandra_can_batch = false;

template<typename Type>
constexpr bool cassandra_can_batch<Type,
    std::void_t<cassandra_batch_start_t<Type>>> = true;

// cassandra_can_create_keyspace
//   tagless trait: true if Type has create_keyspace().
template<typename Type,
         typename = void>
constexpr bool cassandra_can_create_keyspace = false;

template<typename Type>
constexpr bool cassandra_can_create_keyspace<Type,
    std::void_t<cassandra_create_keyspace_t<Type>>> = true;

// cassandra_can_use_keyspace
//   tagless trait: true if Type has use_keyspace().
template<typename Type,
         typename = void>
constexpr bool cassandra_can_use_keyspace = false;

template<typename Type>
constexpr bool cassandra_can_use_keyspace<Type,
    std::void_t<cassandra_use_keyspace_t<Type>>> = true;

// cassandra_can_create_table
//   tagless trait: true if Type has create_table().
template<typename Type,
         typename = void>
constexpr bool cassandra_can_create_table = false;

template<typename Type>
constexpr bool cassandra_can_create_table<Type,
    std::void_t<cassandra_create_table_t<Type>>> = true;

// cassandra_can_insert_row
//   tagless trait: true if Type has insert_row().
template<typename Type,
         typename = void>
constexpr bool cassandra_can_insert_row = false;

template<typename Type>
constexpr bool cassandra_can_insert_row<Type,
    std::void_t<cassandra_insert_row_t<Type>>> = true;

// cassandra_can_select_rows
//   tagless trait: true if Type has select_rows().
template<typename Type,
         typename = void>
constexpr bool cassandra_can_select_rows = false;

template<typename Type>
constexpr bool cassandra_can_select_rows<Type,
    std::void_t<cassandra_select_rows_t<Type>>> = true;

// cassandra_can_lwt_insert
//   tagless trait: true if Type has insert_if_not_exists().
template<typename Type,
         typename = void>
constexpr bool cassandra_can_lwt_insert = false;

template<typename Type>
constexpr bool cassandra_can_lwt_insert<Type,
    std::void_t<cassandra_insert_if_not_exists_t<Type>>> = true;

// cassandra_can_create_type
//   tagless trait: true if Type has create_type().
template<typename Type,
         typename = void>
constexpr bool cassandra_can_create_type = false;

template<typename Type>
constexpr bool cassandra_can_create_type<Type,
    std::void_t<cassandra_create_type_t<Type>>> = true;

// cassandra_can_create_mv
//   tagless trait: true if Type has create_materialized_view().
template<typename Type,
         typename = void>
constexpr bool cassandra_can_create_mv = false;

template<typename Type>
constexpr bool cassandra_can_create_mv<Type,
    std::void_t<cassandra_create_mv_t<Type>>> = true;

// cassandra_can_create_index
//   tagless trait: true if Type has create_index().
template<typename Type,
         typename = void>
constexpr bool cassandra_can_create_index = false;

template<typename Type>
constexpr bool cassandra_can_create_index<Type,
    std::void_t<cassandra_create_index_t<Type>>> = true;

// cassandra_can_set_consistency
//   tagless trait: true if Type has set_consistency().
template<typename Type,
         typename = void>
constexpr bool cassandra_can_set_consistency = false;

template<typename Type>
constexpr bool cassandra_can_set_consistency<Type,
    std::void_t<cassandra_set_consistency_t<Type>>> = true;

// cassandra_can_trace
//   tagless trait: true if Type has set_tracing().
template<typename Type,
         typename = void>
constexpr bool cassandra_can_trace = false;

template<typename Type>
constexpr bool cassandra_can_trace<Type,
    std::void_t<cassandra_set_tracing_t<Type>>> = true;

// cassandra_can_topology_query
//   tagless trait: true if Type has cluster_name().
template<typename Type,
         typename = void>
constexpr bool cassandra_can_topology_query = false;

template<typename Type>
constexpr bool cassandra_can_topology_query<Type,
    std::void_t<cassandra_cluster_name_t<Type>>> = true;

// cassandra_can_create_function
//   tagless trait: true if Type has create_function().
template<typename Type,
         typename = void>
constexpr bool cassandra_can_create_function = false;

template<typename Type>
constexpr bool cassandra_can_create_function<Type,
    std::void_t<cassandra_create_function_t<Type>>> = true;

// cassandra_can_page
//   tagless trait: true if Type has execute_paged().
template<typename Type,
         typename = void>
constexpr bool cassandra_can_page = false;

template<typename Type>
constexpr bool cassandra_can_page<Type,
    std::void_t<cassandra_execute_paged_t<Type>>> = true;

// -------------------------------------------------------------------------
// B.  compound capability tags
// -------------------------------------------------------------------------

// cassandra_does_cql_execution
//   tagless trait: true if Type supports the full CQL-execution
// surface.
template<typename Type,
         typename = void>
constexpr bool cassandra_does_cql_execution = false;

template<typename Type>
constexpr bool cassandra_does_cql_execution<Type, std::void_t<
    cassandra_execute_cql_t<Type>,
    cassandra_prepare_cql_t<Type>,
    cassandra_execute_prepared_t<Type>>> = true;

// cassandra_does_async
//   tagless trait: true if Type supports the full asynchronous
// execution surface.
template<typename Type,
         typename = void>
constexpr bool cassandra_does_async = false;

template<typename Type>
constexpr bool cassandra_does_async<Type, std::void_t<
    cassandra_async_execute_t<Type>,
    cassandra_async_prepare_t<Type>>> = true;

// cassandra_does_batch
//   tagless trait: true if Type supports the full batch surface.
template<typename Type,
         typename = void>
constexpr bool cassandra_does_batch = false;

template<typename Type>
constexpr bool cassandra_does_batch<Type, std::void_t<
    cassandra_batch_start_t<Type>,
    cassandra_batch_add_t<Type>,
    cassandra_batch_execute_t<Type>,
    cassandra_batch_discard_t<Type>>> = true;

// cassandra_does_keyspace_management
//   tagless trait: true if Type supports the full keyspace-management
// surface.
template<typename Type,
         typename = void>
constexpr bool cassandra_does_keyspace_management = false;

template<typename Type>
constexpr bool cassandra_does_keyspace_management<Type, std::void_t<
    cassandra_create_keyspace_t<Type>,
    cassandra_drop_keyspace_t<Type>,
    cassandra_use_keyspace_t<Type>,
    cassandra_list_keyspaces_t<Type>>> = true;

// cassandra_does_table_management
//   tagless trait: true if Type supports the full table-management
// surface.
template<typename Type,
         typename = void>
constexpr bool cassandra_does_table_management = false;

template<typename Type>
constexpr bool cassandra_does_table_management<Type, std::void_t<
    cassandra_create_table_t<Type>,
    cassandra_drop_table_t<Type>,
    cassandra_alter_table_t<Type>,
    cassandra_describe_table_t<Type>,
    cassandra_list_tables_t<Type>>> = true;

// cassandra_does_data_ops
//   tagless trait: true if Type supports the full data-operation
// surface.
template<typename Type,
         typename = void>
constexpr bool cassandra_does_data_ops = false;

template<typename Type>
constexpr bool cassandra_does_data_ops<Type, std::void_t<
    cassandra_insert_row_t<Type>,
    cassandra_select_rows_t<Type>,
    cassandra_update_row_t<Type>,
    cassandra_delete_row_t<Type>,
    cassandra_has_row_t<Type>>> = true;

// cassandra_does_lwt
//   tagless trait: true if Type supports the full LWT surface.
template<typename Type,
         typename = void>
constexpr bool cassandra_does_lwt = false;

template<typename Type>
constexpr bool cassandra_does_lwt<Type, std::void_t<
    cassandra_insert_if_not_exists_t<Type>,
    cassandra_update_if_t<Type>,
    cassandra_delete_if_t<Type>>> = true;

// cassandra_does_udt
//   tagless trait: true if Type supports the full UDT surface.
template<typename Type,
         typename = void>
constexpr bool cassandra_does_udt = false;

template<typename Type>
constexpr bool cassandra_does_udt<Type, std::void_t<
    cassandra_create_type_t<Type>,
    cassandra_drop_type_t<Type>,
    cassandra_alter_type_t<Type>>> = true;

// cassandra_does_materialized_views
//   tagless trait: true if Type supports the full materialized-view
// surface.
template<typename Type,
         typename = void>
constexpr bool cassandra_does_materialized_views = false;

template<typename Type>
constexpr bool cassandra_does_materialized_views<Type, std::void_t<
    cassandra_create_mv_t<Type>,
    cassandra_drop_mv_t<Type>>> = true;

// cassandra_does_secondary_indexes
//   tagless trait: true if Type supports the full secondary-index
// surface.
template<typename Type,
         typename = void>
constexpr bool cassandra_does_secondary_indexes = false;

template<typename Type>
constexpr bool cassandra_does_secondary_indexes<Type, std::void_t<
    cassandra_create_index_t<Type>,
    cassandra_drop_index_t<Type>>> = true;

// cassandra_does_consistency
//   tagless trait: true if Type supports the full consistency
// control surface.
template<typename Type,
         typename = void>
constexpr bool cassandra_does_consistency = false;

template<typename Type>
constexpr bool cassandra_does_consistency<Type, std::void_t<
    cassandra_set_consistency_t<Type>,
    cassandra_get_consistency_t<Type>>> = true;

// cassandra_does_tracing
//   tagless trait: true if Type supports the full request-tracing
// surface.
template<typename Type,
         typename = void>
constexpr bool cassandra_does_tracing = false;

template<typename Type>
constexpr bool cassandra_does_tracing<Type, std::void_t<
    cassandra_set_tracing_t<Type>,
    cassandra_get_trace_t<Type>>> = true;

// cassandra_does_topology
//   tagless trait: true if Type supports the full cluster-topology
// surface.
template<typename Type,
         typename = void>
constexpr bool cassandra_does_topology = false;

template<typename Type>
constexpr bool cassandra_does_topology<Type, std::void_t<
    cassandra_cluster_name_t<Type>,
    cassandra_partitioner_t<Type>,
    cassandra_local_node_t<Type>,
    cassandra_peers_t<Type>>> = true;

// cassandra_does_udf
//   tagless trait: true if Type supports the full UDF/UDA surface.
template<typename Type,
         typename = void>
constexpr bool cassandra_does_udf = false;

template<typename Type>
constexpr bool cassandra_does_udf<Type, std::void_t<
    cassandra_create_function_t<Type>,
    cassandra_drop_function_t<Type>,
    cassandra_create_aggregate_t<Type>,
    cassandra_drop_aggregate_t<Type>>> = true;

// cassandra_does_paging
//   tagless trait: true if Type supports the full paging surface.
template<typename Type,
         typename = void>
constexpr bool cassandra_does_paging = false;

template<typename Type>
constexpr bool cassandra_does_paging<Type, std::void_t<
    cassandra_execute_paged_t<Type>,
    cassandra_fetch_next_page_t<Type>>> = true;

// cassandra_is_full_connection
//   tagless trait: true if Type satisfies the complete Cassandra
// connection interface (CQL execution + data ops + table management +
// topology + batch).
template<typename Type>
constexpr bool cassandra_is_full_connection =
    ( cassandra_does_cql_execution<clean_t<Type>>     &&
      cassandra_does_data_ops<clean_t<Type>>          &&
      cassandra_does_table_management<clean_t<Type>>  &&
      cassandra_does_topology<clean_t<Type>>          &&
      cassandra_does_batch<clean_t<Type>> );


//==============================================================================
// 12. SFINAE HELPERS
//==============================================================================

// enable_if_cassandra_connection
//   type: SFINAE helper for Cassandra connection constraints.
template<typename Type>
using enable_if_cassandra_connection =
    typename std::enable_if<
        is_cassandra_connection<clean_t<Type>>::value>::type;

// enable_if_has_cassandra_async
//   type: SFINAE helper for Cassandra asynchronous-execution
// constraints.
template<typename Type>
using enable_if_has_cassandra_async =
    typename std::enable_if<has_cassandra_async<clean_t<Type>>::value>::type;

// enable_if_has_cassandra_batch
//   type: SFINAE helper for Cassandra batch-operation constraints.
template<typename Type>
using enable_if_has_cassandra_batch =
    typename std::enable_if<has_cassandra_batch<clean_t<Type>>::value>::type;

// enable_if_has_cassandra_lwt
//   type: SFINAE helper for Cassandra LWT constraints.
template<typename Type>
using enable_if_has_cassandra_lwt =
    typename std::enable_if<has_cassandra_lwt<clean_t<Type>>::value>::type;

// enable_if_has_cassandra_paging
//   type: SFINAE helper for Cassandra paging constraints.
template<typename Type>
using enable_if_has_cassandra_paging =
    typename std::enable_if<has_cassandra_paging<clean_t<Type>>::value>::type;

// enable_if_has_cassandra_materialized_views
//   type: SFINAE helper for Cassandra materialized-view constraints.
template<typename Type>
using enable_if_has_cassandra_materialized_views =
    typename std::enable_if<
        has_cassandra_materialized_views<clean_t<Type>>::value>::type;


//==============================================================================
// 13. C++20 CONCEPTS
//==============================================================================
//   The cassandra classification concepts, folded in from the former
// cassandra_concepts.hpp. Gated on concept support so the traits build at the
// C++17 baseline.

#if D_ENV_CPP_FEATURE_LANG_CONCEPTS

// =============================================================================
// A.   Core Cassandra Connection Concepts
// =============================================================================

// Cassandra_connection
//   concept: constrains types implementing the Cassandra connection
// interface. Suffixed with `_c` to avoid clashing with the
// `DCassandraConnection` class type.
template<typename Type>
concept Cassandra_connection =
    is_cassandra_connection<clean_t<Type>>::value;

// non_cassandra_connection
//   concept: constrains types that do not implement the Cassandra
// connection interface.
template<typename Type>
concept non_cassandra_connection =
    !Cassandra_connection<Type>;

// cassandra_cql_connection
//   concept: constrains Cassandra connections supporting core CQL
// execution (execute_cql + prepare_cql + execute_prepared).
template<typename Type>
concept cassandra_cql_connection =
    has_cassandra_cql_execution<clean_t<Type>>::value;

// cassandra_async_connection
//   concept: constrains Cassandra connections supporting asynchronous
// execution.
template<typename Type>
concept cassandra_async_connection =
    has_cassandra_async<clean_t<Type>>::value;

// cassandra_batch_connection
//   concept: constrains Cassandra connections supporting batch
// operations (LOGGED / UNLOGGED / COUNTER).
template<typename Type>
concept cassandra_batch_connection =
    has_cassandra_batch<clean_t<Type>>::value;

// cassandra_keyspace_admin_connection
//   concept: constrains Cassandra connections supporting keyspace
// management (CREATE / DROP / USE / list keyspaces).
template<typename Type>
concept cassandra_keyspace_admin_connection =
    has_cassandra_keyspace_management<clean_t<Type>>::value;

// cassandra_table_admin_connection
//   concept: constrains Cassandra connections supporting table
// management (CREATE / DROP / ALTER / describe / list tables).
template<typename Type>
concept cassandra_table_admin_connection =
    has_cassandra_table_management<clean_t<Type>>::value;

// cassandra_data_connection
//   concept: constrains Cassandra connections supporting core data
// operations (INSERT / SELECT / UPDATE / DELETE / has_row).
template<typename Type>
concept cassandra_data_connection =
    has_cassandra_data_ops<clean_t<Type>>::value;

// cassandra_lwt_connection
//   concept: constrains Cassandra connections supporting lightweight
// transactions / Paxos (IF NOT EXISTS / IF <condition>).
template<typename Type>
concept cassandra_lwt_connection =
    has_cassandra_lwt<clean_t<Type>>::value;

// cassandra_udt_connection
//   concept: constrains Cassandra connections supporting user-defined
// types.
template<typename Type>
concept cassandra_udt_connection =
    has_cassandra_udt<clean_t<Type>>::value;

// cassandra_materialized_view_connection
//   concept: constrains Cassandra connections supporting materialized
// views.
template<typename Type>
concept cassandra_materialized_view_connection =
    has_cassandra_materialized_views<clean_t<Type>>::value;

// cassandra_indexable_connection
//   concept: constrains Cassandra connections supporting secondary
// indexes.
template<typename Type>
concept cassandra_indexable_connection =
    has_cassandra_secondary_indexes<clean_t<Type>>::value;

// cassandra_consistency_connection
//   concept: constrains Cassandra connections exposing consistency-
// level control.
template<typename Type>
concept cassandra_consistency_connection =
    has_cassandra_consistency<clean_t<Type>>::value;

// cassandra_traceable_connection
//   concept: constrains Cassandra connections exposing request
// tracing.
template<typename Type>
concept cassandra_traceable_connection =
    has_cassandra_tracing<clean_t<Type>>::value;

// cassandra_topology_connection
//   concept: constrains Cassandra connections exposing cluster
// topology queries.
template<typename Type>
concept cassandra_topology_connection =
    has_cassandra_topology<clean_t<Type>>::value;

// cassandra_udf_connection
//   concept: constrains Cassandra connections supporting user-defined
// functions and aggregates.
template<typename Type>
concept cassandra_udf_connection =
    has_cassandra_udf<clean_t<Type>>::value;

// cassandra_paged_connection
//   concept: constrains Cassandra connections supporting paged
// execution.
template<typename Type>
concept cassandra_paged_connection =
    has_cassandra_paging<clean_t<Type>>::value;

// =============================================================================
// B.  Cassandra Capability Concepts
// =============================================================================

// cassandra_execute_capable_connection
//   concept: constrains types exposing execute_cql(cql).
template<typename Type>
concept cassandra_execute_capable_connection =
    cassandra_can_execute_cql<clean_t<Type>>;

// cassandra_preparable_connection
//   concept: constrains types exposing prepare_cql(cql).
template<typename Type>
concept cassandra_preparable_connection =
    cassandra_can_prepare<clean_t<Type>>;

// cassandra_prepared_executable_connection
//   concept: constrains types exposing execute_prepared(id, params).
template<typename Type>
concept cassandra_prepared_executable_connection =
    cassandra_can_execute_prepared<clean_t<Type>>;

// cassandra_async_executable_connection
//   concept: constrains types exposing async_execute(cql).
template<typename Type>
concept cassandra_async_executable_connection =
    cassandra_can_async_execute<clean_t<Type>>;

// cassandra_batchable_connection
//   concept: constrains types exposing batch_start(type).
template<typename Type>
concept cassandra_batchable_connection =
    cassandra_can_batch<clean_t<Type>>;

// cassandra_keyspace_creatable_connection
//   concept: constrains types exposing create_keyspace(...).
template<typename Type>
concept cassandra_keyspace_creatable_connection =
    cassandra_can_create_keyspace<clean_t<Type>>;

// cassandra_keyspace_switchable_connection
//   concept: constrains types exposing use_keyspace(name).
template<typename Type>
concept cassandra_keyspace_switchable_connection =
    cassandra_can_use_keyspace<clean_t<Type>>;

// cassandra_table_creatable_connection
//   concept: constrains types exposing create_table(...).
template<typename Type>
concept cassandra_table_creatable_connection =
    cassandra_can_create_table<clean_t<Type>>;

// cassandra_insertable_connection
//   concept: constrains types exposing insert_row(keyspace, table, row).
template<typename Type>
concept cassandra_insertable_connection =
    cassandra_can_insert_row<clean_t<Type>>;

// cassandra_selectable_connection
//   concept: constrains types exposing select_rows(cql).
template<typename Type>
concept cassandra_selectable_connection =
    cassandra_can_select_rows<clean_t<Type>>;

// cassandra_lwt_capable_connection
//   concept: constrains types exposing insert_if_not_exists(...).
template<typename Type>
concept cassandra_lwt_capable_connection =
    cassandra_can_lwt_insert<clean_t<Type>>;

// cassandra_type_creatable_connection
//   concept: constrains types exposing create_type(...).
template<typename Type>
concept cassandra_type_creatable_connection =
    cassandra_can_create_type<clean_t<Type>>;

// cassandra_mv_creatable_connection
//   concept: constrains types exposing create_materialized_view(...).
template<typename Type>
concept cassandra_mv_creatable_connection =
    cassandra_can_create_mv<clean_t<Type>>;

// cassandra_index_creatable_connection
//   concept: constrains types exposing create_index(...).
template<typename Type>
concept cassandra_index_creatable_connection =
    cassandra_can_create_index<clean_t<Type>>;

// cassandra_consistency_settable_connection
//   concept: constrains types exposing set_consistency(level).
template<typename Type>
concept cassandra_consistency_settable_connection =
    cassandra_can_set_consistency<clean_t<Type>>;

// cassandra_traceable_capable_connection
//   concept: constrains types exposing set_tracing(bool).
template<typename Type>
concept cassandra_traceable_capable_connection =
    cassandra_can_trace<clean_t<Type>>;

// cassandra_topology_queryable_connection
//   concept: constrains types exposing cluster_name().
template<typename Type>
concept cassandra_topology_queryable_connection =
    cassandra_can_topology_query<clean_t<Type>>;

// cassandra_function_creatable_connection
//   concept: constrains types exposing create_function(...).
template<typename Type>
concept cassandra_function_creatable_connection =
    cassandra_can_create_function<clean_t<Type>>;

// cassandra_pageable_connection
//   concept: constrains types exposing execute_paged(cql, size).
template<typename Type>
concept cassandra_pageable_connection =
    cassandra_can_page<clean_t<Type>>;


//==============================================================================
// 100. Tagless Cassandra Capability Concepts
//==============================================================================

// cassandra_cql_executable
//   concept: constrains types satisfying the full tagless CQL-execution
// capability set.
template<typename Type>
concept cassandra_cql_executable =
    cassandra_does_cql_execution<clean_t<Type>>;

// cassandra_async_capable
//   concept: constrains types satisfying the full tagless asynchronous-
// execution capability set.
template<typename Type>
concept cassandra_async_capable =
    cassandra_does_async<clean_t<Type>>;

// cassandra_batch_capable
//   concept: constrains types satisfying the full tagless batch
// capability set.
template<typename Type>
concept cassandra_batch_capable =
    cassandra_does_batch<clean_t<Type>>;

// cassandra_keyspace_manageable
//   concept: constrains types satisfying the full tagless keyspace-
// management capability set.
template<typename Type>
concept cassandra_keyspace_manageable =
    cassandra_does_keyspace_management<clean_t<Type>>;

// cassandra_table_manageable
//   concept: constrains types satisfying the full tagless table-
// management capability set.
template<typename Type>
concept cassandra_table_manageable =
    cassandra_does_table_management<clean_t<Type>>;

// cassandra_data_capable
//   concept: constrains types satisfying the full tagless data-
// operation capability set.
template<typename Type>
concept cassandra_data_capable =
    cassandra_does_data_ops<clean_t<Type>>;

// cassandra_lwt_full
//   concept: constrains types satisfying the full tagless LWT
// capability set.
template<typename Type>
concept cassandra_lwt_full =
    cassandra_does_lwt<clean_t<Type>>;

// cassandra_udt_manageable
//   concept: constrains types satisfying the full tagless UDT
// capability set.
template<typename Type>
concept cassandra_udt_manageable =
    cassandra_does_udt<clean_t<Type>>;

// cassandra_mv_manageable
//   concept: constrains types satisfying the full tagless materialized-
// view capability set.
template<typename Type>
concept cassandra_mv_manageable =
    cassandra_does_materialized_views<clean_t<Type>>;

// cassandra_index_manageable
//   concept: constrains types satisfying the full tagless secondary-
// index capability set.
template<typename Type>
concept cassandra_index_manageable =
    cassandra_does_secondary_indexes<clean_t<Type>>;

// cassandra_consistency_controllable
//   concept: constrains types satisfying the full tagless consistency-
// control capability set.
template<typename Type>
concept cassandra_consistency_controllable =
    cassandra_does_consistency<clean_t<Type>>;

// cassandra_traceable
//   concept: constrains types satisfying the full tagless request-
// tracing capability set.
template<typename Type>
concept cassandra_traceable =
    cassandra_does_tracing<clean_t<Type>>;

// cassandra_topology_aware
//   concept: constrains types satisfying the full tagless cluster-
// topology capability set.
template<typename Type>
concept cassandra_topology_aware =
    cassandra_does_topology<clean_t<Type>>;

// cassandra_udf_manageable
//   concept: constrains types satisfying the full tagless UDF/UDA
// capability set.
template<typename Type>
concept cassandra_udf_manageable =
    cassandra_does_udf<clean_t<Type>>;

// cassandra_paginable
//   concept: constrains types satisfying the full tagless paging
// capability set.
template<typename Type>
concept cassandra_paginable =
    cassandra_does_paging<clean_t<Type>>;

// cassandra_full_connection
//   concept: constrains types satisfying the complete tagless
// Cassandra connection capability set.
template<typename Type>
concept cassandra_full_connection =
    cassandra_is_full_connection<clean_t<Type>>;

#endif  // D_ENV_CPP_FEATURE_LANG_CONCEPTS

NS_END  // cassandra
NS_END  // db
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_DB_CASSANDRA_HPP
