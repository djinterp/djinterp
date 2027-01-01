/*******************************************************************************
* djinterp [db]                                                 sqlite_codes.hpp
*
* The values of sqlite.hpp's enums, as #defines: DSqliteOpenFlag,
* DSqliteDeclaredType. Each value is defined and commented here and nowhere
* else: sqlite.hpp's enums take their values from these names. This file
* includes nothing and defines nothing but these names, each ending in _V, so a
* program can take every value without the module, and any value works in #if.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/db/cpp/sqlite/sqlite_codes.hpp"
*     if (value == D_SQLITE_OPEN_FLAG_READONLY_V)
*         ...
*   or include sqlite.hpp, which includes this file.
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
* path:      /inc/djinterp/modules/db/cpp/sqlite/sqlite_codes.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.13
*                                                            revised: 2026.12.31
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DSqliteOpenFlag
    ---------------
    1.  D_SQLITE_OPEN_FLAG_READONLY_V
    2.  D_SQLITE_OPEN_FLAG_READWRITE_V
    3.  D_SQLITE_OPEN_FLAG_CREATE_V
    4.  D_SQLITE_OPEN_FLAG_URI_V
    5.  D_SQLITE_OPEN_FLAG_MEMORY_V
    6.  D_SQLITE_OPEN_FLAG_NOMUTEX_V
    7.  D_SQLITE_OPEN_FLAG_FULLMUTEX_V
    8.  D_SQLITE_OPEN_FLAG_SHARED_CACHE_V
    9.  D_SQLITE_OPEN_FLAG_PRIVATE_CACHE_V
    10. D_SQLITE_OPEN_FLAG_NOFOLLOW_V
    11. D_SQLITE_OPEN_FLAG_READ_ONLY_V
    12. D_SQLITE_OPEN_FLAG_READ_WRITE_V
2.  DSqliteDeclaredType
    -------------------
    1.  D_SQLITE_DECLARED_TYPE_INT_V
    2.  D_SQLITE_DECLARED_TYPE_INTEGER_V
    3.  D_SQLITE_DECLARED_TYPE_TINYINT_V
    4.  D_SQLITE_DECLARED_TYPE_SMALLINT_V
    5.  D_SQLITE_DECLARED_TYPE_MEDIUMINT_V
    6.  D_SQLITE_DECLARED_TYPE_BIGINT_V
    7.  D_SQLITE_DECLARED_TYPE_INT2_V
    8.  D_SQLITE_DECLARED_TYPE_INT8_V
    9.  D_SQLITE_DECLARED_TYPE_BOOLEAN_V
    10. D_SQLITE_DECLARED_TYPE_TEXT_V
    11. D_SQLITE_DECLARED_TYPE_VARCHAR_V
    12. D_SQLITE_DECLARED_TYPE_CHARACTER_V
    13. D_SQLITE_DECLARED_TYPE_CLOB_V
    14. D_SQLITE_DECLARED_TYPE_NCHAR_V
    15. D_SQLITE_DECLARED_TYPE_NVARCHAR_V
    16. D_SQLITE_DECLARED_TYPE_REAL_V
    17. D_SQLITE_DECLARED_TYPE_DOUBLE_V
    18. D_SQLITE_DECLARED_TYPE_FLOAT_V
    19. D_SQLITE_DECLARED_TYPE_NUMERIC_V
    20. D_SQLITE_DECLARED_TYPE_DECIMAL_V
    21. D_SQLITE_DECLARED_TYPE_DATE_V
    22. D_SQLITE_DECLARED_TYPE_DATETIME_V
    23. D_SQLITE_DECLARED_TYPE_TIMESTAMP_V
    24. D_SQLITE_DECLARED_TYPE_BLOB_V
    25. D_SQLITE_DECLARED_TYPE_ANY_V
    26. D_SQLITE_DECLARED_TYPE_UNKNOWN_V
*/

#ifndef DJINTERP_DB_SQLITE_CODES_HPP
#define DJINTERP_DB_SQLITE_CODES_HPP 1


//==============================================================================
// 1.  DSqliteOpenFlag
//==============================================================================
// DSqliteOpenFlag's values (sqlite.hpp, 3.1.1). sqlite3_open_v2's flags, as
// SQLite numbers them (SQLITE_OPEN_*).

// 1.1
// D_SQLITE_OPEN_FLAG_READONLY_V
//   value: 0x00000001, SQLITE_OPEN_READONLY: open for reading.
#define D_SQLITE_OPEN_FLAG_READONLY_V       0x00000001

// 1.2
// D_SQLITE_OPEN_FLAG_READWRITE_V
//   value: 0x00000002, SQLITE_OPEN_READWRITE: open for reading and writing.
#define D_SQLITE_OPEN_FLAG_READWRITE_V      0x00000002

// 1.3
// D_SQLITE_OPEN_FLAG_CREATE_V
//   value: 0x00000004, SQLITE_OPEN_CREATE: create the file if it is missing.
#define D_SQLITE_OPEN_FLAG_CREATE_V         0x00000004

// 1.4
// D_SQLITE_OPEN_FLAG_URI_V
//   value: 0x00000040, SQLITE_OPEN_URI: read the name as a URI.
#define D_SQLITE_OPEN_FLAG_URI_V            0x00000040

// 1.5
// D_SQLITE_OPEN_FLAG_MEMORY_V
//   value: 0x00000080, SQLITE_OPEN_MEMORY: an in-memory database.
#define D_SQLITE_OPEN_FLAG_MEMORY_V         0x00000080

// 1.6
// D_SQLITE_OPEN_FLAG_NOMUTEX_V
//   value: 0x00008000, SQLITE_OPEN_NOMUTEX: the multi-thread mode.
#define D_SQLITE_OPEN_FLAG_NOMUTEX_V        0x00008000

// 1.7
// D_SQLITE_OPEN_FLAG_FULLMUTEX_V
//   value: 0x00010000, SQLITE_OPEN_FULLMUTEX: the serialized mode.
#define D_SQLITE_OPEN_FLAG_FULLMUTEX_V      0x00010000

// 1.8
// D_SQLITE_OPEN_FLAG_SHARED_CACHE_V
//   value: 0x00020000, SQLITE_OPEN_SHAREDCACHE: a shared cache.
#define D_SQLITE_OPEN_FLAG_SHARED_CACHE_V   0x00020000

// 1.9
// D_SQLITE_OPEN_FLAG_PRIVATE_CACHE_V
//   value: 0x00040000, SQLITE_OPEN_PRIVATECACHE: a private cache.
#define D_SQLITE_OPEN_FLAG_PRIVATE_CACHE_V  0x00040000

// 1.10
// D_SQLITE_OPEN_FLAG_NOFOLLOW_V
//   value: 0x01000000, SQLITE_OPEN_NOFOLLOW: no symbolic link as the file's
// name (3.31).
#define D_SQLITE_OPEN_FLAG_NOFOLLOW_V       0x01000000

// 1.11
// D_SQLITE_OPEN_FLAG_READ_ONLY_V
//   value: 0x00000001, SQLITE_OPEN_READONLY, by the layer's second name.
#define D_SQLITE_OPEN_FLAG_READ_ONLY_V      0x00000001

// 1.12
// D_SQLITE_OPEN_FLAG_READ_WRITE_V
//   value: 0x00000006, SQLITE_OPEN_READWRITE with SQLITE_OPEN_CREATE, by the
// layer's own name.
#define D_SQLITE_OPEN_FLAG_READ_WRITE_V     0x00000006


//==============================================================================
// 2.  DSqliteDeclaredType
//==============================================================================
// DSqliteDeclaredType's values (sqlite.hpp, 1.1.2).

// 2.1
// D_SQLITE_DECLARED_TYPE_INT_V
//   value: INT, of INTEGER affinity.
#define D_SQLITE_DECLARED_TYPE_INT_V        0x10

// 2.2
// D_SQLITE_DECLARED_TYPE_INTEGER_V
//   value: INTEGER, of INTEGER affinity.
#define D_SQLITE_DECLARED_TYPE_INTEGER_V    0x11

// 2.3
// D_SQLITE_DECLARED_TYPE_TINYINT_V
//   value: TINYINT, of INTEGER affinity.
#define D_SQLITE_DECLARED_TYPE_TINYINT_V    0x12

// 2.4
// D_SQLITE_DECLARED_TYPE_SMALLINT_V
//   value: SMALLINT, of INTEGER affinity.
#define D_SQLITE_DECLARED_TYPE_SMALLINT_V   0x13

// 2.5
// D_SQLITE_DECLARED_TYPE_MEDIUMINT_V
//   value: MEDIUMINT, of INTEGER affinity.
#define D_SQLITE_DECLARED_TYPE_MEDIUMINT_V  0x14

// 2.6
// D_SQLITE_DECLARED_TYPE_BIGINT_V
//   value: BIGINT, of INTEGER affinity.
#define D_SQLITE_DECLARED_TYPE_BIGINT_V     0x15

// 2.7
// D_SQLITE_DECLARED_TYPE_INT2_V
//   value: INT2, of INTEGER affinity.
#define D_SQLITE_DECLARED_TYPE_INT2_V       0x16

// 2.8
// D_SQLITE_DECLARED_TYPE_INT8_V
//   value: INT8, of INTEGER affinity.
#define D_SQLITE_DECLARED_TYPE_INT8_V       0x17

// 2.9
// D_SQLITE_DECLARED_TYPE_BOOLEAN_V
//   value: BOOLEAN, of INTEGER affinity.
#define D_SQLITE_DECLARED_TYPE_BOOLEAN_V    0x18

// 2.10
// D_SQLITE_DECLARED_TYPE_TEXT_V
//   value: TEXT, of TEXT affinity.
#define D_SQLITE_DECLARED_TYPE_TEXT_V       0x20

// 2.11
// D_SQLITE_DECLARED_TYPE_VARCHAR_V
//   value: VARCHAR, of TEXT affinity.
#define D_SQLITE_DECLARED_TYPE_VARCHAR_V    0x21

// 2.12
// D_SQLITE_DECLARED_TYPE_CHARACTER_V
//   value: CHARACTER, of TEXT affinity.
#define D_SQLITE_DECLARED_TYPE_CHARACTER_V  0x22

// 2.13
// D_SQLITE_DECLARED_TYPE_CLOB_V
//   value: CLOB, of TEXT affinity.
#define D_SQLITE_DECLARED_TYPE_CLOB_V       0x23

// 2.14
// D_SQLITE_DECLARED_TYPE_NCHAR_V
//   value: NCHAR, of TEXT affinity.
#define D_SQLITE_DECLARED_TYPE_NCHAR_V      0x24

// 2.15
// D_SQLITE_DECLARED_TYPE_NVARCHAR_V
//   value: NVARCHAR, of TEXT affinity.
#define D_SQLITE_DECLARED_TYPE_NVARCHAR_V   0x25

// 2.16
// D_SQLITE_DECLARED_TYPE_REAL_V
//   value: REAL, of REAL affinity.
#define D_SQLITE_DECLARED_TYPE_REAL_V       0x30

// 2.17
// D_SQLITE_DECLARED_TYPE_DOUBLE_V
//   value: DOUBLE, of REAL affinity.
#define D_SQLITE_DECLARED_TYPE_DOUBLE_V     0x31

// 2.18
// D_SQLITE_DECLARED_TYPE_FLOAT_V
//   value: FLOAT, of REAL affinity.
#define D_SQLITE_DECLARED_TYPE_FLOAT_V      0x32

// 2.19
// D_SQLITE_DECLARED_TYPE_NUMERIC_V
//   value: NUMERIC, of NUMERIC affinity.
#define D_SQLITE_DECLARED_TYPE_NUMERIC_V    0x40

// 2.20
// D_SQLITE_DECLARED_TYPE_DECIMAL_V
//   value: DECIMAL, of NUMERIC affinity.
#define D_SQLITE_DECLARED_TYPE_DECIMAL_V    0x41

// 2.21
// D_SQLITE_DECLARED_TYPE_DATE_V
//   value: DATE, of NUMERIC affinity.
#define D_SQLITE_DECLARED_TYPE_DATE_V       0x42

// 2.22
// D_SQLITE_DECLARED_TYPE_DATETIME_V
//   value: DATETIME, of NUMERIC affinity.
#define D_SQLITE_DECLARED_TYPE_DATETIME_V   0x43

// 2.23
// D_SQLITE_DECLARED_TYPE_TIMESTAMP_V
//   value: TIMESTAMP, of NUMERIC affinity.
#define D_SQLITE_DECLARED_TYPE_TIMESTAMP_V  0x44

// 2.24
// D_SQLITE_DECLARED_TYPE_BLOB_V
//   value: BLOB, of BLOB affinity.
#define D_SQLITE_DECLARED_TYPE_BLOB_V       0x50

// 2.25
// D_SQLITE_DECLARED_TYPE_ANY_V
//   value: ANY, in STRICT tables alone (SQLite 3.37).
#define D_SQLITE_DECLARED_TYPE_ANY_V        0x60

// 2.26
// D_SQLITE_DECLARED_TYPE_UNKNOWN_V
//   value: a declared type this layer does not recognize.
#define D_SQLITE_DECLARED_TYPE_UNKNOWN_V    0x00


#endif  // DJINTERP_DB_SQLITE_CODES_HPP
