/*******************************************************************************
* djinterp [db]                                                    db2_codes.hpp
*
* The values of db2.hpp's DDb2Type, as #defines. Each value is defined and
* commented here and nowhere else: db2.hpp's enum takes its values from these
* names. This file includes nothing and defines nothing but these names, each
* ending in _V, so a program can take every value without the module, and any
* value works in #if.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/db/cpp/db2/db2_codes.hpp"
*     if (value == D_DB2_TYPE_NONE_V)
*         ...
*   or include db2.hpp, which includes this file.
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
* path:      /inc/djinterp/modules/db/cpp/db2/db2_codes.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.31
*                                                            revised: 2026.12.31
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DDb2Type
    --------
    1.  D_DB2_TYPE_NONE_V
    2.  D_DB2_TYPE_SMALLINT_V
    3.  D_DB2_TYPE_INTEGER_V
    4.  D_DB2_TYPE_BIGINT_V
    5.  D_DB2_TYPE_DECIMAL_V
    6.  D_DB2_TYPE_DECFLOAT_V
    7.  D_DB2_TYPE_REAL_V
    8.  D_DB2_TYPE_DOUBLE_V
    9.  D_DB2_TYPE_CHAR_V
    10. D_DB2_TYPE_VARCHAR_V
    11. D_DB2_TYPE_CLOB_V
    12. D_DB2_TYPE_GRAPHIC_V
    13. D_DB2_TYPE_VARGRAPHIC_V
    14. D_DB2_TYPE_DBCLOB_V
    15. D_DB2_TYPE_BINARY_V
    16. D_DB2_TYPE_VARBINARY_V
    17. D_DB2_TYPE_BLOB_V
    18. D_DB2_TYPE_DATE_V
    19. D_DB2_TYPE_TIME_V
    20. D_DB2_TYPE_TIMESTAMP_V
    21. D_DB2_TYPE_XML_V
    22. D_DB2_TYPE_BOOLEAN_V
    23. D_DB2_TYPE_ROWID_V
    24. D_DB2_TYPE_UNKNOWN_V
*/

#ifndef DJINTERP_DB_DB2_CODES_HPP
#define DJINTERP_DB_DB2_CODES_HPP 1


//==============================================================================
// 1.  DDb2Type
//==============================================================================
// DDb2Type's values (db2.hpp, 1).

// 1.1
// D_DB2_TYPE_NONE_V
//   value: no type.
#define D_DB2_TYPE_NONE_V        0x00

// 1.2
// D_DB2_TYPE_SMALLINT_V
//   value: 16-bit signed integer.
#define D_DB2_TYPE_SMALLINT_V    0x01

// 1.3
// D_DB2_TYPE_INTEGER_V
//   value: 32-bit signed integer.
#define D_DB2_TYPE_INTEGER_V     0x02

// 1.4
// D_DB2_TYPE_BIGINT_V
//   value: 64-bit signed integer.
#define D_DB2_TYPE_BIGINT_V      0x03

// 1.5
// D_DB2_TYPE_DECIMAL_V
//   value: packed decimal (alias NUMERIC).
#define D_DB2_TYPE_DECIMAL_V     0x04

// 1.6
// D_DB2_TYPE_DECFLOAT_V
//   value: IEEE-754 decimal floating point.
#define D_DB2_TYPE_DECFLOAT_V    0x05

// 1.7
// D_DB2_TYPE_REAL_V
//   value: 32-bit IEEE-754.
#define D_DB2_TYPE_REAL_V        0x06

// 1.8
// D_DB2_TYPE_DOUBLE_V
//   value: 64-bit IEEE-754 (alias FLOAT).
#define D_DB2_TYPE_DOUBLE_V      0x07

// 1.9
// D_DB2_TYPE_CHAR_V
//   value: fixed-length single-byte.
#define D_DB2_TYPE_CHAR_V        0x10

// 1.10
// D_DB2_TYPE_VARCHAR_V
//   value: varying-length single-byte.
#define D_DB2_TYPE_VARCHAR_V     0x11

// 1.11
// D_DB2_TYPE_CLOB_V
//   value: character large object.
#define D_DB2_TYPE_CLOB_V        0x12

// 1.12
// D_DB2_TYPE_GRAPHIC_V
//   value: fixed-length double-byte.
#define D_DB2_TYPE_GRAPHIC_V     0x13

// 1.13
// D_DB2_TYPE_VARGRAPHIC_V
//   value: varying-length double-byte.
#define D_DB2_TYPE_VARGRAPHIC_V  0x14

// 1.14
// D_DB2_TYPE_DBCLOB_V
//   value: double-byte character large object.
#define D_DB2_TYPE_DBCLOB_V      0x15

// 1.15
// D_DB2_TYPE_BINARY_V
//   value: fixed-length binary.
#define D_DB2_TYPE_BINARY_V      0x20

// 1.16
// D_DB2_TYPE_VARBINARY_V
//   value: varying-length binary.
#define D_DB2_TYPE_VARBINARY_V   0x21

// 1.17
// D_DB2_TYPE_BLOB_V
//   value: binary large object.
#define D_DB2_TYPE_BLOB_V        0x22

// 1.18
// D_DB2_TYPE_DATE_V
//   value: calendar date.
#define D_DB2_TYPE_DATE_V        0x30

// 1.19
// D_DB2_TYPE_TIME_V
//   value: time of day.
#define D_DB2_TYPE_TIME_V        0x31

// 1.20
// D_DB2_TYPE_TIMESTAMP_V
//   value: date + time (+ fractional seconds).
#define D_DB2_TYPE_TIMESTAMP_V   0x32

// 1.21
// D_DB2_TYPE_XML_V
//   value: pureXML document.
#define D_DB2_TYPE_XML_V         0x40

// 1.22
// D_DB2_TYPE_BOOLEAN_V
//   value: true / false (Db2 11.1+).
#define D_DB2_TYPE_BOOLEAN_V     0x41

// 1.23
// D_DB2_TYPE_ROWID_V
//   value: row identifier.
#define D_DB2_TYPE_ROWID_V       0x42

// 1.24
// D_DB2_TYPE_UNKNOWN_V
//   value: a type this layer does not recognize.
#define D_DB2_TYPE_UNKNOWN_V     0xFF


#endif  // DJINTERP_DB_DB2_CODES_HPP
