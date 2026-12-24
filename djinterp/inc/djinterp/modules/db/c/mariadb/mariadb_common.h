/*******************************************************************************
* djinterp [db]                                                 mariadb_common.h
*
* Shared foundation of djinterp's MariaDB/MySQL convenience layer.
*   One layer serves both servers, MariaDB and Oracle's MySQL, through either
* client library, MariaDB Connector/C or libmysqlclient, which share the C
* API. It works through a handle of its own, struct dj_mariadb, around the
* client's MYSQL: the two clients disagree on that struct's tag, and mysql.h
* spells `long long`, which ISO C++98 refuses, so a public header can neither
* name the client's type nor include its header. d_mariadb_native hands back
* the MYSQL* for the client's own calls, and d_mariadb_adopt wraps one a
* program set up itself - for TLS, say. Every module includes this header:
*     mariadb_connection   connect, adopt, close, ping, ids, changes
*     mariadb_query        exec, scripts, scalar queries, rows, quoting
*     DMariadbStatement    prepared statements: bind, execute, finalize
*     mariadb_database     databases: has, create, drop, list, use
*     mariadb_schema       tables, columns, indexes, views, triggers
*     mariadb_transaction  begin, commit, rollback, savepoints
*     mariadb_settings     autocommit, isolation, character set, time zone,
*                          SQL mode, lock waits, any session variable
*     mariadb_maintenance  analyze, optimize, check, checksum
*   RESULTS. A function that can fail returns 0 or the client's error number,
* as mysql_errno reports it - a server error such as 1146 (no such table) or
* a client one such as 2006 (server gone away) - which d_mariadb_error_message
* then describes. The client has no number for an argument that cannot be
* right, so that is db_common.h's D_DB_INVALID_ARGUMENT; D_DB_UNSUPPORTED is a
* server too old for the request, or a build without a client; D_DB_EXISTS
* and D_DB_NOT_FOUND are as db_common.h describes. While a statement's run
* holds the connection (mariadb_statement.h), every function that would send
* the server anything is CR_COMMANDS_OUT_OF_SYNC (2014), having sent nothing.
* Predicates come in pairs, as there: `has_x` folds a failure into `false`,
* `has_x_s` reports it.
*   NAMES. Every name - database, table, column - is quoted by the layer, so
* any name the server accepts is safe to pass. A NULL schema means the
* connection's current database. Text that is SQL - a definition, a SELECT,
* a DEFAULT - is the caller's SQL and is used as written. Where one server
* has an IF [NOT] EXISTS the other lacks, the layer asks first, so the flags
* mean the same on both.
*   VERSIONS. The client floor is libmysqlclient 5.7 or a MariaDB client; the
* servers written and tested for are MySQL 5.7 and MariaDB 10.3, and later.
* What a server can do is worked out once, when the handle is made, from its
* own version string, and checked before each request that needs it.
*   BUILDS. Without a client library the layer builds as stubs that report
* D_DB_UNSUPPORTED (cfg_mariadb_common.h, D_CFG_MARIADB).
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/db/c/mariadb/mariadb_common.h"
*     if (d_mariadb_server_flavor(db) == D_MARIADB_FLAVOR_MARIADB &&
*         d_mariadb_supports(db, D_MARIADB_FEATURE_RETURNING))
*         ...
*     printf("%s (%s)\n", d_mariadb_error_message(db), d_mariadb_sqlstate(db));
*
*   Every module includes it; include it alone for the versions, the features
* and the messages.
*
* OPTIONS
* -------
*   d_mariadb_supports asks for a feature by its enum dj_mariadb_feature, and
* d_mariadb_server_at_least for a version of a flavor. d_mariadb_kind_set
* replaces, for the whole process, the function that sorts an error into
* db_common.h's vendor kinds; set it once, before the first connection.
* d_mariadb_kind_default is the layer's own.
*
* CONFIGURATION
* -------------
*   cfg_mariadb_common.h's D_CFG_MARIADB builds the layer over a MySQL-protocol
* client (1) or as stubs that answer D_DB_UNSUPPORTED (0), by default whether
* the client's mysql.h can be found. The floors, D_MARIADB_FLOOR_*, are MySQL
* 5.7, MariaDB 10.3 and a 5.7 client.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/db/c/mariadb/mariadb_common.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.12
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  Handles
         1.  dj_mariadb
         2.  dj_mariadb_statement
    2.  Servers
         1.  dj_mariadb_flavor
    3.  Features
         1.  dj_mariadb_feature
2.  LIBRARY
    -------
    1.  Client
    2.  Result messages
3.  SERVERS
    -------
    1.  Versions
    2.  Features
4.  HANDLES
    -------
    1.  The client's handle
    2.  Errors
    3.  Kinds
*/

#ifndef DJINTERP_C_DB_MARIADB_COMMON_H
#define DJINTERP_C_DB_MARIADB_COMMON_H 1

// djinterp
#include "../../../../c/djinterp.h"                     // framework root
#include "../db_common.h"                               // the vocabulary
#include "../../config/c/mariadb/cfg_mariadb_common.h"  // layer config


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    Handles
//------------------------------------------------------------------------------
// 1.1.1
// dj_mariadb
//   struct: a connection to a MariaDB or MySQL server, as the layer holds it:
// the client's MYSQL, and what the layer learned of the server when it was
// made. Declared and never defined here; every function takes a pointer.
// forward declarations
struct dj_mariadb;

// 1.1.2
// dj_mariadb_statement
//   struct: a prepared statement, as the layer holds it: the client's
// MYSQL_STMT, the values bound to its parameters until it next runs, and a
// run whose rows are still arriving. Declared and never defined here;
// mariadb_statement.h's functions take a pointer.
// forward declarations
struct dj_mariadb_statement;

// 1.2    Servers
//------------------------------------------------------------------------------
// 1.2.1
// dj_mariadb_flavor
//   enum: which server a connection reached, by its own version string.
enum dj_mariadb_flavor
{
    D_MARIADB_FLAVOR_UNKNOWN = 0,  // no connection, or one that did not say
    D_MARIADB_FLAVOR_MARIADB,      // MariaDB
    D_MARIADB_FLAVOR_MYSQL         // Oracle's MySQL, or a fork that does not
                                   // call itself MariaDB
};

// 1.3    Features
//------------------------------------------------------------------------------
// 1.3.1
// dj_mariadb_feature
//   enum: capabilities that depend on the server, by its flavor and version.
// Each names, in brackets, the releases that introduced it; "--" for a server
// that has never had it. The last three are calls of the client's too, which
// the client the layer is built with must have (d_mariadb_supports).
enum dj_mariadb_feature
{
    D_MARIADB_FEATURE_CTE = 0,              // WITH       [MySQL 8.0.1,
                                            //             MariaDB 10.2.2]
    D_MARIADB_FEATURE_WINDOW_FUNCTIONS,     // OVER (...) [8.0.2, 10.2.0]
    D_MARIADB_FEATURE_CHECK_CONSTRAINTS,    // CHECK, enforced
                                            //            [8.0.16, 10.2.1]
    D_MARIADB_FEATURE_JSON,                 // JSON type  [5.7.8, 10.2.7]
    D_MARIADB_FEATURE_RENAME_COLUMN,        // RENAME COLUMN
                                            //            [8.0.3, 10.5.2]
    D_MARIADB_FEATURE_INVISIBLE_COLUMNS,    // INVISIBLE  [8.0.23, 10.3.3]
    D_MARIADB_FEATURE_EXPRESSION_DEFAULTS,  // DEFAULT (expression)
                                            //            [8.0.13, 10.2.1]
    D_MARIADB_FEATURE_DESCENDING_INDEXES,   // DESC keys  [8.0.1, 10.8.1]
    D_MARIADB_FEATURE_RETURNING,            // INSERT ... RETURNING
                                            //            [--, 10.5.0]
    D_MARIADB_FEATURE_SEQUENCES,            // CREATE SEQUENCE [--, 10.3.0]
    D_MARIADB_FEATURE_SYSTEM_VERSIONING,    // WITH SYSTEM VERSIONING
                                            //            [--, 10.3.4]
    D_MARIADB_FEATURE_INET6,                // INET6 type [--, 10.5.0]
    D_MARIADB_FEATURE_UUID,                 // UUID type  [--, 10.7.0]
    D_MARIADB_FEATURE_BINARY_JSON,          // JSON stored as binary, not
                                            // text       [5.7.8, --]
    D_MARIADB_FEATURE_LATERAL_DERIVED,      // LATERAL (subquery)
                                            //            [8.0.14, --]
    D_MARIADB_FEATURE_ROLES,                // CREATE ROLE [8.0.0, 10.0.5]
    D_MARIADB_FEATURE_ATOMIC_DDL,           // DDL that commits whole or not
                                            // at all     [8.0.0, 10.6.1]
    D_MARIADB_FEATURE_GALERA,               // Galera replication built in
                                            //            [--, 10.1.0]
    D_MARIADB_FEATURE_X_PROTOCOL,           // the X Plugin's protocol
                                            //            [5.7.12, --]
    D_MARIADB_FEATURE_GROUP_REPLICATION,    // Group Replication, InnoDB
                                            // Cluster's  [5.7.17, --]
    D_MARIADB_FEATURE_RESET_CONNECTION,     // the session reset without
                                            // signing in again
                                            //            [5.7.3, 10.2.4]
    D_MARIADB_FEATURE_SESSION_TRACKING,     // the session's changes reported
                                            // with each reply
                                            //            [5.7.4, 10.2.2]
    D_MARIADB_FEATURE_QUERY_ATTRIBUTES      // attributes sent with a query
                                            //            [8.0.23, --]
};


//==============================================================================
// 2.  LIBRARY
//==============================================================================
// These describe the client library, not a connection, and none of them can
// fail.

// 2.1    Client
//------------------------------------------------------------------------------
// client - the client library's version string and number (MAJOR*10000 +
// MINOR*100 + PATCH, as mysql_get_client_version gives it), and whether it is
// MariaDB's rather than Oracle's; "", 0 and false in a build without one
const char* d_mariadb_client_version(void) D_NOTHROW;

unsigned long d_mariadb_client_version_number(void) D_NOTHROW;

bool d_mariadb_client_is_mariadb(void) D_NOTHROW;

// nonblocking tls - whether the client's calls that do not block
// (mariadb_connection.h 1.8) can go over TLS: false for Connector/C before
// 3.4.10 whose TLS is Schannel, Windows' own, and before 3.0.4 whatever its
// TLS, since their calls that do not block pass TLS by; false for a client
// with no such calls (libmysqlclient before 8.0.16), and in a build without
// one; true otherwise. Where it is false, every start refuses a connection
// under TLS with D_DB_UNSUPPORTED, and a connect's start one that would ask
// for it: connect without blocking with D_MARIADB_SSL_DISABLED, or block
bool d_mariadb_client_nonblocking_tls(void) D_NOTHROW;

// 2.2    Result messages
//------------------------------------------------------------------------------
// result messages - an English description of a result the layer returns:
// db_common.h's own words for its values; the layer's own for the four
// client numbers it returns itself, 2000 (a failure the server reported
// without a number), 2008 (out of memory), 2014 (a statement's run holds the
// connection) and 2034 (a parameter the statement does not have); and for
// any other client or server number, a note that d_mariadb_error_message
// describes it, since only the connection keeps that text. Never NULL, and
// never to be freed.
const char* d_mariadb_result_message(
    int _result
) D_NOTHROW;


//==============================================================================
// 3.  SERVERS
//==============================================================================
// What the server said of itself when the handle was made. A NULL handle has
// no server: these answer D_MARIADB_FLAVOR_UNKNOWN, NULL, 0 or false.

// 3.1    Versions
//------------------------------------------------------------------------------
// versions - the server's flavor; its version string, as the client keeps
// it (Connector/C drops the "5.5.5-" older MariaDB servers put before their
// version for old clients, and libmysqlclient keeps it); its version number
// (MAJOR*10000 + MINOR*100 + PATCH), MariaDB's true one either way; and
// whether it is of the flavor named, at that version or later
enum dj_mariadb_flavor d_mariadb_server_flavor(
    const struct dj_mariadb* _db
) D_NOTHROW;

const char* d_mariadb_server_version(
    const struct dj_mariadb* _db
) D_NOTHROW;

unsigned long d_mariadb_server_version_number(
    const struct dj_mariadb* _db
) D_NOTHROW;

bool d_mariadb_server_at_least(
    const struct dj_mariadb* _db,
    enum dj_mariadb_flavor   _flavor,
    unsigned                 _major,
    unsigned                 _minor,
    unsigned                 _patch
) D_NOTHROW;

// 3.2    Features
//------------------------------------------------------------------------------
// features - whether the server can do it, by its flavor and release;
// `false` for a value outside enum dj_mariadb_feature. What a plugin or a
// setting adds - Galera, the X Plugin, Group Replication - is whether the
// server's release has it; whether this server runs it is its configuration,
// and its build: MariaDB's Windows builds leave Galera out, its wsrep_*
// variables with it, which no answer here can see without asking.
// A feature that is a call of the client's - the reset, session tracking,
// query attributes - needs the client the layer was built with to have it
// too: Connector/C from 3.0, or libmysqlclient from 5.7.3, 5.7.4 and 8.0.23,
// Connector/C having no query attributes
bool d_mariadb_supports(
    const struct dj_mariadb* _db,
    enum dj_mariadb_feature  _feature
) D_NOTHROW;


//==============================================================================
// 4.  HANDLES
//==============================================================================

// 4.1    The client's handle
//------------------------------------------------------------------------------
// the client's handle - the MYSQL* inside, for the client's own calls: cast
// it to MYSQL* where mysql.h is included. It stays the layer's: close the
// handle with d_mariadb_close, never with mysql_close. NULL for NULL.
void* d_mariadb_native(
    struct dj_mariadb* _db
) D_NOTHROW;

// 4.2    Errors
//------------------------------------------------------------------------------
// errors - the client's last error on the handle: its number (mysql_errno),
// its message (mysql_error, "" for none) and its SQLSTATE (mysql_sqlstate,
// "00000" for none). A result of the layer's own, negative, leaves them as
// they were. A NULL handle answers 0 and "".
unsigned d_mariadb_error_code(
    const struct dj_mariadb* _db
) D_NOTHROW;

const char* d_mariadb_error_message(
    const struct dj_mariadb* _db
) D_NOTHROW;

const char* d_mariadb_sqlstate(
    const struct dj_mariadb* _db
) D_NOTHROW;

// 4.3    Kinds
//------------------------------------------------------------------------------
// kinds - what a result was, as db_common.h's kinds name it (1.4):
// d_mariadb_kind reads the handle's SQLSTATE - the result must be the
// handle's last error for it to match; a NULL handle gives none - and sorts
// the result by the function the program set with d_mariadb_kind_set, or by
// d_mariadb_kind_default where it set none (NULL sets none again). The default
// knows the error numbers MariaDB and MySQL report most: those for a
// connection lost or refused (2002, 2003, 2006, 2013, 1040), a login refused
// (1045, 1698), a privilege missing (1044, 1142, 1227, 1370), a duplicate or a
// foreign key (1062, 1451, 1452), a syntax error (1064), what is not there
// (1049, 1054, 1146), a lock (1205, 1213), a value out of range or wrong
// (1264, 1366, 1406), a feature missing (1235); for any other it reads the
// SQLSTATE's class as d_postgres_kind_default does, and failing that it is
// internal. Success and the layer's own negative results are of no kind, and
// d_mariadb_kind answers them without calling any function. Set the function
// once, before the first connection: it is the process's.
enum dj_db_vendor_kind d_mariadb_kind(
    const struct dj_mariadb* _db,
    int32_t                  _result
) D_NOTHROW;

void d_mariadb_kind_set(
    dj_db_kind_fn _fn,
    void*         _user
) D_NOTHROW;

enum dj_db_vendor_kind d_mariadb_kind_default(
    int32_t     _result,
    const char* _sqlstate,
    void*       _user
) D_NOTHROW;

D_EXTERN_C_END


#endif  // DJINTERP_C_DB_MARIADB_COMMON_H
