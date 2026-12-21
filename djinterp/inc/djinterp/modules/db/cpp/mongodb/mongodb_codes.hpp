/*******************************************************************************
* djinterp [db]                                                mongodb_codes.hpp
*
* The values of mongodb.hpp's enums, as #defines: DBsonType. Each value is
* defined and commented here and nowhere else: mongodb.hpp's enums take their
* values from these names. This file includes nothing and defines nothing but
* these names, each ending in _V, so a program can take every value without the
* module, and any value works in #if.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/db/cpp/mongodb/mongodb_codes.hpp"
*     if (value == D_BSON_TYPE_EOD_V)
*         ...
*   or include mongodb.hpp, which includes this file.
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
* path:      /inc/djinterp/modules/db/cpp/mongodb/mongodb_codes.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.13
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DBsonType
    ---------
    1.  D_BSON_TYPE_EOD_V
    2.  D_BSON_TYPE_DOUBLE_V
    3.  D_BSON_TYPE_UTF8_V
    4.  D_BSON_TYPE_DOCUMENT_V
    5.  D_BSON_TYPE_ARRAY_V
    6.  D_BSON_TYPE_BINARY_V
    7.  D_BSON_TYPE_UNDEFINED_V
    8.  D_BSON_TYPE_OID_V
    9.  D_BSON_TYPE_BOOL_V
    10. D_BSON_TYPE_DATE_TIME_V
    11. D_BSON_TYPE_NULL_V
    12. D_BSON_TYPE_REGEX_V
    13. D_BSON_TYPE_DBPOINTER_V
    14. D_BSON_TYPE_CODE_V
    15. D_BSON_TYPE_SYMBOL_V
    16. D_BSON_TYPE_CODEWSCOPE_V
    17. D_BSON_TYPE_INT32_V
    18. D_BSON_TYPE_TIMESTAMP_V
    19. D_BSON_TYPE_INT64_V
    20. D_BSON_TYPE_DECIMAL128_V
    21. D_BSON_TYPE_MAXKEY_V
    22. D_BSON_TYPE_MINKEY_V
*/

#ifndef DJINTERP_DB_MONGODB_CODES_HPP
#define DJINTERP_DB_MONGODB_CODES_HPP 1


//==============================================================================
// 1.  DBsonType
//==============================================================================
// DBsonType's values (mongodb.hpp, 1.1.1). BSON's element types, as the BSON
// 1.1 specification numbers them; 0x00 is the byte that ends a document.

// 1.1
// D_BSON_TYPE_EOD_V
//   value: 0x00, the end of a document, not an element's type.
#define D_BSON_TYPE_EOD_V         0x00

// 1.2
// D_BSON_TYPE_DOUBLE_V
//   value: 0x01, double: a 64-bit IEEE 754 binary floating point number.
#define D_BSON_TYPE_DOUBLE_V      0x01

// 1.3
// D_BSON_TYPE_UTF8_V
//   value: 0x02, string: UTF-8 text.
#define D_BSON_TYPE_UTF8_V        0x02

// 1.4
// D_BSON_TYPE_DOCUMENT_V
//   value: 0x03, an embedded document.
#define D_BSON_TYPE_DOCUMENT_V    0x03

// 1.5
// D_BSON_TYPE_ARRAY_V
//   value: 0x04, an array.
#define D_BSON_TYPE_ARRAY_V       0x04

// 1.6
// D_BSON_TYPE_BINARY_V
//   value: 0x05, binary data, with a subtype.
#define D_BSON_TYPE_BINARY_V      0x05

// 1.7
// D_BSON_TYPE_UNDEFINED_V
//   value: 0x06, undefined (deprecated).
#define D_BSON_TYPE_UNDEFINED_V   0x06

// 1.8
// D_BSON_TYPE_OID_V
//   value: 0x07, an ObjectId, 12 bytes.
#define D_BSON_TYPE_OID_V         0x07

// 1.9
// D_BSON_TYPE_BOOL_V
//   value: 0x08, a boolean.
#define D_BSON_TYPE_BOOL_V        0x08

// 1.10
// D_BSON_TYPE_DATE_TIME_V
//   value: 0x09, a UTC datetime, in milliseconds since the epoch.
#define D_BSON_TYPE_DATE_TIME_V   0x09

// 1.11
// D_BSON_TYPE_NULL_V
//   value: 0x0A, null.
#define D_BSON_TYPE_NULL_V        0x0A

// 1.12
// D_BSON_TYPE_REGEX_V
//   value: 0x0B, a regular expression.
#define D_BSON_TYPE_REGEX_V       0x0B

// 1.13
// D_BSON_TYPE_DBPOINTER_V
//   value: 0x0C, a DBPointer (deprecated).
#define D_BSON_TYPE_DBPOINTER_V   0x0C

// 1.14
// D_BSON_TYPE_CODE_V
//   value: 0x0D, JavaScript code.
#define D_BSON_TYPE_CODE_V        0x0D

// 1.15
// D_BSON_TYPE_SYMBOL_V
//   value: 0x0E, a symbol (deprecated).
#define D_BSON_TYPE_SYMBOL_V      0x0E

// 1.16
// D_BSON_TYPE_CODEWSCOPE_V
//   value: 0x0F, JavaScript code with a scope (deprecated).
#define D_BSON_TYPE_CODEWSCOPE_V  0x0F

// 1.17
// D_BSON_TYPE_INT32_V
//   value: 0x10, a 32-bit integer.
#define D_BSON_TYPE_INT32_V       0x10

// 1.18
// D_BSON_TYPE_TIMESTAMP_V
//   value: 0x11, a timestamp, the replication log's.
#define D_BSON_TYPE_TIMESTAMP_V   0x11

// 1.19
// D_BSON_TYPE_INT64_V
//   value: 0x12, a 64-bit integer.
#define D_BSON_TYPE_INT64_V       0x12

// 1.20
// D_BSON_TYPE_DECIMAL128_V
//   value: 0x13, a 128-bit IEEE 754-2008 decimal floating point number.
#define D_BSON_TYPE_DECIMAL128_V  0x13

// 1.21
// D_BSON_TYPE_MAXKEY_V
//   value: 0x7F, MaxKey, which sorts after every other value.
#define D_BSON_TYPE_MAXKEY_V      0x7F

// 1.22
// D_BSON_TYPE_MINKEY_V
//   value: 0xFF, MinKey, which sorts before every other value.
#define D_BSON_TYPE_MINKEY_V      0xFF


#endif  // DJINTERP_DB_MONGODB_CODES_HPP
