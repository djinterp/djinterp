/*******************************************************************************
* djinterp [db]                                               neo4j_connection.h
*
* Making a connection to Neo4j, and what a connection is set to.
*   A handle is one connection to one server, made by one call and closed by
* one: the socket, TLS over it, the version of Bolt the two agree on, and the
* sign-in. A connection that is lost stays lost, and every call then says so
* (D_NEO4J_LAYER_CLOSED), until d_neo4j_reconnect makes it again as it was made
* first.
*   The layer can also run over a connection the program made: a tunnel, a
* proxy, a socket opened another way, or a pipe in memory (d_neo4j_adopt).
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/db/c/neo4j/neo4j_connection.h"
*     struct dj_neo4j* db;
*     if (d_neo4j_connect_uri("neo4j://ada:secret@localhost/movies", &db) == 0)
*         ...
*     d_neo4j_close(db);
*
*   d_neo4j_connect_with takes settings too, and says why it failed.
*
* OPTIONS
* -------
*   Those of neo4j_connection_options.h, which this header includes: where and
* as whom, the waits, TLS, the way to sign in.
*
* CONFIGURATION
* -------------
*   cfg_neo4j_common.h's D_CFG_NEO4J builds the layer over net or as stubs.
* cfg_neo4j_connection.h's D_CFG_NEO4J_CONNECT_TIMEOUT_MS and
* D_CFG_NEO4J_USER_AGENT are what a connection has where no setting names them.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/db/c/neo4j/neo4j_connection.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONNECTIONS
    -----------
    1.  Connecting and closing
    2.  Liveness
2.  WHAT IT IS SET TO
    -----------------
    1.  The database
    2.  Bookmarks
*/

#ifndef DJINTERP_C_DB_NEO4J_CONNECTION_H
#define DJINTERP_C_DB_NEO4J_CONNECTION_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../../c/djinterp.h"      // framework root
#include "./neo4j_common.h"              // dj_neo4j, the layer's results
#include "./neo4j_connection_options.h"  // dj_neo4j_options, dj_neo4j_setting


D_EXTERN_C_BEGIN

// forward declarations
struct dj_net_connection;


//==============================================================================
// 1.  CONNECTIONS
//==============================================================================

// 1.1    Connecting and closing
//------------------------------------------------------------------------------
/**
 * @brief Connects to a server and signs in.
 *
 * @param[in]  _options  where and as whom; `NULL` connects to localhost with
 *                       every field defaulted.
 * @param[out] _db       receives the handle; `NULL` on failure.
 * @return 0; the server's code for a failure it reports, a sign-in it did not
 *         accept (D_NEO4J_ERROR_SECURITY_UNAUTHORIZED) among them; net's or
 *         TLS's failure from D_NEO4J_LAYER_NET or D_NEO4J_LAYER_TLS up, where
 *         no connection could be made; D_NEO4J_LAYER_VERSION for a server that
 *         speaks no version of Bolt the layer does; D_NEO4J_LAYER_NO_ROUTE
 *         where the routing table neo4j:// asks for names no server fit, and,
 *         where it names some and none can be connected to, the last one's
 *         failure; D_DB_UNSUPPORTED where TLS is asked for and the build has no
 *         TLS library; D_NEO4J_LAYER_NO_MEMORY;
 *         D_DB_INVALID_ARGUMENT for a `NULL` `_db`, a text that is no address
 *         of Neo4j's, or a host or a port given beside one.
 * @post On success the caller closes `*_db` with d_neo4j_close.
 */
int
d_neo4j_connect(
    const struct dj_neo4j_options* _options,
    struct dj_neo4j**              _db
) D_NOTHROW;

/**
 * @brief Connects to the server a text names, as d_neo4j_connect does.
 *
 * @param[in]  _uri  the text: bolt:// or neo4j://, each with +s or +ssc.
 * @param[out] _db   receives the handle; `NULL` on failure.
 * @return as d_neo4j_connect; D_DB_INVALID_ARGUMENT for a `NULL` argument.
 * @post On success the caller closes `*_db` with d_neo4j_close.
 */
int
d_neo4j_connect_uri(
    const char*       _uri,
    struct dj_neo4j** _db
) D_NOTHROW;

/**
 * @brief Connects as d_neo4j_connect does, with settings, and says why it
 *        failed.
 *
 * @param[in]  _options   where and as whom; `NULL` connects to localhost with
 *                        every field defaulted.
 * @param[in]  _settings  the settings, of which a later one of a name replaces
 *                        an earlier, but for the bookmarks; may be `NULL` when
 *                        `_count` is 0.
 * @param[in]  _count     how many settings there are.
 * @param[out] _db        receives the handle; `NULL` on failure.
 * @param[out] _message   receives the reason when no connection is made, in the
 *                        words of whoever refused it, which the code alone
 *                        cannot give once the failed handle is gone; released
 *                        with d_db_free; `NULL` on success, and when memory
 *                        runs out for it. May be `NULL` when the reason is not
 *                        wanted.
 * @return as d_neo4j_connect; D_DB_INVALID_ARGUMENT also for a setting of no
 *         such name, without the text it needs, or of a value outside its
 *         range, and for `NULL` settings with a nonzero count; D_DB_UNSUPPORTED
 *         also for a setting the server's version of Bolt does not have.
 * @post On success the caller closes `*_db` with d_neo4j_close.
 */
int
d_neo4j_connect_with(
    const struct dj_neo4j_options* _options,
    const struct dj_neo4j_setting* _settings,
    size_t                         _count,
    struct dj_neo4j**              _db,
    char**                         _message
) D_NOTHROW;

/**
 * @brief Opens a session over a connection the program made, as
 *        d_neo4j_connect_with does over one of its own.
 *
 * @note The options say as whom, and which database; a host, a port or a text
 *       is refused, since the connection goes where it goes. TLS runs over it
 *       where a setting asks for it. With D_NEO4J_TLS_VERIFY the certificate
 *       must be vouched for, and may be any host's: only the program knows
 *       which host it connected to.
 *
 * @param[in]  _transport  the connection, open and blocking.
 * @param[in]  _owned      whether d_neo4j_close is to close it as well.
 * @param[in]  _options    as whom, and the database; may be `NULL`.
 * @param[in]  _settings   the settings; may be `NULL` when `_count` is 0.
 * @param[in]  _count      how many settings there are.
 * @param[out] _db         receives the handle; `NULL` on failure.
 * @param[out] _message    as d_neo4j_connect_with's.
 * @return as d_neo4j_connect_with; D_DB_INVALID_ARGUMENT also for a `NULL`
 *         `_transport`.
 * @pre `_transport` outlives the handle.
 * @post On success the caller closes `*_db` with d_neo4j_close; on failure
 *       `_transport` is the caller's, whatever `_owned` said.
 */
int
d_neo4j_adopt(
    struct dj_net_connection*      _transport,
    bool                           _owned,
    const struct dj_neo4j_options* _options,
    const struct dj_neo4j_setting* _settings,
    size_t                         _count,
    struct dj_neo4j**              _db,
    char**                         _message
) D_NOTHROW;

/**
 * @brief Makes a handle's connection again, as it was made first, whether it
 *        was lost or still stands.
 *
 * @note The database in use and the bookmarks stay; a transaction and cursors
 *       open go with the old connection, whose cursors still read what had
 *       come. neo4j:// asks for the routing table again.
 *
 * @param[in,out] _db  the handle.
 * @return as d_neo4j_connect, the handle's connection closed on failure;
 *         D_DB_UNSUPPORTED for a handle d_neo4j_adopt made;
 *         D_DB_INVALID_ARGUMENT for `NULL`.
 */
int
d_neo4j_reconnect(
    struct dj_neo4j* _db
) D_NOTHROW;

// closes a handle: an open transaction is rolled back, its cursors end, and
// the server is told goodbye; NULL is accepted. Returns 0
int
d_neo4j_close(
    struct dj_neo4j* _db
) D_NOTHROW;

// 1.2    Liveness
//------------------------------------------------------------------------------
// liveness - _is_open says whether the connection stood at the last call that
// used it, without asking the server; _ping asks: 0 when the server answers,
// else the failure, which outside a transaction leaves the connection fit for
// the next statement whatever came before. D_DB_INVALID_ARGUMENT for a NULL
// handle, and false
bool
d_neo4j_is_open(
    const struct dj_neo4j* _db
) D_NOTHROW;

int
d_neo4j_ping(
    struct dj_neo4j* _db
) D_NOTHROW;


//==============================================================================
// 2.  WHAT IT IS SET TO
//==============================================================================

// 2.1    The database
//------------------------------------------------------------------------------
/**
 * @brief Sets the database the statements that follow run in.
 *
 * @note Nothing is sent: a name of no database fails the next statement
 *       (D_NEO4J_ERROR_DATABASE_NOT_FOUND). In a cluster a database may be led
 *       by another server than the one connected to; d_neo4j_reconnect goes to
 *       it.
 *
 * @param[in,out] _db        the handle.
 * @param[in]     _database  the name, copied; `NULL` for the user's home
 *                           database.
 * @return 0; D_DB_UNSUPPORTED while a transaction is open, which stays in the
 *         database it began in; D_NEO4J_LAYER_NO_MEMORY; D_DB_INVALID_ARGUMENT
 *         for a `NULL` handle.
 */
int
d_neo4j_use(
    struct dj_neo4j* _db,
    const char*      _database
) D_NOTHROW;

// the database in use, as it was set; "" for the user's home database, whose
// name a statement's summary has (neo4j_query.h), and for a NULL handle
const char*
d_neo4j_database(
    const struct dj_neo4j* _db
) D_NOTHROW;

// 2.2    Bookmarks
//------------------------------------------------------------------------------
// A bookmark names a point in a database's history. In a cluster a server may
// be behind another; one asked to wait for a bookmark answers once it has come
// that far, so that what one connection wrote, another reads. A handle passes
// its own latest bookmark on to its next transaction by itself.

// the bookmark of the handle's latest transaction, valid until the next; ""
// before any, where memory ran out for it, and for a NULL handle
const char*
d_neo4j_bookmark(
    const struct dj_neo4j* _db
) D_NOTHROW;

/**
 * @brief Sets the bookmarks the handle's next transaction waits for, in place
 *        of its own latest.
 *
 * @param[in,out] _db         the handle.
 * @param[in]     _bookmarks  the bookmarks, copied; may be `NULL` when `_count`
 *                            is 0.
 * @param[in]     _count      how many; 0 waits for none.
 * @return 0; D_NEO4J_LAYER_NO_MEMORY, the bookmarks as they were;
 *         D_DB_INVALID_ARGUMENT for a `NULL` handle, or a `NULL` bookmark.
 */
int
d_neo4j_set_bookmarks(
    struct dj_neo4j*   _db,
    const char* const* _bookmarks,
    size_t             _count
) D_NOTHROW;

D_EXTERN_C_END


#endif  // DJINTERP_C_DB_NEO4J_CONNECTION_H
