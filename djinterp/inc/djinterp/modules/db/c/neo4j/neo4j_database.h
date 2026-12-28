/*******************************************************************************
* djinterp [db]                                                 neo4j_database.h
*
* The databases of a Neo4j server, and the name of the one in use.
*   Every server has at least two: the one its users work in, "neo4j" where its
* configuration does not name another, and "system", which holds what the server
* knows of itself. An Enterprise server has as many as are created; a Community
* server refuses to create or drop one, with
* D_NEO4J_ERROR_STATEMENT_UNSUPPORTED_ADMINISTRATION_COMMAND.
*   A name is a letter first, then letters, digits, dots and dashes, 3 to 63 of
* them, and is the same in capitals and in small letters, which the server keeps
* it in. An alias is one more name of a database, and does wherever a name does.
*   The database statements run in is the handle's own (neo4j_connection.h,
* d_neo4j_use), and asks the server nothing to change.
*   TRANSACTIONS. Creating and dropping are the server's administration, which
* shares a transaction with nothing else. Inside one the layer refuses either
* before it is sent, with D_DB_UNSUPPORTED, so that the transaction stays open,
* which the server's own refusal would end.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/db/c/neo4j/neo4j_database.h"
*     d_neo4j_create_database(db, "movies", D_DB_IF_NOT_EXISTS);
*     d_neo4j_use(db, "movies");
*     if (d_neo4j_has_database(db, "archive"))
*         d_neo4j_drop_database(db, "archive", 0);
*
* OPTIONS
* -------
*   D_DB_IF_NOT_EXISTS and D_DB_IF_EXISTS make a create or a drop idempotent.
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
* path:      /inc/djinterp/modules/db/c/neo4j/neo4j_database.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DATABASES
    ---------
    1.  Existence
    2.  Creating and dropping
    3.  Listing
    4.  The database in use
*/

#ifndef DJINTERP_C_DB_NEO4J_DATABASE_H
#define DJINTERP_C_DB_NEO4J_DATABASE_H 1

// djinterp
#include "../../../../c/djinterp.h"  // framework root
#include "../db_common.h"            // D_DB_IF_*, dj_db_name_list
#include "./neo4j_common.h"          // dj_neo4j, the layer's results


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  DATABASES
//==============================================================================

// 1.1    Existence
//------------------------------------------------------------------------------
// existence - whether the server has a database, or an alias of one, by the
// name, that the user may see. has_x_s reports a failure, and writes false on
// one: the server's code, the connection's, D_NEO4J_LAYER_NO_MEMORY, or
// D_DB_INVALID_ARGUMENT for a NULL argument
bool
d_neo4j_has_database(
    struct dj_neo4j* _db,
    const char*      _name
) D_NOTHROW;

int
d_neo4j_has_database_s(
    struct dj_neo4j* _db,
    const char*      _name,
    bool*            _exists
) D_NOTHROW;

// 1.2    Creating and dropping
//------------------------------------------------------------------------------
// creating and dropping - create_database makes a database and waits until it
// can be used, or for the five minutes the server does; drop_database drops one
// with all it holds. A name that is there is
// D_NEO4J_ERROR_DATABASE_EXISTING_DATABASE_FOUND, and one that is not
// D_NEO4J_ERROR_DATABASE_NOT_FOUND, unless _flags has D_DB_IF_NOT_EXISTS or
// D_DB_IF_EXISTS. Each returns 0; the server's code; the connection's failure;
// D_DB_UNSUPPORTED in a transaction; D_NEO4J_LAYER_NO_MEMORY; or
// D_DB_INVALID_ARGUMENT for a NULL argument. The handle goes on in the database
// it was in
int
d_neo4j_create_database(
    struct dj_neo4j* _db,
    const char*      _name,
    unsigned         _flags
) D_NOTHROW;

int
d_neo4j_drop_database(
    struct dj_neo4j* _db,
    const char*      _name,
    unsigned         _flags
) D_NOTHROW;

// 1.3    Listing
//------------------------------------------------------------------------------
/**
 * @brief Lists the databases the user may see, "system" among them, sorted by
 *        name.
 *
 * @param[in,out] _db     the handle.
 * @param[out]    _names  receives the names; written only on success.
 * @return 0; the server's code; the connection's failure;
 *         D_NEO4J_LAYER_NO_MEMORY; or D_DB_INVALID_ARGUMENT for a `NULL`
 *         argument.
 * @post On success the caller releases `_names` with d_db_name_list_free.
 */
int
d_neo4j_list_databases(
    struct dj_neo4j*        _db,
    struct dj_db_name_list* _names
) D_NOTHROW;

// 1.4    The database in use
//------------------------------------------------------------------------------
/**
 * @brief Asks the server which database the handle's statements run in: the one
 *        d_neo4j_use set, by its own name where that was an alias, or the
 *        user's home database, which d_neo4j_database cannot name.
 *
 * @param[in,out] _db    the handle.
 * @param[out]    _name  receives the name, released with d_db_free; written
 *                       only on success.
 * @return as d_neo4j_list_databases; D_NEO4J_ERROR_DATABASE_NOT_FOUND where the
 *         server has no such database.
 * @post On success the caller releases `*_name` with d_db_free.
 */
int
d_neo4j_current_database(
    struct dj_neo4j* _db,
    char**           _name
) D_NOTHROW;

D_EXTERN_C_END


#endif  // DJINTERP_C_DB_NEO4J_DATABASE_H
