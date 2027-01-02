/*******************************************************************************
* djinterp [db]                                                  redis_codes.hpp
*
* The values of redis.hpp's enums, as #defines: DRedisRespVersion, DRedisType.
* Each value is defined and commented here and nowhere else: redis.hpp's enums
* take their values from these names. This file includes nothing and defines
* nothing but these names, each ending in _V, so a program can take every value
* without the module, and any value works in #if.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/db/cpp/redis/redis_codes.hpp"
*     if (value == D_REDIS_RESP_VERSION_AUTO_NEGOTIATE_V)
*         ...
*   or include redis.hpp, which includes this file.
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
* path:      /inc/djinterp/modules/db/cpp/redis/redis_codes.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.13
*                                                            revised: 2026.12.31
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DRedisRespVersion
    -----------------
    1.  D_REDIS_RESP_VERSION_AUTO_NEGOTIATE_V
    2.  D_REDIS_RESP_VERSION_RESP2_V
    3.  D_REDIS_RESP_VERSION_RESP3_V
2.  DRedisType
    ----------
    1.  D_REDIS_TYPE_NONE_V
    2.  D_REDIS_TYPE_STRING_V
    3.  D_REDIS_TYPE_LIST_V
    4.  D_REDIS_TYPE_HASH_V
    5.  D_REDIS_TYPE_SET_V
    6.  D_REDIS_TYPE_ZSET_V
    7.  D_REDIS_TYPE_STREAM_V
    8.  D_REDIS_TYPE_REJSON_V
    9.  D_REDIS_TYPE_RSEARCH_INDEX_V
    10. D_REDIS_TYPE_RGRAPH_V
    11. D_REDIS_TYPE_RTS_V
    12. D_REDIS_TYPE_RBLOOM_V
    13. D_REDIS_TYPE_UNKNOWN_V
*/

#ifndef DJINTERP_DB_REDIS_CODES_HPP
#define DJINTERP_DB_REDIS_CODES_HPP 1


//==============================================================================
// 1.  DRedisRespVersion
//==============================================================================
// DRedisRespVersion's values (redis.hpp). The versions of RESP, Redis's
// protocol, as HELLO's protover takes them; 0 is the layer's own.

// 1.1
// D_REDIS_RESP_VERSION_AUTO_NEGOTIATE_V
//   value: 0, the layer's own: let the client decide.
#define D_REDIS_RESP_VERSION_AUTO_NEGOTIATE_V  0

// 1.2
// D_REDIS_RESP_VERSION_RESP2_V
//   value: 2, RESP2, every Redis's.
#define D_REDIS_RESP_VERSION_RESP2_V           2

// 1.3
// D_REDIS_RESP_VERSION_RESP3_V
//   value: 3, RESP3 (Redis 6).
#define D_REDIS_RESP_VERSION_RESP3_V           3


//==============================================================================
// 2.  DRedisType
//==============================================================================
// DRedisType's values (redis.hpp, 1).

// 2.1
// D_REDIS_TYPE_NONE_V
//   value: no type: the key does not exist.
#define D_REDIS_TYPE_NONE_V           0x00

// 2.2
// D_REDIS_TYPE_STRING_V
//   value: Strings (binary-safe up to 512 MB).
#define D_REDIS_TYPE_STRING_V         0x01

// 2.3
// D_REDIS_TYPE_LIST_V
//   value: Lists (linked list of strings).
#define D_REDIS_TYPE_LIST_V           0x02

// 2.4
// D_REDIS_TYPE_HASH_V
//   value: Hashes (string -> string maps).
#define D_REDIS_TYPE_HASH_V           0x03

// 2.5
// D_REDIS_TYPE_SET_V
//   value: Sets (unordered string sets).
#define D_REDIS_TYPE_SET_V            0x04

// 2.6
// D_REDIS_TYPE_ZSET_V
//   value: Sorted sets (member + score).
#define D_REDIS_TYPE_ZSET_V           0x05

// 2.7
// D_REDIS_TYPE_STREAM_V
//   value: Streams (Redis 5.0+).
#define D_REDIS_TYPE_STREAM_V         0x06

// 2.8
// D_REDIS_TYPE_REJSON_V
//   value: ReJSON / RedisJSON.
#define D_REDIS_TYPE_REJSON_V         0x10

// 2.9
// D_REDIS_TYPE_RSEARCH_INDEX_V
//   value: RediSearch index.
#define D_REDIS_TYPE_RSEARCH_INDEX_V  0x11

// 2.10
// D_REDIS_TYPE_RGRAPH_V
//   value: RedisGraph graph.
#define D_REDIS_TYPE_RGRAPH_V         0x12

// 2.11
// D_REDIS_TYPE_RTS_V
//   value: RedisTimeSeries series.
#define D_REDIS_TYPE_RTS_V            0x13

// 2.12
// D_REDIS_TYPE_RBLOOM_V
//   value: RedisBloom filter.
#define D_REDIS_TYPE_RBLOOM_V         0x14

// 2.13
// D_REDIS_TYPE_UNKNOWN_V
//   value: a type this layer does not recognize.
#define D_REDIS_TYPE_UNKNOWN_V        0xFF


#endif  // DJINTERP_DB_REDIS_CODES_HPP
