/*******************************************************************************
* djinterp [text]                                                 math_symbols.h
*
* Mathematical symbols as UTF-8 string literals.
*   Operators, relations, set theory and logic, the Greek letters, calculus,
* algebra, geometry, the number sets, subscripts and superscripts, fractions,
* arrows, brackets and the rest, each written as escaped bytes with its code
* point beside it, so that a source using them stays ASCII; the table of
* contents lists the groups.
*   The names the comments give the characters are Unicode's. Its licence is in
* docs/unicode_license.txt, and has to go with this file.
*
* HOW TO USE
* ----------
*   Concatenate the symbols with other string literals:
*     printf("f: " D_SYM_MATH_REALS " " D_SYM_MATH_ARROW_RIGHT " "
*            D_SYM_MATH_REALS "\n");
*     printf(D_SYM_MATH_INTEGRAL " f(x) dx\n");
*   Output must be read as UTF-8; a Windows console needs `chcp 65001`, or
* SetConsoleOutputCP(CP_UTF8) in the program.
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
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/text/symbol/math_symbols.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2024.04.24
*                                                            revised: 2026.12.31
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  BASIC ARITHMETIC & OPERATIONS
    -----------------------------
2.  COMPARISON & EQUALITY
    ---------------------
3.  SET THEORY & LOGIC
    ------------------
4.  GREEK LETTERS (UPPERCASE)
    -------------------------
5.  GREEK LETTERS (LOWERCASE)
    -------------------------
6.  CALCULUS & ANALYSIS
    -------------------
7.  ALGEBRA & NUMBER THEORY
    -----------------------
8.  GEOMETRY & VECTORS
    ------------------
9.  NUMBER SETS
    -----------
10. SUBSCRIPTS & SUPERSCRIPTS
    -------------------------
11. FRACTIONS & NUMERIC
    -------------------
12. ARROWS
    ------
13. BRACKETS & DELIMITERS
    ---------------------
14. MISCELLANEOUS MATHEMATICAL
    --------------------------
*/

#ifndef DJINTERP_C_TEXT_SYMBOL_MATH_SYMBOLS_H
#define DJINTERP_C_TEXT_SYMBOL_MATH_SYMBOLS_H 1

// djinterp
#include "../../djinterp.h"  // framework root


//==============================================================================
// 1.  BASIC ARITHMETIC & OPERATIONS
//==============================================================================
// fundamental mathematical operators

// D_SYM_MATH_PLUS
//   constant: U+002B, plus sign.
#define D_SYM_MATH_PLUS                     "\x2B"              // U+002B

// D_SYM_MATH_MINUS
//   constant: U+2212, minus sign (true minus), in UTF-8.
#define D_SYM_MATH_MINUS                    "\xE2\x88\x92"      // U+2212 (true minus)

// D_SYM_MATH_HYPHEN_MINUS
//   constant: U+002D, hyphen-minus (ASCII hyphen).
#define D_SYM_MATH_HYPHEN_MINUS             "\x2D"              // U+002D (ASCII hyphen)

// D_SYM_MATH_TIMES
//   constant: U+00D7, multiplication sign, in UTF-8.
#define D_SYM_MATH_TIMES                    "\xC3\x97"          // U+00D7

// D_SYM_MATH_MULTIPLY_DOT
//   constant: U+22C5, dot operator, in UTF-8.
#define D_SYM_MATH_MULTIPLY_DOT             "\xE2\x8B\x85"      // U+22C5

// D_SYM_MATH_MULTIPLY_X
//   constant: U+2715, multiplication x, in UTF-8.
#define D_SYM_MATH_MULTIPLY_X               "\xE2\x9C\x95"      // U+2715

// D_SYM_MATH_DIVIDE
//   constant: U+00F7, division sign, in UTF-8.
#define D_SYM_MATH_DIVIDE                   "\xC3\xB7"          // U+00F7

// D_SYM_MATH_SLASH
//   constant: U+2215, division slash, in UTF-8.
#define D_SYM_MATH_SLASH                    "\xE2\x88\x95"      // U+2215 (division slash)

// D_SYM_MATH_PLUS_MINUS
//   constant: U+00B1, plus-minus sign, in UTF-8.
#define D_SYM_MATH_PLUS_MINUS               "\xC2\xB1"          // U+00B1

// D_SYM_MATH_MINUS_PLUS
//   constant: U+2213, minus-or-plus sign, in UTF-8.
#define D_SYM_MATH_MINUS_PLUS               "\xE2\x88\x93"      // U+2213

// D_SYM_MATH_ASTERISK
//   constant: U+2217, asterisk operator, in UTF-8.
#define D_SYM_MATH_ASTERISK                 "\xE2\x88\x97"      // U+2217

// D_SYM_MATH_STAR
//   constant: U+22C6, star operator, in UTF-8.
#define D_SYM_MATH_STAR                     "\xE2\x8B\x86"      // U+22C6

// D_SYM_MATH_CIRCLE
//   constant: U+2218, ring operator (composition), in UTF-8.
#define D_SYM_MATH_CIRCLE                   "\xE2\x88\x98"      // U+2218 (composition)

// D_SYM_MATH_BULLET
//   constant: U+2219, bullet operator, in UTF-8.
#define D_SYM_MATH_BULLET                   "\xE2\x88\x99"      // U+2219

// D_SYM_MATH_PERCENT
//   constant: U+0025, percent sign.
#define D_SYM_MATH_PERCENT                  "\x25"              // U+0025

// D_SYM_MATH_PERMILLE
//   constant: U+2030, per mille sign, in UTF-8.
#define D_SYM_MATH_PERMILLE                 "\xE2\x80\xB0"      // U+2030

// D_SYM_MATH_PERMYRIAD
//   constant: U+2031, per ten thousand sign, in UTF-8.
#define D_SYM_MATH_PERMYRIAD                "\xE2\x80\xB1"      // U+2031

// roots and powers

// D_SYM_MATH_SQRT
//   constant: U+221A, square root, in UTF-8.
#define D_SYM_MATH_SQRT                     "\xE2\x88\x9A"      // U+221A

// D_SYM_MATH_CBRT
//   constant: U+221B, cube root, in UTF-8.
#define D_SYM_MATH_CBRT                     "\xE2\x88\x9B"      // U+221B

// D_SYM_MATH_FOURTHRT
//   constant: U+221C, fourth root, in UTF-8.
#define D_SYM_MATH_FOURTHRT                 "\xE2\x88\x9C"      // U+221C

// n-ary operators

// D_SYM_MATH_SUM
//   constant: U+2211, n-ary summation, in UTF-8.
#define D_SYM_MATH_SUM                      "\xE2\x88\x91"      // U+2211

// D_SYM_MATH_PRODUCT
//   constant: U+220F, n-ary product, in UTF-8.
#define D_SYM_MATH_PRODUCT                  "\xE2\x88\x8F"      // U+220F

// D_SYM_MATH_COPRODUCT
//   constant: U+2210, n-ary coproduct, in UTF-8.
#define D_SYM_MATH_COPRODUCT                "\xE2\x88\x90"      // U+2210


//==============================================================================
// 2.  COMPARISON & EQUALITY
//==============================================================================
// equality relations

// D_SYM_MATH_EQUALS
//   constant: U+003D, equals sign.
#define D_SYM_MATH_EQUALS                   "\x3D"              // U+003D

// D_SYM_MATH_NOT_EQUAL
//   constant: U+2260, not equal to, in UTF-8.
#define D_SYM_MATH_NOT_EQUAL                "\xE2\x89\xA0"      // U+2260

// D_SYM_MATH_APPROX
//   constant: U+2248, almost equal to, in UTF-8.
#define D_SYM_MATH_APPROX                   "\xE2\x89\x88"      // U+2248

// D_SYM_MATH_APPROX_EQUAL
//   constant: U+2245, approximately equal to, in UTF-8.
#define D_SYM_MATH_APPROX_EQUAL             "\xE2\x89\x85"      // U+2245

// D_SYM_MATH_ALMOST_EQUAL
//   constant: U+2243, asymptotically equal to, in UTF-8.
#define D_SYM_MATH_ALMOST_EQUAL             "\xE2\x89\x83"      // U+2243

// D_SYM_MATH_IDENTICAL
//   constant: U+2261, identical to, in UTF-8.
#define D_SYM_MATH_IDENTICAL                "\xE2\x89\xA1"      // U+2261

// D_SYM_MATH_NOT_IDENTICAL
//   constant: U+2262, not identical to, in UTF-8.
#define D_SYM_MATH_NOT_IDENTICAL            "\xE2\x89\xA2"      // U+2262

// D_SYM_MATH_EQUIV
//   constant: U+224D, equivalent to, in UTF-8.
#define D_SYM_MATH_EQUIV                    "\xE2\x89\x8D"      // U+224D

// D_SYM_MATH_CORRESPONDS
//   constant: U+2259, estimates, in UTF-8.
#define D_SYM_MATH_CORRESPONDS              "\xE2\x89\x99"      // U+2259

// D_SYM_MATH_DEFINES
//   constant: U+225C, delta equal to, in UTF-8.
#define D_SYM_MATH_DEFINES                  "\xE2\x89\x9C"      // U+225C (delta equal)

// D_SYM_MATH_COLON_EQUALS
//   constant: U+2254, colon equals, in UTF-8.
#define D_SYM_MATH_COLON_EQUALS             "\xE2\x89\x94"      // U+2254

// D_SYM_MATH_EQUALS_COLON
//   constant: U+2255, equals colon, in UTF-8.
#define D_SYM_MATH_EQUALS_COLON             "\xE2\x89\x95"      // U+2255

// D_SYM_MATH_RING_EQUAL
//   constant: U+2257, ring equal to, in UTF-8.
#define D_SYM_MATH_RING_EQUAL               "\xE2\x89\x97"      // U+2257

// D_SYM_MATH_TILDE
//   constant: U+223C, tilde operator, in UTF-8.
#define D_SYM_MATH_TILDE                    "\xE2\x88\xBC"      // U+223C

// D_SYM_MATH_NOT_TILDE
//   constant: U+2241, not tilde, in UTF-8.
#define D_SYM_MATH_NOT_TILDE                "\xE2\x89\x81"      // U+2241

// ordering relations

// D_SYM_MATH_LESS
//   constant: U+003C, less-than sign.
#define D_SYM_MATH_LESS                     "\x3C"              // U+003C

// D_SYM_MATH_GREATER
//   constant: U+003E, greater-than sign.
#define D_SYM_MATH_GREATER                  "\x3E"              // U+003E

// D_SYM_MATH_LESS_EQUAL
//   constant: U+2264, less-than or equal to, in UTF-8.
#define D_SYM_MATH_LESS_EQUAL               "\xE2\x89\xA4"      // U+2264

// D_SYM_MATH_GREATER_EQUAL
//   constant: U+2265, greater-than or equal to, in UTF-8.
#define D_SYM_MATH_GREATER_EQUAL            "\xE2\x89\xA5"      // U+2265

// D_SYM_MATH_LESS_LESS
//   constant: U+226A, much less-than, in UTF-8.
#define D_SYM_MATH_LESS_LESS                "\xE2\x89\xAA"      // U+226A

// D_SYM_MATH_GREATER_GREATER
//   constant: U+226B, much greater-than, in UTF-8.
#define D_SYM_MATH_GREATER_GREATER          "\xE2\x89\xAB"      // U+226B

// D_SYM_MATH_NOT_LESS
//   constant: U+226E, not less-than, in UTF-8.
#define D_SYM_MATH_NOT_LESS                 "\xE2\x89\xAE"      // U+226E

// D_SYM_MATH_NOT_GREATER
//   constant: U+226F, not greater-than, in UTF-8.
#define D_SYM_MATH_NOT_GREATER              "\xE2\x89\xAF"      // U+226F

// D_SYM_MATH_NOT_LESS_EQUAL
//   constant: U+2270, neither less-than nor equal to, in UTF-8.
#define D_SYM_MATH_NOT_LESS_EQUAL           "\xE2\x89\xB0"      // U+2270

// D_SYM_MATH_NOT_GREATER_EQUAL
//   constant: U+2271, neither greater-than nor equal to, in UTF-8.
#define D_SYM_MATH_NOT_GREATER_EQUAL        "\xE2\x89\xB1"      // U+2271

// D_SYM_MATH_PRECEDES
//   constant: U+227A, precedes, in UTF-8.
#define D_SYM_MATH_PRECEDES                 "\xE2\x89\xBA"      // U+227A

// D_SYM_MATH_SUCCEEDS
//   constant: U+227B, succeeds, in UTF-8.
#define D_SYM_MATH_SUCCEEDS                 "\xE2\x89\xBB"      // U+227B

// D_SYM_MATH_PRECEDES_EQUAL
//   constant: U+227C, precedes or equal to, in UTF-8.
#define D_SYM_MATH_PRECEDES_EQUAL           "\xE2\x89\xBC"      // U+227C

// D_SYM_MATH_SUCCEEDS_EQUAL
//   constant: U+227D, succeeds or equal to, in UTF-8.
#define D_SYM_MATH_SUCCEEDS_EQUAL           "\xE2\x89\xBD"      // U+227D

// proportionality

// D_SYM_MATH_PROPORTIONAL
//   constant: U+221D, proportional to, in UTF-8.
#define D_SYM_MATH_PROPORTIONAL             "\xE2\x88\x9D"      // U+221D


//==============================================================================
// 3.  SET THEORY & LOGIC
//==============================================================================
// set membership

// D_SYM_MATH_ELEMENT_OF
//   constant: U+2208, element of, in UTF-8.
#define D_SYM_MATH_ELEMENT_OF               "\xE2\x88\x88"      // U+2208

// D_SYM_MATH_NOT_ELEMENT_OF
//   constant: U+2209, not an element of, in UTF-8.
#define D_SYM_MATH_NOT_ELEMENT_OF           "\xE2\x88\x89"      // U+2209

// D_SYM_MATH_CONTAINS
//   constant: U+220B, contains as member, in UTF-8.
#define D_SYM_MATH_CONTAINS                 "\xE2\x88\x8B"      // U+220B

// D_SYM_MATH_NOT_CONTAINS
//   constant: U+220C, does not contain as member, in UTF-8.
#define D_SYM_MATH_NOT_CONTAINS             "\xE2\x88\x8C"      // U+220C

// D_SYM_MATH_SMALL_ELEMENT_OF
//   constant: U+220A, small element of, in UTF-8.
#define D_SYM_MATH_SMALL_ELEMENT_OF         "\xE2\x88\x8A"      // U+220A

// D_SYM_MATH_SMALL_CONTAINS
//   constant: U+220D, small contains as member, in UTF-8.
#define D_SYM_MATH_SMALL_CONTAINS           "\xE2\x88\x8D"      // U+220D

// set operations

// D_SYM_MATH_EMPTY_SET
//   constant: U+2205, empty set, in UTF-8.
#define D_SYM_MATH_EMPTY_SET                "\xE2\x88\x85"      // U+2205

// D_SYM_MATH_INTERSECTION
//   constant: U+2229, intersection, in UTF-8.
#define D_SYM_MATH_INTERSECTION             "\xE2\x88\xA9"      // U+2229

// D_SYM_MATH_UNION
//   constant: U+222A, union, in UTF-8.
#define D_SYM_MATH_UNION                    "\xE2\x88\xAA"      // U+222A

// D_SYM_MATH_SUBSET
//   constant: U+2282, subset of, in UTF-8.
#define D_SYM_MATH_SUBSET                   "\xE2\x8A\x82"      // U+2282

// D_SYM_MATH_SUPERSET
//   constant: U+2283, superset of, in UTF-8.
#define D_SYM_MATH_SUPERSET                 "\xE2\x8A\x83"      // U+2283

// D_SYM_MATH_NOT_SUBSET
//   constant: U+2284, not a subset of, in UTF-8.
#define D_SYM_MATH_NOT_SUBSET               "\xE2\x8A\x84"      // U+2284

// D_SYM_MATH_NOT_SUPERSET
//   constant: U+2285, not a superset of, in UTF-8.
#define D_SYM_MATH_NOT_SUPERSET             "\xE2\x8A\x85"      // U+2285

// D_SYM_MATH_SUBSET_EQUAL
//   constant: U+2286, subset of or equal to, in UTF-8.
#define D_SYM_MATH_SUBSET_EQUAL             "\xE2\x8A\x86"      // U+2286

// D_SYM_MATH_SUPERSET_EQUAL
//   constant: U+2287, superset of or equal to, in UTF-8.
#define D_SYM_MATH_SUPERSET_EQUAL           "\xE2\x8A\x87"      // U+2287

// D_SYM_MATH_NOT_SUBSET_EQUAL
//   constant: U+2288, neither a subset of nor equal to, in UTF-8.
#define D_SYM_MATH_NOT_SUBSET_EQUAL         "\xE2\x8A\x88"      // U+2288

// D_SYM_MATH_NOT_SUPERSET_EQUAL
//   constant: U+2289, neither a superset of nor equal to, in UTF-8.
#define D_SYM_MATH_NOT_SUPERSET_EQUAL       "\xE2\x8A\x89"      // U+2289

// D_SYM_MATH_PROPER_SUBSET
//   constant: U+228A, subset of with not equal to, in UTF-8.
#define D_SYM_MATH_PROPER_SUBSET            "\xE2\x8A\x8A"      // U+228A

// D_SYM_MATH_PROPER_SUPERSET
//   constant: U+228B, superset of with not equal to, in UTF-8.
#define D_SYM_MATH_PROPER_SUPERSET          "\xE2\x8A\x8B"      // U+228B

// D_SYM_MATH_SET_MINUS
//   constant: U+2216, set minus, in UTF-8.
#define D_SYM_MATH_SET_MINUS                "\xE2\x88\x96"      // U+2216

// D_SYM_MATH_SYMMETRIC_DIFF
//   constant: U+2296, circled minus, in UTF-8.
#define D_SYM_MATH_SYMMETRIC_DIFF           "\xE2\x8A\x96"      // U+2296

// D_SYM_MATH_COMPLEMENT
//   constant: U+2201, complement, in UTF-8.
#define D_SYM_MATH_COMPLEMENT               "\xE2\x88\x81"      // U+2201

// n-ary set operations

// D_SYM_MATH_N_ARY_INTERSECTION
//   constant: U+22C2, n-ary intersection, in UTF-8.
#define D_SYM_MATH_N_ARY_INTERSECTION       "\xE2\x8B\x82"      // U+22C2

// D_SYM_MATH_N_ARY_UNION
//   constant: U+22C3, n-ary union, in UTF-8.
#define D_SYM_MATH_N_ARY_UNION              "\xE2\x8B\x83"      // U+22C3

// logical operators

// D_SYM_MATH_AND
//   constant: U+2227, logical and, in UTF-8.
#define D_SYM_MATH_AND                      "\xE2\x88\xA7"      // U+2227

// D_SYM_MATH_OR
//   constant: U+2228, logical or, in UTF-8.
#define D_SYM_MATH_OR                       "\xE2\x88\xA8"      // U+2228

// D_SYM_MATH_NOT
//   constant: U+00AC, not sign, in UTF-8.
#define D_SYM_MATH_NOT                      "\xC2\xAC"          // U+00AC

// D_SYM_MATH_XOR
//   constant: U+22BB, xor, in UTF-8.
#define D_SYM_MATH_XOR                      "\xE2\x8A\xBB"      // U+22BB

// D_SYM_MATH_NAND
//   constant: U+22BC, nand, in UTF-8.
#define D_SYM_MATH_NAND                     "\xE2\x8A\xBC"      // U+22BC

// D_SYM_MATH_NOR
//   constant: U+22BD, nor, in UTF-8.
#define D_SYM_MATH_NOR                      "\xE2\x8A\xBD"      // U+22BD

// quantifiers

// D_SYM_MATH_FOR_ALL
//   constant: U+2200, for all, in UTF-8.
#define D_SYM_MATH_FOR_ALL                  "\xE2\x88\x80"      // U+2200

// D_SYM_MATH_EXISTS
//   constant: U+2203, there exists, in UTF-8.
#define D_SYM_MATH_EXISTS                   "\xE2\x88\x83"      // U+2203

// D_SYM_MATH_NOT_EXISTS
//   constant: U+2204, there does not exist, in UTF-8.
#define D_SYM_MATH_NOT_EXISTS               "\xE2\x88\x84"      // U+2204

// D_SYM_MATH_UNIQUE_EXISTS
//   constant: U+2203 U+0021, there exists, exclamation mark (exists unique), in
// UTF-8.
#define D_SYM_MATH_UNIQUE_EXISTS            "\xE2\x88\x83!"     // (exists unique)

// logical relations

// D_SYM_MATH_THEREFORE
//   constant: U+2234, therefore, in UTF-8.
#define D_SYM_MATH_THEREFORE                "\xE2\x88\xB4"      // U+2234

// D_SYM_MATH_BECAUSE
//   constant: U+2235, because, in UTF-8.
#define D_SYM_MATH_BECAUSE                  "\xE2\x88\xB5"      // U+2235

// D_SYM_MATH_PROVES
//   constant: U+22A2, right tack, in UTF-8.
#define D_SYM_MATH_PROVES                   "\xE2\x8A\xA2"      // U+22A2

// D_SYM_MATH_MODELS
//   constant: U+22A8, true, in UTF-8.
#define D_SYM_MATH_MODELS                   "\xE2\x8A\xA8"      // U+22A8

// D_SYM_MATH_TRUE
//   constant: U+22A4, down tack, in UTF-8.
#define D_SYM_MATH_TRUE                     "\xE2\x8A\xA4"      // U+22A4

// D_SYM_MATH_FALSE
//   constant: U+22A5, up tack, in UTF-8.
#define D_SYM_MATH_FALSE                    "\xE2\x8A\xA5"      // U+22A5

// D_SYM_MATH_ASSERTION
//   constant: U+22A6, assertion, in UTF-8.
#define D_SYM_MATH_ASSERTION                "\xE2\x8A\xA6"      // U+22A6


//==============================================================================
// 4.  GREEK LETTERS (UPPERCASE)
//==============================================================================

// D_SYM_MATH_ALPHA_UPPER
//   constant: U+0391, greek capital letter alpha, in UTF-8.
#define D_SYM_MATH_ALPHA_UPPER              "\xCE\x91"          // U+0391

// D_SYM_MATH_BETA_UPPER
//   constant: U+0392, greek capital letter beta, in UTF-8.
#define D_SYM_MATH_BETA_UPPER               "\xCE\x92"          // U+0392

// D_SYM_MATH_GAMMA_UPPER
//   constant: U+0393, greek capital letter gamma, in UTF-8.
#define D_SYM_MATH_GAMMA_UPPER              "\xCE\x93"          // U+0393

// D_SYM_MATH_DELTA_UPPER
//   constant: U+0394, greek capital letter delta, in UTF-8.
#define D_SYM_MATH_DELTA_UPPER              "\xCE\x94"          // U+0394

// D_SYM_MATH_EPSILON_UPPER
//   constant: U+0395, greek capital letter epsilon, in UTF-8.
#define D_SYM_MATH_EPSILON_UPPER            "\xCE\x95"          // U+0395

// D_SYM_MATH_ZETA_UPPER
//   constant: U+0396, greek capital letter zeta, in UTF-8.
#define D_SYM_MATH_ZETA_UPPER               "\xCE\x96"          // U+0396

// D_SYM_MATH_ETA_UPPER
//   constant: U+0397, greek capital letter eta, in UTF-8.
#define D_SYM_MATH_ETA_UPPER                "\xCE\x97"          // U+0397

// D_SYM_MATH_THETA_UPPER
//   constant: U+0398, greek capital letter theta, in UTF-8.
#define D_SYM_MATH_THETA_UPPER              "\xCE\x98"          // U+0398

// D_SYM_MATH_IOTA_UPPER
//   constant: U+0399, greek capital letter iota, in UTF-8.
#define D_SYM_MATH_IOTA_UPPER               "\xCE\x99"          // U+0399

// D_SYM_MATH_KAPPA_UPPER
//   constant: U+039A, greek capital letter kappa, in UTF-8.
#define D_SYM_MATH_KAPPA_UPPER              "\xCE\x9A"          // U+039A

// D_SYM_MATH_LAMBDA_UPPER
//   constant: U+039B, greek capital letter lamda, in UTF-8.
#define D_SYM_MATH_LAMBDA_UPPER             "\xCE\x9B"          // U+039B

// D_SYM_MATH_MU_UPPER
//   constant: U+039C, greek capital letter mu, in UTF-8.
#define D_SYM_MATH_MU_UPPER                 "\xCE\x9C"          // U+039C

// D_SYM_MATH_NU_UPPER
//   constant: U+039D, greek capital letter nu, in UTF-8.
#define D_SYM_MATH_NU_UPPER                 "\xCE\x9D"          // U+039D

// D_SYM_MATH_XI_UPPER
//   constant: U+039E, greek capital letter xi, in UTF-8.
#define D_SYM_MATH_XI_UPPER                 "\xCE\x9E"          // U+039E

// D_SYM_MATH_OMICRON_UPPER
//   constant: U+039F, greek capital letter omicron, in UTF-8.
#define D_SYM_MATH_OMICRON_UPPER            "\xCE\x9F"          // U+039F

// D_SYM_MATH_PI_UPPER
//   constant: U+03A0, greek capital letter pi, in UTF-8.
#define D_SYM_MATH_PI_UPPER                 "\xCE\xA0"          // U+03A0

// D_SYM_MATH_RHO_UPPER
//   constant: U+03A1, greek capital letter rho, in UTF-8.
#define D_SYM_MATH_RHO_UPPER                "\xCE\xA1"          // U+03A1

// D_SYM_MATH_SIGMA_UPPER
//   constant: U+03A3, greek capital letter sigma, in UTF-8.
#define D_SYM_MATH_SIGMA_UPPER              "\xCE\xA3"          // U+03A3

// D_SYM_MATH_TAU_UPPER
//   constant: U+03A4, greek capital letter tau, in UTF-8.
#define D_SYM_MATH_TAU_UPPER                "\xCE\xA4"          // U+03A4

// D_SYM_MATH_UPSILON_UPPER
//   constant: U+03A5, greek capital letter upsilon, in UTF-8.
#define D_SYM_MATH_UPSILON_UPPER            "\xCE\xA5"          // U+03A5

// D_SYM_MATH_PHI_UPPER
//   constant: U+03A6, greek capital letter phi, in UTF-8.
#define D_SYM_MATH_PHI_UPPER                "\xCE\xA6"          // U+03A6

// D_SYM_MATH_CHI_UPPER
//   constant: U+03A7, greek capital letter chi, in UTF-8.
#define D_SYM_MATH_CHI_UPPER                "\xCE\xA7"          // U+03A7

// D_SYM_MATH_PSI_UPPER
//   constant: U+03A8, greek capital letter psi, in UTF-8.
#define D_SYM_MATH_PSI_UPPER                "\xCE\xA8"          // U+03A8

// D_SYM_MATH_OMEGA_UPPER
//   constant: U+03A9, greek capital letter omega, in UTF-8.
#define D_SYM_MATH_OMEGA_UPPER              "\xCE\xA9"          // U+03A9


//==============================================================================
// 5.  GREEK LETTERS (LOWERCASE)
//==============================================================================

// D_SYM_MATH_ALPHA
//   constant: U+03B1, greek small letter alpha, in UTF-8.
#define D_SYM_MATH_ALPHA                    "\xCE\xB1"          // U+03B1

// D_SYM_MATH_BETA
//   constant: U+03B2, greek small letter beta, in UTF-8.
#define D_SYM_MATH_BETA                     "\xCE\xB2"          // U+03B2

// D_SYM_MATH_GAMMA
//   constant: U+03B3, greek small letter gamma, in UTF-8.
#define D_SYM_MATH_GAMMA                    "\xCE\xB3"          // U+03B3

// D_SYM_MATH_DELTA
//   constant: U+03B4, greek small letter delta, in UTF-8.
#define D_SYM_MATH_DELTA                    "\xCE\xB4"          // U+03B4

// D_SYM_MATH_EPSILON
//   constant: U+03B5, greek small letter epsilon, in UTF-8.
#define D_SYM_MATH_EPSILON                  "\xCE\xB5"          // U+03B5

// D_SYM_MATH_ZETA
//   constant: U+03B6, greek small letter zeta, in UTF-8.
#define D_SYM_MATH_ZETA                     "\xCE\xB6"          // U+03B6

// D_SYM_MATH_ETA
//   constant: U+03B7, greek small letter eta, in UTF-8.
#define D_SYM_MATH_ETA                      "\xCE\xB7"          // U+03B7

// D_SYM_MATH_THETA
//   constant: U+03B8, greek small letter theta, in UTF-8.
#define D_SYM_MATH_THETA                    "\xCE\xB8"          // U+03B8

// D_SYM_MATH_IOTA
//   constant: U+03B9, greek small letter iota, in UTF-8.
#define D_SYM_MATH_IOTA                     "\xCE\xB9"          // U+03B9

// D_SYM_MATH_KAPPA
//   constant: U+03BA, greek small letter kappa, in UTF-8.
#define D_SYM_MATH_KAPPA                    "\xCE\xBA"          // U+03BA

// D_SYM_MATH_LAMBDA
//   constant: U+03BB, greek small letter lamda, in UTF-8.
#define D_SYM_MATH_LAMBDA                   "\xCE\xBB"          // U+03BB

// D_SYM_MATH_MU
//   constant: U+03BC, greek small letter mu, in UTF-8.
#define D_SYM_MATH_MU                       "\xCE\xBC"          // U+03BC

// D_SYM_MATH_NU
//   constant: U+03BD, greek small letter nu, in UTF-8.
#define D_SYM_MATH_NU                       "\xCE\xBD"          // U+03BD

// D_SYM_MATH_XI
//   constant: U+03BE, greek small letter xi, in UTF-8.
#define D_SYM_MATH_XI                       "\xCE\xBE"          // U+03BE

// D_SYM_MATH_OMICRON
//   constant: U+03BF, greek small letter omicron, in UTF-8.
#define D_SYM_MATH_OMICRON                  "\xCE\xBF"          // U+03BF

// D_SYM_MATH_PI
//   constant: U+03C0, greek small letter pi, in UTF-8.
#define D_SYM_MATH_PI                       "\xCF\x80"          // U+03C0

// D_SYM_MATH_RHO
//   constant: U+03C1, greek small letter rho, in UTF-8.
#define D_SYM_MATH_RHO                      "\xCF\x81"          // U+03C1

// D_SYM_MATH_SIGMA_FINAL
//   constant: U+03C2, greek small letter final sigma, in UTF-8.
#define D_SYM_MATH_SIGMA_FINAL              "\xCF\x82"          // U+03C2 (final sigma)

// D_SYM_MATH_SIGMA
//   constant: U+03C3, greek small letter sigma, in UTF-8.
#define D_SYM_MATH_SIGMA                    "\xCF\x83"          // U+03C3

// D_SYM_MATH_TAU
//   constant: U+03C4, greek small letter tau, in UTF-8.
#define D_SYM_MATH_TAU                      "\xCF\x84"          // U+03C4

// D_SYM_MATH_UPSILON
//   constant: U+03C5, greek small letter upsilon, in UTF-8.
#define D_SYM_MATH_UPSILON                  "\xCF\x85"          // U+03C5

// D_SYM_MATH_PHI
//   constant: U+03C6, greek small letter phi, in UTF-8.
#define D_SYM_MATH_PHI                      "\xCF\x86"          // U+03C6

// D_SYM_MATH_CHI
//   constant: U+03C7, greek small letter chi, in UTF-8.
#define D_SYM_MATH_CHI                      "\xCF\x87"          // U+03C7

// D_SYM_MATH_PSI
//   constant: U+03C8, greek small letter psi, in UTF-8.
#define D_SYM_MATH_PSI                      "\xCF\x88"          // U+03C8

// D_SYM_MATH_OMEGA
//   constant: U+03C9, greek small letter omega, in UTF-8.
#define D_SYM_MATH_OMEGA                    "\xCF\x89"          // U+03C9

// variant greek letters

// D_SYM_MATH_VAR_EPSILON
//   constant: U+03F5, greek lunate epsilon symbol, in UTF-8.
#define D_SYM_MATH_VAR_EPSILON              "\xCF\xB5"          // U+03F5

// D_SYM_MATH_VAR_THETA
//   constant: U+03D1, greek theta symbol, in UTF-8.
#define D_SYM_MATH_VAR_THETA                "\xCF\x91"          // U+03D1

// D_SYM_MATH_VAR_KAPPA
//   constant: U+03F0, greek kappa symbol, in UTF-8.
#define D_SYM_MATH_VAR_KAPPA                "\xCF\xB0"          // U+03F0

// D_SYM_MATH_VAR_PHI
//   constant: U+03D5, greek phi symbol, in UTF-8.
#define D_SYM_MATH_VAR_PHI                  "\xCF\x95"          // U+03D5

// D_SYM_MATH_VAR_RHO
//   constant: U+03F1, greek rho symbol, in UTF-8.
#define D_SYM_MATH_VAR_RHO                  "\xCF\xB1"          // U+03F1

// D_SYM_MATH_VAR_PI
//   constant: U+03D6, greek pi symbol, in UTF-8.
#define D_SYM_MATH_VAR_PI                   "\xCF\x96"          // U+03D6


//==============================================================================
// 6.  CALCULUS & ANALYSIS
//==============================================================================
// integrals

// D_SYM_MATH_INTEGRAL
//   constant: U+222B, integral, in UTF-8.
#define D_SYM_MATH_INTEGRAL                 "\xE2\x88\xAB"      // U+222B

// D_SYM_MATH_DOUBLE_INTEGRAL
//   constant: U+222C, double integral, in UTF-8.
#define D_SYM_MATH_DOUBLE_INTEGRAL          "\xE2\x88\xAC"      // U+222C

// D_SYM_MATH_TRIPLE_INTEGRAL
//   constant: U+222D, triple integral, in UTF-8.
#define D_SYM_MATH_TRIPLE_INTEGRAL          "\xE2\x88\xAD"      // U+222D

// D_SYM_MATH_CONTOUR_INTEGRAL
//   constant: U+222E, contour integral, in UTF-8.
#define D_SYM_MATH_CONTOUR_INTEGRAL         "\xE2\x88\xAE"      // U+222E

// D_SYM_MATH_SURFACE_INTEGRAL
//   constant: U+222F, surface integral, in UTF-8.
#define D_SYM_MATH_SURFACE_INTEGRAL         "\xE2\x88\xAF"      // U+222F

// D_SYM_MATH_VOLUME_INTEGRAL
//   constant: U+2230, volume integral, in UTF-8.
#define D_SYM_MATH_VOLUME_INTEGRAL          "\xE2\x88\xB0"      // U+2230

// D_SYM_MATH_CLOCKWISE_INTEGRAL
//   constant: U+2231, clockwise integral, in UTF-8.
#define D_SYM_MATH_CLOCKWISE_INTEGRAL       "\xE2\x88\xB1"      // U+2231

// D_SYM_MATH_ANTICLOCKWISE_INTEGRAL
//   constant: U+2232, clockwise contour integral, in UTF-8.
#define D_SYM_MATH_ANTICLOCKWISE_INTEGRAL   "\xE2\x88\xB2"      // U+2232

// D_SYM_MATH_ANTICLOCKWISE_CONTOUR
//   constant: U+2233, anticlockwise contour integral, in UTF-8.
#define D_SYM_MATH_ANTICLOCKWISE_CONTOUR    "\xE2\x88\xB3"      // U+2233

// differentials

// D_SYM_MATH_PARTIAL
//   constant: U+2202, partial differential, in UTF-8.
#define D_SYM_MATH_PARTIAL                  "\xE2\x88\x82"      // U+2202

// D_SYM_MATH_NABLA
//   constant: U+2207, nabla (gradient/del), in UTF-8.
#define D_SYM_MATH_NABLA                    "\xE2\x88\x87"      //  U+2207 (gradient/del)

// D_SYM_MATH_INCREMENT
//   constant: U+2206, increment (laplace/increment), in UTF-8.
#define D_SYM_MATH_INCREMENT                "\xE2\x88\x86"      // U+2206 (laplace/increment)

// D_SYM_MATH_PRIME
//   constant: U+2032, prime, in UTF-8.
#define D_SYM_MATH_PRIME                    "\xE2\x80\xB2"      // U+2032

// D_SYM_MATH_DOUBLE_PRIME
//   constant: U+2033, double prime, in UTF-8.
#define D_SYM_MATH_DOUBLE_PRIME             "\xE2\x80\xB3"      // U+2033

// D_SYM_MATH_TRIPLE_PRIME
//   constant: U+2034, triple prime, in UTF-8.
#define D_SYM_MATH_TRIPLE_PRIME             "\xE2\x80\xB4"      // U+2034

// D_SYM_MATH_QUADRUPLE_PRIME
//   constant: U+2057, quadruple prime, in UTF-8.
#define D_SYM_MATH_QUADRUPLE_PRIME          "\xE2\x81\x97"      // U+2057

// D_SYM_MATH_REVERSED_PRIME
//   constant: U+2035, reversed prime, in UTF-8.
#define D_SYM_MATH_REVERSED_PRIME           "\xE2\x80\xB5"      // U+2035

// D_SYM_MATH_DERIVATIVE
//   constant: another name for D_SYM_MATH_PRIME.
#define D_SYM_MATH_DERIVATIVE               D_SYM_MATH_PRIME

// limits

// D_SYM_MATH_INFINITY
//   constant: U+221E, infinity, in UTF-8.
#define D_SYM_MATH_INFINITY                 "\xE2\x88\x9E"      // U+221E

// D_SYM_MATH_ALEPH
//   constant: U+2135, alef symbol (aleph), in UTF-8.
#define D_SYM_MATH_ALEPH                    "\xE2\x84\xB5"      // U+2135 (aleph)

// D_SYM_MATH_BETH
//   constant: U+2136, bet symbol (beth), in UTF-8.
#define D_SYM_MATH_BETH                     "\xE2\x84\xB6"      // U+2136 (beth)

// D_SYM_MATH_GIMEL
//   constant: U+2137, gimel symbol, in UTF-8.
#define D_SYM_MATH_GIMEL                    "\xE2\x84\xB7"      // U+2137 (gimel)

// D_SYM_MATH_DALET
//   constant: U+2138, dalet symbol, in UTF-8.
#define D_SYM_MATH_DALET                    "\xE2\x84\xB8"      // U+2138 (dalet)


//==============================================================================
// 7.  ALGEBRA & NUMBER THEORY
//==============================================================================
// divisibility

// D_SYM_MATH_DIVIDES
//   constant: U+2223, divides, in UTF-8.
#define D_SYM_MATH_DIVIDES                  "\xE2\x88\xA3"      // U+2223

// D_SYM_MATH_NOT_DIVIDES
//   constant: U+2224, does not divide, in UTF-8.
#define D_SYM_MATH_NOT_DIVIDES              "\xE2\x88\xA4"      // U+2224

// D_SYM_MATH_PARALLEL
//   constant: U+2225, parallel to, in UTF-8.
#define D_SYM_MATH_PARALLEL                 "\xE2\x88\xA5"      // U+2225

// D_SYM_MATH_NOT_PARALLEL
//   constant: U+2226, not parallel to, in UTF-8.
#define D_SYM_MATH_NOT_PARALLEL             "\xE2\x88\xA6"      // U+2226

// modular arithmetic

// D_SYM_MATH_MODULO
//   constant: the text "mod".
#define D_SYM_MATH_MODULO                   "\x6D\x6F\x64"      // mod (text)

// group theory

// D_SYM_MATH_WREATH
//   constant: U+2240, wreath product, in UTF-8.
#define D_SYM_MATH_WREATH                   "\xE2\x89\x80"      // U+2240

// D_SYM_MATH_NORMAL_SUBGROUP
//   constant: U+22B2, normal subgroup of, in UTF-8.
#define D_SYM_MATH_NORMAL_SUBGROUP          "\xE2\x8A\xB2"      // U+22B2

// D_SYM_MATH_CONTAINS_NORMAL
//   constant: U+22B3, contains as normal subgroup, in UTF-8.
#define D_SYM_MATH_CONTAINS_NORMAL          "\xE2\x8A\xB3"      // U+22B3

// D_SYM_MATH_NORMAL_SUBGROUP_EQ
//   constant: U+22B4, normal subgroup of or equal to, in UTF-8.
#define D_SYM_MATH_NORMAL_SUBGROUP_EQ       "\xE2\x8A\xB4"      // U+22B4

// D_SYM_MATH_CONTAINS_NORMAL_EQ
//   constant: U+22B5, contains as normal subgroup or equal to, in UTF-8.
#define D_SYM_MATH_CONTAINS_NORMAL_EQ       "\xE2\x8A\xB5"      // U+22B5

// abstract algebra

// D_SYM_MATH_DIRECT_SUM
//   constant: U+2295, circled plus, in UTF-8.
#define D_SYM_MATH_DIRECT_SUM               "\xE2\x8A\x95"      // U+2295

// D_SYM_MATH_CIRCLED_MINUS
//   constant: U+2296, circled minus, in UTF-8.
#define D_SYM_MATH_CIRCLED_MINUS            "\xE2\x8A\x96"      // U+2296

// D_SYM_MATH_TENSOR_PRODUCT
//   constant: U+2297, circled times, in UTF-8.
#define D_SYM_MATH_TENSOR_PRODUCT           "\xE2\x8A\x97"      // U+2297

// D_SYM_MATH_CIRCLED_SLASH
//   constant: U+2298, circled division slash, in UTF-8.
#define D_SYM_MATH_CIRCLED_SLASH            "\xE2\x8A\x98"      // U+2298

// D_SYM_MATH_CIRCLED_DOT
//   constant: U+2299, circled dot operator, in UTF-8.
#define D_SYM_MATH_CIRCLED_DOT              "\xE2\x8A\x99"      // U+2299

// D_SYM_MATH_CIRCLED_RING
//   constant: U+229A, circled ring operator, in UTF-8.
#define D_SYM_MATH_CIRCLED_RING             "\xE2\x8A\x9A"      // U+229A

// D_SYM_MATH_CIRCLED_ASTERISK
//   constant: U+229B, circled asterisk operator, in UTF-8.
#define D_SYM_MATH_CIRCLED_ASTERISK         "\xE2\x8A\x9B"      // U+229B

// D_SYM_MATH_CIRCLED_EQUALS
//   constant: U+229C, circled equals, in UTF-8.
#define D_SYM_MATH_CIRCLED_EQUALS           "\xE2\x8A\x9C"      // U+229C

// D_SYM_MATH_CIRCLED_DASH
//   constant: U+229D, circled dash, in UTF-8.
#define D_SYM_MATH_CIRCLED_DASH             "\xE2\x8A\x9D"      // U+229D

// square operators

// D_SYM_MATH_SQUARED_PLUS
//   constant: U+229E, squared plus, in UTF-8.
#define D_SYM_MATH_SQUARED_PLUS             "\xE2\x8A\x9E"      // U+229E

// D_SYM_MATH_SQUARED_MINUS
//   constant: U+229F, squared minus, in UTF-8.
#define D_SYM_MATH_SQUARED_MINUS            "\xE2\x8A\x9F"      // U+229F

// D_SYM_MATH_SQUARED_TIMES
//   constant: U+22A0, squared times, in UTF-8.
#define D_SYM_MATH_SQUARED_TIMES            "\xE2\x8A\xA0"      // U+22A0

// D_SYM_MATH_SQUARED_DOT
//   constant: U+22A1, squared dot operator, in UTF-8.
#define D_SYM_MATH_SQUARED_DOT              "\xE2\x8A\xA1"      // U+22A1


//==============================================================================
// 8.  GEOMETRY & VECTORS
//==============================================================================
// angles

// D_SYM_MATH_ANGLE
//   constant: U+2220, angle, in UTF-8.
#define D_SYM_MATH_ANGLE                    "\xE2\x88\xA0"      // U+2220

// D_SYM_MATH_MEASURED_ANGLE
//   constant: U+2221, measured angle, in UTF-8.
#define D_SYM_MATH_MEASURED_ANGLE           "\xE2\x88\xA1"      // U+2221

// D_SYM_MATH_SPHERICAL_ANGLE
//   constant: U+2222, spherical angle, in UTF-8.
#define D_SYM_MATH_SPHERICAL_ANGLE          "\xE2\x88\xA2"      // U+2222

// D_SYM_MATH_RIGHT_ANGLE
//   constant: U+221F, right angle, in UTF-8.
#define D_SYM_MATH_RIGHT_ANGLE              "\xE2\x88\x9F"      // U+221F

// D_SYM_MATH_DEGREE
//   constant: U+00B0, degree sign, in UTF-8.
#define D_SYM_MATH_DEGREE                   "\xC2\xB0"          // U+00B0

// perpendicular & parallel

// D_SYM_MATH_PERPENDICULAR
//   constant: U+27C2, perpendicular, in UTF-8.
#define D_SYM_MATH_PERPENDICULAR            "\xE2\x9F\x82"      // U+27C2

// D_SYM_MATH_PERP
//   constant: another name for D_SYM_MATH_PERPENDICULAR.
#define D_SYM_MATH_PERP                     D_SYM_MATH_PERPENDICULAR

// geometric shapes

// D_SYM_MATH_TRIANGLE
//   constant: U+25B3, white up-pointing triangle, in UTF-8.
#define D_SYM_MATH_TRIANGLE                 "\xE2\x96\xB3"      // U+25B3

// D_SYM_MATH_SQUARE
//   constant: U+25A1, white square, in UTF-8.
#define D_SYM_MATH_SQUARE                   "\xE2\x96\xA1"      // U+25A1

// D_SYM_MATH_CIRCLE_OP
//   constant: U+25CB, white circle, in UTF-8.
#define D_SYM_MATH_CIRCLE_OP                "\xE2\x97\x8B"      // U+25CB

// D_SYM_MATH_DIAMOND
//   constant: U+25C7, white diamond, in UTF-8.
#define D_SYM_MATH_DIAMOND                  "\xE2\x97\x87"      // U+25C7

// D_SYM_MATH_LOZENGE
//   constant: U+25CA, lozenge, in UTF-8.
#define D_SYM_MATH_LOZENGE                  "\xE2\x97\x8A"      // U+25CA

// vector operations

// D_SYM_MATH_DOT_PRODUCT
//   constant: another name for D_SYM_MATH_MULTIPLY_DOT.
#define D_SYM_MATH_DOT_PRODUCT              D_SYM_MATH_MULTIPLY_DOT

// D_SYM_MATH_CROSS_PRODUCT
//   constant: U+00D7, multiplication sign, in UTF-8.
#define D_SYM_MATH_CROSS_PRODUCT            "\xC3\x97"          // U+00D7

// D_SYM_MATH_VECTOR_OR_CROSS
//   constant: U+22C0, n-ary logical and (wedge), in UTF-8.
#define D_SYM_MATH_VECTOR_OR_CROSS          "\xE2\x8B\x80"      // U+22C0 (wedge)

// D_SYM_MATH_WEDGE
//   constant: U+2227, logical and, in UTF-8.
#define D_SYM_MATH_WEDGE                    "\xE2\x88\xA7"      // U+2227

// D_SYM_MATH_OUTER_PRODUCT
//   constant: U+2297, circled times, in UTF-8.
#define D_SYM_MATH_OUTER_PRODUCT            "\xE2\x8A\x97"      // U+2297


//==============================================================================
// 9.  NUMBER SETS
//==============================================================================
// standard number sets (double-struck/blackboard bold)

// D_SYM_MATH_NATURALS
//   constant: U+2115, double-struck capital n, in UTF-8.
#define D_SYM_MATH_NATURALS                 "\xE2\x84\x95"      // U+2115

// D_SYM_MATH_INTEGERS
//   constant: U+2124, double-struck capital z, in UTF-8.
#define D_SYM_MATH_INTEGERS                 "\xE2\x84\xA4"      // U+2124

// D_SYM_MATH_RATIONALS
//   constant: U+211A, double-struck capital q, in UTF-8.
#define D_SYM_MATH_RATIONALS                "\xE2\x84\x9A"      // U+211A

// D_SYM_MATH_REALS
//   constant: U+211D, double-struck capital r, in UTF-8.
#define D_SYM_MATH_REALS                    "\xE2\x84\x9D"      // U+211D

// D_SYM_MATH_COMPLEX
//   constant: U+2102, double-struck capital c, in UTF-8.
#define D_SYM_MATH_COMPLEX                  "\xE2\x84\x82"      // U+2102

// D_SYM_MATH_PRIMES
//   constant: U+2119, double-struck capital p, in UTF-8.
#define D_SYM_MATH_PRIMES                   "\xE2\x84\x99"      // U+2119

// D_SYM_MATH_QUATERNIONS
//   constant: U+210D, double-struck capital h, in UTF-8.
#define D_SYM_MATH_QUATERNIONS              "\xE2\x84\x8D"      // U+210D

// additional double-struck letters

// D_SYM_MATH_DBL_A
//   constant: U+1D538, mathematical double-struck capital a, in UTF-8.
#define D_SYM_MATH_DBL_A                    "\xF0\x9D\x94\xB8"  // U+1D538

// D_SYM_MATH_DBL_B
//   constant: U+1D539, mathematical double-struck capital b, in UTF-8.
#define D_SYM_MATH_DBL_B                    "\xF0\x9D\x94\xB9"  // U+1D539

// D_SYM_MATH_DBL_D
//   constant: U+1D53B, mathematical double-struck capital d, in UTF-8.
#define D_SYM_MATH_DBL_D                    "\xF0\x9D\x94\xBB"  // U+1D53B

// D_SYM_MATH_DBL_E
//   constant: U+1D53C, mathematical double-struck capital e, in UTF-8.
#define D_SYM_MATH_DBL_E                    "\xF0\x9D\x94\xBC"  // U+1D53C

// D_SYM_MATH_DBL_F
//   constant: U+1D53D, mathematical double-struck capital f, in UTF-8.
#define D_SYM_MATH_DBL_F                    "\xF0\x9D\x94\xBD"  // U+1D53D

// D_SYM_MATH_DBL_G
//   constant: U+1D53E, mathematical double-struck capital g, in UTF-8.
#define D_SYM_MATH_DBL_G                    "\xF0\x9D\x94\xBE"  // U+1D53E

// D_SYM_MATH_DBL_I
//   constant: U+1D540, mathematical double-struck capital i, in UTF-8.
#define D_SYM_MATH_DBL_I                    "\xF0\x9D\x95\x80"  // U+1D540

// D_SYM_MATH_DBL_J
//   constant: U+1D541, mathematical double-struck capital j, in UTF-8.
#define D_SYM_MATH_DBL_J                    "\xF0\x9D\x95\x81"  // U+1D541

// D_SYM_MATH_DBL_K
//   constant: U+1D542, mathematical double-struck capital k, in UTF-8.
#define D_SYM_MATH_DBL_K                    "\xF0\x9D\x95\x82"  // U+1D542

// D_SYM_MATH_DBL_L
//   constant: U+1D543, mathematical double-struck capital l, in UTF-8.
#define D_SYM_MATH_DBL_L                    "\xF0\x9D\x95\x83"  // U+1D543

// D_SYM_MATH_DBL_M
//   constant: U+1D544, mathematical double-struck capital m, in UTF-8.
#define D_SYM_MATH_DBL_M                    "\xF0\x9D\x95\x84"  // U+1D544

// D_SYM_MATH_DBL_O
//   constant: U+1D546, mathematical double-struck capital o, in UTF-8.
#define D_SYM_MATH_DBL_O                    "\xF0\x9D\x95\x86"  // U+1D546

// D_SYM_MATH_DBL_S
//   constant: U+1D54A, mathematical double-struck capital s, in UTF-8.
#define D_SYM_MATH_DBL_S                    "\xF0\x9D\x95\x8A"  // U+1D54A

// D_SYM_MATH_DBL_T
//   constant: U+1D54B, mathematical double-struck capital t, in UTF-8.
#define D_SYM_MATH_DBL_T                    "\xF0\x9D\x95\x8B"  // U+1D54B

// D_SYM_MATH_DBL_U
//   constant: U+1D54C, mathematical double-struck capital u, in UTF-8.
#define D_SYM_MATH_DBL_U                    "\xF0\x9D\x95\x8C"  // U+1D54C

// D_SYM_MATH_DBL_V
//   constant: U+1D54D, mathematical double-struck capital v, in UTF-8.
#define D_SYM_MATH_DBL_V                    "\xF0\x9D\x95\x8D"  // U+1D54D

// D_SYM_MATH_DBL_W
//   constant: U+1D54E, mathematical double-struck capital w, in UTF-8.
#define D_SYM_MATH_DBL_W                    "\xF0\x9D\x95\x8E"  // U+1D54E

// D_SYM_MATH_DBL_X
//   constant: U+1D54F, mathematical double-struck capital x, in UTF-8.
#define D_SYM_MATH_DBL_X                    "\xF0\x9D\x95\x8F"  // U+1D54F

// D_SYM_MATH_DBL_Y
//   constant: U+1D550, mathematical double-struck capital y, in UTF-8.
#define D_SYM_MATH_DBL_Y                    "\xF0\x9D\x95\x90"  // U+1D550


//==============================================================================
// 10. SUBSCRIPTS & SUPERSCRIPTS
//==============================================================================
// superscript digits

// D_SYM_MATH_SUP_0
//   constant: U+2070, superscript zero, in UTF-8.
#define D_SYM_MATH_SUP_0                    "\xE2\x81\xB0"      // U+2070

// D_SYM_MATH_SUP_1
//   constant: U+00B9, superscript one, in UTF-8.
#define D_SYM_MATH_SUP_1                    "\xC2\xB9"          // U+00B9

// D_SYM_MATH_SUP_2
//   constant: U+00B2, superscript two, in UTF-8.
#define D_SYM_MATH_SUP_2                    "\xC2\xB2"          // U+00B2

// D_SYM_MATH_SUP_3
//   constant: U+00B3, superscript three, in UTF-8.
#define D_SYM_MATH_SUP_3                    "\xC2\xB3"          // U+00B3

// D_SYM_MATH_SUP_4
//   constant: U+2074, superscript four, in UTF-8.
#define D_SYM_MATH_SUP_4                    "\xE2\x81\xB4"      // U+2074

// D_SYM_MATH_SUP_5
//   constant: U+2075, superscript five, in UTF-8.
#define D_SYM_MATH_SUP_5                    "\xE2\x81\xB5"      // U+2075

// D_SYM_MATH_SUP_6
//   constant: U+2076, superscript six, in UTF-8.
#define D_SYM_MATH_SUP_6                    "\xE2\x81\xB6"      // U+2076

// D_SYM_MATH_SUP_7
//   constant: U+2077, superscript seven, in UTF-8.
#define D_SYM_MATH_SUP_7                    "\xE2\x81\xB7"      // U+2077

// D_SYM_MATH_SUP_8
//   constant: U+2078, superscript eight, in UTF-8.
#define D_SYM_MATH_SUP_8                    "\xE2\x81\xB8"      // U+2078

// D_SYM_MATH_SUP_9
//   constant: U+2079, superscript nine, in UTF-8.
#define D_SYM_MATH_SUP_9                    "\xE2\x81\xB9"      // U+2079

// superscript operators

// D_SYM_MATH_SUP_PLUS
//   constant: U+207A, superscript plus sign, in UTF-8.
#define D_SYM_MATH_SUP_PLUS                 "\xE2\x81\xBA"      // U+207A

// D_SYM_MATH_SUP_MINUS
//   constant: U+207B, superscript minus, in UTF-8.
#define D_SYM_MATH_SUP_MINUS                "\xE2\x81\xBB"      // U+207B

// D_SYM_MATH_SUP_EQUALS
//   constant: U+207C, superscript equals sign, in UTF-8.
#define D_SYM_MATH_SUP_EQUALS               "\xE2\x81\xBC"      // U+207C

// D_SYM_MATH_SUP_LPAREN
//   constant: U+207D, superscript left parenthesis, in UTF-8.
#define D_SYM_MATH_SUP_LPAREN               "\xE2\x81\xBD"      // U+207D

// D_SYM_MATH_SUP_RPAREN
//   constant: U+207E, superscript right parenthesis, in UTF-8.
#define D_SYM_MATH_SUP_RPAREN               "\xE2\x81\xBE"      // U+207E

// D_SYM_MATH_SUP_N
//   constant: U+207F, superscript latin small letter n, in UTF-8.
#define D_SYM_MATH_SUP_N                    "\xE2\x81\xBF"      // U+207F

// D_SYM_MATH_SUP_I
//   constant: U+2071, superscript latin small letter i, in UTF-8.
#define D_SYM_MATH_SUP_I                    "\xE2\x81\xB1"      // U+2071

// subscript digits

// D_SYM_MATH_SUB_0
//   constant: U+2080, subscript zero, in UTF-8.
#define D_SYM_MATH_SUB_0                    "\xE2\x82\x80"      // U+2080

// D_SYM_MATH_SUB_1
//   constant: U+2081, subscript one, in UTF-8.
#define D_SYM_MATH_SUB_1                    "\xE2\x82\x81"      // U+2081

// D_SYM_MATH_SUB_2
//   constant: U+2082, subscript two, in UTF-8.
#define D_SYM_MATH_SUB_2                    "\xE2\x82\x82"      // U+2082

// D_SYM_MATH_SUB_3
//   constant: U+2083, subscript three, in UTF-8.
#define D_SYM_MATH_SUB_3                    "\xE2\x82\x83"      // U+2083

// D_SYM_MATH_SUB_4
//   constant: U+2084, subscript four, in UTF-8.
#define D_SYM_MATH_SUB_4                    "\xE2\x82\x84"      // U+2084

// D_SYM_MATH_SUB_5
//   constant: U+2085, subscript five, in UTF-8.
#define D_SYM_MATH_SUB_5                    "\xE2\x82\x85"      // U+2085

// D_SYM_MATH_SUB_6
//   constant: U+2086, subscript six, in UTF-8.
#define D_SYM_MATH_SUB_6                    "\xE2\x82\x86"      // U+2086

// D_SYM_MATH_SUB_7
//   constant: U+2087, subscript seven, in UTF-8.
#define D_SYM_MATH_SUB_7                    "\xE2\x82\x87"      // U+2087

// D_SYM_MATH_SUB_8
//   constant: U+2088, subscript eight, in UTF-8.
#define D_SYM_MATH_SUB_8                    "\xE2\x82\x88"      // U+2088

// D_SYM_MATH_SUB_9
//   constant: U+2089, subscript nine, in UTF-8.
#define D_SYM_MATH_SUB_9                    "\xE2\x82\x89"      // U+2089

// subscript operators

// D_SYM_MATH_SUB_PLUS
//   constant: U+208A, subscript plus sign, in UTF-8.
#define D_SYM_MATH_SUB_PLUS                 "\xE2\x82\x8A"      // U+208A

// D_SYM_MATH_SUB_MINUS
//   constant: U+208B, subscript minus, in UTF-8.
#define D_SYM_MATH_SUB_MINUS                "\xE2\x82\x8B"      // U+208B

// D_SYM_MATH_SUB_EQUALS
//   constant: U+208C, subscript equals sign, in UTF-8.
#define D_SYM_MATH_SUB_EQUALS               "\xE2\x82\x8C"      // U+208C

// D_SYM_MATH_SUB_LPAREN
//   constant: U+208D, subscript left parenthesis, in UTF-8.
#define D_SYM_MATH_SUB_LPAREN               "\xE2\x82\x8D"      // U+208D

// D_SYM_MATH_SUB_RPAREN
//   constant: U+208E, subscript right parenthesis, in UTF-8.
#define D_SYM_MATH_SUB_RPAREN               "\xE2\x82\x8E"      // U+208E

// subscript letters

// D_SYM_MATH_SUB_A
//   constant: U+2090, latin subscript small letter a, in UTF-8.
#define D_SYM_MATH_SUB_A                    "\xE2\x82\x90"      // U+2090

// D_SYM_MATH_SUB_E
//   constant: U+2091, latin subscript small letter e, in UTF-8.
#define D_SYM_MATH_SUB_E                    "\xE2\x82\x91"      // U+2091

// D_SYM_MATH_SUB_H
//   constant: U+2095, latin subscript small letter h, in UTF-8.
#define D_SYM_MATH_SUB_H                    "\xE2\x82\x95"      // U+2095

// D_SYM_MATH_SUB_I
//   constant: U+1D62, latin subscript small letter i, in UTF-8.
#define D_SYM_MATH_SUB_I                    "\xE1\xB5\xA2"      // U+1D62

// D_SYM_MATH_SUB_J
//   constant: U+2C7C, latin subscript small letter j, in UTF-8.
#define D_SYM_MATH_SUB_J                    "\xE2\xB1\xBC"      // U+2C7C

// D_SYM_MATH_SUB_K
//   constant: U+2096, latin subscript small letter k, in UTF-8.
#define D_SYM_MATH_SUB_K                    "\xE2\x82\x96"      // U+2096

// D_SYM_MATH_SUB_L
//   constant: U+2097, latin subscript small letter l, in UTF-8.
#define D_SYM_MATH_SUB_L                    "\xE2\x82\x97"      // U+2097

// D_SYM_MATH_SUB_M
//   constant: U+2098, latin subscript small letter m, in UTF-8.
#define D_SYM_MATH_SUB_M                    "\xE2\x82\x98"      // U+2098

// D_SYM_MATH_SUB_N
//   constant: U+2099, latin subscript small letter n, in UTF-8.
#define D_SYM_MATH_SUB_N                    "\xE2\x82\x99"      // U+2099

// D_SYM_MATH_SUB_O
//   constant: U+2092, latin subscript small letter o, in UTF-8.
#define D_SYM_MATH_SUB_O                    "\xE2\x82\x92"      // U+2092

// D_SYM_MATH_SUB_P
//   constant: U+209A, latin subscript small letter p, in UTF-8.
#define D_SYM_MATH_SUB_P                    "\xE2\x82\x9A"      // U+209A

// D_SYM_MATH_SUB_R
//   constant: U+1D63, latin subscript small letter r, in UTF-8.
#define D_SYM_MATH_SUB_R                    "\xE1\xB5\xA3"      // U+1D63

// D_SYM_MATH_SUB_S
//   constant: U+209B, latin subscript small letter s, in UTF-8.
#define D_SYM_MATH_SUB_S                    "\xE2\x82\x9B"      // U+209B

// D_SYM_MATH_SUB_T
//   constant: U+209C, latin subscript small letter t, in UTF-8.
#define D_SYM_MATH_SUB_T                    "\xE2\x82\x9C"      // U+209C

// D_SYM_MATH_SUB_U
//   constant: U+1D64, latin subscript small letter u, in UTF-8.
#define D_SYM_MATH_SUB_U                    "\xE1\xB5\xA4"      // U+1D64

// D_SYM_MATH_SUB_V
//   constant: U+1D65, latin subscript small letter v, in UTF-8.
#define D_SYM_MATH_SUB_V                    "\xE1\xB5\xA5"      // U+1D65

// D_SYM_MATH_SUB_X
//   constant: U+2093, latin subscript small letter x, in UTF-8.
#define D_SYM_MATH_SUB_X                    "\xE2\x82\x93"      // U+2093


//==============================================================================
// 11. FRACTIONS & NUMERIC
//==============================================================================
// vulgar fractions

// D_SYM_MATH_FRAC_1_4
//   constant: U+00BC, vulgar fraction one quarter, in UTF-8.
#define D_SYM_MATH_FRAC_1_4                 "\xC2\xBC"          // U+00BC

// D_SYM_MATH_FRAC_1_2
//   constant: U+00BD, vulgar fraction one half, in UTF-8.
#define D_SYM_MATH_FRAC_1_2                 "\xC2\xBD"          // U+00BD

// D_SYM_MATH_FRAC_3_4
//   constant: U+00BE, vulgar fraction three quarters, in UTF-8.
#define D_SYM_MATH_FRAC_3_4                 "\xC2\xBE"          // U+00BE

// D_SYM_MATH_FRAC_1_7
//   constant: U+2150, vulgar fraction one seventh, in UTF-8.
#define D_SYM_MATH_FRAC_1_7                 "\xE2\x85\x90"      // U+2150

// D_SYM_MATH_FRAC_1_9
//   constant: U+2151, vulgar fraction one ninth, in UTF-8.
#define D_SYM_MATH_FRAC_1_9                 "\xE2\x85\x91"      // U+2151

// D_SYM_MATH_FRAC_1_10
//   constant: U+2152, vulgar fraction one tenth, in UTF-8.
#define D_SYM_MATH_FRAC_1_10                "\xE2\x85\x92"      // U+2152

// D_SYM_MATH_FRAC_1_3
//   constant: U+2153, vulgar fraction one third, in UTF-8.
#define D_SYM_MATH_FRAC_1_3                 "\xE2\x85\x93"      // U+2153

// D_SYM_MATH_FRAC_2_3
//   constant: U+2154, vulgar fraction two thirds, in UTF-8.
#define D_SYM_MATH_FRAC_2_3                 "\xE2\x85\x94"      // U+2154

// D_SYM_MATH_FRAC_1_5
//   constant: U+2155, vulgar fraction one fifth, in UTF-8.
#define D_SYM_MATH_FRAC_1_5                 "\xE2\x85\x95"      // U+2155

// D_SYM_MATH_FRAC_2_5
//   constant: U+2156, vulgar fraction two fifths, in UTF-8.
#define D_SYM_MATH_FRAC_2_5                 "\xE2\x85\x96"      // U+2156

// D_SYM_MATH_FRAC_3_5
//   constant: U+2157, vulgar fraction three fifths, in UTF-8.
#define D_SYM_MATH_FRAC_3_5                 "\xE2\x85\x97"      // U+2157

// D_SYM_MATH_FRAC_4_5
//   constant: U+2158, vulgar fraction four fifths, in UTF-8.
#define D_SYM_MATH_FRAC_4_5                 "\xE2\x85\x98"      // U+2158

// D_SYM_MATH_FRAC_1_6
//   constant: U+2159, vulgar fraction one sixth, in UTF-8.
#define D_SYM_MATH_FRAC_1_6                 "\xE2\x85\x99"      // U+2159

// D_SYM_MATH_FRAC_5_6
//   constant: U+215A, vulgar fraction five sixths, in UTF-8.
#define D_SYM_MATH_FRAC_5_6                 "\xE2\x85\x9A"      // U+215A

// D_SYM_MATH_FRAC_1_8
//   constant: U+215B, vulgar fraction one eighth, in UTF-8.
#define D_SYM_MATH_FRAC_1_8                 "\xE2\x85\x9B"      // U+215B

// D_SYM_MATH_FRAC_3_8
//   constant: U+215C, vulgar fraction three eighths, in UTF-8.
#define D_SYM_MATH_FRAC_3_8                 "\xE2\x85\x9C"      // U+215C

// D_SYM_MATH_FRAC_5_8
//   constant: U+215D, vulgar fraction five eighths, in UTF-8.
#define D_SYM_MATH_FRAC_5_8                 "\xE2\x85\x9D"      // U+215D

// D_SYM_MATH_FRAC_7_8
//   constant: U+215E, vulgar fraction seven eighths, in UTF-8.
#define D_SYM_MATH_FRAC_7_8                 "\xE2\x85\x9E"      // U+215E

// D_SYM_MATH_FRAC_0_3
//   constant: U+2189, vulgar fraction zero thirds, in UTF-8.
#define D_SYM_MATH_FRAC_0_3                 "\xE2\x86\x89"      // U+2189

// fraction slash

// D_SYM_MATH_FRACTION_SLASH
//   constant: U+2044, fraction slash, in UTF-8.
#define D_SYM_MATH_FRACTION_SLASH           "\xE2\x81\x84"      // U+2044


//==============================================================================
// 12. ARROWS
//==============================================================================
// basic arrows

// D_SYM_MATH_ARROW_LEFT
//   constant: U+2190, leftwards arrow, in UTF-8.
#define D_SYM_MATH_ARROW_LEFT               "\xE2\x86\x90"      // U+2190

// D_SYM_MATH_ARROW_UP
//   constant: U+2191, upwards arrow, in UTF-8.
#define D_SYM_MATH_ARROW_UP                 "\xE2\x86\x91"      // U+2191

// D_SYM_MATH_ARROW_RIGHT
//   constant: U+2192, rightwards arrow, in UTF-8.
#define D_SYM_MATH_ARROW_RIGHT              "\xE2\x86\x92"      // U+2192

// D_SYM_MATH_ARROW_DOWN
//   constant: U+2193, downwards arrow, in UTF-8.
#define D_SYM_MATH_ARROW_DOWN               "\xE2\x86\x93"      // U+2193

// D_SYM_MATH_ARROW_LEFT_RIGHT
//   constant: U+2194, left right arrow, in UTF-8.
#define D_SYM_MATH_ARROW_LEFT_RIGHT         "\xE2\x86\x94"      // U+2194

// D_SYM_MATH_ARROW_UP_DOWN
//   constant: U+2195, up down arrow, in UTF-8.
#define D_SYM_MATH_ARROW_UP_DOWN            "\xE2\x86\x95"      // U+2195

// diagonal arrows

// D_SYM_MATH_ARROW_NW
//   constant: U+2196, north west arrow, in UTF-8.
#define D_SYM_MATH_ARROW_NW                 "\xE2\x86\x96"      // U+2196

// D_SYM_MATH_ARROW_NE
//   constant: U+2197, north east arrow, in UTF-8.
#define D_SYM_MATH_ARROW_NE                 "\xE2\x86\x97"      // U+2197

// D_SYM_MATH_ARROW_SE
//   constant: U+2198, south east arrow, in UTF-8.
#define D_SYM_MATH_ARROW_SE                 "\xE2\x86\x98"      // U+2198

// D_SYM_MATH_ARROW_SW
//   constant: U+2199, south west arrow, in UTF-8.
#define D_SYM_MATH_ARROW_SW                 "\xE2\x86\x99"      // U+2199

// double arrows (implications)

// D_SYM_MATH_DOUBLE_ARROW_LEFT
//   constant: U+21D0, leftwards double arrow, in UTF-8.
#define D_SYM_MATH_DOUBLE_ARROW_LEFT        "\xE2\x87\x90"      // U+21D0

// D_SYM_MATH_DOUBLE_ARROW_UP
//   constant: U+21D1, upwards double arrow, in UTF-8.
#define D_SYM_MATH_DOUBLE_ARROW_UP          "\xE2\x87\x91"      // U+21D1

// D_SYM_MATH_DOUBLE_ARROW_RIGHT
//   constant: U+21D2, rightwards double arrow, in UTF-8.
#define D_SYM_MATH_DOUBLE_ARROW_RIGHT       "\xE2\x87\x92"      // U+21D2

// D_SYM_MATH_DOUBLE_ARROW_DOWN
//   constant: U+21D3, downwards double arrow, in UTF-8.
#define D_SYM_MATH_DOUBLE_ARROW_DOWN        "\xE2\x87\x93"      // U+21D3

// D_SYM_MATH_DOUBLE_ARROW_LEFT_RIGHT
//   constant: U+21D4, left right double arrow, in UTF-8.
#define D_SYM_MATH_DOUBLE_ARROW_LEFT_RIGHT  "\xE2\x87\x94"      // U+21D4

// D_SYM_MATH_DOUBLE_ARROW_UP_DOWN
//   constant: U+21D5, up down double arrow, in UTF-8.
#define D_SYM_MATH_DOUBLE_ARROW_UP_DOWN     "\xE2\x87\x95"      // U+21D5

// logical arrows (aliases)

// D_SYM_MATH_IMPLIES
//   constant: another name for D_SYM_MATH_DOUBLE_ARROW_RIGHT.
#define D_SYM_MATH_IMPLIES                  D_SYM_MATH_DOUBLE_ARROW_RIGHT

// D_SYM_MATH_IMPLIED_BY
//   constant: another name for D_SYM_MATH_DOUBLE_ARROW_LEFT.
#define D_SYM_MATH_IMPLIED_BY               D_SYM_MATH_DOUBLE_ARROW_LEFT

// D_SYM_MATH_IFF
//   constant: another name for D_SYM_MATH_DOUBLE_ARROW_LEFT_RIGHT.
#define D_SYM_MATH_IFF                      D_SYM_MATH_DOUBLE_ARROW_LEFT_RIGHT

// D_SYM_MATH_MAPS_TO
//   constant: U+21A6, rightwards arrow from bar, in UTF-8.
#define D_SYM_MATH_MAPS_TO                  "\xE2\x86\xA6"      // U+21A6

// D_SYM_MATH_MAPS_FROM
//   constant: U+21A4, leftwards arrow from bar, in UTF-8.
#define D_SYM_MATH_MAPS_FROM                "\xE2\x86\xA4"      // U+21A4

// long arrows

// D_SYM_MATH_LONG_ARROW_LEFT
//   constant: U+27F5, long leftwards arrow, in UTF-8.
#define D_SYM_MATH_LONG_ARROW_LEFT          "\xE2\x9F\xB5"      // U+27F5

// D_SYM_MATH_LONG_ARROW_RIGHT
//   constant: U+27F6, long rightwards arrow, in UTF-8.
#define D_SYM_MATH_LONG_ARROW_RIGHT         "\xE2\x9F\xB6"      // U+27F6

// D_SYM_MATH_LONG_ARROW_LEFT_RIGHT
//   constant: U+27F7, long left right arrow, in UTF-8.
#define D_SYM_MATH_LONG_ARROW_LEFT_RIGHT    "\xE2\x9F\xB7"      // U+27F7

// D_SYM_MATH_LONG_DOUBLE_LEFT
//   constant: U+27F8, long leftwards double arrow, in UTF-8.
#define D_SYM_MATH_LONG_DOUBLE_LEFT         "\xE2\x9F\xB8"      // U+27F8

// D_SYM_MATH_LONG_DOUBLE_RIGHT
//   constant: U+27F9, long rightwards double arrow, in UTF-8.
#define D_SYM_MATH_LONG_DOUBLE_RIGHT        "\xE2\x9F\xB9"      // U+27F9

// D_SYM_MATH_LONG_DOUBLE_LEFT_RIGHT
//   constant: U+27FA, long left right double arrow, in UTF-8.
#define D_SYM_MATH_LONG_DOUBLE_LEFT_RIGHT   "\xE2\x9F\xBA"      // U+27FA

// hooked and barbed arrows

// D_SYM_MATH_ARROW_HOOK_LEFT
//   constant: U+21A9, leftwards arrow with hook, in UTF-8.
#define D_SYM_MATH_ARROW_HOOK_LEFT          "\xE2\x86\xA9"      // U+21A9

// D_SYM_MATH_ARROW_HOOK_RIGHT
//   constant: U+21AA, rightwards arrow with hook, in UTF-8.
#define D_SYM_MATH_ARROW_HOOK_RIGHT         "\xE2\x86\xAA"      // U+21AA

// D_SYM_MATH_ARROW_TAIL_LEFT
//   constant: U+21A2, leftwards arrow with tail, in UTF-8.
#define D_SYM_MATH_ARROW_TAIL_LEFT          "\xE2\x86\xA2"      // U+21A2

// D_SYM_MATH_ARROW_TAIL_RIGHT
//   constant: U+21A3, rightwards arrow with tail, in UTF-8.
#define D_SYM_MATH_ARROW_TAIL_RIGHT         "\xE2\x86\xA3"      // U+21A3

// D_SYM_MATH_ARROW_TWO_HEAD_LEFT
//   constant: U+219E, leftwards two headed arrow, in UTF-8.
#define D_SYM_MATH_ARROW_TWO_HEAD_LEFT      "\xE2\x86\x9E"      // U+219E

// D_SYM_MATH_ARROW_TWO_HEAD_RIGHT
//   constant: U+21A0, rightwards two headed arrow, in UTF-8.
#define D_SYM_MATH_ARROW_TWO_HEAD_RIGHT     "\xE2\x86\xA0"      // U+21A0


//==============================================================================
// 13. BRACKETS & DELIMITERS
//==============================================================================
// angle brackets

// D_SYM_MATH_LANGLE
//   constant: U+27E8, mathematical left angle bracket, in UTF-8.
#define D_SYM_MATH_LANGLE                   "\xE2\x9F\xA8"      // U+27E8

// D_SYM_MATH_RANGLE
//   constant: U+27E9, mathematical right angle bracket, in UTF-8.
#define D_SYM_MATH_RANGLE                   "\xE2\x9F\xA9"      // U+27E9

// D_SYM_MATH_DOUBLE_LANGLE
//   constant: U+27EA, mathematical left double angle bracket, in UTF-8.
#define D_SYM_MATH_DOUBLE_LANGLE            "\xE2\x9F\xAA"      // U+27EA

// D_SYM_MATH_DOUBLE_RANGLE
//   constant: U+27EB, mathematical right double angle bracket, in UTF-8.
#define D_SYM_MATH_DOUBLE_RANGLE            "\xE2\x9F\xAB"      // U+27EB

// floor and ceiling

// D_SYM_MATH_LFLOOR
//   constant: U+230A, left floor, in UTF-8.
#define D_SYM_MATH_LFLOOR                   "\xE2\x8C\x8A"      // U+230A

// D_SYM_MATH_RFLOOR
//   constant: U+230B, right floor, in UTF-8.
#define D_SYM_MATH_RFLOOR                   "\xE2\x8C\x8B"      // U+230B

// D_SYM_MATH_LCEIL
//   constant: U+2308, left ceiling, in UTF-8.
#define D_SYM_MATH_LCEIL                    "\xE2\x8C\x88"      // U+2308

// D_SYM_MATH_RCEIL
//   constant: U+2309, right ceiling, in UTF-8.
#define D_SYM_MATH_RCEIL                    "\xE2\x8C\x89"      // U+2309

// double brackets

// D_SYM_MATH_LBRACKET_DBL
//   constant: U+27E6, mathematical left white square bracket, in UTF-8.
#define D_SYM_MATH_LBRACKET_DBL             "\xE2\x9F\xA6"      // U+27E6

// D_SYM_MATH_RBRACKET_DBL
//   constant: U+27E7, mathematical right white square bracket, in UTF-8.
#define D_SYM_MATH_RBRACKET_DBL             "\xE2\x9F\xA7"      // U+27E7

// vertical bars

// D_SYM_MATH_VERT
//   constant: U+007C, vertical line.
#define D_SYM_MATH_VERT                     "\x7C"              // U+007C

// D_SYM_MATH_DOUBLE_VERT
//   constant: U+2016, double vertical line, in UTF-8.
#define D_SYM_MATH_DOUBLE_VERT              "\xE2\x80\x96"      // U+2016

// D_SYM_MATH_TRIPLE_VERT
//   constant: U+205D, tricolon, in UTF-8.
#define D_SYM_MATH_TRIPLE_VERT              "\xE2\x81\x9D"      // U+205D

// norms (aliases)

// D_SYM_MATH_NORM
//   constant: another name for D_SYM_MATH_DOUBLE_VERT.
#define D_SYM_MATH_NORM                     D_SYM_MATH_DOUBLE_VERT

// D_SYM_MATH_ABS
//   constant: another name for D_SYM_MATH_VERT.
#define D_SYM_MATH_ABS                      D_SYM_MATH_VERT


//==============================================================================
// 14. MISCELLANEOUS MATHEMATICAL
//==============================================================================
// dots

// D_SYM_MATH_CDOT
//   constant: U+22C5, dot operator, in UTF-8.
#define D_SYM_MATH_CDOT                     "\xE2\x8B\x85"      // U+22C5

// D_SYM_MATH_CDOTS
//   constant: U+22EF, midline horizontal ellipsis, in UTF-8.
#define D_SYM_MATH_CDOTS                    "\xE2\x8B\xAF"      // U+22EF

// D_SYM_MATH_VDOTS
//   constant: U+22EE, vertical ellipsis, in UTF-8.
#define D_SYM_MATH_VDOTS                    "\xE2\x8B\xAE"      // U+22EE

// D_SYM_MATH_DDOTS
//   constant: U+22F1, down right diagonal ellipsis, in UTF-8.
#define D_SYM_MATH_DDOTS                    "\xE2\x8B\xB1"      // U+22F1

// D_SYM_MATH_IDDOTS
//   constant: U+22F0, up right diagonal ellipsis, in UTF-8.
#define D_SYM_MATH_IDDOTS                   "\xE2\x8B\xB0"      // U+22F0

// D_SYM_MATH_LDOTS
//   constant: U+2026, horizontal ellipsis, in UTF-8.
#define D_SYM_MATH_LDOTS                    "\xE2\x80\xA6"      // U+2026

// D_SYM_MATH_ELLIPSIS
//   constant: another name for D_SYM_MATH_LDOTS.
#define D_SYM_MATH_ELLIPSIS                 D_SYM_MATH_LDOTS

// function notation

// D_SYM_MATH_FUNCTION
//   constant: U+0192, latin small letter f with hook, in UTF-8.
#define D_SYM_MATH_FUNCTION                 "\xC6\x92"          // U+0192

// D_SYM_MATH_SCRIPT_L
//   constant: U+2113, script small l (script l, liter), in UTF-8.
#define D_SYM_MATH_SCRIPT_L                 "\xE2\x84\x93"      // U+2113 (script l, liter)

// D_SYM_MATH_SCRIPT_E
//   constant: U+212F, script small e (Euler's e), in UTF-8.
#define D_SYM_MATH_SCRIPT_E                 "\xE2\x84\xAF"      // U+212F (Euler's e)

// D_SYM_MATH_SCRIPT_G
//   constant: U+210A, script small g, in UTF-8.
#define D_SYM_MATH_SCRIPT_G                 "\xE2\x84\x8A"      // U+210A

// D_SYM_MATH_SCRIPT_H
//   constant: U+210B, script capital h (Hamiltonian), in UTF-8.
#define D_SYM_MATH_SCRIPT_H                 "\xE2\x84\x8B"      // U+210B (Hamiltonian)

// D_SYM_MATH_SCRIPT_I
//   constant: U+2110, script capital i, in UTF-8.
#define D_SYM_MATH_SCRIPT_I                 "\xE2\x84\x90"      // U+2110

// D_SYM_MATH_SCRIPT_L_UPPER
//   constant: U+2112, script capital l (Laplace), in UTF-8.
#define D_SYM_MATH_SCRIPT_L_UPPER           "\xE2\x84\x92"      // U+2112 (Laplace)

// D_SYM_MATH_SCRIPT_R
//   constant: U+211B, script capital r, in UTF-8.
#define D_SYM_MATH_SCRIPT_R                 "\xE2\x84\x9B"      // U+211B

// D_SYM_MATH_WEIERSTRASS_P
//   constant: U+2118, script capital p, in UTF-8.
#define D_SYM_MATH_WEIERSTRASS_P            "\xE2\x84\x98"      // U+2118

// miscellaneous operators

// D_SYM_MATH_THERE4
//   constant: U+2234, therefore, in UTF-8.
#define D_SYM_MATH_THERE4                   "\xE2\x88\xB4"      // U+2234 (therefore)

// D_SYM_MATH_BECAUSE_SYM
//   constant: U+2235, because, in UTF-8.
#define D_SYM_MATH_BECAUSE_SYM              "\xE2\x88\xB5"      // U+2235

// D_SYM_MATH_RATIO
//   constant: U+2236, ratio, in UTF-8.
#define D_SYM_MATH_RATIO                    "\xE2\x88\xB6"      // U+2236

// D_SYM_MATH_PROPORTION
//   constant: U+2237, proportion, in UTF-8.
#define D_SYM_MATH_PROPORTION               "\xE2\x88\xB7"      // U+2237

// D_SYM_MATH_DOT_MINUS
//   constant: U+2238, dot minus, in UTF-8.
#define D_SYM_MATH_DOT_MINUS                "\xE2\x88\xB8"      // U+2238

// D_SYM_MATH_EXCESS
//   constant: U+2239, excess, in UTF-8.
#define D_SYM_MATH_EXCESS                   "\xE2\x88\xB9"      // U+2239

// D_SYM_MATH_GEOMETRIC_PROPORTION
//   constant: U+223A, geometric proportion, in UTF-8.
#define D_SYM_MATH_GEOMETRIC_PROPORTION     "\xE2\x88\xBA"      // U+223A

// D_SYM_MATH_HOMOTHETIC
//   constant: U+223B, homothetic, in UTF-8.
#define D_SYM_MATH_HOMOTHETIC               "\xE2\x88\xBB"      // U+223B

// miscellaneous symbols

// D_SYM_MATH_QED
//   constant: U+220E, end of proof, in UTF-8.
#define D_SYM_MATH_QED                      "\xE2\x88\x8E"      // U+220E

// D_SYM_MATH_END_OF_PROOF
//   constant: another name for D_SYM_MATH_QED.
#define D_SYM_MATH_END_OF_PROOF             D_SYM_MATH_QED

// D_SYM_MATH_ASTERISM
//   constant: U+2042, asterism, in UTF-8.
#define D_SYM_MATH_ASTERISM                 "\xE2\x81\x82"      // U+2042

// D_SYM_MATH_REFERENCE_MARK
//   constant: U+203B, reference mark, in UTF-8.
#define D_SYM_MATH_REFERENCE_MARK           "\xE2\x80\xBB"      // U+203B


#endif  // DJINTERP_C_TEXT_SYMBOL_MATH_SYMBOLS_H
