/*******************************************************************************
* djinterp [db]                                     mariadb_connection_options.h
*
* Where and as whom a MariaDB or MySQL connection is made, and its settings.
*   The struct mariadb_connection.h's d_mariadb_connect takes and the settings
* d_mariadb_connect_with adds, in a header of their own, which
* mariadb_connection.h includes and mariadb_face.hpp and mysql_common.hpp
* read: the server and the account; each setting is named by an enum and fills
* the fields its name reads, a TLS mode among them.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/db/c/mariadb/mariadb_connection_options.h"
*     struct dj_mariadb_options o = { "db.example", "app", secret, "shop" };
*     struct dj_mariadb_setting s[] =
*     {
*         { D_MARIADB_SETTING_SSL_MODE, D_MARIADB_SSL_REQUIRED, NULL, NULL }
*     };
*   then hand them to d_mariadb_connect_with.
*
* OPTIONS
* -------
*   dj_mariadb_options, and dj_mariadb_setting values named by enum
* dj_mariadb_setting_name: timeouts, compression, init commands, TLS files and
* enum dj_mariadb_ssl_mode, connect attributes, client flags.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. cfg_mariadb_connection.h's defaults
* are given to the client where the settings do not name their own.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/db/c/mariadb/mariadb_connection_options.h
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
         1.  dj_mariadb_options
         2.  dj_mariadb_setting_name
         3.  dj_mariadb_ssl_mode
         4.  dj_mariadb_setting
*/

#ifndef DJINTERP_C_DB_MARIADB_CONNECTION_OPTIONS_H
#define DJINTERP_C_DB_MARIADB_CONNECTION_OPTIONS_H 1

// djinterp
#include "../../../../c/djinterp.h"  // framework root


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    Options
//------------------------------------------------------------------------------
// 1.1.1
// dj_mariadb_options
//   struct: where and as whom to connect. Every field may be left 0 or NULL
// for the client's default; the order suits a positional initializer, which
// is all C++ before C++20 has:
//     struct dj_mariadb_options options = { "db.example", "app", secret };
// GCC's and Clang's -Wextra warn of the members such a list leaves out;
// listing them all, as NULL and 0, keeps it quiet.
struct dj_mariadb_options
{
    const char* host;         // name or address; NULL: localhost
    const char* user;         // NULL: the client's default user
    const char* password;     // NULL: none
    const char* database;     // the current database; NULL: none
    unsigned    port;         // 0: the default, 3306
    const char* unix_socket;  // a Unix socket or Windows pipe; NULL: the
                              // default, where host is localhost
};

// 1.1.2
// dj_mariadb_setting_name
//   enum: a client setting d_mariadb_connect_with applies before connecting,
// beyond what dj_mariadb_options says, and which of a setting's fields it
// reads (dj_mariadb_setting). The last five are options not every client
// has, and a setting the client has no option for is D_DB_UNSUPPORTED:
// MAX_PACKET is every libmysqlclient's and Connector/C's from 3.0;
// DEFAULT_AUTH every client's; TLS_VERSION libmysqlclient's from 5.7.10,
// which refuses a list it cannot read, and Connector/C's from 3.0, which
// passes over a version it does not know; TLS_CIPHERSUITES libmysqlclient's
// from 8.0.16 alone; and CLEARTEXT_PLUGIN libmysqlclient's switch, without
// which it refuses to send a password in clear text - MariaDB's clients send
// one unasked, whatever the setting says. CHARSET, or a NATIVE setting of
// MYSQL_SET_CHARSET_NAME, replaces the layer's character set, and the session
// is given it where the handshake loses it, as it is given the layer's.
enum dj_mariadb_setting_name
{
    D_MARIADB_SETTING_CONNECT_TIMEOUT = 0,  // number: seconds to wait for the
                                            // server to answer; replaces the
                                            // layer's own
    D_MARIADB_SETTING_READ_TIMEOUT,         // number: seconds to wait for a
                                            // reply; 0, the client's, waits
                                            // as long as it must
    D_MARIADB_SETTING_WRITE_TIMEOUT,        // number: seconds to wait to send
    D_MARIADB_SETTING_COMPRESS,             // number: nonzero compresses what
                                            // passes between them
    D_MARIADB_SETTING_INIT_COMMAND,         // text: SQL the server runs each
                                            // time the client connects
    D_MARIADB_SETTING_LOCAL_INFILE,         // number: nonzero lets LOAD DATA
                                            // LOCAL have the server read the
                                            // client's files, which the layer
                                            // forbids otherwise
    D_MARIADB_SETTING_SSL_KEY,              // text: the client's private key,
                                            // a PEM file
    D_MARIADB_SETTING_SSL_CERT,             // text: the client's certificate
    D_MARIADB_SETTING_SSL_CA,               // text: the certificates that
                                            // vouch for the server's
    D_MARIADB_SETTING_SSL_MODE,             // number: a dj_mariadb_ssl_mode
    D_MARIADB_SETTING_CONNECT_ATTRIBUTE,    // text and value: an attribute's
                                            // name and its value, a string,
                                            // which performance_schema shows
    D_MARIADB_SETTING_CLIENT_FLAGS,         // number: CLIENT_* flags, added to
                                            // the layer's CLIENT_MULTI_RESULTS
    D_MARIADB_SETTING_NATIVE,               // number and value: mysql_options's
                                            // option and argument, as given
    D_MARIADB_SETTING_MAX_PACKET,           // number: the largest packet, in
                                            // bytes, the client takes from
                                            // the server - a row; a larger
                                            // one loses the connection (2020
                                            // from libmysqlclient, 2013 from
                                            // Connector/C) - and, in
                                            // libmysqlclient, the largest a
                                            // prepared statement's values
                                            // make, refused past it (2020),
                                            // the connection kept; 0 leaves
                                            // the client's own, 1 GiB
    D_MARIADB_SETTING_DEFAULT_AUTH,         // text: the authentication plugin
                                            // the client answers with first,
                                            // before the server names its own
    D_MARIADB_SETTING_TLS_VERSION,          // text: the TLS versions allowed,
                                            // as "TLSv1.2,TLSv1.3"
    D_MARIADB_SETTING_TLS_CIPHERSUITES,     // text: TLS 1.3's cipher suites
                                            // allowed, as
                                            // "TLS_AES_128_GCM_SHA256"
    D_MARIADB_SETTING_CLEARTEXT_PLUGIN,     // number: nonzero lets the client
                                            // send the password in clear
                                            // text when the server's
                                            // authentication asks for it
    D_MARIADB_SETTING_SERVER_PUBLIC_KEY,    // text: a file holding the
                                            // server's RSA public key, in
                                            // PEM, with which MySQL's
                                            // caching_sha2_password and
                                            // sha256_password encrypt the
                                            // password where the connection
                                            // has no TLS
    D_MARIADB_SETTING_GET_SERVER_PUBLIC_KEY, // number: nonzero lets the
                                             // client ask the server for
                                             // that key where no file gives
                                             // it - open to a man in the
                                             // middle, as a file is not.
                                             // libmysqlclient asks only when
                                             // told to, from 8.0.3
                                             // (D_DB_UNSUPPORTED before it);
                                             // Connector/C always asks, so 0
                                             // is D_DB_UNSUPPORTED there
    D_MARIADB_SETTING_CHARSET                // text: the character set, in
                                             // place of the layer's
                                             // D_CFG_MARIADB_CHARSET; the
                                             // session is given it where
                                             // the handshake loses it, as it
                                             // is given the layer's; not
                                             // empty
};

// 1.1.3
// dj_mariadb_ssl_mode
//   enum: what the connection asks of TLS; PREFERRED where no setting names
// a mode, with every client. MySQL's client takes each as its --ssl-mode
// does. MariaDB's client is given each by its two switches - PREFERRED
// too, which it would otherwise take, before 3.4, as no TLS unless a key, a
// certificate or an authority is given, and from 3.4 as TLS insisted on and
// its certificate checked - and cannot verify the authority without the
// server's name as well, so VERIFY_CA is D_DB_UNSUPPORTED with it. With
// either, a mode that insists on TLS is checked once connected, and a
// connection without it is refused with 2026.
enum dj_mariadb_ssl_mode
{
    D_MARIADB_SSL_PREFERRED = 0,     // TLS where the server offers it, the
                                     // certificate unchecked
    D_MARIADB_SSL_DISABLED,          // never TLS
    D_MARIADB_SSL_REQUIRED,          // TLS or no connection, the server's
                                     // certificate unchecked
    D_MARIADB_SSL_VERIFY_CA,         // ... and signed by an authority given
    D_MARIADB_SSL_VERIFY_IDENTITY    // ... and naming the host connected to
};

// 1.1.4
// dj_mariadb_setting
//   struct: one setting; the fields its name does not read are ignored.
// Positional initializers fill it in order:
//     struct dj_mariadb_setting settings[] =
//     {
//         { D_MARIADB_SETTING_READ_TIMEOUT, 30ul, NULL, NULL },
//         { D_MARIADB_SETTING_SSL_MODE, D_MARIADB_SSL_REQUIRED, NULL, NULL }
//     };
struct dj_mariadb_setting
{
    enum dj_mariadb_setting_name name;    // which setting
    unsigned long               number;  // seconds, a switch, flags, a mode;
                                         // NATIVE's option
    const char*                 text;    // a file, SQL, an attribute's name
    const void*                 value;   // an attribute's value, as a
                                         // const char*; NATIVE's argument
};

D_EXTERN_C_END


#endif  // DJINTERP_C_DB_MARIADB_CONNECTION_OPTIONS_H
