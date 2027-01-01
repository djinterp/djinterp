/*******************************************************************************
* djinterp [db]                                              cassandra_codes.hpp
*
* The values of cassandra.hpp's enums, as #defines: DCassandraProtocolVersion,
* DCassandraType. Each value is defined and commented here and nowhere else:
* cassandra.hpp's enums take their values from these names. This file includes
* nothing and defines nothing but these names, each ending in _V, so a program
* can take every value without the module, and any value works in #if.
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
*                                                            revised: 2026.12.31
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DCassandraProtocolVersion
    -------------------------
    1.  D_CASSANDRA_PROTOCOL_VERSION_AUTO_NEGOTIATE_V
    2.  D_CASSANDRA_PROTOCOL_VERSION_V3_V
    3.  D_CASSANDRA_PROTOCOL_VERSION_V4_V
    4.  D_CASSANDRA_PROTOCOL_VERSION_V5_V
2.  DCassandraType
    --------------
    1.  D_CASSANDRA_TYPE_NONE_V
    2.  D_CASSANDRA_TYPE_ASCII_V
    3.  D_CASSANDRA_TYPE_BIGINT_V
    4.  D_CASSANDRA_TYPE_BLOB_V
    5.  D_CASSANDRA_TYPE_BOOLEAN_V
    6.  D_CASSANDRA_TYPE_COUNTER_V
    7.  D_CASSANDRA_TYPE_DATE_V
    8.  D_CASSANDRA_TYPE_DECIMAL_V
    9.  D_CASSANDRA_TYPE_DOUBLE_V
    10. D_CASSANDRA_TYPE_DURATION_V
    11. D_CASSANDRA_TYPE_FLOAT_V
    12. D_CASSANDRA_TYPE_INET_V
    13. D_CASSANDRA_TYPE_INT_V
    14. D_CASSANDRA_TYPE_SMALLINT_V
    15. D_CASSANDRA_TYPE_TEXT_V
    16. D_CASSANDRA_TYPE_TIME_V
    17. D_CASSANDRA_TYPE_TIMESTAMP_V
    18. D_CASSANDRA_TYPE_TIMEUUID_V
    19. D_CASSANDRA_TYPE_TINYINT_V
    20. D_CASSANDRA_TYPE_UUID_V
    21. D_CASSANDRA_TYPE_VARINT_V
    22. D_CASSANDRA_TYPE_LIST_V
    23. D_CASSANDRA_TYPE_SET_V
    24. D_CASSANDRA_TYPE_MAP_V
    25. D_CASSANDRA_TYPE_TUPLE_V
    26. D_CASSANDRA_TYPE_FROZEN_V
    27. D_CASSANDRA_TYPE_UDT_V
    28. D_CASSANDRA_TYPE_VECTOR_V
    29. D_CASSANDRA_TYPE_UNKNOWN_V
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


//==============================================================================
// 2.  DCassandraType
//==============================================================================
// DCassandraType's values (cassandra.hpp, 1).

// 2.1
// D_CASSANDRA_TYPE_NONE_V
//   value: no type.
#define D_CASSANDRA_TYPE_NONE_V       0x00

// 2.2
// D_CASSANDRA_TYPE_ASCII_V
//   value: US-ASCII text.
#define D_CASSANDRA_TYPE_ASCII_V      0x01

// 2.3
// D_CASSANDRA_TYPE_BIGINT_V
//   value: 64-bit signed integer.
#define D_CASSANDRA_TYPE_BIGINT_V     0x02

// 2.4
// D_CASSANDRA_TYPE_BLOB_V
//   value: arbitrary bytes.
#define D_CASSANDRA_TYPE_BLOB_V       0x03

// 2.5
// D_CASSANDRA_TYPE_BOOLEAN_V
//   value: true / false.
#define D_CASSANDRA_TYPE_BOOLEAN_V    0x04

// 2.6
// D_CASSANDRA_TYPE_COUNTER_V
//   value: distributed 64-bit counter.
#define D_CASSANDRA_TYPE_COUNTER_V    0x05

// 2.7
// D_CASSANDRA_TYPE_DATE_V
//   value: date (no time).
#define D_CASSANDRA_TYPE_DATE_V       0x06

// 2.8
// D_CASSANDRA_TYPE_DECIMAL_V
//   value: arbitrary-precision decimal.
#define D_CASSANDRA_TYPE_DECIMAL_V    0x07

// 2.9
// D_CASSANDRA_TYPE_DOUBLE_V
//   value: 64-bit IEEE-754.
#define D_CASSANDRA_TYPE_DOUBLE_V     0x08

// 2.10
// D_CASSANDRA_TYPE_DURATION_V
//   value: months / days / nanoseconds tuple.
#define D_CASSANDRA_TYPE_DURATION_V   0x09

// 2.11
// D_CASSANDRA_TYPE_FLOAT_V
//   value: 32-bit IEEE-754.
#define D_CASSANDRA_TYPE_FLOAT_V      0x0A

// 2.12
// D_CASSANDRA_TYPE_INET_V
//   value: IPv4 or IPv6 address.
#define D_CASSANDRA_TYPE_INET_V       0x0B

// 2.13
// D_CASSANDRA_TYPE_INT_V
//   value: 32-bit signed integer.
#define D_CASSANDRA_TYPE_INT_V        0x0C

// 2.14
// D_CASSANDRA_TYPE_SMALLINT_V
//   value: 16-bit signed integer.
#define D_CASSANDRA_TYPE_SMALLINT_V   0x0D

// 2.15
// D_CASSANDRA_TYPE_TEXT_V
//   value: UTF-8 text (alias varchar).
#define D_CASSANDRA_TYPE_TEXT_V       0x0E

// 2.16
// D_CASSANDRA_TYPE_TIME_V
//   value: time of day (no date).
#define D_CASSANDRA_TYPE_TIME_V       0x0F

// 2.17
// D_CASSANDRA_TYPE_TIMESTAMP_V
//   value: milliseconds since UNIX epoch.
#define D_CASSANDRA_TYPE_TIMESTAMP_V  0x10

// 2.18
// D_CASSANDRA_TYPE_TIMEUUID_V
//   value: type-1 UUID.
#define D_CASSANDRA_TYPE_TIMEUUID_V   0x11

// 2.19
// D_CASSANDRA_TYPE_TINYINT_V
//   value: 8-bit signed integer.
#define D_CASSANDRA_TYPE_TINYINT_V    0x12

// 2.20
// D_CASSANDRA_TYPE_UUID_V
//   value: type-4 UUID.
#define D_CASSANDRA_TYPE_UUID_V       0x13

// 2.21
// D_CASSANDRA_TYPE_VARINT_V
//   value: arbitrary-precision integer.
#define D_CASSANDRA_TYPE_VARINT_V     0x14

// 2.22
// D_CASSANDRA_TYPE_LIST_V
//   value: ordered, possibly non-unique.
#define D_CASSANDRA_TYPE_LIST_V       0x20

// 2.23
// D_CASSANDRA_TYPE_SET_V
//   value: unordered, unique.
#define D_CASSANDRA_TYPE_SET_V        0x21

// 2.24
// D_CASSANDRA_TYPE_MAP_V
//   value: key -> value mapping.
#define D_CASSANDRA_TYPE_MAP_V        0x22

// 2.25
// D_CASSANDRA_TYPE_TUPLE_V
//   value: heterogeneous fixed-size tuple.
#define D_CASSANDRA_TYPE_TUPLE_V      0x23

// 2.26
// D_CASSANDRA_TYPE_FROZEN_V
//   value: immutable wrapper marker.
#define D_CASSANDRA_TYPE_FROZEN_V     0x24

// 2.27
// D_CASSANDRA_TYPE_UDT_V
//   value: user-defined type instance.
#define D_CASSANDRA_TYPE_UDT_V        0x25

// 2.28
// D_CASSANDRA_TYPE_VECTOR_V
//   value: fixed-dimension float vector.
#define D_CASSANDRA_TYPE_VECTOR_V     0x30

// 2.29
// D_CASSANDRA_TYPE_UNKNOWN_V
//   value: a type this layer does not recognize.
#define D_CASSANDRA_TYPE_UNKNOWN_V    0xFF


#endif  // DJINTERP_DB_CASSANDRA_CODES_HPP
