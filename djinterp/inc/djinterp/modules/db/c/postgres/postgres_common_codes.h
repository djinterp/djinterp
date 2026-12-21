/*******************************************************************************
* djinterp [db]                                          postgres_common_codes.h
*
* The values of postgres_common.h's enums, as #defines: dj_postgres_sqlstate.
* Each value is defined and commented here and nowhere else: postgres_common.h's
* enums take their values from these names. This file includes nothing and
* defines nothing but these names, each ending in _V, so a program can take
* every value without the module, and any value works in #if.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/db/c/postgres/postgres_common_codes.h"
*     if (value == D_POSTGRES_SQLSTATE_CONNECTION_EXCEPTION_V)
*         ...
*   or include postgres_common.h, which includes this file.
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
* path:      /inc/djinterp/modules/db/c/postgres/postgres_common_codes.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.13
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  dj_postgres_sqlstate
    --------------------
    1.  D_POSTGRES_SQLSTATE_CONNECTION_EXCEPTION_V
    2.  D_POSTGRES_SQLSTATE_CANNOT_CONNECT_V
    3.  D_POSTGRES_SQLSTATE_CONNECTION_FAILURE_V
    4.  D_POSTGRES_SQLSTATE_PROTOCOL_VIOLATION_V
    5.  D_POSTGRES_SQLSTATE_FEATURE_NOT_SUPPORTED_V
    6.  D_POSTGRES_SQLSTATE_INVALID_PARAMETER_VALUE_V
    7.  D_POSTGRES_SQLSTATE_INVALID_TEXT_REPRESENTATION_V
    8.  D_POSTGRES_SQLSTATE_UNIQUE_VIOLATION_V
    9.  D_POSTGRES_SQLSTATE_ACTIVE_SQL_TRANSACTION_V
    10. D_POSTGRES_SQLSTATE_NO_ACTIVE_SQL_TRANSACTION_V
    11. D_POSTGRES_SQLSTATE_IN_FAILED_SQL_TRANSACTION_V
    12. D_POSTGRES_SQLSTATE_DEPENDENT_OBJECTS_STILL_EXIST_V
    13. D_POSTGRES_SQLSTATE_INVALID_SAVEPOINT_SPECIFICATION_V
    14. D_POSTGRES_SQLSTATE_INVALID_CATALOG_NAME_V
    15. D_POSTGRES_SQLSTATE_INVALID_SCHEMA_NAME_V
    16. D_POSTGRES_SQLSTATE_SERIALIZATION_FAILURE_V
    17. D_POSTGRES_SQLSTATE_DEADLOCK_DETECTED_V
    18. D_POSTGRES_SQLSTATE_INSUFFICIENT_PRIVILEGE_V
    19. D_POSTGRES_SQLSTATE_SYNTAX_ERROR_V
    20. D_POSTGRES_SQLSTATE_DUPLICATE_COLUMN_V
    21. D_POSTGRES_SQLSTATE_UNDEFINED_COLUMN_V
    22. D_POSTGRES_SQLSTATE_UNDEFINED_OBJECT_V
    23. D_POSTGRES_SQLSTATE_DUPLICATE_OBJECT_V
    24. D_POSTGRES_SQLSTATE_UNDEFINED_FUNCTION_V
    25. D_POSTGRES_SQLSTATE_UNDEFINED_TABLE_V
    26. D_POSTGRES_SQLSTATE_UNDEFINED_PARAMETER_V
    27. D_POSTGRES_SQLSTATE_DUPLICATE_DATABASE_V
    28. D_POSTGRES_SQLSTATE_DUPLICATE_PREPARED_STATEMENT_V
    29. D_POSTGRES_SQLSTATE_DUPLICATE_SCHEMA_V
    30. D_POSTGRES_SQLSTATE_DUPLICATE_TABLE_V
    31. D_POSTGRES_SQLSTATE_OUT_OF_MEMORY_V
    32. D_POSTGRES_SQLSTATE_OBJECT_IN_USE_V
    33. D_POSTGRES_SQLSTATE_LOCK_NOT_AVAILABLE_V
    34. D_POSTGRES_SQLSTATE_QUERY_CANCELED_V
    35. D_POSTGRES_SQLSTATE_IO_ERROR_V
    36. D_POSTGRES_SQLSTATE_INTERNAL_ERROR_V
*/

#ifndef DJINTERP_C_DB_POSTGRES_COMMON_CODES_H
#define DJINTERP_C_DB_POSTGRES_COMMON_CODES_H 1


//==============================================================================
// 1.  dj_postgres_sqlstate
//==============================================================================
// dj_postgres_sqlstate's values (postgres_common.h, 3.2.1). SQLSTATEs, packed
// as D_POSTGRES_SQLSTATE and the server's errcodes.h (MAKE_SQLSTATE) pack them:
// six bits a character, the first lowest. Each is named as the PostgreSQL
// manual's appendix A names its condition; its comment gives the five
// characters.

// 1.1
// D_POSTGRES_SQLSTATE_CONNECTION_EXCEPTION_V
//   value: 08000, connection_exception: a connection that cannot run a
// statement.
#define D_POSTGRES_SQLSTATE_CONNECTION_EXCEPTION_V             0x00000200

// 1.2
// D_POSTGRES_SQLSTATE_CANNOT_CONNECT_V
//   value: 08001, sqlclient_unable_to_establish_sqlconnection: no connection
// could be made.
#define D_POSTGRES_SQLSTATE_CANNOT_CONNECT_V                   0x01000200

// 1.3
// D_POSTGRES_SQLSTATE_CONNECTION_FAILURE_V
//   value: 08006, connection_failure: the connection was lost.
#define D_POSTGRES_SQLSTATE_CONNECTION_FAILURE_V               0x06000200

// 1.4
// D_POSTGRES_SQLSTATE_PROTOCOL_VIOLATION_V
//   value: 08P01, protocol_violation: values for a statement's parameters that
// it does not have.
#define D_POSTGRES_SQLSTATE_PROTOCOL_VIOLATION_V               0x01020200

// 1.5
// D_POSTGRES_SQLSTATE_FEATURE_NOT_SUPPORTED_V
//   value: 0A000, feature_not_supported.
#define D_POSTGRES_SQLSTATE_FEATURE_NOT_SUPPORTED_V            0x00000440

// 1.6
// D_POSTGRES_SQLSTATE_INVALID_PARAMETER_VALUE_V
//   value: 22023, invalid_parameter_value.
#define D_POSTGRES_SQLSTATE_INVALID_PARAMETER_VALUE_V          0x03080082

// 1.7
// D_POSTGRES_SQLSTATE_INVALID_TEXT_REPRESENTATION_V
//   value: 22P02, invalid_text_representation: text a type cannot read.
#define D_POSTGRES_SQLSTATE_INVALID_TEXT_REPRESENTATION_V      0x02020082

// 1.8
// D_POSTGRES_SQLSTATE_UNIQUE_VIOLATION_V
//   value: 23505, unique_violation.
#define D_POSTGRES_SQLSTATE_UNIQUE_VIOLATION_V                 0x050050C2

// 1.9
// D_POSTGRES_SQLSTATE_ACTIVE_SQL_TRANSACTION_V
//   value: 25001, active_sql_transaction: only outside a transaction.
#define D_POSTGRES_SQLSTATE_ACTIVE_SQL_TRANSACTION_V           0x01000142

// 1.10
// D_POSTGRES_SQLSTATE_NO_ACTIVE_SQL_TRANSACTION_V
//   value: 25P01, no_active_sql_transaction: only inside one.
#define D_POSTGRES_SQLSTATE_NO_ACTIVE_SQL_TRANSACTION_V        0x01020142

// 1.11
// D_POSTGRES_SQLSTATE_IN_FAILED_SQL_TRANSACTION_V
//   value: 25P02, in_failed_sql_transaction: the transaction failed.
#define D_POSTGRES_SQLSTATE_IN_FAILED_SQL_TRANSACTION_V        0x02020142

// 1.12
// D_POSTGRES_SQLSTATE_DEPENDENT_OBJECTS_STILL_EXIST_V
//   value: 2BP01, dependent_objects_still_exist.
#define D_POSTGRES_SQLSTATE_DEPENDENT_OBJECTS_STILL_EXIST_V    0x01020482

// 1.13
// D_POSTGRES_SQLSTATE_INVALID_SAVEPOINT_SPECIFICATION_V
//   value: 3B001, invalid_savepoint_specification.
#define D_POSTGRES_SQLSTATE_INVALID_SAVEPOINT_SPECIFICATION_V  0x01000483

// 1.14
// D_POSTGRES_SQLSTATE_INVALID_CATALOG_NAME_V
//   value: 3D000, invalid_catalog_name: no such database.
#define D_POSTGRES_SQLSTATE_INVALID_CATALOG_NAME_V             0x00000503

// 1.15
// D_POSTGRES_SQLSTATE_INVALID_SCHEMA_NAME_V
//   value: 3F000, invalid_schema_name: no such schema, or no current one.
#define D_POSTGRES_SQLSTATE_INVALID_SCHEMA_NAME_V              0x00000583

// 1.16
// D_POSTGRES_SQLSTATE_SERIALIZATION_FAILURE_V
//   value: 40001, serialization_failure.
#define D_POSTGRES_SQLSTATE_SERIALIZATION_FAILURE_V            0x01000004

// 1.17
// D_POSTGRES_SQLSTATE_DEADLOCK_DETECTED_V
//   value: 40P01, deadlock_detected.
#define D_POSTGRES_SQLSTATE_DEADLOCK_DETECTED_V                0x01020004

// 1.18
// D_POSTGRES_SQLSTATE_INSUFFICIENT_PRIVILEGE_V
//   value: 42501, insufficient_privilege.
#define D_POSTGRES_SQLSTATE_INSUFFICIENT_PRIVILEGE_V           0x01005084

// 1.19
// D_POSTGRES_SQLSTATE_SYNTAX_ERROR_V
//   value: 42601, syntax_error.
#define D_POSTGRES_SQLSTATE_SYNTAX_ERROR_V                     0x01006084

// 1.20
// D_POSTGRES_SQLSTATE_DUPLICATE_COLUMN_V
//   value: 42701, duplicate_column.
#define D_POSTGRES_SQLSTATE_DUPLICATE_COLUMN_V                 0x01007084

// 1.21
// D_POSTGRES_SQLSTATE_UNDEFINED_COLUMN_V
//   value: 42703, undefined_column.
#define D_POSTGRES_SQLSTATE_UNDEFINED_COLUMN_V                 0x03007084

// 1.22
// D_POSTGRES_SQLSTATE_UNDEFINED_OBJECT_V
//   value: 42704, undefined_object: no such index, trigger, extension or
// parameter.
#define D_POSTGRES_SQLSTATE_UNDEFINED_OBJECT_V                 0x04007084

// 1.23
// D_POSTGRES_SQLSTATE_DUPLICATE_OBJECT_V
//   value: 42710, duplicate_object: a trigger or extension of that name.
#define D_POSTGRES_SQLSTATE_DUPLICATE_OBJECT_V                 0x00047084

// 1.24
// D_POSTGRES_SQLSTATE_UNDEFINED_FUNCTION_V
//   value: 42883, undefined_function.
#define D_POSTGRES_SQLSTATE_UNDEFINED_FUNCTION_V               0x03208084

// 1.25
// D_POSTGRES_SQLSTATE_UNDEFINED_TABLE_V
//   value: 42P01, undefined_table: no such table, view or sequence.
#define D_POSTGRES_SQLSTATE_UNDEFINED_TABLE_V                  0x01020084

// 1.26
// D_POSTGRES_SQLSTATE_UNDEFINED_PARAMETER_V
//   value: 42P02, undefined_parameter: no parameter of that number.
#define D_POSTGRES_SQLSTATE_UNDEFINED_PARAMETER_V              0x02020084

// 1.27
// D_POSTGRES_SQLSTATE_DUPLICATE_DATABASE_V
//   value: 42P04, duplicate_database.
#define D_POSTGRES_SQLSTATE_DUPLICATE_DATABASE_V               0x04020084

// 1.28
// D_POSTGRES_SQLSTATE_DUPLICATE_PREPARED_STATEMENT_V
//   value: 42P05, duplicate_prepared_statement.
#define D_POSTGRES_SQLSTATE_DUPLICATE_PREPARED_STATEMENT_V     0x05020084

// 1.29
// D_POSTGRES_SQLSTATE_DUPLICATE_SCHEMA_V
//   value: 42P06, duplicate_schema.
#define D_POSTGRES_SQLSTATE_DUPLICATE_SCHEMA_V                 0x06020084

// 1.30
// D_POSTGRES_SQLSTATE_DUPLICATE_TABLE_V
//   value: 42P07, duplicate_table: a relation - table, view, index, sequence -
// of that name.
#define D_POSTGRES_SQLSTATE_DUPLICATE_TABLE_V                  0x07020084

// 1.31
// D_POSTGRES_SQLSTATE_OUT_OF_MEMORY_V
//   value: 53200, out_of_memory.
#define D_POSTGRES_SQLSTATE_OUT_OF_MEMORY_V                    0x000020C5

// 1.32
// D_POSTGRES_SQLSTATE_OBJECT_IN_USE_V
//   value: 55006, object_in_use.
#define D_POSTGRES_SQLSTATE_OBJECT_IN_USE_V                    0x06000145

// 1.33
// D_POSTGRES_SQLSTATE_LOCK_NOT_AVAILABLE_V
//   value: 55P03, lock_not_available.
#define D_POSTGRES_SQLSTATE_LOCK_NOT_AVAILABLE_V               0x03020145

// 1.34
// D_POSTGRES_SQLSTATE_QUERY_CANCELED_V
//   value: 57014, query_canceled.
#define D_POSTGRES_SQLSTATE_QUERY_CANCELED_V                   0x040401C5

// 1.35
// D_POSTGRES_SQLSTATE_IO_ERROR_V
//   value: 58030, io_error: a file that could not be read or written.
#define D_POSTGRES_SQLSTATE_IO_ERROR_V                         0x000C0205

// 1.36
// D_POSTGRES_SQLSTATE_INTERNAL_ERROR_V
//   value: XX000, internal_error.
#define D_POSTGRES_SQLSTATE_INTERNAL_ERROR_V                   0x00000A28


#endif  // DJINTERP_C_DB_POSTGRES_COMMON_CODES_H
