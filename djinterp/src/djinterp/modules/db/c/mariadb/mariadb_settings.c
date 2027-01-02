/*******************************************************************************
* djinterp [db]                                               mariadb_settings.c
*
* Implementation of mariadb_settings.h.
*   Each setter is a SET SESSION, or the client's own call where the client
* must know the setting too: the character set, which decides how values are
* escaped. Getters read the session variable, except autocommit, which the
* server reports with every reply, and the character set, which the client
* knows. The isolation level's variable was renamed: MySQL 5.7.20 added
* transaction_isolation and 8.0 removed tx_isolation, and MariaDB has had the
* new name only since 11.1.1, so the getter asks for whichever the server
* has. The session's changes are the client's record, which the layer reads
* only where it is the reply to the layer's last command (2.4 of
* mariadb_internal.h).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/db/c/mariadb/mariadb_settings.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.12
*                                                            revised: 2026.12.28
*******************************************************************************/
// D_INTERNAL_MARIADB_SOURCE
//   macro: this file is one of the MariaDB layer's own sources, for which
// cfg_mariadb_common.h has env include mysql.h; it precedes every include.
#define D_INTERNAL_MARIADB_SOURCE 1

#include "../../../../../../inc/djinterp/modules/db/c/mariadb/mariadb_settings.h"  // corresponding header
// std
#include <stddef.h>  // size_t, NULL
#include <stdlib.h>  // malloc, free
#include <string.h>  // memcpy, strcmp, strlen
// djinterp
#include "../../../../../../inc/djinterp/modules/db/c/db_common.h"  // D_DB_*
#include "../../../../../../inc/djinterp/modules/db/config/c/mariadb/cfg_mariadb_common.h"  // D_INTERNAL_MARIADB
#include "./mariadb_internal.h"  // mysql.h, the floor, the plumbing
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // int64_t

#if (D_INTERNAL_MARIADB == 1)


//==============================================================================
// FILE-LOCAL DEFINITIONS
//==============================================================================

// D_INTERNAL_MARIADB_LOCK_WAIT_MAX
//   constant: the longest lock wait, in seconds, MySQL accepts; MariaDB's
// own ceiling is lower, and it clamps to it.
#define D_INTERNAL_MARIADB_LOCK_WAIT_MAX 1073741824u

// dj_internal_mariadb_isolation_names
//   table: each dj_mariadb_isolation as the server spells its value, in the
// enum's order.
static const char* const dj_internal_mariadb_isolation_names[] =
{
    "READ-UNCOMMITTED",
    "READ-COMMITTED",
    "REPEATABLE-READ",
    "SERIALIZABLE"
};

/*
d_internal_mariadb_set_text
  SET SESSION for a variable whose value is a string, quoted as a value.
*/
static
int
d_internal_mariadb_set_text(
    struct dj_mariadb* _db,
    const char*        _variable,
    const char*        _value
)
{
    // parameter validation
    if ( (!_db) ||
         (!_value) )
    {
        return D_DB_INVALID_ARGUMENT;
    }

    return d_internal_mariadb_run(_db,
                                  NULL,
                                  "SET SESSION %s = %Q",
                                  _variable,
                                  _value);
}

/*
d_internal_mariadb_get_text
  A session variable's value, as text the caller frees.
*/
static
int
d_internal_mariadb_get_text(
    struct dj_mariadb* _db,
    const char*        _variable,
    char**             _value
)
{
    // parameter validation
    if ( (!_db) ||
         (!_value) )
    {
        return D_DB_INVALID_ARGUMENT;
    }

    return d_internal_mariadb_query(_db,
                                    _value,
                                    "SELECT @@SESSION.%s",
                                    _variable);
}


//==============================================================================
// 2.  TRANSACTION SETTINGS
//==============================================================================

// 2.1    Autocommit
//------------------------------------------------------------------------------
/*
d_mariadb_set_autocommit
  SET autocommit; turning it on also commits an open transaction, as the
servers do.
*/
int
d_mariadb_set_autocommit(
    struct dj_mariadb* _db,
    bool               _enabled
)
{
    // parameter validation
    if (!_db)
    {
        return D_DB_INVALID_ARGUMENT;
    }

    return d_internal_mariadb_run(_db,
                                  NULL,
                                  "SET SESSION autocommit = %d",
                                  (_enabled) ? 1 : 0);
}

/*
d_mariadb_get_autocommit
  SERVER_STATUS_AUTOCOMMIT, as the server's last reply set it: no statement
is needed.
*/
int
d_mariadb_get_autocommit(
    struct dj_mariadb* _db,
    bool*              _enabled
)
{
    // parameter validation
    if ( (!_db) ||
         (!_enabled) )
    {
        return D_DB_INVALID_ARGUMENT;
    }

    *_enabled =
        ((_db->native->server_status & SERVER_STATUS_AUTOCOMMIT) != 0u);

    return 0;
}

// 2.2    Isolation level
//------------------------------------------------------------------------------
/*
d_mariadb_set_isolation_level
  SET SESSION TRANSACTION, whose words are the level's name with spaces.
*/
int
d_mariadb_set_isolation_level(
    struct dj_mariadb*        _db,
    enum dj_mariadb_isolation _level
)
{
    static const char* const levels[] =
    {
        "READ UNCOMMITTED",
        "READ COMMITTED",
        "REPEATABLE READ",
        "SERIALIZABLE"
    };

    // parameter validation
    if ( (!_db) ||
         ((unsigned)_level >= (sizeof(levels) / sizeof(levels[0]))) )
    {
        return D_DB_INVALID_ARGUMENT;
    }

    return d_internal_mariadb_run(_db,
                                  NULL,
                                  "SET SESSION TRANSACTION ISOLATION LEVEL %s",
                                  levels[_level]);
}

/*
d_mariadb_get_isolation_level
  The variable's value names the level with hyphens. A value the layer does
not know - none exists - is the unknown error.
*/
int
d_mariadb_get_isolation_level(
    struct dj_mariadb*         _db,
    enum dj_mariadb_isolation* _level
)
{
    const size_t count = sizeof(dj_internal_mariadb_isolation_names) /
                         sizeof(dj_internal_mariadb_isolation_names[0]);
    char*        text  = NULL;

    // parameter validation
    if ( (!_db) ||
         (!_level) )
    {
        return D_DB_INVALID_ARGUMENT;
    }

    const bool renamed =
        ( (d_internal_mariadb_at_least(_db,
                                       D_MARIADB_FLAVOR_MYSQL,
                                       50720ul)) ||
          (d_internal_mariadb_at_least(_db,
                                       D_MARIADB_FLAVOR_MARIADB,
                                       110101ul)) );
    int result = d_internal_mariadb_get_text(_db,
                                             (renamed) ? "transaction_isolation"
                                                       : "tx_isolation",
                                             &text);

    // the text, then the level it names
    if (result != 0)
    {
        return result;
    }

    result = D_INTERNAL_MARIADB_UNKNOWN_ERROR;

    for (size_t i = 0u;
         ( (text) &&
           (i < count) );
         ++i)
    {
        if (strcmp(text,
                   dj_internal_mariadb_isolation_names[i]) == 0)
        {
            *_level = (enum dj_mariadb_isolation)i;
            result  = 0;
        }
    }

    free(text);

    return result;
}

// 2.3    Lock waits
//------------------------------------------------------------------------------
/*
d_mariadb_set_next_isolation_level
  SET TRANSACTION without SESSION or GLOBAL, which the server applies to the
next transaction and then forgets.
*/
int
d_mariadb_set_next_isolation_level(
    struct dj_mariadb*        _db,
    enum dj_mariadb_isolation _level
)
{
    static const char* const levels[] =
    {
        "READ UNCOMMITTED",
        "READ COMMITTED",
        "REPEATABLE READ",
        "SERIALIZABLE"
    };

    // parameter validation
    if ( (!_db) ||
         ((unsigned)_level >= (sizeof(levels) / sizeof(levels[0]))) )
    {
        return D_DB_INVALID_ARGUMENT;
    }

    return d_internal_mariadb_run(_db,
                                  NULL,
                                  "SET TRANSACTION ISOLATION LEVEL %s",
                                  levels[_level]);
}

/*
d_mariadb_set_lock_wait_timeout
  The servers would take 0 and clamp it, with only a warning to say so; the
layer refuses it, and anything past MySQL's ceiling, itself.
*/
int
d_mariadb_set_lock_wait_timeout(
    struct dj_mariadb* _db,
    unsigned           _seconds
)
{
    // parameter validation
    if ( (!_db)            ||
         (_seconds == 0u)  ||
         (_seconds > D_INTERNAL_MARIADB_LOCK_WAIT_MAX) )
    {
        return D_DB_INVALID_ARGUMENT;
    }

    return d_internal_mariadb_run(_db,
                                  NULL,
                                  "SET SESSION innodb_lock_wait_timeout = %u",
                                  _seconds);
}

/*
d_mariadb_get_lock_wait_timeout
  The session's value, which both servers keep within an unsigned's range.
*/
int
d_mariadb_get_lock_wait_timeout(
    struct dj_mariadb* _db,
    unsigned*          _seconds
)
{
    int64_t value = 0;

    // parameter validation
    if ( (!_db) ||
         (!_seconds) )
    {
        return D_DB_INVALID_ARGUMENT;
    }

    const int result = d_internal_mariadb_query_int64(
                           _db,
                           &value,
                           "SELECT @@SESSION.innodb_lock_wait_timeout");

    // a value an unsigned holds, or none
    if (result != 0)
    {
        return result;
    }

    if ( (value < 0) ||
         (value > (int64_t)D_INTERNAL_MARIADB_LOCK_WAIT_MAX) )
    {
        return D_INTERNAL_MARIADB_UNKNOWN_ERROR;
    }

    *_seconds = (unsigned)value;

    return 0;
}


//==============================================================================
// 3.  SESSION SETTINGS
//==============================================================================

// 3.1    Character set
//------------------------------------------------------------------------------
/*
d_mariadb_set_charset
  mysql_set_character_set, which sets the session's character set and the
client's together, so values are escaped for the new one; SET NAMES would
change only the session's. Its SET NAMES is a query, which takes the query
attributes set for the next one.
*/
int
d_mariadb_set_charset(
    struct dj_mariadb* _db,
    const char*        _charset
)
{
    // parameter validation
    if ( (!_db) ||
         (!d_internal_mariadb_name_ok(_charset)) )
    {
        return D_DB_INVALID_ARGUMENT;
    }

    const int idle = d_internal_mariadb_idle(_db);

    // nothing is sent while a statement's rows are still arriving
    if (idle != 0)
    {
        return idle;
    }

    const int result = (mysql_set_character_set(_db->native,
                                                _charset) == 0)
                           ? 0
                           : (int)mysql_errno(_db->native);

    d_internal_mariadb_attributes_sent(_db);
    d_internal_mariadb_replied(_db,
                               (result == 0));

    return result;
}

/*
d_mariadb_get_charset
  The client's record of it, copied, which needs no statement.
*/
int
d_mariadb_get_charset(
    struct dj_mariadb* _db,
    char**             _charset
)
{
    // parameter validation
    if ( (!_db) ||
         (!_charset) )
    {
        return D_DB_INVALID_ARGUMENT;
    }

    const char* const name   = mysql_character_set_name(_db->native);
    const size_t      length = (name) ? strlen(name) : 0u;
    char* const       copy   = (char*)malloc(length + 1u);

    // the copy is the caller's
    if (!copy)
    {
        return D_INTERNAL_MARIADB_OUT_OF_MEMORY;
    }

    memcpy(copy,
           (name) ? name : "",
           length + 1u);
    *_charset = copy;

    return 0;
}

// 3.2    Time zone
//------------------------------------------------------------------------------
/*
d_mariadb_set_time_zone
  SET SESSION time_zone, the zone quoted as a value.
*/
int
d_mariadb_set_time_zone(
    struct dj_mariadb* _db,
    const char*        _zone
)
{
    return d_internal_mariadb_set_text(_db,
                                       "time_zone",
                                       _zone);
}

/*
d_mariadb_get_time_zone
  @@SESSION.time_zone.
*/
int
d_mariadb_get_time_zone(
    struct dj_mariadb* _db,
    char**             _zone
)
{
    return d_internal_mariadb_get_text(_db,
                                       "time_zone",
                                       _zone);
}

// 3.3    SQL mode
//------------------------------------------------------------------------------
/*
d_mariadb_set_sql_mode
  SET SESSION sql_mode. The server's reply tells the client whether
NO_BACKSLASH_ESCAPES is now on, and its escaping follows.
*/
int
d_mariadb_set_sql_mode(
    struct dj_mariadb* _db,
    const char*        _mode
)
{
    return d_internal_mariadb_set_text(_db,
                                       "sql_mode",
                                       _mode);
}

/*
d_mariadb_get_sql_mode
  @@SESSION.sql_mode.
*/
int
d_mariadb_get_sql_mode(
    struct dj_mariadb* _db,
    char**             _mode
)
{
    return d_internal_mariadb_get_text(_db,
                                       "sql_mode",
                                       _mode);
}


//==============================================================================
// 4.  ANY VARIABLE
//==============================================================================

// 4.1    Setting and getting
//------------------------------------------------------------------------------
/*
d_mariadb_set_variable
  The name is checked for a variable's shape, and written as it is; the
value is the caller's SQL.
*/
int
d_mariadb_set_variable(
    struct dj_mariadb* _db,
    const char*        _name,
    const char*        _value
)
{
    // parameter validation
    if ( (!_db)                                    ||
         (!d_internal_mariadb_variable_ok(_name))  ||
         (!_value) )
    {
        return D_DB_INVALID_ARGUMENT;
    }

    return d_internal_mariadb_run(_db,
                                  NULL,
                                  "SET SESSION %s = %s",
                                  _name,
                                  _value);
}

/*
d_mariadb_get_variable
  @@SESSION.name, the name checked as for d_mariadb_set_variable.
*/
int
d_mariadb_get_variable(
    struct dj_mariadb* _db,
    const char*        _name,
    char**             _value
)
{
    // parameter validation
    if (!d_internal_mariadb_variable_ok(_name))
    {
        return D_DB_INVALID_ARGUMENT;
    }

    return d_internal_mariadb_get_text(_db,
                                       _name,
                                       _value);
}


//==============================================================================
// 5.  SESSION STATE
//==============================================================================

// 5.1    Changes reported
//------------------------------------------------------------------------------
/*
d_mariadb_session_track
  The client's record, entry by entry, where it is the reply to the layer's
last command; none otherwise. Each entry is the client's bytes and length,
terminated in a scratch buffer before the list copies it. The kinds number
as the protocol's, which both clients' enum_session_state_type follows.
*/
int
d_mariadb_session_track(
    struct dj_mariadb*      _db,
    enum dj_mariadb_track   _kind,
    struct dj_db_name_list* _entries
)
{
    // parameter validation
    if ( (!_db)       ||
         (!_entries)  ||
         ((unsigned)_kind >
          (unsigned)D_MARIADB_TRACK_TRANSACTION_STATE) )
    {
        return D_DB_INVALID_ARGUMENT;
    }

    // a server, or a client, without session tracking
    if (!d_mariadb_supports(_db,
                            D_MARIADB_FEATURE_SESSION_TRACKING))
    {
        return D_DB_UNSUPPORTED;
    }

#if (D_INTERNAL_MARIADB_SESSION_TRACK == 1)
    struct dj_internal_db_names builder =
    {
        { NULL, 0u, 0u }, { NULL, 0u, 0u }, 0u
    };
    struct dj_internal_db_buffer        entry  = { NULL, 0u, 0u };
    const enum enum_session_state_type type   =
        (enum enum_session_state_type)_kind;
    const char*                        data   = NULL;
    size_t                             length = 0u;
    bool                               ok     = true;

    // each entry of the reply's, where the reply carried them
    for (int more = (_db->tracked)
                        ? mysql_session_track_get_first(_db->native,
                                                        type,
                                                        &data,
                                                        &length)
                        : 1;
         ( (ok) &&
           (more == 0) );
         more = mysql_session_track_get_next(_db->native,
                                             type,
                                             &data,
                                             &length))
    {
        entry.length = 0u;
        ok           = ( (d_internal_db_buffer_append(&entry,
                                                      data,
                                                      (data) ? length
                                                             : 0u))  &&
                         (d_internal_db_buffer_append(&entry,
                                                      "",
                                                      1u))           &&
                         (d_internal_db_names_add(&builder,
                                                  entry.data)) );
    }

    d_internal_db_buffer_release(&entry);

    // finishing releases the builder whether it succeeds or not
    if (!ok)
    {
        d_internal_db_names_release(&builder);

        return D_INTERNAL_MARIADB_OUT_OF_MEMORY;
    }

    return (d_internal_db_names_finish(&builder,
                                       _entries))
               ? 0
               : D_INTERNAL_MARIADB_OUT_OF_MEMORY;
#else
    return D_DB_UNSUPPORTED;
#endif  // D_INTERNAL_MARIADB_SESSION_TRACK
}

#else


//==============================================================================
// WITHOUT A CLIENT
//==============================================================================
// Built as stubs (D_CFG_MARIADB 0), each function reports what a build without
// a client library can: D_DB_UNSUPPORTED, or false, 0 or NULL where it cannot
// fail. An answer a function promises even on failure is still written.

/*
d_mariadb_set_autocommit
  Without a client, D_DB_UNSUPPORTED.
*/
int
d_mariadb_set_autocommit(
    struct dj_mariadb* _db,
    bool               _enabled
)
{
    (void)_db;
    (void)_enabled;

    return D_DB_UNSUPPORTED;
}

/*
d_mariadb_get_autocommit
  Without a client, D_DB_UNSUPPORTED.
*/
int
d_mariadb_get_autocommit(
    struct dj_mariadb* _db,
    bool*              _enabled
)
{
    (void)_db;
    (void)_enabled;

    return D_DB_UNSUPPORTED;
}

/*
d_mariadb_set_isolation_level
  Without a client, D_DB_UNSUPPORTED.
*/
int
d_mariadb_set_isolation_level(
    struct dj_mariadb*        _db,
    enum dj_mariadb_isolation _level
)
{
    (void)_db;
    (void)_level;

    return D_DB_UNSUPPORTED;
}

/*
d_mariadb_get_isolation_level
  Without a client, D_DB_UNSUPPORTED.
*/
int
d_mariadb_get_isolation_level(
    struct dj_mariadb*         _db,
    enum dj_mariadb_isolation* _level
)
{
    (void)_db;
    (void)_level;

    return D_DB_UNSUPPORTED;
}

/*
d_mariadb_set_next_isolation_level
  Without a client, D_DB_UNSUPPORTED.
*/
int
d_mariadb_set_next_isolation_level(
    struct dj_mariadb*        _db,
    enum dj_mariadb_isolation _level
)
{
    (void)_db;
    (void)_level;

    return D_DB_UNSUPPORTED;
}

/*
d_mariadb_set_lock_wait_timeout
  Without a client, D_DB_UNSUPPORTED.
*/
int
d_mariadb_set_lock_wait_timeout(
    struct dj_mariadb* _db,
    unsigned           _seconds
)
{
    (void)_db;
    (void)_seconds;

    return D_DB_UNSUPPORTED;
}

/*
d_mariadb_get_lock_wait_timeout
  Without a client, D_DB_UNSUPPORTED.
*/
int
d_mariadb_get_lock_wait_timeout(
    struct dj_mariadb* _db,
    unsigned*          _seconds
)
{
    (void)_db;
    (void)_seconds;

    return D_DB_UNSUPPORTED;
}

/*
d_mariadb_set_charset
  Without a client, D_DB_UNSUPPORTED.
*/
int
d_mariadb_set_charset(
    struct dj_mariadb* _db,
    const char*        _charset
)
{
    (void)_db;
    (void)_charset;

    return D_DB_UNSUPPORTED;
}

/*
d_mariadb_get_charset
  Without a client, D_DB_UNSUPPORTED.
*/
int
d_mariadb_get_charset(
    struct dj_mariadb* _db,
    char**             _charset
)
{
    (void)_db;
    (void)_charset;

    return D_DB_UNSUPPORTED;
}

/*
d_mariadb_set_time_zone
  Without a client, D_DB_UNSUPPORTED.
*/
int
d_mariadb_set_time_zone(
    struct dj_mariadb* _db,
    const char*        _zone
)
{
    (void)_db;
    (void)_zone;

    return D_DB_UNSUPPORTED;
}

/*
d_mariadb_get_time_zone
  Without a client, D_DB_UNSUPPORTED.
*/
int
d_mariadb_get_time_zone(
    struct dj_mariadb* _db,
    char**             _zone
)
{
    (void)_db;
    (void)_zone;

    return D_DB_UNSUPPORTED;
}

/*
d_mariadb_set_sql_mode
  Without a client, D_DB_UNSUPPORTED.
*/
int
d_mariadb_set_sql_mode(
    struct dj_mariadb* _db,
    const char*        _mode
)
{
    (void)_db;
    (void)_mode;

    return D_DB_UNSUPPORTED;
}

/*
d_mariadb_get_sql_mode
  Without a client, D_DB_UNSUPPORTED.
*/
int
d_mariadb_get_sql_mode(
    struct dj_mariadb* _db,
    char**             _mode
)
{
    (void)_db;
    (void)_mode;

    return D_DB_UNSUPPORTED;
}

/*
d_mariadb_set_variable
  Without a client, D_DB_UNSUPPORTED.
*/
int
d_mariadb_set_variable(
    struct dj_mariadb* _db,
    const char*        _name,
    const char*        _value
)
{
    (void)_db;
    (void)_name;
    (void)_value;

    return D_DB_UNSUPPORTED;
}

/*
d_mariadb_get_variable
  Without a client, D_DB_UNSUPPORTED.
*/
int
d_mariadb_get_variable(
    struct dj_mariadb* _db,
    const char*        _name,
    char**             _value
)
{
    (void)_db;
    (void)_name;
    (void)_value;

    return D_DB_UNSUPPORTED;
}

/*
d_mariadb_session_track
  Without a client, D_DB_UNSUPPORTED, and nothing written.
*/
int
d_mariadb_session_track(
    struct dj_mariadb*      _db,
    enum dj_mariadb_track   _kind,
    struct dj_db_name_list* _entries
)
{
    (void)_db;
    (void)_kind;
    (void)_entries;

    return D_DB_UNSUPPORTED;
}


#endif  // D_INTERNAL_MARIADB
