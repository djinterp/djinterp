/*******************************************************************************
* djinterp [desc]                                                  cfg_desc_of.h
*
* Configuration for desc's describers of other modules' types, the library
* djinterp_c_desc_of (desc's decision 82): a unit and a header a module,
* above the modules they describe. Each knob is a default that a build
* overrides with -D. A knob that leaves describers out leaves their code and
* their text out of the library; no run-time option says whether a
* describer exists, and a run chooses only how a description is written
* (desc.form, desc.format).
*   The library holds the name registry too (desc_registry.h), which finds a
* describer by its type's name; its knobs say how much of it is built.
*   targets:  c/desc/of/desc_of.h, c/desc/of/mem_desc.h,
*             c/desc/of/filesys_desc.h, c/desc/of/test_desc.h,
*             c/desc/of/db_desc.h, c/desc/of/db_vendor_desc.h,
*             c/desc/of/net_desc.h, c/desc/of/net_options_desc.h,
*             c/desc/of/container_desc.h,
*             cpp/desc/of/desc_of.hpp and each module's .hpp ->
*                 D_CFG_DESC_OF, D_CFG_DESC_OF_MEMORY,
*                 D_CFG_DESC_OF_FILESYS, D_CFG_DESC_OF_TEST,
*                 D_CFG_DESC_OF_DB, D_CFG_DESC_OF_DB_VENDORS,
*                 D_CFG_DESC_OF_DB_SECRETS, D_CFG_DESC_OF_NET,
*                 D_CFG_DESC_OF_NET_OPTIONS, D_CFG_DESC_OF_NET_SECRETS,
*                 D_CFG_DESC_OF_CONTAINER
*             c/desc/of/desc_registry.h, cpp/desc/of/desc_registry.hpp ->
*                 D_CFG_DESC_REGISTRY, D_CFG_DESC_REGISTRY_TYPES,
*                 D_CFG_DESC_REGISTRY_SHOW
*   requires: cfg_common.h, cfg_desc.h
*
* HOW TO USE
* ----------
*   Set a knob with -D before any djinterp header; each header in the
* targets above includes this one.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. Whether a describer
* exists, or is found by name, is never chosen at run time.
*
* CONFIGURATION
* -------------
*   The D_CFG_DESC_OF family, below: D_CFG_DESC_OF itself, one knob for
* each module's describers, one for db's vendors' and one for net's
* protocols' options, and for db and net a knob each for how much of a
* secret their describers show (D_CFG_DESC_OF_DB_SECRETS,
* D_CFG_DESC_OF_NET_SECRETS); and D_CFG_DESC_REGISTRY, with the program's
* registry's room and the call a debugger makes.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/config/c/desc/cfg_desc_of.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.23
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  KNOBS
    -----
    1.  The switch
         1.  D_CFG_DESC_OF
    2.  The modules
         1.  D_CFG_DESC_OF_MEMORY
         2.  D_CFG_DESC_OF_FILESYS
         3.  D_CFG_DESC_OF_TEST
         4.  D_CFG_DESC_OF_DB
         5.  D_CFG_DESC_OF_DB_VENDORS
         6.  D_CFG_DESC_OF_DB_SECRETS
         7.  D_CFG_DESC_OF_NET
         8.  D_CFG_DESC_OF_NET_OPTIONS
         9.  D_CFG_DESC_OF_NET_SECRETS
         10. D_CFG_DESC_OF_CONTAINER
    3.  The name registry
         1.  D_CFG_DESC_REGISTRY
         2.  D_CFG_DESC_REGISTRY_TYPES
         3.  D_CFG_DESC_REGISTRY_SHOW
2.  VALIDATION
    ----------
    1.  Ranges
3.  DERIVED
    -------
    1.  What is built
         1.  D_INTERNAL_DESC_OF_MEMORY
         2.  D_INTERNAL_DESC_OF_FILESYS
         3.  D_INTERNAL_DESC_OF_TEST
         4.  D_INTERNAL_DESC_OF_DB
         5.  D_INTERNAL_DESC_OF_DB_VENDORS
         6.  D_INTERNAL_DESC_OF_NET
         7.  D_INTERNAL_DESC_OF_NET_OPTIONS
         8.  D_INTERNAL_DESC_REGISTRY
         9.  D_INTERNAL_DESC_OF_CONTAINER
*/

#ifndef DJINTERP_CONFIG_C_DESC_CFG_DESC_OF_H
#define DJINTERP_CONFIG_C_DESC_CFG_DESC_OF_H 1

// djinterp
#include "../../cfg_common.h"  // user overrides
#include "./cfg_desc.h"        // D_CFG_DESC_ENABLED


//==============================================================================
// 1.  KNOBS
//==============================================================================

// 1.1    The switch
//------------------------------------------------------------------------------
// 1.1.1
// D_CFG_DESC_OF
//   configuration: 1 builds desc's describers of other modules' types, the
// library djinterp_c_desc_of; 0 leaves every module's describers out of it,
// and the name registry alone in it. Nothing is built where desc is not
// (D_CFG_DESC_ENABLED 0). 1 by default.
#ifndef D_CFG_DESC_OF
    #define D_CFG_DESC_OF 1
#endif  // D_CFG_DESC_OF

// 1.2    The modules
//------------------------------------------------------------------------------
// 1.2.1
// D_CFG_DESC_OF_MEMORY
//   configuration: 0 leaves memory's describers out of the library (the
// arena, the pool, a source, a block and the allocation tally), and their
// C++ units with them. Memory's headers are all they need, so they are
// built wherever the library is. 1 by default.
#ifndef D_CFG_DESC_OF_MEMORY
    #define D_CFG_DESC_OF_MEMORY 1
#endif  // D_CFG_DESC_OF_MEMORY

// 1.2.2
// D_CFG_DESC_OF_FILESYS
//   configuration: 0 leaves filesys's describers out of the library (a
// file's status, a directory entry and a filesys notice, at each width
// filesys builds), and their C++ units with them. filesys's headers are
// all they need. 1 by default.
#ifndef D_CFG_DESC_OF_FILESYS
    #define D_CFG_DESC_OF_FILESYS 1
#endif  // D_CFG_DESC_OF_FILESYS

// 1.2.3
// D_CFG_DESC_OF_TEST
//   configuration: 0 leaves DTest's describers out of the library (a
// run's summary and options, and a module's, a block's and a test's
// spec), and their C++ units with them. DTest's C header is all they
// need. 1 by default.
#ifndef D_CFG_DESC_OF_TEST
    #define D_CFG_DESC_OF_TEST 1
#endif  // D_CFG_DESC_OF_TEST

// 1.2.4
// D_CFG_DESC_OF_DB
//   configuration: 0 leaves db's describers out of the library (a column to
// create, a column of a table, a column list, a name list, a call's wait,
// and a value, a field and the rows a query returned). db's common header
// is all they need: they call none of db's functions, and no vendor's
// client library. 1 by default.
#ifndef D_CFG_DESC_OF_DB
    #define D_CFG_DESC_OF_DB 1
#endif  // D_CFG_DESC_OF_DB

// 1.2.5
// D_CFG_DESC_OF_DB_VENDORS
//   configuration: 0 leaves the describers of db's vendors' types out (the
// connection options of PostgreSQL, MariaDB, MongoDB and Neo4j, the last
// three's settings, a Neo4j transaction's options, MongoDB's write counts,
// and Neo4j's counters and summary), and builds db's common ones alone.
// Their vendors' headers are all they need, and no client library. Nothing
// is built where db's are not (D_CFG_DESC_OF_DB 0). 1 by default.
#ifndef D_CFG_DESC_OF_DB_VENDORS
    #define D_CFG_DESC_OF_DB_VENDORS 1
#endif  // D_CFG_DESC_OF_DB_VENDORS

// 1.2.6
// D_CFG_DESC_OF_DB_SECRETS
//   configuration: how much of a secret the vendors' describers show, in
// prose and in facts alike (ruled 2026.12.22). A describer's facts often go
// to a log, so the default shows none.
//     0  present or absent only: a password, a key's passphrase, a
//        connection string, auth-mechanism properties, a connection-string
//        option's value and MariaDB's init command each show only whether
//        it is set. The default.
//     1  passwords and passphrases are set or unset, and a connection
//        string shows with its password masked, without its options where
//        one of them is a password, and not at all where it isn't a valid
//        one and may hold a password elsewhere; the init command, the
//        properties and the options' values show in full, but an option's
//        that is a password.
//     2  everything, meant for a build made to debug with, not for a
//        release.
//   At every setting, MariaDB's NATIVE argument, which need not be text,
// shows only whether it is given, and the metadata of a Neo4j transaction
// or summary only that there is some. Neo4j's token is a password. Hosts,
// ports, users, databases, files, bookmarks, timeouts and switches are not
// secrets, and show at every setting.
#ifndef D_CFG_DESC_OF_DB_SECRETS
    #define D_CFG_DESC_OF_DB_SECRETS 0
#endif  // D_CFG_DESC_OF_DB_SECRETS

// 1.2.7
// D_CFG_DESC_OF_NET
//   configuration: 0 leaves net's describers out of the library (an
// endpoint, an I/O result, a parsed URL and a pipe's byte ring). net's
// headers are all they need: they call none of net's functions, and need
// none of its backends. 1 by default.
#ifndef D_CFG_DESC_OF_NET
    #define D_CFG_DESC_OF_NET 1
#endif  // D_CFG_DESC_OF_NET

// 1.2.8
// D_CFG_DESC_OF_NET_OPTIONS
//   configuration: 0 leaves out the describers of net's protocols' options
// (an SMTP client's and its attach options, an IMAP client's, an FTP
// client's and curl's), and keeps net's common describers, which
// D_CFG_DESC_OF_NET keeps. They need net's protocol headers and none of
// their units (ruled 2026.12.23). 1 by default.
#ifndef D_CFG_DESC_OF_NET_OPTIONS
    #define D_CFG_DESC_OF_NET_OPTIONS 1
#endif  // D_CFG_DESC_OF_NET_OPTIONS

// 1.2.9
// D_CFG_DESC_OF_NET_SECRETS
//   configuration: how much of a secret net's describers show, in prose and
// in facts alike, with the same three settings as db's knob and set apart
// from it (ruled 2026.12.22).
//     0  present or absent only: a URL's password and its query each show
//        only whether it is set. The default.
//     1  a URL's password is set or unset, and the URL's text shows with
//        the password masked; the query shows in full.
//     2  everything, meant for a build made to debug with, not for a
//        release.
//   A URL's user, host, port, path and fragment are not secrets, and show
// at every setting. The protocols' options follow a URL's password (ruled
// 2026.12.23): IMAP's password and OAuth token and FTP's password show
// only whether each is set below 2; curl's proxy shows its host and user at
// every setting, its text with the password masked at 1 (and not at all
// where curl would refuse it and it may hold a password elsewhere), in full
// at 2.
#ifndef D_CFG_DESC_OF_NET_SECRETS
    #define D_CFG_DESC_OF_NET_SECRETS 0
#endif  // D_CFG_DESC_OF_NET_SECRETS

// 1.2.10
// D_CFG_DESC_OF_CONTAINER
//   configuration: 0 leaves the containers' describers out of the library (a
// registry, an enum map and a pointer vector), and their C++ units with
// them. The containers' headers are all they need. 1 by default.
#ifndef D_CFG_DESC_OF_CONTAINER
    #define D_CFG_DESC_OF_CONTAINER 1
#endif  // D_CFG_DESC_OF_CONTAINER

// 1.3    The name registry
//------------------------------------------------------------------------------
// 1.3.1
// D_CFG_DESC_REGISTRY
//   configuration: which types the program's registry finds by name
// (desc_registry.h; ruled 2026.11.12). A type is described without it, by
// D_DESC_OF in C and units<T> in C++, and a program that never finds one by
// name links none of it.
//     0  none: a program's D_DESC_REGISTER lines compile to nothing, and no
//        name is found.
//     1  the types the program registers. The default.
//     2  every type this library describes, with no call, and those the
//        program registers. They are a constant table, so nothing registers
//        as the program starts; a program that uses the registry then links
//        every describer built.
#ifndef D_CFG_DESC_REGISTRY
    #define D_CFG_DESC_REGISTRY 1
#endif  // D_CFG_DESC_REGISTRY

// 1.3.2
// D_CFG_DESC_REGISTRY_TYPES
//   configuration: how many types the program can register in its own
// registry, two pointers each. The library's own, at D_CFG_DESC_REGISTRY 2,
// take none of it. 64 by default, as many as D_CFG_DESC_SCOPES.
#ifndef D_CFG_DESC_REGISTRY_TYPES
    #define D_CFG_DESC_REGISTRY_TYPES 64
#endif  // D_CFG_DESC_REGISTRY_TYPES

// 1.3.3
// D_CFG_DESC_REGISTRY_SHOW
//   configuration: 1 builds d_desc_show, which describes an object on the
// standard error stream by its type's name, for a debugger to call; it is
// linked with the registry, whether or not the program calls it. 0 leaves
// it out. 1 by default.
#ifndef D_CFG_DESC_REGISTRY_SHOW
    #define D_CFG_DESC_REGISTRY_SHOW 1
#endif  // D_CFG_DESC_REGISTRY_SHOW


//==============================================================================
// 2.  VALIDATION
//==============================================================================

// 2.1    Ranges
//------------------------------------------------------------------------------
#if ( (D_CFG_DESC_OF < 0) || (D_CFG_DESC_OF > 1)                        ||  \
      (D_CFG_DESC_OF_MEMORY < 0) || (D_CFG_DESC_OF_MEMORY > 1)          ||  \
      (D_CFG_DESC_OF_FILESYS < 0) || (D_CFG_DESC_OF_FILESYS > 1)        ||  \
      (D_CFG_DESC_OF_TEST < 0) || (D_CFG_DESC_OF_TEST > 1)              ||  \
      (D_CFG_DESC_OF_DB < 0) || (D_CFG_DESC_OF_DB > 1)                  ||  \
      (D_CFG_DESC_OF_DB_VENDORS < 0) || (D_CFG_DESC_OF_DB_VENDORS > 1)  || \
      (D_CFG_DESC_OF_CONTAINER < 0) || (D_CFG_DESC_OF_CONTAINER > 1)    ||  \
      (D_CFG_DESC_OF_NET < 0) || (D_CFG_DESC_OF_NET > 1)                ||  \
      (D_CFG_DESC_OF_NET_OPTIONS < 0) || (D_CFG_DESC_OF_NET_OPTIONS > 1) )
    #error "D_CFG_DESC_OF and each D_CFG_DESC_OF_<MODULE> are 0 or 1"
#endif
#if ( (D_CFG_DESC_OF_DB_SECRETS < 0) ||                                        \
      (D_CFG_DESC_OF_DB_SECRETS > 2) )
    #error "D_CFG_DESC_OF_DB_SECRETS is 0, 1 or 2"
#endif
#if ( (D_CFG_DESC_OF_NET_SECRETS < 0) ||                                       \
      (D_CFG_DESC_OF_NET_SECRETS > 2) )
    #error "D_CFG_DESC_OF_NET_SECRETS is 0, 1 or 2"
#endif
#if ( (D_CFG_DESC_REGISTRY < 0) ||                                             \
      (D_CFG_DESC_REGISTRY > 2) )
    #error "D_CFG_DESC_REGISTRY is 0 none, 1 those registered, 2 every type"
#endif
#if ( (D_CFG_DESC_REGISTRY_TYPES < 1) ||                                       \
      (D_CFG_DESC_REGISTRY_TYPES > 0xFFFF) )
    #error "D_CFG_DESC_REGISTRY_TYPES is 1 to 65535"
#endif
#if ( (D_CFG_DESC_REGISTRY_SHOW < 0) ||                                        \
      (D_CFG_DESC_REGISTRY_SHOW > 1) )
    #error "D_CFG_DESC_REGISTRY_SHOW is 0 or 1"
#endif


//==============================================================================
// 3.  DERIVED
//==============================================================================

// 3.1    What is built
//------------------------------------------------------------------------------
// 3.1.1
// D_INTERNAL_DESC_OF_MEMORY
//   constant: 1 when memory's describers are built: desc is, the library
// is, and memory's knob keeps them; else 0.
#if ( (D_CFG_DESC_ENABLED)  &&                                                 \
      (D_CFG_DESC_OF)       &&                                                 \
      (D_CFG_DESC_OF_MEMORY) )
    #define D_INTERNAL_DESC_OF_MEMORY 1
#else
    #define D_INTERNAL_DESC_OF_MEMORY 0
#endif

// 3.1.2
// D_INTERNAL_DESC_OF_FILESYS
//   constant: 1 when filesys's describers are built; else 0.
#if ( (D_CFG_DESC_ENABLED)  &&                                                 \
      (D_CFG_DESC_OF)       &&                                                 \
      (D_CFG_DESC_OF_FILESYS) )
    #define D_INTERNAL_DESC_OF_FILESYS 1
#else
    #define D_INTERNAL_DESC_OF_FILESYS 0
#endif

// 3.1.3
// D_INTERNAL_DESC_OF_TEST
//   constant: 1 when DTest's describers are built; else 0.
#if ( (D_CFG_DESC_ENABLED)  &&                                                 \
      (D_CFG_DESC_OF)       &&                                                 \
      (D_CFG_DESC_OF_TEST) )
    #define D_INTERNAL_DESC_OF_TEST 1
#else
    #define D_INTERNAL_DESC_OF_TEST 0
#endif

// 3.1.4
// D_INTERNAL_DESC_OF_DB
//   constant: 1 when db's describers are built; else 0.
#if ( (D_CFG_DESC_ENABLED)  &&                                                 \
      (D_CFG_DESC_OF)       &&                                                 \
      (D_CFG_DESC_OF_DB) )
    #define D_INTERNAL_DESC_OF_DB 1
#else
    #define D_INTERNAL_DESC_OF_DB 0
#endif

// 3.1.5
// D_INTERNAL_DESC_OF_DB_VENDORS
//   constant: 1 when the describers of db's vendors' types are built: db's
// are, and the vendors' knob keeps them; else 0.
#if ( (D_INTERNAL_DESC_OF_DB) &&                                               \
      (D_CFG_DESC_OF_DB_VENDORS) )
    #define D_INTERNAL_DESC_OF_DB_VENDORS 1
#else
    #define D_INTERNAL_DESC_OF_DB_VENDORS 0
#endif

// 3.1.6
// D_INTERNAL_DESC_OF_NET
//   constant: 1 when net's describers are built; else 0.
#if ( (D_CFG_DESC_ENABLED)  &&                                                 \
      (D_CFG_DESC_OF)       &&                                                 \
      (D_CFG_DESC_OF_NET) )
    #define D_INTERNAL_DESC_OF_NET 1
#else
    #define D_INTERNAL_DESC_OF_NET 0
#endif

// 3.1.7
// D_INTERNAL_DESC_OF_NET_OPTIONS
//   constant: 1 when the describers of net's protocols' options are built:
// net's are, and the options' knob keeps them; else 0.
#if ( (D_INTERNAL_DESC_OF_NET) &&                                              \
      (D_CFG_DESC_OF_NET_OPTIONS) )
    #define D_INTERNAL_DESC_OF_NET_OPTIONS 1
#else
    #define D_INTERNAL_DESC_OF_NET_OPTIONS 0
#endif

// 3.1.8
// D_INTERNAL_DESC_REGISTRY
//   constant: how much of the name registry is built: D_CFG_DESC_REGISTRY
// where desc is; else 0.
#if D_CFG_DESC_ENABLED
    #define D_INTERNAL_DESC_REGISTRY D_CFG_DESC_REGISTRY
#else
    #define D_INTERNAL_DESC_REGISTRY 0
#endif

// 3.1.9
// D_INTERNAL_DESC_OF_CONTAINER
//   constant: 1 when the containers' describers are built.
#if ( (D_CFG_DESC_ENABLED)  &&                                                 \
      (D_CFG_DESC_OF)       &&                                                 \
      (D_CFG_DESC_OF_CONTAINER) )
    #define D_INTERNAL_DESC_OF_CONTAINER 1
#else
    #define D_INTERNAL_DESC_OF_CONTAINER 0
#endif


#endif  // DJINTERP_CONFIG_C_DESC_CFG_DESC_OF_H
