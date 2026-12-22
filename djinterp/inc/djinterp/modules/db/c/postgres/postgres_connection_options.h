/*******************************************************************************
* djinterp [db]                                    postgres_connection_options.h
*
* Where and as whom a PostgreSQL connection is made.
*   The struct postgres_connection.h's d_postgres_connect takes, in a header
* of its own, which postgres_connection.h includes and postgres_face.hpp
* reads: the host, the user and password, the database, the port and the TLS
* mode. Every field may be left 0 or NULL for libpq's default, which its
* environment variables can set.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/db/c/postgres/postgres_connection_options.h"
*     struct dj_postgres_options o = { "db.example", "app", secret, "shop",
*                                      0u, NULL };
*   then hand them to d_postgres_connect.
*
* OPTIONS
* -------
*   dj_postgres_options: host, user, password, database, port and sslmode.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. cfg_postgres_connection.h's defaults
* are given to libpq where neither these nor its environment say otherwise.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/db/c/postgres/postgres_connection_options.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  Options
         1.  dj_postgres_options
*/

#ifndef DJINTERP_C_DB_POSTGRES_CONNECTION_OPTIONS_H
#define DJINTERP_C_DB_POSTGRES_CONNECTION_OPTIONS_H 1

// djinterp
#include "../../../../c/djinterp.h"  // framework root


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    Options
//------------------------------------------------------------------------------
// 1.1.1
// dj_postgres_options
//   struct: where and as whom to connect. Every field may be left 0 or NULL
// for libpq's default, which its environment variables can set; the order
// suits a positional initializer, which is all C++ before C++20 has:
//     struct dj_postgres_options options = { "db.example", "app", secret };
// GCC's and Clang's -Wextra warn of the members such a list leaves out;
// listing them all, as NULL and 0, keeps it quiet.
struct dj_postgres_options
{
    const char* host;      // a name, an address, or the directory of a Unix
                           // socket ("/var/run/postgresql"); NULL: PGHOST, or
                           // the default socket
    const char* user;      // NULL: PGUSER, or the operating-system user
    const char* password;  // NULL: PGPASSWORD, the password file, or none
    const char* database;  // NULL: PGDATABASE, or the user's name
    unsigned    port;      // 0: PGPORT, or 5432
    const char* sslmode;   // "disable", "prefer", "require", "verify-ca" or
                           // "verify-full"; NULL: PGSSLMODE, or "prefer"
};

D_EXTERN_C_END


#endif  // DJINTERP_C_DB_POSTGRES_CONNECTION_OPTIONS_H
