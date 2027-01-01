/*******************************************************************************
* djinterp [db]                                           cfg_neo4j_connection.h
*
* Build-time configuration for modules/db/c/neo4j/neo4j_connection.h: what a
* connection d_neo4j_connect makes is set up with before it is handed back.
*   A bounded wait for a server to take the connection, so that a host that does
* not answer is reported rather than waited on for as long as the system would,
* and the name the connection gives itself, which the server lists beside the
* transactions it runs.
*
*   targets:  modules/db/c/neo4j/neo4j_connection.h, neo4j_connection.c ->
*             D_INTERNAL_NEO4J_CONNECT_TIMEOUT_MS,
*             D_INTERNAL_NEO4J_USER_AGENT
*   requires: cfg_neo4j_common.h
*
* HOW TO USE
* ----------
*   Not included by a caller: neo4j_connection.c includes it, and so does
* dconfig.h. Set a knob before the first of them, with -D, in cfg_custom.h or in
* the including file.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. Both knobs are only
* defaults, which D_NEO4J_SETTING_CONNECT_TIMEOUT and D_NEO4J_SETTING_USER_AGENT
* replace for a connection.
*
* CONFIGURATION
* -------------
*   D_CFG_NEO4J_CONNECT_TIMEOUT_MS: how long, in milliseconds, each address of a
* server is waited for; 10000 by default, and 0 waits as the system does.
* D_CFG_NEO4J_USER_AGENT: the name a connection gives itself, "name/version";
* "djinterp/<version>" by default.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/db/config/c/neo4j/cfg_neo4j_connection.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.30
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  KNOBS
    -----
    1.  Connection defaults
         1.  D_CFG_NEO4J_CONNECT_TIMEOUT_MS
         2.  D_CFG_NEO4J_USER_AGENT
2.  VALIDATION
    ----------
    1.  Knob validation
3.  RESOLVED VALUES
    ---------------
    1.  Effective values
         1.  D_INTERNAL_NEO4J_CONNECT_TIMEOUT_MS
         2.  D_INTERNAL_NEO4J_USER_AGENT
*/

#ifndef DJINTERP_CONFIG_C_DB_NEO4J_CFG_NEO4J_CONNECTION_H
#define DJINTERP_CONFIG_C_DB_NEO4J_CFG_NEO4J_CONNECTION_H 1

// std
#include <stddef.h>  // NULL
// djinterp
#include "./cfg_neo4j_common.h"  // the layer's shared configuration


//==============================================================================
// 1.  KNOBS
//==============================================================================

// 1.1    Connection defaults
//------------------------------------------------------------------------------
// 1.1.1
// D_CFG_NEO4J_CONNECT_TIMEOUT_MS
//   knob: how long, in milliseconds, each address a server's name yields is
// waited for before the next is tried; 0 waits as long as the system does.
// Defaults to 10000, the connect timeout the other layers keep.
#ifndef D_CFG_NEO4J_CONNECT_TIMEOUT_MS
    #define D_CFG_NEO4J_CONNECT_TIMEOUT_MS 10000
#endif  // D_CFG_NEO4J_CONNECT_TIMEOUT_MS

// 1.1.2
// D_CFG_NEO4J_USER_AGENT
//   knob: the name a connection the layer makes gives itself, which the server
// logs and SHOW TRANSACTIONS lists: a program's name, a slash and its version,
// as Neo4j asks of one. Defaults to NULL, for "djinterp/<version>".
#ifndef D_CFG_NEO4J_USER_AGENT
    #define D_CFG_NEO4J_USER_AGENT NULL
#endif  // D_CFG_NEO4J_USER_AGENT


//==============================================================================
// 2.  VALIDATION
//==============================================================================

// 2.1    Knob validation
//------------------------------------------------------------------------------
// validation: a timeout is a count of milliseconds, never negative, and one a
// 32-bit long holds
#if ( ((D_CFG_NEO4J_CONNECT_TIMEOUT_MS + 0) < 0) ||                            \
      ((D_CFG_NEO4J_CONNECT_TIMEOUT_MS + 0) > 2147483647) )
    #error "D_CFG_NEO4J_CONNECT_TIMEOUT_MS must be 0 to 2147483647"
#endif


//==============================================================================
// 3.  RESOLVED VALUES
//==============================================================================

// 3.1    Effective values
//------------------------------------------------------------------------------
// 3.1.1
// D_INTERNAL_NEO4J_CONNECT_TIMEOUT_MS
//   brief: the connect timeout, as a long of milliseconds; 0 for the system's.
#define D_INTERNAL_NEO4J_CONNECT_TIMEOUT_MS                                    \
    ((long)(D_CFG_NEO4J_CONNECT_TIMEOUT_MS))

// 3.1.2
// D_INTERNAL_NEO4J_USER_AGENT
//   brief: D_CFG_NEO4J_USER_AGENT, which the sources read through this name.
#define D_INTERNAL_NEO4J_USER_AGENT D_CFG_NEO4J_USER_AGENT


#endif  // DJINTERP_CONFIG_C_DB_NEO4J_CFG_NEO4J_CONNECTION_H
