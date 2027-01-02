/*******************************************************************************
* djinterp [db]                                                          neo4j.h
*
* Every module of djinterp's Neo4j layer.
*   A C client for Neo4j 5 and every release since, over net's sockets and TLS
* and no library of Neo4j's. Include this, or the modules a program uses.
*   Out of the stable set: a preview. Every function has its code and its tests;
* its name and its arguments may still change before the layer joins the set.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/db/c/neo4j/neo4j.h"
*     struct dj_neo4j* db;
*     d_neo4j_connect_uri("bolt://neo4j:secret@localhost", &db);
*     d_neo4j_exec(db, "CREATE CONSTRAINT FOR (p:Person) "
*                      "REQUIRE p.name IS UNIQUE");
*     d_neo4j_close(db);
*
*   Each call returns 0, the number the layer gives a server's code, or a
* failure of the layer's own, as neo4j_common.h has them.
*
* OPTIONS
* -------
*   Those of its modules: each module header lists its own.
*
* CONFIGURATION
* -------------
*   cfg_neo4j_common.h's D_CFG_NEO4J builds the layer as a client over net (1)
* or as stubs that answer D_DB_UNSUPPORTED (0), by default whether net has a
* socket backend; the D_CFG_NEO4J_* knobs there and in cfg_neo4j_connection.h
* bound what a server can send and set up the connections the layer makes.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/db/c/neo4j/neo4j.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef DJINTERP_C_DB_NEO4J_H
#define DJINTERP_C_DB_NEO4J_H 1

// djinterp
#include "./neo4j_common.h"       // foundation: results, servers, errors
#include "./neo4j_value.h"        // the values stored, returned and sent
#include "./neo4j_connection.h"   // connect, adopt, close, ping,
                                  // the database in use, bookmarks
#include "./neo4j_query.h"        // run, rows, single values, summaries
#include "./neo4j_cursor.h"       // records as they come
#include "./neo4j_transaction.h"  // begin, commit, rollback, transact
#include "./neo4j_database.h"     // databases: there, create, drop, list
#include "./neo4j_schema.h"       // labels, relationship types, properties,
                                  // constraints, indexes
#include "./neo4j_settings.h"     // access, the transactions' limit,
                                  // the server's own settings
#include "./neo4j_maintenance.h"  // statistics, plans, checkpoints


#endif  // DJINTERP_C_DB_NEO4J_H
