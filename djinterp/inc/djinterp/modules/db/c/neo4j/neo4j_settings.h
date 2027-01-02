/*******************************************************************************
* djinterp [db]                                                 neo4j_settings.h
*
* What a handle's statements run with, and the server's own settings.
*   Three are the handle's, begun as the connection's settings had them
* (neo4j_connection_options.h) and changed here for the statements that follow:
* whether they may write; the longest a transaction may take; and how many
* records are asked for at a time. None asks the server anything. A transaction
* that is open goes on as it began.
*   The server's settings are its configuration, read by name:
* "db.transaction.timeout", "server.memory.heap.max_size". An Enterprise server
* lets an administrator change those it calls dynamic until it is started again;
* a Community server has no such procedure, and answers
* D_NEO4J_ERROR_PROCEDURE_NOT_FOUND.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/db/c/neo4j/neo4j_settings.h"
*     char* limit = NULL;
*     d_neo4j_set_access(db, D_NEO4J_ACCESS_READ);
*     d_neo4j_set_transaction_timeout(db, 5000);
*     d_neo4j_get_server_setting(db, "db.transaction.timeout", &limit);
*     d_db_free(limit);
*
* OPTIONS
* -------
*   d_neo4j_begin_with's options (neo4j_transaction_options.h) say for one
* transaction what is said here for all.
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
* path:      /inc/djinterp/modules/db/c/neo4j/neo4j_settings.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE HANDLE'S
    ------------
    1.  Access
    2.  The transactions' limit
    3.  Records at a time
2.  THE SERVER'S
    ------------
    1.  Settings
*/

#ifndef DJINTERP_C_DB_NEO4J_SETTINGS_H
#define DJINTERP_C_DB_NEO4J_SETTINGS_H 1

// djinterp
#include "../../../../c/djinterp.h"       // framework root
#include "../db_common.h"                 // D_DB_INVALID_ARGUMENT
#include "./neo4j_common.h"               // dj_neo4j, the layer's results
#include "./neo4j_connection_options.h"   // dj_neo4j_access
// re_std
#include "../../../../../re_std/c/cstdint/dstdint.h"  // int64_t, INT64_MAX


// 64-bit floor: this header needs a 64-bit integer type, which dstdint.h
// declares only where the build can spell one. Below it - ISO strict C++98
// wherever int64_t is `long long`: a 32-bit target, 64-bit Windows or macOS -
// the header compiles to nothing.
#if defined(INT64_MAX)

D_EXTERN_C_BEGIN


//==============================================================================
// 1.  THE HANDLE'S
//==============================================================================

// 1.1    Access
//------------------------------------------------------------------------------
// access - whether the handle's statements may write. A server refuses a write
// from one that said it only reads, D_NEO4J_ERROR_STATEMENT_ACCESS_MODE, and in
// a cluster d_neo4j_reconnect then goes to a server for reading. A value
// outside enum dj_neo4j_access, or a NULL handle, is D_DB_INVALID_ARGUMENT.
// Read back, D_NEO4J_ACCESS_WRITE for a NULL handle
int
d_neo4j_set_access(
    struct dj_neo4j*     _db,
    enum dj_neo4j_access _access
) D_NOTHROW;

enum dj_neo4j_access
d_neo4j_get_access(
    const struct dj_neo4j* _db
) D_NOTHROW;

// 1.2    The transactions' limit
//------------------------------------------------------------------------------
// the transactions' limit - the longest a transaction may take, a statement
// outside one being one of its own, in milliseconds as the server measures
// them, before the server ends it with
// D_NEO4J_ERROR_TRANSACTION_TIMED_OUT_CLIENT_CONFIGURATION; 0, as a handle
// begins, for the server's own limit. d_neo4j_begin_with's options may name
// another. A negative one, or a NULL handle, is D_DB_INVALID_ARGUMENT. Read
// back, 0 for a NULL handle
int
d_neo4j_set_transaction_timeout(
    struct dj_neo4j* _db,
    long             _milliseconds
) D_NOTHROW;

long
d_neo4j_get_transaction_timeout(
    const struct dj_neo4j* _db
) D_NOTHROW;

// 1.3    Records at a time
//------------------------------------------------------------------------------
// records at a time - how many the server is asked for at once, for statements
// that follow: more go faster and take more memory on this side when a cursor
// is read slowly. 0 for all of a result at once. A negative one, or a NULL
// handle, is D_DB_INVALID_ARGUMENT. Read back, -1 for a NULL handle
int
d_neo4j_set_fetch_size(
    struct dj_neo4j* _db,
    int64_t          _records
) D_NOTHROW;

int64_t
d_neo4j_get_fetch_size(
    const struct dj_neo4j* _db
) D_NOTHROW;


//==============================================================================
// 2.  THE SERVER'S
//==============================================================================

// 2.1    Settings
//------------------------------------------------------------------------------
/**
 * @brief Reads one of the server's settings, by its exact name.
 *
 * @param[in,out] _db     the handle.
 * @param[in]     _name   the setting's name.
 * @param[out]    _value  receives its value as the server writes it, "0s",
 *                        "true", released with d_db_free; written only on
 *                        success.
 * @return 0; D_DB_NOT_FOUND for a name of none the user may see; the server's
 *         code; the connection's failure; D_NEO4J_LAYER_NO_MEMORY; or
 *         D_DB_INVALID_ARGUMENT for a `NULL` argument.
 * @post On success the caller releases `*_value` with d_db_free.
 */
int
d_neo4j_get_server_setting(
    struct dj_neo4j* _db,
    const char*      _name,
    char**           _value
) D_NOTHROW;

/**
 * @brief Changes one of the server's settings until the server is started
 *        again; Enterprise's, for an administrator.
 *
 * @param[in,out] _db     the handle.
 * @param[in]     _name   the setting's name, one the server calls dynamic.
 * @param[in]     _value  its value, as the server's configuration file would
 *                        have it; `NULL` for the setting's default.
 * @return 0; D_NEO4J_ERROR_PROCEDURE_NOT_FOUND from a Community server; the
 *         server's code; the connection's failure; D_NEO4J_LAYER_NO_MEMORY; or
 *         D_DB_INVALID_ARGUMENT for a `NULL` handle or name.
 */
int
d_neo4j_set_server_setting(
    struct dj_neo4j* _db,
    const char*      _name,
    const char*      _value
) D_NOTHROW;

D_EXTERN_C_END

#endif  // defined(INT64_MAX)


#endif  // DJINTERP_C_DB_NEO4J_SETTINGS_H
