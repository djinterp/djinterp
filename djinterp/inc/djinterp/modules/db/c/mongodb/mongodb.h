/*******************************************************************************
* djinterp [db]                                                        mongodb.h
*
* Umbrella for djinterp's MongoDB convenience layer - includes every module.
*   Convenience, not architecture: each module is its own source, so a
* program that only connects and inserts links mongodb_common,
* mongodb_connection and mongodb_document, mongodb_internal beneath them, and
* nothing else. Include the modules you call in a library; include this in a
* program or a test, where the rest costs nothing that matters.
*   The modules work through the layer's handle, struct dj_mongodb, around the
* driver's mongoc_client_t, and none of them includes mongoc.h; include it
* as well to call the driver directly, with d_mongodb_native's client. Build
* the sources against MongoDB's C driver, 1.21 or later of either line, and
* link it (pkg-config's libmongoc-1.0 or mongoc2) - or, where there is none,
* as stubs that report D_DB_UNSUPPORTED (D_CFG_MONGODB).
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/db/c/mongodb/mongodb.h"
*     struct dj_mongodb* db;
*     int64_t            n;
*     if (d_mongodb_connect_uri("mongodb://localhost/shop", &db) == 0)
*     {
*         d_mongodb_insert_one(db, NULL, "orders", "{\"n\": 1}", NULL);
*         d_mongodb_count_documents(db, NULL, "orders", NULL, NULL, &n);
*         d_mongodb_close(db);
*     }
*
*   Each call returns 0, the server's own code for a failure it reports, or the
* driver's, as mongodb_common.h encodes it.
*
* OPTIONS
* -------
*   Those of its modules: each module header lists its own.
*
* CONFIGURATION
* -------------
*   cfg_mongodb_common.h's D_CFG_MONGODB builds the layer over the C driver (1)
* or as stubs that answer D_DB_UNSUPPORTED (0), by default whether
* <mongoc/mongoc.h> can be found. D_CFG_MONGODB_DOCUMENT_FORMAT and
* D_CFG_MONGODB_LOG_LEVEL are the document format and the driver's log level a
* program starts with; cfg_mongodb_connection.h sets up the connections the
* layer makes.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/db/c/mongodb/mongodb.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.28
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_C_DB_MONGODB_H
#define DJINTERP_C_DB_MONGODB_H 1

// djinterp
#include "./mongodb_common.h"       // foundation: results, servers, errors
#include "./mongodb_connection.h"   // connect, adopt, close, ping,
                                    // the latest write
#include "./mongodb_query.h"        // commands: run, reply, documents
#include "./mongodb_document.h"     // insert, find, update, delete, count,
                                    // aggregate, bulk writes
#include "./mongodb_cursor.h"       // cursors, change streams
#include "./mongodb_database.h"     // databases, the current one
#include "./mongodb_schema.h"       // collections, views, indexes
#include "./mongodb_transaction.h"  // begin, commit, rollback
#include "./mongodb_settings.h"     // concerns, read preference,
                                    // document format, time limit
#include "./mongodb_gridfs.h"       // files in a bucket
#include "./mongodb_maintenance.h"  // sizes, compact, validate


#endif  // DJINTERP_C_DB_MONGODB_H
