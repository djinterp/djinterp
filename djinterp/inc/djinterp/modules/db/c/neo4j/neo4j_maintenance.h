/*******************************************************************************
* djinterp [db]                                              neo4j_maintenance.h
*
* Keeping a database in order: its indexes' statistics, the plans made from
* them, and what is written down for a quick start.
*   Neo4j keeps itself: it takes back what deletions leave, and samples its
* indexes as they change. These are for when that should be done now: after a
* large import, before a measurement, before a server is stopped.
*   A server says over a connection nothing of how much room a database takes,
* so the layer has no sizes; d_neo4j_count_nodes and d_neo4j_count_relationships
* (neo4j_schema.h) say how much is in it.
*   Each returns 0; the server's code; the connection's failure;
* D_NEO4J_LAYER_NO_MEMORY; or D_DB_INVALID_ARGUMENT for a NULL handle.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/db/c/neo4j/neo4j_maintenance.h"
*     d_neo4j_analyze(db, NULL);
*     d_neo4j_replan(db, 60);
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   cfg_neo4j_common.h's D_CFG_NEO4J builds the layer as a client over net (1)
* or as stubs that answer D_DB_UNSUPPORTED (0), by default whether net has a
* socket backend.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/db/c/neo4j/neo4j_maintenance.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  MAINTENANCE
    -----------
    1.  Statistics and plans
    2.  Checkpoints
*/

#ifndef DJINTERP_C_DB_NEO4J_MAINTENANCE_H
#define DJINTERP_C_DB_NEO4J_MAINTENANCE_H 1

// djinterp
#include "../../../../c/djinterp.h"  // framework root
#include "./neo4j_common.h"          // dj_neo4j, the layer's results


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  MAINTENANCE
//==============================================================================

// 1.1    Statistics and plans
//------------------------------------------------------------------------------
// statistics and plans - analyze has an index's statistics, which the server
// plans statements by, taken anew: the one of the name, one that is not there
// being D_NEO4J_ERROR_SCHEMA_INDEX_NOT_FOUND, or, for a NULL name, every one
// that has changed much since it last was. It is done after analyze returns.
// replan does so for every index, waits for it no longer than the seconds
// given, and has every statement planned again when it next runs.
// clear_query_caches forgets the plans alone, of every database of the server
int
d_neo4j_analyze(
    struct dj_neo4j* _db,
    const char*      _index
) D_NOTHROW;

int
d_neo4j_replan(
    struct dj_neo4j* _db,
    unsigned         _seconds
) D_NOTHROW;

int
d_neo4j_clear_query_caches(
    struct dj_neo4j* _db
) D_NOTHROW;

// 1.2    Checkpoints
//------------------------------------------------------------------------------
// checkpoints - has the server write to its store all that is only in its log
// yet, so that it starts quickly after a crash, and waits for it. An Enterprise
// server does this when asked; a Community server only by itself, and answers
// D_NEO4J_ERROR_PROCEDURE_NOT_FOUND
int
d_neo4j_checkpoint(
    struct dj_neo4j* _db
) D_NOTHROW;

D_EXTERN_C_END


#endif  // DJINTERP_C_DB_NEO4J_MAINTENANCE_H
