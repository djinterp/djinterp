/*******************************************************************************
* djinterp [db]                                              cassandra_codes.hpp
*
* The values of cassandra.hpp's enums, as #defines: DCassandraProtocolVersion.
* Each value is defined and commented here and nowhere else: cassandra.hpp's
* enums take their values from these names. This file includes nothing and
* defines nothing but these names, each ending in _V, so a program can take
* every value without the module, and any value works in #if.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/db/cpp/cassandra/cassandra_codes.hpp"
*     if (value == D_CASSANDRA_PROTOCOL_VERSION_AUTO_NEGOTIATE_V)
*         ...
*   or include cassandra.hpp, which includes this file.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/modules/db/cpp/cassandra/cassandra_codes.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.13
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DCassandraProtocolVersion
    --------------------------
    1.  D_CASSANDRA_PROTOCOL_VERSION_AUTO_NEGOTIATE_V
    2.  D_CASSANDRA_PROTOCOL_VERSION_V3_V
    3.  D_CASSANDRA_PROTOCOL_VERSION_V4_V
    4.  D_CASSANDRA_PROTOCOL_VERSION_V5_V
*/

#ifndef DJINTERP_DB_CASSANDRA_CODES_HPP
#define DJINTERP_DB_CASSANDRA_CODES_HPP 1


//==============================================================================
// 1.  DCassandraProtocolVersion
//==============================================================================
// DCassandraProtocolVersion's values (cassandra.hpp). The versions of
// Cassandra's native protocol, as a frame's version byte carries them; 0 is the
// layer's own.

// 1.1
// D_CASSANDRA_PROTOCOL_VERSION_AUTO_NEGOTIATE_V
//   value: 0, the layer's own: the newest version the server accepts.
#define D_CASSANDRA_PROTOCOL_VERSION_AUTO_NEGOTIATE_V  0

// 1.2
// D_CASSANDRA_PROTOCOL_VERSION_V3_V
//   value: 3, version 3 (Cassandra 2.1).
#define D_CASSANDRA_PROTOCOL_VERSION_V3_V              3

// 1.3
// D_CASSANDRA_PROTOCOL_VERSION_V4_V
//   value: 4, version 4 (Cassandra 2.2).
#define D_CASSANDRA_PROTOCOL_VERSION_V4_V              4

// 1.4
// D_CASSANDRA_PROTOCOL_VERSION_V5_V
//   value: 5, version 5 (Cassandra 4.0).
#define D_CASSANDRA_PROTOCOL_VERSION_V5_V              5


#endif  // DJINTERP_DB_CASSANDRA_CODES_HPP
