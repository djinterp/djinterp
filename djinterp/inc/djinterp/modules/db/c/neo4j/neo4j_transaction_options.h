/*******************************************************************************
* djinterp [db]                                      neo4j_transaction_options.h
*
* What a program asks of a transaction with Neo4j: whether it only reads, how
* long it may take, what the server lists it as, and how long to go on trying
* it.
*   Every field may be left out: all zero is a transaction that may write, under
* the server's own limits.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/db/c/neo4j/neo4j_transaction_options.h"
*     struct dj_neo4j_transaction_options options =
*     {
*         D_NEO4J_ACCESS_READ, 5000l, NULL, 0, 0l
*     };
*
*   neo4j_transaction.h, whose functions take them, includes it.
*
* OPTIONS
* -------
*   A transaction's: struct dj_neo4j_transaction_options, below.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/db/c/neo4j/neo4j_transaction_options.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  Options
         1.  dj_neo4j_transaction_options
*/

#ifndef DJINTERP_C_DB_NEO4J_TRANSACTION_OPTIONS_H
#define DJINTERP_C_DB_NEO4J_TRANSACTION_OPTIONS_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../../c/djinterp.h"      // framework root
#include "./neo4j_connection_options.h"  // dj_neo4j_access


D_EXTERN_C_BEGIN

// forward declarations
struct dj_neo4j_entry;


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    Options
//------------------------------------------------------------------------------
// 1.1.1
// dj_neo4j_transaction_options
//   struct: how a transaction is begun. All zero is a transaction that may
// write, with the server's own time limit and nothing said of it.
struct dj_neo4j_transaction_options
{
    enum dj_neo4j_access         access;          // reading alone, or writing
    long                         timeout_ms;      // the longest it may take, as
                                                  // the server measures it; 0:
                                                  // the server's own limit
    const struct dj_neo4j_entry* metadata;        // what SHOW TRANSACTIONS and
                                                  // the query log say of it
    size_t                       metadata_count;  // how many entries
    long                         retry_ms;        // d_neo4j_transact alone: how
                                                  // long to go on trying; 0: 30
                                                  // seconds; less: never again
};

D_EXTERN_C_END


#endif  // DJINTERP_C_DB_NEO4J_TRANSACTION_OPTIONS_H
