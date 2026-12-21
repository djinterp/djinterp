/*******************************************************************************
* djinterp [db]                                                       postgres.h
*
* Umbrella for djinterp's PostgreSQL convenience layer - includes every
* module.
*   Convenience, not architecture: each module is its own source, so a
* program that only connects and checks for a table links postgres_common,
* postgres_connection and postgres_schema, and nothing else. Include the
* modules you call in a library; include this in a program or a test, where
* the rest costs nothing that matters.
*   The modules work on libpq's own connection, PGconn, and none of them
* includes libpq-fe.h; include it as well to call libpq directly, passing the
* same pointer. Build the sources against libpq 10 or later and link it
* (-lpq) - or, where there is none, as stubs that report D_DB_UNSUPPORTED
* (D_CFG_POSTGRES).
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/db/c/postgres/postgres.h"
*     struct dj_postgres_options opts = { "localhost", "app", secret, "shop" };
*     struct pg_conn*            db;
*     int64_t                    n;
*     if (d_postgres_connect(&opts, &db, NULL) == 0)
*     {
*         d_postgres_query_int64(db, &n, "SELECT count(*) FROM orders");
*         d_postgres_close(db);
*     }
*
*   Each call returns 0 or the failure's SQLSTATE, packed as D_POSTGRES_SQLSTATE
* packs it.
*
* OPTIONS
* -------
*   Those of its modules: each module header lists its own.
*
* CONFIGURATION
* -------------
*   cfg_postgres_common.h's D_CFG_POSTGRES builds the layer over libpq (1) or as
* stubs that answer D_DB_UNSUPPORTED (0), by default whether libpq-fe.h can be
* found. cfg_postgres_connection.h sets up the connections the layer makes: a
* connect timeout, UTF-8, and NOTICE messages left unsent.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/db/c/postgres/postgres.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.13
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_C_DB_POSTGRES_H
#define DJINTERP_C_DB_POSTGRES_H 1

// djinterp
#include "./postgres_common.h"       // foundation: results, servers, errors
#include "./postgres_connection.h"   // connect, close, ping
#include "./postgres_query.h"        // exec, rows changed, single values, rows,
                                     // quoting
#include "./postgres_statement.h"    // prepare, bind, execute, finalize
#include "./postgres_database.h"     // databases, schemas, extensions
#include "./postgres_schema.h"       // tables, columns, indexes, views,
                                     // triggers, sequences
#include "./postgres_transaction.h"  // begin, commit, rollback, savepoints
#include "./postgres_settings.h"     // search path, timeouts, isolation,
                                     // parameters
#include "./postgres_maintenance.h"  // vacuum, analyze, reindex, sizes
#include "./postgres_protocol.h"     // COPY in, notifications,
                                     // statements sent without waiting


#endif  // DJINTERP_C_DB_POSTGRES_H
