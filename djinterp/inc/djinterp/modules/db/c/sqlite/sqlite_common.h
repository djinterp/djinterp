/*******************************************************************************
* djinterp [db]                                                  sqlite_common.h
*
* Shared foundation of djinterp's SQLite convenience layer.
*   The layer is a set of plain functions over SQLite's own connection handle,
* sqlite3*, so that it mixes freely with SQLite's API: open with
* d_sqlite_open or sqlite3_open_v2, prepare statements natively, and reach
* for d_sqlite_has_table or d_sqlite_create_table where they save the
* boilerplate. Every module includes this header:
*     sqlite_connection   open, close, path, read-only, row ids, changes
*     sqlite_query        exec, scalar queries, rows, quoting
*     DSqliteStatement    prepared statements: bind, execute, finalize
*     sqlite_database     attached databases, database files
*     sqlite_schema       tables, columns, indexes, views, triggers
*     sqlite_transaction  begin, commit, rollback, savepoints
*     sqlite_settings     foreign keys, journal mode, synchronous, versions
*     sqlite_maintenance  vacuum, analyze, checks, checkpoints, backups
*   RESULTS. A function that can fail returns SQLITE_OK (0) or the SQLite
* result code of the failure, which sqlite3_errmsg on the same connection then
* describes; an argument that cannot be right - a NULL handle, an empty name
* - is SQLITE_MISUSE. The few conditions SQLite has no code for are
* db_common.h's: D_DB_UNSUPPORTED when the SQLite library in use is too old
* for the request, D_DB_EXISTS and D_DB_NOT_FOUND. Predicates come in pairs,
* as db_common.h describes: `has_x` folds a failure into `false`, `has_x_s`
* reports it.
*   NAMES. Every name - schema, table, column - is quoted by the layer, so
* any string SQLite accepts as a name is safe to pass. A NULL schema means
* "main". Text that is SQL - a column definition, a SELECT, a DEFAULT - is
* the caller's SQL and is used as written.
*   VERSIONS. The floor is SQLite 3.7.17. C API calls newer than that are
* chosen when the layer is compiled, from the version env_sqlite.h detects
* (which a build may set by hand, to target an older shared library); SQL
* newer than that is checked when it runs, against the library actually
* loaded. Public headers never include sqlite3.h, which ISO C++98 rejects;
* include it yourself to call SQLite directly.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/db/c/sqlite/sqlite_common.h"
*     if (d_sqlite_library_at_least(3, 35, 0))
*         ...  // RETURNING is there
*     printf("%s\n", d_sqlite_error_message(db));
*
*   Every module includes it; include it alone for the versions, the features
* and the messages.
*
* OPTIONS
* -------
*   d_sqlite_supports asks for a feature by its enum dj_sqlite_feature.
* d_sqlite_kind_set replaces, for the whole process, the function that sorts a
* result code into db_common.h's vendor kinds; set it once, before the first
* connection. d_sqlite_kind_default is the layer's own.
*
* CONFIGURATION
* -------------
*   cfg_sqlite_common.h's D_CFG_SQLITE builds the layer over SQLite (1) or as
* stubs that answer D_DB_UNSUPPORTED (0), by default whether sqlite3.h can be
* found. The floor, D_SQLITE_FLOOR_VERSION_NUMBER, is 3.7.17.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/db/c/sqlite/sqlite_common.h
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
         1.  sqlite3
         2.  sqlite3_stmt
    2.  Features
         1.  dj_sqlite_feature
2.  LIBRARY
    -------
    1.  Versions
    2.  Features
    3.  Result messages
    4.  Kinds
3.  CONNECTIONS
    -----------
    1.  Errors
*/

#ifndef DJINTERP_C_DB_SQLITE_COMMON_H
#define DJINTERP_C_DB_SQLITE_COMMON_H 1

// djinterp
#include "../../../../c/djinterp.h"                   // framework root
#include "../db_common.h"                             // the vocabulary
#include "../../config/c/sqlite/cfg_sqlite_common.h"  // layer config


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    Handles
//------------------------------------------------------------------------------
// 1.1.1
// sqlite3
//   struct: SQLite's connection object, declared and never defined here, as
// sqlite3.h declares it. A sqlite3* from SQLite passes to every function in
// this layer unchanged.
// forward declarations
struct sqlite3;

// 1.1.2
// sqlite3_stmt
//   struct: SQLite's prepared statement, declared as sqlite3.h declares it. A
// statement from d_sqlite_prepare is SQLite's own, and one prepared natively
// passes to sqlite_statement.h's functions unchanged.
// forward declarations
struct sqlite3_stmt;

// 1.2    Features
//------------------------------------------------------------------------------
// 1.2.1
// dj_sqlite_feature
//   enum: capabilities that depend on the SQLite library in use, by its
// version or by how it was built. Each names, in brackets, the release that
// introduced it or the build option that provides it.
enum dj_sqlite_feature
{
    D_SQLITE_FEATURE_PARTIAL_INDEX = 0,  // CREATE INDEX ... WHERE  [3.8.0]
    D_SQLITE_FEATURE_WITHOUT_ROWID,      // WITHOUT ROWID tables    [3.8.2]
    D_SQLITE_FEATURE_CTE,                // WITH and WITH RECURSIVE [3.8.3]
    D_SQLITE_FEATURE_EXPRESSION_INDEX,   // CREATE INDEX ... (f(x)) [3.9.0]
    D_SQLITE_FEATURE_ROW_VALUES,         // (a, b) = (1, 2)         [3.15.0]
    D_SQLITE_FEATURE_VACUUM_SCHEMA,      // VACUUM <schema>         [3.15.0]
    D_SQLITE_FEATURE_OPTIMIZE,           // PRAGMA optimize         [3.18.0]
    D_SQLITE_FEATURE_UPSERT,             // ON CONFLICT DO UPDATE   [3.24.0]
    D_SQLITE_FEATURE_WINDOW_FUNCTIONS,   // OVER (...)              [3.25.0]
    D_SQLITE_FEATURE_RENAME_COLUMN,      // ALTER ... RENAME COLUMN [3.25.0]
    D_SQLITE_FEATURE_VACUUM_INTO,        // VACUUM INTO <file>      [3.27.0]
    D_SQLITE_FEATURE_GENERATED_COLUMNS,  // GENERATED ALWAYS AS     [3.31.0]
    D_SQLITE_FEATURE_DROP_COLUMN,        // ALTER ... DROP COLUMN   [3.35.0]
    D_SQLITE_FEATURE_RETURNING,          // ... RETURNING           [3.35.0]
    D_SQLITE_FEATURE_STRICT_TABLES,      // STRICT tables           [3.37.0]
    D_SQLITE_FEATURE_JSON,               // json() and kin  [3.38.0, or JSON1]
    D_SQLITE_FEATURE_MATH_FUNCTIONS,     // sin(), ln(), ...  [3.35.0 + MATH]
    D_SQLITE_FEATURE_FTS5,               // full-text search 5        [FTS5]
    D_SQLITE_FEATURE_RTREE,              // R*Tree index             [RTREE]
    D_SQLITE_FEATURE_WAL,                // write-ahead logging
                                         //      [3.7.0, unless OMIT_WAL]
    D_SQLITE_FEATURE_ENCRYPTION,         // an encrypting build: SQLCipher,
                                         // or one with a codec [HAS_CODEC]
    D_SQLITE_FEATURE_SERIALIZE,          // a database as bytes, and bytes
                                         // as a database
                                         //   [3.36.0, unless
                                         //   OMIT_DESERIALIZE; 3.23.0 with
                                         //   ENABLE_DESERIALIZE]
    D_SQLITE_FEATURE_LOAD_EXTENSION      // extensions loaded from shared
                                         // libraries
                                         //   [unless OMIT_LOAD_EXTENSION]
};


//==============================================================================
// 2.  LIBRARY
//==============================================================================
// These describe the library, not a connection, and none of them can fail.

// 2.1    Versions
//------------------------------------------------------------------------------
// versions - the "library" is the one loaded at run time, the "header" the
// one the layer was compiled against; numbers are MAJOR*1000000 + MINOR*1000
// + PATCH, as SQLITE_VERSION_NUMBER encodes them
const char* d_sqlite_library_version(void) D_NOTHROW;

int d_sqlite_library_version_number(void) D_NOTHROW;

int d_sqlite_header_version_number(void) D_NOTHROW;

bool d_sqlite_library_at_least(
    int _major,
    int _minor,
    int _patch
) D_NOTHROW;

// 2.2    Features
//------------------------------------------------------------------------------
// features - whether the library loaded now can do it, and, for an API
// beyond the floor's (serialization, extensions), the layer's build calls it
// too; `false` for a value outside enum dj_sqlite_feature. _threadsafe says
// how the loaded library was built to be shared between threads, as
// sqlite3_threadsafe does: 0 not at all; 1 serialized, any connection on any
// thread; 2 multi-thread, each connection on one thread at a time. A mode a
// program chooses with sqlite3_config is not seen
bool d_sqlite_supports(
    enum dj_sqlite_feature _feature
) D_NOTHROW;

int d_sqlite_library_threadsafe(void) D_NOTHROW;

// 2.3    Result messages
//------------------------------------------------------------------------------
// result messages - an English description of any result this layer
// returns, SQLite's own included; never NULL, and never to be freed
const char* d_sqlite_result_message(
    int _result
) D_NOTHROW;

// 2.4    Kinds
//------------------------------------------------------------------------------
// kinds - what a result of SQLite's was, as db_common.h's kinds name it
// (1.4): d_sqlite_kind sorts a result by the function the program set with
// d_sqlite_kind_set, or by d_sqlite_kind_default where it set none (NULL sets
// none again). SQLite has no SQLSTATE, so the function is given NULL for one.
// The default reads the primary result, and the extended where it says more:
// SQLITE_CONSTRAINT is a constraint, SQLITE_BUSY and SQLITE_LOCKED busy,
// SQLITE_ERROR syntax - SQLite's code for a statement it could not prepare -
// SQLITE_CANTOPEN and SQLITE_NOTADB a connection, SQLITE_PERM, SQLITE_AUTH and
// SQLITE_READONLY denied - SQLite has no login, so nothing of its is auth -
// SQLITE_MISMATCH, SQLITE_TOOBIG and SQLITE_RANGE data, SQLITE_MISUSE and
// SQLITE_NOLFS unsupported, and SQLITE_IOERR, SQLITE_CORRUPT, SQLITE_NOMEM and
// the rest of SQLite's own failures internal. Success, SQLITE_ROW,
// SQLITE_DONE, a notice, a warning and the layer's own negative results are of
// no kind, and d_sqlite_kind answers them without calling any function. Set
// the function once, before the first connection: it is the process's.
enum dj_db_vendor_kind d_sqlite_kind(
    int32_t _result
) D_NOTHROW;

void d_sqlite_kind_set(
    dj_db_kind_fn _fn,
    void*         _user
) D_NOTHROW;

enum dj_db_vendor_kind d_sqlite_kind_default(
    int32_t     _result,
    const char* _sqlstate,
    void*       _user
) D_NOTHROW;


//==============================================================================
// 3.  CONNECTIONS
//==============================================================================

// 3.1    Errors
//------------------------------------------------------------------------------
// errors - the message SQLite keeps for the connection's most recent
// failure, as sqlite3_errmsg words it ("no such table: users"), where
// d_sqlite_result_message words the result code alone; "not an error" when
// the latest call succeeded. NULL for a NULL connection, or in a build
// without SQLite. Valid until the next call on the connection; never to be
// freed.
const char* d_sqlite_error_message(
    struct sqlite3* _db
) D_NOTHROW;

D_EXTERN_C_END


#endif  // DJINTERP_C_DB_SQLITE_COMMON_H
