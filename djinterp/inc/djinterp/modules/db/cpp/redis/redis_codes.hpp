/*******************************************************************************
* djinterp [db]                                                  redis_codes.hpp
*
* The values of redis.hpp's enums, as #defines: DRedisRespVersion. Each value
* is defined and commented here and nowhere else: redis.hpp's enums take their
* values from these names. This file includes nothing and defines nothing but
* these names, each ending in _V, so a program can take every value without the
* module, and any value works in #if.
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
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DRedisRespVersion
    ------------------
    1.  D_REDIS_RESP_VERSION_AUTO_NEGOTIATE_V
    2.  D_REDIS_RESP_VERSION_RESP2_V
    3.  D_REDIS_RESP_VERSION_RESP3_V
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


#endif  // DJINTERP_DB_REDIS_CODES_HPP
