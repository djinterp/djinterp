/*******************************************************************************
* djinterp [db]                                     mongodb_connection_options.h
*
* Where and as whom a MongoDB connection is made, and the settings beside it.
*   The struct mongodb_connection.h's d_mongodb_connect takes and the settings
* d_mongodb_connect_with adds, in a header of their own, which
* mongodb_connection.h includes and mongodb_face.hpp reads: the host, the user
* and password, the database and port, the authentication database, the
* replica set and a connection string; each setting is named by an enum and
* fills the fields its name reads.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/db/c/mongodb/mongodb_connection_options.h"
*     struct dj_mongodb_options o = { "db.example", "app", secret, "shop",
*                                     0u, NULL, NULL, NULL };
*     struct dj_mongodb_setting s[] =
*         { { D_MONGODB_SETTING_TLS, 1ul, NULL, NULL } };
*   then hand them to d_mongodb_connect_with.
*
* OPTIONS
* -------
*   dj_mongodb_options, and dj_mongodb_setting values named by enum
* dj_mongodb_setting_name: timeouts, the app name, TLS and its files;
* D_MONGODB_API_STRICT and D_MONGODB_API_DEPRECATION_ERRORS are SERVER_API's
* flags.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. cfg_mongodb_connection.h's defaults
* are given to the driver where a connection string does not name its own.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/db/c/mongodb/mongodb_connection_options.h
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
         1.  dj_mongodb_options
         2.  dj_mongodb_setting_name
         3.  dj_mongodb_setting
         4.  D_MONGODB_API_STRICT
         5.  D_MONGODB_API_DEPRECATION_ERRORS
*/

#ifndef DJINTERP_C_DB_MONGODB_CONNECTION_OPTIONS_H
#define DJINTERP_C_DB_MONGODB_CONNECTION_OPTIONS_H 1

// djinterp
#include "../../../../c/djinterp.h"  // framework root


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    Options
//------------------------------------------------------------------------------
// 1.1.1
// dj_mongodb_options
//   struct: where and as whom to connect. Every field may be left 0 or NULL
// for the driver's default; the order suits a positional initializer, which
// is all C++ before C++20 has:
//     struct dj_mongodb_options options = { "db.example", "app", secret };
// With `uri`, the connection string says where - host and port must then
// be left NULL and 0 - and each other field given replaces what it says.
// GCC's and Clang's -Wextra warn of the members such a list leaves out;
// listing them all, as NULL and 0, keeps it quiet.
struct dj_mongodb_options
{
    const char* host;         // name, address, or a Unix socket's path;
                              // NULL: localhost
    const char* user;         // NULL: none, or the connection string's
    const char* password;     // NULL: none
    const char* database;     // the current database, and the user's unless
                              // auth_source says otherwise; NULL: none, or
                              // the connection string's
    unsigned    port;         // 0: the default, 27017
    const char* auth_source;  // the database the user is defined in; NULL:
                              // the driver's rule, the database or admin
    const char* replica_set;  // the replica set's name, which the servers
                              // must have; NULL: none required
    const char* uri;          // a connection string, mongodb:// or
                              // mongodb+srv://; NULL: built from the rest
};

// 1.1.2
// dj_mongodb_setting_name
//   enum: a setting d_mongodb_connect_with applies before connecting, beyond
// what dj_mongodb_options says, and which of a setting's fields it reads
// (dj_mongodb_setting). Each is the connection-string option of its name,
// and replaces what the string says; the driver refuses a value it cannot
// read, with its own code.
enum dj_mongodb_setting_name
{
    D_MONGODB_SETTING_SERVER_SELECTION_TIMEOUT = 0,  // number: milliseconds
                                                     // to wait for a server
                                                     // an operation may use;
                                                     // replaces the layer's
    D_MONGODB_SETTING_CONNECT_TIMEOUT,               // number: milliseconds
                                                     // to wait for a socket
                                                     // to open
    D_MONGODB_SETTING_SOCKET_TIMEOUT,                // number: milliseconds
                                                     // to wait for a reply;
                                                     // 0 waits as long as it
                                                     // must
    D_MONGODB_SETTING_APP_NAME,                      // text: the name the
                                                     // server logs; replaces
                                                     // the layer's
    D_MONGODB_SETTING_TLS,                           // number: nonzero
                                                     // insists on TLS
    D_MONGODB_SETTING_TLS_CA_FILE,                   // text: the
                                                     // certificates that
                                                     // vouch for the
                                                     // server's, PEM
    D_MONGODB_SETTING_TLS_CERTIFICATE_KEY_FILE,      // text: the client's
                                                     // certificate and key,
                                                     // PEM
    D_MONGODB_SETTING_TLS_CERTIFICATE_KEY_PASSWORD,  // text: the key's
                                                     // passphrase
    D_MONGODB_SETTING_TLS_ALLOW_INVALID_CERTIFICATES, // number: nonzero
                                                      // accepts a server
                                                      // certificate no
                                                      // authority signed
    D_MONGODB_SETTING_TLS_ALLOW_INVALID_HOSTNAMES,   // number: nonzero
                                                     // accepts one naming
                                                     // another host
    D_MONGODB_SETTING_AUTH_MECHANISM,                // text: SCRAM-SHA-256,
                                                     // SCRAM-SHA-1,
                                                     // MONGODB-X509, PLAIN,
                                                     // GSSAPI, MONGODB-AWS
    D_MONGODB_SETTING_AUTH_MECHANISM_PROPERTIES,     // text: as a connection
                                                     // string writes them,
                                                     // "SERVICE_NAME:db"
    D_MONGODB_SETTING_COMPRESSORS,                   // text: "zstd,snappy,
                                                     // zlib", those the
                                                     // driver was built with
    D_MONGODB_SETTING_RETRY_WRITES,                  // number: zero turns
                                                     // the driver's retry
                                                     // of a failed write off
    D_MONGODB_SETTING_RETRY_READS,                   // number: zero turns
                                                     // its retry of a read
                                                     // off
    D_MONGODB_SETTING_DIRECT_CONNECTION,             // number: nonzero talks
                                                     // to the one host
                                                     // named, finding no
                                                     // others
    D_MONGODB_SETTING_LOAD_BALANCED,                 // number: nonzero
                                                     // expects a load
                                                     // balancer
    D_MONGODB_SETTING_SERVER_API,                    // text and number: the
                                                     // API version to
                                                     // declare, "1", and
                                                     // D_MONGODB_API_* flags;
                                                     // the server's 5.0
    D_MONGODB_SETTING_URI_OPTION                     // text and value: any
                                                     // option a connection
                                                     // string takes, by its
                                                     // name, and its value
                                                     // as the string would
                                                     // write it, a
                                                     // const char*
};

// 1.1.3
// dj_mongodb_setting
//   struct: one setting; the fields its name does not read are ignored.
// Positional initializers fill it in order:
//     struct dj_mongodb_setting settings[] =
//     {
//         { D_MONGODB_SETTING_TLS, 1ul, NULL, NULL },
//         { D_MONGODB_SETTING_URI_OPTION, 0ul, "w", "majority" }
//     };
struct dj_mongodb_setting
{
    enum dj_mongodb_setting_name name;    // which setting
    unsigned long               number;  // milliseconds, a switch, flags
    const char*                 text;    // a file, a name, an option's name
    const void*                 value;   // an option's value, as a const
                                         // char*
};

// 1.1.4
// D_MONGODB_API_STRICT
//   constant: with SERVER_API, the server refuses a command outside the
// declared API.
#define D_MONGODB_API_STRICT              0x0001u

// 1.1.5
// D_MONGODB_API_DEPRECATION_ERRORS
//   constant: with SERVER_API, the server refuses a command the declared API
// deprecates.
#define D_MONGODB_API_DEPRECATION_ERRORS  0x0002u

D_EXTERN_C_END


#endif  // DJINTERP_C_DB_MONGODB_CONNECTION_OPTIONS_H
