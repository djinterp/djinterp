/*******************************************************************************
* djinterp [db]                                               cfg_neo4j_common.h
*
* Build-time configuration shared by every module of djinterp's Neo4j layer
* (modules/db/c/neo4j/neo4j_*.h).
*   The layer is a client of its own: it speaks Bolt, Neo4j's protocol, over
* net's sockets and TLS (modules/net/c), so it needs no library of Neo4j's. One
* knob decides whether it is built so, or as stubs that report D_DB_UNSUPPORTED,
* as the other layers are where their client is missing; it defaults to whether
* net has a socket backend.
*   The others bound what a server can make the layer hold. A message grows as
* its bytes arrive, never by what it says of itself, and stops at a limit; so
* does the depth to which values nest.
*
*   targets:  modules/db/c/neo4j/neo4j_*.h and their sources ->
*             D_INTERNAL_NEO4J, D_INTERNAL_NEO4J_MESSAGE_MAX,
*             D_INTERNAL_NEO4J_DEPTH_MAX, D_INTERNAL_NEO4J_FETCH_SIZE
*   requires: cfg_common.h, net's cfg_tcp.h
*
* HOW TO USE
* ----------
*   Not included by a caller: neo4j_common.h includes it, as do the layer's
* sources and dconfig.h. Set a knob before the first of them, with -D, in
* cfg_custom.h or in the including file.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. The fetch size is only a
* default: D_NEO4J_SETTING_FETCH_SIZE gives a connection another.
*
* CONFIGURATION
* -------------
*   D_CFG_NEO4J: 1 builds the layer over net, 0 as stubs that answer
* D_DB_UNSUPPORTED; by default, whether net has a socket backend (D_CFG_TCP).
* D_CFG_NEO4J_MESSAGE_MAX: the most bytes one message may hold, 1 GiB by
* default. D_CFG_NEO4J_DEPTH_MAX: how deep values may nest, 128 by default.
* D_CFG_NEO4J_FETCH_SIZE: how many records the layer asks for at a time, 1000 by
* default.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/db/config/c/neo4j/cfg_neo4j_common.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.30
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  KNOBS
    -----
    1.  The client
         1.  D_CFG_NEO4J
    2.  Limits
         1.  D_CFG_NEO4J_MESSAGE_MAX
         2.  D_CFG_NEO4J_DEPTH_MAX
    3.  Results
         1.  D_CFG_NEO4J_FETCH_SIZE
2.  VALIDATION
    ----------
    1.  Knob validation
3.  RESOLVED VALUES
    ---------------
    1.  Effective values
         1.  D_INTERNAL_NEO4J
         2.  D_INTERNAL_NEO4J_MESSAGE_MAX
         3.  D_INTERNAL_NEO4J_DEPTH_MAX
         4.  D_INTERNAL_NEO4J_FETCH_SIZE
*/

#ifndef DJINTERP_CONFIG_C_DB_NEO4J_CFG_NEO4J_COMMON_H
#define DJINTERP_CONFIG_C_DB_NEO4J_CFG_NEO4J_COMMON_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../../../config/cfg_common.h"  // D_CFG_IS_ON, D_CFG_IS_BOOL,
                                               // user overrides
#include "../../../../net/config/c/tcp/cfg_tcp.h"  // D_CFG_TCP


//==============================================================================
// 1.  KNOBS
//==============================================================================
// each is #ifndef-guarded, so a value defined earlier wins.

// 1.1    The client
//------------------------------------------------------------------------------
// 1.1.1
// D_CFG_NEO4J
//   knob: build the layer as a client over net (1) or as stubs (0). Defaults
// to net's D_CFG_TCP, which is 1 where the platform has sockets net can use.
// Defined as 1 where net has none, the client still builds, and every
// connection it tries fails as net's stubs do.
#ifndef D_CFG_NEO4J
    #if D_CFG_IS_ON(D_CFG_TCP)
        #define D_CFG_NEO4J 1
    #else
        #define D_CFG_NEO4J 0
    #endif
#endif  // D_CFG_NEO4J

// 1.2    Limits
//------------------------------------------------------------------------------
// 1.2.1
// D_CFG_NEO4J_MESSAGE_MAX
//   knob: the most bytes one message may hold, either way. A message of
// Bolt's comes in chunks and says nowhere how long it will be, so a server
// that never ends one would otherwise fill the memory. One record is one
// message, so this is also the largest row a result may have; and it is the
// longest text a value is written as, since a path's has a node as often as it
// is walked. Defaults to 1 GiB, 1073741824; from 65536 to 2147483647.
#ifndef D_CFG_NEO4J_MESSAGE_MAX
    #define D_CFG_NEO4J_MESSAGE_MAX 1073741824
#endif  // D_CFG_NEO4J_MESSAGE_MAX

// 1.2.2
// D_CFG_NEO4J_DEPTH_MAX
//   knob: how many lists, maps, nodes, relationships and paths may nest one in
// another in a value, read or sent; the record it is in, or the parameters it
// is one of, does not count. The layer reads a value by calls that nest as the
// value does, so the limit bounds the stack a server can make it use. Defaults
// to 128; from 8 to 4096.
#ifndef D_CFG_NEO4J_DEPTH_MAX
    #define D_CFG_NEO4J_DEPTH_MAX 128
#endif  // D_CFG_NEO4J_DEPTH_MAX

// 1.3    Results
//------------------------------------------------------------------------------
// 1.3.1
// D_CFG_NEO4J_FETCH_SIZE
//   knob: how many records the layer asks the server for at a time, which the
// server then sends without waiting. More is faster over a slow network, and
// holds more of a result on the way. Defaults to 1000, as Neo4j's own drivers
// have it; from 1 to 2147483647.
#ifndef D_CFG_NEO4J_FETCH_SIZE
    #define D_CFG_NEO4J_FETCH_SIZE 1000
#endif  // D_CFG_NEO4J_FETCH_SIZE


//==============================================================================
// 2.  VALIDATION
//==============================================================================

// 2.1    Knob validation
//------------------------------------------------------------------------------
// validation: #if reads the knob as a number, so it must be 0 or 1
#if !D_CFG_IS_BOOL(D_CFG_NEO4J)
    #error "D_CFG_NEO4J must be 0 or 1"
#endif

// validation: room for a chunk at least, and no more than an int counts
#if ( ((D_CFG_NEO4J_MESSAGE_MAX + 0) < 65536) ||                               \
      ((D_CFG_NEO4J_MESSAGE_MAX + 0) > 2147483647) )
    #error "D_CFG_NEO4J_MESSAGE_MAX must be 65536 to 2147483647"
#endif

// validation: a node's own values take a few levels, and a stack has an end
#if ( ((D_CFG_NEO4J_DEPTH_MAX + 0) < 8) ||                                     \
      ((D_CFG_NEO4J_DEPTH_MAX + 0) > 4096) )
    #error "D_CFG_NEO4J_DEPTH_MAX must be 8 to 4096"
#endif

// validation: at least one record, and no more than an int counts
#if ( ((D_CFG_NEO4J_FETCH_SIZE + 0) < 1) ||                                    \
      ((D_CFG_NEO4J_FETCH_SIZE + 0) > 2147483647) )
    #error "D_CFG_NEO4J_FETCH_SIZE must be 1 to 2147483647"
#endif


//==============================================================================
// 3.  RESOLVED VALUES
//==============================================================================

// 3.1    Effective values
//------------------------------------------------------------------------------
// 3.1.1
// D_INTERNAL_NEO4J
//   brief: 1 when the layer is built as a client, 0 when it is built as stubs;
// the sources choose their implementation by it.
#if D_CFG_IS_ON(D_CFG_NEO4J)
    #define D_INTERNAL_NEO4J 1
#else
    #define D_INTERNAL_NEO4J 0
#endif

// 3.1.2
// D_INTERNAL_NEO4J_MESSAGE_MAX
//   brief: D_CFG_NEO4J_MESSAGE_MAX, as a size.
#define D_INTERNAL_NEO4J_MESSAGE_MAX ((size_t)(D_CFG_NEO4J_MESSAGE_MAX))

// 3.1.3
// D_INTERNAL_NEO4J_DEPTH_MAX
//   brief: D_CFG_NEO4J_DEPTH_MAX, as a count of levels.
#define D_INTERNAL_NEO4J_DEPTH_MAX   ((unsigned)(D_CFG_NEO4J_DEPTH_MAX))

// 3.1.4
// D_INTERNAL_NEO4J_FETCH_SIZE
//   brief: D_CFG_NEO4J_FETCH_SIZE, which the sources read through this name.
#define D_INTERNAL_NEO4J_FETCH_SIZE  (D_CFG_NEO4J_FETCH_SIZE + 0)


#endif  // DJINTERP_CONFIG_C_DB_NEO4J_CFG_NEO4J_COMMON_H
