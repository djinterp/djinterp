/*******************************************************************************
* djinterp [db]                                                        mariadb.h
*
* Umbrella for djinterp's MariaDB/MySQL convenience layer - includes every
* module.
*   Convenience, not architecture: each module is its own source, so a
* program that only connects and checks for a table links mariadb_common,
* mariadb_connection and mariadb_schema, and nothing else. Include the
* modules you call in a library; include this in a program or a test, where
* the rest costs nothing that matters.
*   The modules work on the layer's struct dj_mariadb, and none of them
* includes mysql.h; include it as well, and cast d_mariadb_native's answer,
* to call the client directly. Build the sources against libmysqlclient 5.7
* or a MariaDB client, and link it (-lmariadb, or -lmysqlclient) - or,
* where there is neither, as stubs that report D_DB_UNSUPPORTED
* (D_CFG_MARIADB).
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/db/c/mariadb/mariadb.h"
*     struct dj_mariadb_options opts = { "localhost", "app", secret, "shop" };
*     struct dj_mariadb*        db;
*     int64_t                   n;
*     if (d_mariadb_connect(&opts, &db) == 0)
*     {
*         d_mariadb_query_int64(db, &n, "SELECT COUNT(*) FROM orders");
*         d_mariadb_close(db);
*     }
*
*   Each call returns 0 or the server's error number, which
* d_mariadb_error_message describes.
*
* OPTIONS
* -------
*   Those of its modules: each module header lists its own.
*
* CONFIGURATION
* -------------
*   cfg_mariadb_common.h's D_CFG_MARIADB builds the layer over a MySQL-protocol
* client (1) or as stubs that answer D_DB_UNSUPPORTED (0), by default whether
* the client's mysql.h can be found. D_CFG_MARIADB_CHARSET, "utf8mb4" by
* default, is the character set the layer asks for, and
* cfg_mariadb_connection.h's D_CFG_MARIADB_CONNECT_TIMEOUT_S its connect
* timeout.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/db/c/mariadb/mariadb.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.12
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_C_DB_MARIADB_H
#define DJINTERP_C_DB_MARIADB_H 1

// djinterp
#include "./mariadb_common.h"       // foundation: client, servers, errors
#include "./mariadb_connection.h"   // connect, adopt, close, ids, changes
#include "./mariadb_query.h"        // exec, scripts, single values, rows,
                                    // quoting
#include "./mariadb_statement.h"    // prepare, bind, execute, finalize
#include "./mariadb_database.h"     // databases, the current database
#include "./mariadb_schema.h"       // tables, columns, indexes, views, triggers
#include "./mariadb_transaction.h"  // begin, commit, rollback, savepoints
#include "./mariadb_settings.h"     // autocommit, isolation, session variables
#include "./mariadb_maintenance.h"  // analyze, optimize, check, checksum


#endif  // DJINTERP_C_DB_MARIADB_H
