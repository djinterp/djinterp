/*******************************************************************************
* djinterp [db]                                                         sqlite.h
*
* Umbrella for djinterp's SQLite convenience layer - includes every module.
*   Convenience, not architecture: each module is its own source, so a
* program that only opens a database and checks for a table links
* sqlite_common, sqlite_connection and sqlite_schema, and nothing else.
* Include the modules you call in a library; include this in a program or a
* test, where the rest costs nothing that matters.
*   The modules' functions all work on SQLite's own sqlite3*, and none of them
* includes sqlite3.h; include it as well to call SQLite directly. Build the
* sources against SQLite 3.7.17 or later, and link SQLite - or, where there
* is none, as stubs that report D_DB_UNSUPPORTED (D_CFG_SQLITE).
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/db/c/sqlite/sqlite.h"
*     struct sqlite3* db;
*     int64_t         n;
*     d_sqlite_open("app.db", &db);
*     d_sqlite_exec(db, "CREATE TABLE IF NOT EXISTS t (x INTEGER)");
*     d_sqlite_query_int64(db, &n, "SELECT count(*) FROM t");
*     d_sqlite_close(db);
*
*   Each call returns 0 or the SQLite result code of its failure.
*
* OPTIONS
* -------
*   Those of its modules: each module header lists its own.
*
* CONFIGURATION
* -------------
*   cfg_sqlite_common.h's D_CFG_SQLITE builds the layer over SQLite (1) or as
* stubs that answer D_DB_UNSUPPORTED (0), by default whether sqlite3.h can be
* found. cfg_sqlite_connection.h sets up the connections the layer opens.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/db/c/sqlite/sqlite.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.12
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_C_DB_SQLITE_H
#define DJINTERP_C_DB_SQLITE_H 1

// djinterp
#include "./sqlite_common.h"       // foundation: versions, features, results
#include "./sqlite_connection.h"   // open, close, path, row ids, changes
#include "./sqlite_query.h"        // exec, single values, rows, quoting
#include "./sqlite_statement.h"    // prepare, bind, execute, finalize
#include "./sqlite_database.h"     // attached databases, database files
#include "./sqlite_schema.h"       // tables, columns, indexes, views, triggers
#include "./sqlite_transaction.h"  // begin, commit, rollback, savepoints
#include "./sqlite_settings.h"     // foreign keys, journal, versions, pragmas
#include "./sqlite_maintenance.h"  // vacuum, analyze, checks, backups


#endif  // DJINTERP_C_DB_SQLITE_H
