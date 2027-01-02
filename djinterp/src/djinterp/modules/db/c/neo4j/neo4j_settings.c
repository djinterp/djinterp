/*******************************************************************************
* djinterp [db]                                                 neo4j_settings.c
*
* Implementation of neo4j_settings.h: what a handle's statements run with, kept
* with what its connection was asked for, and the server's settings by name.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/db/c/neo4j/neo4j_settings.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.27
*******************************************************************************/
#include "../../../../../../inc/djinterp/modules/db/c/neo4j/neo4j_settings.h"  // corresponding header
// djinterp
#include "../../../../../../inc/djinterp/modules/db/c/db_common.h"  // D_DB_*
#include "../../../../../../inc/djinterp/modules/db/c/neo4j/neo4j_common.h"  // the results
#include "../../../../../../inc/djinterp/modules/db/c/neo4j/neo4j_connection_options.h"  // dj_neo4j_access
#include "../../../../../../inc/djinterp/modules/db/c/neo4j/neo4j_query.h"  // d_neo4j_exec_params
#include "../../../../../../inc/djinterp/modules/db/c/neo4j/neo4j_value.h"  // d_neo4j_value_string
#include "../../../../../../inc/djinterp/modules/db/config/c/neo4j/cfg_neo4j_common.h"  // D_INTERNAL_NEO4J
#include "./neo4j_internal.h"  // the plan, the catalog, failures
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // int64_t

#if (D_INTERNAL_NEO4J == 1)


//==============================================================================
// 1.  THE HANDLE'S
//==============================================================================

// 1.1    Access
//------------------------------------------------------------------------------
/*
d_neo4j_set_access
  Said to the server with every transaction from here on.
*/
int
d_neo4j_set_access(
    struct dj_neo4j*     _db,
    enum dj_neo4j_access _access
)
{
    if (!_db)
    {
        return D_DB_INVALID_ARGUMENT;
    }

    if ( (_access != D_NEO4J_ACCESS_WRITE) &&
         (_access != D_NEO4J_ACCESS_READ) )
    {
        return d_neo4j_internal_fail(_db,
                                     D_DB_INVALID_ARGUMENT,
                                     "%d is no access",
                                     (int)_access);
    }

    _db->plan.access = _access;

    return 0;
}

/*
d_neo4j_get_access
  As it was set, or as the connection had it.
*/
enum dj_neo4j_access
d_neo4j_get_access(
    const struct dj_neo4j* _db
)
{
    return (_db) ? _db->plan.access
                 : D_NEO4J_ACCESS_WRITE;
}

// 1.2    The transactions' limit
//------------------------------------------------------------------------------
/*
d_neo4j_set_transaction_timeout
  Sent as tx_timeout with every transaction that names none.
*/
int
d_neo4j_set_transaction_timeout(
    struct dj_neo4j* _db,
    long             _milliseconds
)
{
    if (!_db)
    {
        return D_DB_INVALID_ARGUMENT;
    }

    if (_milliseconds < 0l)
    {
        return d_neo4j_internal_fail(_db,
                                     D_DB_INVALID_ARGUMENT,
                                     "a limit of %ld milliseconds is none",
                                     _milliseconds);
    }

    _db->plan.limit_ms = _milliseconds;

    return 0;
}

/*
d_neo4j_get_transaction_timeout
  As it was set; 0 before.
*/
long
d_neo4j_get_transaction_timeout(
    const struct dj_neo4j* _db
)
{
    return (_db) ? _db->plan.limit_ms
                 : 0l;
}

// 1.3    Records at a time
//------------------------------------------------------------------------------
/*
d_neo4j_set_fetch_size
  All of them is -1 to the server, which the plan holds as the server has it.
*/
int
d_neo4j_set_fetch_size(
    struct dj_neo4j* _db,
    int64_t          _records
)
{
    if (!_db)
    {
        return D_DB_INVALID_ARGUMENT;
    }

    if (_records < 0)
    {
        return d_neo4j_internal_fail(
                   _db,
                   D_DB_INVALID_ARGUMENT,
                   "a negative number of records cannot be asked for");
    }

    _db->plan.fetch = (_records == 0) ? -1
                                      : _records;

    return 0;
}

/*
d_neo4j_get_fetch_size
  As d_neo4j_set_fetch_size takes it.
*/
int64_t
d_neo4j_get_fetch_size(
    const struct dj_neo4j* _db
)
{
    if (!_db)
    {
        return -1;
    }

    return (_db->plan.fetch > 0) ? _db->plan.fetch
                                 : 0;
}


//==============================================================================
// 2.  THE SERVER'S
//==============================================================================

// 2.1    Settings
//------------------------------------------------------------------------------
/*
d_neo4j_get_server_setting
  SHOW SETTINGS came with Neo4j 5.6; before it a procedure said the same.
*/
int
d_neo4j_get_server_setting(
    struct dj_neo4j* _db,
    const char*      _name,
    char**           _value
)
{
    if (!_db)
    {
        return D_DB_INVALID_ARGUMENT;
    }

    if ( (!_name) ||
         (!_value) )
    {
        return d_neo4j_internal_fail(
                   _db,
                   D_DB_INVALID_ARGUMENT,
                   "a setting's name and a place for its value are needed");
    }

    const struct dj_neo4j_entry name = { "name", d_neo4j_value_string(_name) };

    return d_neo4j_internal_text(_db,
                                 (d_neo4j_server_at_least(_db,
                                                          5u,
                                                          6u,
                                                          0u))
                                     ? "SHOW SETTINGS YIELD name, value "
                                       "WHERE name = $name RETURN value"
                                     : "CALL dbms.listConfig($name) "
                                       "YIELD name, value "
                                       "WHERE name = $name RETURN value",
                                 &name,
                                 1u,
                                 _value);
}

/*
d_neo4j_set_server_setting
  An empty value is how the procedure is told to forget one.
*/
int
d_neo4j_set_server_setting(
    struct dj_neo4j* _db,
    const char*      _name,
    const char*      _value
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
                                     "a setting's name is needed");
    }

    const struct dj_neo4j_entry of[2] =
    {
        { "name",  d_neo4j_value_string(_name) },
        { "value", d_neo4j_value_string((_value) ? _value : "") }
    };

    return d_neo4j_exec_params(_db,
                               "CALL dbms.setConfigValue($name, $value)",
                               of,
                               2u);
}

#else


//==============================================================================
// WITHOUT SOCKETS
//==============================================================================
// Built as stubs (D_CFG_NEO4J 0), no server can be asked: each function reports
// D_DB_UNSUPPORTED, or answers as it would without a handle.

/*
d_neo4j_set_access
  Without a server, D_DB_UNSUPPORTED.
*/
int
d_neo4j_set_access(
    struct dj_neo4j*     _db,
    enum dj_neo4j_access _access
)
{
    (void)_db;
    (void)_access;

    return D_DB_UNSUPPORTED;
}

/*
d_neo4j_get_access
  As for a handle that is not there.
*/
enum dj_neo4j_access
d_neo4j_get_access(
    const struct dj_neo4j* _db
)
{
    (void)_db;

    return D_NEO4J_ACCESS_WRITE;
}

/*
d_neo4j_set_transaction_timeout
  Without a server, D_DB_UNSUPPORTED.
*/
int
d_neo4j_set_transaction_timeout(
    struct dj_neo4j* _db,
    long             _milliseconds
)
{
    (void)_db;
    (void)_milliseconds;

    return D_DB_UNSUPPORTED;
}

/*
d_neo4j_get_transaction_timeout
  As for a handle that is not there.
*/
long
d_neo4j_get_transaction_timeout(
    const struct dj_neo4j* _db
)
{
    (void)_db;

    return 0l;
}

/*
d_neo4j_set_fetch_size
  Without a server, D_DB_UNSUPPORTED.
*/
int
d_neo4j_set_fetch_size(
    struct dj_neo4j* _db,
    int64_t          _records
)
{
    (void)_db;
    (void)_records;

    return D_DB_UNSUPPORTED;
}

/*
d_neo4j_get_fetch_size
  As for a handle that is not there.
*/
int64_t
d_neo4j_get_fetch_size(
    const struct dj_neo4j* _db
)
{
    (void)_db;

    return -1;
}

/*
d_neo4j_get_server_setting
  Without a server, D_DB_UNSUPPORTED.
*/
int
d_neo4j_get_server_setting(
    struct dj_neo4j* _db,
    const char*      _name,
    char**           _value
)
{
    (void)_db;
    (void)_name;
    (void)_value;

    return D_DB_UNSUPPORTED;
}

/*
d_neo4j_set_server_setting
  Without a server, D_DB_UNSUPPORTED.
*/
int
d_neo4j_set_server_setting(
    struct dj_neo4j* _db,
    const char*      _name,
    const char*      _value
)
{
    (void)_db;
    (void)_name;
    (void)_value;

    return D_DB_UNSUPPORTED;
}


#endif  // D_INTERNAL_NEO4J == 1
