/*******************************************************************************
* djinterp [db]                                                mariadb_codes.hpp
*
* The values of mariadb.hpp's enums, as #defines: DMysqlFieldType. Each value
* is defined and commented here and nowhere else: mariadb.hpp's enums take their
* values from these names. This file includes nothing and defines nothing but
* these names, each ending in _V, so a program can take every value without the
* module, and any value works in #if.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/db/cpp/mariadb/mariadb_codes.hpp"
*     if (value == D_MYSQL_FIELD_TYPE_TINY_V)
*         ...
*   or include mariadb.hpp, which includes this file.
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
* path:      /inc/djinterp/modules/db/cpp/mariadb/mariadb_codes.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.13
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DMysqlFieldType
    ----------------
    1.  D_MYSQL_FIELD_TYPE_TINY_V
    2.  D_MYSQL_FIELD_TYPE_SHORT_V
    3.  D_MYSQL_FIELD_TYPE_LONG_V
    4.  D_MYSQL_FIELD_TYPE_FLOAT_V
    5.  D_MYSQL_FIELD_TYPE_DOUBLE_V
    6.  D_MYSQL_FIELD_TYPE_NULL_V
    7.  D_MYSQL_FIELD_TYPE_TIMESTAMP_V
    8.  D_MYSQL_FIELD_TYPE_LONGLONG_V
    9.  D_MYSQL_FIELD_TYPE_INT24_V
    10. D_MYSQL_FIELD_TYPE_DATE_V
    11. D_MYSQL_FIELD_TYPE_TIME_V
    12. D_MYSQL_FIELD_TYPE_DATETIME_V
    13. D_MYSQL_FIELD_TYPE_YEAR_V
    14. D_MYSQL_FIELD_TYPE_NEWDATE_V
    15. D_MYSQL_FIELD_TYPE_VARCHAR_V
    16. D_MYSQL_FIELD_TYPE_BIT_V
    17. D_MYSQL_FIELD_TYPE_TIMESTAMP2_V
    18. D_MYSQL_FIELD_TYPE_DATETIME2_V
    19. D_MYSQL_FIELD_TYPE_TIME2_V
    20. D_MYSQL_FIELD_TYPE_JSON_V
    21. D_MYSQL_FIELD_TYPE_NEWDECIMAL_V
    22. D_MYSQL_FIELD_TYPE_ENUM_V
    23. D_MYSQL_FIELD_TYPE_SET_V
    24. D_MYSQL_FIELD_TYPE_TINY_BLOB_V
    25. D_MYSQL_FIELD_TYPE_MEDIUM_BLOB_V
    26. D_MYSQL_FIELD_TYPE_LONG_BLOB_V
    27. D_MYSQL_FIELD_TYPE_BLOB_V
    28. D_MYSQL_FIELD_TYPE_VAR_STRING_V
    29. D_MYSQL_FIELD_TYPE_STRING_V
    30. D_MYSQL_FIELD_TYPE_GEOMETRY_V
*/

#ifndef DJINTERP_DB_MARIADB_CODES_HPP
#define DJINTERP_DB_MARIADB_CODES_HPP 1


//==============================================================================
// 1.  DMysqlFieldType
//==============================================================================
// DMysqlFieldType's values (mariadb.hpp, 1.1.1). The column types of MySQL's
// client/server protocol (MYSQL_TYPE_*), as a column definition carries them;
// MariaDB keeps them.

// 1.1
// D_MYSQL_FIELD_TYPE_TINY_V
//   value: 0x01, MYSQL_TYPE_TINY: TINYINT, 1 byte.
#define D_MYSQL_FIELD_TYPE_TINY_V         0x01

// 1.2
// D_MYSQL_FIELD_TYPE_SHORT_V
//   value: 0x02, MYSQL_TYPE_SHORT: SMALLINT, 2 bytes.
#define D_MYSQL_FIELD_TYPE_SHORT_V        0x02

// 1.3
// D_MYSQL_FIELD_TYPE_LONG_V
//   value: 0x03, MYSQL_TYPE_LONG: INT, 4 bytes.
#define D_MYSQL_FIELD_TYPE_LONG_V         0x03

// 1.4
// D_MYSQL_FIELD_TYPE_FLOAT_V
//   value: 0x04, MYSQL_TYPE_FLOAT: FLOAT, 4 bytes.
#define D_MYSQL_FIELD_TYPE_FLOAT_V        0x04

// 1.5
// D_MYSQL_FIELD_TYPE_DOUBLE_V
//   value: 0x05, MYSQL_TYPE_DOUBLE: DOUBLE, 8 bytes.
#define D_MYSQL_FIELD_TYPE_DOUBLE_V       0x05

// 1.6
// D_MYSQL_FIELD_TYPE_NULL_V
//   value: 0x06, MYSQL_TYPE_NULL: NULL.
#define D_MYSQL_FIELD_TYPE_NULL_V         0x06

// 1.7
// D_MYSQL_FIELD_TYPE_TIMESTAMP_V
//   value: 0x07, MYSQL_TYPE_TIMESTAMP: TIMESTAMP.
#define D_MYSQL_FIELD_TYPE_TIMESTAMP_V    0x07

// 1.8
// D_MYSQL_FIELD_TYPE_LONGLONG_V
//   value: 0x08, MYSQL_TYPE_LONGLONG: BIGINT, 8 bytes.
#define D_MYSQL_FIELD_TYPE_LONGLONG_V     0x08

// 1.9
// D_MYSQL_FIELD_TYPE_INT24_V
//   value: 0x09, MYSQL_TYPE_INT24: MEDIUMINT, 3 bytes.
#define D_MYSQL_FIELD_TYPE_INT24_V        0x09

// 1.10
// D_MYSQL_FIELD_TYPE_DATE_V
//   value: 0x0A, MYSQL_TYPE_DATE: DATE.
#define D_MYSQL_FIELD_TYPE_DATE_V         0x0A

// 1.11
// D_MYSQL_FIELD_TYPE_TIME_V
//   value: 0x0B, MYSQL_TYPE_TIME: TIME.
#define D_MYSQL_FIELD_TYPE_TIME_V         0x0B

// 1.12
// D_MYSQL_FIELD_TYPE_DATETIME_V
//   value: 0x0C, MYSQL_TYPE_DATETIME: DATETIME.
#define D_MYSQL_FIELD_TYPE_DATETIME_V     0x0C

// 1.13
// D_MYSQL_FIELD_TYPE_YEAR_V
//   value: 0x0D, MYSQL_TYPE_YEAR: YEAR.
#define D_MYSQL_FIELD_TYPE_YEAR_V         0x0D

// 1.14
// D_MYSQL_FIELD_TYPE_NEWDATE_V
//   value: 0x0E, MYSQL_TYPE_NEWDATE: the server's internal DATE.
#define D_MYSQL_FIELD_TYPE_NEWDATE_V      0x0E

// 1.15
// D_MYSQL_FIELD_TYPE_VARCHAR_V
//   value: 0x0F, MYSQL_TYPE_VARCHAR: VARCHAR.
#define D_MYSQL_FIELD_TYPE_VARCHAR_V      0x0F

// 1.16
// D_MYSQL_FIELD_TYPE_BIT_V
//   value: 0x10, MYSQL_TYPE_BIT: BIT.
#define D_MYSQL_FIELD_TYPE_BIT_V          0x10

// 1.17
// D_MYSQL_FIELD_TYPE_TIMESTAMP2_V
//   value: 0x11, MYSQL_TYPE_TIMESTAMP2: TIMESTAMP with fractional seconds
// (MySQL 5.6, MariaDB 10.0).
#define D_MYSQL_FIELD_TYPE_TIMESTAMP2_V   0x11

// 1.18
// D_MYSQL_FIELD_TYPE_DATETIME2_V
//   value: 0x12, MYSQL_TYPE_DATETIME2: DATETIME with fractional seconds (MySQL
// 5.6, MariaDB 10.0).
#define D_MYSQL_FIELD_TYPE_DATETIME2_V    0x12

// 1.19
// D_MYSQL_FIELD_TYPE_TIME2_V
//   value: 0x13, MYSQL_TYPE_TIME2: TIME with fractional seconds (MySQL 5.6,
// MariaDB 10.0).
#define D_MYSQL_FIELD_TYPE_TIME2_V        0x13

// 1.20
// D_MYSQL_FIELD_TYPE_JSON_V
//   value: 0xF5, MYSQL_TYPE_JSON: MySQL's binary JSON (5.7.8); MariaDB's JSON
// is LONGTEXT, and never this type.
#define D_MYSQL_FIELD_TYPE_JSON_V         0xF5

// 1.21
// D_MYSQL_FIELD_TYPE_NEWDECIMAL_V
//   value: 0xF6, MYSQL_TYPE_NEWDECIMAL: DECIMAL, as 5.0 and later send it.
#define D_MYSQL_FIELD_TYPE_NEWDECIMAL_V   0xF6

// 1.22
// D_MYSQL_FIELD_TYPE_ENUM_V
//   value: 0xF7, MYSQL_TYPE_ENUM: ENUM.
#define D_MYSQL_FIELD_TYPE_ENUM_V         0xF7

// 1.23
// D_MYSQL_FIELD_TYPE_SET_V
//   value: 0xF8, MYSQL_TYPE_SET: SET.
#define D_MYSQL_FIELD_TYPE_SET_V          0xF8

// 1.24
// D_MYSQL_FIELD_TYPE_TINY_BLOB_V
//   value: 0xF9, MYSQL_TYPE_TINY_BLOB: TINYBLOB and TINYTEXT.
#define D_MYSQL_FIELD_TYPE_TINY_BLOB_V    0xF9

// 1.25
// D_MYSQL_FIELD_TYPE_MEDIUM_BLOB_V
//   value: 0xFA, MYSQL_TYPE_MEDIUM_BLOB: MEDIUMBLOB and MEDIUMTEXT.
#define D_MYSQL_FIELD_TYPE_MEDIUM_BLOB_V  0xFA

// 1.26
// D_MYSQL_FIELD_TYPE_LONG_BLOB_V
//   value: 0xFB, MYSQL_TYPE_LONG_BLOB: LONGBLOB and LONGTEXT.
#define D_MYSQL_FIELD_TYPE_LONG_BLOB_V    0xFB

// 1.27
// D_MYSQL_FIELD_TYPE_BLOB_V
//   value: 0xFC, MYSQL_TYPE_BLOB: BLOB and TEXT.
#define D_MYSQL_FIELD_TYPE_BLOB_V         0xFC

// 1.28
// D_MYSQL_FIELD_TYPE_VAR_STRING_V
//   value: 0xFD, MYSQL_TYPE_VAR_STRING: VARCHAR and VARBINARY.
#define D_MYSQL_FIELD_TYPE_VAR_STRING_V   0xFD

// 1.29
// D_MYSQL_FIELD_TYPE_STRING_V
//   value: 0xFE, MYSQL_TYPE_STRING: CHAR and BINARY.
#define D_MYSQL_FIELD_TYPE_STRING_V       0xFE

// 1.30
// D_MYSQL_FIELD_TYPE_GEOMETRY_V
//   value: 0xFF, MYSQL_TYPE_GEOMETRY: a spatial value.
#define D_MYSQL_FIELD_TYPE_GEOMETRY_V     0xFF


#endif  // DJINTERP_DB_MARIADB_CODES_HPP
