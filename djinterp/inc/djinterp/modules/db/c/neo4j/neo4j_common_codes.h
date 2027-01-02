/*******************************************************************************
* djinterp [db]                                             neo4j_common_codes.h
*
* The values of neo4j_common.h's enums, as #defines: dj_neo4j_error and
* dj_neo4j_layer_error. Each value is defined and commented here and nowhere
* else: neo4j_common.h's enums take their values from these names. This file
* includes nothing and defines nothing but these names, each ending in _V, so
* a program can take every value without the module, and any value works in
* #if.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/db/c/neo4j/neo4j_common_codes.h"
*     if (value == D_NEO4J_ERROR_STATEMENT_SYNTAX_ERROR_V)
*         ...
*   or include neo4j_common.h, which includes this file.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/db/c/neo4j/neo4j_common_codes.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.30
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  dj_neo4j_error
    --------------
    1.  D_NEO4J_ERROR_CLIENT_OTHER_V
    2.  D_NEO4J_ERROR_CHANGE_DATA_CAPTURE_INVALID_IDENTIFIER_V
    3.  D_NEO4J_ERROR_CLUSTER_NOT_A_LEADER_V
    4.  D_NEO4J_ERROR_CLUSTER_ROUTING_V
    5.  D_NEO4J_ERROR_DATA_UNSUPPORTED_BY_STORE_FORMAT_V
    6.  D_NEO4J_ERROR_DATABASE_NOT_FOUND_V
    7.  D_NEO4J_ERROR_DATABASE_EXISTING_ALIAS_FOUND_V
    8.  D_NEO4J_ERROR_DATABASE_EXISTING_DATABASE_FOUND_V
    9.  D_NEO4J_ERROR_DATABASE_ILLEGAL_ALIAS_CHAIN_V
    10. D_NEO4J_ERROR_FABRIC_ACCESS_MODE_V
    11. D_NEO4J_ERROR_GENERAL_FORBIDDEN_ON_READ_ONLY_DATABASE_V
    12. D_NEO4J_ERROR_GENERAL_INVALID_ARGUMENTS_V
    13. D_NEO4J_ERROR_GENERAL_TRANSACTION_OUT_OF_MEMORY_ERROR_V
    14. D_NEO4J_ERROR_GENERAL_UPGRADE_REQUIRED_V
    15. D_NEO4J_ERROR_GENERAL_WRITE_ON_READ_ONLY_ACCESS_DATABASE_V
    16. D_NEO4J_ERROR_PROCEDURE_CALL_FAILED_V
    17. D_NEO4J_ERROR_PROCEDURE_NOT_FOUND_V
    18. D_NEO4J_ERROR_PROCEDURE_REGISTRATION_FAILED_V
    19. D_NEO4J_ERROR_PROCEDURE_TIMED_OUT_V
    20. D_NEO4J_ERROR_PROCEDURE_TYPE_ERROR_V
    21. D_NEO4J_ERROR_REQUEST_INVALID_V
    22. D_NEO4J_ERROR_REQUEST_INVALID_FORMAT_V
    23. D_NEO4J_ERROR_REQUEST_INVALID_USAGE_V
    24. D_NEO4J_ERROR_ROUTING_DBMS_IN_PANIC_V
    25. D_NEO4J_ERROR_ROUTING_FAILED_V
    26. D_NEO4J_ERROR_SCHEMA_CONSTRAINT_ALREADY_EXISTS_V
    27. D_NEO4J_ERROR_SCHEMA_CONSTRAINT_NOT_FOUND_V
    28. D_NEO4J_ERROR_SCHEMA_CONSTRAINT_VALIDATION_FAILED_V
    29. D_NEO4J_ERROR_SCHEMA_CONSTRAINT_VIOLATION_V
    30. D_NEO4J_ERROR_SCHEMA_CONSTRAINT_WITH_NAME_ALREADY_EXISTS_V
    31. D_NEO4J_ERROR_SCHEMA_EQUIVALENT_SCHEMA_RULE_ALREADY_EXISTS_V
    32. D_NEO4J_ERROR_SCHEMA_FORBIDDEN_ON_CONSTRAINT_INDEX_V
    33. D_NEO4J_ERROR_SCHEMA_INDEX_ALREADY_EXISTS_V
    34. D_NEO4J_ERROR_SCHEMA_INDEX_MULTIPLE_FOUND_V
    35. D_NEO4J_ERROR_SCHEMA_INDEX_NOT_APPLICABLE_V
    36. D_NEO4J_ERROR_SCHEMA_INDEX_NOT_FOUND_V
    37. D_NEO4J_ERROR_SCHEMA_INDEX_WITH_NAME_ALREADY_EXISTS_V
    38. D_NEO4J_ERROR_SCHEMA_REPEATED_LABEL_IN_SCHEMA_V
    39. D_NEO4J_ERROR_SCHEMA_REPEATED_PROPERTY_IN_COMPOSITE_SCHEMA_V
    40. D_NEO4J_ERROR_SCHEMA_REPEATED_RELATIONSHIP_TYPE_IN_SCHEMA_V
    41. D_NEO4J_ERROR_SCHEMA_RULE_ENTRY_SIZE_LIMIT_ERROR_V
    42. D_NEO4J_ERROR_SCHEMA_TOKEN_LENGTH_ERROR_V
    43. D_NEO4J_ERROR_SCHEMA_TOKEN_NAME_ERROR_V
    44. D_NEO4J_ERROR_SECURITY_AUTHENTICATION_RATE_LIMIT_V
    45. D_NEO4J_ERROR_SECURITY_AUTHORIZATION_EXPIRED_V
    46. D_NEO4J_ERROR_SECURITY_CREDENTIALS_EXPIRED_V
    47. D_NEO4J_ERROR_SECURITY_FORBIDDEN_V
    48. D_NEO4J_ERROR_SECURITY_TOKEN_EXPIRED_V
    49. D_NEO4J_ERROR_SECURITY_UNAUTHORIZED_V
    50. D_NEO4J_ERROR_STATEMENT_ACCESS_MODE_V
    51. D_NEO4J_ERROR_STATEMENT_ARGUMENT_ERROR_V
    52. D_NEO4J_ERROR_STATEMENT_ARITHMETIC_ERROR_V
    53. D_NEO4J_ERROR_STATEMENT_CONSTRAINT_VERIFICATION_FAILED_V
    54. D_NEO4J_ERROR_STATEMENT_ENTITY_NOT_FOUND_V
    55. D_NEO4J_ERROR_STATEMENT_EXTERNAL_RESOURCE_FAILED_V
    56. D_NEO4J_ERROR_STATEMENT_INVALID_TARGET_DATABASE_ERROR_V
    57. D_NEO4J_ERROR_STATEMENT_NOT_SYSTEM_DATABASE_ERROR_V
    58. D_NEO4J_ERROR_STATEMENT_PARAMETER_MISSING_V
    59. D_NEO4J_ERROR_STATEMENT_PROPERTY_NOT_FOUND_V
    60. D_NEO4J_ERROR_STATEMENT_REMOTE_EXECUTION_CLIENT_ERROR_V
    61. D_NEO4J_ERROR_STATEMENT_RUNTIME_UNSUPPORTED_ERROR_V
    62. D_NEO4J_ERROR_STATEMENT_SEMANTIC_ERROR_V
    63. D_NEO4J_ERROR_STATEMENT_SYNTAX_ERROR_V
    64. D_NEO4J_ERROR_STATEMENT_TYPE_ERROR_V
    65. D_NEO4J_ERROR_STATEMENT_UNSUPPORTED_ADMINISTRATION_COMMAND_V
    66. D_NEO4J_ERROR_STATEMENT_UNSUPPORTED_OPERATION_ERROR_V
    67. D_NEO4J_ERROR_TRANSACTION_FORBIDDEN_DUE_TO_TRANSACTION_TYPE_V
    68. D_NEO4J_ERROR_TRANSACTION_INVALID_BOOKMARK_V
    69. D_NEO4J_ERROR_TRANSACTION_INVALID_BOOKMARK_MIXTURE_V
    70. D_NEO4J_ERROR_TRANSACTION_LOCK_CLIENT_STOPPED_V
    71. D_NEO4J_ERROR_TRANSACTION_TERMINATED_V
    72. D_NEO4J_ERROR_TRANSACTION_ACCESSED_CONCURRENTLY_V
    73. D_NEO4J_ERROR_TRANSACTION_HOOK_FAILED_V
    74. D_NEO4J_ERROR_TRANSACTION_MARKED_AS_FAILED_V
    75. D_NEO4J_ERROR_TRANSACTION_NOT_FOUND_V
    76. D_NEO4J_ERROR_TRANSACTION_TIMED_OUT_V
    77. D_NEO4J_ERROR_TRANSACTION_TIMED_OUT_CLIENT_CONFIGURATION_V
    78. D_NEO4J_ERROR_TRANSACTION_VALIDATION_FAILED_V
    79. D_NEO4J_ERROR_TRANSIENT_OTHER_V
    80. D_NEO4J_ERROR_CHANGE_DATA_CAPTURE_FUTURE_IDENTIFIER_V
    81. D_NEO4J_ERROR_CLUSTER_REPLICATION_FAILURE_V
    82. D_NEO4J_ERROR_GENERAL_DATABASE_UNAVAILABLE_V
    83. D_NEO4J_ERROR_GENERAL_ENTITY_ID_NOT_FOUND_V
    84. D_NEO4J_ERROR_GENERAL_MEMORY_POOL_OUT_OF_MEMORY_ERROR_V
    85. D_NEO4J_ERROR_GENERAL_OUT_OF_MEMORY_ERROR_V
    86. D_NEO4J_ERROR_GENERAL_REMOTE_FAILURE_V
    87. D_NEO4J_ERROR_GENERAL_STACK_OVER_FLOW_ERROR_V
    88. D_NEO4J_ERROR_GENERAL_TRANSACTION_MEMORY_LIMIT_V
    89. D_NEO4J_ERROR_REQUEST_NO_THREADS_AVAILABLE_V
    90. D_NEO4J_ERROR_REQUEST_RESOURCE_EXHAUSTION_V
    91. D_NEO4J_ERROR_SECURITY_AUTH_PROVIDER_FAILED_V
    92. D_NEO4J_ERROR_SECURITY_AUTH_PROVIDER_TIMEOUT_V
    93. D_NEO4J_ERROR_SECURITY_MODIFIED_CONCURRENTLY_V
    94. D_NEO4J_ERROR_STATEMENT_EXECUTION_TIMEOUT_V
    95. D_NEO4J_ERROR_STATEMENT_REMOTE_EXECUTION_TRANSIENT_ERROR_V
    96. D_NEO4J_ERROR_TRANSACTION_BOOKMARK_TIMEOUT_V
    97. D_NEO4J_ERROR_TRANSACTION_CONSTRAINTS_CHANGED_V
    98. D_NEO4J_ERROR_TRANSACTION_DEADLOCK_DETECTED_V
    99. D_NEO4J_ERROR_TRANSACTION_INTERRUPTED_V
    100. D_NEO4J_ERROR_TRANSACTION_LEADER_SWITCH_V
    101. D_NEO4J_ERROR_TRANSACTION_LEASE_EXPIRED_V
    102. D_NEO4J_ERROR_TRANSACTION_LOCK_ACQUISITION_TIMEOUT_V
    103. D_NEO4J_ERROR_TRANSACTION_MAXIMUM_TRANSACTION_LIMIT_REACHED_V
    104. D_NEO4J_ERROR_TRANSACTION_OUTDATED_V
    105. D_NEO4J_ERROR_TRANSACTION_QUERY_EXECUTION_FAILED_ON_TRANSACTION_V
    106. D_NEO4J_ERROR_DATABASE_OTHER_V
    107. D_NEO4J_ERROR_CHANGE_DATA_CAPTURE_DISABLED_V
    108. D_NEO4J_ERROR_CHANGE_DATA_CAPTURE_SCAN_FAILURE_V
    109. D_NEO4J_ERROR_DATABASE_LIMIT_REACHED_V
    110. D_NEO4J_ERROR_DATABASE_UNABLE_TO_START_DATABASE_V
    111. D_NEO4J_ERROR_DATABASE_UNKNOWN_V
    112. D_NEO4J_ERROR_FABRIC_REMOTE_EXECUTION_FAILED_V
    113. D_NEO4J_ERROR_GENERAL_INDEX_CORRUPTION_DETECTED_V
    114. D_NEO4J_ERROR_GENERAL_SCHEMA_CORRUPTION_DETECTED_V
    115. D_NEO4J_ERROR_GENERAL_STORAGE_DAMAGE_DETECTED_V
    116. D_NEO4J_ERROR_GENERAL_UNKNOWN_ERROR_V
    117. D_NEO4J_ERROR_SCHEMA_CONSTRAINT_CREATION_FAILED_V
    118. D_NEO4J_ERROR_SCHEMA_CONSTRAINT_DROP_FAILED_V
    119. D_NEO4J_ERROR_SCHEMA_INDEX_CREATION_FAILED_V
    120. D_NEO4J_ERROR_SCHEMA_INDEX_DROP_FAILED_V
    121. D_NEO4J_ERROR_SCHEMA_LABEL_ACCESS_FAILED_V
    122. D_NEO4J_ERROR_SCHEMA_PROPERTY_KEY_ACCESS_FAILED_V
    123. D_NEO4J_ERROR_SCHEMA_RELATIONSHIP_TYPE_ACCESS_FAILED_V
    124. D_NEO4J_ERROR_SCHEMA_RULE_ACCESS_FAILED_V
    125. D_NEO4J_ERROR_SCHEMA_RULE_DUPLICATE_FOUND_V
    126. D_NEO4J_ERROR_SCHEMA_TOKEN_LIMIT_REACHED_V
    127. D_NEO4J_ERROR_STATEMENT_EXECUTION_FAILED_V
    128. D_NEO4J_ERROR_STATEMENT_REMOTE_EXECUTION_FAILED_V
    129. D_NEO4J_ERROR_TRANSACTION_LINKED_TRANSACTION_ERROR_V
    130. D_NEO4J_ERROR_TRANSACTION_COMMIT_FAILED_V
    131. D_NEO4J_ERROR_TRANSACTION_LOG_ERROR_V
    132. D_NEO4J_ERROR_TRANSACTION_ROLLBACK_FAILED_V
    133. D_NEO4J_ERROR_TRANSACTION_START_FAILED_V
    134. D_NEO4J_ERROR_TRANSACTION_TERMINATION_FAILED_V
2.  dj_neo4j_layer_error
    --------------------
    1.  D_NEO4J_LAYER_NO_MEMORY_V
    2.  D_NEO4J_LAYER_PROTOCOL_V
    3.  D_NEO4J_LAYER_VERSION_V
    4.  D_NEO4J_LAYER_TOO_LARGE_V
    5.  D_NEO4J_LAYER_TOO_DEEP_V
    6.  D_NEO4J_LAYER_CLOSED_V
    7.  D_NEO4J_LAYER_NO_ROUTE_V
    8.  D_NEO4J_LAYER_NET_V
    9.  D_NEO4J_LAYER_TLS_V
*/

#ifndef DJINTERP_C_DB_NEO4J_COMMON_CODES_H
#define DJINTERP_C_DB_NEO4J_COMMON_CODES_H 1


//==============================================================================
// 1.  dj_neo4j_error
//==============================================================================
// dj_neo4j_error's values (neo4j_common.h, 2.1.1). Neo4j's own codes are text,
// "Neo.<class>.<category>.<title>", so the layer numbers them: the class's
// digit - 1 ClientError, 2 TransientError, 3 DatabaseError - then two for the
// category and two for the title, both in the alphabet's order when the list
// was made. The numbers are pinned: a code added later takes its category's
// next number. The list has every code Neo4j 5.26 and 2026.11 report as a
// failure.

// 1.1
// D_NEO4J_ERROR_CLIENT_OTHER_V
//   value: Neo.ClientError.*: any other failure of the request: a code this
// list does not have.
#define D_NEO4J_ERROR_CLIENT_OTHER_V                                       10000

// 1.2
// D_NEO4J_ERROR_CHANGE_DATA_CAPTURE_INVALID_IDENTIFIER_V
//   value: Neo.ClientError.ChangeDataCapture.InvalidIdentifier: a change
// identifier that is not one.
#define D_NEO4J_ERROR_CHANGE_DATA_CAPTURE_INVALID_IDENTIFIER_V             10101

// 1.3
// D_NEO4J_ERROR_CLUSTER_NOT_A_LEADER_V
//   value: Neo.ClientError.Cluster.NotALeader: a write sent to a server of the
// cluster that takes none.
#define D_NEO4J_ERROR_CLUSTER_NOT_A_LEADER_V                               10201

// 1.4
// D_NEO4J_ERROR_CLUSTER_ROUTING_V
//   value: Neo.ClientError.Cluster.Routing: no server the request could be
// passed on to.
#define D_NEO4J_ERROR_CLUSTER_ROUTING_V                                    10202

// 1.5
// D_NEO4J_ERROR_DATA_UNSUPPORTED_BY_STORE_FORMAT_V
//   value: Neo.ClientError.Data.DataUnsupportedByStoreFormat: a value the
// database's store format cannot hold.
#define D_NEO4J_ERROR_DATA_UNSUPPORTED_BY_STORE_FORMAT_V                   10301

// 1.6
// D_NEO4J_ERROR_DATABASE_NOT_FOUND_V
//   value: Neo.ClientError.Database.DatabaseNotFound: no database of that name.
#define D_NEO4J_ERROR_DATABASE_NOT_FOUND_V                                 10401

// 1.7
// D_NEO4J_ERROR_DATABASE_EXISTING_ALIAS_FOUND_V
//   value: Neo.ClientError.Database.ExistingAliasFound: the name is an alias
// already.
#define D_NEO4J_ERROR_DATABASE_EXISTING_ALIAS_FOUND_V                      10402

// 1.8
// D_NEO4J_ERROR_DATABASE_EXISTING_DATABASE_FOUND_V
//   value: Neo.ClientError.Database.ExistingDatabaseFound: the name is a
// database's already.
#define D_NEO4J_ERROR_DATABASE_EXISTING_DATABASE_FOUND_V                   10403

// 1.9
// D_NEO4J_ERROR_DATABASE_ILLEGAL_ALIAS_CHAIN_V
//   value: Neo.ClientError.Database.IllegalAliasChain: an alias of an alias.
#define D_NEO4J_ERROR_DATABASE_ILLEGAL_ALIAS_CHAIN_V                       10404

// 1.10
// D_NEO4J_ERROR_FABRIC_ACCESS_MODE_V
//   value: Neo.ClientError.Fabric.AccessMode: a composite query that writes
// where it may only read.
#define D_NEO4J_ERROR_FABRIC_ACCESS_MODE_V                                 10501

// 1.11
// D_NEO4J_ERROR_GENERAL_FORBIDDEN_ON_READ_ONLY_DATABASE_V
//   value: Neo.ClientError.General.ForbiddenOnReadOnlyDatabase: a write to a
// database that is read only.
#define D_NEO4J_ERROR_GENERAL_FORBIDDEN_ON_READ_ONLY_DATABASE_V            10601

// 1.12
// D_NEO4J_ERROR_GENERAL_INVALID_ARGUMENTS_V
//   value: Neo.ClientError.General.InvalidArguments: an argument that is empty
// or not allowed.
#define D_NEO4J_ERROR_GENERAL_INVALID_ARGUMENTS_V                          10602

// 1.13
// D_NEO4J_ERROR_GENERAL_TRANSACTION_OUT_OF_MEMORY_ERROR_V
//   value: Neo.ClientError.General.TransactionOutOfMemoryError: the transaction
// needs more memory than one may take.
#define D_NEO4J_ERROR_GENERAL_TRANSACTION_OUT_OF_MEMORY_ERROR_V            10603

// 1.14
// D_NEO4J_ERROR_GENERAL_UPGRADE_REQUIRED_V
//   value: Neo.ClientError.General.UpgradeRequired: the database has not been
// upgraded to what the request needs.
#define D_NEO4J_ERROR_GENERAL_UPGRADE_REQUIRED_V                           10604

// 1.15
// D_NEO4J_ERROR_GENERAL_WRITE_ON_READ_ONLY_ACCESS_DATABASE_V
//   value: Neo.ClientError.General.WriteOnReadOnlyAccessDatabase: a write to a
// database opened for reading alone.
#define D_NEO4J_ERROR_GENERAL_WRITE_ON_READ_ONLY_ACCESS_DATABASE_V         10605

// 1.16
// D_NEO4J_ERROR_PROCEDURE_CALL_FAILED_V
//   value: Neo.ClientError.Procedure.ProcedureCallFailed: a procedure failed.
#define D_NEO4J_ERROR_PROCEDURE_CALL_FAILED_V                              10701

// 1.17
// D_NEO4J_ERROR_PROCEDURE_NOT_FOUND_V
//   value: Neo.ClientError.Procedure.ProcedureNotFound: no procedure of that
// name.
#define D_NEO4J_ERROR_PROCEDURE_NOT_FOUND_V                                10702

// 1.18
// D_NEO4J_ERROR_PROCEDURE_REGISTRATION_FAILED_V
//   value: Neo.ClientError.Procedure.ProcedureRegistrationFailed: a procedure
// could not be registered.
#define D_NEO4J_ERROR_PROCEDURE_REGISTRATION_FAILED_V                      10703

// 1.19
// D_NEO4J_ERROR_PROCEDURE_TIMED_OUT_V
//   value: Neo.ClientError.Procedure.ProcedureTimedOut: a procedure did not end
// in its time.
#define D_NEO4J_ERROR_PROCEDURE_TIMED_OUT_V                                10704

// 1.20
// D_NEO4J_ERROR_PROCEDURE_TYPE_ERROR_V
//   value: Neo.ClientError.Procedure.TypeError: a procedure was given, or gave,
// a value of the wrong type.
#define D_NEO4J_ERROR_PROCEDURE_TYPE_ERROR_V                               10705

// 1.21
// D_NEO4J_ERROR_REQUEST_INVALID_V
//   value: Neo.ClientError.Request.Invalid: a request the server does not know,
// or that came out of turn.
#define D_NEO4J_ERROR_REQUEST_INVALID_V                                    10801

// 1.22
// D_NEO4J_ERROR_REQUEST_INVALID_FORMAT_V
//   value: Neo.ClientError.Request.InvalidFormat: a request with a field
// missing or of the wrong type.
#define D_NEO4J_ERROR_REQUEST_INVALID_FORMAT_V                             10802

// 1.23
// D_NEO4J_ERROR_REQUEST_INVALID_USAGE_V
//   value: Neo.ClientError.Request.InvalidUsage: the client did not read what
// it had asked for.
#define D_NEO4J_ERROR_REQUEST_INVALID_USAGE_V                              10803

// 1.24
// D_NEO4J_ERROR_ROUTING_DBMS_IN_PANIC_V
//   value: Neo.ClientError.Routing.DbmsInPanic: the server has stopped serving
// after a failure of its own.
#define D_NEO4J_ERROR_ROUTING_DBMS_IN_PANIC_V                              10901

// 1.25
// D_NEO4J_ERROR_ROUTING_FAILED_V
//   value: Neo.ClientError.Routing.RoutingFailed: the cluster gave no routing
// table.
#define D_NEO4J_ERROR_ROUTING_FAILED_V                                     10902

// 1.26
// D_NEO4J_ERROR_SCHEMA_CONSTRAINT_ALREADY_EXISTS_V
//   value: Neo.ClientError.Schema.ConstraintAlreadyExists: the same constraint
// is there already.
#define D_NEO4J_ERROR_SCHEMA_CONSTRAINT_ALREADY_EXISTS_V                   11001

// 1.27
// D_NEO4J_ERROR_SCHEMA_CONSTRAINT_NOT_FOUND_V
//   value: Neo.ClientError.Schema.ConstraintNotFound: no such constraint.
#define D_NEO4J_ERROR_SCHEMA_CONSTRAINT_NOT_FOUND_V                        11002

// 1.28
// D_NEO4J_ERROR_SCHEMA_CONSTRAINT_VALIDATION_FAILED_V
//   value: Neo.ClientError.Schema.ConstraintValidationFailed: a change a
// constraint refuses: a key repeated, a property missing.
#define D_NEO4J_ERROR_SCHEMA_CONSTRAINT_VALIDATION_FAILED_V                11003

// 1.29
// D_NEO4J_ERROR_SCHEMA_CONSTRAINT_VIOLATION_V
//   value: Neo.ClientError.Schema.ConstraintViolation: an index entry a
// constraint refuses.
#define D_NEO4J_ERROR_SCHEMA_CONSTRAINT_VIOLATION_V                        11004

// 1.30
// D_NEO4J_ERROR_SCHEMA_CONSTRAINT_WITH_NAME_ALREADY_EXISTS_V
//   value: Neo.ClientError.Schema.ConstraintWithNameAlreadyExists: the name is
// a constraint's already.
#define D_NEO4J_ERROR_SCHEMA_CONSTRAINT_WITH_NAME_ALREADY_EXISTS_V         11005

// 1.31
// D_NEO4J_ERROR_SCHEMA_EQUIVALENT_SCHEMA_RULE_ALREADY_EXISTS_V
//   value: Neo.ClientError.Schema.EquivalentSchemaRuleAlreadyExists: an index
// or a constraint that says the same is there already.
#define D_NEO4J_ERROR_SCHEMA_EQUIVALENT_SCHEMA_RULE_ALREADY_EXISTS_V       11006

// 1.32
// D_NEO4J_ERROR_SCHEMA_FORBIDDEN_ON_CONSTRAINT_INDEX_V
//   value: Neo.ClientError.Schema.ForbiddenOnConstraintIndex: the index is a
// constraint's: drop the constraint instead.
#define D_NEO4J_ERROR_SCHEMA_FORBIDDEN_ON_CONSTRAINT_INDEX_V               11007

// 1.33
// D_NEO4J_ERROR_SCHEMA_INDEX_ALREADY_EXISTS_V
//   value: Neo.ClientError.Schema.IndexAlreadyExists: the same index is there
// already.
#define D_NEO4J_ERROR_SCHEMA_INDEX_ALREADY_EXISTS_V                        11008

// 1.34
// D_NEO4J_ERROR_SCHEMA_INDEX_MULTIPLE_FOUND_V
//   value: Neo.ClientError.Schema.IndexMultipleFound: the description fits more
// than one index.
#define D_NEO4J_ERROR_SCHEMA_INDEX_MULTIPLE_FOUND_V                        11009

// 1.35
// D_NEO4J_ERROR_SCHEMA_INDEX_NOT_APPLICABLE_V
//   value: Neo.ClientError.Schema.IndexNotApplicable: the request lacks a
// property the index holds.
#define D_NEO4J_ERROR_SCHEMA_INDEX_NOT_APPLICABLE_V                        11010

// 1.36
// D_NEO4J_ERROR_SCHEMA_INDEX_NOT_FOUND_V
//   value: Neo.ClientError.Schema.IndexNotFound: no such index.
#define D_NEO4J_ERROR_SCHEMA_INDEX_NOT_FOUND_V                             11011

// 1.37
// D_NEO4J_ERROR_SCHEMA_INDEX_WITH_NAME_ALREADY_EXISTS_V
//   value: Neo.ClientError.Schema.IndexWithNameAlreadyExists: the name is an
// index's already.
#define D_NEO4J_ERROR_SCHEMA_INDEX_WITH_NAME_ALREADY_EXISTS_V              11012

// 1.38
// D_NEO4J_ERROR_SCHEMA_REPEATED_LABEL_IN_SCHEMA_V
//   value: Neo.ClientError.Schema.RepeatedLabelInSchema: an index or a
// constraint names a label twice.
#define D_NEO4J_ERROR_SCHEMA_REPEATED_LABEL_IN_SCHEMA_V                    11013

// 1.39
// D_NEO4J_ERROR_SCHEMA_REPEATED_PROPERTY_IN_COMPOSITE_SCHEMA_V
//   value: Neo.ClientError.Schema.RepeatedPropertyInCompositeSchema: an index
// or a constraint names a property twice.
#define D_NEO4J_ERROR_SCHEMA_REPEATED_PROPERTY_IN_COMPOSITE_SCHEMA_V       11014

// 1.40
// D_NEO4J_ERROR_SCHEMA_REPEATED_RELATIONSHIP_TYPE_IN_SCHEMA_V
//   value: Neo.ClientError.Schema.RepeatedRelationshipTypeInSchema: an index or
// a constraint names a relationship type twice.
#define D_NEO4J_ERROR_SCHEMA_REPEATED_RELATIONSHIP_TYPE_IN_SCHEMA_V        11015

// 1.41
// D_NEO4J_ERROR_SCHEMA_RULE_ENTRY_SIZE_LIMIT_ERROR_V
//   value: Neo.ClientError.Schema.SchemaRuleEntrySizeLimitError: an index or a
// constraint too large to store.
#define D_NEO4J_ERROR_SCHEMA_RULE_ENTRY_SIZE_LIMIT_ERROR_V                 11016

// 1.42
// D_NEO4J_ERROR_SCHEMA_TOKEN_LENGTH_ERROR_V
//   value: Neo.ClientError.Schema.TokenLengthError: a label, a type or a
// property key that is too long.
#define D_NEO4J_ERROR_SCHEMA_TOKEN_LENGTH_ERROR_V                          11017

// 1.43
// D_NEO4J_ERROR_SCHEMA_TOKEN_NAME_ERROR_V
//   value: Neo.ClientError.Schema.TokenNameError: a label, a type or a property
// key that is empty or not a name.
#define D_NEO4J_ERROR_SCHEMA_TOKEN_NAME_ERROR_V                            11018

// 1.44
// D_NEO4J_ERROR_SECURITY_AUTHENTICATION_RATE_LIMIT_V
//   value: Neo.ClientError.Security.AuthenticationRateLimit: too many failed
// sign-ins in a row: wait before the next.
#define D_NEO4J_ERROR_SECURITY_AUTHENTICATION_RATE_LIMIT_V                 11101

// 1.45
// D_NEO4J_ERROR_SECURITY_AUTHORIZATION_EXPIRED_V
//   value: Neo.ClientError.Security.AuthorizationExpired: what the server knew
// of the user has expired: connect again.
#define D_NEO4J_ERROR_SECURITY_AUTHORIZATION_EXPIRED_V                     11102

// 1.46
// D_NEO4J_ERROR_SECURITY_CREDENTIALS_EXPIRED_V
//   value: Neo.ClientError.Security.CredentialsExpired: the password must be
// changed before anything else.
#define D_NEO4J_ERROR_SECURITY_CREDENTIALS_EXPIRED_V                       11103

// 1.47
// D_NEO4J_ERROR_SECURITY_FORBIDDEN_V
//   value: Neo.ClientError.Security.Forbidden: the user may not do this.
#define D_NEO4J_ERROR_SECURITY_FORBIDDEN_V                                 11104

// 1.48
// D_NEO4J_ERROR_SECURITY_TOKEN_EXPIRED_V
//   value: Neo.ClientError.Security.TokenExpired: the sign-in token has
// expired.
#define D_NEO4J_ERROR_SECURITY_TOKEN_EXPIRED_V                             11105

// 1.49
// D_NEO4J_ERROR_SECURITY_UNAUTHORIZED_V
//   value: Neo.ClientError.Security.Unauthorized: the user, the password or the
// token was not accepted.
#define D_NEO4J_ERROR_SECURITY_UNAUTHORIZED_V                              11106

// 1.50
// D_NEO4J_ERROR_STATEMENT_ACCESS_MODE_V
//   value: Neo.ClientError.Statement.AccessMode: a write in a transaction
// opened for reading.
#define D_NEO4J_ERROR_STATEMENT_ACCESS_MODE_V                              11201

// 1.51
// D_NEO4J_ERROR_STATEMENT_ARGUMENT_ERROR_V
//   value: Neo.ClientError.Statement.ArgumentError: an argument the operation
// cannot take.
#define D_NEO4J_ERROR_STATEMENT_ARGUMENT_ERROR_V                           11202

// 1.52
// D_NEO4J_ERROR_STATEMENT_ARITHMETIC_ERROR_V
//   value: Neo.ClientError.Statement.ArithmeticError: a division by zero, or a
// result out of range.
#define D_NEO4J_ERROR_STATEMENT_ARITHMETIC_ERROR_V                         11203

// 1.53
// D_NEO4J_ERROR_STATEMENT_CONSTRAINT_VERIFICATION_FAILED_V
//   value: Neo.ClientError.Statement.ConstraintVerificationFailed: the data
// there now breaks the constraint to be made.
#define D_NEO4J_ERROR_STATEMENT_CONSTRAINT_VERIFICATION_FAILED_V           11204

// 1.54
// D_NEO4J_ERROR_STATEMENT_ENTITY_NOT_FOUND_V
//   value: Neo.ClientError.Statement.EntityNotFound: no such node or
// relationship.
#define D_NEO4J_ERROR_STATEMENT_ENTITY_NOT_FOUND_V                         11205

// 1.55
// D_NEO4J_ERROR_STATEMENT_EXTERNAL_RESOURCE_FAILED_V
//   value: Neo.ClientError.Statement.ExternalResourceFailed: a file or an
// address the statement reads from failed.
#define D_NEO4J_ERROR_STATEMENT_EXTERNAL_RESOURCE_FAILED_V                 11206

// 1.56
// D_NEO4J_ERROR_STATEMENT_INVALID_TARGET_DATABASE_ERROR_V
//   value: Neo.ClientError.Statement.InvalidTargetDatabaseError: the command
// cannot be run on that database.
#define D_NEO4J_ERROR_STATEMENT_INVALID_TARGET_DATABASE_ERROR_V            11207

// 1.57
// D_NEO4J_ERROR_STATEMENT_NOT_SYSTEM_DATABASE_ERROR_V
//   value: Neo.ClientError.Statement.NotSystemDatabaseError: the command is the
// system database's alone.
#define D_NEO4J_ERROR_STATEMENT_NOT_SYSTEM_DATABASE_ERROR_V                11208

// 1.58
// D_NEO4J_ERROR_STATEMENT_PARAMETER_MISSING_V
//   value: Neo.ClientError.Statement.ParameterMissing: the statement names a
// parameter it was not given.
#define D_NEO4J_ERROR_STATEMENT_PARAMETER_MISSING_V                        11209

// 1.59
// D_NEO4J_ERROR_STATEMENT_PROPERTY_NOT_FOUND_V
//   value: Neo.ClientError.Statement.PropertyNotFound: no such property.
#define D_NEO4J_ERROR_STATEMENT_PROPERTY_NOT_FOUND_V                       11210

// 1.60
// D_NEO4J_ERROR_STATEMENT_REMOTE_EXECUTION_CLIENT_ERROR_V
//   value: Neo.ClientError.Statement.RemoteExecutionClientError: another server
// refused its part of the statement.
#define D_NEO4J_ERROR_STATEMENT_REMOTE_EXECUTION_CLIENT_ERROR_V            11211

// 1.61
// D_NEO4J_ERROR_STATEMENT_RUNTIME_UNSUPPORTED_ERROR_V
//   value: Neo.ClientError.Statement.RuntimeUnsupportedError: the runtime asked
// for cannot run this statement.
#define D_NEO4J_ERROR_STATEMENT_RUNTIME_UNSUPPORTED_ERROR_V                11212

// 1.62
// D_NEO4J_ERROR_STATEMENT_SEMANTIC_ERROR_V
//   value: Neo.ClientError.Statement.SemanticError: the statement parses, but
// asks for what cannot be done.
#define D_NEO4J_ERROR_STATEMENT_SEMANTIC_ERROR_V                           11213

// 1.63
// D_NEO4J_ERROR_STATEMENT_SYNTAX_ERROR_V
//   value: Neo.ClientError.Statement.SyntaxError: the statement does not parse.
#define D_NEO4J_ERROR_STATEMENT_SYNTAX_ERROR_V                             11214

// 1.64
// D_NEO4J_ERROR_STATEMENT_TYPE_ERROR_V
//   value: Neo.ClientError.Statement.TypeError: a value of a type the operation
// cannot take.
#define D_NEO4J_ERROR_STATEMENT_TYPE_ERROR_V                               11215

// 1.65
// D_NEO4J_ERROR_STATEMENT_UNSUPPORTED_ADMINISTRATION_COMMAND_V
//   value: Neo.ClientError.Statement.UnsupportedAdministrationCommand: a
// command this edition of the server does not have.
#define D_NEO4J_ERROR_STATEMENT_UNSUPPORTED_ADMINISTRATION_COMMAND_V       11216

// 1.66
// D_NEO4J_ERROR_STATEMENT_UNSUPPORTED_OPERATION_ERROR_V
//   value: Neo.ClientError.Statement.UnsupportedOperationError: an operation
// that cannot be used here.
#define D_NEO4J_ERROR_STATEMENT_UNSUPPORTED_OPERATION_ERROR_V              11217

// 1.67
// D_NEO4J_ERROR_TRANSACTION_FORBIDDEN_DUE_TO_TRANSACTION_TYPE_V
//   value: Neo.ClientError.Transaction.ForbiddenDueToTransactionType: the
// transaction has changed the schema, or data, and may not do the other.
#define D_NEO4J_ERROR_TRANSACTION_FORBIDDEN_DUE_TO_TRANSACTION_TYPE_V      11301

// 1.68
// D_NEO4J_ERROR_TRANSACTION_INVALID_BOOKMARK_V
//   value: Neo.ClientError.Transaction.InvalidBookmark: a bookmark that is not
// one.
#define D_NEO4J_ERROR_TRANSACTION_INVALID_BOOKMARK_V                       11302

// 1.69
// D_NEO4J_ERROR_TRANSACTION_INVALID_BOOKMARK_MIXTURE_V
//   value: Neo.ClientError.Transaction.InvalidBookmarkMixture: bookmarks of
// more than one database.
#define D_NEO4J_ERROR_TRANSACTION_INVALID_BOOKMARK_MIXTURE_V               11303

// 1.70
// D_NEO4J_ERROR_TRANSACTION_LOCK_CLIENT_STOPPED_V
//   value: Neo.ClientError.Transaction.LockClientStopped: the transaction was
// ended while it waited for a lock.
#define D_NEO4J_ERROR_TRANSACTION_LOCK_CLIENT_STOPPED_V                    11304

// 1.71
// D_NEO4J_ERROR_TRANSACTION_TERMINATED_V
//   value: Neo.ClientError.Transaction.Terminated: the transaction was ended by
// a command.
#define D_NEO4J_ERROR_TRANSACTION_TERMINATED_V                             11305

// 1.72
// D_NEO4J_ERROR_TRANSACTION_ACCESSED_CONCURRENTLY_V
//   value: Neo.ClientError.Transaction.TransactionAccessedConcurrently: two
// requests at once in one transaction.
#define D_NEO4J_ERROR_TRANSACTION_ACCESSED_CONCURRENTLY_V                  11306

// 1.73
// D_NEO4J_ERROR_TRANSACTION_HOOK_FAILED_V
//   value: Neo.ClientError.Transaction.TransactionHookFailed: an extension of
// the server refused the commit.
#define D_NEO4J_ERROR_TRANSACTION_HOOK_FAILED_V                            11307

// 1.74
// D_NEO4J_ERROR_TRANSACTION_MARKED_AS_FAILED_V
//   value: Neo.ClientError.Transaction.TransactionMarkedAsFailed: the
// transaction has failed, and can only be rolled back.
#define D_NEO4J_ERROR_TRANSACTION_MARKED_AS_FAILED_V                       11308

// 1.75
// D_NEO4J_ERROR_TRANSACTION_NOT_FOUND_V
//   value: Neo.ClientError.Transaction.TransactionNotFound: no such
// transaction.
#define D_NEO4J_ERROR_TRANSACTION_NOT_FOUND_V                              11309

// 1.76
// D_NEO4J_ERROR_TRANSACTION_TIMED_OUT_V
//   value: Neo.ClientError.Transaction.TransactionTimedOut: the transaction
// took longer than the server lets one.
#define D_NEO4J_ERROR_TRANSACTION_TIMED_OUT_V                              11310

// 1.77
// D_NEO4J_ERROR_TRANSACTION_TIMED_OUT_CLIENT_CONFIGURATION_V
//   value: Neo.ClientError.Transaction.TransactionTimedOutClientConfiguration:
// the transaction took longer than it was given when it began.
#define D_NEO4J_ERROR_TRANSACTION_TIMED_OUT_CLIENT_CONFIGURATION_V         11311

// 1.78
// D_NEO4J_ERROR_TRANSACTION_VALIDATION_FAILED_V
//   value: Neo.ClientError.Transaction.TransactionValidationFailed: the changes
// did not pass the server's checks at the commit.
#define D_NEO4J_ERROR_TRANSACTION_VALIDATION_FAILED_V                      11312

// 1.79
// D_NEO4J_ERROR_TRANSIENT_OTHER_V
//   value: Neo.TransientError.*: any other failure that may pass: a code this
// list does not have.
#define D_NEO4J_ERROR_TRANSIENT_OTHER_V                                    20000

// 1.80
// D_NEO4J_ERROR_CHANGE_DATA_CAPTURE_FUTURE_IDENTIFIER_V
//   value: Neo.TransientError.ChangeDataCapture.FutureIdentifier: a change
// identifier this server has not come to yet.
#define D_NEO4J_ERROR_CHANGE_DATA_CAPTURE_FUTURE_IDENTIFIER_V              20101

// 1.81
// D_NEO4J_ERROR_CLUSTER_REPLICATION_FAILURE_V
//   value: Neo.TransientError.Cluster.ReplicationFailure: the cluster did not
// agree on the change.
#define D_NEO4J_ERROR_CLUSTER_REPLICATION_FAILURE_V                        20201

// 1.82
// D_NEO4J_ERROR_GENERAL_DATABASE_UNAVAILABLE_V
//   value: Neo.TransientError.General.DatabaseUnavailable: the database is not
// up, or not up yet.
#define D_NEO4J_ERROR_GENERAL_DATABASE_UNAVAILABLE_V                       20601

// 1.83
// D_NEO4J_ERROR_GENERAL_ENTITY_ID_NOT_FOUND_V
//   value: Neo.TransientError.General.EntityIdNotFound: no node or relationship
// of that identity, for now.
#define D_NEO4J_ERROR_GENERAL_ENTITY_ID_NOT_FOUND_V                        20602

// 1.84
// D_NEO4J_ERROR_GENERAL_MEMORY_POOL_OUT_OF_MEMORY_ERROR_V
//   value: Neo.TransientError.General.MemoryPoolOutOfMemoryError: the server's
// transactions have taken the memory they may.
#define D_NEO4J_ERROR_GENERAL_MEMORY_POOL_OUT_OF_MEMORY_ERROR_V            20603

// 1.85
// D_NEO4J_ERROR_GENERAL_OUT_OF_MEMORY_ERROR_V
//   value: Neo.TransientError.General.OutOfMemoryError: the server is short of
// memory.
#define D_NEO4J_ERROR_GENERAL_OUT_OF_MEMORY_ERROR_V                        20604

// 1.86
// D_NEO4J_ERROR_GENERAL_REMOTE_FAILURE_V
//   value: Neo.TransientError.General.RemoteFailure: another server failed for
// now.
#define D_NEO4J_ERROR_GENERAL_REMOTE_FAILURE_V                             20605

// 1.87
// D_NEO4J_ERROR_GENERAL_STACK_OVER_FLOW_ERROR_V
//   value: Neo.TransientError.General.StackOverFlowError: the statement went
// deeper than the server's stack.
#define D_NEO4J_ERROR_GENERAL_STACK_OVER_FLOW_ERROR_V                      20606

// 1.88
// D_NEO4J_ERROR_GENERAL_TRANSACTION_MEMORY_LIMIT_V
//   value: Neo.TransientError.General.TransactionMemoryLimit: the transactions
// have taken the memory they may outside the heap.
#define D_NEO4J_ERROR_GENERAL_TRANSACTION_MEMORY_LIMIT_V                   20607

// 1.89
// D_NEO4J_ERROR_REQUEST_NO_THREADS_AVAILABLE_V
//   value: Neo.TransientError.Request.NoThreadsAvailable: every thread of the
// server is taken.
#define D_NEO4J_ERROR_REQUEST_NO_THREADS_AVAILABLE_V                       20801

// 1.90
// D_NEO4J_ERROR_REQUEST_RESOURCE_EXHAUSTION_V
//   value: Neo.TransientError.Request.ResourceExhaustion: the server has run
// out of something it needs.
#define D_NEO4J_ERROR_REQUEST_RESOURCE_EXHAUSTION_V                        20802

// 1.91
// D_NEO4J_ERROR_SECURITY_AUTH_PROVIDER_FAILED_V
//   value: Neo.TransientError.Security.AuthProviderFailed: the server that
// checks sign-ins failed.
#define D_NEO4J_ERROR_SECURITY_AUTH_PROVIDER_FAILED_V                      21101

// 1.92
// D_NEO4J_ERROR_SECURITY_AUTH_PROVIDER_TIMEOUT_V
//   value: Neo.TransientError.Security.AuthProviderTimeout: the server that
// checks sign-ins did not answer in time.
#define D_NEO4J_ERROR_SECURITY_AUTH_PROVIDER_TIMEOUT_V                     21102

// 1.93
// D_NEO4J_ERROR_SECURITY_MODIFIED_CONCURRENTLY_V
//   value: Neo.TransientError.Security.ModifiedConcurrently: the user was
// changed at the same time.
#define D_NEO4J_ERROR_SECURITY_MODIFIED_CONCURRENTLY_V                     21103

// 1.94
// D_NEO4J_ERROR_STATEMENT_EXECUTION_TIMEOUT_V
//   value: Neo.TransientError.Statement.ExecutionTimeout: the statement did not
// end in its time.
#define D_NEO4J_ERROR_STATEMENT_EXECUTION_TIMEOUT_V                        21201

// 1.95
// D_NEO4J_ERROR_STATEMENT_REMOTE_EXECUTION_TRANSIENT_ERROR_V
//   value: Neo.TransientError.Statement.RemoteExecutionTransientError: another
// server failed for now in its part of the statement.
#define D_NEO4J_ERROR_STATEMENT_REMOTE_EXECUTION_TRANSIENT_ERROR_V         21202

// 1.96
// D_NEO4J_ERROR_TRANSACTION_BOOKMARK_TIMEOUT_V
//   value: Neo.TransientError.Transaction.BookmarkTimeout: the server has not
// come to the bookmark in time.
#define D_NEO4J_ERROR_TRANSACTION_BOOKMARK_TIMEOUT_V                       21301

// 1.97
// D_NEO4J_ERROR_TRANSACTION_CONSTRAINTS_CHANGED_V
//   value: Neo.TransientError.Transaction.ConstraintsChanged: the constraints
// changed while the transaction ran.
#define D_NEO4J_ERROR_TRANSACTION_CONSTRAINTS_CHANGED_V                    21302

// 1.98
// D_NEO4J_ERROR_TRANSACTION_DEADLOCK_DETECTED_V
//   value: Neo.TransientError.Transaction.DeadlockDetected: two transactions
// wait for each other, and this one was ended.
#define D_NEO4J_ERROR_TRANSACTION_DEADLOCK_DETECTED_V                      21303

// 1.99
// D_NEO4J_ERROR_TRANSACTION_INTERRUPTED_V
//   value: Neo.TransientError.Transaction.Interrupted: the transaction was
// interrupted while it waited.
#define D_NEO4J_ERROR_TRANSACTION_INTERRUPTED_V                            21304

// 1.100
// D_NEO4J_ERROR_TRANSACTION_LEADER_SWITCH_V
//   value: Neo.TransientError.Transaction.LeaderSwitch: the cluster changed its
// leader.
#define D_NEO4J_ERROR_TRANSACTION_LEADER_SWITCH_V                          21305

// 1.101
// D_NEO4J_ERROR_TRANSACTION_LEASE_EXPIRED_V
//   value: Neo.TransientError.Transaction.LeaseExpired: the transaction
// outlived the server's right to write.
#define D_NEO4J_ERROR_TRANSACTION_LEASE_EXPIRED_V                          21306

// 1.102
// D_NEO4J_ERROR_TRANSACTION_LOCK_ACQUISITION_TIMEOUT_V
//   value: Neo.TransientError.Transaction.LockAcquisitionTimeout: a lock did
// not come free in time.
#define D_NEO4J_ERROR_TRANSACTION_LOCK_ACQUISITION_TIMEOUT_V               21307

// 1.103
// D_NEO4J_ERROR_TRANSACTION_MAXIMUM_TRANSACTION_LIMIT_REACHED_V
//   value: Neo.TransientError.Transaction.MaximumTransactionLimitReached: as
// many transactions run as may.
#define D_NEO4J_ERROR_TRANSACTION_MAXIMUM_TRANSACTION_LIMIT_REACHED_V      21308

// 1.104
// D_NEO4J_ERROR_TRANSACTION_OUTDATED_V
//   value: Neo.TransientError.Transaction.Outdated: the transaction read what
// another has changed since.
#define D_NEO4J_ERROR_TRANSACTION_OUTDATED_V                               21309

// 1.105
// D_NEO4J_ERROR_TRANSACTION_QUERY_EXECUTION_FAILED_ON_TRANSACTION_V
//   value: Neo.TransientError.Transaction.QueryExecutionFailedOnTransaction: a
// query failed, and the transaction with it.
#define D_NEO4J_ERROR_TRANSACTION_QUERY_EXECUTION_FAILED_ON_TRANSACTION_V  21310

// 1.106
// D_NEO4J_ERROR_DATABASE_OTHER_V
//   value: Neo.DatabaseError.*: any other failure of the server: a code this
// list does not have.
#define D_NEO4J_ERROR_DATABASE_OTHER_V                                     30000

// 1.107
// D_NEO4J_ERROR_CHANGE_DATA_CAPTURE_DISABLED_V
//   value: Neo.DatabaseError.ChangeDataCapture.Disabled: the database does not
// keep its changes.
#define D_NEO4J_ERROR_CHANGE_DATA_CAPTURE_DISABLED_V                       30101

// 1.108
// D_NEO4J_ERROR_CHANGE_DATA_CAPTURE_SCAN_FAILURE_V
//   value: Neo.DatabaseError.ChangeDataCapture.ScanFailure: the database's
// changes could not be read.
#define D_NEO4J_ERROR_CHANGE_DATA_CAPTURE_SCAN_FAILURE_V                   30102

// 1.109
// D_NEO4J_ERROR_DATABASE_LIMIT_REACHED_V
//   value: Neo.DatabaseError.Database.DatabaseLimitReached: the server holds as
// many databases as it may.
#define D_NEO4J_ERROR_DATABASE_LIMIT_REACHED_V                             30401

// 1.110
// D_NEO4J_ERROR_DATABASE_UNABLE_TO_START_DATABASE_V
//   value: Neo.DatabaseError.Database.UnableToStartDatabase: the database could
// not be started.
#define D_NEO4J_ERROR_DATABASE_UNABLE_TO_START_DATABASE_V                  30402

// 1.111
// D_NEO4J_ERROR_DATABASE_UNKNOWN_V
//   value: Neo.DatabaseError.Database.Unknown: a database could not be managed.
#define D_NEO4J_ERROR_DATABASE_UNKNOWN_V                                   30403

// 1.112
// D_NEO4J_ERROR_FABRIC_REMOTE_EXECUTION_FAILED_V
//   value: Neo.DatabaseError.Fabric.RemoteExecutionFailed: another server
// failed in its part of the query.
#define D_NEO4J_ERROR_FABRIC_REMOTE_EXECUTION_FAILED_V                     30501

// 1.113
// D_NEO4J_ERROR_GENERAL_INDEX_CORRUPTION_DETECTED_V
//   value: Neo.DatabaseError.General.IndexCorruptionDetected: an index has
// failed, and must be dropped and made again.
#define D_NEO4J_ERROR_GENERAL_INDEX_CORRUPTION_DETECTED_V                  30601

// 1.114
// D_NEO4J_ERROR_GENERAL_SCHEMA_CORRUPTION_DETECTED_V
//   value: Neo.DatabaseError.General.SchemaCorruptionDetected: an index or a
// constraint is stored wrongly.
#define D_NEO4J_ERROR_GENERAL_SCHEMA_CORRUPTION_DETECTED_V                 30602

// 1.115
// D_NEO4J_ERROR_GENERAL_STORAGE_DAMAGE_DETECTED_V
//   value: Neo.DatabaseError.General.StorageDamageDetected: files of the
// database are missing.
#define D_NEO4J_ERROR_GENERAL_STORAGE_DAMAGE_DETECTED_V                    30603

// 1.116
// D_NEO4J_ERROR_GENERAL_UNKNOWN_ERROR_V
//   value: Neo.DatabaseError.General.UnknownError: the server failed in itself.
#define D_NEO4J_ERROR_GENERAL_UNKNOWN_ERROR_V                              30604

// 1.117
// D_NEO4J_ERROR_SCHEMA_CONSTRAINT_CREATION_FAILED_V
//   value: Neo.DatabaseError.Schema.ConstraintCreationFailed: the constraint
// could not be made.
#define D_NEO4J_ERROR_SCHEMA_CONSTRAINT_CREATION_FAILED_V                  31001

// 1.118
// D_NEO4J_ERROR_SCHEMA_CONSTRAINT_DROP_FAILED_V
//   value: Neo.DatabaseError.Schema.ConstraintDropFailed: the constraint could
// not be dropped.
#define D_NEO4J_ERROR_SCHEMA_CONSTRAINT_DROP_FAILED_V                      31002

// 1.119
// D_NEO4J_ERROR_SCHEMA_INDEX_CREATION_FAILED_V
//   value: Neo.DatabaseError.Schema.IndexCreationFailed: the index could not be
// made.
#define D_NEO4J_ERROR_SCHEMA_INDEX_CREATION_FAILED_V                       31003

// 1.120
// D_NEO4J_ERROR_SCHEMA_INDEX_DROP_FAILED_V
//   value: Neo.DatabaseError.Schema.IndexDropFailed: the index could not be
// dropped.
#define D_NEO4J_ERROR_SCHEMA_INDEX_DROP_FAILED_V                           31004

// 1.121
// D_NEO4J_ERROR_SCHEMA_LABEL_ACCESS_FAILED_V
//   value: Neo.DatabaseError.Schema.LabelAccessFailed: a label could not be
// read.
#define D_NEO4J_ERROR_SCHEMA_LABEL_ACCESS_FAILED_V                         31005

// 1.122
// D_NEO4J_ERROR_SCHEMA_PROPERTY_KEY_ACCESS_FAILED_V
//   value: Neo.DatabaseError.Schema.PropertyKeyAccessFailed: a property key
// could not be read.
#define D_NEO4J_ERROR_SCHEMA_PROPERTY_KEY_ACCESS_FAILED_V                  31006

// 1.123
// D_NEO4J_ERROR_SCHEMA_RELATIONSHIP_TYPE_ACCESS_FAILED_V
//   value: Neo.DatabaseError.Schema.RelationshipTypeAccessFailed: a
// relationship type could not be read.
#define D_NEO4J_ERROR_SCHEMA_RELATIONSHIP_TYPE_ACCESS_FAILED_V             31007

// 1.124
// D_NEO4J_ERROR_SCHEMA_RULE_ACCESS_FAILED_V
//   value: Neo.DatabaseError.Schema.SchemaRuleAccessFailed: an index or a
// constraint could not be read.
#define D_NEO4J_ERROR_SCHEMA_RULE_ACCESS_FAILED_V                          31008

// 1.125
// D_NEO4J_ERROR_SCHEMA_RULE_DUPLICATE_FOUND_V
//   value: Neo.DatabaseError.Schema.SchemaRuleDuplicateFound: an index or a
// constraint is stored more than once.
#define D_NEO4J_ERROR_SCHEMA_RULE_DUPLICATE_FOUND_V                        31009

// 1.126
// D_NEO4J_ERROR_SCHEMA_TOKEN_LIMIT_REACHED_V
//   value: Neo.DatabaseError.Schema.TokenLimitReached: no more labels, types or
// property keys can be made.
#define D_NEO4J_ERROR_SCHEMA_TOKEN_LIMIT_REACHED_V                         31010

// 1.127
// D_NEO4J_ERROR_STATEMENT_EXECUTION_FAILED_V
//   value: Neo.DatabaseError.Statement.ExecutionFailed: the server could not
// run the statement.
#define D_NEO4J_ERROR_STATEMENT_EXECUTION_FAILED_V                         31201

// 1.128
// D_NEO4J_ERROR_STATEMENT_REMOTE_EXECUTION_FAILED_V
//   value: Neo.DatabaseError.Statement.RemoteExecutionFailed: another server
// failed in its part of the statement.
#define D_NEO4J_ERROR_STATEMENT_REMOTE_EXECUTION_FAILED_V                  31202

// 1.129
// D_NEO4J_ERROR_TRANSACTION_LINKED_TRANSACTION_ERROR_V
//   value: Neo.DatabaseError.Transaction.LinkedTransactionError: another
// transaction of the same query failed.
#define D_NEO4J_ERROR_TRANSACTION_LINKED_TRANSACTION_ERROR_V               31301

// 1.130
// D_NEO4J_ERROR_TRANSACTION_COMMIT_FAILED_V
//   value: Neo.DatabaseError.Transaction.TransactionCommitFailed: the
// transaction could not be committed.
#define D_NEO4J_ERROR_TRANSACTION_COMMIT_FAILED_V                          31302

// 1.131
// D_NEO4J_ERROR_TRANSACTION_LOG_ERROR_V
//   value: Neo.DatabaseError.Transaction.TransactionLogError: the transaction
// could not be written to the log.
#define D_NEO4J_ERROR_TRANSACTION_LOG_ERROR_V                              31303

// 1.132
// D_NEO4J_ERROR_TRANSACTION_ROLLBACK_FAILED_V
//   value: Neo.DatabaseError.Transaction.TransactionRollbackFailed: the
// transaction could not be rolled back.
#define D_NEO4J_ERROR_TRANSACTION_ROLLBACK_FAILED_V                        31304

// 1.133
// D_NEO4J_ERROR_TRANSACTION_START_FAILED_V
//   value: Neo.DatabaseError.Transaction.TransactionStartFailed: the
// transaction could not be begun.
#define D_NEO4J_ERROR_TRANSACTION_START_FAILED_V                           31305

// 1.134
// D_NEO4J_ERROR_TRANSACTION_TERMINATION_FAILED_V
//   value: Neo.DatabaseError.Transaction.TransactionTerminationFailed: the
// transaction could not be ended.
#define D_NEO4J_ERROR_TRANSACTION_TERMINATION_FAILED_V                     31306


//==============================================================================
// 2.  dj_neo4j_layer_error
//==============================================================================
// dj_neo4j_layer_error's values (neo4j_common.h, 2.1.2): what went wrong on
// this side of the connection, or in it, from 40000 up.

// 2.1
// D_NEO4J_LAYER_NO_MEMORY_V
//   value: the layer could not allocate what it needs.
#define D_NEO4J_LAYER_NO_MEMORY_V  40001

// 2.2
// D_NEO4J_LAYER_PROTOCOL_V
//   value: the server sent what Bolt does not allow, or the layer cannot read;
// the connection is closed.
#define D_NEO4J_LAYER_PROTOCOL_V   40002

// 2.3
// D_NEO4J_LAYER_VERSION_V
//   value: the server speaks no version of Bolt that the layer does.
#define D_NEO4J_LAYER_VERSION_V    40003

// 2.4
// D_NEO4J_LAYER_TOO_LARGE_V
//   value: a message, or a value's text, longer than the layer's limit,
// D_CFG_NEO4J_MESSAGE_MAX; or a text or a list longer than Bolt can carry.
#define D_NEO4J_LAYER_TOO_LARGE_V  40004

// 2.5
// D_NEO4J_LAYER_TOO_DEEP_V
//   value: values nested deeper than the layer's limit, D_CFG_NEO4J_DEPTH_MAX.
#define D_NEO4J_LAYER_TOO_DEEP_V   40005

// 2.6
// D_NEO4J_LAYER_CLOSED_V
//   value: the connection has been lost, or closed: the handle can only be
// closed too.
#define D_NEO4J_LAYER_CLOSED_V     40006

// 2.7
// D_NEO4J_LAYER_NO_ROUTE_V
//   value: the cluster's routing table names no server that can be reached for
// what the connection is to do.
#define D_NEO4J_LAYER_NO_ROUTE_V   40007

// 2.8
// D_NEO4J_LAYER_NET_V
//   value: net's failures from here: this, and the dj_net_error (net_common.h).
#define D_NEO4J_LAYER_NET_V        41000

// 2.9
// D_NEO4J_LAYER_TLS_V
//   value: TLS's failures from here: this, and the dj_tls_error (tls.h).
#define D_NEO4J_LAYER_TLS_V        42000


#endif  // DJINTERP_C_DB_NEO4J_COMMON_CODES_H
