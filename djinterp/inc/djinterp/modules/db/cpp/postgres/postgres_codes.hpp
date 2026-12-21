/*******************************************************************************
* djinterp [db]                                               postgres_codes.hpp
*
* The values of postgres.hpp's enums, as #defines: DPgOid. Each value is defined
* and commented here and nowhere else: postgres.hpp's enums take their values
* from these names. This file includes nothing and defines nothing but these
* names, each ending in _V, so a program can take every value without the
* module, and any value works in #if.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/db/cpp/postgres/postgres_codes.hpp"
*     if (value == D_PG_OID_BOOL_V)
*         ...
*   or include postgres.hpp, which includes this file.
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
* path:      /inc/djinterp/modules/db/cpp/postgres/postgres_codes.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.13
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DPgOid
    ------
    1.  D_PG_OID_BOOL_V
    2.  D_PG_OID_BYTEA_V
    3.  D_PG_OID_INT8_V
    4.  D_PG_OID_INT2_V
    5.  D_PG_OID_INT4_V
    6.  D_PG_OID_OID_V
    7.  D_PG_OID_FLOAT4_V
    8.  D_PG_OID_FLOAT8_V
    9.  D_PG_OID_NUMERIC_V
    10. D_PG_OID_MONEY_V
    11. D_PG_OID_CHAR_V
    12. D_PG_OID_NAME_V
    13. D_PG_OID_TEXT_V
    14. D_PG_OID_VARCHAR_V
    15. D_PG_OID_BPCHAR_V
    16. D_PG_OID_DATE_V
    17. D_PG_OID_TIME_V
    18. D_PG_OID_TIMETZ_V
    19. D_PG_OID_TIMESTAMP_V
    20. D_PG_OID_TIMESTAMPTZ_V
    21. D_PG_OID_INTERVAL_V
    22. D_PG_OID_INET_V
    23. D_PG_OID_CIDR_V
    24. D_PG_OID_MACADDR_V
    25. D_PG_OID_MACADDR8_V
    26. D_PG_OID_POINT_V
    27. D_PG_OID_LINE_V
    28. D_PG_OID_LSEG_V
    29. D_PG_OID_BOX_V
    30. D_PG_OID_PATH_V
    31. D_PG_OID_POLYGON_V
    32. D_PG_OID_CIRCLE_V
    33. D_PG_OID_JSON_V
    34. D_PG_OID_JSONB_V
    35. D_PG_OID_JSONPATH_V
    36. D_PG_OID_UUID_V
    37. D_PG_OID_XML_V
    38. D_PG_OID_BIT_V
    39. D_PG_OID_VARBIT_V
    40. D_PG_OID_INT4RANGE_V
    41. D_PG_OID_INT8RANGE_V
    42. D_PG_OID_NUMRANGE_V
    43. D_PG_OID_TSRANGE_V
    44. D_PG_OID_TSTZRANGE_V
    45. D_PG_OID_DATERANGE_V
    46. D_PG_OID_INT4MULTIRANGE_V
    47. D_PG_OID_INT8MULTIRANGE_V
    48. D_PG_OID_NUMMULTIRANGE_V
    49. D_PG_OID_TSMULTIRANGE_V
    50. D_PG_OID_TSTZMULTIRANGE_V
    51. D_PG_OID_DATEMULTIRANGE_V
    52. D_PG_OID_BOOL_ARRAY_V
    53. D_PG_OID_INT2_ARRAY_V
    54. D_PG_OID_INT4_ARRAY_V
    55. D_PG_OID_INT8_ARRAY_V
    56. D_PG_OID_FLOAT4_ARRAY_V
    57. D_PG_OID_FLOAT8_ARRAY_V
    58. D_PG_OID_TEXT_ARRAY_V
    59. D_PG_OID_VARCHAR_ARRAY_V
    60. D_PG_OID_UUID_ARRAY_V
    61. D_PG_OID_JSONB_ARRAY_V
    62. D_PG_OID_VOID_V
    63. D_PG_OID_RECORD_V
    64. D_PG_OID_UNKNOWN_V
    65. D_PG_OID_TSVECTOR_V
    66. D_PG_OID_TSQUERY_V
    67. D_PG_OID_PG_LSN_V
*/

#ifndef DJINTERP_DB_POSTGRES_CODES_HPP
#define DJINTERP_DB_POSTGRES_CODES_HPP 1


//==============================================================================
// 1.  DPgOid
//==============================================================================
// DPgOid's values (postgres.hpp, 1.1.1). The OIDs PostgreSQL's catalog
// (pg_type) fixes for its built-in types, as the protocol's RowDescription and
// ParameterDescription carry them.

// 1.1
// D_PG_OID_BOOL_V
//   value: 16, bool.
#define D_PG_OID_BOOL_V            16

// 1.2
// D_PG_OID_BYTEA_V
//   value: 17, bytea.
#define D_PG_OID_BYTEA_V           17

// 1.3
// D_PG_OID_INT8_V
//   value: 20, int8, BIGINT.
#define D_PG_OID_INT8_V            20

// 1.4
// D_PG_OID_INT2_V
//   value: 21, int2, SMALLINT.
#define D_PG_OID_INT2_V            21

// 1.5
// D_PG_OID_INT4_V
//   value: 23, int4, INTEGER.
#define D_PG_OID_INT4_V            23

// 1.6
// D_PG_OID_OID_V
//   value: 26, oid, an object identifier.
#define D_PG_OID_OID_V             26

// 1.7
// D_PG_OID_FLOAT4_V
//   value: 700, float4, REAL.
#define D_PG_OID_FLOAT4_V          700

// 1.8
// D_PG_OID_FLOAT8_V
//   value: 701, float8, DOUBLE PRECISION.
#define D_PG_OID_FLOAT8_V          701

// 1.9
// D_PG_OID_NUMERIC_V
//   value: 1700, numeric, NUMERIC and DECIMAL.
#define D_PG_OID_NUMERIC_V         1700

// 1.10
// D_PG_OID_MONEY_V
//   value: 790, money.
#define D_PG_OID_MONEY_V           790

// 1.11
// D_PG_OID_CHAR_V
//   value: 18, "char", a single byte.
#define D_PG_OID_CHAR_V            18

// 1.12
// D_PG_OID_NAME_V
//   value: 19, name, an identifier of 63 bytes.
#define D_PG_OID_NAME_V            19

// 1.13
// D_PG_OID_TEXT_V
//   value: 25, text.
#define D_PG_OID_TEXT_V            25

// 1.14
// D_PG_OID_VARCHAR_V
//   value: 1043, varchar, CHARACTER VARYING.
#define D_PG_OID_VARCHAR_V         1043

// 1.15
// D_PG_OID_BPCHAR_V
//   value: 1042, bpchar, CHARACTER, blank-padded.
#define D_PG_OID_BPCHAR_V          1042

// 1.16
// D_PG_OID_DATE_V
//   value: 1082, date.
#define D_PG_OID_DATE_V            1082

// 1.17
// D_PG_OID_TIME_V
//   value: 1083, time, TIME WITHOUT TIME ZONE.
#define D_PG_OID_TIME_V            1083

// 1.18
// D_PG_OID_TIMETZ_V
//   value: 1266, timetz, TIME WITH TIME ZONE.
#define D_PG_OID_TIMETZ_V          1266

// 1.19
// D_PG_OID_TIMESTAMP_V
//   value: 1114, timestamp, TIMESTAMP WITHOUT TIME ZONE.
#define D_PG_OID_TIMESTAMP_V       1114

// 1.20
// D_PG_OID_TIMESTAMPTZ_V
//   value: 1184, timestamptz, TIMESTAMP WITH TIME ZONE.
#define D_PG_OID_TIMESTAMPTZ_V     1184

// 1.21
// D_PG_OID_INTERVAL_V
//   value: 1186, interval.
#define D_PG_OID_INTERVAL_V        1186

// 1.22
// D_PG_OID_INET_V
//   value: 869, inet, an IPv4 or IPv6 host address.
#define D_PG_OID_INET_V            869

// 1.23
// D_PG_OID_CIDR_V
//   value: 650, cidr, an IPv4 or IPv6 network.
#define D_PG_OID_CIDR_V            650

// 1.24
// D_PG_OID_MACADDR_V
//   value: 829, macaddr, a MAC address of 6 bytes.
#define D_PG_OID_MACADDR_V         829

// 1.25
// D_PG_OID_MACADDR8_V
//   value: 774, macaddr8, a MAC address of 8 bytes (PostgreSQL 10).
#define D_PG_OID_MACADDR8_V        774

// 1.26
// D_PG_OID_POINT_V
//   value: 600, point.
#define D_PG_OID_POINT_V           600

// 1.27
// D_PG_OID_LINE_V
//   value: 628, line.
#define D_PG_OID_LINE_V            628

// 1.28
// D_PG_OID_LSEG_V
//   value: 601, lseg, a line segment.
#define D_PG_OID_LSEG_V            601

// 1.29
// D_PG_OID_BOX_V
//   value: 603, box.
#define D_PG_OID_BOX_V             603

// 1.30
// D_PG_OID_PATH_V
//   value: 602, path.
#define D_PG_OID_PATH_V            602

// 1.31
// D_PG_OID_POLYGON_V
//   value: 604, polygon.
#define D_PG_OID_POLYGON_V         604

// 1.32
// D_PG_OID_CIRCLE_V
//   value: 718, circle.
#define D_PG_OID_CIRCLE_V          718

// 1.33
// D_PG_OID_JSON_V
//   value: 114, json, as text (PostgreSQL 9.2).
#define D_PG_OID_JSON_V            114

// 1.34
// D_PG_OID_JSONB_V
//   value: 3802, jsonb, binary (PostgreSQL 9.4).
#define D_PG_OID_JSONB_V           3802

// 1.35
// D_PG_OID_JSONPATH_V
//   value: 4072, jsonpath (PostgreSQL 12).
#define D_PG_OID_JSONPATH_V        4072

// 1.36
// D_PG_OID_UUID_V
//   value: 2950, uuid.
#define D_PG_OID_UUID_V            2950

// 1.37
// D_PG_OID_XML_V
//   value: 142, xml.
#define D_PG_OID_XML_V             142

// 1.38
// D_PG_OID_BIT_V
//   value: 1560, bit, BIT.
#define D_PG_OID_BIT_V             1560

// 1.39
// D_PG_OID_VARBIT_V
//   value: 1562, varbit, BIT VARYING.
#define D_PG_OID_VARBIT_V          1562

// 1.40
// D_PG_OID_INT4RANGE_V
//   value: 3904, int4range (PostgreSQL 9.2).
#define D_PG_OID_INT4RANGE_V       3904

// 1.41
// D_PG_OID_INT8RANGE_V
//   value: 3926, int8range (PostgreSQL 9.2).
#define D_PG_OID_INT8RANGE_V       3926

// 1.42
// D_PG_OID_NUMRANGE_V
//   value: 3906, numrange (PostgreSQL 9.2).
#define D_PG_OID_NUMRANGE_V        3906

// 1.43
// D_PG_OID_TSRANGE_V
//   value: 3908, tsrange (PostgreSQL 9.2).
#define D_PG_OID_TSRANGE_V         3908

// 1.44
// D_PG_OID_TSTZRANGE_V
//   value: 3910, tstzrange (PostgreSQL 9.2).
#define D_PG_OID_TSTZRANGE_V       3910

// 1.45
// D_PG_OID_DATERANGE_V
//   value: 3912, daterange (PostgreSQL 9.2).
#define D_PG_OID_DATERANGE_V       3912

// 1.46
// D_PG_OID_INT4MULTIRANGE_V
//   value: 4451, int4multirange (PostgreSQL 14).
#define D_PG_OID_INT4MULTIRANGE_V  4451

// 1.47
// D_PG_OID_INT8MULTIRANGE_V
//   value: 4536, int8multirange (PostgreSQL 14).
#define D_PG_OID_INT8MULTIRANGE_V  4536

// 1.48
// D_PG_OID_NUMMULTIRANGE_V
//   value: 4532, nummultirange (PostgreSQL 14).
#define D_PG_OID_NUMMULTIRANGE_V   4532

// 1.49
// D_PG_OID_TSMULTIRANGE_V
//   value: 4533, tsmultirange (PostgreSQL 14).
#define D_PG_OID_TSMULTIRANGE_V    4533

// 1.50
// D_PG_OID_TSTZMULTIRANGE_V
//   value: 4534, tstzmultirange (PostgreSQL 14).
#define D_PG_OID_TSTZMULTIRANGE_V  4534

// 1.51
// D_PG_OID_DATEMULTIRANGE_V
//   value: 4535, datemultirange (PostgreSQL 14).
#define D_PG_OID_DATEMULTIRANGE_V  4535

// 1.52
// D_PG_OID_BOOL_ARRAY_V
//   value: 1000, _bool, an array of bool.
#define D_PG_OID_BOOL_ARRAY_V      1000

// 1.53
// D_PG_OID_INT2_ARRAY_V
//   value: 1005, _int2, an array of int2.
#define D_PG_OID_INT2_ARRAY_V      1005

// 1.54
// D_PG_OID_INT4_ARRAY_V
//   value: 1007, _int4, an array of int4.
#define D_PG_OID_INT4_ARRAY_V      1007

// 1.55
// D_PG_OID_INT8_ARRAY_V
//   value: 1016, _int8, an array of int8.
#define D_PG_OID_INT8_ARRAY_V      1016

// 1.56
// D_PG_OID_FLOAT4_ARRAY_V
//   value: 1021, _float4, an array of float4.
#define D_PG_OID_FLOAT4_ARRAY_V    1021

// 1.57
// D_PG_OID_FLOAT8_ARRAY_V
//   value: 1022, _float8, an array of float8.
#define D_PG_OID_FLOAT8_ARRAY_V    1022

// 1.58
// D_PG_OID_TEXT_ARRAY_V
//   value: 1009, _text, an array of text.
#define D_PG_OID_TEXT_ARRAY_V      1009

// 1.59
// D_PG_OID_VARCHAR_ARRAY_V
//   value: 1015, _varchar, an array of varchar.
#define D_PG_OID_VARCHAR_ARRAY_V   1015

// 1.60
// D_PG_OID_UUID_ARRAY_V
//   value: 2951, _uuid, an array of uuid.
#define D_PG_OID_UUID_ARRAY_V      2951

// 1.61
// D_PG_OID_JSONB_ARRAY_V
//   value: 3807, _jsonb, an array of jsonb.
#define D_PG_OID_JSONB_ARRAY_V     3807

// 1.62
// D_PG_OID_VOID_V
//   value: 2278, void, a pseudo-type.
#define D_PG_OID_VOID_V            2278

// 1.63
// D_PG_OID_RECORD_V
//   value: 2249, record, an anonymous composite, a pseudo-type.
#define D_PG_OID_RECORD_V          2249

// 1.64
// D_PG_OID_UNKNOWN_V
//   value: 705, unknown, a literal not yet resolved to a type, a pseudo-type.
#define D_PG_OID_UNKNOWN_V         705

// 1.65
// D_PG_OID_TSVECTOR_V
//   value: 3614, tsvector, a full-text search document.
#define D_PG_OID_TSVECTOR_V        3614

// 1.66
// D_PG_OID_TSQUERY_V
//   value: 3615, tsquery, a full-text search query.
#define D_PG_OID_TSQUERY_V         3615

// 1.67
// D_PG_OID_PG_LSN_V
//   value: 3220, pg_lsn, a position in the write-ahead log.
#define D_PG_OID_PG_LSN_V          3220


#endif  // DJINTERP_DB_POSTGRES_CODES_HPP
