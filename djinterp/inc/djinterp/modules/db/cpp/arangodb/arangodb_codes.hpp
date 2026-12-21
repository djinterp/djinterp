/*******************************************************************************
* djinterp [db]                                               arangodb_codes.hpp
*
* The values of arangodb.hpp's enums, as #defines: DVpackType. Each value is
* defined and commented here and nowhere else: arangodb.hpp's enums take their
* values from these names. This file includes nothing and defines nothing but
* these names, each ending in _V, so a program can take every value without the
* module, and any value works in #if.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/db/cpp/arangodb/arangodb_codes.hpp"
*     if (value == D_VPACK_TYPE_NONE_V)
*         ...
*   or include arangodb.hpp, which includes this file.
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
* path:      /inc/djinterp/modules/db/cpp/arangodb/arangodb_codes.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.13
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DVpackType
    ----------
    1.  D_VPACK_TYPE_NONE_V
    2.  D_VPACK_TYPE_NULL_V
    3.  D_VPACK_TYPE_BOOL_FALSE_V
    4.  D_VPACK_TYPE_BOOL_TRUE_V
    5.  D_VPACK_TYPE_DOUBLE_V
    6.  D_VPACK_TYPE_UTC_DATE_V
    7.  D_VPACK_TYPE_EXTERNAL_V
    8.  D_VPACK_TYPE_MIN_KEY_V
    9.  D_VPACK_TYPE_MAX_KEY_V
    10. D_VPACK_TYPE_INT_V
    11. D_VPACK_TYPE_UINT_V
    12. D_VPACK_TYPE_SMALL_INT_V
    13. D_VPACK_TYPE_STRING_V
    14. D_VPACK_TYPE_LONG_STRING_V
    15. D_VPACK_TYPE_BINARY_V
    16. D_VPACK_TYPE_BCD_V
    17. D_VPACK_TYPE_ARRAY_V
    18. D_VPACK_TYPE_OBJECT_V
    19. D_VPACK_TYPE_CUSTOM_V
*/

#ifndef DJINTERP_DB_ARANGODB_CODES_HPP
#define DJINTERP_DB_ARANGODB_CODES_HPP 1


//==============================================================================
// 1.  DVpackType
//==============================================================================
// DVpackType's values (arangodb.hpp). VelocyPack's head bytes, as its
// specification numbers them. Where a type's head bytes run over a range, the
// value is the first of it.

// 1.1
// D_VPACK_TYPE_NONE_V
//   value: 0x00, none: no value.
#define D_VPACK_TYPE_NONE_V         0x00

// 1.2
// D_VPACK_TYPE_NULL_V
//   value: 0x18, null.
#define D_VPACK_TYPE_NULL_V         0x18

// 1.3
// D_VPACK_TYPE_BOOL_FALSE_V
//   value: 0x19, false.
#define D_VPACK_TYPE_BOOL_FALSE_V   0x19

// 1.4
// D_VPACK_TYPE_BOOL_TRUE_V
//   value: 0x1A, true.
#define D_VPACK_TYPE_BOOL_TRUE_V    0x1A

// 1.5
// D_VPACK_TYPE_DOUBLE_V
//   value: 0x1B, a 64-bit IEEE 754 binary floating point number.
#define D_VPACK_TYPE_DOUBLE_V       0x1B

// 1.6
// D_VPACK_TYPE_UTC_DATE_V
//   value: 0x1C, a UTC date, in milliseconds since the epoch.
#define D_VPACK_TYPE_UTC_DATE_V     0x1C

// 1.7
// D_VPACK_TYPE_EXTERNAL_V
//   value: 0x1D, external: a pointer, in memory only.
#define D_VPACK_TYPE_EXTERNAL_V     0x1D

// 1.8
// D_VPACK_TYPE_MIN_KEY_V
//   value: 0x1E, MinKey, which sorts before every other value.
#define D_VPACK_TYPE_MIN_KEY_V      0x1E

// 1.9
// D_VPACK_TYPE_MAX_KEY_V
//   value: 0x1F, MaxKey, which sorts after every other value.
#define D_VPACK_TYPE_MAX_KEY_V      0x1F

// 1.10
// D_VPACK_TYPE_INT_V
//   value: 0x20, a signed integer of 1 byte; 0x20 to 0x27 take 1 to 8.
#define D_VPACK_TYPE_INT_V          0x20

// 1.11
// D_VPACK_TYPE_UINT_V
//   value: 0x28, an unsigned integer of 1 byte; 0x28 to 0x2F take 1 to 8.
#define D_VPACK_TYPE_UINT_V         0x28

// 1.12
// D_VPACK_TYPE_SMALL_INT_V
//   value: 0x30, the small integer 0; 0x30 to 0x39 are 0 to 9, and 0x3A to 0x3F
// are -6 to -1.
#define D_VPACK_TYPE_SMALL_INT_V    0x30

// 1.13
// D_VPACK_TYPE_STRING_V
//   value: 0x40, the empty string; 0x40 to 0xBE are UTF-8 strings of 0 to 126
// bytes.
#define D_VPACK_TYPE_STRING_V       0x40

// 1.14
// D_VPACK_TYPE_LONG_STRING_V
//   value: 0xBF, a UTF-8 string of any length, the length in 8 bytes.
#define D_VPACK_TYPE_LONG_STRING_V  0xBF

// 1.15
// D_VPACK_TYPE_BINARY_V
//   value: 0xC0, binary data, its length in 1 byte; 0xC0 to 0xC7 take 1 to 8.
#define D_VPACK_TYPE_BINARY_V       0xC0

// 1.16
// D_VPACK_TYPE_BCD_V
//   value: 0xC8, a positive BCD number; 0xC8 to 0xCF are positive, 0xD0 to 0xD7
// negative.
#define D_VPACK_TYPE_BCD_V          0xC8

// 1.17
// D_VPACK_TYPE_ARRAY_V
//   value: 0x01, the empty array, the first of the arrays' head bytes: 0x01 to
// 0x09, and 0x13 compact.
#define D_VPACK_TYPE_ARRAY_V        0x01

// 1.18
// D_VPACK_TYPE_OBJECT_V
//   value: 0x0B, an object, its index table sorted, offsets in 1 byte: the
// first non-empty object's head byte (0x0A is the empty object, 0x0B to 0x12
// the others, 0x14 compact).
#define D_VPACK_TYPE_OBJECT_V       0x0B

// 1.19
// D_VPACK_TYPE_CUSTOM_V
//   value: 0xF0, a custom type; 0xF0 to 0xFF are custom types.
#define D_VPACK_TYPE_CUSTOM_V       0xF0


#endif  // DJINTERP_DB_ARANGODB_CODES_HPP
