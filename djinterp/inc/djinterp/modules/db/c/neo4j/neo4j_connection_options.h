/*******************************************************************************
* djinterp [db]                                       neo4j_connection_options.h
*
* What a program asks of a connection to Neo4j: where it goes and as whom, and
* the settings applied when it is made.
*   Every field and every setting may be left out for a default that connects to
* a server on this machine.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/db/c/neo4j/neo4j_connection_options.h"
*     struct dj_neo4j_options options = { "db.example", "neo4j", secret };
*     struct dj_neo4j_setting settings[] =
*     {
*         { D_NEO4J_SETTING_TLS, D_NEO4J_TLS_VERIFY, NULL },
*         { D_NEO4J_SETTING_FETCH_SIZE, 200ul, NULL }
*     };
*
*   neo4j_connection.h, whose functions take them, includes it.
*
* OPTIONS
* -------
*   A connection's: struct dj_neo4j_options says where and as whom, and an array
* of struct dj_neo4j_setting the rest: the waits, TLS, the way to sign in, what
* the connection is for, whom to act as.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. cfg_neo4j_connection.h's give the
* connect timeout and the user agent a connection has where no setting names
* one, and cfg_neo4j_common.h's the fetch size.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/db/c/neo4j/neo4j_connection_options.h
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
         1.  dj_neo4j_options
    2.  Settings
         1.  dj_neo4j_setting_name
         2.  dj_neo4j_setting
    3.  Their values
         1.  dj_neo4j_tls
         2.  dj_neo4j_access
*/

#ifndef DJINTERP_C_DB_NEO4J_CONNECTION_OPTIONS_H
#define DJINTERP_C_DB_NEO4J_CONNECTION_OPTIONS_H 1

// djinterp
#include "../../../../c/djinterp.h"  // framework root


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    Options
//------------------------------------------------------------------------------
// 1.1.1
// dj_neo4j_options
//   struct: where and as whom to connect. Every field may be left 0 or NULL for
// the default; the order suits a positional initializer, which is all C++
// before C++20 has. With `uri`, the text says where - host and port must then
// be left NULL and 0 - and each other field given replaces what it says.
//   The text is Neo4j's own: bolt://host:port goes to that server and no other;
// neo4j://host:port asks it for its cluster's routing table and goes to a
// server of the cluster fit for what the connection is for, which on a server
// alone is itself. Either takes +s after it for TLS with the server's
// certificate checked, or +ssc for TLS with any certificate, a self-signed one
// among them. What follows a `?` is a routing context, `key=value` pairs parted
// by `&`, which neo4j:// alone takes. The layer reads two things more, which
// Neo4j's own drivers do not: user:password@ before the host, and /database
// after it, both percent-encoded.
//   GCC's and Clang's -Wextra warn of the members a short list leaves out;
// listing them all, as NULL and 0, keeps it quiet.
struct dj_neo4j_options
{
    const char* host;      // a name or an address; NULL: localhost
    const char* user;      // NULL: no sign-in, or the text's
    const char* password;  // NULL: none; for a scheme of tokens, the token
    const char* database;  // the database to use; NULL: the user's home
                           // database, or the text's
    unsigned    port;      // 0: the default, 7687
    const char* uri;       // the text above; NULL: bolt:// and the rest
};

// 1.2    Settings
//------------------------------------------------------------------------------
// 1.2.1
// dj_neo4j_setting_name
//   enum: a setting applied when a connection is made, beyond what
// dj_neo4j_options says, and which of a setting's fields it reads
// (dj_neo4j_setting).
enum dj_neo4j_setting_name
{
    D_NEO4J_SETTING_CONNECT_TIMEOUT = 0,   // number: milliseconds to wait for
                                           // each address of the server; 0
                                           // waits as the system does
    D_NEO4J_SETTING_IO_TIMEOUT,            // number: milliseconds without a
                                           // word from the server after which
                                           // it counts as gone; 0: what the
                                           // server itself advises, or no
                                           // limit
    D_NEO4J_SETTING_USER_AGENT,            // text: the name the server logs
    D_NEO4J_SETTING_FETCH_SIZE,            // number: records asked for at a
                                           // time; 0: all of them at once
    D_NEO4J_SETTING_TLS,                   // number: an enum dj_neo4j_tls;
                                           // replaces what the text's +s or
                                           // +ssc says
    D_NEO4J_SETTING_TLS_CA_FILE,           // text: the certificates that vouch
                                           // for the server's, PEM; without it
                                           // the system's
    D_NEO4J_SETTING_TLS_CERTIFICATE_FILE,  // text: the client's own
                                           // certificate, PEM
    D_NEO4J_SETTING_TLS_KEY_FILE,          // text: its key, PEM
    D_NEO4J_SETTING_AUTH_SCHEME,           // text: basic, the default where
                                           // there is a user; bearer; kerberos;
                                           // none; or a scheme of the server's
                                           // own
    D_NEO4J_SETTING_AUTH_REALM,            // text: the provider to sign in
                                           // with, where the server has several
    D_NEO4J_SETTING_ACCESS,                // number: an enum dj_neo4j_access,
                                           // what the connection is for
    D_NEO4J_SETTING_IMPERSONATE,           // text: the user to act as, where
                                           // the one signed in may
    D_NEO4J_SETTING_BOOKMARK,              // text: a bookmark the first
                                           // transaction waits for; may be
                                           // given more than once
    D_NEO4J_SETTING_NOTIFICATIONS          // text: the least severe
                                           // notification to send: OFF, WARNING
                                           // or INFORMATION; Bolt 5.2 has it,
                                           // and an older server is not
                                           // connected to
};

// 1.2.2
// dj_neo4j_setting
//   struct: one setting; the fields its name does not read are ignored. The
// texts are read while the connection is made, and need not outlive it.
struct dj_neo4j_setting
{
    enum dj_neo4j_setting_name name;    // which setting
    unsigned long              number;  // milliseconds, a count, an enum
    const char*                text;    // a file, a name, a bookmark
};

// 1.3    Their values
//------------------------------------------------------------------------------
// 1.3.1
// dj_neo4j_tls
//   enum: whether a connection is encrypted, and whom it trusts.
enum dj_neo4j_tls
{
    D_NEO4J_TLS_OFF = 0,         // plain text
    D_NEO4J_TLS_VERIFY,          // TLS; the certificate must be the host's,
                                 // vouched for
    D_NEO4J_TLS_ANY_CERTIFICATE  // TLS; any certificate will do, so only a
                                 // listener is kept out, not an impostor
};

// 1.3.2
// dj_neo4j_access
//   enum: what a connection, or a transaction, is for. A cluster sends the two
// to different servers, and a server refuses a write in a transaction for
// reading.
enum dj_neo4j_access
{
    D_NEO4J_ACCESS_WRITE = 0,  // reading and writing
    D_NEO4J_ACCESS_READ        // reading alone
};

D_EXTERN_C_END


#endif  // DJINTERP_C_DB_NEO4J_CONNECTION_OPTIONS_H
