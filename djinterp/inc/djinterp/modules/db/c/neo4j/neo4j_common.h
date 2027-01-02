/*******************************************************************************
* djinterp [db]                                                   neo4j_common.h
*
* What every module of djinterp's Neo4j layer shares: its handle, its results,
* the servers' failure codes, and what a server is and can do.
*   The layer is a client of its own. It speaks Bolt, Neo4j's protocol, in the
* versions 5.0 to 6.1, over net's sockets and TLS, so it links no library of
* Neo4j's: Neo4j 5 and every release since, and any other server that speaks one
* of those versions.
*   RESULTS. 0 is success. A failure the server reports comes back as the number
* the layer gives its code (dj_neo4j_error), since Neo4j's own codes are text:
* "Neo.ClientError.Statement.SyntaxError" is
* D_NEO4J_ERROR_STATEMENT_SYNTAX_ERROR. The class is the number's first digit,
* so a code newer than the list still says whose fault it was. What went wrong
* on this side, or in between, is dj_neo4j_layer_error's, from 40000 up, net's
* and TLS's own failures among them; the negatives are db_common.h's. The handle
* keeps the server's code and its words for the last failure (4.1).
*   SERVERS. What a server can do follows from the version of Bolt the two
* agreed on, which d_neo4j_supports reads.
*   BUILDS. Without sockets the layer builds as stubs that report
* D_DB_UNSUPPORTED (cfg_neo4j_common.h, D_CFG_NEO4J).
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/db/c/neo4j/neo4j_common.h"
*     if (rc == D_NEO4J_ERROR_SCHEMA_CONSTRAINT_VALIDATION_FAILED)
*         ...
*     printf("%s: %s\n", d_neo4j_error_name(db), d_neo4j_error_message(db));
*     if (d_neo4j_result_is_transient(rc))
*         ...  // the transaction may succeed if it is run again
*
*   Every module includes it; include it alone for the codes and the features.
*
* OPTIONS
* -------
*   d_neo4j_supports asks the server for a feature by its enum dj_neo4j_feature;
* d_neo4j_kind_set gives the process a sorting of failures of its own.
*
* CONFIGURATION
* -------------
*   cfg_neo4j_common.h's D_CFG_NEO4J builds the layer as a client over net (1)
* or as stubs that answer D_DB_UNSUPPORTED (0), by default whether net has a
* socket backend; its D_CFG_NEO4J_MESSAGE_MAX and D_CFG_NEO4J_DEPTH_MAX bound
* what a server can make the layer hold.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/db/c/neo4j/neo4j_common.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.30
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  Handles
         1.  dj_neo4j
         2.  dj_neo4j_cursor
    2.  Features
         1.  dj_neo4j_feature
2.  RESULTS
    -------
    1.  Codes
         1.  dj_neo4j_error
         2.  dj_neo4j_layer_error
    2.  Reading a result
    3.  Kinds
3.  SERVERS
    -------
    1.  Versions
    2.  Features
4.  HANDLES
    -------
    1.  Errors
*/

#ifndef DJINTERP_C_DB_NEO4J_COMMON_H
#define DJINTERP_C_DB_NEO4J_COMMON_H 1

// djinterp
#include "../../../../c/djinterp.h"                 // framework root
#include "../db_common.h"                           // the vocabulary, kinds
#include "./neo4j_common_codes.h"                   // its enums' values
#include "../../config/c/neo4j/cfg_neo4j_common.h"  // layer config
// re_std
#include "../../../../../re_std/c/cstdint/dstdint.h"  // int32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    Handles
//------------------------------------------------------------------------------
// 1.1.1
// dj_neo4j
//   struct: a connection to a Neo4j server, as the layer holds it: the socket,
// TLS over it where asked for, what the two agreed on, the database in use,
// the transaction open and the last failure. Declared and never defined here;
// every function takes a pointer. A handle is for one thread at a time.
struct dj_neo4j;

// 1.1.2
// dj_neo4j_cursor
//   struct: a query's records as they come (neo4j_cursor.h). Declared and
// never defined here.
struct dj_neo4j_cursor;

// 1.2    Features
//------------------------------------------------------------------------------
// 1.2.1
// dj_neo4j_feature
//   enum: capabilities that arrived after the layer's floor, Bolt 5.0, each
// with the version of Bolt that brought it in brackets.
enum dj_neo4j_feature
{
    D_NEO4J_FEATURE_NOTIFICATIONS = 0,  // choosing which notifications come
                                        //                              [5.2]
    D_NEO4J_FEATURE_GQL_STATUS,         // failures with a GQLSTATUS    [5.7]
    D_NEO4J_FEATURE_VECTOR,             // vectors, sent and returned   [6.0]
    D_NEO4J_FEATURE_UUID                // UUIDs, sent and returned     [6.1]
};


//==============================================================================
// 2.  RESULTS
//==============================================================================

// 2.1    Codes
//------------------------------------------------------------------------------
// 2.1.1
// dj_neo4j_error
//   enum: the failures a server reports, numbered as neo4j_common_codes.h says
// (its 1), each named for its category and its title. A code the list does not
// have comes back as its class's OTHER. The functions return int. Values:
// neo4j_common_codes.h, 1.
enum dj_neo4j_error
{
    D_NEO4J_ERROR_CLIENT_OTHER = D_NEO4J_ERROR_CLIENT_OTHER_V,
    D_NEO4J_ERROR_CHANGE_DATA_CAPTURE_INVALID_IDENTIFIER =
        D_NEO4J_ERROR_CHANGE_DATA_CAPTURE_INVALID_IDENTIFIER_V,
    D_NEO4J_ERROR_CLUSTER_NOT_A_LEADER = D_NEO4J_ERROR_CLUSTER_NOT_A_LEADER_V,
    D_NEO4J_ERROR_CLUSTER_ROUTING = D_NEO4J_ERROR_CLUSTER_ROUTING_V,
    D_NEO4J_ERROR_DATA_UNSUPPORTED_BY_STORE_FORMAT =
        D_NEO4J_ERROR_DATA_UNSUPPORTED_BY_STORE_FORMAT_V,
    D_NEO4J_ERROR_DATABASE_NOT_FOUND = D_NEO4J_ERROR_DATABASE_NOT_FOUND_V,
    D_NEO4J_ERROR_DATABASE_EXISTING_ALIAS_FOUND =
        D_NEO4J_ERROR_DATABASE_EXISTING_ALIAS_FOUND_V,
    D_NEO4J_ERROR_DATABASE_EXISTING_DATABASE_FOUND =
        D_NEO4J_ERROR_DATABASE_EXISTING_DATABASE_FOUND_V,
    D_NEO4J_ERROR_DATABASE_ILLEGAL_ALIAS_CHAIN =
        D_NEO4J_ERROR_DATABASE_ILLEGAL_ALIAS_CHAIN_V,
    D_NEO4J_ERROR_FABRIC_ACCESS_MODE = D_NEO4J_ERROR_FABRIC_ACCESS_MODE_V,
    D_NEO4J_ERROR_GENERAL_FORBIDDEN_ON_READ_ONLY_DATABASE =
        D_NEO4J_ERROR_GENERAL_FORBIDDEN_ON_READ_ONLY_DATABASE_V,
    D_NEO4J_ERROR_GENERAL_INVALID_ARGUMENTS =
        D_NEO4J_ERROR_GENERAL_INVALID_ARGUMENTS_V,
    D_NEO4J_ERROR_GENERAL_TRANSACTION_OUT_OF_MEMORY_ERROR =
        D_NEO4J_ERROR_GENERAL_TRANSACTION_OUT_OF_MEMORY_ERROR_V,
    D_NEO4J_ERROR_GENERAL_UPGRADE_REQUIRED =
        D_NEO4J_ERROR_GENERAL_UPGRADE_REQUIRED_V,
    D_NEO4J_ERROR_GENERAL_WRITE_ON_READ_ONLY_ACCESS_DATABASE =
        D_NEO4J_ERROR_GENERAL_WRITE_ON_READ_ONLY_ACCESS_DATABASE_V,
    D_NEO4J_ERROR_PROCEDURE_CALL_FAILED = D_NEO4J_ERROR_PROCEDURE_CALL_FAILED_V,
    D_NEO4J_ERROR_PROCEDURE_NOT_FOUND = D_NEO4J_ERROR_PROCEDURE_NOT_FOUND_V,
    D_NEO4J_ERROR_PROCEDURE_REGISTRATION_FAILED =
        D_NEO4J_ERROR_PROCEDURE_REGISTRATION_FAILED_V,
    D_NEO4J_ERROR_PROCEDURE_TIMED_OUT = D_NEO4J_ERROR_PROCEDURE_TIMED_OUT_V,
    D_NEO4J_ERROR_PROCEDURE_TYPE_ERROR = D_NEO4J_ERROR_PROCEDURE_TYPE_ERROR_V,
    D_NEO4J_ERROR_REQUEST_INVALID = D_NEO4J_ERROR_REQUEST_INVALID_V,
    D_NEO4J_ERROR_REQUEST_INVALID_FORMAT =
        D_NEO4J_ERROR_REQUEST_INVALID_FORMAT_V,
    D_NEO4J_ERROR_REQUEST_INVALID_USAGE = D_NEO4J_ERROR_REQUEST_INVALID_USAGE_V,
    D_NEO4J_ERROR_ROUTING_DBMS_IN_PANIC = D_NEO4J_ERROR_ROUTING_DBMS_IN_PANIC_V,
    D_NEO4J_ERROR_ROUTING_FAILED = D_NEO4J_ERROR_ROUTING_FAILED_V,
    D_NEO4J_ERROR_SCHEMA_CONSTRAINT_ALREADY_EXISTS =
        D_NEO4J_ERROR_SCHEMA_CONSTRAINT_ALREADY_EXISTS_V,
    D_NEO4J_ERROR_SCHEMA_CONSTRAINT_NOT_FOUND =
        D_NEO4J_ERROR_SCHEMA_CONSTRAINT_NOT_FOUND_V,
    D_NEO4J_ERROR_SCHEMA_CONSTRAINT_VALIDATION_FAILED =
        D_NEO4J_ERROR_SCHEMA_CONSTRAINT_VALIDATION_FAILED_V,
    D_NEO4J_ERROR_SCHEMA_CONSTRAINT_VIOLATION =
        D_NEO4J_ERROR_SCHEMA_CONSTRAINT_VIOLATION_V,
    D_NEO4J_ERROR_SCHEMA_CONSTRAINT_WITH_NAME_ALREADY_EXISTS =
        D_NEO4J_ERROR_SCHEMA_CONSTRAINT_WITH_NAME_ALREADY_EXISTS_V,
    D_NEO4J_ERROR_SCHEMA_EQUIVALENT_SCHEMA_RULE_ALREADY_EXISTS =
        D_NEO4J_ERROR_SCHEMA_EQUIVALENT_SCHEMA_RULE_ALREADY_EXISTS_V,
    D_NEO4J_ERROR_SCHEMA_FORBIDDEN_ON_CONSTRAINT_INDEX =
        D_NEO4J_ERROR_SCHEMA_FORBIDDEN_ON_CONSTRAINT_INDEX_V,
    D_NEO4J_ERROR_SCHEMA_INDEX_ALREADY_EXISTS =
        D_NEO4J_ERROR_SCHEMA_INDEX_ALREADY_EXISTS_V,
    D_NEO4J_ERROR_SCHEMA_INDEX_MULTIPLE_FOUND =
        D_NEO4J_ERROR_SCHEMA_INDEX_MULTIPLE_FOUND_V,
    D_NEO4J_ERROR_SCHEMA_INDEX_NOT_APPLICABLE =
        D_NEO4J_ERROR_SCHEMA_INDEX_NOT_APPLICABLE_V,
    D_NEO4J_ERROR_SCHEMA_INDEX_NOT_FOUND =
        D_NEO4J_ERROR_SCHEMA_INDEX_NOT_FOUND_V,
    D_NEO4J_ERROR_SCHEMA_INDEX_WITH_NAME_ALREADY_EXISTS =
        D_NEO4J_ERROR_SCHEMA_INDEX_WITH_NAME_ALREADY_EXISTS_V,
    D_NEO4J_ERROR_SCHEMA_REPEATED_LABEL_IN_SCHEMA =
        D_NEO4J_ERROR_SCHEMA_REPEATED_LABEL_IN_SCHEMA_V,
    D_NEO4J_ERROR_SCHEMA_REPEATED_PROPERTY_IN_COMPOSITE_SCHEMA =
        D_NEO4J_ERROR_SCHEMA_REPEATED_PROPERTY_IN_COMPOSITE_SCHEMA_V,
    D_NEO4J_ERROR_SCHEMA_REPEATED_RELATIONSHIP_TYPE_IN_SCHEMA =
        D_NEO4J_ERROR_SCHEMA_REPEATED_RELATIONSHIP_TYPE_IN_SCHEMA_V,
    D_NEO4J_ERROR_SCHEMA_RULE_ENTRY_SIZE_LIMIT_ERROR =
        D_NEO4J_ERROR_SCHEMA_RULE_ENTRY_SIZE_LIMIT_ERROR_V,
    D_NEO4J_ERROR_SCHEMA_TOKEN_LENGTH_ERROR =
        D_NEO4J_ERROR_SCHEMA_TOKEN_LENGTH_ERROR_V,
    D_NEO4J_ERROR_SCHEMA_TOKEN_NAME_ERROR =
        D_NEO4J_ERROR_SCHEMA_TOKEN_NAME_ERROR_V,
    D_NEO4J_ERROR_SECURITY_AUTHENTICATION_RATE_LIMIT =
        D_NEO4J_ERROR_SECURITY_AUTHENTICATION_RATE_LIMIT_V,
    D_NEO4J_ERROR_SECURITY_AUTHORIZATION_EXPIRED =
        D_NEO4J_ERROR_SECURITY_AUTHORIZATION_EXPIRED_V,
    D_NEO4J_ERROR_SECURITY_CREDENTIALS_EXPIRED =
        D_NEO4J_ERROR_SECURITY_CREDENTIALS_EXPIRED_V,
    D_NEO4J_ERROR_SECURITY_FORBIDDEN = D_NEO4J_ERROR_SECURITY_FORBIDDEN_V,
    D_NEO4J_ERROR_SECURITY_TOKEN_EXPIRED =
        D_NEO4J_ERROR_SECURITY_TOKEN_EXPIRED_V,
    D_NEO4J_ERROR_SECURITY_UNAUTHORIZED = D_NEO4J_ERROR_SECURITY_UNAUTHORIZED_V,
    D_NEO4J_ERROR_STATEMENT_ACCESS_MODE = D_NEO4J_ERROR_STATEMENT_ACCESS_MODE_V,
    D_NEO4J_ERROR_STATEMENT_ARGUMENT_ERROR =
        D_NEO4J_ERROR_STATEMENT_ARGUMENT_ERROR_V,
    D_NEO4J_ERROR_STATEMENT_ARITHMETIC_ERROR =
        D_NEO4J_ERROR_STATEMENT_ARITHMETIC_ERROR_V,
    D_NEO4J_ERROR_STATEMENT_CONSTRAINT_VERIFICATION_FAILED =
        D_NEO4J_ERROR_STATEMENT_CONSTRAINT_VERIFICATION_FAILED_V,
    D_NEO4J_ERROR_STATEMENT_ENTITY_NOT_FOUND =
        D_NEO4J_ERROR_STATEMENT_ENTITY_NOT_FOUND_V,
    D_NEO4J_ERROR_STATEMENT_EXTERNAL_RESOURCE_FAILED =
        D_NEO4J_ERROR_STATEMENT_EXTERNAL_RESOURCE_FAILED_V,
    D_NEO4J_ERROR_STATEMENT_INVALID_TARGET_DATABASE_ERROR =
        D_NEO4J_ERROR_STATEMENT_INVALID_TARGET_DATABASE_ERROR_V,
    D_NEO4J_ERROR_STATEMENT_NOT_SYSTEM_DATABASE_ERROR =
        D_NEO4J_ERROR_STATEMENT_NOT_SYSTEM_DATABASE_ERROR_V,
    D_NEO4J_ERROR_STATEMENT_PARAMETER_MISSING =
        D_NEO4J_ERROR_STATEMENT_PARAMETER_MISSING_V,
    D_NEO4J_ERROR_STATEMENT_PROPERTY_NOT_FOUND =
        D_NEO4J_ERROR_STATEMENT_PROPERTY_NOT_FOUND_V,
    D_NEO4J_ERROR_STATEMENT_REMOTE_EXECUTION_CLIENT_ERROR =
        D_NEO4J_ERROR_STATEMENT_REMOTE_EXECUTION_CLIENT_ERROR_V,
    D_NEO4J_ERROR_STATEMENT_RUNTIME_UNSUPPORTED_ERROR =
        D_NEO4J_ERROR_STATEMENT_RUNTIME_UNSUPPORTED_ERROR_V,
    D_NEO4J_ERROR_STATEMENT_SEMANTIC_ERROR =
        D_NEO4J_ERROR_STATEMENT_SEMANTIC_ERROR_V,
    D_NEO4J_ERROR_STATEMENT_SYNTAX_ERROR =
        D_NEO4J_ERROR_STATEMENT_SYNTAX_ERROR_V,
    D_NEO4J_ERROR_STATEMENT_TYPE_ERROR = D_NEO4J_ERROR_STATEMENT_TYPE_ERROR_V,
    D_NEO4J_ERROR_STATEMENT_UNSUPPORTED_ADMINISTRATION_COMMAND =
        D_NEO4J_ERROR_STATEMENT_UNSUPPORTED_ADMINISTRATION_COMMAND_V,
    D_NEO4J_ERROR_STATEMENT_UNSUPPORTED_OPERATION_ERROR =
        D_NEO4J_ERROR_STATEMENT_UNSUPPORTED_OPERATION_ERROR_V,
    D_NEO4J_ERROR_TRANSACTION_FORBIDDEN_DUE_TO_TRANSACTION_TYPE =
        D_NEO4J_ERROR_TRANSACTION_FORBIDDEN_DUE_TO_TRANSACTION_TYPE_V,
    D_NEO4J_ERROR_TRANSACTION_INVALID_BOOKMARK =
        D_NEO4J_ERROR_TRANSACTION_INVALID_BOOKMARK_V,
    D_NEO4J_ERROR_TRANSACTION_INVALID_BOOKMARK_MIXTURE =
        D_NEO4J_ERROR_TRANSACTION_INVALID_BOOKMARK_MIXTURE_V,
    D_NEO4J_ERROR_TRANSACTION_LOCK_CLIENT_STOPPED =
        D_NEO4J_ERROR_TRANSACTION_LOCK_CLIENT_STOPPED_V,
    D_NEO4J_ERROR_TRANSACTION_TERMINATED =
        D_NEO4J_ERROR_TRANSACTION_TERMINATED_V,
    D_NEO4J_ERROR_TRANSACTION_ACCESSED_CONCURRENTLY =
        D_NEO4J_ERROR_TRANSACTION_ACCESSED_CONCURRENTLY_V,
    D_NEO4J_ERROR_TRANSACTION_HOOK_FAILED =
        D_NEO4J_ERROR_TRANSACTION_HOOK_FAILED_V,
    D_NEO4J_ERROR_TRANSACTION_MARKED_AS_FAILED =
        D_NEO4J_ERROR_TRANSACTION_MARKED_AS_FAILED_V,
    D_NEO4J_ERROR_TRANSACTION_NOT_FOUND = D_NEO4J_ERROR_TRANSACTION_NOT_FOUND_V,
    D_NEO4J_ERROR_TRANSACTION_TIMED_OUT = D_NEO4J_ERROR_TRANSACTION_TIMED_OUT_V,
    D_NEO4J_ERROR_TRANSACTION_TIMED_OUT_CLIENT_CONFIGURATION =
        D_NEO4J_ERROR_TRANSACTION_TIMED_OUT_CLIENT_CONFIGURATION_V,
    D_NEO4J_ERROR_TRANSACTION_VALIDATION_FAILED =
        D_NEO4J_ERROR_TRANSACTION_VALIDATION_FAILED_V,
    D_NEO4J_ERROR_TRANSIENT_OTHER = D_NEO4J_ERROR_TRANSIENT_OTHER_V,
    D_NEO4J_ERROR_CHANGE_DATA_CAPTURE_FUTURE_IDENTIFIER =
        D_NEO4J_ERROR_CHANGE_DATA_CAPTURE_FUTURE_IDENTIFIER_V,
    D_NEO4J_ERROR_CLUSTER_REPLICATION_FAILURE =
        D_NEO4J_ERROR_CLUSTER_REPLICATION_FAILURE_V,
    D_NEO4J_ERROR_GENERAL_DATABASE_UNAVAILABLE =
        D_NEO4J_ERROR_GENERAL_DATABASE_UNAVAILABLE_V,
    D_NEO4J_ERROR_GENERAL_ENTITY_ID_NOT_FOUND =
        D_NEO4J_ERROR_GENERAL_ENTITY_ID_NOT_FOUND_V,
    D_NEO4J_ERROR_GENERAL_MEMORY_POOL_OUT_OF_MEMORY_ERROR =
        D_NEO4J_ERROR_GENERAL_MEMORY_POOL_OUT_OF_MEMORY_ERROR_V,
    D_NEO4J_ERROR_GENERAL_OUT_OF_MEMORY_ERROR =
        D_NEO4J_ERROR_GENERAL_OUT_OF_MEMORY_ERROR_V,
    D_NEO4J_ERROR_GENERAL_REMOTE_FAILURE =
        D_NEO4J_ERROR_GENERAL_REMOTE_FAILURE_V,
    D_NEO4J_ERROR_GENERAL_STACK_OVER_FLOW_ERROR =
        D_NEO4J_ERROR_GENERAL_STACK_OVER_FLOW_ERROR_V,
    D_NEO4J_ERROR_GENERAL_TRANSACTION_MEMORY_LIMIT =
        D_NEO4J_ERROR_GENERAL_TRANSACTION_MEMORY_LIMIT_V,
    D_NEO4J_ERROR_REQUEST_NO_THREADS_AVAILABLE =
        D_NEO4J_ERROR_REQUEST_NO_THREADS_AVAILABLE_V,
    D_NEO4J_ERROR_REQUEST_RESOURCE_EXHAUSTION =
        D_NEO4J_ERROR_REQUEST_RESOURCE_EXHAUSTION_V,
    D_NEO4J_ERROR_SECURITY_AUTH_PROVIDER_FAILED =
        D_NEO4J_ERROR_SECURITY_AUTH_PROVIDER_FAILED_V,
    D_NEO4J_ERROR_SECURITY_AUTH_PROVIDER_TIMEOUT =
        D_NEO4J_ERROR_SECURITY_AUTH_PROVIDER_TIMEOUT_V,
    D_NEO4J_ERROR_SECURITY_MODIFIED_CONCURRENTLY =
        D_NEO4J_ERROR_SECURITY_MODIFIED_CONCURRENTLY_V,
    D_NEO4J_ERROR_STATEMENT_EXECUTION_TIMEOUT =
        D_NEO4J_ERROR_STATEMENT_EXECUTION_TIMEOUT_V,
    D_NEO4J_ERROR_STATEMENT_REMOTE_EXECUTION_TRANSIENT_ERROR =
        D_NEO4J_ERROR_STATEMENT_REMOTE_EXECUTION_TRANSIENT_ERROR_V,
    D_NEO4J_ERROR_TRANSACTION_BOOKMARK_TIMEOUT =
        D_NEO4J_ERROR_TRANSACTION_BOOKMARK_TIMEOUT_V,
    D_NEO4J_ERROR_TRANSACTION_CONSTRAINTS_CHANGED =
        D_NEO4J_ERROR_TRANSACTION_CONSTRAINTS_CHANGED_V,
    D_NEO4J_ERROR_TRANSACTION_DEADLOCK_DETECTED =
        D_NEO4J_ERROR_TRANSACTION_DEADLOCK_DETECTED_V,
    D_NEO4J_ERROR_TRANSACTION_INTERRUPTED =
        D_NEO4J_ERROR_TRANSACTION_INTERRUPTED_V,
    D_NEO4J_ERROR_TRANSACTION_LEADER_SWITCH =
        D_NEO4J_ERROR_TRANSACTION_LEADER_SWITCH_V,
    D_NEO4J_ERROR_TRANSACTION_LEASE_EXPIRED =
        D_NEO4J_ERROR_TRANSACTION_LEASE_EXPIRED_V,
    D_NEO4J_ERROR_TRANSACTION_LOCK_ACQUISITION_TIMEOUT =
        D_NEO4J_ERROR_TRANSACTION_LOCK_ACQUISITION_TIMEOUT_V,
    D_NEO4J_ERROR_TRANSACTION_MAXIMUM_TRANSACTION_LIMIT_REACHED =
        D_NEO4J_ERROR_TRANSACTION_MAXIMUM_TRANSACTION_LIMIT_REACHED_V,
    D_NEO4J_ERROR_TRANSACTION_OUTDATED = D_NEO4J_ERROR_TRANSACTION_OUTDATED_V,
    D_NEO4J_ERROR_TRANSACTION_QUERY_EXECUTION_FAILED_ON_TRANSACTION =
        D_NEO4J_ERROR_TRANSACTION_QUERY_EXECUTION_FAILED_ON_TRANSACTION_V,
    D_NEO4J_ERROR_DATABASE_OTHER = D_NEO4J_ERROR_DATABASE_OTHER_V,
    D_NEO4J_ERROR_CHANGE_DATA_CAPTURE_DISABLED =
        D_NEO4J_ERROR_CHANGE_DATA_CAPTURE_DISABLED_V,
    D_NEO4J_ERROR_CHANGE_DATA_CAPTURE_SCAN_FAILURE =
        D_NEO4J_ERROR_CHANGE_DATA_CAPTURE_SCAN_FAILURE_V,
    D_NEO4J_ERROR_DATABASE_LIMIT_REACHED =
        D_NEO4J_ERROR_DATABASE_LIMIT_REACHED_V,
    D_NEO4J_ERROR_DATABASE_UNABLE_TO_START_DATABASE =
        D_NEO4J_ERROR_DATABASE_UNABLE_TO_START_DATABASE_V,
    D_NEO4J_ERROR_DATABASE_UNKNOWN = D_NEO4J_ERROR_DATABASE_UNKNOWN_V,
    D_NEO4J_ERROR_FABRIC_REMOTE_EXECUTION_FAILED =
        D_NEO4J_ERROR_FABRIC_REMOTE_EXECUTION_FAILED_V,
    D_NEO4J_ERROR_GENERAL_INDEX_CORRUPTION_DETECTED =
        D_NEO4J_ERROR_GENERAL_INDEX_CORRUPTION_DETECTED_V,
    D_NEO4J_ERROR_GENERAL_SCHEMA_CORRUPTION_DETECTED =
        D_NEO4J_ERROR_GENERAL_SCHEMA_CORRUPTION_DETECTED_V,
    D_NEO4J_ERROR_GENERAL_STORAGE_DAMAGE_DETECTED =
        D_NEO4J_ERROR_GENERAL_STORAGE_DAMAGE_DETECTED_V,
    D_NEO4J_ERROR_GENERAL_UNKNOWN_ERROR = D_NEO4J_ERROR_GENERAL_UNKNOWN_ERROR_V,
    D_NEO4J_ERROR_SCHEMA_CONSTRAINT_CREATION_FAILED =
        D_NEO4J_ERROR_SCHEMA_CONSTRAINT_CREATION_FAILED_V,
    D_NEO4J_ERROR_SCHEMA_CONSTRAINT_DROP_FAILED =
        D_NEO4J_ERROR_SCHEMA_CONSTRAINT_DROP_FAILED_V,
    D_NEO4J_ERROR_SCHEMA_INDEX_CREATION_FAILED =
        D_NEO4J_ERROR_SCHEMA_INDEX_CREATION_FAILED_V,
    D_NEO4J_ERROR_SCHEMA_INDEX_DROP_FAILED =
        D_NEO4J_ERROR_SCHEMA_INDEX_DROP_FAILED_V,
    D_NEO4J_ERROR_SCHEMA_LABEL_ACCESS_FAILED =
        D_NEO4J_ERROR_SCHEMA_LABEL_ACCESS_FAILED_V,
    D_NEO4J_ERROR_SCHEMA_PROPERTY_KEY_ACCESS_FAILED =
        D_NEO4J_ERROR_SCHEMA_PROPERTY_KEY_ACCESS_FAILED_V,
    D_NEO4J_ERROR_SCHEMA_RELATIONSHIP_TYPE_ACCESS_FAILED =
        D_NEO4J_ERROR_SCHEMA_RELATIONSHIP_TYPE_ACCESS_FAILED_V,
    D_NEO4J_ERROR_SCHEMA_RULE_ACCESS_FAILED =
        D_NEO4J_ERROR_SCHEMA_RULE_ACCESS_FAILED_V,
    D_NEO4J_ERROR_SCHEMA_RULE_DUPLICATE_FOUND =
        D_NEO4J_ERROR_SCHEMA_RULE_DUPLICATE_FOUND_V,
    D_NEO4J_ERROR_SCHEMA_TOKEN_LIMIT_REACHED =
        D_NEO4J_ERROR_SCHEMA_TOKEN_LIMIT_REACHED_V,
    D_NEO4J_ERROR_STATEMENT_EXECUTION_FAILED =
        D_NEO4J_ERROR_STATEMENT_EXECUTION_FAILED_V,
    D_NEO4J_ERROR_STATEMENT_REMOTE_EXECUTION_FAILED =
        D_NEO4J_ERROR_STATEMENT_REMOTE_EXECUTION_FAILED_V,
    D_NEO4J_ERROR_TRANSACTION_LINKED_TRANSACTION_ERROR =
        D_NEO4J_ERROR_TRANSACTION_LINKED_TRANSACTION_ERROR_V,
    D_NEO4J_ERROR_TRANSACTION_COMMIT_FAILED =
        D_NEO4J_ERROR_TRANSACTION_COMMIT_FAILED_V,
    D_NEO4J_ERROR_TRANSACTION_LOG_ERROR = D_NEO4J_ERROR_TRANSACTION_LOG_ERROR_V,
    D_NEO4J_ERROR_TRANSACTION_ROLLBACK_FAILED =
        D_NEO4J_ERROR_TRANSACTION_ROLLBACK_FAILED_V,
    D_NEO4J_ERROR_TRANSACTION_START_FAILED =
        D_NEO4J_ERROR_TRANSACTION_START_FAILED_V,
    D_NEO4J_ERROR_TRANSACTION_TERMINATION_FAILED =
        D_NEO4J_ERROR_TRANSACTION_TERMINATION_FAILED_V
};

// 2.1.2
// dj_neo4j_layer_error
//   enum: the failures the server did not report: the layer's own, and, from
// D_NEO4J_LAYER_NET and D_NEO4J_LAYER_TLS up, net's and TLS's. Values:
// neo4j_common_codes.h, 2.
enum dj_neo4j_layer_error
{
    D_NEO4J_LAYER_NO_MEMORY = D_NEO4J_LAYER_NO_MEMORY_V,
    D_NEO4J_LAYER_PROTOCOL  = D_NEO4J_LAYER_PROTOCOL_V,
    D_NEO4J_LAYER_VERSION   = D_NEO4J_LAYER_VERSION_V,
    D_NEO4J_LAYER_TOO_LARGE = D_NEO4J_LAYER_TOO_LARGE_V,
    D_NEO4J_LAYER_TOO_DEEP  = D_NEO4J_LAYER_TOO_DEEP_V,
    D_NEO4J_LAYER_CLOSED    = D_NEO4J_LAYER_CLOSED_V,
    D_NEO4J_LAYER_NO_ROUTE  = D_NEO4J_LAYER_NO_ROUTE_V,
    D_NEO4J_LAYER_NET       = D_NEO4J_LAYER_NET_V,
    D_NEO4J_LAYER_TLS       = D_NEO4J_LAYER_TLS_V
};

// 2.2    Reading a result
//------------------------------------------------------------------------------
// reading a result - whether it is the server's, 10000 to 39999; whether it
// says the connection could not be made, or is gone, so that the handle can
// only be closed; and whether the same work may succeed if it is run again,
// as Neo4j's own drivers judge it: every TransientError, a write sent to a
// server that is not the cluster's leader, an authorization that expired, and
// a connection lost. None can fail
bool
d_neo4j_result_is_server(
    int _result
) D_NOTHROW;

bool
d_neo4j_result_is_connection(
    int _result
) D_NOTHROW;

bool
d_neo4j_result_is_transient(
    int _result
) D_NOTHROW;

// names and messages - the server's own text for a code of its,
// "Neo.ClientError.Statement.SyntaxError", "" for any other result; the number
// of a code given as that text, its class's OTHER for one the list does not
// have, and D_DB_INVALID_ARGUMENT for NULL or text of any other shape; and an
// English description of any result: db_common.h's, net's and TLS's words for
// theirs, and, for the server's, a note that d_neo4j_error_message has what it
// said, since only the handle keeps that. Never NULL, and never to be freed
const char*
d_neo4j_result_name(
    int _result
) D_NOTHROW;

int
d_neo4j_result_from_name(
    const char* _name
) D_NOTHROW;

const char*
d_neo4j_result_message(
    int _result
) D_NOTHROW;

// 2.3    Kinds
//------------------------------------------------------------------------------
// kinds - what a result was, as db_common.h's kinds name it (1.4):
// d_neo4j_kind sorts it by the function the program set with d_neo4j_kind_set,
// or by d_neo4j_kind_default where it set none (NULL sets none again), and
// gives either NULL for the SQLSTATE, which Neo4j has not. The default sorts
// each of the server's codes as the layer's own table has it, a code the table
// does not have by its class - ClientError as syntax, TransientError as busy,
// DatabaseError as internal - and the layer's own failures as a connection,
// but for those of memory and of size. Success and the negative results are of
// no kind, and d_neo4j_kind answers them without calling any function. Set the
// function once, before the first connection: it is the process's.
enum dj_db_vendor_kind
d_neo4j_kind(
    int32_t _result
) D_NOTHROW;

void
d_neo4j_kind_set(
    dj_db_kind_fn _fn,
    void*         _user
) D_NOTHROW;

enum dj_db_vendor_kind
d_neo4j_kind_default(
    int32_t     _result,
    const char* _sqlstate,
    void*       _user
) D_NOTHROW;


//==============================================================================
// 3.  SERVERS
//==============================================================================
// What the server said of itself when the connection was made: no round trip.
// A NULL handle has no server: these answer "", 0 or false.

// 3.1    Versions
//------------------------------------------------------------------------------
// versions - the server's name and version as it gave them, "Neo4j/5.26.35";
// the version alone, "5.26.35"; its number, MAJOR*10000 + MINOR*100 + PATCH,
// 52635, which for a release named by its year is 20261100 for 2026.11.0; and
// whether it is at that version or later. A server that is not Neo4j's may
// give itself any name, and has the number 0 where it holds no version
const char*
d_neo4j_server_agent(
    const struct dj_neo4j* _db
) D_NOTHROW;

const char*
d_neo4j_server_version(
    const struct dj_neo4j* _db
) D_NOTHROW;

unsigned long
d_neo4j_server_version_number(
    const struct dj_neo4j* _db
) D_NOTHROW;

bool
d_neo4j_server_at_least(
    const struct dj_neo4j* _db,
    unsigned               _major,
    unsigned               _minor,
    unsigned               _patch
) D_NOTHROW;

// the connection - the version of Bolt it speaks, MAJOR*100 + MINOR, 601 for
// 6.1; and the server's name for it, "bolt-17", by which its log knows it
unsigned
d_neo4j_bolt_version(
    const struct dj_neo4j* _db
) D_NOTHROW;

const char*
d_neo4j_connection_id(
    const struct dj_neo4j* _db
) D_NOTHROW;

// 3.2    Features
//------------------------------------------------------------------------------
// features - whether the connection's version of Bolt has it; `false` for a
// value outside enum dj_neo4j_feature
bool
d_neo4j_supports(
    const struct dj_neo4j* _db,
    enum dj_neo4j_feature  _feature
) D_NOTHROW;


//==============================================================================
// 4.  HANDLES
//==============================================================================

// 4.1    Errors
//------------------------------------------------------------------------------
// errors - the handle's last failure: its result, as the function that failed
// returned it; its message, in the words of the server, of net, of TLS or of
// the layer, never "" where there was a failure; the server's code as it wrote
// it, which for a code newer than the layer's list is the only way to tell it
// from its class's others; and its GQLSTATUS, five characters, where the server
// gives one (D_NEO4J_FEATURE_GQL_STATUS); "" for each it has not. A function
// that succeeds leaves them as they were. A NULL handle answers 0 and "".
int
d_neo4j_error_code(
    const struct dj_neo4j* _db
) D_NOTHROW;

const char*
d_neo4j_error_message(
    const struct dj_neo4j* _db
) D_NOTHROW;

const char*
d_neo4j_error_name(
    const struct dj_neo4j* _db
) D_NOTHROW;

const char*
d_neo4j_error_gql_status(
    const struct dj_neo4j* _db
) D_NOTHROW;

D_EXTERN_C_END


#endif  // DJINTERP_C_DB_NEO4J_COMMON_H
