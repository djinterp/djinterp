/*******************************************************************************
* djinterp [db]                                               dynamodb_codes.hpp
*
* The values of dynamodb.hpp's DDynamodbAttributeType, as #defines. Each value
* is defined and commented here and nowhere else: dynamodb.hpp's enum takes its
* values from these names. This file includes nothing and defines nothing but
* these names, each ending in _V, so a program can take every value without the
* module, and any value works in #if.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/db/cpp/dynamodb/dynamodb_codes.hpp"
*     if (value == D_DYNAMODB_ATTRIBUTE_TYPE_NONE_V)
*         ...
*   or include dynamodb.hpp, which includes this file.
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
* path:      /inc/djinterp/modules/db/cpp/dynamodb/dynamodb_codes.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.31
*                                                            revised: 2026.12.31
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DDynamodbAttributeType
    ----------------------
    1.  D_DYNAMODB_ATTRIBUTE_TYPE_NONE_V
    2.  D_DYNAMODB_ATTRIBUTE_TYPE_STRING_V
    3.  D_DYNAMODB_ATTRIBUTE_TYPE_NUMBER_V
    4.  D_DYNAMODB_ATTRIBUTE_TYPE_BINARY_V
    5.  D_DYNAMODB_ATTRIBUTE_TYPE_BOOLEAN_V
    6.  D_DYNAMODB_ATTRIBUTE_TYPE_NULL_VALUE_V
    7.  D_DYNAMODB_ATTRIBUTE_TYPE_MAP_V
    8.  D_DYNAMODB_ATTRIBUTE_TYPE_LIST_V
    9.  D_DYNAMODB_ATTRIBUTE_TYPE_STRING_SET_V
    10. D_DYNAMODB_ATTRIBUTE_TYPE_NUMBER_SET_V
    11. D_DYNAMODB_ATTRIBUTE_TYPE_BINARY_SET_V
    12. D_DYNAMODB_ATTRIBUTE_TYPE_UNKNOWN_V
*/

#ifndef DJINTERP_DB_DYNAMODB_CODES_HPP
#define DJINTERP_DB_DYNAMODB_CODES_HPP 1


//==============================================================================
// 1.  DDynamodbAttributeType
//==============================================================================
// DDynamodbAttributeType's values (dynamodb.hpp, 1).

// 1.1
// D_DYNAMODB_ATTRIBUTE_TYPE_NONE_V
//   value: no type.
#define D_DYNAMODB_ATTRIBUTE_TYPE_NONE_V        0x00

// 1.2
// D_DYNAMODB_ATTRIBUTE_TYPE_STRING_V
//   value: "S": UTF-8 string.
#define D_DYNAMODB_ATTRIBUTE_TYPE_STRING_V      0x01

// 1.3
// D_DYNAMODB_ATTRIBUTE_TYPE_NUMBER_V
//   value: "N": number (sent as a string).
#define D_DYNAMODB_ATTRIBUTE_TYPE_NUMBER_V      0x02

// 1.4
// D_DYNAMODB_ATTRIBUTE_TYPE_BINARY_V
//   value: "B": binary blob.
#define D_DYNAMODB_ATTRIBUTE_TYPE_BINARY_V      0x03

// 1.5
// D_DYNAMODB_ATTRIBUTE_TYPE_BOOLEAN_V
//   value: "BOOL": boolean.
#define D_DYNAMODB_ATTRIBUTE_TYPE_BOOLEAN_V     0x04

// 1.6
// D_DYNAMODB_ATTRIBUTE_TYPE_NULL_VALUE_V
//   value: "NULL": explicit null.
#define D_DYNAMODB_ATTRIBUTE_TYPE_NULL_VALUE_V  0x05

// 1.7
// D_DYNAMODB_ATTRIBUTE_TYPE_MAP_V
//   value: "M": nested attribute map.
#define D_DYNAMODB_ATTRIBUTE_TYPE_MAP_V         0x10

// 1.8
// D_DYNAMODB_ATTRIBUTE_TYPE_LIST_V
//   value: "L": ordered list of values.
#define D_DYNAMODB_ATTRIBUTE_TYPE_LIST_V        0x11

// 1.9
// D_DYNAMODB_ATTRIBUTE_TYPE_STRING_SET_V
//   value: "SS": set of strings.
#define D_DYNAMODB_ATTRIBUTE_TYPE_STRING_SET_V  0x20

// 1.10
// D_DYNAMODB_ATTRIBUTE_TYPE_NUMBER_SET_V
//   value: "NS": set of numbers.
#define D_DYNAMODB_ATTRIBUTE_TYPE_NUMBER_SET_V  0x21

// 1.11
// D_DYNAMODB_ATTRIBUTE_TYPE_BINARY_SET_V
//   value: "BS": set of binary blobs.
#define D_DYNAMODB_ATTRIBUTE_TYPE_BINARY_SET_V  0x22

// 1.12
// D_DYNAMODB_ATTRIBUTE_TYPE_UNKNOWN_V
//   value: a descriptor this layer does not recognize.
#define D_DYNAMODB_ATTRIBUTE_TYPE_UNKNOWN_V     0xFF


#endif  // DJINTERP_DB_DYNAMODB_CODES_HPP
