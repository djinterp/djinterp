/*******************************************************************************
* djinterp [db]                                                 sqlite_codes.hpp
*
* The values of sqlite.hpp's enums, as #defines: DSqliteOpenFlag. Each value is
* defined and commented here and nowhere else: sqlite.hpp's enums take their
* values from these names. This file includes nothing and defines nothing but
* these names, each ending in _V, so a program can take every value without the
* module, and any value works in #if.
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
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DSqliteOpenFlag
    ----------------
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


#endif  // DJINTERP_DB_SQLITE_CODES_HPP
