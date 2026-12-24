/*******************************************************************************
* djinterp [db]                                                       oracle.hpp
*
* djinterp Oracle Database connection module:
*   This header provides the Oracle-specific connection implementation and
* associated data type infrastructure for the djinterp database module,
* including:
*   - OCI SQLT_* type code enumeration for bind/define operations
*   - SQLT-to-field_type mapping
*   - compile-time feature availability gated on THREE axes:
*     1. server version (D_ENV_ORA_VERSION_AT_LEAST)
*     2. edition (D_ENV_ORA_EDITION_XE / SE2 / EE)
*     3. separately-licensed EE options (D_ENV_ORA_OPTION_*)
*   - Oracle-specific connection configuration (service name / SID,
*     TNS connect descriptor, Easy Connect syntax, wallet, session mode)
*   - the concrete DOracleConnection CRTP leaf class with statement
*     caching, batch DML, LOB operations, PL/SQL execution, flashback
*     query, DBMS_OUTPUT capture, edition-based redefinition, SODA,
*     continuous query notification, and schema introspection
*   - version-gated method declarations for 23ai features (JSON duality,
*     SQL domains, boolean type, property graph, SQL Firewall)
*
*   Oracle Database has the richest and most complex feature matrix of
* any supported vendor:
*   - commercial RDBMS: features depend on license, not just version
*   - OCI (Oracle Call Interface): handle-based C API with OCIEnv,
*     OCIError, OCISvcCtx, OCIStmt hierarchy
*   - SQLT_* type codes: used for binding and defining column values,
*     distinct from both PG OIDs and MySQL MYSQL_TYPE_*
*   - PL/SQL: first-class procedural language with packages, triggers,
*     types, and native compilation
*   - multitenant: CDB/PDB architecture mandatory from 21c
*
*   LAYER DIAGRAM:
*     DOracleConnection (this file)
*       -> DDatabaseConnection<DOracleConnection, DDatabaseType::oracle>
*         -> DConnectionTemplate<DOracleConnection, DDatabaseType::oracle>
*           -> DConnection<DOracleConnection>
*
*   PORTABILITY:
*   This header requires C++17 or later. It does not include <oci.h>; the
* concrete _impl method definitions in oracle.cpp include it.
*
*   DETECTION:
*   Also carries this database's capability-detection traits and C++20 concepts
* (trailing sections), folded in from oracle_traits.hpp and the matching
* *_concepts.hpp; detection now lives with the connection. Concepts gated on
* concept support.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/db/cpp/oracle/oracle.hpp"
*     using namespace djinterp::db;
*     DFieldType t = oracle::oci_sqlt_to_field_type(
*         D_OCI_SQLT_STR_V);  // DOciSqlt::sqlt_str's value
*     static_assert(!oracle::is_oci_connection<int>::value, "");
*
*   Out of the stable set: a preview. DOracleConnection and its configuration
* are declared, and no source defines the connection's operations yet, so a
* program that calls one compiles and does not link; a program uses the type
* mapping, the traits and the C++20 concepts. The connection's interface may
* change before its operations have code.
*
* OPTIONS
* -------
*   DOraConnectConfig, which a connection will take: the service name, SID, TNS
* descriptor or alias, the wallet, the session mode (DOciSessionMode), the
* edition, NLS_LANG, the statement cache and events.
*
* CONFIGURATION
* -------------
*   C++17. Its capabilities read env_oracle.h, whose detection a program asks
* for with D_CFG_ENV_USING_ORACLE (cfg_env_oracle.h); the sections it gates are
* left out without it.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/modules/db/cpp/oracle/oracle.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.03.26
*                                                            revised: 2026.12.29
*******************************************************************************/

#ifndef DJINTERP_DB_ORACLE_HPP
#define DJINTERP_DB_ORACLE_HPP 1

// djinterp
#include "../../../../env/env.h"  // D_ENV_LANG_IS_CPP17_OR_HIGHER: the floor
// re_std
#include "../../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint16_t,
                                                          // uint32_t, int64_t,
                                                          // uint64_t, ...

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// djinterp
#include "../db_common.hpp"                       // NS_ORACLE
#include "../database_connection.hpp"             // DDatabaseConnection,
                                                  // DConnectionConfig,
                                                  // DDatabaseType
#include "./oracle_codes.hpp"                     // its enums' values
#include "../../env/oracle/env_oracle.h"          // D_ENV_ORA_*
#include "../../../../cpp/meta/type_utility.hpp"  // clean_t, DSelf


NS_DJINTERP
NS_DB
NS_ORACLE


//==============================================================================
// 1.  OCI SQLT TYPE CODES
//==============================================================================
// OCI uses SQLT_* constants for binding (OCIBindByPos/Name) and defining
// (OCIDefineByPos) column/parameter types. These constants are stable
// across all OCI versions. Declared as a scoped enum so that <oci.h>
// does not need to be included.
//
// Source: OCI Programmer's Guide and oci.h / ocidfn.h

// DOciSqlt
//   enumeration: OCI external data type codes (SQLT_*).
// Values: oracle_codes.hpp, 1.
enum class DOciSqlt : re_std::uint16_t
{
    sqlt_chr           = D_OCI_SQLT_CHR_V,
    sqlt_str           = D_OCI_SQLT_STR_V,
    sqlt_afc           = D_OCI_SQLT_AFC_V,
    sqlt_vcs           = D_OCI_SQLT_VCS_V,
    sqlt_lng           = D_OCI_SQLT_LNG_V,
    sqlt_num           = D_OCI_SQLT_NUM_V,
    sqlt_int           = D_OCI_SQLT_INT_V,
    sqlt_flt           = D_OCI_SQLT_FLT_V,
    sqlt_vnu           = D_OCI_SQLT_VNU_V,
    sqlt_pdn           = D_OCI_SQLT_PDN_V,
    sqlt_bfloat        = D_OCI_SQLT_BFLOAT_V,
    sqlt_bdouble       = D_OCI_SQLT_BDOUBLE_V,
    sqlt_dat           = D_OCI_SQLT_DAT_V,
    sqlt_timestamp     = D_OCI_SQLT_TIMESTAMP_V,
    sqlt_timestamp_tz  = D_OCI_SQLT_TIMESTAMP_TZ_V,
    sqlt_timestamp_ltz = D_OCI_SQLT_TIMESTAMP_LTZ_V,
    sqlt_interval_ym   = D_OCI_SQLT_INTERVAL_YM_V,
    sqlt_interval_ds   = D_OCI_SQLT_INTERVAL_DS_V,
    sqlt_bin           = D_OCI_SQLT_BIN_V,
    sqlt_lbi           = D_OCI_SQLT_LBI_V,
    sqlt_lvb           = D_OCI_SQLT_LVB_V,
    sqlt_clob          = D_OCI_SQLT_CLOB_V,
    sqlt_blob          = D_OCI_SQLT_BLOB_V,
    sqlt_bfile         = D_OCI_SQLT_BFILE_V,
    sqlt_nty           = D_OCI_SQLT_NTY_V,
    sqlt_ref           = D_OCI_SQLT_REF_V,
    sqlt_rset          = D_OCI_SQLT_RSET_V,
    sqlt_rid           = D_OCI_SQLT_RID_V,
    sqlt_rdd           = D_OCI_SQLT_RDD_V,
    sqlt_nchar         = D_OCI_SQLT_NCHAR_V,
    sqlt_nvarchar      = D_OCI_SQLT_NVARCHAR_V,
    sqlt_nclob         = D_OCI_SQLT_NCLOB_V,
    sqlt_json          = D_OCI_SQLT_JSON_V,
    sqlt_bol           = D_OCI_SQLT_BOL_V,
    sqlt_xml           = D_OCI_SQLT_XML_V
};


//==============================================================================
// 2.  SQLT-TO-FIELD_TYPE MAPPING
//==============================================================================

// oci_sqlt_to_field_type
//   function: maps an OCI SQLT_* type code to the generic djinterp
// DFieldType.
inline
DFieldType oci_sqlt_to_field_type(
    re_std::uint16_t _sqlt_code
) noexcept
{
    switch (static_cast<DOciSqlt>(_sqlt_code))
    {
        // string types
        case DOciSqlt::sqlt_chr:
        case DOciSqlt::sqlt_str:
        case DOciSqlt::sqlt_afc:
        case DOciSqlt::sqlt_vcs:
        case DOciSqlt::sqlt_lng:
            return DFieldType::string;

        // numeric types
        case DOciSqlt::sqlt_num:
        case DOciSqlt::sqlt_vnu:
        case DOciSqlt::sqlt_pdn:
            return DFieldType::decimal;

        case DOciSqlt::sqlt_int:
            return DFieldType::big_integer;

        case DOciSqlt::sqlt_flt:
        case DOciSqlt::sqlt_bfloat:
        case DOciSqlt::sqlt_bdouble:
            return DFieldType::floating_point;

        // date and time
        case DOciSqlt::sqlt_dat:
            return DFieldType::datetime;

        case DOciSqlt::sqlt_timestamp:
        case DOciSqlt::sqlt_timestamp_tz:
        case DOciSqlt::sqlt_timestamp_ltz:
            return DFieldType::timestamp;

        case DOciSqlt::sqlt_interval_ym:
        case DOciSqlt::sqlt_interval_ds:
            return DFieldType::time;

        // binary / raw
        case DOciSqlt::sqlt_bin:
        case DOciSqlt::sqlt_lbi:
        case DOciSqlt::sqlt_lvb:
            return DFieldType::binary;

        // LOBs
        case DOciSqlt::sqlt_clob:
            return DFieldType::string;

        case DOciSqlt::sqlt_blob:
        case DOciSqlt::sqlt_bfile:
            return DFieldType::binary;

        // JSON
        case DOciSqlt::sqlt_json:
            return DFieldType::json;

        // boolean
        case DOciSqlt::sqlt_bol:
            return DFieldType::boolean;

        // ROWID
        case DOciSqlt::sqlt_rid:
        case DOciSqlt::sqlt_rdd:
            return DFieldType::string;

        // cursor (REF CURSOR)
        case DOciSqlt::sqlt_rset:
            return DFieldType::custom;

        // object, REF
        case DOciSqlt::sqlt_nty:
        case DOciSqlt::sqlt_ref:
            return DFieldType::custom;

        default:
            return DFieldType::custom;
    }
}

// field_type_to_oracle_sql
//   function: returns the SQL type name string for a given DFieldType
// as it would be used in Oracle DDL. Version-dependent types fall
// back to compatible alternatives.
inline
const char* field_type_to_oracle_sql(
    DFieldType _type
) noexcept
{
    switch (_type)
    {
        case DFieldType::null:           return "NULL";

        case DFieldType::boolean:
#if D_ENV_ORA_DETECTED && D_ENV_ORA_HAS_BOOLEAN_TYPE
            return "BOOLEAN";
#else
            return "NUMBER(1)";
#endif

        case DFieldType::integer:        return "NUMBER(10)";
        case DFieldType::big_integer:    return "NUMBER(19)";
        case DFieldType::floating_point: return "BINARY_DOUBLE";
        case DFieldType::decimal:        return "NUMBER";
        case DFieldType::string:         return "VARCHAR2(4000)";
        case DFieldType::binary:         return "RAW(2000)";
        case DFieldType::date:           return "DATE";
        case DFieldType::time:           return "INTERVAL DAY TO SECOND";
        case DFieldType::datetime:       return "DATE";
        case DFieldType::timestamp:      return "TIMESTAMP WITH TIME ZONE";

        case DFieldType::json:
#if D_ENV_ORA_DETECTED && D_ENV_ORA_HAS_JSON_DATA_TYPE
            return "JSON";
#else
            return "CLOB";
#endif

        case DFieldType::xml:            return "XMLTYPE";
        case DFieldType::uuid:           return "RAW(16)";
        case DFieldType::array:          return "CLOB";
        case DFieldType::custom:
        default:                         return "VARCHAR2(4000)";
    }
}


//==============================================================================
// 3.  SESSION MODE
//==============================================================================

// DOciSessionMode
//   enumeration: OCI session modes for OCISessionBegin / OCILogon2.
// Values: oracle_codes.hpp, 2.
enum class DOciSessionMode : re_std::uint32_t
{
    default_mode = D_OCI_SESSION_MODE_DEFAULT_MODE_V,
    sysdba       = D_OCI_SESSION_MODE_SYSDBA_V,
    sysoper      = D_OCI_SESSION_MODE_SYSOPER_V,
    sysasm       = D_OCI_SESSION_MODE_SYSASM_V,
    sysbkp       = D_OCI_SESSION_MODE_SYSBKP_V,
    sysdgd       = D_OCI_SESSION_MODE_SYSDGD_V,
    syskmt       = D_OCI_SESSION_MODE_SYSKMT_V,
    sysrac       = D_OCI_SESSION_MODE_SYSRAC_V,
    prelim_auth  = D_OCI_SESSION_MODE_PRELIM_AUTH_V
};


//==============================================================================
// 4.  FEATURE SUPPORT (compile-time, version × edition × option gated)
//==============================================================================

// ora_type_support
//   struct: compile-time data type availability flags.
struct ora_type_support
{
#if D_ENV_ORA_DETECTED

    // types (version-gated)
    static constexpr bool has_json_functions =
    #if D_ENV_ORA_HAS_JSON_FUNCTIONS
        true;
    #else
        false;
    #endif
    static constexpr bool has_json_data_type =
    #if D_ENV_ORA_HAS_JSON_DATA_TYPE
        true;
    #else
        false;
    #endif
    static constexpr bool has_json_duality_views =
    #if D_ENV_ORA_HAS_JSON_DUALITY_VIEWS
        true;
    #else
        false;
    #endif
    static constexpr bool has_json_schema_validation =
    #if D_ENV_ORA_HAS_JSON_SCHEMA_VALIDATION
        true;
    #else
        false;
    #endif
    static constexpr bool has_soda =
    #if D_ENV_ORA_HAS_SODA
        true;
    #else
        false;
    #endif
    static constexpr bool has_boolean_type =
    #if D_ENV_ORA_HAS_BOOLEAN_TYPE
        true;
    #else
        false;
    #endif
    static constexpr bool has_sql_domains =
    #if D_ENV_ORA_HAS_SQL_DOMAINS
        true;
    #else
        false;
    #endif
    static constexpr bool has_identity_columns =
    #if D_ENV_ORA_HAS_IDENTITY_COLUMNS
        true;
    #else
        false;
    #endif
    static constexpr bool has_virtual_columns =
    #if D_ENV_ORA_HAS_VIRTUAL_COLUMNS
        true;
    #else
        false;
    #endif
    static constexpr bool has_invisible_columns =
    #if D_ENV_ORA_HAS_INVISIBLE_COLUMNS
        true;
    #else
        false;
    #endif
    static constexpr bool has_xml_db =
    #if D_ENV_ORA_HAS_XML_DB
        true;
    #else
        false;
    #endif

#else
    static constexpr bool has_json_functions         = false;
    static constexpr bool has_json_data_type         = false;
    static constexpr bool has_json_duality_views     = false;
    static constexpr bool has_json_schema_validation = false;
    static constexpr bool has_soda                   = false;
    static constexpr bool has_boolean_type           = false;
    static constexpr bool has_sql_domains            = false;
    static constexpr bool has_identity_columns       = false;
    static constexpr bool has_virtual_columns        = false;
    static constexpr bool has_invisible_columns      = false;
    static constexpr bool has_xml_db                 = false;
#endif
};

// ora_feature_support
//   struct: compile-time feature availability flags. Features are
// gated by version, edition, AND licensed options as appropriate.
struct ora_feature_support
{
#if D_ENV_ORA_DETECTED

    // SQL features
    static constexpr bool has_analytic_functions =
    #if D_ENV_ORA_HAS_ANALYTIC_FUNCTIONS
        true;
    #else
        false;
    #endif
    static constexpr bool has_recursive_with =
    #if D_ENV_ORA_HAS_RECURSIVE_WITH
        true;
    #else
        false;
    #endif
    static constexpr bool has_lateral_inline_view =
    #if D_ENV_ORA_HAS_LATERAL_INLINE_VIEW
        true;
    #else
        false;
    #endif
    static constexpr bool has_match_recognize =
    #if D_ENV_ORA_HAS_MATCH_RECOGNIZE
        true;
    #else
        false;
    #endif
    static constexpr bool has_row_limiting =
    #if D_ENV_ORA_HAS_ROW_LIMITING
        true;
    #else
        false;
    #endif
    static constexpr bool has_if_not_exists =
    #if D_ENV_ORA_HAS_IF_NOT_EXISTS
        true;
    #else
        false;
    #endif
    static constexpr bool has_sql_macro =
    #if D_ENV_ORA_HAS_SQL_MACRO
        true;
    #else
        false;
    #endif
    static constexpr bool has_annotations =
    #if D_ENV_ORA_HAS_ANNOTATIONS
        true;
    #else
        false;
    #endif
    static constexpr bool has_model_clause =
    #if D_ENV_ORA_HAS_MODEL_CLAUSE
        true;
    #else
        false;
    #endif
    static constexpr bool has_property_graph =
    #if D_ENV_ORA_HAS_PROPERTY_GRAPH
        true;
    #else
        false;
    #endif

    // multitenant
    static constexpr bool has_multitenant =
    #if D_ENV_ORA_HAS_MULTITENANT
        true;
    #else
        false;
    #endif
    static constexpr bool multitenant_is_mandatory =
    #if D_ENV_ORA_MULTITENANT_IS_MANDATORY
        true;
    #else
        false;
    #endif

    // flashback
    static constexpr bool has_flashback_query =
    #if D_ENV_ORA_HAS_FLASHBACK_QUERY
        true;
    #else
        false;
    #endif
    static constexpr bool has_flashback_data_archive =
    #if D_ENV_ORA_HAS_FLASHBACK_DATA_ARCHIVE
        true;
    #else
        false;
    #endif

    // security
    static constexpr bool has_unified_audit =
    #if D_ENV_ORA_HAS_UNIFIED_AUDIT
        true;
    #else
        false;
    #endif
    static constexpr bool has_sql_firewall =
    #if D_ENV_ORA_HAS_SQL_FIREWALL
        true;
    #else
        false;
    #endif

    // HA (edition + option gated)
    static constexpr bool has_data_guard =
    #if D_ENV_ORA_HAS_DATA_GUARD
        true;
    #else
        false;
    #endif
    static constexpr bool has_rac =
    #if D_ENV_ORA_HAS_RAC
        true;
    #else
        false;
    #endif
    static constexpr bool has_application_continuity =
    #if D_ENV_ORA_HAS_APPLICATION_CONTINUITY
        true;
    #else
        false;
    #endif

    // in-memory (option gated)
    static constexpr bool has_in_memory =
    #if D_ENV_ORA_HAS_IN_MEMORY
        true;
    #else
        false;
    #endif

    // TDE (option gated)
    static constexpr bool has_tde =
    #if D_ENV_ORA_HAS_TDE
        true;
    #else
        false;
    #endif

    // partitioning (option gated)
    static constexpr bool has_interval_partitioning =
    #if D_ENV_ORA_HAS_INTERVAL_PARTITIONING
        true;
    #else
        false;
    #endif

    // OCI
    static constexpr bool has_oci_json =
    #if D_ENV_ORA_HAS_OCI_JSON
        true;
    #else
        false;
    #endif
    static constexpr bool has_oci_soda =
    #if D_ENV_ORA_HAS_OCI_SODA
        true;
    #else
        false;
    #endif
    static constexpr bool has_oci_implicit_results =
    #if D_ENV_ORA_HAS_OCI_IMPLICIT_RESULTS
        true;
    #else
        false;
    #endif

    // composite
    static constexpr bool has_modern_sql =
    #if D_ENV_ORA_HAS_MODERN_SQL
        true;
    #else
        false;
    #endif
    static constexpr bool has_modern_json =
    #if D_ENV_ORA_HAS_MODERN_JSON
        true;
    #else
        false;
    #endif
    static constexpr bool has_23ai_features =
    #if D_ENV_ORA_HAS_23AI_FEATURES
        true;
    #else
        false;
    #endif
    static constexpr bool is_fully_modern =
    #if D_ENV_ORA_IS_FULLY_MODERN
        true;
    #else
        false;
    #endif
    static constexpr bool is_lts =
    #if D_ENV_ORA_IS_LTS
        true;
    #else
        false;
    #endif

    // edition
    static constexpr bool is_enterprise =
    #if D_ENV_ORA_EDITION_EE
        true;
    #else
        false;
    #endif
    static constexpr bool is_standard =
    #if D_ENV_ORA_EDITION_SE2
        true;
    #else
        false;
    #endif
    static constexpr bool is_express =
    #if D_ENV_ORA_EDITION_XE
        true;
    #else
        false;
    #endif

#else
    static constexpr bool has_analytic_functions    = false;
    static constexpr bool has_recursive_with        = false;
    static constexpr bool has_lateral_inline_view   = false;
    static constexpr bool has_match_recognize       = false;
    static constexpr bool has_row_limiting          = false;
    static constexpr bool has_if_not_exists         = false;
    static constexpr bool has_sql_macro             = false;
    static constexpr bool has_annotations           = false;
    static constexpr bool has_model_clause          = false;
    static constexpr bool has_property_graph        = false;
    static constexpr bool has_multitenant           = false;
    static constexpr bool multitenant_is_mandatory  = false;
    static constexpr bool has_flashback_query       = false;
    static constexpr bool has_flashback_data_archive = false;
    static constexpr bool has_unified_audit         = false;
    static constexpr bool has_sql_firewall          = false;
    static constexpr bool has_data_guard            = false;
    static constexpr bool has_rac                   = false;
    static constexpr bool has_application_continuity = false;
    static constexpr bool has_in_memory             = false;
    static constexpr bool has_tde                   = false;
    static constexpr bool has_interval_partitioning = false;
    static constexpr bool has_oci_json              = false;
    static constexpr bool has_oci_soda              = false;
    static constexpr bool has_oci_implicit_results  = false;
    static constexpr bool has_modern_sql            = false;
    static constexpr bool has_modern_json           = false;
    static constexpr bool has_23ai_features         = false;
    static constexpr bool is_fully_modern           = false;
    static constexpr bool is_lts                    = false;
    static constexpr bool is_enterprise             = false;
    static constexpr bool is_standard               = false;
    static constexpr bool is_express                = false;
#endif
};


//==============================================================================
// 5.  VERSION INFORMATION
//==============================================================================

// DOraVersionInfo
//   struct: compile-time version decomposition.
// NOTE: Oracle changed its versioning at 18c. Pre-18c uses four-part
// (12.2.0.1); post-18c uses year-based (19, 21, 23). The encoding
// is MAJOR*10000 + MINOR*100 + UPDATE.
struct DOraVersionInfo
{
#if D_ENV_ORA_DETECTED
    static constexpr bool          detected = true;
    static constexpr re_std::uint32_t id       = D_ENV_ORA_VERSION_ID;
    static constexpr re_std::uint16_t major    = D_ENV_ORA_VERSION_MAJOR;
    static constexpr re_std::uint16_t minor    = D_ENV_ORA_VERSION_MINOR;
    static constexpr bool          is_legacy_versioning =
        D_ENV_ORA_IS_LEGACY_VERSIONING;
    static constexpr const char*   string   = D_ENV_ORA_VERSION_STRING;
#else
    static constexpr bool          detected = false;
    static constexpr re_std::uint32_t id       = 0;
    static constexpr re_std::uint16_t major    = 0;
    static constexpr re_std::uint16_t minor    = 0;
    static constexpr bool          is_legacy_versioning = false;
    static constexpr const char*   string   = "not detected";
#endif

    // at_least
    //   function: returns true if the detected Oracle version is at
    // least the given major version.
    static constexpr
    bool at_least(
        re_std::uint16_t _major
    ) noexcept
    {
        return id >= (_major * 10000u);
    }

    // at_least_legacy
    //   function: returns true if the detected Oracle version is at
    // least (major, minor, update) using the pre-18c encoding.
    static constexpr
    bool at_least_legacy(
        re_std::uint16_t _major,
        re_std::uint16_t _minor,
        re_std::uint16_t _update
    ) noexcept
    {
        return id >= (_major * 10000u + _minor * 100u + _update);
    }
};


//==============================================================================
// 6.  ORACLE CONNECTION CONFIGURATION
//==============================================================================

// DOraConnectConfig
//   struct: Oracle-specific connection configuration. Oracle supports
// multiple connection addressing formats: TNS connect descriptor,
// Easy Connect string, TNS alias, and service name / SID.
struct DOraConnectConfig
{
    DConnectionConfig       m_base;
    std::string             m_service_name;
    std::string             m_sid;
    std::string             m_tns_descriptor;
    std::string             m_tns_alias;
    std::string             m_wallet_location;
    DOciSessionMode        m_session_mode;
    std::string             m_edition;
    std::string             m_nls_lang;
    std::size_t             m_statement_cache_size;
    bool                    m_use_statement_cache;
    bool                    m_enable_events;
    bool                    m_prelim_auth;

    std::map<std::string, std::string> m_session_attributes;

    DOraConnectConfig()
        : m_session_mode(DOciSessionMode::default_mode)
        , m_nls_lang("AMERICAN_AMERICA.AL32UTF8")
        , m_statement_cache_size(20)
        , m_use_statement_cache(true)
        , m_enable_events(false)
        , m_prelim_auth(false)
    {
        m_base.m_host = "localhost";
        m_base.m_port = 1521;
    }

    explicit DOraConnectConfig(const DConnectionConfig& _base)
        : m_base(_base)
        , m_session_mode(DOciSessionMode::default_mode)
        , m_nls_lang("AMERICAN_AMERICA.AL32UTF8")
        , m_statement_cache_size(20)
        , m_use_statement_cache(true)
        , m_enable_events(false)
        , m_prelim_auth(false)
    {}

    // easy_connect
    //   function: factory using Easy Connect syntax.
    // Format: //host[:port]/service_name
    static
    DOraConnectConfig easy_connect(
        const std::string& _host,
        const std::string& _service_name,
        re_std::uint16_t   _port = 1521
    )
    {
        DOraConnectConfig config;

        config.m_base.m_host    = _host;
        config.m_base.m_port    = _port;
        config.m_service_name   = _service_name;

        return config;
    }

    // with_tns_alias
    //   function: factory using a TNS alias (resolved via tnsnames.ora).
    static
    DOraConnectConfig with_tns_alias(
        const std::string& _alias
    )
    {
        DOraConnectConfig config;

        config.m_tns_alias = _alias;

        return config;
    }

    // with_wallet
    //   function: factory for wallet-based authentication.
    static
    DOraConnectConfig with_wallet(
        const std::string& _wallet_path,
        const std::string& _service_name
    )
    {
        DOraConnectConfig config;

        config.m_wallet_location = _wallet_path;
        config.m_service_name    = _service_name;

        return config;
    }
};


//==============================================================================
// 7.  ORACLE CONNECTION
//==============================================================================

// DOracleConnection
//   class: concrete Oracle Database connection implementation via OCI.
// This is the CRTP leaf class; _impl methods are defined in
// oracle.cpp which includes <oci.h>.
//
// Usage:
//   DOracleConnection conn;
//   conn.connect(DOraConnectConfig::easy_connect(
//       "myhost", "myservice"));
//   auto rs = conn.execute_query("SELECT 1 FROM dual");
class DOracleConnection
    : public DDatabaseConnection<DOracleConnection,
                                 DDatabaseType::oracle>
{
public:
    using base_type       = DDatabaseConnection<
        DOracleConnection, DDatabaseType::oracle>;
    using type_support    = ora_type_support;
    using feature_support = ora_feature_support;
    using version_info    = DOraVersionInfo;

    DOracleConnection()
        : base_type()
    {}

    explicit DOracleConnection(const DConnectionConfig& _config)
        : base_type(_config)
    {}

    explicit DOracleConnection(const DOraConnectConfig& _config)
        : base_type(_config.m_base)
        , m_ora_config(_config)
    {}

    ~DOracleConnection() = default;

    // disable copying
    DOracleConnection(
        const DOracleConnection&
    ) = delete;
    DOracleConnection& operator=(
        const DOracleConnection&
    ) = delete;

    // enable moving
    DOracleConnection(
        DOracleConnection&&
    ) noexcept = default;
    DOracleConnection& operator=(
        DOracleConnection&&
    ) noexcept = default;

    // -----------------------------------------------------------------
    // statement caching
    // -----------------------------------------------------------------

    // enable_statement_cache
    //   function: enables OCI statement caching with the given size.
    D_NODISCARD DResult<void> enable_statement_cache(
        std::size_t _size
    )
    {
        return this->run_guarded(
            [this, _size]()
            {
                m_ora_config.m_statement_cache_size = _size;
                m_ora_config.m_use_statement_cache  = true;

                return self().enable_statement_cache_impl(_size);
            });
    }

    // get_statement_cache_size
    //   function: returns the current statement cache size.
    std::size_t get_statement_cache_size() const noexcept
    {
        return m_ora_config.m_statement_cache_size;
    }

    // -----------------------------------------------------------------
    // batch / array DML
    // -----------------------------------------------------------------

    // execute_batch
    //   function: executes a statement with array bindings for the
    // given number of rows. wraps OCIStmtExecute with iters > 1.
    D_NODISCARD DResult<re_std::int64_t> execute_batch(
        const std::string& _query,
        std::size_t        _row_count
    )
    {
        return this->run_guarded(
            [this, &_query, _row_count]()
            {
                return self().execute_batch_impl(_query, _row_count);
            });
    }

    // -----------------------------------------------------------------
    // PL/SQL execution
    // -----------------------------------------------------------------

    // execute_plsql
    //   function: executes an anonymous PL/SQL block.
    D_NODISCARD DResult<void> execute_plsql(
        const std::string& _plsql_block
    )
    {
        return this->run_guarded(
            [this, &_plsql_block]()
            {
                return self().execute_plsql_impl(_plsql_block);
            });
    }

    // -----------------------------------------------------------------
    // DBMS_OUTPUT capture
    // -----------------------------------------------------------------

    // enable_server_output
    //   function: enables DBMS_OUTPUT and captures output lines.
    D_NODISCARD DResult<void> enable_server_output(
        bool _enabled
    )
    {
        return this->run_guarded(
            [this, _enabled]()
            {
                return self().enable_server_output_impl(_enabled);
            });
    }

    // get_server_output
    //   function: retrieves captured DBMS_OUTPUT lines.
    D_NODISCARD DResult<std::vector<std::string>> get_server_output()
    {
        return this->run_guarded(
            [this]()
            {
                return self().get_server_output_impl();
            });
    }

    // -----------------------------------------------------------------
    // flashback query
    // -----------------------------------------------------------------

    // set_scn
    //   function: sets the System Change Number for flashback queries.
    D_NODISCARD DResult<void> set_scn(
        re_std::uint64_t _scn
    )
    {
        return this->run_guarded(
            [this, _scn]()
            {
                return self().set_scn_impl(_scn);
            });
    }

    // set_as_of_timestamp
    //   function: sets the AS OF TIMESTAMP for flashback queries.
    D_NODISCARD DResult<void> set_as_of_timestamp(
        const std::string& _timestamp
    )
    {
        return this->run_guarded(
            [this, &_timestamp]()
            {
                return self().set_as_of_timestamp_impl(_timestamp);
            });
    }

    // -----------------------------------------------------------------
    // edition-based redefinition
    // -----------------------------------------------------------------

    // set_edition
    //   function: sets the session edition for EBR.
    D_NODISCARD DResult<void> set_edition(
        const std::string& _edition
    )
    {
        return this->run_guarded(
            [this, &_edition]()
            {
                return self().set_edition_impl(_edition);
            });
    }

    // -----------------------------------------------------------------
    // connection diagnostics
    // -----------------------------------------------------------------

    // get_instance_name
    //   function: returns the Oracle instance name.
    std::string get_instance_name() const
    {
        return self().get_instance_name_impl();
    }

    // get_service_name
    //   function: returns the service name of this connection.
    std::string get_service_name() const
    {
        return self().get_service_name_impl();
    }

    // get_session_id
    //   function: returns the Oracle session ID (SID).
    re_std::int64_t get_session_id() const
    {
        return self().get_session_id_impl();
    }

    // -----------------------------------------------------------------
    // schema introspection
    // -----------------------------------------------------------------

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

    D_NODISCARD DResult<std::vector<std::string>> list_tables() const
    {
        return this->ask_guarded(
            [this]()
            {
                return self().list_tables_impl();
            });
    }

    // -----------------------------------------------------------------
    // feature queries (compile-time)
    // -----------------------------------------------------------------

    static constexpr
    bool supports_json_data_type() noexcept
    {
        return type_support::has_json_data_type;
    }

    static constexpr
    bool supports_boolean_type() noexcept
    {
        return type_support::has_boolean_type;
    }

    static constexpr
    bool supports_sql_domains() noexcept
    {
        return type_support::has_sql_domains;
    }

    static constexpr
    bool supports_multitenant() noexcept
    {
        return feature_support::has_multitenant;
    }

    static constexpr
    bool supports_flashback_query() noexcept
    {
        return feature_support::has_flashback_query;
    }

    static constexpr
    bool supports_modern_sql() noexcept
    {
        return feature_support::has_modern_sql;
    }

    static constexpr
    bool supports_rac() noexcept
    {
        return feature_support::has_rac;
    }

    static constexpr
    bool supports_in_memory() noexcept
    {
        return feature_support::has_in_memory;
    }

    static constexpr
    bool is_enterprise_edition() noexcept
    {
        return feature_support::is_enterprise;
    }

    static constexpr
    bool is_23ai() noexcept
    {
        return feature_support::has_23ai_features;
    }

    // -----------------------------------------------------------------
    // data type mapping
    // -----------------------------------------------------------------

    static
    DFieldType map_sqlt(
        re_std::uint16_t _sqlt_code
    ) noexcept
    {
        return oci_sqlt_to_field_type(_sqlt_code);
    }

    static
    const char* sql_type_name(
        DFieldType _type
    ) noexcept
    {
        return field_type_to_oracle_sql(_type);
    }

    // -----------------------------------------------------------------
    // Oracle-specific configuration
    // -----------------------------------------------------------------

    const DOraConnectConfig& get_ora_config() const noexcept
    {
        return m_ora_config;
    }

    void set_ora_config(
        const DOraConnectConfig& _config
    )
    {
        m_ora_config   = _config;
        this->m_config = _config.m_base;
    }

    // -----------------------------------------------------------------
    // _impl methods (defined in oracle.cpp)
    // -----------------------------------------------------------------

    DResult<void> connect_impl();
    void disconnect_impl();
    bool is_connected_impl() const;
    bool ping_impl() const;

    auto execute_query_impl(
        const std::string& _query
    ) -> DResult<std::unique_ptr< DResultSet<struct DOracleResultSetImpl>>>;
    DResult<re_std::int64_t> execute_update_impl(
        const std::string& _query
    );
    DResult<bool> execute_impl(
        const std::string& _query
    );

    auto prepare_impl(
        const std::string& _query
    ) -> DResult<std::unique_ptr< DStatement<struct DOracleStatementImpl>>>;

    std::string get_server_version_impl() const;
    std::string get_last_error_impl() const;
    int get_last_error_code_impl() const;
    DResult<re_std::int64_t> get_last_insert_id_impl() const;
    re_std::int64_t get_affected_rows_impl() const;

    // Oracle-specific _impl methods
    DResult<void> enable_statement_cache_impl(
        std::size_t _size
    );
    DResult<re_std::int64_t> execute_batch_impl(
        const std::string& _query,
        std::size_t        _row_count
    );
    DResult<void> execute_plsql_impl(
        const std::string& _plsql_block
    );
    DResult<void> enable_server_output_impl(
        bool _enabled
    );
    DResult<std::vector<std::string>> get_server_output_impl();
    DResult<void> set_scn_impl(
        re_std::uint64_t _scn
    );
    DResult<void> set_as_of_timestamp_impl(
        const std::string& _timestamp
    );
    DResult<void> set_edition_impl(
        const std::string& _edition
    );
    std::string get_instance_name_impl() const;
    std::string get_service_name_impl() const;
    re_std::int64_t get_session_id_impl() const;
    DResult<bool> has_table_impl(
        const std::string& _name
    ) const;
    DResult<std::vector<std::string>> list_tables_impl() const;

    // transaction _impl methods
    DResult<void> begin_transaction_impl();
    DResult<void> commit_impl();
    DResult<void> rollback_impl();

    // version-gated methods

#if D_ENV_ORA_DETECTED
    #if D_ENV_ORA_HAS_OCI_SODA
    // soda_create_collection / soda_get_collection
    //   functions: SODA document access. Available since Oracle 18c.
    D_NODISCARD DResult<void> soda_create_collection(
        const std::string& _name
    );
    auto soda_get_collection(
        const std::string& _name
    ) -> DResult<std::optional<std::string>>;
    #endif

    #if D_ENV_ORA_HAS_OCI_IMPLICIT_RESULTS
    // get_implicit_results
    //   function: retrieves implicit result sets from PL/SQL.
    // Available since Oracle 12.1.
    auto get_implicit_results() -> DResult<std::vector<
               std::unique_ptr<DResultSet<struct DOracleResultSetImpl>>>>;
    #endif

    #if D_ENV_ORA_HAS_OCI_CONTINUOUS_QUERY
    // subscribe / unsubscribe
    //   functions: continuous query notification.
    D_NODISCARD DResult<void> subscribe(
        const std::string& _query
    );
    D_NODISCARD DResult<void> unsubscribe();
    #endif

    #if D_ENV_ORA_HAS_EDITION_BASED_REDEFINITION
    // get_current_edition
    //   function: returns the current session edition name.
    // Available since Oracle 11gR2.
    D_NODISCARD DResult<std::string> get_current_edition() const;
    #endif
#endif  // D_ENV_ORA_DETECTED

private:
    DOraConnectConfig m_ora_config;

    DOracleConnection& self()
    {
        return *this;
    }

    const DOracleConnection& self() const
    {
        return *this;
    }
};


//==============================================================================
// 8.  FORWARD DECLARATIONS
//==============================================================================

// DOracleResultSetImpl
//   struct: forward declaration of the Oracle result set implementation.
// forward declarations
struct DOracleResultSetImpl;

// DOracleStatementImpl
//   struct: forward declaration of the Oracle prepared statement
// implementation.
// forward declarations
struct DOracleStatementImpl;

// ===========================================================================
//                   CAPABILITY DETECTION (traits & concepts)
// ===========================================================================
//   Folded in from the former oracle_traits.hpp / oracle_concepts.hpp
// so detection lives with the connection it describes. Traits build at C++17;
// concepts appear under C++20.


//==============================================================================
// 9.  EXPRESSION DETECTORS
//==============================================================================

// -------------------------------------------------------------------------
// A.  statement caching
// -------------------------------------------------------------------------

// oci_enable_statement_cache_t
//   detector: enable_statement_cache(std::size_t) method.
template<typename T>
using oci_enable_statement_cache_t =
    decltype(std::declval<T&>().enable_statement_cache(
        std::declval<std::size_t>()));

// oci_get_statement_cache_size_t
//   detector: get_statement_cache_size() const method.
template<typename T>
using oci_get_statement_cache_size_t =
    decltype(std::declval<const T&>().get_statement_cache_size());

// -------------------------------------------------------------------------
// B.  batch / array DML
// -------------------------------------------------------------------------

// oci_execute_batch_t
//   detector: execute_batch(const std::string&, std::size_t) method.
template<typename T>
using oci_execute_batch_t = decltype(std::declval<T&>().execute_batch(
    std::declval<const std::string&>(),
    std::declval<std::size_t>()));

// -------------------------------------------------------------------------
// C.  LOB operations
// -------------------------------------------------------------------------

// oci_read_lob_t
//   detector: read_lob() method.
template<typename T>
using oci_read_lob_t = decltype(std::declval<T&>().read_lob());

// oci_write_lob_t
//   detector: write_lob(const std::vector<re_std::uint8_t>&) method.
template<typename T>
using oci_write_lob_t = decltype(std::declval<T&>().write_lob(
    std::declval<const std::vector<re_std::uint8_t>&>()));

// oci_lob_length_t
//   detector: lob_length() const method.
template<typename T>
using oci_lob_length_t = decltype(std::declval<const T&>().lob_length());

// -------------------------------------------------------------------------
// D.  implicit results
// -------------------------------------------------------------------------

// oci_get_implicit_results_t
//   detector: get_implicit_results() method.
template<typename T>
using oci_get_implicit_results_t =
    decltype(std::declval<T&>().get_implicit_results());

// -------------------------------------------------------------------------
// E.  session pooling
// -------------------------------------------------------------------------

// oci_create_session_pool_t
//   detector: create_session_pool(std::size_t) method.
template<typename T>
using oci_create_session_pool_t =
    decltype(std::declval<T&>().create_session_pool(
        std::declval<std::size_t>()));

// oci_get_session_t
//   detector: get_session() method.
template<typename T>
using oci_get_session_t = decltype(std::declval<T&>().get_session());

// -------------------------------------------------------------------------
// F.  server output
// -------------------------------------------------------------------------

// oci_enable_server_output_t
//   detector: enable_server_output(bool) method.
template<typename T>
using oci_enable_server_output_t =
    decltype(std::declval<T&>().enable_server_output(
        std::declval<bool>()));

// oci_get_server_output_t
//   detector: get_server_output() method.
template<typename T>
using oci_get_server_output_t =
    decltype(std::declval<T&>().get_server_output());

// -------------------------------------------------------------------------
// G.  flashback query
// -------------------------------------------------------------------------

// oci_set_scn_t
//   detector: set_scn(re_std::uint64_t) method.
template<typename T>
using oci_set_scn_t = decltype(std::declval<T&>().set_scn(
    std::declval<re_std::uint64_t>()));

// oci_set_as_of_timestamp_t
//   detector: set_as_of_timestamp(const std::string&) method.
template<typename T>
using oci_set_as_of_timestamp_t =
    decltype(std::declval<T&>().set_as_of_timestamp(
        std::declval<const std::string&>()));

// -------------------------------------------------------------------------
// H.  PL/SQL execution
// -------------------------------------------------------------------------

// oci_execute_plsql_t
//   detector: execute_plsql(const std::string&) method.
template<typename T>
using oci_execute_plsql_t = decltype(std::declval<T&>().execute_plsql(
    std::declval<const std::string&>()));

// -------------------------------------------------------------------------
// I.  edition-based redefinition
// -------------------------------------------------------------------------

// oci_set_edition_t
//   detector: set_edition(const std::string&) method.
template<typename T>
using oci_set_edition_t = decltype(std::declval<T&>().set_edition(
    std::declval<const std::string&>()));

// -------------------------------------------------------------------------
// J.  SODA
// -------------------------------------------------------------------------

// oci_soda_create_collection_t
//   detector: soda_create_collection(const std::string&) method.
template<typename T>
using oci_soda_create_collection_t =
    decltype(std::declval<T&>().soda_create_collection(
        std::declval<const std::string&>()));

// oci_soda_get_collection_t
//   detector: soda_get_collection(const std::string&) method.
template<typename T>
using oci_soda_get_collection_t =
    decltype(std::declval<T&>().soda_get_collection(
        std::declval<const std::string&>()));

// -------------------------------------------------------------------------
// K.  connection diagnostics
// -------------------------------------------------------------------------

// oci_get_instance_name_t
//   detector: get_instance_name() const method.
template<typename T>
using oci_get_instance_name_t =
    decltype(std::declval<const T&>().get_instance_name());

// oci_get_service_name_t
//   detector: get_service_name() const method.
template<typename T>
using oci_get_service_name_t =
    decltype(std::declval<const T&>().get_service_name());

// oci_get_session_id_t
//   detector: get_session_id() const method.
template<typename T>
using oci_get_session_id_t =
    decltype(std::declval<const T&>().get_session_id());

// -------------------------------------------------------------------------
// L.  schema introspection
// -------------------------------------------------------------------------

// oci_has_table_t
//   detector: has_table(const std::string&) const method.
template<typename T>
using oci_has_table_t = decltype(std::declval<const T&>().has_table(
                            std::declval<const std::string&>()));

// oci_list_tables_t
//   detector: list_tables() const method.
template<typename T>
using oci_list_tables_t = decltype(std::declval<const T&>().list_tables());

// -------------------------------------------------------------------------
// M.  CQN (Continuous Query Notification)
// -------------------------------------------------------------------------

// oci_subscribe_t
//   detector: subscribe(const std::string&) method.
template<typename T>
using oci_subscribe_t = decltype(std::declval<T&>().subscribe(
    std::declval<const std::string&>()));

// oci_unsubscribe_t
//   detector: unsubscribe() method.
template<typename T>
using oci_unsubscribe_t = decltype(std::declval<T&>().unsubscribe());


//==============================================================================
// 10. TAGGED CAPABILITY TRAITS (struct-based)
//==============================================================================

// has_oci_statement_cache
//   trait: checks if type T supports statement caching.
template<typename T>
struct has_oci_statement_cache : djinterp::conjunction<
    is_detected<oci_enable_statement_cache_t, clean_t<T>>,
    is_detected<oci_get_statement_cache_size_t, clean_t<T>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename T>
    constexpr bool has_oci_statement_cache_v =
        has_oci_statement_cache<clean_t<T>>::value;
#endif

// has_oci_batch_dml
//   trait: checks if type T supports array DML / batch execution.
template<typename T>
struct has_oci_batch_dml : is_detected<oci_execute_batch_t, clean_t<T>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename T>
    constexpr bool has_oci_batch_dml_v =
        has_oci_batch_dml<clean_t<T>>::value;
#endif

// has_oci_lob
//   trait: checks if type T supports LOB operations.
template<typename T>
struct has_oci_lob : djinterp::conjunction<
    is_detected<oci_read_lob_t, clean_t<T>>,
    is_detected<oci_write_lob_t, clean_t<T>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename T>
    constexpr bool has_oci_lob_v = has_oci_lob<clean_t<T>>::value;
#endif

// has_oci_lob_length
//   trait: checks if type T exposes LOB length.
template<typename T>
struct has_oci_lob_length : is_detected<oci_lob_length_t, clean_t<T>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename T>
    constexpr bool has_oci_lob_length_v =
        has_oci_lob_length<clean_t<T>>::value;
#endif

// has_oci_implicit_results
//   trait: checks if type T supports implicit PL/SQL results.
template<typename T>
struct has_oci_implicit_results
    : is_detected<oci_get_implicit_results_t, clean_t<T>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename T>
    constexpr bool has_oci_implicit_results_v =
        has_oci_implicit_results<clean_t<T>>::value;
#endif

// has_oci_session_pool
//   trait: checks if type T supports session pooling.
template<typename T>
struct has_oci_session_pool : djinterp::conjunction<
    is_detected<oci_create_session_pool_t, clean_t<T>>,
    is_detected<oci_get_session_t, clean_t<T>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename T>
    constexpr bool has_oci_session_pool_v =
        has_oci_session_pool<clean_t<T>>::value;
#endif

// has_oci_server_output
//   trait: checks if type T supports DBMS_OUTPUT capture.
template<typename T>
struct has_oci_server_output : djinterp::conjunction<
    is_detected<oci_enable_server_output_t, clean_t<T>>,
    is_detected<oci_get_server_output_t, clean_t<T>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename T>
    constexpr bool has_oci_server_output_v =
        has_oci_server_output<clean_t<T>>::value;
#endif

// has_oci_flashback
//   trait: checks if type T supports flashback query.
template<typename T>
struct has_oci_flashback : djinterp::conjunction<
    is_detected<oci_set_scn_t, clean_t<T>>,
    is_detected<oci_set_as_of_timestamp_t, clean_t<T>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename T>
    constexpr bool has_oci_flashback_v = has_oci_flashback<clean_t<T>>::value;
#endif

// has_oci_edition
//   trait: checks if type T supports edition-based redefinition.
template<typename T>
struct has_oci_edition : is_detected<oci_set_edition_t, clean_t<T>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename T>
    constexpr bool has_oci_edition_v = has_oci_edition<clean_t<T>>::value;
#endif

// has_oci_soda
//   trait: checks if type T supports SODA document access.
template<typename T>
struct has_oci_soda : djinterp::conjunction<
    is_detected<oci_soda_create_collection_t, clean_t<T>>,
    is_detected<oci_soda_get_collection_t, clean_t<T>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename T>
    constexpr bool has_oci_soda_v = has_oci_soda<clean_t<T>>::value;
#endif

// has_oci_diagnostics
//   trait: checks if type T supports connection diagnostics.
template<typename T>
struct has_oci_diagnostics : djinterp::conjunction<
    is_detected<oci_get_instance_name_t, clean_t<T>>,
    is_detected<oci_get_service_name_t, clean_t<T>>,
    is_detected<oci_get_session_id_t, clean_t<T>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename T>
    constexpr bool has_oci_diagnostics_v =
        has_oci_diagnostics<clean_t<T>>::value;
#endif

// has_oci_schema_query
//   trait: checks if type T supports schema introspection.
template<typename T>
struct has_oci_schema_query : djinterp::conjunction<
    is_detected<oci_has_table_t, clean_t<T>>,
    is_detected<oci_list_tables_t, clean_t<T>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename T>
    constexpr bool has_oci_schema_query_v =
        has_oci_schema_query<clean_t<T>>::value;
#endif

// has_oci_cqn
//   trait: checks if type T supports continuous query notification.
template<typename T>
struct has_oci_cqn : djinterp::conjunction<
    is_detected<oci_subscribe_t, clean_t<T>>,
    is_detected<oci_unsubscribe_t, clean_t<T>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename T>
    constexpr bool has_oci_cqn_v = has_oci_cqn<clean_t<T>>::value;
#endif

// is_oci_connection
//   trait: compound trait verifying type T implements an Oracle OCI
// connection interface (connection + diagnostics + schema +
// statement cache + PL/SQL execution).
template<typename T>
struct is_oci_connection : djinterp::conjunction<
    is_connection<clean_t<T>>,
    has_oci_diagnostics<clean_t<T>>,
    has_oci_schema_query<clean_t<T>>,
    has_oci_statement_cache<clean_t<T>>,
    is_detected<oci_execute_plsql_t, clean_t<T>>>
{};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename T>
    constexpr bool is_oci_connection_v = is_oci_connection<clean_t<T>>::value;
#endif


//==============================================================================
// 11. TAGLESS CAPABILITY TRAITS (constexpr bool)
//==============================================================================

// -------------------------------------------------------------------------
// A.  individual capability tags
// -------------------------------------------------------------------------

// oci_can_execute_batch
//   tagless trait: true if T has execute_batch().
template<typename T, typename = void>
constexpr bool oci_can_execute_batch = false;

template<typename T>
constexpr bool oci_can_execute_batch<T,
    std::void_t<oci_execute_batch_t<T>>> = true;

// oci_can_execute_plsql
//   tagless trait: true if T has execute_plsql().
template<typename T, typename = void>
constexpr bool oci_can_execute_plsql = false;

template<typename T>
constexpr bool oci_can_execute_plsql<T,
    std::void_t<oci_execute_plsql_t<T>>> = true;

// oci_can_read_lob
//   tagless trait: true if T has read_lob().
template<typename T, typename = void>
constexpr bool oci_can_read_lob = false;

template<typename T>
constexpr bool oci_can_read_lob<T,
    std::void_t<oci_read_lob_t<T>>> = true;

// oci_can_lob_length
//   tagless trait: true if T has lob_length().
template<typename T, typename = void>
constexpr bool oci_can_lob_length = false;

template<typename T>
constexpr bool oci_can_lob_length<T,
    std::void_t<oci_lob_length_t<T>>> = true;

// oci_can_get_implicit_results
//   tagless trait: true if T has get_implicit_results().
template<typename T, typename = void>
constexpr bool oci_can_get_implicit_results = false;

template<typename T>
constexpr bool oci_can_get_implicit_results<T,
    std::void_t<oci_get_implicit_results_t<T>>> = true;

// oci_can_create_session_pool
//   tagless trait: true if T has create_session_pool().
template<typename T, typename = void>
constexpr bool oci_can_create_session_pool = false;

template<typename T>
constexpr bool oci_can_create_session_pool<T,
    std::void_t<oci_create_session_pool_t<T>>> = true;

// oci_can_get_session
//   tagless trait: true if T has get_session().
template<typename T, typename = void>
constexpr bool oci_can_get_session = false;

template<typename T>
constexpr bool oci_can_get_session<T,
    std::void_t<oci_get_session_t<T>>> = true;

// oci_can_set_scn
//   tagless trait: true if T has set_scn().
template<typename T, typename = void>
constexpr bool oci_can_set_scn = false;

template<typename T>
constexpr bool oci_can_set_scn<T,
    std::void_t<oci_set_scn_t<T>>> = true;

// oci_can_set_edition
//   tagless trait: true if T has set_edition().
template<typename T, typename = void>
constexpr bool oci_can_set_edition = false;

template<typename T>
constexpr bool oci_can_set_edition<T,
    std::void_t<oci_set_edition_t<T>>> = true;

// oci_can_subscribe
//   tagless trait: true if T has subscribe().
template<typename T, typename = void>
constexpr bool oci_can_subscribe = false;

template<typename T>
constexpr bool oci_can_subscribe<T,
    std::void_t<oci_subscribe_t<T>>> = true;

// oci_can_query_schema
//   tagless trait: true if T has has_table().
template<typename T, typename = void>
constexpr bool oci_can_query_schema = false;

template<typename T>
constexpr bool oci_can_query_schema<T,
    std::void_t<oci_has_table_t<T>>> = true;

// -------------------------------------------------------------------------
// B.  compound capability tags
// -------------------------------------------------------------------------

// oci_does_lob
//   tagless trait: true if T supports full LOB operations.
template<typename T, typename = void>
constexpr bool oci_does_lob = false;

template<typename T>
constexpr bool oci_does_lob<T, std::void_t<
    oci_read_lob_t<T>,
    oci_write_lob_t<T>>> = true;

// oci_does_flashback
//   tagless trait: true if T supports flashback query.
template<typename T, typename = void>
constexpr bool oci_does_flashback = false;

template<typename T>
constexpr bool oci_does_flashback<T, std::void_t<
    oci_set_scn_t<T>,
    oci_set_as_of_timestamp_t<T>>> = true;

// oci_does_soda
//   tagless trait: true if T supports SODA.
template<typename T, typename = void>
constexpr bool oci_does_soda = false;

template<typename T>
constexpr bool oci_does_soda<T, std::void_t<
    oci_soda_create_collection_t<T>,
    oci_soda_get_collection_t<T>>> = true;

// oci_does_server_output
//   tagless trait: true if T supports DBMS_OUTPUT capture.
template<typename T, typename = void>
constexpr bool oci_does_server_output = false;

template<typename T>
constexpr bool oci_does_server_output<T, std::void_t<
    oci_enable_server_output_t<T>,
    oci_get_server_output_t<T>>> = true;

// oci_does_session_pool
//   tagless trait: true if T supports session pooling.
template<typename T, typename = void>
constexpr bool oci_does_session_pool = false;

template<typename T>
constexpr bool oci_does_session_pool<T, std::void_t<
    oci_create_session_pool_t<T>,
    oci_get_session_t<T>>> = true;

// oci_is_full_connection
//   tagless trait: true if T satisfies the complete Oracle OCI
// connection interface.
template<typename T>
constexpr bool oci_is_full_connection =
    ( is_connectable<clean_t<T>>         &&
      oci_can_execute_plsql<clean_t<T>>  &&
      oci_can_query_schema<clean_t<T>>   &&
      oci_can_get_implicit_results<clean_t<T>> );


//==============================================================================
// 12. SFINAE HELPERS
//==============================================================================

// enable_if_oci_connection
//   type: SFINAE helper for Oracle OCI connection constraints.
template<typename T>
using enable_if_oci_connection =
    typename std::enable_if<is_oci_connection<clean_t<T>>::value>::type;

// enable_if_has_oci_flashback
//   type: SFINAE helper for flashback constraints.
template<typename T>
using enable_if_has_oci_flashback =
    typename std::enable_if<has_oci_flashback<clean_t<T>>::value>::type;

// enable_if_has_oci_soda
//   type: SFINAE helper for SODA constraints.
template<typename T>
using enable_if_has_oci_soda =
    typename std::enable_if<has_oci_soda<clean_t<T>>::value>::type;

// enable_if_has_oci_lob
//   type: SFINAE helper for LOB constraints.
template<typename T>
using enable_if_has_oci_lob =
    typename std::enable_if<has_oci_lob<clean_t<T>>::value>::type;

// enable_if_has_oci_session_pool
//   type: SFINAE helper for session pool constraints.
template<typename T>
using enable_if_has_oci_session_pool =
    typename std::enable_if<has_oci_session_pool<clean_t<T>>::value>::type;


//==============================================================================
// 13. C++20 CONCEPTS
//==============================================================================
//   The Oracle (OCI) classification concepts, folded in from the former
// oracle_concepts.hpp.  Each forwards to a trait / tagless capability declared
// above.  Gated on concept support so the traits remain usable at the C++17
// baseline (matching functor.hpp / monoid.hpp).  All concept names carry the
// oci_ family prefix (oci_connection, oci_plsql_connection, oci_lob_connection,
// ...), so they do not collide with other database families' concepts.

#if D_ENV_CPP_FEATURE_LANG_CONCEPTS


//==============================================================================
// 1.  Core Oracle Connection Concepts
//==============================================================================

// oci_connection
//   concept: constrains types implementing the Oracle OCI connection
// interface.
template<typename Type>
concept oci_connection =
    is_oci_connection<clean_t<Type>>::value;

// non_oci_connection
//   concept: constrains types that do not implement the Oracle OCI
// connection interface.
template<typename Type>
concept non_oci_connection =
    !oci_connection<Type>;

// oci_plsql_connection
//   concept: constrains types exposing execute_plsql(const string&).
template<typename Type>
concept oci_plsql_connection =
    is_detected<oci_execute_plsql_t, clean_t<Type>>::value;

// oci_diagnostics_connection
//   concept: constrains types exposing Oracle connection diagnostics.
template<typename Type>
concept oci_diagnostics_connection =
    has_oci_diagnostics<clean_t<Type>>::value;

// oci_schema_query_connection
//   concept: constrains types exposing Oracle schema introspection.
template<typename Type>
concept oci_schema_query_connection =
    has_oci_schema_query<clean_t<Type>>::value;


//==============================================================================
// 2.  Oracle Capability Concepts
//==============================================================================

// oci_statement_cache_connection
//   concept: constrains types supporting statement caching.
template<typename Type>
concept oci_statement_cache_connection =
    has_oci_statement_cache<clean_t<Type>>::value;

// oci_batch_dml_connection
//   concept: constrains types supporting batch / array DML execution.
template<typename Type>
concept oci_batch_dml_connection =
    has_oci_batch_dml<clean_t<Type>>::value;

// oci_lob_connection
//   concept: constrains types supporting Oracle LOB read/write operations.
template<typename Type>
concept oci_lob_connection =
    has_oci_lob<clean_t<Type>>::value;

// oci_lob_length_query
//   concept: constrains types exposing lob_length() const.
template<typename Type>
concept oci_lob_length_query =
    has_oci_lob_length<clean_t<Type>>::value;

// oci_implicit_results_connection
//   concept: constrains types exposing implicit PL/SQL result retrieval.
template<typename Type>
concept oci_implicit_results_connection =
    has_oci_implicit_results<clean_t<Type>>::value;

// oci_session_pool_connection
//   concept: constrains types supporting Oracle session pooling.
template<typename Type>
concept oci_session_pool_connection =
    has_oci_session_pool<clean_t<Type>>::value;

// oci_server_output_connection
//   concept: constrains types supporting DBMS_OUTPUT capture.
template<typename Type>
concept oci_server_output_connection =
    has_oci_server_output<clean_t<Type>>::value;

// oci_flashback_connection
//   concept: constrains types supporting flashback query controls.
template<typename Type>
concept oci_flashback_connection =
    has_oci_flashback<clean_t<Type>>::value;

// oci_edition_connection
//   concept: constrains types supporting edition-based redefinition.
template<typename Type>
concept oci_edition_connection =
    has_oci_edition<clean_t<Type>>::value;

// oci_soda_connection
//   concept: constrains types supporting Oracle SODA access.
template<typename Type>
concept oci_soda_connection =
    has_oci_soda<clean_t<Type>>::value;

// oci_cqn_connection
//   concept: constrains types supporting continuous query notification.
template<typename Type>
concept oci_cqn_connection =
    has_oci_cqn<clean_t<Type>>::value;


//==============================================================================
// 3.  Tagless Oracle Capability Concepts
//==============================================================================

// oci_batch_executable
//   concept: constrains types satisfying the tagless batch-DML capability.
template<typename Type>
concept oci_batch_executable =
    oci_can_execute_batch<clean_t<Type>>;

// oci_plsql_executable
//   concept: constrains types satisfying the tagless PL/SQL capability.
template<typename Type>
concept oci_plsql_executable =
    oci_can_execute_plsql<clean_t<Type>>;

// oci_lob_readable
//   concept: constrains types satisfying the tagless LOB-read capability.
template<typename Type>
concept oci_lob_readable =
    oci_can_read_lob<clean_t<Type>>;

// oci_lob_sized
//   concept: constrains types satisfying the tagless LOB-length capability.
template<typename Type>
concept oci_lob_sized =
    oci_can_lob_length<clean_t<Type>>;

// oci_implicit_results_capable
//   concept: constrains types satisfying the tagless implicit-results
// capability.
template<typename Type>
concept oci_implicit_results_capable =
    oci_can_get_implicit_results<clean_t<Type>>;

// oci_session_pool_creatable
//   concept: constrains types satisfying the tagless session-pool creation
// capability.
template<typename Type>
concept oci_session_pool_creatable =
    oci_can_create_session_pool<clean_t<Type>>;

// oci_session_acquirable
//   concept: constrains types satisfying the tagless get-session capability.
template<typename Type>
concept oci_session_acquirable =
    oci_can_get_session<clean_t<Type>>;

// oci_flashback_scn_connection
//   concept: constrains types satisfying the tagless SCN flashback
// capability.
template<typename Type>
concept oci_flashback_scn_connection =
    oci_can_set_scn<clean_t<Type>>;

// oci_editionable_connection
//   concept: constrains types satisfying the tagless edition capability.
template<typename Type>
concept oci_editionable_connection =
    oci_can_set_edition<clean_t<Type>>;

// oci_subscribable_connection
//   concept: constrains types satisfying the tagless CQN subscription
// capability.
template<typename Type>
concept oci_subscribable_connection =
    oci_can_subscribe<clean_t<Type>>;

// oci_schema_queryable_connection
//   concept: constrains types satisfying the tagless schema-query
// capability.
template<typename Type>
concept oci_schema_queryable_connection =
    oci_can_query_schema<clean_t<Type>>;

// oci_lob_capable_connection
//   concept: constrains types satisfying the tagless full LOB capability set.
template<typename Type>
concept oci_lob_capable_connection =
    oci_does_lob<clean_t<Type>>;

// oci_flashback_capable_connection
//   concept: constrains types satisfying the tagless full flashback
// capability set.
template<typename Type>
concept oci_flashback_capable_connection =
    oci_does_flashback<clean_t<Type>>;

// oci_soda_capable_connection
//   concept: constrains types satisfying the tagless SODA capability set.
template<typename Type>
concept oci_soda_capable_connection =
    oci_does_soda<clean_t<Type>>;

// oci_server_output_capable_connection
//   concept: constrains types satisfying the tagless DBMS_OUTPUT capability
// set.
template<typename Type>
concept oci_server_output_capable_connection =
    oci_does_server_output<clean_t<Type>>;

// oci_session_pool_capable_connection
//   concept: constrains types satisfying the tagless session-pool capability
// set.
template<typename Type>
concept oci_session_pool_capable_connection =
    oci_does_session_pool<clean_t<Type>>;

// oci_full_connection
//   concept: constrains types satisfying the tagless complete Oracle OCI
// connection capability set.
template<typename Type>
concept oci_full_connection =
    oci_is_full_connection<clean_t<Type>>;

#endif  // D_ENV_CPP_FEATURE_LANG_CONCEPTS

NS_END  // oracle
NS_END  // db
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_DB_ORACLE_HPP
