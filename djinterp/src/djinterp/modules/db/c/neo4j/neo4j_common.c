/*******************************************************************************
* djinterp [db]                                                   neo4j_common.c
*
* Implementation of neo4j_common.h: the servers' failure codes in both
* directions, what a result was, and what the server on a handle said of itself.
*   A failure of Neo4j's is a text of four parts,
* Neo.<class>.<category>.<title>. The table below has every code a server of the
* versions the layer speaks to can send, each with the number the header gives
* it and the kind it sorts as. It is kept in the order of its numbers, so a
* number is found by halves; a text, which is looked up only after a round trip
* that failed, is compared with each.
*   None of the results' functions needs a connection, so they are the same in a
* build of stubs.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/db/c/neo4j/neo4j_common.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.27
*******************************************************************************/
#include "../../../../../../inc/djinterp/modules/db/c/neo4j/neo4j_common.h"  // corresponding header
// std
#include <string.h>  // strchr, strcmp, strlen, strncmp, strrchr
// djinterp
#include "../../../../../../inc/djinterp/modules/db/c/db_common.h"  // d_db_status_message, kinds
#include "../../../../../../inc/djinterp/modules/db/config/c/neo4j/cfg_neo4j_common.h"  // D_INTERNAL_NEO4J
#include "../../../../../../inc/djinterp/modules/net/c/net_common.h"  // d_net_error_string
#include "../../../../../../inc/djinterp/modules/net/c/tls/tls.h"  // d_tls_error_name
#include "./neo4j_internal.h"  // struct dj_neo4j
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // int32_t


//==============================================================================
// FILE-LOCAL DEFINITIONS
//==============================================================================

// SERVER_FIRST, SERVER_END
//   constants: a code of the server's is at or past the first and before the
// other; its class is the number's first digit.
static const int SERVER_FIRST = 10000;
static const int SERVER_END   = 40000;

// CLASS_SIZE
//   constant: how many numbers each class has.
static const int CLASS_SIZE = 10000;

// dj_internal_neo4j_code
//   struct: one of the server's codes.
struct dj_internal_neo4j_code
{
    int                    code;  // its number, an enum dj_neo4j_error
    enum dj_db_vendor_kind kind;  // what it was
    const char*            name;  // the server's text for it
};

// dj_internal_neo4j_codes
//   table: the server's codes, by number.
static const struct dj_internal_neo4j_code dj_internal_neo4j_codes[] =
{
    { D_NEO4J_ERROR_CHANGE_DATA_CAPTURE_INVALID_IDENTIFIER,
      D_DB_VENDOR_KIND_DATA,
      "Neo.ClientError.ChangeDataCapture.InvalidIdentifier" },
    { D_NEO4J_ERROR_CLUSTER_NOT_A_LEADER,
      D_DB_VENDOR_KIND_BUSY,
      "Neo.ClientError.Cluster.NotALeader" },
    { D_NEO4J_ERROR_CLUSTER_ROUTING,
      D_DB_VENDOR_KIND_CONNECTION,
      "Neo.ClientError.Cluster.Routing" },
    { D_NEO4J_ERROR_DATA_UNSUPPORTED_BY_STORE_FORMAT,
      D_DB_VENDOR_KIND_UNSUPPORTED,
      "Neo.ClientError.Data.DataUnsupportedByStoreFormat" },
    { D_NEO4J_ERROR_DATABASE_NOT_FOUND,
      D_DB_VENDOR_KIND_NOT_FOUND,
      "Neo.ClientError.Database.DatabaseNotFound" },
    { D_NEO4J_ERROR_DATABASE_EXISTING_ALIAS_FOUND,
      D_DB_VENDOR_KIND_CONSTRAINT,
      "Neo.ClientError.Database.ExistingAliasFound" },
    { D_NEO4J_ERROR_DATABASE_EXISTING_DATABASE_FOUND,
      D_DB_VENDOR_KIND_CONSTRAINT,
      "Neo.ClientError.Database.ExistingDatabaseFound" },
    { D_NEO4J_ERROR_DATABASE_ILLEGAL_ALIAS_CHAIN,
      D_DB_VENDOR_KIND_CONSTRAINT,
      "Neo.ClientError.Database.IllegalAliasChain" },
    { D_NEO4J_ERROR_FABRIC_ACCESS_MODE,
      D_DB_VENDOR_KIND_DENIED,
      "Neo.ClientError.Fabric.AccessMode" },
    { D_NEO4J_ERROR_GENERAL_FORBIDDEN_ON_READ_ONLY_DATABASE,
      D_DB_VENDOR_KIND_DENIED,
      "Neo.ClientError.General.ForbiddenOnReadOnlyDatabase" },
    { D_NEO4J_ERROR_GENERAL_INVALID_ARGUMENTS,
      D_DB_VENDOR_KIND_DATA,
      "Neo.ClientError.General.InvalidArguments" },
    { D_NEO4J_ERROR_GENERAL_TRANSACTION_OUT_OF_MEMORY_ERROR,
      D_DB_VENDOR_KIND_INTERNAL,
      "Neo.ClientError.General.TransactionOutOfMemoryError" },
    { D_NEO4J_ERROR_GENERAL_UPGRADE_REQUIRED,
      D_DB_VENDOR_KIND_UNSUPPORTED,
      "Neo.ClientError.General.UpgradeRequired" },
    { D_NEO4J_ERROR_GENERAL_WRITE_ON_READ_ONLY_ACCESS_DATABASE,
      D_DB_VENDOR_KIND_DENIED,
      "Neo.ClientError.General.WriteOnReadOnlyAccessDatabase" },
    { D_NEO4J_ERROR_PROCEDURE_CALL_FAILED,
      D_DB_VENDOR_KIND_INTERNAL,
      "Neo.ClientError.Procedure.ProcedureCallFailed" },
    { D_NEO4J_ERROR_PROCEDURE_NOT_FOUND,
      D_DB_VENDOR_KIND_NOT_FOUND,
      "Neo.ClientError.Procedure.ProcedureNotFound" },
    { D_NEO4J_ERROR_PROCEDURE_REGISTRATION_FAILED,
      D_DB_VENDOR_KIND_INTERNAL,
      "Neo.ClientError.Procedure.ProcedureRegistrationFailed" },
    { D_NEO4J_ERROR_PROCEDURE_TIMED_OUT,
      D_DB_VENDOR_KIND_BUSY,
      "Neo.ClientError.Procedure.ProcedureTimedOut" },
    { D_NEO4J_ERROR_PROCEDURE_TYPE_ERROR,
      D_DB_VENDOR_KIND_DATA,
      "Neo.ClientError.Procedure.TypeError" },
    { D_NEO4J_ERROR_REQUEST_INVALID,
      D_DB_VENDOR_KIND_INTERNAL,
      "Neo.ClientError.Request.Invalid" },
    { D_NEO4J_ERROR_REQUEST_INVALID_FORMAT,
      D_DB_VENDOR_KIND_INTERNAL,
      "Neo.ClientError.Request.InvalidFormat" },
    { D_NEO4J_ERROR_REQUEST_INVALID_USAGE,
      D_DB_VENDOR_KIND_CONNECTION,
      "Neo.ClientError.Request.InvalidUsage" },
    { D_NEO4J_ERROR_ROUTING_DBMS_IN_PANIC,
      D_DB_VENDOR_KIND_CONNECTION,
      "Neo.ClientError.Routing.DbmsInPanic" },
    { D_NEO4J_ERROR_ROUTING_FAILED,
      D_DB_VENDOR_KIND_CONNECTION,
      "Neo.ClientError.Routing.RoutingFailed" },
    { D_NEO4J_ERROR_SCHEMA_CONSTRAINT_ALREADY_EXISTS,
      D_DB_VENDOR_KIND_CONSTRAINT,
      "Neo.ClientError.Schema.ConstraintAlreadyExists" },
    { D_NEO4J_ERROR_SCHEMA_CONSTRAINT_NOT_FOUND,
      D_DB_VENDOR_KIND_NOT_FOUND,
      "Neo.ClientError.Schema.ConstraintNotFound" },
    { D_NEO4J_ERROR_SCHEMA_CONSTRAINT_VALIDATION_FAILED,
      D_DB_VENDOR_KIND_CONSTRAINT,
      "Neo.ClientError.Schema.ConstraintValidationFailed" },
    { D_NEO4J_ERROR_SCHEMA_CONSTRAINT_VIOLATION,
      D_DB_VENDOR_KIND_CONSTRAINT,
      "Neo.ClientError.Schema.ConstraintViolation" },
    { D_NEO4J_ERROR_SCHEMA_CONSTRAINT_WITH_NAME_ALREADY_EXISTS,
      D_DB_VENDOR_KIND_CONSTRAINT,
      "Neo.ClientError.Schema.ConstraintWithNameAlreadyExists" },
    { D_NEO4J_ERROR_SCHEMA_EQUIVALENT_SCHEMA_RULE_ALREADY_EXISTS,
      D_DB_VENDOR_KIND_CONSTRAINT,
      "Neo.ClientError.Schema.EquivalentSchemaRuleAlreadyExists" },
    { D_NEO4J_ERROR_SCHEMA_FORBIDDEN_ON_CONSTRAINT_INDEX,
      D_DB_VENDOR_KIND_CONSTRAINT,
      "Neo.ClientError.Schema.ForbiddenOnConstraintIndex" },
    { D_NEO4J_ERROR_SCHEMA_INDEX_ALREADY_EXISTS,
      D_DB_VENDOR_KIND_CONSTRAINT,
      "Neo.ClientError.Schema.IndexAlreadyExists" },
    { D_NEO4J_ERROR_SCHEMA_INDEX_MULTIPLE_FOUND,
      D_DB_VENDOR_KIND_SYNTAX,
      "Neo.ClientError.Schema.IndexMultipleFound" },
    { D_NEO4J_ERROR_SCHEMA_INDEX_NOT_APPLICABLE,
      D_DB_VENDOR_KIND_DATA,
      "Neo.ClientError.Schema.IndexNotApplicable" },
    { D_NEO4J_ERROR_SCHEMA_INDEX_NOT_FOUND,
      D_DB_VENDOR_KIND_NOT_FOUND,
      "Neo.ClientError.Schema.IndexNotFound" },
    { D_NEO4J_ERROR_SCHEMA_INDEX_WITH_NAME_ALREADY_EXISTS,
      D_DB_VENDOR_KIND_CONSTRAINT,
      "Neo.ClientError.Schema.IndexWithNameAlreadyExists" },
    { D_NEO4J_ERROR_SCHEMA_REPEATED_LABEL_IN_SCHEMA,
      D_DB_VENDOR_KIND_SYNTAX,
      "Neo.ClientError.Schema.RepeatedLabelInSchema" },
    { D_NEO4J_ERROR_SCHEMA_REPEATED_PROPERTY_IN_COMPOSITE_SCHEMA,
      D_DB_VENDOR_KIND_SYNTAX,
      "Neo.ClientError.Schema.RepeatedPropertyInCompositeSchema" },
    { D_NEO4J_ERROR_SCHEMA_REPEATED_RELATIONSHIP_TYPE_IN_SCHEMA,
      D_DB_VENDOR_KIND_SYNTAX,
      "Neo.ClientError.Schema.RepeatedRelationshipTypeInSchema" },
    { D_NEO4J_ERROR_SCHEMA_RULE_ENTRY_SIZE_LIMIT_ERROR,
      D_DB_VENDOR_KIND_UNSUPPORTED,
      "Neo.ClientError.Schema.SchemaRuleEntrySizeLimitError" },
    { D_NEO4J_ERROR_SCHEMA_TOKEN_LENGTH_ERROR,
      D_DB_VENDOR_KIND_DATA,
      "Neo.ClientError.Schema.TokenLengthError" },
    { D_NEO4J_ERROR_SCHEMA_TOKEN_NAME_ERROR,
      D_DB_VENDOR_KIND_DATA,
      "Neo.ClientError.Schema.TokenNameError" },
    { D_NEO4J_ERROR_SECURITY_AUTHENTICATION_RATE_LIMIT,
      D_DB_VENDOR_KIND_AUTH,
      "Neo.ClientError.Security.AuthenticationRateLimit" },
    { D_NEO4J_ERROR_SECURITY_AUTHORIZATION_EXPIRED,
      D_DB_VENDOR_KIND_AUTH,
      "Neo.ClientError.Security.AuthorizationExpired" },
    { D_NEO4J_ERROR_SECURITY_CREDENTIALS_EXPIRED,
      D_DB_VENDOR_KIND_AUTH,
      "Neo.ClientError.Security.CredentialsExpired" },
    { D_NEO4J_ERROR_SECURITY_FORBIDDEN,
      D_DB_VENDOR_KIND_DENIED,
      "Neo.ClientError.Security.Forbidden" },
    { D_NEO4J_ERROR_SECURITY_TOKEN_EXPIRED,
      D_DB_VENDOR_KIND_AUTH,
      "Neo.ClientError.Security.TokenExpired" },
    { D_NEO4J_ERROR_SECURITY_UNAUTHORIZED,
      D_DB_VENDOR_KIND_AUTH,
      "Neo.ClientError.Security.Unauthorized" },
    { D_NEO4J_ERROR_STATEMENT_ACCESS_MODE,
      D_DB_VENDOR_KIND_DENIED,
      "Neo.ClientError.Statement.AccessMode" },
    { D_NEO4J_ERROR_STATEMENT_ARGUMENT_ERROR,
      D_DB_VENDOR_KIND_DATA,
      "Neo.ClientError.Statement.ArgumentError" },
    { D_NEO4J_ERROR_STATEMENT_ARITHMETIC_ERROR,
      D_DB_VENDOR_KIND_DATA,
      "Neo.ClientError.Statement.ArithmeticError" },
    { D_NEO4J_ERROR_STATEMENT_CONSTRAINT_VERIFICATION_FAILED,
      D_DB_VENDOR_KIND_CONSTRAINT,
      "Neo.ClientError.Statement.ConstraintVerificationFailed" },
    { D_NEO4J_ERROR_STATEMENT_ENTITY_NOT_FOUND,
      D_DB_VENDOR_KIND_NOT_FOUND,
      "Neo.ClientError.Statement.EntityNotFound" },
    { D_NEO4J_ERROR_STATEMENT_EXTERNAL_RESOURCE_FAILED,
      D_DB_VENDOR_KIND_INTERNAL,
      "Neo.ClientError.Statement.ExternalResourceFailed" },
    { D_NEO4J_ERROR_STATEMENT_INVALID_TARGET_DATABASE_ERROR,
      D_DB_VENDOR_KIND_UNSUPPORTED,
      "Neo.ClientError.Statement.InvalidTargetDatabaseError" },
    { D_NEO4J_ERROR_STATEMENT_NOT_SYSTEM_DATABASE_ERROR,
      D_DB_VENDOR_KIND_UNSUPPORTED,
      "Neo.ClientError.Statement.NotSystemDatabaseError" },
    { D_NEO4J_ERROR_STATEMENT_PARAMETER_MISSING,
      D_DB_VENDOR_KIND_NOT_FOUND,
      "Neo.ClientError.Statement.ParameterMissing" },
    { D_NEO4J_ERROR_STATEMENT_PROPERTY_NOT_FOUND,
      D_DB_VENDOR_KIND_NOT_FOUND,
      "Neo.ClientError.Statement.PropertyNotFound" },
    { D_NEO4J_ERROR_STATEMENT_REMOTE_EXECUTION_CLIENT_ERROR,
      D_DB_VENDOR_KIND_SYNTAX,
      "Neo.ClientError.Statement.RemoteExecutionClientError" },
    { D_NEO4J_ERROR_STATEMENT_RUNTIME_UNSUPPORTED_ERROR,
      D_DB_VENDOR_KIND_UNSUPPORTED,
      "Neo.ClientError.Statement.RuntimeUnsupportedError" },
    { D_NEO4J_ERROR_STATEMENT_SEMANTIC_ERROR,
      D_DB_VENDOR_KIND_SYNTAX,
      "Neo.ClientError.Statement.SemanticError" },
    { D_NEO4J_ERROR_STATEMENT_SYNTAX_ERROR,
      D_DB_VENDOR_KIND_SYNTAX,
      "Neo.ClientError.Statement.SyntaxError" },
    { D_NEO4J_ERROR_STATEMENT_TYPE_ERROR,
      D_DB_VENDOR_KIND_DATA,
      "Neo.ClientError.Statement.TypeError" },
    { D_NEO4J_ERROR_STATEMENT_UNSUPPORTED_ADMINISTRATION_COMMAND,
      D_DB_VENDOR_KIND_UNSUPPORTED,
      "Neo.ClientError.Statement.UnsupportedAdministrationCommand" },
    { D_NEO4J_ERROR_STATEMENT_UNSUPPORTED_OPERATION_ERROR,
      D_DB_VENDOR_KIND_UNSUPPORTED,
      "Neo.ClientError.Statement.UnsupportedOperationError" },
    { D_NEO4J_ERROR_TRANSACTION_FORBIDDEN_DUE_TO_TRANSACTION_TYPE,
      D_DB_VENDOR_KIND_UNSUPPORTED,
      "Neo.ClientError.Transaction.ForbiddenDueToTransactionType" },
    { D_NEO4J_ERROR_TRANSACTION_INVALID_BOOKMARK,
      D_DB_VENDOR_KIND_DATA,
      "Neo.ClientError.Transaction.InvalidBookmark" },
    { D_NEO4J_ERROR_TRANSACTION_INVALID_BOOKMARK_MIXTURE,
      D_DB_VENDOR_KIND_DATA,
      "Neo.ClientError.Transaction.InvalidBookmarkMixture" },
    { D_NEO4J_ERROR_TRANSACTION_LOCK_CLIENT_STOPPED,
      D_DB_VENDOR_KIND_BUSY,
      "Neo.ClientError.Transaction.LockClientStopped" },
    { D_NEO4J_ERROR_TRANSACTION_TERMINATED,
      D_DB_VENDOR_KIND_BUSY,
      "Neo.ClientError.Transaction.Terminated" },
    { D_NEO4J_ERROR_TRANSACTION_ACCESSED_CONCURRENTLY,
      D_DB_VENDOR_KIND_BUSY,
      "Neo.ClientError.Transaction.TransactionAccessedConcurrently" },
    { D_NEO4J_ERROR_TRANSACTION_HOOK_FAILED,
      D_DB_VENDOR_KIND_INTERNAL,
      "Neo.ClientError.Transaction.TransactionHookFailed" },
    { D_NEO4J_ERROR_TRANSACTION_MARKED_AS_FAILED,
      D_DB_VENDOR_KIND_UNSUPPORTED,
      "Neo.ClientError.Transaction.TransactionMarkedAsFailed" },
    { D_NEO4J_ERROR_TRANSACTION_NOT_FOUND,
      D_DB_VENDOR_KIND_NOT_FOUND,
      "Neo.ClientError.Transaction.TransactionNotFound" },
    { D_NEO4J_ERROR_TRANSACTION_TIMED_OUT,
      D_DB_VENDOR_KIND_BUSY,
      "Neo.ClientError.Transaction.TransactionTimedOut" },
    { D_NEO4J_ERROR_TRANSACTION_TIMED_OUT_CLIENT_CONFIGURATION,
      D_DB_VENDOR_KIND_BUSY,
      "Neo.ClientError.Transaction.TransactionTimedOutClientConfiguration" },
    { D_NEO4J_ERROR_TRANSACTION_VALIDATION_FAILED,
      D_DB_VENDOR_KIND_CONSTRAINT,
      "Neo.ClientError.Transaction.TransactionValidationFailed" },
    { D_NEO4J_ERROR_CHANGE_DATA_CAPTURE_FUTURE_IDENTIFIER,
      D_DB_VENDOR_KIND_BUSY,
      "Neo.TransientError.ChangeDataCapture.FutureIdentifier" },
    { D_NEO4J_ERROR_CLUSTER_REPLICATION_FAILURE,
      D_DB_VENDOR_KIND_BUSY,
      "Neo.TransientError.Cluster.ReplicationFailure" },
    { D_NEO4J_ERROR_GENERAL_DATABASE_UNAVAILABLE,
      D_DB_VENDOR_KIND_CONNECTION,
      "Neo.TransientError.General.DatabaseUnavailable" },
    { D_NEO4J_ERROR_GENERAL_ENTITY_ID_NOT_FOUND,
      D_DB_VENDOR_KIND_BUSY,
      "Neo.TransientError.General.EntityIdNotFound" },
    { D_NEO4J_ERROR_GENERAL_MEMORY_POOL_OUT_OF_MEMORY_ERROR,
      D_DB_VENDOR_KIND_BUSY,
      "Neo.TransientError.General.MemoryPoolOutOfMemoryError" },
    { D_NEO4J_ERROR_GENERAL_OUT_OF_MEMORY_ERROR,
      D_DB_VENDOR_KIND_BUSY,
      "Neo.TransientError.General.OutOfMemoryError" },
    { D_NEO4J_ERROR_GENERAL_REMOTE_FAILURE,
      D_DB_VENDOR_KIND_BUSY,
      "Neo.TransientError.General.RemoteFailure" },
    { D_NEO4J_ERROR_GENERAL_STACK_OVER_FLOW_ERROR,
      D_DB_VENDOR_KIND_BUSY,
      "Neo.TransientError.General.StackOverFlowError" },
    { D_NEO4J_ERROR_GENERAL_TRANSACTION_MEMORY_LIMIT,
      D_DB_VENDOR_KIND_BUSY,
      "Neo.TransientError.General.TransactionMemoryLimit" },
    { D_NEO4J_ERROR_REQUEST_NO_THREADS_AVAILABLE,
      D_DB_VENDOR_KIND_BUSY,
      "Neo.TransientError.Request.NoThreadsAvailable" },
    { D_NEO4J_ERROR_REQUEST_RESOURCE_EXHAUSTION,
      D_DB_VENDOR_KIND_BUSY,
      "Neo.TransientError.Request.ResourceExhaustion" },
    { D_NEO4J_ERROR_SECURITY_AUTH_PROVIDER_FAILED,
      D_DB_VENDOR_KIND_BUSY,
      "Neo.TransientError.Security.AuthProviderFailed" },
    { D_NEO4J_ERROR_SECURITY_AUTH_PROVIDER_TIMEOUT,
      D_DB_VENDOR_KIND_BUSY,
      "Neo.TransientError.Security.AuthProviderTimeout" },
    { D_NEO4J_ERROR_SECURITY_MODIFIED_CONCURRENTLY,
      D_DB_VENDOR_KIND_BUSY,
      "Neo.TransientError.Security.ModifiedConcurrently" },
    { D_NEO4J_ERROR_STATEMENT_EXECUTION_TIMEOUT,
      D_DB_VENDOR_KIND_BUSY,
      "Neo.TransientError.Statement.ExecutionTimeout" },
    { D_NEO4J_ERROR_STATEMENT_REMOTE_EXECUTION_TRANSIENT_ERROR,
      D_DB_VENDOR_KIND_BUSY,
      "Neo.TransientError.Statement.RemoteExecutionTransientError" },
    { D_NEO4J_ERROR_TRANSACTION_BOOKMARK_TIMEOUT,
      D_DB_VENDOR_KIND_BUSY,
      "Neo.TransientError.Transaction.BookmarkTimeout" },
    { D_NEO4J_ERROR_TRANSACTION_CONSTRAINTS_CHANGED,
      D_DB_VENDOR_KIND_BUSY,
      "Neo.TransientError.Transaction.ConstraintsChanged" },
    { D_NEO4J_ERROR_TRANSACTION_DEADLOCK_DETECTED,
      D_DB_VENDOR_KIND_BUSY,
      "Neo.TransientError.Transaction.DeadlockDetected" },
    { D_NEO4J_ERROR_TRANSACTION_INTERRUPTED,
      D_DB_VENDOR_KIND_BUSY,
      "Neo.TransientError.Transaction.Interrupted" },
    { D_NEO4J_ERROR_TRANSACTION_LEADER_SWITCH,
      D_DB_VENDOR_KIND_BUSY,
      "Neo.TransientError.Transaction.LeaderSwitch" },
    { D_NEO4J_ERROR_TRANSACTION_LEASE_EXPIRED,
      D_DB_VENDOR_KIND_BUSY,
      "Neo.TransientError.Transaction.LeaseExpired" },
    { D_NEO4J_ERROR_TRANSACTION_LOCK_ACQUISITION_TIMEOUT,
      D_DB_VENDOR_KIND_BUSY,
      "Neo.TransientError.Transaction.LockAcquisitionTimeout" },
    { D_NEO4J_ERROR_TRANSACTION_MAXIMUM_TRANSACTION_LIMIT_REACHED,
      D_DB_VENDOR_KIND_BUSY,
      "Neo.TransientError.Transaction.MaximumTransactionLimitReached" },
    { D_NEO4J_ERROR_TRANSACTION_OUTDATED,
      D_DB_VENDOR_KIND_BUSY,
      "Neo.TransientError.Transaction.Outdated" },
    { D_NEO4J_ERROR_TRANSACTION_QUERY_EXECUTION_FAILED_ON_TRANSACTION,
      D_DB_VENDOR_KIND_BUSY,
      "Neo.TransientError.Transaction.QueryExecutionFailedOnTransaction" },
    { D_NEO4J_ERROR_CHANGE_DATA_CAPTURE_DISABLED,
      D_DB_VENDOR_KIND_UNSUPPORTED,
      "Neo.DatabaseError.ChangeDataCapture.Disabled" },
    { D_NEO4J_ERROR_CHANGE_DATA_CAPTURE_SCAN_FAILURE,
      D_DB_VENDOR_KIND_INTERNAL,
      "Neo.DatabaseError.ChangeDataCapture.ScanFailure" },
    { D_NEO4J_ERROR_DATABASE_LIMIT_REACHED,
      D_DB_VENDOR_KIND_INTERNAL,
      "Neo.DatabaseError.Database.DatabaseLimitReached" },
    { D_NEO4J_ERROR_DATABASE_UNABLE_TO_START_DATABASE,
      D_DB_VENDOR_KIND_CONNECTION,
      "Neo.DatabaseError.Database.UnableToStartDatabase" },
    { D_NEO4J_ERROR_DATABASE_UNKNOWN,
      D_DB_VENDOR_KIND_INTERNAL,
      "Neo.DatabaseError.Database.Unknown" },
    { D_NEO4J_ERROR_FABRIC_REMOTE_EXECUTION_FAILED,
      D_DB_VENDOR_KIND_INTERNAL,
      "Neo.DatabaseError.Fabric.RemoteExecutionFailed" },
    { D_NEO4J_ERROR_GENERAL_INDEX_CORRUPTION_DETECTED,
      D_DB_VENDOR_KIND_INTERNAL,
      "Neo.DatabaseError.General.IndexCorruptionDetected" },
    { D_NEO4J_ERROR_GENERAL_SCHEMA_CORRUPTION_DETECTED,
      D_DB_VENDOR_KIND_INTERNAL,
      "Neo.DatabaseError.General.SchemaCorruptionDetected" },
    { D_NEO4J_ERROR_GENERAL_STORAGE_DAMAGE_DETECTED,
      D_DB_VENDOR_KIND_INTERNAL,
      "Neo.DatabaseError.General.StorageDamageDetected" },
    { D_NEO4J_ERROR_GENERAL_UNKNOWN_ERROR,
      D_DB_VENDOR_KIND_INTERNAL,
      "Neo.DatabaseError.General.UnknownError" },
    { D_NEO4J_ERROR_SCHEMA_CONSTRAINT_CREATION_FAILED,
      D_DB_VENDOR_KIND_INTERNAL,
      "Neo.DatabaseError.Schema.ConstraintCreationFailed" },
    { D_NEO4J_ERROR_SCHEMA_CONSTRAINT_DROP_FAILED,
      D_DB_VENDOR_KIND_INTERNAL,
      "Neo.DatabaseError.Schema.ConstraintDropFailed" },
    { D_NEO4J_ERROR_SCHEMA_INDEX_CREATION_FAILED,
      D_DB_VENDOR_KIND_INTERNAL,
      "Neo.DatabaseError.Schema.IndexCreationFailed" },
    { D_NEO4J_ERROR_SCHEMA_INDEX_DROP_FAILED,
      D_DB_VENDOR_KIND_INTERNAL,
      "Neo.DatabaseError.Schema.IndexDropFailed" },
    { D_NEO4J_ERROR_SCHEMA_LABEL_ACCESS_FAILED,
      D_DB_VENDOR_KIND_INTERNAL,
      "Neo.DatabaseError.Schema.LabelAccessFailed" },
    { D_NEO4J_ERROR_SCHEMA_PROPERTY_KEY_ACCESS_FAILED,
      D_DB_VENDOR_KIND_INTERNAL,
      "Neo.DatabaseError.Schema.PropertyKeyAccessFailed" },
    { D_NEO4J_ERROR_SCHEMA_RELATIONSHIP_TYPE_ACCESS_FAILED,
      D_DB_VENDOR_KIND_INTERNAL,
      "Neo.DatabaseError.Schema.RelationshipTypeAccessFailed" },
    { D_NEO4J_ERROR_SCHEMA_RULE_ACCESS_FAILED,
      D_DB_VENDOR_KIND_INTERNAL,
      "Neo.DatabaseError.Schema.SchemaRuleAccessFailed" },
    { D_NEO4J_ERROR_SCHEMA_RULE_DUPLICATE_FOUND,
      D_DB_VENDOR_KIND_INTERNAL,
      "Neo.DatabaseError.Schema.SchemaRuleDuplicateFound" },
    { D_NEO4J_ERROR_SCHEMA_TOKEN_LIMIT_REACHED,
      D_DB_VENDOR_KIND_INTERNAL,
      "Neo.DatabaseError.Schema.TokenLimitReached" },
    { D_NEO4J_ERROR_STATEMENT_EXECUTION_FAILED,
      D_DB_VENDOR_KIND_INTERNAL,
      "Neo.DatabaseError.Statement.ExecutionFailed" },
    { D_NEO4J_ERROR_STATEMENT_REMOTE_EXECUTION_FAILED,
      D_DB_VENDOR_KIND_INTERNAL,
      "Neo.DatabaseError.Statement.RemoteExecutionFailed" },
    { D_NEO4J_ERROR_TRANSACTION_LINKED_TRANSACTION_ERROR,
      D_DB_VENDOR_KIND_INTERNAL,
      "Neo.DatabaseError.Transaction.LinkedTransactionError" },
    { D_NEO4J_ERROR_TRANSACTION_COMMIT_FAILED,
      D_DB_VENDOR_KIND_INTERNAL,
      "Neo.DatabaseError.Transaction.TransactionCommitFailed" },
    { D_NEO4J_ERROR_TRANSACTION_LOG_ERROR,
      D_DB_VENDOR_KIND_INTERNAL,
      "Neo.DatabaseError.Transaction.TransactionLogError" },
    { D_NEO4J_ERROR_TRANSACTION_ROLLBACK_FAILED,
      D_DB_VENDOR_KIND_INTERNAL,
      "Neo.DatabaseError.Transaction.TransactionRollbackFailed" },
    { D_NEO4J_ERROR_TRANSACTION_START_FAILED,
      D_DB_VENDOR_KIND_INTERNAL,
      "Neo.DatabaseError.Transaction.TransactionStartFailed" },
    { D_NEO4J_ERROR_TRANSACTION_TERMINATION_FAILED,
      D_DB_VENDOR_KIND_INTERNAL,
      "Neo.DatabaseError.Transaction.TransactionTerminationFailed" }
};

// dj_internal_neo4j_classes
//   table: the classes, by the first digit of their codes, less one: the text a
// code of the class begins with, and the kind of one the table does not have.
static const struct dj_internal_neo4j_code dj_internal_neo4j_classes[] =
{
    { D_NEO4J_ERROR_CLIENT_OTHER,
      D_DB_VENDOR_KIND_SYNTAX,
      "Neo.ClientError." },
    { D_NEO4J_ERROR_TRANSIENT_OTHER,
      D_DB_VENDOR_KIND_BUSY,
      "Neo.TransientError." },
    { D_NEO4J_ERROR_DATABASE_OTHER,
      D_DB_VENDOR_KIND_INTERNAL,
      "Neo.DatabaseError." }
};

// dj_internal_neo4j_kind_fn, dj_internal_neo4j_kind_user
//   the process's sorting of failures, and what it is given; NULL for the
// default.
static dj_db_kind_fn dj_internal_neo4j_kind_fn   = NULL;
static void*         dj_internal_neo4j_kind_user = NULL;

/**
 * @brief Finds a code of the server's by its number.
 *
 * @param[in] _result  the number.
 * @return its row; `NULL` for one the table does not have.
 */
static
const struct dj_internal_neo4j_code*
d_internal_find_code(
    int _result
)
{
    size_t first = 0u;
    size_t end   = sizeof(dj_internal_neo4j_codes) /
                   sizeof(dj_internal_neo4j_codes[0]);

    // the half it is in, until there is none
    while (first < end)
    {
        const size_t middle = first + ((end - first) / 2u);
        const int    code   = dj_internal_neo4j_codes[middle].code;

        if (code == _result)
        {
            return &dj_internal_neo4j_codes[middle];
        }

        if (code < _result)
        {
            first = middle + 1u;
        }
        else
        {
            end = middle;
        }
    }

    return NULL;
}


//==============================================================================
// 2.  RESULTS
//==============================================================================

// 2.2    Reading a result
//------------------------------------------------------------------------------
/*
d_neo4j_result_is_server
  The three classes' numbers are one run.
*/
bool
d_neo4j_result_is_server(
    int _result
)
{
    return ( (_result >= SERVER_FIRST) &&
             (_result < SERVER_END) );
}

/*
d_neo4j_result_is_connection
  What the layer reports of itself leaves the connection as it was, for memory,
size and depth; every other failure of its own, net's and TLS's end it.
*/
bool
d_neo4j_result_is_connection(
    int _result
)
{
    return ( (_result >= SERVER_END)               &&
             (_result != D_NEO4J_LAYER_NO_MEMORY)  &&
             (_result != D_NEO4J_LAYER_TOO_LARGE)  &&
             (_result != D_NEO4J_LAYER_TOO_DEEP) );
}

/*
d_neo4j_result_is_transient
  Neo4j's own drivers add to the TransientErrors two of a write that went to the
wrong server and one of a sign-in that has run out, each of which another
connection sets right. A server that broke the protocol, or speaks no version
the layer does, will do so again; so will TLS that was refused.
*/
bool
d_neo4j_result_is_transient(
    int _result
)
{
    if (d_neo4j_result_is_server(_result))
    {
        return (
            ((_result / CLASS_SIZE) ==
                 (D_NEO4J_ERROR_TRANSIENT_OTHER / CLASS_SIZE))           ||
            (_result == D_NEO4J_ERROR_CLUSTER_NOT_A_LEADER)              ||
            (_result ==
                 D_NEO4J_ERROR_GENERAL_FORBIDDEN_ON_READ_ONLY_DATABASE)  ||
            (_result == D_NEO4J_ERROR_SECURITY_AUTHORIZATION_EXPIRED) );
    }

    return ( (_result == D_NEO4J_LAYER_CLOSED)    ||
             (_result == D_NEO4J_LAYER_NO_ROUTE)  ||
             ( (_result > D_NEO4J_LAYER_NET) &&
               (_result < D_NEO4J_LAYER_TLS) ) );
}

/*
d_neo4j_result_name
  From the table.
*/
const char*
d_neo4j_result_name(
    int _result
)
{
    const struct dj_internal_neo4j_code* const row =
        d_internal_find_code(_result);

    return (row) ? row->name
                 : "";
}

/*
d_neo4j_result_from_name
  The codes known first; then the class, where what follows it still has the
shape of a category and a title.
*/
int
d_neo4j_result_from_name(
    const char* _name
)
{
    const size_t codes   = sizeof(dj_internal_neo4j_codes) /
                           sizeof(dj_internal_neo4j_codes[0]);
    const size_t classes = sizeof(dj_internal_neo4j_classes) /
                           sizeof(dj_internal_neo4j_classes[0]);

    if (!_name)
    {
        return D_DB_INVALID_ARGUMENT;
    }

    for (size_t i = 0u; i < codes; ++i)
    {
        if (strcmp(dj_internal_neo4j_codes[i].name,
                   _name) == 0)
        {
            return dj_internal_neo4j_codes[i].code;
        }
    }

    for (size_t i = 0u; i < classes; ++i)
    {
        const char* const text = dj_internal_neo4j_classes[i].name;
        const size_t      size = strlen(text);

        if (strncmp(text,
                    _name,
                    size) != 0)
        {
            continue;
        }

        // a category, a point and a title
        const char* const rest  = _name + size;
        const char* const point = strchr(rest,
                                         '.');

        if ( (point)          &&
             (point != rest)  &&
             (point[1] != '\0') )
        {
            return dj_internal_neo4j_classes[i].code;
        }
    }

    return D_DB_INVALID_ARGUMENT;
}

/**
 * @brief Describes one of the layer's own failures.
 *
 * @param[in] _result  the failure, below D_NEO4J_LAYER_NET.
 * @return the words.
 */
static
const char*
d_internal_layer_message(
    int _result
)
{
    switch (_result)
    {
        case D_NEO4J_LAYER_NO_MEMORY:
            return "out of memory";
        case D_NEO4J_LAYER_PROTOCOL:
            return "the server broke Bolt's protocol";
        case D_NEO4J_LAYER_VERSION:
            return "the server speaks no version of Bolt the layer does";
        case D_NEO4J_LAYER_TOO_LARGE:
            return "a message is larger than the layer takes "
                   "(D_CFG_NEO4J_MESSAGE_MAX)";
        case D_NEO4J_LAYER_TOO_DEEP:
            return "a value nests deeper than the layer goes "
                   "(D_CFG_NEO4J_DEPTH_MAX)";
        case D_NEO4J_LAYER_CLOSED:
            return "the connection is closed";
        case D_NEO4J_LAYER_NO_ROUTE:
            return "the cluster has no server fit for the connection";
        default:
            return "unknown result";
    }
}

#if (D_INTERNAL_NEO4J == 1)

/**
 * @brief Describes a failure of net's or of TLS's, in its own words.
 *
 * @param[in] _result  the failure, above D_NEO4J_LAYER_NET.
 * @return the words.
 */
static
const char*
d_internal_net_message(
    int _result
)
{
    if (_result <= D_NEO4J_LAYER_TLS)
    {
        return d_net_error_string(
                   (enum dj_net_error)(_result - D_NEO4J_LAYER_NET));
    }

    const char* const name = d_tls_error_name(
        (enum dj_tls_error)(_result - D_NEO4J_LAYER_TLS));

    return (name) ? name
                  : "unknown result";
}

#else

/**
 * @brief Describes a failure of net's or of TLS's, which a build of stubs links
 *        neither of and meets none of.
 *
 * @param[in] _result  the failure, above D_NEO4J_LAYER_NET.
 * @return the words.
 */
static
const char*
d_internal_net_message(
    int _result
)
{
    return (_result > D_NEO4J_LAYER_TLS) ? "a failure of TLS"
                                         : "a failure of the network";
}

#endif  // D_INTERNAL_NEO4J == 1

/*
d_neo4j_result_message
  Each range in the words of whoever's it is.
*/
const char*
d_neo4j_result_message(
    int _result
)
{
    // in a build of stubs, the build is what cannot
    if ( (_result == D_DB_UNSUPPORTED) &&
         (D_INTERNAL_NEO4J == 0) )
    {
        return "this build of the Neo4j layer has no sockets";
    }

    if (_result <= 0)
    {
        const char* const words = d_db_status_message(_result);

        return (words) ? words
                       : "unknown result";
    }

    if (d_neo4j_result_is_server(_result))
    {
        return "the server reported a failure; d_neo4j_error_message has its "
               "words";
    }

    return (_result > D_NEO4J_LAYER_NET) ? d_internal_net_message(_result)
                                         : d_internal_layer_message(_result);
}

// 2.3    Kinds
//------------------------------------------------------------------------------
/*
d_neo4j_kind
  Success and the negative results are no failure of the database's, so no
function sorts them.
*/
enum dj_db_vendor_kind
d_neo4j_kind(
    int32_t _result
)
{
    if (_result <= 0)
    {
        return D_DB_VENDOR_KIND_NONE;
    }

    return (dj_internal_neo4j_kind_fn)
               ? dj_internal_neo4j_kind_fn(_result,
                                           NULL,
                                           dj_internal_neo4j_kind_user)
               : d_neo4j_kind_default(_result,
                                      NULL,
                                      NULL);
}

/*
d_neo4j_kind_set
  Set once, before the first connection, so nothing guards it. NULL drops what
came with the function before.
*/
void
d_neo4j_kind_set(
    dj_db_kind_fn _fn,
    void*         _user
)
{
    dj_internal_neo4j_kind_fn   = _fn;
    dj_internal_neo4j_kind_user = (_fn) ? _user
                                        : NULL;

    return;
}

/*
d_neo4j_kind_default
  The table's, the class's, or, for what the server did not report, whether it
leaves the connection standing.
*/
enum dj_db_vendor_kind
d_neo4j_kind_default(
    int32_t     _result,
    const char* _sqlstate,
    void*       _user
)
{
    const int                                  result = (int)_result;
    const struct dj_internal_neo4j_code* const row    =
        d_internal_find_code(result);

    (void)_sqlstate;
    (void)_user;

    if (result <= 0)
    {
        return D_DB_VENDOR_KIND_NONE;
    }

    if (row)
    {
        return row->kind;
    }

    if (d_neo4j_result_is_server(result))
    {
        return dj_internal_neo4j_classes[(result / CLASS_SIZE) - 1].kind;
    }

    if (result == D_NEO4J_LAYER_NO_MEMORY)
    {
        return D_DB_VENDOR_KIND_INTERNAL;
    }

    return ( (result == D_NEO4J_LAYER_TOO_LARGE) ||
             (result == D_NEO4J_LAYER_TOO_DEEP) ) ? D_DB_VENDOR_KIND_DATA
                                                  : D_DB_VENDOR_KIND_CONNECTION;
}

#if (D_INTERNAL_NEO4J == 1)


//==============================================================================
// 3.  SERVERS
//==============================================================================

// 3.1    Versions
//------------------------------------------------------------------------------
/*
d_neo4j_server_agent
  As HELLO's answer had it.
*/
const char*
d_neo4j_server_agent(
    const struct dj_neo4j* _db
)
{
    return (_db) ? _db->agent
                 : "";
}

/*
d_neo4j_server_version
  What follows the name's slash, and the name where it has none.
*/
const char*
d_neo4j_server_version(
    const struct dj_neo4j* _db
)
{
    const char* const agent = d_neo4j_server_agent(_db);
    const char* const slash = strrchr(agent,
                                      '/');

    return (slash) ? (slash + 1)
                   : agent;
}

/*
d_neo4j_server_version_number
  Three numbers with points between them; a part that is not there is 0, and
what follows the third, "-SNAPSHOT" or a build's number, is passed over. No part
grows past what the next one's place leaves it.
*/
unsigned long
d_neo4j_server_version_number(
    const struct dj_neo4j* _db
)
{
    const char*   at       = d_neo4j_server_version(_db);
    unsigned long parts[3] = { 0ul, 0ul, 0ul };

    for (size_t i = 0u; i < 3u; ++i)
    {
        while ( (*at >= '0') &&
                (*at <= '9') )
        {
            if (parts[i] < 10000ul)
            {
                parts[i] = (parts[i] * 10ul) + (unsigned long)(*at - '0');
            }

            ++at;
        }

        if (*at != '.')
        {
            break;
        }

        ++at;
    }

    return (parts[0] * 10000ul) + (parts[1] * 100ul) + parts[2];
}

/*
d_neo4j_server_at_least
  By the number, so a server without one is at no version but 0.0.0.
*/
bool
d_neo4j_server_at_least(
    const struct dj_neo4j* _db,
    unsigned               _major,
    unsigned               _minor,
    unsigned               _patch
)
{
    const unsigned long wanted = ((unsigned long)_major * 10000ul) +
                                 ((unsigned long)_minor * 100ul)   +
                                 (unsigned long)_patch;

    return ( (_db) &&
             (d_neo4j_server_version_number(_db) >= wanted) );
}

/*
d_neo4j_bolt_version
  As the handshake settled it.
*/
unsigned
d_neo4j_bolt_version(
    const struct dj_neo4j* _db
)
{
    return (_db) ? _db->bolt
                 : 0u;
}

/*
d_neo4j_connection_id
  As HELLO's answer had it.
*/
const char*
d_neo4j_connection_id(
    const struct dj_neo4j* _db
)
{
    return (_db) ? _db->connection_id
                 : "";
}

// 3.2    Features
//------------------------------------------------------------------------------
/*
d_neo4j_supports
  Each came with a version of Bolt, and none has gone.
*/
bool
d_neo4j_supports(
    const struct dj_neo4j* _db,
    enum dj_neo4j_feature  _feature
)
{
    const unsigned bolt = d_neo4j_bolt_version(_db);

    switch (_feature)
    {
        case D_NEO4J_FEATURE_NOTIFICATIONS:
            return (bolt >= 502u);
        case D_NEO4J_FEATURE_GQL_STATUS:
            return (bolt >= 507u);
        case D_NEO4J_FEATURE_VECTOR:
            return (bolt >= 600u);
        case D_NEO4J_FEATURE_UUID:
            return (bolt >= 601u);
        default:
            return false;
    }
}


//==============================================================================
// 4.  HANDLES
//==============================================================================

// 4.1    Errors
//------------------------------------------------------------------------------
/*
d_neo4j_error_code
  As recorded.
*/
int
d_neo4j_error_code(
    const struct dj_neo4j* _db
)
{
    return (_db) ? _db->last.result
                 : 0;
}

/*
d_neo4j_error_message
  As recorded; the result's own words where there was no memory for the
message.
*/
const char*
d_neo4j_error_message(
    const struct dj_neo4j* _db
)
{
    if ( (!_db) ||
         (_db->last.result == 0) )
    {
        return "";
    }

    return (_db->last.text.length > 0u)
               ? _db->last.text.data
               : d_neo4j_result_message(_db->last.result);
}

/*
d_neo4j_error_name
  The server's own text, which a code the layer does not know is told by.
*/
const char*
d_neo4j_error_name(
    const struct dj_neo4j* _db
)
{
    return (_db) ? _db->last.name
                 : "";
}

/*
d_neo4j_error_gql_status
  As the server gave it.
*/
const char*
d_neo4j_error_gql_status(
    const struct dj_neo4j* _db
)
{
    return (_db) ? _db->last.gql
                 : "";
}

#else


//==============================================================================
// WITHOUT SOCKETS
//==============================================================================
// Built as stubs (D_CFG_NEO4J 0), no handle can exist, so none is read: each
// function answers as it does for NULL.

/*
d_neo4j_server_agent
  Without a server, "".
*/
const char*
d_neo4j_server_agent(
    const struct dj_neo4j* _db
)
{
    (void)_db;

    return "";
}

/*
d_neo4j_server_version
  Without a server, "".
*/
const char*
d_neo4j_server_version(
    const struct dj_neo4j* _db
)
{
    (void)_db;

    return "";
}

/*
d_neo4j_server_version_number
  Without a server, 0.
*/
unsigned long
d_neo4j_server_version_number(
    const struct dj_neo4j* _db
)
{
    (void)_db;

    return 0ul;
}

/*
d_neo4j_server_at_least
  Without a server, false.
*/
bool
d_neo4j_server_at_least(
    const struct dj_neo4j* _db,
    unsigned               _major,
    unsigned               _minor,
    unsigned               _patch
)
{
    (void)_db;
    (void)_major;
    (void)_minor;
    (void)_patch;

    return false;
}

/*
d_neo4j_bolt_version
  Without a connection, 0.
*/
unsigned
d_neo4j_bolt_version(
    const struct dj_neo4j* _db
)
{
    (void)_db;

    return 0u;
}

/*
d_neo4j_connection_id
  Without a connection, "".
*/
const char*
d_neo4j_connection_id(
    const struct dj_neo4j* _db
)
{
    (void)_db;

    return "";
}

/*
d_neo4j_supports
  Without a server, false.
*/
bool
d_neo4j_supports(
    const struct dj_neo4j* _db,
    enum dj_neo4j_feature  _feature
)
{
    (void)_db;
    (void)_feature;

    return false;
}

/*
d_neo4j_error_code
  Without a handle, 0.
*/
int
d_neo4j_error_code(
    const struct dj_neo4j* _db
)
{
    (void)_db;

    return 0;
}

/*
d_neo4j_error_message
  Without a handle, "".
*/
const char*
d_neo4j_error_message(
    const struct dj_neo4j* _db
)
{
    (void)_db;

    return "";
}

/*
d_neo4j_error_name
  Without a handle, "".
*/
const char*
d_neo4j_error_name(
    const struct dj_neo4j* _db
)
{
    (void)_db;

    return "";
}

/*
d_neo4j_error_gql_status
  Without a handle, "".
*/
const char*
d_neo4j_error_gql_status(
    const struct dj_neo4j* _db
)
{
    (void)_db;

    return "";
}


#endif  // D_INTERNAL_NEO4J == 1
