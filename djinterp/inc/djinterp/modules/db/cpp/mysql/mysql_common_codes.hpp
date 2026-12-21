/*******************************************************************************
* djinterp [db]                                           mysql_common_codes.hpp
*
* The values of mysql_common.hpp's enums, as #defines: DMysqlClientFlag. Each
* value is defined and commented here and nowhere else: mysql_common.hpp's enums
* take their values from these names. This file includes nothing and defines
* nothing but these names, each ending in _V, so a program can take every value
* without the module, and any value works in #if.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/db/cpp/mysql/mysql_common_codes.hpp"
*     if (value == D_MYSQL_CLIENT_FLAG_NONE_V)
*         ...
*   or include mysql_common.hpp, which includes this file.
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
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/modules/db/cpp/mysql/mysql_common_codes.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.13
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DMysqlClientFlag
    -----------------
    1.  D_MYSQL_CLIENT_FLAG_NONE_V
    2.  D_MYSQL_CLIENT_FLAG_LONG_PASSWORD_V
    3.  D_MYSQL_CLIENT_FLAG_FOUND_ROWS_V
    4.  D_MYSQL_CLIENT_FLAG_LONG_FLAG_V
    5.  D_MYSQL_CLIENT_FLAG_CONNECT_WITH_DB_V
    6.  D_MYSQL_CLIENT_FLAG_NO_SCHEMA_V
    7.  D_MYSQL_CLIENT_FLAG_COMPRESS_V
    8.  D_MYSQL_CLIENT_FLAG_LOCAL_FILES_V
    9.  D_MYSQL_CLIENT_FLAG_IGNORE_SPACE_V
    10. D_MYSQL_CLIENT_FLAG_PROTOCOL_41_V
    11. D_MYSQL_CLIENT_FLAG_INTERACTIVE_V
    12. D_MYSQL_CLIENT_FLAG_SSL_V
    13. D_MYSQL_CLIENT_FLAG_TRANSACTIONS_V
    14. D_MYSQL_CLIENT_FLAG_SECURE_CONNECTION_V
    15. D_MYSQL_CLIENT_FLAG_MULTI_STATEMENTS_V
    16. D_MYSQL_CLIENT_FLAG_MULTI_RESULTS_V
    17. D_MYSQL_CLIENT_FLAG_PS_MULTI_RESULTS_V
    18. D_MYSQL_CLIENT_FLAG_PLUGIN_AUTH_V
    19. D_MYSQL_CLIENT_FLAG_REMEMBER_OPTIONS_V
*/

#ifndef DJINTERP_DB_MYSQL_COMMON_CODES_HPP
#define DJINTERP_DB_MYSQL_COMMON_CODES_HPP 1


//==============================================================================
// 1.  DMysqlClientFlag
//==============================================================================
// DMysqlClientFlag's values (mysql_common.hpp, 1.1.1). The capability flags of
// MySQL's client/server protocol (CLIENT_*), which the handshake exchanges;
// MariaDB keeps them.

// 1.1
// D_MYSQL_CLIENT_FLAG_NONE_V
//   value: 0x00000000, no flag.
#define D_MYSQL_CLIENT_FLAG_NONE_V               0x00000000

// 1.2
// D_MYSQL_CLIENT_FLAG_LONG_PASSWORD_V
//   value: 0x00000001, CLIENT_LONG_PASSWORD: the newer, longer password hash.
#define D_MYSQL_CLIENT_FLAG_LONG_PASSWORD_V      0x00000001

// 1.3
// D_MYSQL_CLIENT_FLAG_FOUND_ROWS_V
//   value: 0x00000002, CLIENT_FOUND_ROWS: an UPDATE counts the rows found, not
// the rows changed.
#define D_MYSQL_CLIENT_FLAG_FOUND_ROWS_V         0x00000002

// 1.4
// D_MYSQL_CLIENT_FLAG_LONG_FLAG_V
//   value: 0x00000004, CLIENT_LONG_FLAG: every column flag in a column
// definition.
#define D_MYSQL_CLIENT_FLAG_LONG_FLAG_V          0x00000004

// 1.5
// D_MYSQL_CLIENT_FLAG_CONNECT_WITH_DB_V
//   value: 0x00000008, CLIENT_CONNECT_WITH_DB: the handshake response names a
// database.
#define D_MYSQL_CLIENT_FLAG_CONNECT_WITH_DB_V    0x00000008

// 1.6
// D_MYSQL_CLIENT_FLAG_NO_SCHEMA_V
//   value: 0x00000010, CLIENT_NO_SCHEMA: database.table.column refused.
#define D_MYSQL_CLIENT_FLAG_NO_SCHEMA_V          0x00000010

// 1.7
// D_MYSQL_CLIENT_FLAG_COMPRESS_V
//   value: 0x00000020, CLIENT_COMPRESS: the compressed protocol.
#define D_MYSQL_CLIENT_FLAG_COMPRESS_V           0x00000020

// 1.8
// D_MYSQL_CLIENT_FLAG_LOCAL_FILES_V
//   value: 0x00000080, CLIENT_LOCAL_FILES: LOAD DATA LOCAL allowed.
#define D_MYSQL_CLIENT_FLAG_LOCAL_FILES_V        0x00000080

// 1.9
// D_MYSQL_CLIENT_FLAG_IGNORE_SPACE_V
//   value: 0x00000100, CLIENT_IGNORE_SPACE: a space allowed after a function's
// name.
#define D_MYSQL_CLIENT_FLAG_IGNORE_SPACE_V       0x00000100

// 1.10
// D_MYSQL_CLIENT_FLAG_PROTOCOL_41_V
//   value: 0x00000200, CLIENT_PROTOCOL_41: the protocol of 4.1 and later.
#define D_MYSQL_CLIENT_FLAG_PROTOCOL_41_V        0x00000200

// 1.11
// D_MYSQL_CLIENT_FLAG_INTERACTIVE_V
//   value: 0x00000400, CLIENT_INTERACTIVE: the interactive timeout in place of
// the wait timeout.
#define D_MYSQL_CLIENT_FLAG_INTERACTIVE_V        0x00000400

// 1.12
// D_MYSQL_CLIENT_FLAG_SSL_V
//   value: 0x00000800, CLIENT_SSL: TLS, begun after the server's greeting.
#define D_MYSQL_CLIENT_FLAG_SSL_V                0x00000800

// 1.13
// D_MYSQL_CLIENT_FLAG_TRANSACTIONS_V
//   value: 0x00002000, CLIENT_TRANSACTIONS: the status flags report
// transactions.
#define D_MYSQL_CLIENT_FLAG_TRANSACTIONS_V       0x00002000

// 1.14
// D_MYSQL_CLIENT_FLAG_SECURE_CONNECTION_V
//   value: 0x00008000, CLIENT_SECURE_CONNECTION: 4.1's authentication.
#define D_MYSQL_CLIENT_FLAG_SECURE_CONNECTION_V  0x00008000

// 1.15
// D_MYSQL_CLIENT_FLAG_MULTI_STATEMENTS_V
//   value: 0x00010000, CLIENT_MULTI_STATEMENTS: several statements in one
// query.
#define D_MYSQL_CLIENT_FLAG_MULTI_STATEMENTS_V   0x00010000

// 1.16
// D_MYSQL_CLIENT_FLAG_MULTI_RESULTS_V
//   value: 0x00020000, CLIENT_MULTI_RESULTS: several result sets from one
// query.
#define D_MYSQL_CLIENT_FLAG_MULTI_RESULTS_V      0x00020000

// 1.17
// D_MYSQL_CLIENT_FLAG_PS_MULTI_RESULTS_V
//   value: 0x00040000, CLIENT_PS_MULTI_RESULTS: several result sets from a
// prepared statement.
#define D_MYSQL_CLIENT_FLAG_PS_MULTI_RESULTS_V   0x00040000

// 1.18
// D_MYSQL_CLIENT_FLAG_PLUGIN_AUTH_V
//   value: 0x00080000, CLIENT_PLUGIN_AUTH: authentication plugins.
#define D_MYSQL_CLIENT_FLAG_PLUGIN_AUTH_V        0x00080000

// 1.19
// D_MYSQL_CLIENT_FLAG_REMEMBER_OPTIONS_V
//   value: 0x80000000, CLIENT_REMEMBER_OPTIONS: options kept after a failed
// connection.
#define D_MYSQL_CLIENT_FLAG_REMEMBER_OPTIONS_V   0x80000000


#endif  // DJINTERP_DB_MYSQL_COMMON_CODES_HPP
