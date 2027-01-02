/*******************************************************************************
* djinterp [db]                                                 neo4j_database.c
*
* Implementation of neo4j_database.h: the server's databases, asked for and made
* in Cypher's administration commands.
*   Each finds its way to "system" by itself, whatever database the handle is
* in, and in a cluster to the server that leads it. A name in one is quoted as
* any other: a dot in it would otherwise make a composite database's part of it.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/db/c/neo4j/neo4j_database.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "../../../../../../inc/djinterp/modules/db/c/neo4j/neo4j_database.h"  // corresponding header
// std
#include <stddef.h>  // NULL
// djinterp
#include "../../../../../../inc/djinterp/modules/db/c/db_common.h"  // D_DB_*, dj_db_name_list
#include "../../../../../../inc/djinterp/modules/db/c/neo4j/neo4j_common.h"  // the results
#include "../../../../../../inc/djinterp/modules/db/c/neo4j/neo4j_query.h"  // d_neo4j_execf
#include "../../../../../../inc/djinterp/modules/db/config/c/neo4j/cfg_neo4j_common.h"  // D_INTERNAL_NEO4J
#include "./neo4j_internal.h"  // the catalog, failures

#if (D_INTERNAL_NEO4J == 1)


//==============================================================================
// 1.  DATABASES
//==============================================================================

// 1.1    Existence
//------------------------------------------------------------------------------
/*
d_neo4j_has_database
  The _s form, with every failure read as "no".
*/
bool
d_neo4j_has_database(
    struct dj_neo4j* _db,
    const char*      _name
)
{
    bool exists = false;

    return ( (d_neo4j_has_database_s(_db,
                                     _name,
                                     &exists) == 0) &&
             (exists) );
}

/*
d_neo4j_has_database_s
  By the name in small letters, as the server keeps it. A cluster lists a
database once for each server that has it.
*/
int
d_neo4j_has_database_s(
    struct dj_neo4j* _db,
    const char*      _name,
    bool*            _exists
)
{
    return d_neo4j_internal_has(_db,
                                "SHOW DATABASES YIELD name, aliases "
                                "WHERE name = toLower($name) "
                                "OR toLower($name) IN aliases "
                                "RETURN count(*)",
                                _name,
                                _exists);
}

// 1.2    Creating and dropping
//------------------------------------------------------------------------------
/**
 * @brief Creates or drops a database, outside a transaction.
 *
 * @param[in,out] _db      the handle; may be `NULL`.
 * @param[in]     _format  the command, a `%I` for the name and a `%s` for what
 *                         makes it idempotent.
 * @param[in]     _name    the name; may be `NULL`.
 * @param[in]     _maybe   what makes it idempotent; "" where nothing should.
 * @return as d_neo4j_create_database.
 */
static
int
d_internal_change_database(
    struct dj_neo4j* _db,
    const char*      _format,
    const char*      _name,
    const char*      _maybe
)
{
    if (!_db)
    {
        return D_DB_INVALID_ARGUMENT;
    }

    if (!_name)
    {
        return d_neo4j_internal_fail(_db,
                                     D_DB_INVALID_ARGUMENT,
                                     "a database's name is needed");
    }

    if (_db->transaction)
    {
        return d_neo4j_internal_fail(
                   _db,
                   D_DB_UNSUPPORTED,
                   "a database cannot be created or dropped in a transaction");
    }

    return d_neo4j_execf(_db,
                         _format,
                         _name,
                         _maybe);
}

/*
d_neo4j_create_database
  Without WAIT the server answers once it has written the name down, and the
database may not be there to use for some time after.
*/
int
d_neo4j_create_database(
    struct dj_neo4j* _db,
    const char*      _name,
    unsigned         _flags
)
{
    return d_internal_change_database(
               _db,
               "CREATE DATABASE %I%s WAIT",
               _name,
               ((_flags & D_DB_IF_NOT_EXISTS) != 0u) ? " IF NOT EXISTS" : "");
}

/*
d_neo4j_drop_database
  Waited for too, so that a create of the name may follow.
*/
int
d_neo4j_drop_database(
    struct dj_neo4j* _db,
    const char*      _name,
    unsigned         _flags
)
{
    return d_internal_change_database(
               _db,
               "DROP DATABASE %I%s WAIT",
               _name,
               ((_flags & D_DB_IF_EXISTS) != 0u) ? " IF EXISTS" : "");
}

// 1.3    Listing
//------------------------------------------------------------------------------
/*
d_neo4j_list_databases
  Each name once, however many servers of a cluster have the database.
*/
int
d_neo4j_list_databases(
    struct dj_neo4j*        _db,
    struct dj_db_name_list* _names
)
{
    return d_neo4j_internal_names(_db,
                                  "SHOW DATABASES YIELD name "
                                  "RETURN DISTINCT name ORDER BY name",
                                  NULL,
                                  0u,
                                  _names);
}

// 1.4    The database in use
//------------------------------------------------------------------------------
/*
d_neo4j_current_database
  A procedure's answer, since it is all that "system" runs too.
*/
int
d_neo4j_current_database(
    struct dj_neo4j* _db,
    char**           _name
)
{
    return d_neo4j_internal_text(_db,
                                 "CALL db.info() YIELD name RETURN name",
                                 NULL,
                                 0u,
                                 _name);
}

#else


//==============================================================================
// WITHOUT SOCKETS
//==============================================================================
// Built as stubs (D_CFG_NEO4J 0), no server can be asked: each function reports
// D_DB_UNSUPPORTED, or answers as it would without a handle.

/*
d_neo4j_has_database
  Without a server there is nothing: `false`.
*/
bool
d_neo4j_has_database(
    struct dj_neo4j* _db,
    const char*      _name
)
{
    (void)_db;
    (void)_name;

    return false;
}

/*
d_neo4j_has_database_s
  Without a server, no and D_DB_UNSUPPORTED.
*/
int
d_neo4j_has_database_s(
    struct dj_neo4j* _db,
    const char*      _name,
    bool*            _exists
)
{
    (void)_db;
    (void)_name;

    if (_exists)
    {
        *_exists = false;
    }

    return D_DB_UNSUPPORTED;
}

/*
d_neo4j_create_database
  Without a server, D_DB_UNSUPPORTED.
*/
int
d_neo4j_create_database(
    struct dj_neo4j* _db,
    const char*      _name,
    unsigned         _flags
)
{
    (void)_db;
    (void)_name;
    (void)_flags;

    return D_DB_UNSUPPORTED;
}

/*
d_neo4j_drop_database
  Without a server, D_DB_UNSUPPORTED.
*/
int
d_neo4j_drop_database(
    struct dj_neo4j* _db,
    const char*      _name,
    unsigned         _flags
)
{
    (void)_db;
    (void)_name;
    (void)_flags;

    return D_DB_UNSUPPORTED;
}

/*
d_neo4j_list_databases
  Without a server, D_DB_UNSUPPORTED.
*/
int
d_neo4j_list_databases(
    struct dj_neo4j*        _db,
    struct dj_db_name_list* _names
)
{
    (void)_db;
    (void)_names;

    return D_DB_UNSUPPORTED;
}

/*
d_neo4j_current_database
  Without a server, D_DB_UNSUPPORTED.
*/
int
d_neo4j_current_database(
    struct dj_neo4j* _db,
    char**           _name
)
{
    (void)_db;
    (void)_name;

    return D_DB_UNSUPPORTED;
}


#endif  // D_INTERNAL_NEO4J == 1
