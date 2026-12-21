/*******************************************************************************
* djinterp [db]                                                 oracle_codes.hpp
*
* The values of oracle.hpp's enums, as #defines: DOciSqlt, DOciSessionMode.
* Each value is defined and commented here and nowhere else: oracle.hpp's enums
* take their values from these names. This file includes nothing and defines
* nothing but these names, each ending in _V, so a program can take every value
* without the module, and any value works in #if.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/db/cpp/oracle/oracle_codes.hpp"
*     if (value == D_OCI_SQLT_CHR_V)
*         ...
*   or include oracle.hpp, which includes this file.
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
* path:      /inc/djinterp/modules/db/cpp/oracle/oracle_codes.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.13
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DOciSqlt
    --------
    1.  D_OCI_SQLT_CHR_V
    2.  D_OCI_SQLT_STR_V
    3.  D_OCI_SQLT_AFC_V
    4.  D_OCI_SQLT_VCS_V
    5.  D_OCI_SQLT_LNG_V
    6.  D_OCI_SQLT_NUM_V
    7.  D_OCI_SQLT_INT_V
    8.  D_OCI_SQLT_FLT_V
    9.  D_OCI_SQLT_VNU_V
    10. D_OCI_SQLT_PDN_V
    11. D_OCI_SQLT_BFLOAT_V
    12. D_OCI_SQLT_BDOUBLE_V
    13. D_OCI_SQLT_DAT_V
    14. D_OCI_SQLT_TIMESTAMP_V
    15. D_OCI_SQLT_TIMESTAMP_TZ_V
    16. D_OCI_SQLT_TIMESTAMP_LTZ_V
    17. D_OCI_SQLT_INTERVAL_YM_V
    18. D_OCI_SQLT_INTERVAL_DS_V
    19. D_OCI_SQLT_BIN_V
    20. D_OCI_SQLT_LBI_V
    21. D_OCI_SQLT_LVB_V
    22. D_OCI_SQLT_CLOB_V
    23. D_OCI_SQLT_BLOB_V
    24. D_OCI_SQLT_BFILE_V
    25. D_OCI_SQLT_NTY_V
    26. D_OCI_SQLT_REF_V
    27. D_OCI_SQLT_RSET_V
    28. D_OCI_SQLT_RID_V
    29. D_OCI_SQLT_RDD_V
    30. D_OCI_SQLT_NCHAR_V
    31. D_OCI_SQLT_NVARCHAR_V
    32. D_OCI_SQLT_NCLOB_V
    33. D_OCI_SQLT_JSON_V
    34. D_OCI_SQLT_BOL_V
    35. D_OCI_SQLT_XML_V
2.  DOciSessionMode
    ----------------
    1.  D_OCI_SESSION_MODE_DEFAULT_MODE_V
    2.  D_OCI_SESSION_MODE_SYSDBA_V
    3.  D_OCI_SESSION_MODE_SYSOPER_V
    4.  D_OCI_SESSION_MODE_SYSASM_V
    5.  D_OCI_SESSION_MODE_SYSBKP_V
    6.  D_OCI_SESSION_MODE_SYSDGD_V
    7.  D_OCI_SESSION_MODE_SYSKMT_V
    8.  D_OCI_SESSION_MODE_SYSRAC_V
    9.  D_OCI_SESSION_MODE_PRELIM_AUTH_V
*/

#ifndef DJINTERP_DB_ORACLE_CODES_HPP
#define DJINTERP_DB_ORACLE_CODES_HPP 1


//==============================================================================
// 1.  DOciSqlt
//==============================================================================
// DOciSqlt's values (oracle.hpp). Oracle's external data types, as OCI numbers
// them (SQLT_*, ocidfn.h). A national-character type shares its value with its
// character type and differs by its character set form.

// 1.1
// D_OCI_SQLT_CHR_V
//   value: 1, SQLT_CHR: VARCHAR2, of varying length.
#define D_OCI_SQLT_CHR_V                   1

// 1.2
// D_OCI_SQLT_STR_V
//   value: 5, SQLT_STR: a null-terminated string.
#define D_OCI_SQLT_STR_V                   5

// 1.3
// D_OCI_SQLT_AFC_V
//   value: 96, SQLT_AFC: CHAR, of fixed length, blank-padded.
#define D_OCI_SQLT_AFC_V                   96

// 1.4
// D_OCI_SQLT_VCS_V
//   value: 9, SQLT_VCS: VARCHAR, its length in 2 bytes before it.
#define D_OCI_SQLT_VCS_V                   9

// 1.5
// D_OCI_SQLT_LNG_V
//   value: 8, SQLT_LNG: LONG, text of up to 2 GB (deprecated).
#define D_OCI_SQLT_LNG_V                   8

// 1.6
// D_OCI_SQLT_NUM_V
//   value: 2, SQLT_NUM: NUMBER, in Oracle's own format.
#define D_OCI_SQLT_NUM_V                   2

// 1.7
// D_OCI_SQLT_INT_V
//   value: 3, SQLT_INT: a native signed integer.
#define D_OCI_SQLT_INT_V                   3

// 1.8
// D_OCI_SQLT_FLT_V
//   value: 4, SQLT_FLT: a native floating point number.
#define D_OCI_SQLT_FLT_V                   4

// 1.9
// D_OCI_SQLT_VNU_V
//   value: 6, SQLT_VNU: VARNUM, a NUMBER with its length before it.
#define D_OCI_SQLT_VNU_V                   6

// 1.10
// D_OCI_SQLT_PDN_V
//   value: 7, SQLT_PDN: a packed decimal number.
#define D_OCI_SQLT_PDN_V                   7

// 1.11
// D_OCI_SQLT_BFLOAT_V
//   value: 21, SQLT_BFLOAT: BINARY_FLOAT, an IEEE 754 single.
#define D_OCI_SQLT_BFLOAT_V                21

// 1.12
// D_OCI_SQLT_BDOUBLE_V
//   value: 22, SQLT_BDOUBLE: BINARY_DOUBLE, an IEEE 754 double.
#define D_OCI_SQLT_BDOUBLE_V               22

// 1.13
// D_OCI_SQLT_DAT_V
//   value: 12, SQLT_DAT: DATE, in Oracle's 7 bytes.
#define D_OCI_SQLT_DAT_V                   12

// 1.14
// D_OCI_SQLT_TIMESTAMP_V
//   value: 187, SQLT_TIMESTAMP: TIMESTAMP.
#define D_OCI_SQLT_TIMESTAMP_V             187

// 1.15
// D_OCI_SQLT_TIMESTAMP_TZ_V
//   value: 188, SQLT_TIMESTAMP_TZ: TIMESTAMP WITH TIME ZONE.
#define D_OCI_SQLT_TIMESTAMP_TZ_V          188

// 1.16
// D_OCI_SQLT_TIMESTAMP_LTZ_V
//   value: 232, SQLT_TIMESTAMP_LTZ: TIMESTAMP WITH LOCAL TIME ZONE.
#define D_OCI_SQLT_TIMESTAMP_LTZ_V         232

// 1.17
// D_OCI_SQLT_INTERVAL_YM_V
//   value: 189, SQLT_INTERVAL_YM: INTERVAL YEAR TO MONTH.
#define D_OCI_SQLT_INTERVAL_YM_V           189

// 1.18
// D_OCI_SQLT_INTERVAL_DS_V
//   value: 190, SQLT_INTERVAL_DS: INTERVAL DAY TO SECOND.
#define D_OCI_SQLT_INTERVAL_DS_V           190

// 1.19
// D_OCI_SQLT_BIN_V
//   value: 23, SQLT_BIN: RAW, binary of varying length.
#define D_OCI_SQLT_BIN_V                   23

// 1.20
// D_OCI_SQLT_LBI_V
//   value: 24, SQLT_LBI: LONG RAW (deprecated).
#define D_OCI_SQLT_LBI_V                   24

// 1.21
// D_OCI_SQLT_LVB_V
//   value: 95, SQLT_LVB: LONG VARRAW.
#define D_OCI_SQLT_LVB_V                   95

// 1.22
// D_OCI_SQLT_CLOB_V
//   value: 112, SQLT_CLOB: CLOB, a character large object.
#define D_OCI_SQLT_CLOB_V                  112

// 1.23
// D_OCI_SQLT_BLOB_V
//   value: 113, SQLT_BLOB: BLOB, a binary large object.
#define D_OCI_SQLT_BLOB_V                  113

// 1.24
// D_OCI_SQLT_BFILE_V
//   value: 114, SQLT_BFILEE: BFILE, a pointer to a file outside the database.
#define D_OCI_SQLT_BFILE_V                 114

// 1.25
// D_OCI_SQLT_NTY_V
//   value: 108, SQLT_NTY: a named type, one a user defines.
#define D_OCI_SQLT_NTY_V                   108

// 1.26
// D_OCI_SQLT_REF_V
//   value: 110, SQLT_REF: REF, a reference to an object.
#define D_OCI_SQLT_REF_V                   110

// 1.27
// D_OCI_SQLT_RSET_V
//   value: 116, SQLT_RSET: a result set, a REF CURSOR.
#define D_OCI_SQLT_RSET_V                  116

// 1.28
// D_OCI_SQLT_RID_V
//   value: 11, SQLT_RID: ROWID, physical.
#define D_OCI_SQLT_RID_V                   11

// 1.29
// D_OCI_SQLT_RDD_V
//   value: 104, SQLT_RDD: ROWID, as a descriptor.
#define D_OCI_SQLT_RDD_V                   104

// 1.30
// D_OCI_SQLT_NCHAR_V
//   value: 96, NCHAR: SQLT_AFC with the national character set form.
#define D_OCI_SQLT_NCHAR_V                 96

// 1.31
// D_OCI_SQLT_NVARCHAR_V
//   value: 1, NVARCHAR2: SQLT_CHR with the national character set form.
#define D_OCI_SQLT_NVARCHAR_V              1

// 1.32
// D_OCI_SQLT_NCLOB_V
//   value: 112, NCLOB: SQLT_CLOB with the national character set form.
#define D_OCI_SQLT_NCLOB_V                 112

// 1.33
// D_OCI_SQLT_JSON_V
//   value: 119, SQLT_JSON: JSON, in OSON, Oracle's binary format (21c).
#define D_OCI_SQLT_JSON_V                  119

// 1.34
// D_OCI_SQLT_BOL_V
//   value: 252, SQLT_BOL: BOOLEAN (23ai).
#define D_OCI_SQLT_BOL_V                   252

// 1.35
// D_OCI_SQLT_XML_V
//   value: 108, XMLType: SQLT_NTY, a named type.
#define D_OCI_SQLT_XML_V                   108


//==============================================================================
// 2.  DOciSessionMode
//==============================================================================
// DOciSessionMode's values (oracle.hpp). OCISessionBegin's mode bits, as OCI
// numbers them (OCI_*, oci.h).

// 2.1
// D_OCI_SESSION_MODE_DEFAULT_MODE_V
//   value: 0x00000000, OCI_DEFAULT: no special privilege.
#define D_OCI_SESSION_MODE_DEFAULT_MODE_V  0x00000000

// 2.2
// D_OCI_SESSION_MODE_SYSDBA_V
//   value: 0x00000002, OCI_SYSDBA: as SYSDBA.
#define D_OCI_SESSION_MODE_SYSDBA_V        0x00000002

// 2.3
// D_OCI_SESSION_MODE_SYSOPER_V
//   value: 0x00000004, OCI_SYSOPER: as SYSOPER.
#define D_OCI_SESSION_MODE_SYSOPER_V       0x00000004

// 2.4
// D_OCI_SESSION_MODE_SYSASM_V
//   value: 0x00008000, OCI_SYSASM: as SYSASM.
#define D_OCI_SESSION_MODE_SYSASM_V        0x00008000

// 2.5
// D_OCI_SESSION_MODE_SYSBKP_V
//   value: 0x00020000, OCI_SYSBKP: as SYSBACKUP (12.1).
#define D_OCI_SESSION_MODE_SYSBKP_V        0x00020000

// 2.6
// D_OCI_SESSION_MODE_SYSDGD_V
//   value: 0x00040000, OCI_SYSDGD: as SYSDG (12.1).
#define D_OCI_SESSION_MODE_SYSDGD_V        0x00040000

// 2.7
// D_OCI_SESSION_MODE_SYSKMT_V
//   value: 0x00080000, OCI_SYSKMT: as SYSKM (12.1).
#define D_OCI_SESSION_MODE_SYSKMT_V        0x00080000

// 2.8
// D_OCI_SESSION_MODE_SYSRAC_V
//   value: 0x00100000, OCI_SYSRAC: as SYSRAC (12.2).
#define D_OCI_SESSION_MODE_SYSRAC_V        0x00100000

// 2.9
// D_OCI_SESSION_MODE_PRELIM_AUTH_V
//   value: 0x00000008, OCI_PRELIM_AUTH: a preliminary connection, with SYSDBA
// or SYSOPER, to an instance not yet started.
#define D_OCI_SESSION_MODE_PRELIM_AUTH_V   0x00000008


#endif  // DJINTERP_DB_ORACLE_CODES_HPP
