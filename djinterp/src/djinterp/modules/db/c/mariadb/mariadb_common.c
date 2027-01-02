/*******************************************************************************
* djinterp [db]                                                 mariadb_common.c
*
* Implementation of mariadb_common.h.
*   What a server can do is decided by its flavor and version, which the
* handle read from the server's version string when it was made: no request
* is sent to answer d_mariadb_supports. The client library's own answers come
* from the library loaded at run time.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/db/c/mariadb/mariadb_common.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.12
*                                                            revised: 2026.12.30
*******************************************************************************/
// D_INTERNAL_MARIADB_SOURCE
//   macro: this file is one of the MariaDB layer's own sources, for which
// cfg_mariadb_common.h has env include mysql.h; it precedes every include.
#define D_INTERNAL_MARIADB_SOURCE 1

#include "../../../../../../inc/djinterp/modules/db/c/mariadb/mariadb_common.h"  // corresponding header
// std
#include <stddef.h>  // size_t, NULL
#include <string.h>  // strcmp, strncmp
// djinterp
#include "../../../../../../inc/djinterp/modules/db/c/db_common.h"  // d_db_status_message
#include "../../../../../../inc/djinterp/modules/db/config/c/mariadb/cfg_mariadb_common.h"  // D_INTERNAL_MARIADB
#include "./mariadb_internal.h"  // mysql.h, the floor, the plumbing
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // int32_t

#if (D_INTERNAL_MARIADB == 1)


//==============================================================================
// FILE-LOCAL DEFINITIONS
//==============================================================================

// dj_internal_mariadb_feature_need
//   struct: the releases that brought one feature to each server.
struct dj_internal_mariadb_feature_need
{
    enum dj_mariadb_feature feature;        // the feature
    unsigned long          mysql_since;    // MySQL's first release with it,
                                           // or 0 for none yet
    unsigned long          mariadb_since;  // MariaDB's, likewise
};

// dj_internal_mariadb_feature_needs
//   table: every feature, and the releases, numbered MAJOR*10000 +
// MINOR*100 + PATCH, that introduced it, as mariadb_common.h lists them.
static const struct dj_internal_mariadb_feature_need
dj_internal_mariadb_feature_needs[] =
{
    { D_MARIADB_FEATURE_CTE,                 80001ul, 100202ul },
    { D_MARIADB_FEATURE_WINDOW_FUNCTIONS,    80002ul, 100200ul },
    { D_MARIADB_FEATURE_CHECK_CONSTRAINTS,   80016ul, 100201ul },
    { D_MARIADB_FEATURE_JSON,                50708ul, 100207ul },
    { D_MARIADB_FEATURE_RENAME_COLUMN,       80003ul, 100502ul },
    { D_MARIADB_FEATURE_INVISIBLE_COLUMNS,   80023ul, 100303ul },
    { D_MARIADB_FEATURE_EXPRESSION_DEFAULTS, 80013ul, 100201ul },
    { D_MARIADB_FEATURE_DESCENDING_INDEXES,  80001ul, 100801ul },
    { D_MARIADB_FEATURE_RETURNING,           0ul,     100500ul },
    { D_MARIADB_FEATURE_SEQUENCES,           0ul,     100300ul },
    { D_MARIADB_FEATURE_SYSTEM_VERSIONING,   0ul,     100304ul },
    { D_MARIADB_FEATURE_INET6,               0ul,     100500ul },
    { D_MARIADB_FEATURE_UUID,                0ul,     100700ul },
    { D_MARIADB_FEATURE_BINARY_JSON,         50708ul, 0ul      },
    { D_MARIADB_FEATURE_LATERAL_DERIVED,     80014ul, 0ul      },
    { D_MARIADB_FEATURE_ROLES,               80000ul, 100005ul },
    { D_MARIADB_FEATURE_ATOMIC_DDL,          80000ul, 100601ul },
    { D_MARIADB_FEATURE_GALERA,              0ul,     100100ul },
    { D_MARIADB_FEATURE_X_PROTOCOL,          50712ul, 0ul      },
    { D_MARIADB_FEATURE_GROUP_REPLICATION,   50717ul, 0ul      },
    { D_MARIADB_FEATURE_RESET_CONNECTION,    50703ul, 100204ul },
    { D_MARIADB_FEATURE_SESSION_TRACKING,    50704ul, 100202ul },
    { D_MARIADB_FEATURE_QUERY_ATTRIBUTES,    80023ul, 0ul      }
};

/*
d_internal_mariadb_client_has
  Whether the client the layer was built with has the call a feature of the
client's needs (mariadb_internal.h, section 1.2); every other feature is the
server's alone.
*/
static bool
d_internal_mariadb_client_has(
    enum dj_mariadb_feature _feature
)
{
    switch (_feature)
    {
        case D_MARIADB_FEATURE_RESET_CONNECTION:
            return (D_INTERNAL_MARIADB_RESET == 1);

        case D_MARIADB_FEATURE_SESSION_TRACKING:
            return (D_INTERNAL_MARIADB_SESSION_TRACK == 1);

        case D_MARIADB_FEATURE_QUERY_ATTRIBUTES:
            return (D_INTERNAL_MARIADB_QUERY_ATTRIBUTES == 1);

        default:
            break;
    }

    return true;
}


//==============================================================================
// 2.  LIBRARY
//==============================================================================

// 2.1    Client
//------------------------------------------------------------------------------
/*
d_mariadb_client_version
  The loaded library's own string: Connector/C's version (3.3.17, say),
or libmysqlclient's, which is its server release (8.0.46).
*/
const char*
d_mariadb_client_version(void)
{
    return mysql_get_client_info();
}

/*
d_mariadb_client_version_number
  The loaded library's own number, as its string reads.
*/
unsigned long
d_mariadb_client_version_number(void)
{
    return mysql_get_client_version();
}

/*
d_mariadb_client_is_mariadb
  Decided when the layer was compiled, by the header env found: the two
clients' libraries are not interchangeable at run time.
*/
bool
d_mariadb_client_is_mariadb(void)
{
    return (D_ENV_MYSQL_COMMON_IS_MARIADB != 0);
}

#if (D_INTERNAL_MARIADB_TLS_LIBRARY == 1)

/*
d_mariadb_client_nonblocking_tls
  Both answers are the library's at run time, which need not be the one the
layer was compiled against: its number, then its TLS library's name, which
Schannel's build gives as "Schannel" (schannel.c's tls_library_version) and
a build without TLS as "Off", which has no TLS to pass by.
*/
bool
d_mariadb_client_nonblocking_tls(void)
{
    const unsigned long version = mysql_get_client_version();
    const char*         library = NULL;

    // one path for both, from 3.4.10
    if (version >= D_INTERNAL_MARIADB_ASYNC_TLS_SINCE)
    {
        return true;
    }

    // a library the client cannot name: as one without Schannel
    if ( (mariadb_get_infov(NULL,
                            MARIADB_TLS_LIBRARY,
                            &library) != 0) ||
         (!library) )
    {
        return (version >= D_INTERNAL_MARIADB_ASYNC_ANY_TLS_SINCE);
    }

    // Schannel before 3.4.10, any TLS before 3.0.4
    return ( (strcmp(library,
                     "Off") == 0) ||
             ( (strncmp(library,
                        "Schannel",
                        8u) != 0) &&
               (version >= D_INTERNAL_MARIADB_ASYNC_ANY_TLS_SINCE) ) );
}

#else

/*
d_mariadb_client_nonblocking_tls
  A client without Schannel carries TLS as it carries anything else, where
it has calls that do not block at all.
*/
bool
d_mariadb_client_nonblocking_tls(void)
{
    return (D_INTERNAL_MARIADB_ASYNC != 0);
}

#endif  // D_INTERNAL_MARIADB_TLS_LIBRARY

// 2.2    Result messages
//------------------------------------------------------------------------------
/*
d_mariadb_result_message
  A client or server error's text lives with the connection that met it, so
only d_mariadb_error_message can give it; this says so, save for the four
numbers the layer returns itself, which have no text there.
*/
const char*
d_mariadb_result_message(
    int _result
)
{
    // the layer's own results, in db_common.h's words
    if (_result <= 0)
    {
        const char* const message = d_db_status_message(_result);

        return (message) ? message : "unknown result";
    }

    switch (_result)
    {
        case D_INTERNAL_MARIADB_UNKNOWN_ERROR:
            return "the server reported a failure without an error number";

        case D_INTERNAL_MARIADB_OUT_OF_MEMORY:
            return "out of memory";

        case D_INTERNAL_MARIADB_INVALID_PARAMETER:
            return "the statement has no parameter of that number";

        case D_INTERNAL_MARIADB_OUT_OF_SYNC:
            return "a statement's run holds the connection, its rows still "
                   "arriving";

        default:
            break;
    }

    return "a client or server error, which d_mariadb_error_message "
           "describes";
}


//==============================================================================
// 3.  SERVERS
//==============================================================================

// 3.1    Versions
//------------------------------------------------------------------------------
/*
d_mariadb_server_flavor
  Read when the handle was made.
*/
enum dj_mariadb_flavor
d_mariadb_server_flavor(
    const struct dj_mariadb* _db
)
{
    return (_db) ? _db->flavor : D_MARIADB_FLAVOR_UNKNOWN;
}

/*
d_mariadb_server_version
  The client's copy of what the server sent; Connector/C strips MariaDB's
"5.5.5-" from it, and libmysqlclient does not.
*/
const char*
d_mariadb_server_version(
    const struct dj_mariadb* _db
)
{
    return (_db) ? mysql_get_server_info(_db->native) : NULL;
}

/*
d_mariadb_server_version_number
  Read when the handle was made, past MariaDB's disguise, where
mysql_get_server_version under libmysqlclient answers 50505.
*/
unsigned long
d_mariadb_server_version_number(
    const struct dj_mariadb* _db
)
{
    return (_db) ? _db->version : 0ul;
}

/*
d_mariadb_server_at_least
  The version is taken apart and compared a part at a time, so no argument,
however large, can overflow an encoded number.
*/
bool
d_mariadb_server_at_least(
    const struct dj_mariadb* _db,
    enum dj_mariadb_flavor   _flavor,
    unsigned                 _major,
    unsigned                 _minor,
    unsigned                 _patch
)
{
    // a server of that flavor, known
    if ( (!_db)                                 ||
         (_flavor == D_MARIADB_FLAVOR_UNKNOWN)  ||
         (_db->flavor != _flavor) )
    {
        return false;
    }

    const unsigned long major = _db->version / 10000ul;
    const unsigned long minor = (_db->version / 100ul) % 100ul;

    // the first part that differs decides
    if (major != _major)
    {
        return (major > _major);
    }

    if (minor != _minor)
    {
        return (minor > _minor);
    }

    return ((_db->version % 100ul) >= _patch);
}

// 3.2    Features
//------------------------------------------------------------------------------
/*
d_mariadb_supports
  The feature's row names a release for each flavor, 0 where the flavor has
none; a server of unknown flavor supports nothing, and a value outside the
table is no feature. A call the client lacks is no feature, whatever the
server.
*/
bool
d_mariadb_supports(
    const struct dj_mariadb* _db,
    enum dj_mariadb_feature  _feature
)
{
    const size_t count = sizeof(dj_internal_mariadb_feature_needs) /
                         sizeof(dj_internal_mariadb_feature_needs[0]);

    // no server, or no call, no feature
    if ( (!_db) ||
         (!d_internal_mariadb_client_has(_feature)) )
    {
        return false;
    }

    for (size_t i = 0u; i < count; ++i)
    {
        const struct dj_internal_mariadb_feature_need* const need =
            &dj_internal_mariadb_feature_needs[i];

        // the feature's row decides
        if (need->feature == _feature)
        {
            const unsigned long since =
                (_db->flavor == D_MARIADB_FLAVOR_MARIADB) ? need->mariadb_since
                : (_db->flavor == D_MARIADB_FLAVOR_MYSQL) ? need->mysql_since
                                                          : 0ul;

            return ( (since != 0ul) &&
                     (_db->version >= since) );
        }
    }

    return false;
}


//==============================================================================
// 4.  HANDLES
//==============================================================================

// 4.1    The client's handle
//------------------------------------------------------------------------------
/*
d_mariadb_native
  The MYSQL* inside, as void* because no public header can name it.
*/
void*
d_mariadb_native(
    struct dj_mariadb* _db
)
{
    return (_db) ? (void*)_db->native : NULL;
}

// 4.2    Errors
//------------------------------------------------------------------------------
/*
d_mariadb_error_code
  The client's record of the last call on the connection.
*/
unsigned
d_mariadb_error_code(
    const struct dj_mariadb* _db
)
{
    return (_db) ? mysql_errno(_db->native) : 0u;
}

/*
d_mariadb_error_message
  As d_mariadb_error_code, in words; the client's buffer, valid until the
next call on the connection.
*/
const char*
d_mariadb_error_message(
    const struct dj_mariadb* _db
)
{
    return (_db) ? mysql_error(_db->native) : "";
}

/*
d_mariadb_sqlstate
  As d_mariadb_error_code, as an SQLSTATE.
*/
const char*
d_mariadb_sqlstate(
    const struct dj_mariadb* _db
)
{
    return (_db) ? mysql_sqlstate(_db->native) : "";
}

#else


//==============================================================================
// WITHOUT A CLIENT
//==============================================================================
// Built as stubs (D_CFG_MARIADB 0), each function reports what a build without
// a client library can: D_DB_UNSUPPORTED, or false, 0 or NULL where it cannot
// fail. An answer a function promises even on failure is still written.

/*
d_mariadb_client_version
  Without a client there is no version: the empty string, never NULL.
*/
const char*
d_mariadb_client_version(void)
{
    return "";
}

/*
d_mariadb_client_version_number
  Without a client the version is 0, below every release.
*/
unsigned long
d_mariadb_client_version_number(void)
{
    return 0ul;
}

/*
d_mariadb_client_is_mariadb
  Without a client, false.
*/
bool
d_mariadb_client_is_mariadb(void)
{
    return false;
}

/*
d_mariadb_client_nonblocking_tls
  Without a client, false.
*/
bool
d_mariadb_client_nonblocking_tls(void)
{
    return false;
}

/*
d_mariadb_result_message
  Without a client only the layer's own results occur; this build's
D_DB_UNSUPPORTED says why, and any other value is unknown.
*/
const char*
d_mariadb_result_message(
    int _result
)
{
    const char* const message = d_db_status_message(_result);

    // the build, not the server, is what cannot
    if (_result == D_DB_UNSUPPORTED)
    {
        return "this build of the MariaDB layer has no client library";
    }

    return (message) ? message : "unknown result";
}

/*
d_mariadb_server_flavor
  Without a client no server is reached.
*/
enum dj_mariadb_flavor
d_mariadb_server_flavor(
    const struct dj_mariadb* _db
)
{
    (void)_db;

    return D_MARIADB_FLAVOR_UNKNOWN;
}

/*
d_mariadb_server_version
  Without a client, NULL.
*/
const char*
d_mariadb_server_version(
    const struct dj_mariadb* _db
)
{
    (void)_db;

    return NULL;
}

/*
d_mariadb_server_version_number
  Without a client the version is 0, below every release.
*/
unsigned long
d_mariadb_server_version_number(
    const struct dj_mariadb* _db
)
{
    (void)_db;

    return 0ul;
}

/*
d_mariadb_server_at_least
  Without a client, false.
*/
bool
d_mariadb_server_at_least(
    const struct dj_mariadb* _db,
    enum dj_mariadb_flavor   _flavor,
    unsigned                 _major,
    unsigned                 _minor,
    unsigned                 _patch
)
{
    (void)_db;
    (void)_flavor;
    (void)_major;
    (void)_minor;
    (void)_patch;

    return false;
}

/*
d_mariadb_supports
  Without a client, false.
*/
bool
d_mariadb_supports(
    const struct dj_mariadb* _db,
    enum dj_mariadb_feature  _feature
)
{
    (void)_db;
    (void)_feature;

    return false;
}

/*
d_mariadb_native
  Without a client, NULL.
*/
void*
d_mariadb_native(
    struct dj_mariadb* _db
)
{
    (void)_db;

    return NULL;
}

/*
d_mariadb_error_code
  Without a client there is nothing to count: 0.
*/
unsigned
d_mariadb_error_code(
    const struct dj_mariadb* _db
)
{
    (void)_db;

    return 0u;
}

/*
d_mariadb_error_message
  Without a client there is no error to describe: the empty string.
*/
const char*
d_mariadb_error_message(
    const struct dj_mariadb* _db
)
{
    (void)_db;

    return "";
}

/*
d_mariadb_sqlstate
  Without a client there is no error to describe: the empty string.
*/
const char*
d_mariadb_sqlstate(
    const struct dj_mariadb* _db
)
{
    (void)_db;

    return "";
}

#endif  // D_INTERNAL_MARIADB


//==============================================================================
// KINDS, IN EVERY BUILD
//==============================================================================
// Error numbers are the documented ones, written out here, so that the layer
// built without a client sorts them too.

// 4.3    Kinds
//------------------------------------------------------------------------------
// dj_internal_mariadb_kind, dj_internal_mariadb_kind_user
//   state: the function the program set to sort MariaDB's and MySQL's
// results, and what it gave with it; none, to use the default. The
// process's: set before the first connection, and read on any thread.
static dj_db_kind_fn dj_internal_mariadb_kind      = NULL;
static void*         dj_internal_mariadb_kind_user = NULL;

/*
d_mariadb_kind_set
  NULL sets the default again, and drops what came with the old function.
*/
void
d_mariadb_kind_set(
    dj_db_kind_fn _fn,
    void*         _user
)
{
    dj_internal_mariadb_kind      = _fn;
    dj_internal_mariadb_kind_user = (_fn) ? _user : NULL;

    return;
}

/*
d_mariadb_kind
  Success and the layer's own negative results are no failure of the
server's or the client's, so no function sorts them. An empty SQLSTATE, or
"00000", is none.
*/
enum dj_db_vendor_kind
d_mariadb_kind(
    const struct dj_mariadb* _db,
    int32_t                  _result
)
{
    const char* sqlstate = NULL;

    // not a failure: success, or the layer's own
    if (_result <= 0)
    {
        return D_DB_VENDOR_KIND_NONE;
    }

    if (_db)
    {
        sqlstate = d_mariadb_sqlstate(_db);

        if ( (!sqlstate)            ||
             (sqlstate[0] == '\0')  ||
             (strcmp(sqlstate,
                     "00000") == 0) )
        {
            sqlstate = NULL;
        }
    }

    return (dj_internal_mariadb_kind)
               ? dj_internal_mariadb_kind(_result,
                                          sqlstate,
                                          dj_internal_mariadb_kind_user)
               : d_mariadb_kind_default(_result,
                                        sqlstate,
                                        NULL);
}

// dj_internal_mariadb_kind_number
//   struct: an error number the servers and Connector/C share, and the kind
// d_mariadb_kind_default sorts it to.
struct dj_internal_mariadb_kind_number
{
    int32_t                number;  // the error number
    enum dj_db_vendor_kind kind;    // its kind
};

// dj_internal_mariadb_kind_numbers
//   table: the numbers d_mariadb_kind_default knows, by kind.
static const struct dj_internal_mariadb_kind_number
dj_internal_mariadb_kind_numbers[] =
{
    // a connection refused, lost or out of room
    { 1040, D_DB_VENDOR_KIND_CONNECTION },  // too many connections
    { 1053, D_DB_VENDOR_KIND_CONNECTION },  // server shutting down
    { 1152, D_DB_VENDOR_KIND_CONNECTION },  // connection aborted
    { 1184, D_DB_VENDOR_KIND_CONNECTION },  // new connection aborted
    { 1203, D_DB_VENDOR_KIND_CONNECTION },  // the user's connections
    { 2001, D_DB_VENDOR_KIND_CONNECTION },  // no socket
    { 2002, D_DB_VENDOR_KIND_CONNECTION },  // no local server
    { 2003, D_DB_VENDOR_KIND_CONNECTION },  // no server at the host
    { 2005, D_DB_VENDOR_KIND_CONNECTION },  // unknown host
    { 2006, D_DB_VENDOR_KIND_CONNECTION },  // server gone away
    { 2012, D_DB_VENDOR_KIND_CONNECTION },  // handshake failed
    { 2013, D_DB_VENDOR_KIND_CONNECTION },  // connection lost
    { 2026, D_DB_VENDOR_KIND_CONNECTION },  // TLS failed
    // who the client is
    { 1045, D_DB_VENDOR_KIND_AUTH },        // access denied
    { 1130, D_DB_VENDOR_KIND_AUTH },        // host not allowed
    { 1251, D_DB_VENDOR_KIND_AUTH },        // auth protocol
    { 1698, D_DB_VENDOR_KIND_AUTH },        // access denied, no password
    { 1820, D_DB_VENDOR_KIND_AUTH },        // password must be reset
    { 1862, D_DB_VENDOR_KIND_AUTH },        // password expired
    { 2059, D_DB_VENDOR_KIND_AUTH },        // auth plugin not loaded
    { 2061, D_DB_VENDOR_KIND_AUTH },        // auth failed
    // what the client, accepted, may not do: a privilege is missing
    { 1044, D_DB_VENDOR_KIND_DENIED },      // no access to the database
    { 1095, D_DB_VENDOR_KIND_DENIED },      // not the thread's owner
    { 1131, D_DB_VENDOR_KIND_DENIED },      // anonymous: no passwords
    { 1132, D_DB_VENDOR_KIND_DENIED },      // others' passwords
    { 1142, D_DB_VENDOR_KIND_DENIED },      // command denied
    { 1143, D_DB_VENDOR_KIND_DENIED },      // column denied
    { 1211, D_DB_VENDOR_KIND_DENIED },      // may not create users
    { 1227, D_DB_VENDOR_KIND_DENIED },      // privilege needed
    { 1370, D_DB_VENDOR_KIND_DENIED },      // routine denied
    { 1410, D_DB_VENDOR_KIND_DENIED },      // may not GRANT a new user
    // a key, a check, a NOT NULL, or what is already there
    { 1007, D_DB_VENDOR_KIND_CONSTRAINT },  // database exists
    { 1022, D_DB_VENDOR_KIND_CONSTRAINT },  // duplicate key
    { 1048, D_DB_VENDOR_KIND_CONSTRAINT },  // column cannot be null
    { 1050, D_DB_VENDOR_KIND_CONSTRAINT },  // table exists
    { 1060, D_DB_VENDOR_KIND_CONSTRAINT },  // duplicate column
    { 1061, D_DB_VENDOR_KIND_CONSTRAINT },  // duplicate key name
    { 1062, D_DB_VENDOR_KIND_CONSTRAINT },  // duplicate entry
    { 1169, D_DB_VENDOR_KIND_CONSTRAINT },  // duplicate unique
    { 1216, D_DB_VENDOR_KIND_CONSTRAINT },  // no parent row
    { 1217, D_DB_VENDOR_KIND_CONSTRAINT },  // a child row
    { 1364, D_DB_VENDOR_KIND_CONSTRAINT },  // no default value
    { 1451, D_DB_VENDOR_KIND_CONSTRAINT },  // a child row: foreign key
    { 1452, D_DB_VENDOR_KIND_CONSTRAINT },  // no parent: foreign key
    { 1557, D_DB_VENDOR_KIND_CONSTRAINT },  // duplicate, foreign key
    { 1586, D_DB_VENDOR_KIND_CONSTRAINT },  // duplicate entry
    { 3819, D_DB_VENDOR_KIND_CONSTRAINT },  // check violated (MySQL)
    { 4025, D_DB_VENDOR_KIND_CONSTRAINT },  // CONSTRAINT failed
    // the statement does not parse
    { 1064, D_DB_VENDOR_KIND_SYNTAX },      // syntax error
    { 1065, D_DB_VENDOR_KIND_SYNTAX },      // empty query
    { 1149, D_DB_VENDOR_KIND_SYNTAX },      // syntax error
    // what is not there
    { 1049, D_DB_VENDOR_KIND_NOT_FOUND },   // unknown database
    { 1051, D_DB_VENDOR_KIND_NOT_FOUND },   // unknown table
    { 1054, D_DB_VENDOR_KIND_NOT_FOUND },   // unknown column
    { 1091, D_DB_VENDOR_KIND_NOT_FOUND },   // cannot drop: no such
    { 1109, D_DB_VENDOR_KIND_NOT_FOUND },   // unknown table in
    { 1146, D_DB_VENDOR_KIND_NOT_FOUND },   // no such table
    { 1176, D_DB_VENDOR_KIND_NOT_FOUND },   // no such key
    { 1243, D_DB_VENDOR_KIND_NOT_FOUND },   // unknown statement
    { 1305, D_DB_VENDOR_KIND_NOT_FOUND },   // no such routine
    { 1360, D_DB_VENDOR_KIND_NOT_FOUND },   // no such trigger
    { 1630, D_DB_VENDOR_KIND_NOT_FOUND },   // no such function
    // a lock, a deadlock, a statement stopped
    { 1205, D_DB_VENDOR_KIND_BUSY },        // lock wait timed out
    { 1213, D_DB_VENDOR_KIND_BUSY },        // deadlock
    { 1317, D_DB_VENDOR_KIND_BUSY },        // query interrupted
    { 1969, D_DB_VENDOR_KIND_BUSY },        // statement time ran out
    { 3024, D_DB_VENDOR_KIND_BUSY },        // execution time ran out
    { 3572, D_DB_VENDOR_KIND_BUSY },        // NOWAIT: row locked
    // a value that does not fit or convert
    { 1138, D_DB_VENDOR_KIND_DATA },        // invalid use of NULL
    { 1172, D_DB_VENDOR_KIND_DATA },        // more than one row
    { 1242, D_DB_VENDOR_KIND_DATA },        // subquery rows
    { 1264, D_DB_VENDOR_KIND_DATA },        // out of range
    { 1265, D_DB_VENDOR_KIND_DATA },        // data truncated
    { 1292, D_DB_VENDOR_KIND_DATA },        // incorrect value
    { 1300, D_DB_VENDOR_KIND_DATA },        // invalid character
    { 1365, D_DB_VENDOR_KIND_DATA },        // division by 0
    { 1366, D_DB_VENDOR_KIND_DATA },        // incorrect value
    { 1367, D_DB_VENDOR_KIND_DATA },        // illegal value
    { 1406, D_DB_VENDOR_KIND_DATA },        // data too long
    { 1411, D_DB_VENDOR_KIND_DATA },        // incorrect date or time
    { 1690, D_DB_VENDOR_KIND_DATA },        // value out of range
    // what the server or client cannot do
    { 1178, D_DB_VENDOR_KIND_UNSUPPORTED }, // the engine cannot
    { 1235, D_DB_VENDOR_KIND_UNSUPPORTED }, // not supported yet
    { 1286, D_DB_VENDOR_KIND_UNSUPPORTED }, // unknown engine
    { 1289, D_DB_VENDOR_KIND_UNSUPPORTED }, // feature disabled
    { 1290, D_DB_VENDOR_KIND_UNSUPPORTED }, // server read-only
    { 1295, D_DB_VENDOR_KIND_UNSUPPORTED }, // not in prepared statements
    { 1792, D_DB_VENDOR_KIND_UNSUPPORTED }, // read-only transaction
    { 2014, D_DB_VENDOR_KIND_UNSUPPORTED }, // commands out of sync
    { 2034, D_DB_VENDOR_KIND_UNSUPPORTED }, // invalid parameter number
    // the server's or the client's own failures
    { 1021, D_DB_VENDOR_KIND_INTERNAL },    // disk full
    { 1030, D_DB_VENDOR_KIND_INTERNAL },    // storage engine error
    { 1037, D_DB_VENDOR_KIND_INTERNAL },    // out of memory
    { 1038, D_DB_VENDOR_KIND_INTERNAL },    // out of sort memory
    { 1105, D_DB_VENDOR_KIND_INTERNAL },    // unknown error
    { 1114, D_DB_VENDOR_KIND_INTERNAL },    // table full
    { 1194, D_DB_VENDOR_KIND_INTERNAL },    // table crashed
    { 1195, D_DB_VENDOR_KIND_INTERNAL },    // table crashed, repair
    { 2000, D_DB_VENDOR_KIND_INTERNAL },    // client: unknown error
    { 2008, D_DB_VENDOR_KIND_INTERNAL }     // client: out of memory
};

/*
d_mariadb_kind_default
  The numbers it knows, then the SQLSTATE's class but for the catch-all
HY000, then internal. The numbers are the servers' and Connector/C's, which
MariaDB and MySQL share.
*/
enum dj_db_vendor_kind
d_mariadb_kind_default(
    int32_t     _result,
    const char* _sqlstate,
    void*       _user
)
{
    const size_t count = sizeof(dj_internal_mariadb_kind_numbers) /
                         sizeof(dj_internal_mariadb_kind_numbers[0]);

    (void)_user;

    if (_result <= 0)
    {
        return D_DB_VENDOR_KIND_NONE;
    }

    for (size_t i = 0u; i < count; ++i)
    {
        if (dj_internal_mariadb_kind_numbers[i].number == _result)
        {
            return dj_internal_mariadb_kind_numbers[i].kind;
        }
    }

    // the SQLSTATE's class, but for the catch-all, which says nothing
    if ( (_sqlstate) &&
         (strcmp(_sqlstate,
                 "HY000") != 0) )
    {
        return d_internal_db_kind_of_sqlstate(_sqlstate);
    }

    return D_DB_VENDOR_KIND_INTERNAL;
}
