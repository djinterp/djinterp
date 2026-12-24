/*******************************************************************************
* djinterp [db]                                                          db2.hpp
*
* djinterp IBM Db2 connection module:
*   This header provides the Db2-specific connection implementation and
* associated data type infrastructure for the djinterp database module,
* including:
*   - Db2 native SQL data type enumeration (SMALLINT, INTEGER, BIGINT,
*     DECIMAL/NUMERIC, DECFLOAT, REAL, DOUBLE, CHAR, VARCHAR, CLOB,
*     GRAPHIC, VARGRAPHIC, DBCLOB, BINARY, VARBINARY, BLOB, DATE, TIME,
*     TIMESTAMP, XML, BOOLEAN, ROWID)
*   - DDb2Type-to-field_type mapping
*   - compile-time type and feature availability via D_ENV_DB2_* macros
*     covering pureXML, MERGE, compound SQL, temporal tables, MQTs,
*     LOB streaming, row/column organization, SSL, Kerberos, and the
*     SYSCAT / SYSIBM catalog
*   - Db2-specific connection configuration (database alias, current
*     schema, isolation level, security mechanism, SSL, code page,
*     connection-string passthrough)
*   - the concrete DDb2Connection CRTP leaf class with parameterized
*     execution, server-side named statements, compound SQL, catalog
*     introspection, escaping, diagnostics (SQLCODE / SQLSTATE), LOB
*     streaming, row-set array insert, native XML, and MERGE upsert
*
*   Db2 is a full relational SQL database in the same family as MySQL,
* MariaDB, PostgreSQL, SQLite, and Oracle. It is therefore intended to
* be used with the generic DDatabaseTable<DDb2Connection, value> — the
* shared relational table template — rather than a bespoke standalone
* wrapper. Identifier quoting follows the SQL standard (double quotes);
* pagination uses OFFSET <m> ROWS FETCH FIRST <n> ROWS ONLY; schema
* introspection lives under SYSCAT.* and SYSIBM.*.
*
*   LAYER DIAGRAM:
*     DDb2Connection (this file)
*       -> DDatabaseConnection<DDb2Connection, DDatabaseType::db2>
*         -> DConnectionTemplate<DDb2Connection, DDatabaseType::db2>
*           -> DConnection<DDb2Connection>
*
*   PORTABILITY:
*   This header requires C++17 or later. It does not include the Db2 CLI
* header; the concrete _impl method definitions in db2.cpp include
* <sqlcli1.h> / <sqlcli.h>.
*
*   DETECTION:
*   Also carries this database's capability-detection traits and C++20 concepts
* (trailing sections), folded in from db2_traits.hpp and the matching
* *_concepts.hpp; detection now lives with the connection. Concepts gated on
* concept support.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/db/cpp/db2/db2.hpp"
*     using namespace djinterp::db;
*     DFieldType t = db2::db2_type_to_field_type(
*         db2::DDb2Type::bigint);
*     static_assert(!db2::is_db2_connection<int>::value, "");
*
*   Out of the stable set: a preview. DDb2Connection and its configuration are
* declared, and no source defines the connection's operations yet, so a program
* that calls one compiles and does not link; a program uses the type mapping,
* the traits and the C++20 concepts. The connection's interface may change
* before its operations have code.
*
* OPTIONS
* -------
*   DDb2ConnectConfig, which a connection will take: the database alias, the
* current schema and path, TLS and its keystore, the application name, the code
* page, the query timeout and a connection string.
*
* CONFIGURATION
* -------------
*   C++17. Its capabilities read env_db2.h, whose detection a program asks for
* with D_CFG_ENV_USING_DB2, D_CFG_ENV_DB2_SERVER_VERSION and
* D_CFG_ENV_DB2_PLATFORM (cfg_env_db2.h); the sections it gates are left out
* without it.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/modules/db/cpp/db2/db2.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.28
*                                                            revised: 2026.12.29
*******************************************************************************/

#ifndef DJINTERP_DB_DB2_HPP
#define DJINTERP_DB_DB2_HPP 1

// djinterp
#include "../../../../env/env.h"  // D_ENV_LANG_IS_CPP17_OR_HIGHER: the floor

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <map>     // std::map
#include <memory>  // std::unique_ptr
#include <string>  // std::string
#include <vector>  // std::vector
// djinterp
#include "../../../../cpp/djinterp.hpp"           // framework root
#include "../db_common.hpp"                       // NS_DB2
#include "../../../../cpp/meta/type_utility.hpp"  // clean_t, DSelf
#include "../../env/db2/env_db2.h"                // D_ENV_DB2_*
#include "../database_connection.hpp"             // DDatabaseConnection,
                                                  // DConnectionConfig,
                                                  // DDatabaseType
// re_std
#include "../../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint16_t,
                                                          // uint32_t, uint8_t,
                                                          // int64_t


NS_DJINTERP
NS_DB
NS_DB2


//==============================================================================
// 1.  DB2 NATIVE SQL TYPE ENUMERATION
//==============================================================================
// Db2 identifies every column by an SQL type code (the SQL_TYP_* / SQL_*
// values surfaced through the CLI catalog and result-set descriptors).
// The enumerators below mirror those native types at the djinterp
// abstraction layer. Reserved-word collisions (char / double / int) take
// a trailing underscore.

// DDb2Type
//   enumeration: native Db2 SQL data types.
enum class DDb2Type : re_std::uint16_t
{
    // -----------------------------------------------------------------
    // none / missing
    // -----------------------------------------------------------------
    none         = 0x00,

    // -----------------------------------------------------------------
    // numeric types
    // -----------------------------------------------------------------
    smallint     = 0x01,    // 16-bit signed integer
    integer      = 0x02,    // 32-bit signed integer
    bigint       = 0x03,    // 64-bit signed integer
    decimal      = 0x04,    // packed decimal (alias NUMERIC)
    decfloat     = 0x05,    // IEEE-754 decimal floating point
    real         = 0x06,    // 32-bit IEEE-754
    double_      = 0x07,    // 64-bit IEEE-754 (alias FLOAT)

    // -----------------------------------------------------------------
    // character / national-character types
    // -----------------------------------------------------------------
    char_        = 0x10,    // fixed-length single-byte
    varchar      = 0x11,    // varying-length single-byte
    clob         = 0x12,    // character large object
    graphic      = 0x13,    // fixed-length double-byte
    vargraphic   = 0x14,    // varying-length double-byte
    dbclob       = 0x15,    // double-byte character large object

    // -----------------------------------------------------------------
    // binary types
    // -----------------------------------------------------------------
    binary       = 0x20,    // fixed-length binary
    varbinary    = 0x21,    // varying-length binary
    blob         = 0x22,    // binary large object

    // -----------------------------------------------------------------
    // datetime types
    // -----------------------------------------------------------------
    date         = 0x30,    // calendar date
    time         = 0x31,    // time of day
    timestamp    = 0x32,    // date + time (+ fractional seconds)

    // -----------------------------------------------------------------
    // structured / special types
    // -----------------------------------------------------------------
    xml          = 0x40,    // pureXML document
    boolean      = 0x41,    // true / false (Db2 11.1+)
    rowid        = 0x42,    // row identifier

    // -----------------------------------------------------------------
    // sentinel: not a recognised type
    // -----------------------------------------------------------------
    unknown      = 0xFF
};


//==============================================================================
// 2.  DB2-TYPE-TO-FIELD_TYPE MAPPING
//==============================================================================

// db2_type_to_field_type
//   function: maps a Db2 native SQL type to the generic djinterp
// DFieldType.
inline
DFieldType db2_type_to_field_type(
    DDb2Type _type
) noexcept
{
    switch (_type)
    {
        case DDb2Type::none:
            return DFieldType::null;

        case DDb2Type::smallint:
        case DDb2Type::integer:
            return DFieldType::integer;

        case DDb2Type::bigint:
            return DFieldType::big_integer;

        case DDb2Type::real:
        case DDb2Type::double_:
            return DFieldType::floating_point;

        case DDb2Type::decimal:
        case DDb2Type::decfloat:
            // DECIMAL / DECFLOAT carry exact precision; map to decimal
            // rather than floating_point to preserve it.
            return DFieldType::decimal;

        case DDb2Type::char_:
        case DDb2Type::varchar:
        case DDb2Type::clob:
        case DDb2Type::graphic:
        case DDb2Type::vargraphic:
        case DDb2Type::dbclob:
            return DFieldType::string;

        case DDb2Type::binary:
        case DDb2Type::varbinary:
        case DDb2Type::blob:
            return DFieldType::binary;

        case DDb2Type::date:
            return DFieldType::date;

        case DDb2Type::time:
            return DFieldType::time;

        case DDb2Type::timestamp:
            return DFieldType::timestamp;

        case DDb2Type::xml:
            return DFieldType::xml;

        case DDb2Type::boolean:
            return DFieldType::boolean;

        case DDb2Type::rowid:
            // ROWID is an opaque binary token.
            return DFieldType::binary;

        case DDb2Type::unknown:
        default:
            return DFieldType::custom;
    }
}

// DDb2TypeName
//   struct: a name db2_type_from_name reads, and the
// DDb2Type it names.
struct DDb2TypeName
{
    const char* m_name;  // the name
    DDb2Type    m_type;  // what it names
};

// db2_type_names
//   constant: the names db2_type_from_name matches whole.
inline constexpr DDb2TypeName db2_type_names[] =
{
    { "SMALLINT",    DDb2Type::smallint },
    { "INTEGER",     DDb2Type::integer },
    { "INT",         DDb2Type::integer },
    { "BIGINT",      DDb2Type::bigint },
    { "DECIMAL",     DDb2Type::decimal },
    { "NUMERIC",     DDb2Type::decimal },
    { "DEC",         DDb2Type::decimal },
    { "DECFLOAT",    DDb2Type::decfloat },
    { "REAL",        DDb2Type::real },
    { "DOUBLE",      DDb2Type::double_ },
    { "FLOAT",       DDb2Type::double_ },
    { "CHAR",        DDb2Type::char_ },
    { "CHARACTER",   DDb2Type::char_ },
    { "VARCHAR",     DDb2Type::varchar },
    { "CLOB",        DDb2Type::clob },
    { "GRAPHIC",     DDb2Type::graphic },
    { "VARGRAPHIC",  DDb2Type::vargraphic },
    { "DBCLOB",      DDb2Type::dbclob },
    { "BINARY",      DDb2Type::binary },
    { "VARBINARY",   DDb2Type::varbinary },
    { "BLOB",        DDb2Type::blob },
    { "DATE",        DDb2Type::date },
    { "TIME",        DDb2Type::time },
    { "TIMESTAMP",   DDb2Type::timestamp },
    { "XML",         DDb2Type::xml },
    { "BOOLEAN",     DDb2Type::boolean },
    { "ROWID",       DDb2Type::rowid }
};

// db2_type_from_name
//   function: maps a Db2 SQL type name to DDb2Type. Length / precision
// qualifiers are ignored; only the leading keyword is matched.
inline
DDb2Type db2_type_from_name(
    const std::string& _name
) noexcept
{
    for (const DDb2TypeName& entry : db2_type_names)
    {
        if (_name == entry.m_name)
        {
            return entry.m_type;
        }
    }

    return DDb2Type::unknown;
}

// field_type_to_db2_native
//   function: returns the closest Db2 native SQL type name for a given
// DFieldType. Used when generating DDL for the db2 dialect (the shared
// DDatabaseTable emits column types through the dialect helpers; this
// is the Db2-specific source of truth for those helpers).
inline
const char* field_type_to_db2_native(
    DFieldType _type
) noexcept
{
    switch (_type)
    {
        case DFieldType::null:           return "VARCHAR";
        case DFieldType::boolean:        return "BOOLEAN";
        case DFieldType::integer:        return "INTEGER";
        case DFieldType::big_integer:    return "BIGINT";
        case DFieldType::floating_point: return "DOUBLE";
        case DFieldType::decimal:        return "DECIMAL";
        case DFieldType::string:         return "VARCHAR";
        case DFieldType::binary:         return "BLOB";
        case DFieldType::date:           return "DATE";
        case DFieldType::time:           return "TIME";
        case DFieldType::datetime:       return "TIMESTAMP";
        case DFieldType::timestamp:      return "TIMESTAMP";
        case DFieldType::json:
            // Db2 stores JSON in CLOB / VARCHAR with SYSTOOLS JSON
            // functions, or BSON in BLOB; default to CLOB.
            return "CLOB";
        case DFieldType::xml:            return "XML";
        case DFieldType::uuid:
            // no native UUID; store canonical text form.
            return "CHAR(36)";
        case DFieldType::array:
            // no native array column; caller models as a child table.
            return "VARCHAR";
        case DFieldType::custom:
        default:                         return "VARCHAR";
    }
}


//==============================================================================
// 3.  FEATURE SUPPORT (compile-time, version-gated)
//==============================================================================

// db2_type_support
//   struct: compile-time native SQL type availability flags gated by
// D_ENV_DB2_* macros. The relational core types have been stable across
// supported releases; BOOLEAN (11.1+) and DECFLOAT (9.5+) are reported
// behind their own gates.
struct db2_type_support
{
#if D_ENV_DB2_DETECTED

    static constexpr bool has_smallint    = true;
    static constexpr bool has_integer     = true;
    static constexpr bool has_bigint      = true;
    static constexpr bool has_decimal     = true;
    static constexpr bool has_real        = true;
    static constexpr bool has_double      = true;
    static constexpr bool has_char        = true;
    static constexpr bool has_varchar     = true;
    static constexpr bool has_clob        = true;
    static constexpr bool has_graphic     = true;
    static constexpr bool has_vargraphic  = true;
    static constexpr bool has_dbclob      = true;
    static constexpr bool has_binary      = true;
    static constexpr bool has_varbinary   = true;
    static constexpr bool has_blob        = true;
    static constexpr bool has_date        = true;
    static constexpr bool has_time        = true;
    static constexpr bool has_timestamp   = true;
    static constexpr bool has_rowid       = true;

    // DECFLOAT (9.5+)
    static constexpr bool has_decfloat =
    #if D_ENV_DB2_HAS_DECFLOAT
        true;
    #else
        false;
    #endif

    // pureXML (9.1+)
    static constexpr bool has_xml =
    #if D_ENV_DB2_HAS_PUREXML
        true;
    #else
        false;
    #endif

    // BOOLEAN (11.1+)
    static constexpr bool has_boolean =
    #if D_ENV_DB2_HAS_BOOLEAN
        true;
    #else
        false;
    #endif

#else
    static constexpr bool has_smallint    = false;
    static constexpr bool has_integer     = false;
    static constexpr bool has_bigint      = false;
    static constexpr bool has_decimal     = false;
    static constexpr bool has_real        = false;
    static constexpr bool has_double      = false;
    static constexpr bool has_char        = false;
    static constexpr bool has_varchar     = false;
    static constexpr bool has_clob        = false;
    static constexpr bool has_graphic     = false;
    static constexpr bool has_vargraphic  = false;
    static constexpr bool has_dbclob      = false;
    static constexpr bool has_binary      = false;
    static constexpr bool has_varbinary   = false;
    static constexpr bool has_blob        = false;
    static constexpr bool has_date        = false;
    static constexpr bool has_time        = false;
    static constexpr bool has_timestamp   = false;
    static constexpr bool has_rowid       = false;
    static constexpr bool has_decfloat    = false;
    static constexpr bool has_xml         = false;
    static constexpr bool has_boolean     = false;
#endif  // D_ENV_DB2_DETECTED
};

// db2_feature_support
//   struct: compile-time server feature availability flags.
struct db2_feature_support
{
#if D_ENV_DB2_DETECTED

    // MERGE statement (8.2+)
    static constexpr bool has_merge =
    #if D_ENV_DB2_HAS_MERGE
        true;
    #else
        false;
    #endif

    // compound SQL blocks
    static constexpr bool has_compound_sql =
    #if D_ENV_DB2_HAS_COMPOUND_SQL
        true;
    #else
        false;
    #endif

    // pureXML / XQuery (9.1+)
    static constexpr bool has_purexml =
    #if D_ENV_DB2_HAS_PUREXML
        true;
    #else
        false;
    #endif

    // system-period temporal tables (10.1+)
    static constexpr bool has_temporal_tables =
    #if D_ENV_DB2_HAS_TEMPORAL_TABLES
        true;
    #else
        false;
    #endif

    // materialized query tables
    static constexpr bool has_mqt =
    #if D_ENV_DB2_HAS_MQT
        true;
    #else
        false;
    #endif

    // column-organized (BLU) tables (10.5+)
    static constexpr bool has_column_organized =
    #if D_ENV_DB2_HAS_COLUMN_ORGANIZED
        true;
    #else
        false;
    #endif

    // LOB streaming / locators
    static constexpr bool has_lob_streaming =
    #if D_ENV_DB2_HAS_LOB_STREAMING
        true;
    #else
        false;
    #endif

    // row-set / array input binding
    static constexpr bool has_array_input =
    #if D_ENV_DB2_HAS_ARRAY_INPUT
        true;
    #else
        false;
    #endif

    // server-side named statements
    static constexpr bool has_named_statements = true;

    // OFFSET ... FETCH FIRST pagination (always available on supported
    // releases)
    static constexpr bool has_fetch_first = true;

    // SSL / TLS
    static constexpr bool has_ssl =
    #if D_ENV_DB2_HAS_SSL
        true;
    #else
        false;
    #endif

    // Kerberos security mechanism
    static constexpr bool has_kerberos =
    #if D_ENV_DB2_HAS_KERBEROS
        true;
    #else
        false;
    #endif

    // catalog introspection (SYSCAT / SYSIBM) — always present
    static constexpr bool has_catalog = true;

#else
    static constexpr bool has_merge            = false;
    static constexpr bool has_compound_sql     = false;
    static constexpr bool has_purexml          = false;
    static constexpr bool has_temporal_tables  = false;
    static constexpr bool has_mqt              = false;
    static constexpr bool has_column_organized = false;
    static constexpr bool has_lob_streaming    = false;
    static constexpr bool has_array_input      = false;
    static constexpr bool has_named_statements = false;
    static constexpr bool has_fetch_first      = false;
    static constexpr bool has_ssl              = false;
    static constexpr bool has_kerberos         = false;
    static constexpr bool has_catalog          = false;
#endif  // D_ENV_DB2_DETECTED
};


//==============================================================================
// 4.  DB2 VERSION INFORMATION
//==============================================================================

// DDb2VersionInfo
//   struct: compile-time version decomposition.
struct DDb2VersionInfo
{
#if D_ENV_DB2_DETECTED
    static constexpr bool          detected = true;
    static constexpr re_std::uint32_t id       = D_ENV_DB2_VERSION_ID;
    static constexpr re_std::uint16_t major    = D_ENV_DB2_VERSION_MAJOR;
    static constexpr re_std::uint16_t minor    = D_ENV_DB2_VERSION_MINOR;
    static constexpr re_std::uint16_t mod      = D_ENV_DB2_VERSION_MOD;
    static constexpr const char*   string   = D_ENV_DB2_VERSION_STRING;
#else
    static constexpr bool          detected = false;
    static constexpr re_std::uint32_t id       = 0;
    static constexpr re_std::uint16_t major    = 0;
    static constexpr re_std::uint16_t minor    = 0;
    static constexpr re_std::uint16_t mod      = 0;
    static constexpr const char*   string   = "not detected";
#endif

    // at_least
    //   function: returns true if the detected Db2 version is at least
    // (major, minor, mod).
    static constexpr
    bool at_least(
        re_std::uint16_t _major,
        re_std::uint16_t _minor,
        re_std::uint16_t _mod
    ) noexcept
    {
        return id >= (_major * 10000u + _minor * 100u + _mod);
    }
};


//==============================================================================
// 5.  DB2 SECURITY / ISOLATION ENUMERATIONS
//==============================================================================

// DDb2IsolationLevel
//   enumeration: Db2 transaction isolation levels.
enum class DDb2IsolationLevel : re_std::uint8_t
{
    uncommitted_read = 0,   // UR — dirty reads permitted
    cursor_stability = 1,   // CS — default
    read_stability   = 2,   // RS
    repeatable_read  = 3    // RR — serializable
};

// DDb2SecurityMechanism
//   enumeration: Db2 client authentication mechanism.
enum class DDb2SecurityMechanism : re_std::uint8_t
{
    server         = 0,     // SERVER — userid/password at server
    server_encrypt = 1,     // SERVER_ENCRYPT — encrypted password
    kerberos       = 2,     // KERBEROS
    gss_plugin     = 3,     // GSSPLUGIN
    data_encrypt   = 4      // DATA_ENCRYPT — encrypted userid + data
};


//==============================================================================
// 6.  DB2 CONNECTION CONFIGURATION
//==============================================================================

// DDb2ConnectConfig
//   struct: Db2-specific connection configuration extending the generic
// DConnectionConfig with the database alias, current schema, isolation
// level, security mechanism, SSL, code page, and connection-string
// passthrough.
struct DDb2ConnectConfig
{
    DConnectionConfig        m_base;

    // catalogued database alias (or DSN) — Db2 connects by alias rather
    // than by raw database name when one is catalogued locally.
    std::string              m_database_alias;

    // CURRENT SCHEMA to set after connect (SET SCHEMA).
    std::string              m_current_schema;

    // CURRENT PATH for unqualified routine / type resolution.
    std::string              m_current_path;

    // default transaction isolation level.
    DDb2IsolationLevel      m_isolation;

    // client authentication mechanism.
    DDb2SecurityMechanism   m_security;

    // SSL / TLS.
    bool                     m_enable_ssl;
    std::string              m_ssl_keystore;
    std::string              m_ssl_keystash;

    // application identification (SET CLIENT / monitoring).
    std::string              m_application_name;

    // code page (e.g. 1208 for UTF-8).
    int                      m_code_page;

    // statement timeout (CLI_ATTR query timeout), in seconds.
    int                      m_query_timeout_seconds;

    // raw CLI / ODBC connection string passthrough (when set, takes
    // precedence over the field-by-field configuration).
    std::string              m_connection_string;

    std::map<std::string, std::string> m_extra_params;

    DDb2ConnectConfig()
        : m_isolation(DDb2IsolationLevel::cursor_stability)
        , m_security(DDb2SecurityMechanism::server)
        , m_enable_ssl(false)
        , m_code_page(1208)
        , m_query_timeout_seconds(0)
    {
        m_base.m_host = "localhost";
        m_base.m_port = 50000;
    }

    explicit DDb2ConnectConfig(const DConnectionConfig& _base)
        : m_base(_base)
        , m_isolation(DDb2IsolationLevel::cursor_stability)
        , m_security(DDb2SecurityMechanism::server)
        , m_enable_ssl(false)
        , m_code_page(1208)
        , m_query_timeout_seconds(0)
    {
        if (m_base.m_port == 0)
        {
            m_base.m_port = 50000;
        }
    }

    explicit DDb2ConnectConfig(const std::string& _conn_string)
        : m_isolation(DDb2IsolationLevel::cursor_stability)
        , m_security(DDb2SecurityMechanism::server)
        , m_enable_ssl(false)
        , m_code_page(1208)
        , m_query_timeout_seconds(0)
        , m_connection_string(_conn_string)
    {}
};


//==============================================================================
// 7.  DB2 CONNECTION
//==============================================================================

// DDb2Connection
//   class: concrete IBM Db2 connection implementation via the Db2 CLI
// (db2cli / ODBC). This is the CRTP leaf class; _impl methods are
// defined in db2.cpp which includes <sqlcli1.h>.
//
// Usage:
//   DDb2Connection conn;
//   conn.connect(DDb2ConnectConfig{ ... });
//   auto rs = conn.execute_query("SELECT * FROM employees");
//
//   // intended primary use — the shared relational table template:
//   //   DDatabaseTable<DDb2Connection, value> t{conn, "employees"};
class DDb2Connection
    : public DDatabaseConnection<DDb2Connection,
                                 DDatabaseType::db2>
{
public:
    using base_type       = DDatabaseConnection<
        DDb2Connection, DDatabaseType::db2>;
    using type_support    = db2_type_support;
    using feature_support = db2_feature_support;
    using version_info    = DDb2VersionInfo;

    DDb2Connection()
        : base_type()
    {}

    explicit DDb2Connection(const DConnectionConfig& _config)
        : base_type(_config)
    {}

    explicit DDb2Connection(const DDb2ConnectConfig& _config)
        : base_type(_config.m_base)
        , m_db2_config(_config)
    {}

    explicit DDb2Connection(const std::string& _conn_string)
        : base_type()
        , m_db2_config(_conn_string)
    {}

    ~DDb2Connection() = default;

    // disable copying
    DDb2Connection(
        const DDb2Connection&
    ) = delete;
    DDb2Connection& operator=(
        const DDb2Connection&
    ) = delete;

    // enable moving
    DDb2Connection(
        DDb2Connection&&
    ) noexcept = default;
    DDb2Connection& operator=(
        DDb2Connection&&
    ) noexcept = default;

    // -----------------------------------------------------------------
    // parameterized execution
    // -----------------------------------------------------------------

    // exec_params
    //   function: binds positional parameter markers (?) and executes,
    // returning the result set.
    auto exec_params(
        const std::string&              _query,
        const std::vector<std::string>& _params
    ) -> DResult<std::unique_ptr<DResultSet<struct DDb2ResultSetImpl>>>
    {
        return this->run_guarded(
            [this, &_query, &_params]()
            {
                return self().exec_params_impl(_query, _params);
            });
    }

    // -----------------------------------------------------------------
    // server-side named statements
    // -----------------------------------------------------------------

    // prepare_named
    //   function: prepares _sql and associates it with _name for later
    // execution via execute_named().
    D_NODISCARD DResult<void> prepare_named(
        const std::string& _name,
        const std::string& _sql
    )
    {
        return this->run_guarded(
            [this, &_name, &_sql]()
            {
                return self().prepare_named_impl(_name, _sql);
            });
    }

    // execute_named
    //   function: executes a previously named prepared statement with
    // positional parameters.
    auto execute_named(
        const std::string&              _name,
        const std::vector<std::string>& _params
    ) -> DResult<std::unique_ptr<DResultSet<struct DDb2ResultSetImpl>>>
    {
        return this->run_guarded(
            [this, &_name, &_params]()
            {
                return self().execute_named_impl(_name, _params);
            });
    }

    // -----------------------------------------------------------------
    // compound SQL
    // -----------------------------------------------------------------

    // begin_compound
    //   function: begins a compound SQL block. When _atomic is set the
    // block commits or rolls back as a unit.
    D_NODISCARD DResult<void> begin_compound(
        bool _atomic
    )
    {
        return this->run_guarded(
            [this, _atomic]()
            {
                return self().begin_compound_impl(_atomic);
            });
    }

    // add_compound
    //   function: appends a statement to the pending compound block.
    D_NODISCARD DResult<void> add_compound(
        const std::string& _sql
    )
    {
        return this->run_guarded(
            [this, &_sql]()
            {
                return self().add_compound_impl(_sql);
            });
    }

    // end_compound
    //   function: dispatches the pending compound block.
    D_NODISCARD DResult<re_std::int64_t> end_compound()
    {
        return this->run_guarded(
            [this]()
            {
                return self().end_compound_impl();
            });
    }

    // -----------------------------------------------------------------
    // catalog / schema introspection
    // -----------------------------------------------------------------

    // has_table
    //   function: returns true if the named table exists (SYSCAT.TABLES).
    D_NODISCARD DResult<bool> has_table(
        const std::string& _table_name
    ) const
    {
        return this->ask_guarded(
            [this, &_table_name]()
            {
                return self().has_table_impl(_table_name);
            });
    }

    // list_tables
    //   function: returns the table names visible under the current
    // schema (SYSCAT.TABLES).
    D_NODISCARD DResult<std::vector<std::string>> list_tables() const
    {
        return this->ask_guarded(
            [this]()
            {
                return self().list_tables_impl();
            });
    }

    // list_schemas
    //   function: returns the schema names (SYSCAT.SCHEMATA).
    D_NODISCARD DResult<std::vector<std::string>> list_schemas() const
    {
        return this->ask_guarded(
            [this]()
            {
                return self().list_schemas_impl();
            });
    }

    // -----------------------------------------------------------------
    // escaping
    // -----------------------------------------------------------------

    // escape_literal
    //   function: escapes a string literal (doubles embedded single
    // quotes) and wraps it in single quotes.
    D_NODISCARD DResult<std::string> escape_literal(
        const std::string& _input
    ) const
    {
        return this->ask_guarded(
            [this, &_input]()
            {
                return self().escape_literal_impl(_input);
            });
    }

    // escape_identifier
    //   function: escapes an identifier (doubles embedded double
    // quotes) and wraps it in double quotes per SQL-standard quoting.
    D_NODISCARD DResult<std::string> escape_identifier(
        const std::string& _input
    ) const
    {
        return this->ask_guarded(
            [this, &_input]()
            {
                return self().escape_identifier_impl(_input);
            });
    }

    // -----------------------------------------------------------------
    // diagnostics
    // -----------------------------------------------------------------

    // get_sqlcode
    //   function: returns the SQLCODE of the most recent statement
    // (0 = success, positive = warning, negative = error).
    int get_sqlcode() const
    {
        return self().get_sqlcode_impl();
    }

    // get_sqlstate
    //   function: returns the five-character SQLSTATE of the most
    // recent statement.
    std::string get_sqlstate() const
    {
        return self().get_sqlstate_impl();
    }

    // get_warning
    //   function: returns the most recent diagnostic warning text.
    std::string get_warning() const
    {
        return self().get_warning_impl();
    }

    // -----------------------------------------------------------------
    // LOB streaming
    // -----------------------------------------------------------------

    // lob_read
    //   function: reads up to _length bytes from the LOB identified by
    // _locator.
    D_NODISCARD DResult<std::string> lob_read(
        const std::string& _locator,
        std::size_t        _length
    )
    {
        return this->run_guarded(
            [this, &_locator, _length]()
            {
                return self().lob_read_impl(_locator, _length);
            });
    }

    // lob_write
    //   function: writes _length bytes to the LOB column identified by
    // _locator.
    D_NODISCARD DResult<re_std::int64_t> lob_write(
        const std::string& _locator,
        const char*        _data,
        std::size_t        _length
    )
    {
        return this->run_guarded(
            [this, &_locator, _data, _length]()
            {
                return self().lob_write_impl(_locator, _data, _length);
            });
    }

    // -----------------------------------------------------------------
    // row-set bulk insert
    // -----------------------------------------------------------------

    // array_insert
    //   function: performs a row-set bound INSERT, binding _rows as a
    // column-wise parameter array. Returns the number of rows inserted.
    D_NODISCARD DResult<re_std::int64_t> array_insert(
        const std::string&                           _insert_sql,
        const std::vector<std::vector<std::string>>& _rows
    )
    {
        return this->run_guarded(
            [this, &_insert_sql, &_rows]()
            {
                return self().array_insert_impl(_insert_sql, _rows);
            });
    }

    // -----------------------------------------------------------------
    // native XML
    // -----------------------------------------------------------------

    // xml_insert
    //   function: inserts an XML document into an XML column via the
    // statement _insert_sql with a single XML parameter marker.
    D_NODISCARD DResult<bool> xml_insert(
        const std::string& _insert_sql,
        const std::string& _xml_document
    )
    {
        return this->run_guarded(
            [this, &_insert_sql, &_xml_document]()
            {
                return self().xml_insert_impl(_insert_sql, _xml_document);
            });
    }

    // xquery
    //   function: executes a native XQuery expression and returns the
    // result set.
    auto xquery(
        const std::string& _xquery
    ) const -> DResult<std::unique_ptr<DResultSet<struct DDb2ResultSetImpl>>>
    {
        return this->ask_guarded(
            [this, &_xquery]()
            {
                return self().xquery_impl(_xquery);
            });
    }

    // -----------------------------------------------------------------
    // MERGE upsert
    // -----------------------------------------------------------------

    // merge
    //   function: executes a MERGE INTO ... statement. Returns the
    // number of affected rows.
    D_NODISCARD DResult<re_std::int64_t> merge(
        const std::string& _merge_sql
    )
    {
        return this->run_guarded(
            [this, &_merge_sql]()
            {
                return self().merge_impl(_merge_sql);
            });
    }

    // -----------------------------------------------------------------
    // feature queries (compile-time)
    // -----------------------------------------------------------------

    static constexpr
    bool supports_merge() noexcept
    {
        return feature_support::has_merge;
    }

    static constexpr
    bool supports_compound_sql() noexcept
    {
        return feature_support::has_compound_sql;
    }

    static constexpr
    bool supports_purexml() noexcept
    {
        return feature_support::has_purexml;
    }

    static constexpr
    bool supports_temporal_tables() noexcept
    {
        return feature_support::has_temporal_tables;
    }

    static constexpr
    bool supports_column_organized() noexcept
    {
        return feature_support::has_column_organized;
    }

    static constexpr
    bool supports_lob_streaming() noexcept
    {
        return feature_support::has_lob_streaming;
    }

    static constexpr
    bool supports_array_input() noexcept
    {
        return feature_support::has_array_input;
    }

    static constexpr
    bool supports_boolean() noexcept
    {
        return type_support::has_boolean;
    }

    static constexpr
    bool supports_ssl() noexcept
    {
        return feature_support::has_ssl;
    }

    // -----------------------------------------------------------------
    // data type mapping
    // -----------------------------------------------------------------

    static
    DFieldType map_type(
        DDb2Type _type
    ) noexcept
    {
        return db2_type_to_field_type(_type);
    }

    static
    DDb2Type type_from_name(
        const std::string& _name
    ) noexcept
    {
        return db2_type_from_name(_name);
    }

    static
    const char* native_type_name(
        DFieldType _type
    ) noexcept
    {
        return field_type_to_db2_native(_type);
    }

    // -----------------------------------------------------------------
    // Db2-specific configuration
    // -----------------------------------------------------------------

    // get_db2_config
    //   function: returns the Db2-specific configuration.
    const DDb2ConnectConfig& get_db2_config() const noexcept
    {
        return m_db2_config;
    }

    // set_db2_config
    //   function: replaces the Db2-specific configuration. Must be
    // called before connect().
    void set_db2_config(
        const DDb2ConnectConfig& _config
    )
    {
        m_db2_config   = _config;
        this->m_config = _config.m_base;
    }

    // -----------------------------------------------------------------
    // _impl methods (defined in db2.cpp)
    // -----------------------------------------------------------------

    DResult<void> connect_impl();
    void disconnect_impl();
    bool is_connected_impl() const;
    bool ping_impl() const;

    auto execute_query_impl(
        const std::string& _query
    ) -> DResult<std::unique_ptr< DResultSet<struct DDb2ResultSetImpl>>>;
    DResult<re_std::int64_t> execute_update_impl(
        const std::string& _query
    );
    DResult<bool> execute_impl(
        const std::string& _query
    );

    auto prepare_impl(
        const std::string& _query
    ) -> DResult<std::unique_ptr< DStatement<struct DDb2StatementImpl>>>;

    std::string get_server_version_impl() const;
    std::string get_last_error_impl() const;
    int get_last_error_code_impl() const;
    DResult<re_std::int64_t> get_last_insert_id_impl() const;
    re_std::int64_t get_affected_rows_impl() const;

    // Db2-specific _impl methods
    auto exec_params_impl(
        const std::string&              _query,
        const std::vector<std::string>& _params
    ) -> DResult<std::unique_ptr< DResultSet<struct DDb2ResultSetImpl>>>;
    DResult<void> prepare_named_impl(
        const std::string& _name,
        const std::string& _sql
    );
    auto execute_named_impl(
        const std::string&              _name,
        const std::vector<std::string>& _params
    ) -> DResult<std::unique_ptr< DResultSet<struct DDb2ResultSetImpl>>>;
    DResult<void> begin_compound_impl(
        bool _atomic
    );
    DResult<void> add_compound_impl(
        const std::string& _sql
    );
    DResult<re_std::int64_t> end_compound_impl();
    DResult<bool> has_table_impl(
        const std::string& _name
    ) const;
    DResult<std::vector<std::string>> list_tables_impl() const;
    DResult<std::vector<std::string>> list_schemas_impl() const;
    DResult<std::string> escape_literal_impl(
        const std::string& _input
    ) const;
    DResult<std::string> escape_identifier_impl(
        const std::string& _input
    ) const;
    int get_sqlcode_impl() const;
    std::string get_sqlstate_impl() const;
    std::string get_warning_impl() const;
    DResult<std::string> lob_read_impl(
        const std::string& _locator,
        std::size_t        _length
    );
    DResult<re_std::int64_t> lob_write_impl(
        const std::string& _locator,
        const char*        _data,
        std::size_t        _length
    );
    DResult<re_std::int64_t> array_insert_impl(
        const std::string&                           _sql,
        const std::vector<std::vector<std::string>>& _rows
    );
    DResult<bool> xml_insert_impl(
        const std::string& _insert_sql,
        const std::string& _xml_document
    );
    auto xquery_impl(
        const std::string& _xquery
    ) const
        -> DResult<std::unique_ptr<DResultSet<struct DDb2ResultSetImpl>>>;
    DResult<re_std::int64_t> merge_impl(
        const std::string& _merge_sql
    );

    // transaction _impl methods
    DResult<void> begin_transaction_impl();
    DResult<void> commit_impl();
    DResult<void> rollback_impl();
    DResult<void> set_isolation_impl(
        int _level
    );

    // -----------------------------------------------------------------
    // version-gated methods
    // -----------------------------------------------------------------

#if D_ENV_DB2_DETECTED

    #if D_ENV_DB2_HAS_TEMPORAL_TABLES
    // query_as_of
    //   function: system-time temporal query —
    // SELECT ... FROM <t> FOR SYSTEM_TIME AS OF <ts>. Available since
    // Db2 10.1.
    auto query_as_of(
        const std::string& _table,
        const std::string& _timestamp
    ) const -> DResult<std::unique_ptr<DResultSet<struct DDb2ResultSetImpl>>>;
    #endif

    #if D_ENV_DB2_HAS_COLUMN_ORGANIZED
    // create_column_organized
    //   function: CREATE TABLE ... ORGANIZE BY COLUMN (BLU
    // Acceleration). Available since Db2 10.5.
    D_NODISCARD DResult<bool> create_column_organized(
        const std::string& _table,
        const std::string& _schema_spec
    );
    #endif

#endif  // D_ENV_DB2_DETECTED

private:
    DDb2ConnectConfig m_db2_config;

    DDb2Connection& self()
    {
        return *this;
    }

    const DDb2Connection& self() const
    {
        return *this;
    }
};


//==============================================================================
// 8.  FORWARD DECLARATIONS
//==============================================================================

// DDb2ResultSetImpl
//   struct: forward declaration of the Db2 result set implementation
// (wraps the CLI statement handle and bound column buffers).
// forward declarations
struct DDb2ResultSetImpl;

// DDb2StatementImpl
//   struct: forward declaration of the Db2 prepared statement
// implementation (wraps an SQLHSTMT handle).
// forward declarations
struct DDb2StatementImpl;

// ===========================================================================
//                   CAPABILITY DETECTION (traits & concepts)
// ===========================================================================
//   Folded in from the former db2_traits.hpp / db2_concepts.hpp
// so detection lives with the connection it describes. Traits build at C++17;
// concepts appear under C++20.


//==============================================================================
// 9.  EXPRESSION DETECTORS
//==============================================================================

// -------------------------------------------------------------------------
// A.  parameterized execution
// -------------------------------------------------------------------------

// db2_exec_params_t
//   detector: exec_params(const std::string&,
// const std::vector<std::string>&) method.
// binds positional parameter markers (?) and executes.
template<typename T>
using db2_exec_params_t = decltype(std::declval<T&>().exec_params(
    std::declval<const std::string&>(),
    std::declval<const std::vector<std::string>&>()));

// -------------------------------------------------------------------------
// B.  server-side named prepare / execute
// -------------------------------------------------------------------------

// db2_prepare_named_t
//   detector: prepare_named(const std::string&, const std::string&)
// method. associates a name with a prepared statement handle.
template<typename T>
using db2_prepare_named_t = decltype(std::declval<T&>().prepare_named(
    std::declval<const std::string&>(),
    std::declval<const std::string&>()));

// db2_execute_named_t
//   detector: execute_named(const std::string&,
// const std::vector<std::string>&) method. executes a previously
// named prepared statement.
template<typename T>
using db2_execute_named_t = decltype(std::declval<T&>().execute_named(
    std::declval<const std::string&>(),
    std::declval<const std::vector<std::string>&>()));

// -------------------------------------------------------------------------
// C.  compound SQL
// -------------------------------------------------------------------------

// db2_begin_compound_t
//   detector: begin_compound(bool) method.
// begins a compound SQL block (atomic when the flag is set).
template<typename T>
using db2_begin_compound_t = decltype(std::declval<T&>().begin_compound(
    std::declval<bool>()));

// db2_add_compound_t
//   detector: add_compound(const std::string&) method.
// appends a statement to the pending compound block.
template<typename T>
using db2_add_compound_t = decltype(std::declval<T&>().add_compound(
    std::declval<const std::string&>()));

// db2_end_compound_t
//   detector: end_compound() method.
// dispatches the pending compound block.
template<typename T>
using db2_end_compound_t = decltype(std::declval<T&>().end_compound());

// -------------------------------------------------------------------------
// D.  catalog / schema introspection
// -------------------------------------------------------------------------

// db2_has_table_t
//   detector: has_table(const std::string&) const method.
// probes SYSCAT.TABLES.
template<typename T>
using db2_has_table_t = decltype(std::declval<const T&>().has_table(
                            std::declval<const std::string&>()));

// db2_list_tables_t
//   detector: list_tables() const method.
// queries SYSCAT.TABLES.
template<typename T>
using db2_list_tables_t = decltype(std::declval<const T&>().list_tables());

// db2_list_schemas_t
//   detector: list_schemas() const method.
// queries SYSCAT.SCHEMATA.
template<typename T>
using db2_list_schemas_t = decltype(std::declval<const T&>().list_schemas());

// -------------------------------------------------------------------------
// E.  escaping
// -------------------------------------------------------------------------

// db2_escape_literal_t
//   detector: escape_literal(const std::string&) const method.
template<typename T>
using db2_escape_literal_t = decltype(std::declval<const T&>().escape_literal(
                                 std::declval<const std::string&>()));

// db2_escape_identifier_t
//   detector: escape_identifier(const std::string&) const method.
template<typename T>
using db2_escape_identifier_t =
    decltype(std::declval<const T&>().escape_identifier(
        std::declval<const std::string&>()));

// -------------------------------------------------------------------------
// F.  diagnostics
// -------------------------------------------------------------------------

// db2_sqlcode_t
//   detector: get_sqlcode() const method.
// returns the SQLCODE of the most recent statement.
template<typename T>
using db2_sqlcode_t = decltype(std::declval<const T&>().get_sqlcode());

// db2_sqlstate_t
//   detector: get_sqlstate() const method.
// returns the five-character SQLSTATE of the most recent statement.
template<typename T>
using db2_sqlstate_t = decltype(std::declval<const T&>().get_sqlstate());

// db2_get_warning_t
//   detector: get_warning() const method.
// returns the most recent diagnostic warning text.
template<typename T>
using db2_get_warning_t = decltype(std::declval<const T&>().get_warning());

// -------------------------------------------------------------------------
// G.  LOB streaming
// -------------------------------------------------------------------------

// db2_lob_read_t
//   detector: lob_read(const std::string&, std::size_t) method.
template<typename T>
using db2_lob_read_t = decltype(std::declval<T&>().lob_read(
    std::declval<const std::string&>(),
    std::declval<std::size_t>()));

// db2_lob_write_t
//   detector: lob_write(const std::string&, const char*, std::size_t)
// method.
template<typename T>
using db2_lob_write_t = decltype(std::declval<T&>().lob_write(
    std::declval<const std::string&>(),
    std::declval<const char*>(),
    std::declval<std::size_t>()));

// -------------------------------------------------------------------------
// H.  array / row-set bulk insert
// -------------------------------------------------------------------------

// db2_array_insert_t
//   detector: array_insert(const std::string&,
// const std::vector<std::vector<std::string>>&) method.
// performs a row-set bound INSERT.
template<typename T>
using db2_array_insert_t = decltype(std::declval<T&>().array_insert(
    std::declval<const std::string&>(),
    std::declval<const std::vector<std::vector<std::string>>&>()));

// -------------------------------------------------------------------------
// I.  XML operations
// -------------------------------------------------------------------------

// db2_xml_insert_t
//   detector: xml_insert(const std::string&, const std::string&)
// method. inserts an XML document into an XML column.
template<typename T>
using db2_xml_insert_t = decltype(std::declval<T&>().xml_insert(
    std::declval<const std::string&>(),
    std::declval<const std::string&>()));

// db2_xquery_t
//   detector: xquery(const std::string&) const method.
// executes a native XQuery expression.
template<typename T>
using db2_xquery_t = decltype(std::declval<const T&>().xquery(
    std::declval<const std::string&>()));

// -------------------------------------------------------------------------
// J.  MERGE upsert
// -------------------------------------------------------------------------

// db2_merge_t
//   detector: merge(const std::string&) method.
// executes a MERGE INTO ... statement.
template<typename T>
using db2_merge_t = decltype(std::declval<T&>().merge(
    std::declval<const std::string&>()));


//==============================================================================
// 10. TAGGED CAPABILITY TRAITS (struct-based)
//==============================================================================

// has_db2_params
//   trait: checks if type T supports parameterized execution
// (exec_params).
template<typename T>
struct has_db2_params : djinterp::conjunction<
    is_detected<db2_exec_params_t, clean_t<T>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename T>
    constexpr bool has_db2_params_v = has_db2_params<clean_t<T>>::value;
#endif

// has_db2_named_statements
//   trait: checks if type T supports server-side named prepared
// statements (prepare_named + execute_named).
template<typename T>
struct has_db2_named_statements : djinterp::conjunction<
    is_detected<db2_prepare_named_t, clean_t<T>>,
    is_detected<db2_execute_named_t, clean_t<T>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename T>
    constexpr bool has_db2_named_statements_v =
        has_db2_named_statements<clean_t<T>>::value;
#endif

// has_db2_compound
//   trait: checks if type T supports compound SQL blocks
// (begin_compound + add_compound + end_compound).
template<typename T>
struct has_db2_compound : djinterp::conjunction<
    is_detected<db2_begin_compound_t, clean_t<T>>,
    is_detected<db2_add_compound_t, clean_t<T>>,
    is_detected<db2_end_compound_t, clean_t<T>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename T>
    constexpr bool has_db2_compound_v = has_db2_compound<clean_t<T>>::value;
#endif

// has_db2_schema_query
//   trait: checks if type T supports catalog introspection
// (has_table + list_tables + list_schemas).
template<typename T>
struct has_db2_schema_query : djinterp::conjunction<
    is_detected<db2_has_table_t, clean_t<T>>,
    is_detected<db2_list_tables_t, clean_t<T>>,
    is_detected<db2_list_schemas_t, clean_t<T>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename T>
    constexpr bool has_db2_schema_query_v =
        has_db2_schema_query<clean_t<T>>::value;
#endif

// has_db2_escape
//   trait: checks if type T supports Db2 escaping
// (escape_literal + escape_identifier).
template<typename T>
struct has_db2_escape : djinterp::conjunction<
    is_detected<db2_escape_literal_t, clean_t<T>>,
    is_detected<db2_escape_identifier_t, clean_t<T>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename T>
    constexpr bool has_db2_escape_v = has_db2_escape<clean_t<T>>::value;
#endif

// has_db2_diagnostics
//   trait: checks if type T supports Db2 diagnostics
// (get_sqlcode + get_sqlstate + get_warning).
template<typename T>
struct has_db2_diagnostics : djinterp::conjunction<
    is_detected<db2_sqlcode_t, clean_t<T>>,
    is_detected<db2_sqlstate_t, clean_t<T>>,
    is_detected<db2_get_warning_t, clean_t<T>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename T>
    constexpr bool has_db2_diagnostics_v =
        has_db2_diagnostics<clean_t<T>>::value;
#endif

// has_db2_lob
//   trait: checks if type T supports LOB streaming
// (lob_read + lob_write).
template<typename T>
struct has_db2_lob : djinterp::conjunction<
    is_detected<db2_lob_read_t, clean_t<T>>,
    is_detected<db2_lob_write_t, clean_t<T>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename T>
    constexpr bool has_db2_lob_v = has_db2_lob<clean_t<T>>::value;
#endif

// has_db2_array_insert
//   trait: checks if type T supports row-set bulk insert
// (array_insert).
template<typename T>
struct has_db2_array_insert : djinterp::conjunction<
    is_detected<db2_array_insert_t, clean_t<T>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename T>
    constexpr bool has_db2_array_insert_v =
        has_db2_array_insert<clean_t<T>>::value;
#endif

// has_db2_xml
//   trait: checks if type T supports native XML operations
// (xml_insert + xquery).
template<typename T>
struct has_db2_xml : djinterp::conjunction<
    is_detected<db2_xml_insert_t, clean_t<T>>,
    is_detected<db2_xquery_t, clean_t<T>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename T>
    constexpr bool has_db2_xml_v = has_db2_xml<clean_t<T>>::value;
#endif

// has_db2_merge
//   trait: checks if type T supports MERGE upsert (merge).
template<typename T>
struct has_db2_merge : djinterp::conjunction<
    is_detected<db2_merge_t, clean_t<T>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename T>
    constexpr bool has_db2_merge_v = has_db2_merge<clean_t<T>>::value;
#endif

// is_db2_connection
//   trait: compound trait verifying type T implements an IBM Db2
// connection interface (generic connection + diagnostics + escape +
// schema queries + parameterized execution).
template<typename T>
struct is_db2_connection : djinterp::conjunction<
    is_connection<clean_t<T>>,
    has_db2_params<clean_t<T>>,
    has_db2_diagnostics<clean_t<T>>,
    has_db2_escape<clean_t<T>>,
    has_db2_schema_query<clean_t<T>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename T>
    constexpr bool is_db2_connection_v = is_db2_connection<clean_t<T>>::value;
#endif


//==============================================================================
// 11. TAGLESS CAPABILITY TRAITS (constexpr bool)
//==============================================================================

// -------------------------------------------------------------------------
// A.  individual capability tags
// -------------------------------------------------------------------------

// db2_can_exec_params
//   tagless trait: true if T has exec_params().
template<typename T,
         typename = void>
constexpr bool db2_can_exec_params = false;

template<typename T>
constexpr bool db2_can_exec_params<T,
    std::void_t<db2_exec_params_t<T>>> = true;

// db2_can_prepare_named
//   tagless trait: true if T has prepare_named().
template<typename T,
         typename = void>
constexpr bool db2_can_prepare_named = false;

template<typename T>
constexpr bool db2_can_prepare_named<T,
    std::void_t<db2_prepare_named_t<T>>> = true;

// db2_can_compound
//   tagless trait: true if T has begin_compound().
template<typename T,
         typename = void>
constexpr bool db2_can_compound = false;

template<typename T>
constexpr bool db2_can_compound<T,
    std::void_t<db2_begin_compound_t<T>>> = true;

// db2_can_query_schema
//   tagless trait: true if T has has_table().
template<typename T,
         typename = void>
constexpr bool db2_can_query_schema = false;

template<typename T>
constexpr bool db2_can_query_schema<T,
    std::void_t<db2_has_table_t<T>>> = true;

// db2_can_escape_literal
//   tagless trait: true if T has escape_literal().
template<typename T,
         typename = void>
constexpr bool db2_can_escape_literal = false;

template<typename T>
constexpr bool db2_can_escape_literal<T,
    std::void_t<db2_escape_literal_t<T>>> = true;

// db2_can_diagnose
//   tagless trait: true if T has get_sqlcode().
template<typename T,
         typename = void>
constexpr bool db2_can_diagnose = false;

template<typename T>
constexpr bool db2_can_diagnose<T,
    std::void_t<db2_sqlcode_t<T>>> = true;

// db2_can_stream_lob
//   tagless trait: true if T has lob_read().
template<typename T,
         typename = void>
constexpr bool db2_can_stream_lob = false;

template<typename T>
constexpr bool db2_can_stream_lob<T,
    std::void_t<db2_lob_read_t<T>>> = true;

// db2_can_array_insert
//   tagless trait: true if T has array_insert().
template<typename T,
         typename = void>
constexpr bool db2_can_array_insert = false;

template<typename T>
constexpr bool db2_can_array_insert<T,
    std::void_t<db2_array_insert_t<T>>> = true;

// db2_can_xquery
//   tagless trait: true if T has xquery().
template<typename T,
         typename = void>
constexpr bool db2_can_xquery = false;

template<typename T>
constexpr bool db2_can_xquery<T,
    std::void_t<db2_xquery_t<T>>> = true;

// db2_can_merge
//   tagless trait: true if T has merge().
template<typename T,
         typename = void>
constexpr bool db2_can_merge = false;

template<typename T>
constexpr bool db2_can_merge<T,
    std::void_t<db2_merge_t<T>>> = true;

// -------------------------------------------------------------------------
// B.  compound capability tags
// -------------------------------------------------------------------------

// db2_does_named_statements
//   tagless trait: true if T supports server-side named statements.
template<typename T,
         typename = void>
constexpr bool db2_does_named_statements = false;

template<typename T>
constexpr bool db2_does_named_statements<T, std::void_t<
    db2_prepare_named_t<T>,
    db2_execute_named_t<T>>> = true;

// db2_does_compound
//   tagless trait: true if T supports compound SQL blocks.
template<typename T,
         typename = void>
constexpr bool db2_does_compound = false;

template<typename T>
constexpr bool db2_does_compound<T, std::void_t<
    db2_begin_compound_t<T>,
    db2_add_compound_t<T>,
    db2_end_compound_t<T>>> = true;

// db2_does_schema_query
//   tagless trait: true if T supports the full catalog-introspection
// surface.
template<typename T,
         typename = void>
constexpr bool db2_does_schema_query = false;

template<typename T>
constexpr bool db2_does_schema_query<T, std::void_t<
    db2_has_table_t<T>,
    db2_list_tables_t<T>,
    db2_list_schemas_t<T>>> = true;

// db2_does_diagnostics
//   tagless trait: true if T supports the full diagnostics surface.
template<typename T,
         typename = void>
constexpr bool db2_does_diagnostics = false;

template<typename T>
constexpr bool db2_does_diagnostics<T, std::void_t<
    db2_sqlcode_t<T>,
    db2_sqlstate_t<T>,
    db2_get_warning_t<T>>> = true;

// db2_does_lob
//   tagless trait: true if T supports the full LOB-streaming surface.
template<typename T,
         typename = void>
constexpr bool db2_does_lob = false;

template<typename T>
constexpr bool db2_does_lob<T, std::void_t<
    db2_lob_read_t<T>,
    db2_lob_write_t<T>>> = true;

// db2_does_xml
//   tagless trait: true if T supports the full native-XML surface.
template<typename T,
         typename = void>
constexpr bool db2_does_xml = false;

template<typename T>
constexpr bool db2_does_xml<T, std::void_t<
    db2_xml_insert_t<T>,
    db2_xquery_t<T>>> = true;

// db2_is_full_connection
//   tagless trait: true if T satisfies the complete IBM Db2
// connection interface.
template<typename T>
constexpr bool db2_is_full_connection =
    ( is_connectable<clean_t<T>>          &&
      db2_can_exec_params<clean_t<T>>     &&
      db2_can_diagnose<clean_t<T>>        &&
      db2_can_escape_literal<clean_t<T>>  &&
      db2_can_query_schema<clean_t<T>> );


//==============================================================================
// 12. SFINAE HELPERS
//==============================================================================

// enable_if_db2_connection
//   type: SFINAE helper for IBM Db2 connection constraints.
template<typename T>
using enable_if_db2_connection =
    typename std::enable_if<is_db2_connection<clean_t<T>>::value>::type;

// enable_if_has_db2_compound
//   type: SFINAE helper for Db2 compound-SQL constraints.
template<typename T>
using enable_if_has_db2_compound =
    typename std::enable_if<has_db2_compound<clean_t<T>>::value>::type;

// enable_if_has_db2_lob
//   type: SFINAE helper for Db2 LOB-streaming constraints.
template<typename T>
using enable_if_has_db2_lob =
    typename std::enable_if<has_db2_lob<clean_t<T>>::value>::type;

// enable_if_has_db2_xml
//   type: SFINAE helper for Db2 native-XML constraints.
template<typename T>
using enable_if_has_db2_xml =
    typename std::enable_if<has_db2_xml<clean_t<T>>::value>::type;

// enable_if_has_db2_merge
//   type: SFINAE helper for Db2 MERGE constraints.
template<typename T>
using enable_if_has_db2_merge =
    typename std::enable_if<has_db2_merge<clean_t<T>>::value>::type;


//==============================================================================
// 13. C++20 CONCEPTS
//==============================================================================
//   The IBM Db2 classification concepts, folded in from the former
// db2_concepts.hpp.  Each forwards to a trait / tagless capability declared
// above.  Gated on concept support so the traits remain usable at the C++17
// baseline (matching functor.hpp / monoid.hpp).

#if D_ENV_CPP_FEATURE_LANG_CONCEPTS

// =============================================================================
// A.   Core Db2 Connection Concepts
// =============================================================================

// Db2_connection
//   concept: constrains types implementing the IBM Db2 connection
// interface. Suffixed with `_c` to avoid clashing with the
// DDb2Connection class type.
template<typename Type>
concept Db2_connection =
    is_db2_connection<clean_t<Type>>::value;

// non_db2_connection
//   concept: constrains types that do not implement the Db2 connection
// interface.
template<typename Type>
concept non_db2_connection =
    !Db2_connection<Type>;

// db2_params_connection
//   concept: constrains Db2 connections supporting parameterized
// execution.
template<typename Type>
concept db2_params_connection =
    has_db2_params<clean_t<Type>>::value;

// db2_named_statement_connection
//   concept: constrains Db2 connections supporting server-side named
// prepared statements.
template<typename Type>
concept db2_named_statement_connection =
    has_db2_named_statements<clean_t<Type>>::value;

// db2_compound_connection
//   concept: constrains Db2 connections supporting compound SQL blocks.
template<typename Type>
concept db2_compound_connection =
    has_db2_compound<clean_t<Type>>::value;

// db2_schema_query_connection
//   concept: constrains Db2 connections supporting catalog
// introspection (SYSCAT / SYSIBM).
template<typename Type>
concept db2_schema_query_connection =
    has_db2_schema_query<clean_t<Type>>::value;

// db2_escape_connection
//   concept: constrains Db2 connections supporting literal and
// identifier escaping.
template<typename Type>
concept db2_escape_connection =
    has_db2_escape<clean_t<Type>>::value;

// db2_diagnostics_connection
//   concept: constrains Db2 connections exposing SQLCODE / SQLSTATE
// diagnostics.
template<typename Type>
concept db2_diagnostics_connection =
    has_db2_diagnostics<clean_t<Type>>::value;

// db2_lob_connection
//   concept: constrains Db2 connections supporting LOB streaming.
template<typename Type>
concept db2_lob_connection =
    has_db2_lob<clean_t<Type>>::value;

// db2_array_insert_connection
//   concept: constrains Db2 connections supporting row-set bulk insert.
template<typename Type>
concept db2_array_insert_connection =
    has_db2_array_insert<clean_t<Type>>::value;

// db2_xml_connection
//   concept: constrains Db2 connections supporting native XML
// operations.
template<typename Type>
concept db2_xml_connection =
    has_db2_xml<clean_t<Type>>::value;

// db2_merge_connection
//   concept: constrains Db2 connections supporting MERGE upsert.
template<typename Type>
concept db2_merge_connection =
    has_db2_merge<clean_t<Type>>::value;

// =============================================================================
// B.  Db2 Capability Concepts
// =============================================================================

// db2_params_capable_connection
//   concept: constrains types exposing exec_params(query, params).
template<typename Type>
concept db2_params_capable_connection =
    db2_can_exec_params<clean_t<Type>>;

// db2_named_preparable_connection
//   concept: constrains types exposing prepare_named(name, sql).
template<typename Type>
concept db2_named_preparable_connection =
    db2_can_prepare_named<clean_t<Type>>;

// db2_compound_capable_connection
//   concept: constrains types exposing begin_compound(atomic).
template<typename Type>
concept db2_compound_capable_connection =
    db2_can_compound<clean_t<Type>>;

// db2_schema_queryable_connection
//   concept: constrains types exposing has_table(name).
template<typename Type>
concept db2_schema_queryable_connection =
    db2_can_query_schema<clean_t<Type>>;

// db2_escapable_connection
//   concept: constrains types exposing escape_literal(input).
template<typename Type>
concept db2_escapable_connection =
    db2_can_escape_literal<clean_t<Type>>;

// db2_diagnosable_connection
//   concept: constrains types exposing get_sqlcode().
template<typename Type>
concept db2_diagnosable_connection =
    db2_can_diagnose<clean_t<Type>>;

// db2_lob_streamable_connection
//   concept: constrains types exposing lob_read(locator, length).
template<typename Type>
concept db2_lob_streamable_connection =
    db2_can_stream_lob<clean_t<Type>>;

// db2_array_insertable_connection
//   concept: constrains types exposing array_insert(sql, rows).
template<typename Type>
concept db2_array_insertable_connection =
    db2_can_array_insert<clean_t<Type>>;

// db2_xquery_capable_connection
//   concept: constrains types exposing xquery(expr).
template<typename Type>
concept db2_xquery_capable_connection =
    db2_can_xquery<clean_t<Type>>;

// db2_mergeable_connection
//   concept: constrains types exposing merge(sql).
template<typename Type>
concept db2_mergeable_connection =
    db2_can_merge<clean_t<Type>>;


//==============================================================================
// 100. Tagless Db2 Capability Concepts
//==============================================================================

// db2_named_statement_full
//   concept: constrains types satisfying the full tagless named-
// statement capability set.
template<typename Type>
concept db2_named_statement_full =
    db2_does_named_statements<clean_t<Type>>;

// db2_compound_full
//   concept: constrains types satisfying the full tagless compound-SQL
// capability set.
template<typename Type>
concept db2_compound_full =
    db2_does_compound<clean_t<Type>>;

// db2_schema_queryable
//   concept: constrains types satisfying the full tagless catalog-
// introspection capability set.
template<typename Type>
concept db2_schema_queryable =
    db2_does_schema_query<clean_t<Type>>;

// db2_diagnosable
//   concept: constrains types satisfying the full tagless diagnostics
// capability set.
template<typename Type>
concept db2_diagnosable =
    db2_does_diagnostics<clean_t<Type>>;

// db2_lob_streamable
//   concept: constrains types satisfying the full tagless LOB-streaming
// capability set.
template<typename Type>
concept db2_lob_streamable =
    db2_does_lob<clean_t<Type>>;

// db2_xml_capable
//   concept: constrains types satisfying the full tagless native-XML
// capability set.
template<typename Type>
concept db2_xml_capable =
    db2_does_xml<clean_t<Type>>;

// db2_full_connection
//   concept: constrains types satisfying the complete tagless Db2
// connection capability set.
template<typename Type>
concept db2_full_connection =
    db2_is_full_connection<clean_t<Type>>;

#endif  // D_ENV_CPP_FEATURE_LANG_CONCEPTS

NS_END  // db2
NS_END  // db
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_DB_DB2_HPP
