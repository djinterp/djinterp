/*******************************************************************************
* djinterp [c]                                                          dmacro.h
*
* Comprehensive macro utilities for the djinterp framework.
*   Most of them are variadic. Without variadic macros - ISO strict C++98,
* D_ENV_PP_HAS_VARIADIC_MACROS 0 - the header keeps only what is not: the
* configuration constants, the token macros (dmacro_token.h), D_ARRAY_COUNT,
* and sections 11 and 12; the rest is absent, never an error (decision 4.5).
*   The module also selects generated macro-family variants according to the
* detected preprocessor environment and user configuration.
* It provides token manipulation, variadic argument processing, iteration,
* X-macro facilities and compile-time code generation.
*
* HOW TO USE
* ----------
*   Include it and call the macros: D_VARG_COUNT(a, b, c) is 3,
* D_FOR_EACH_COMMA(D_STRINGIFY, a, b) is "a", "b", D_IF(D_BOOL(x))(yes)(no)
* chooses at preprocessing time. Section 7 holds the FOR_EACH forms.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   config/c/util/cfg_dmacro.h holds the knobs: D_CFG_DMACRO_VARG_MAX and
* D_CFG_DMACRO_OVERRIDE set the variadic limit, D_CFG_DMACRO_VARIANT_* the
* generated tables used, D_CFG_DMACRO_USE_MSVC_COMPAT the forms for MSVC's
* traditional preprocessor, and D_CFG_DMACRO_INCLUDE_* each family's table.
* D_CFG_ENV_ISO_STRICT, env's, removes every variadic family.
*
*
* path:      /inc/djinterp/c/dmacro.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2023.03.23
*                                                            revised: 2026.12.07
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
0.  CONFIGURATION SYSTEM (0.1 to 0.6 in config/c/util/cfg_dmacro.h)
    --------------------
    7.  Variant file includes
         1.  variant 64
         2.  variant 127 (MSVC traditional preprocessor)
         3.  variant 128
         4.  variant 256
         5.  variant 512
         6.  variant 1024 (the fallback)
1.  BASIC TOKEN MANIPULATION
    ------------------------
    1.  Expansion control
         1.  D_OBSTRUCT
         2.  D_UNPACK
2.  ARRAY UTILITIES
    ---------------
    1.  Array sizing
         1.  D_ARRAY_COUNT
         2.  D_ARRAY_COUNT_SAFE
         3.  D_ARRAY_COUNT_T
    2.  Array generation
         1.  D_MAKE_ARRAY
         2.  D_MAKE_STRING_ARRAY
3.  ARGUMENT SELECTION
    ------------------
    1.  Positional accessors
         1.  D_INTERNAL_VARG_GET_N
         2.  D_VARG_GET_<FIRST-TENTH>
    2.  List operations
         1.  D_HEAD
         2.  D_REST
         3.  D_TAIL
         4.  D_VARG_LAST
    3.  Parentheses
         1.  D_INTERNAL_VARGS_REMOVE_PARENTHESES_HELPER
         2.  D_VARGS_REMOVE_PARENTHESES
4.  MACRO EXPANSION AND EVALUATION
    ------------------------------
    1.  Cascading expansion
         1.  D_INTERNAL_EVAL_<0001-1024>
         2.  D_EVAL
5.  BOOLEAN AND CONDITIONAL LOGIC
    -----------------------------
    1.  Probes
         1.  D_PROBE
         2.  D_CHECK_IMPL
         3.  D_CHECK
    2.  Parentheses detection
         1.  D_IS_PAREN_PROBE
         2.  D_IS_PAREN_WRAPPER
         3.  D_IS_PAREN
    3.  Meta wrapper
         1.  D_META
    4.  Conditional expansion
         1.  D_IF
         2.  D_IF_<1, 0, 1_ELSE, 0_ELSE>
    5.  Immediate if
         1.  D_IIF
         2.  D_IIF_<0-1>
    6.  Negation
         1.  D_NOT
         2.  D_NOT_0
         3.  D_COMPL
         4.  D_COMPL_<0-1>
    7.  Normalization
         1.  D_BOOL
    8.  Logical operations
         1.  D_AND
         2.  D_AND_<00-11>
         3.  D_OR
         4.  D_OR_<00-11>
6.  CORE ITERATION INFRASTRUCTURE
    -----------------------------
    1.  Increment
         1.  D_INC
    2.  Map termination
         1.  D_INTERNAL_MAP_END
         2.  D_INTERNAL_MAP_OUT
         3.  D_INTERNAL_MAP_GET_END
         4.  D_INTERNAL_MAP_NEXT0
         5.  D_INTERNAL_MAP_NEXT1
         6.  D_INTERNAL_MAP_NEXT
    3.  Data mapping
         1.  D_INTERNAL_MAP_DATA0
         2.  D_INTERNAL_MAP_DATA1
    4.  Indexed mapping
         1.  D_INTERNAL_MAP_IDX0
         2.  D_INTERNAL_MAP_IDX1
7.  FOR_EACH UNIFIED INTERFACE
    --------------------------
    1.  Single-element iteration
         1.  D_FOR_EACH
         2.  D_FOR_EACH_SPACE
         3.  D_FOR_EACH_SEP
         4.  D_FOR_EACH_COMMA
         5.  D_FOR_EACH_SEMICOLON
    2.  Pair iteration (2-tuples)
         1.  D_INTERNAL_PAIR_COUNT
         2.  D_FOR_EACH_PAIR
         3.  D_FOR_EACH_PAIR_COMMA
         4.  D_FOR_EACH_PAIR_SEMICOLON
         5.  D_FOR_EACH_PAIR_SPACE
         6.  D_FOR_EACH_PAIR_SEP
    3.  Triple iteration (3-tuples)
         1.  D_INTERNAL_TRIPLE_COUNT
         2.  D_FOR_EACH_TRIPLE
         3.  D_FOR_EACH_TRIPLE_COMMA
         4.  D_FOR_EACH_TRIPLE_SEP
    4.  4-tuple iteration
         1.  D_INTERNAL_4TUPLE_COUNT
         2.  D_FOR_EACH_4TUPLE
         3.  D_FOR_EACH_4TUPLE_COMMA
         4.  D_FOR_EACH_4TUPLE_SEP
    5.  With a data parameter
         1.  D_FOR_EACH_DATA
    6.  Indexed iteration
         1.  D_FOR_EACH_INDEXED
    7.  Generic n-tuple dispatch
         1.  D_FOR_EACH_NTUPLE
         2.  D_FOR_EACH_NTUPLE_COMMA
         3.  D_FOR_EACH_NTUPLE_SEP
         4.  D_FOR_EACH_1TUPLE
         5.  D_FOR_EACH_1TUPLE_COMMA
         6.  D_FOR_EACH_1TUPLE_SEP
         7.  D_FOR_EACH_2TUPLE
         8.  D_FOR_EACH_2TUPLE_COMMA
         9.  D_FOR_EACH_2TUPLE_SEP
         10. D_FOR_EACH_3TUPLE
         11. D_FOR_EACH_3TUPLE_COMMA
         12. D_FOR_EACH_3TUPLE_SEP
8.  MEMBER ACCESS ITERATION
    -----------------------
    1.  Member operators
         1.  D_INTERNAL_MEMBER_PTR_OP
         2.  D_INTERNAL_MEMBER_DOT_OP
    2.  Pointer member access (->)
         1.  D_FOR_EACH_MEMBER_PTR
         2.  D_INTERNAL_MEMBER_PTR_OP_EXPAND
    3.  Direct member access (.)
         1.  D_FOR_EACH_MEMBER_DOT
         2.  D_INTERNAL_MEMBER_DOT_OP_EXPAND
9.  ADVANCED ITERATION PATTERNS
    ---------------------------
    1.  Adjacent pairs
         1.  D_INTERNAL_MAP_ADJ<0-1>
         2.  D_FOR_EACH_ADJACENT_PAIR
10. POINTER ARRAY INITIALIZATION
    ----------------------------
    1.  Data-comma iteration
         1.  D_INTERNAL_MAP_DATA_COMMA<0-1>
         2.  D_FOR_EACH_DATA_COMMA
    2.  Struct array helpers
         1.  D_INTERNAL_PTR_ELEM
         2.  D_INTERNAL_TUPLE_TO_BRACES
         3.  D_STRUCT_ARRAY_INIT
11. UTILITY OPERATORS
    -----------------
    1.  Debug and test operators
         1.  D_PRINT_OP
         2.  D_PRINT_VAL_OP
         3.  D_DECLARE_VAR_OP
         4.  D_DECLARE_TYPED_OP
         5.  D_ASSIGN_OP
         6.  D_INIT_ZERO_OP
12. COMPILE-TIME ASSERTIONS
    -----------------------
    1.  Size checks
         1.  D_ASSERT_SAME_SIZE
*/


#ifndef DJINTERP_C_DMACRO_H
#define DJINTERP_C_DMACRO_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../env/env.h"  // D_ENV_PP_HAS_VARIADIC_MACROS, D_ENV_PP_VARIADIC_*

// the variadic-macro warning
//   Under C++98, or C90, with -Wpedantic, GCC and Clang warn once for each
// variadic macro this family defines: 453 warnings from one include. The
// families stay wherever the preprocessor has variadic macros (D_CFG_ENV_
// ISO_STRICT removes them), so the warning is silenced on this family's own
// definitions only, by env's pair (env_compiler.h, 2.1.2 and 2.1.3): begun
// here and ended at the end of this header, so a user's own variadic macros
// still warn. Each generated table that defines a variadic macro carries the
// pair too, so it is quiet when included on its own.
D_ENV_PP_VARIADIC_QUIET_BEGIN

#include "./dmacro_token.h"  // D_CONCAT, D_STRINGIFY, D_EMPTY, ...


//==============================================================================
// 0.  CONFIGURATION SYSTEM
//==============================================================================
//   The settings - the variadic limits, the variant, the family toggles -
// and their resolution live in config/c/util/cfg_dmacro.h, the one home the
// config README gives them. Sections 0.1 to 0.6 are there; 0.7 is below.
#include "../config/c/util/cfg_dmacro.h"  // D_DMACRO_VARG_MAX,
                                          // D_DMACRO_VARIANT,
                                          // D_CFG_DMACRO_INCLUDE_*


// 0.7    Variant file includes
//------------------------------------------------------------------------------
//   Each .h contains exactly one macro family (FOO_0 .. FOO_N).
// Core utilities are always pulled in; everything else honours
// the section 0.6 toggles.
//
// FILE NAMING (generated by C-Macro-Generator.ps1 --generate-all-modules):
//   for_each{N}.h               for_each_mvc.h
//   for_each_separator{N}.h      for_each_separator_mvc.h
//   for_each_pair{N}.h           for_each_pair_mvc.h
//   for_each_comma{N}.h          for_each_comma_mvc.h
//   for_each_{K}_tuple_sep{N}.h  for_each_{K}_tuple_sep_mvc.h
//   for_each_{K}_tuple_comma{N}.h for_each_{K}_tuple_comma_mvc.h

// 0.7.1
// variant 64
// the generated families are variadic, so absent without variadic macros
// (ISO strict C++98), with every section from 2 to 10
#if D_ENV_PP_HAS_VARIADIC_MACROS

#if (D_DMACRO_VARIANT == 64)
    #include "./util/macro/varg_has_args64.h"  // D_HAS_ARGS
    #include "./util/macro/varg_get_arg64.h"  // D_VARG_GET_ARG_n
    #include "./util/macro/inc64.h"  // D_INC
    #if (D_CFG_DMACRO_INCLUDE_FOR_EACH == 1)
        #include "./util/macro/for_each64.h"  // 1-tuples, sep
    #endif
    #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_SEPARATOR == 1)
        #include "./util/macro/for_each_separator64.h"  // D_FOR_EACH_SEP
    #endif
    #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_PAIR == 1)
        #include "./util/macro/for_each_pair64.h"  // 2-tuples, sep
    #endif
    #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_PAIR_SEPARATOR == 1)
        #include "./util/macro/for_each_pair_separator64.h"  // pairs, sep
    #endif
    #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_TRIPLE == 1)
        #include "./util/macro/for_each_triple64.h"  // triples
    #endif
    #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_TRIPLE_SEPARATOR == 1)
        #include "./util/macro/for_each_triple_separator64.h"  // triples, sep
    #endif
    #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_DATA_SEPARATOR == 1)
        #include "./util/macro/for_each_data_separator64.h"  // data, sep
    #endif
    #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
        #include "./util/macro/for_each_comma64.h"  // D_FOR_EACH_COMMA
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_1 == 1)
        #include "./util/macro/for_each_1_tuple_sep64.h"  // 1-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_1_tuple_comma64.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_2 == 1)
        #include "./util/macro/for_each_2_tuple_sep64.h"  // 2-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_2_tuple_comma64.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_3 == 1)
        #include "./util/macro/for_each_3_tuple_sep64.h"  // 3-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_3_tuple_comma64.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_4 == 1)
        #include "./util/macro/for_each_4_tuple_sep64.h"  // 4-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_4_tuple_comma64.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_5 == 1)
        #include "./util/macro/for_each_5_tuple_sep64.h"  // 5-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_5_tuple_comma64.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_6 == 1)
        #include "./util/macro/for_each_6_tuple_sep64.h"  // 6-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_6_tuple_comma64.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_7 == 1)
        #include "./util/macro/for_each_7_tuple_sep64.h"  // 7-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_7_tuple_comma64.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_8 == 1)
        #include "./util/macro/for_each_8_tuple_sep64.h"  // 8-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_8_tuple_comma64.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_9 == 1)
        #include "./util/macro/for_each_9_tuple_sep64.h"  // 9-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_9_tuple_comma64.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_10 == 1)
        #include "./util/macro/for_each_10_tuple_sep64.h"  // 10-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_10_tuple_comma64.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_11 == 1)
        #include "./util/macro/for_each_11_tuple_sep64.h"  // 11-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_11_tuple_comma64.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_12 == 1)
        #include "./util/macro/for_each_12_tuple_sep64.h"  // 12-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_12_tuple_comma64.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_13 == 1)
        #include "./util/macro/for_each_13_tuple_sep64.h"  // 13-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_13_tuple_comma64.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_14 == 1)
        #include "./util/macro/for_each_14_tuple_sep64.h"  // 14-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_14_tuple_comma64.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_15 == 1)
        #include "./util/macro/for_each_15_tuple_sep64.h"  // 15-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_15_tuple_comma64.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_16 == 1)
        #include "./util/macro/for_each_16_tuple_sep64.h"  // 16-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_16_tuple_comma64.h"  // commas
        #endif
    #endif

// 0.7.2
// variant 127 (MSVC traditional preprocessor)
#elif (D_DMACRO_VARIANT == 127)
    #include "./util/macro/varg_has_args_mvc.h"  // D_HAS_ARGS
    #include "./util/macro/varg_get_arg_mvc.h"  // D_VARG_GET_ARG_n
    #include "./util/macro/inc_mvc.h"  // D_INC
    #if (D_CFG_DMACRO_INCLUDE_FOR_EACH == 1)
        #include "./util/macro/for_each_mvc.h"  // 1-tuples, sep
    #endif
    #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_SEPARATOR == 1)
        #include "./util/macro/for_each_separator_mvc.h"  // D_FOR_EACH_SEP
    #endif
    #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_PAIR == 1)
        #include "./util/macro/for_each_pair_mvc.h"  // 2-tuples, sep
    #endif
    #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_PAIR_SEPARATOR == 1)
        #include "./util/macro/for_each_pair_separator_mvc.h"  // pairs, sep
    #endif
    #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_TRIPLE == 1)
        #include "./util/macro/for_each_triple_mvc.h"  // triples
    #endif
    #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_TRIPLE_SEPARATOR == 1)
        #include "./util/macro/for_each_triple_separator_mvc.h"  // triples, sep
    #endif
    #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_DATA_SEPARATOR == 1)
        #include "./util/macro/for_each_data_separator_mvc.h"  // data, sep
    #endif
    #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
        #include "./util/macro/for_each_comma_mvc.h"  // D_FOR_EACH_COMMA
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_1 == 1)
        #include "./util/macro/for_each_1_tuple_sep_mvc.h"  // 1-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_1_tuple_comma_mvc.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_2 == 1)
        #include "./util/macro/for_each_2_tuple_sep_mvc.h"  // 2-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_2_tuple_comma_mvc.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_3 == 1)
        #include "./util/macro/for_each_3_tuple_sep_mvc.h"  // 3-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_3_tuple_comma_mvc.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_4 == 1)
        #include "./util/macro/for_each_4_tuple_sep_mvc.h"  // 4-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_4_tuple_comma_mvc.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_5 == 1)
        #include "./util/macro/for_each_5_tuple_sep_mvc.h"  // 5-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_5_tuple_comma_mvc.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_6 == 1)
        #include "./util/macro/for_each_6_tuple_sep_mvc.h"  // 6-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_6_tuple_comma_mvc.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_7 == 1)
        #include "./util/macro/for_each_7_tuple_sep_mvc.h"  // 7-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_7_tuple_comma_mvc.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_8 == 1)
        #include "./util/macro/for_each_8_tuple_sep_mvc.h"  // 8-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_8_tuple_comma_mvc.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_9 == 1)
        #include "./util/macro/for_each_9_tuple_sep_mvc.h"  // 9-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_9_tuple_comma_mvc.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_10 == 1)
        #include "./util/macro/for_each_10_tuple_sep_mvc.h"  // 10-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_10_tuple_comma_mvc.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_11 == 1)
        #include "./util/macro/for_each_11_tuple_sep_mvc.h"  // 11-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_11_tuple_comma_mvc.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_12 == 1)
        #include "./util/macro/for_each_12_tuple_sep_mvc.h"  // 12-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_12_tuple_comma_mvc.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_13 == 1)
        #include "./util/macro/for_each_13_tuple_sep_mvc.h"  // 13-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_13_tuple_comma_mvc.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_14 == 1)
        #include "./util/macro/for_each_14_tuple_sep_mvc.h"  // 14-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_14_tuple_comma_mvc.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_15 == 1)
        #include "./util/macro/for_each_15_tuple_sep_mvc.h"  // 15-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_15_tuple_comma_mvc.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_16 == 1)
        #include "./util/macro/for_each_16_tuple_sep_mvc.h"  // 16-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_16_tuple_comma_mvc.h"  // commas
        #endif
    #endif

// 0.7.3
// variant 128
#elif (D_DMACRO_VARIANT == 128)
    #include "./util/macro/varg_count128.h"  // D_VARG_COUNT
    #include "./util/macro/varg_has_args128.h"  // D_HAS_ARGS
    #include "./util/macro/varg_get_arg128.h"  // D_VARG_GET_ARG_n
    #include "./util/macro/inc128.h"  // D_INC
    #if (D_CFG_DMACRO_INCLUDE_FOR_EACH == 1)
        #include "./util/macro/for_each128.h"  // 1-tuples, sep
    #endif
    #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_SEPARATOR == 1)
        #include "./util/macro/for_each_separator128.h"  // D_FOR_EACH_SEP
    #endif
    #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_PAIR == 1)
        #include "./util/macro/for_each_pair128.h"  // 2-tuples, sep
    #endif
    #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_PAIR_SEPARATOR == 1)
        #include "./util/macro/for_each_pair_separator128.h"  // pairs, sep
    #endif
    #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_TRIPLE == 1)
        #include "./util/macro/for_each_triple128.h"  // triples
    #endif
    #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_TRIPLE_SEPARATOR == 1)
        #include "./util/macro/for_each_triple_separator128.h"  // triples, sep
    #endif
    #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_DATA_SEPARATOR == 1)
        #include "./util/macro/for_each_data_separator128.h"  // data, sep
    #endif
    #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
        #include "./util/macro/for_each_comma128.h"  // D_FOR_EACH_COMMA
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_1 == 1)
        #include "./util/macro/for_each_1_tuple_sep128.h"  // 1-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_1_tuple_comma128.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_2 == 1)
        #include "./util/macro/for_each_2_tuple_sep128.h"  // 2-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_2_tuple_comma128.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_3 == 1)
        #include "./util/macro/for_each_3_tuple_sep128.h"  // 3-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_3_tuple_comma128.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_4 == 1)
        #include "./util/macro/for_each_4_tuple_sep128.h"  // 4-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_4_tuple_comma128.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_5 == 1)
        #include "./util/macro/for_each_5_tuple_sep128.h"  // 5-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_5_tuple_comma128.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_6 == 1)
        #include "./util/macro/for_each_6_tuple_sep128.h"  // 6-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_6_tuple_comma128.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_7 == 1)
        #include "./util/macro/for_each_7_tuple_sep128.h"  // 7-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_7_tuple_comma128.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_8 == 1)
        #include "./util/macro/for_each_8_tuple_sep128.h"  // 8-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_8_tuple_comma128.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_9 == 1)
        #include "./util/macro/for_each_9_tuple_sep128.h"  // 9-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_9_tuple_comma128.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_10 == 1)
        #include "./util/macro/for_each_10_tuple_sep128.h"  // 10-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_10_tuple_comma128.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_11 == 1)
        #include "./util/macro/for_each_11_tuple_sep128.h"  // 11-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_11_tuple_comma128.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_12 == 1)
        #include "./util/macro/for_each_12_tuple_sep128.h"  // 12-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_12_tuple_comma128.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_13 == 1)
        #include "./util/macro/for_each_13_tuple_sep128.h"  // 13-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_13_tuple_comma128.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_14 == 1)
        #include "./util/macro/for_each_14_tuple_sep128.h"  // 14-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_14_tuple_comma128.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_15 == 1)
        #include "./util/macro/for_each_15_tuple_sep128.h"  // 15-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_15_tuple_comma128.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_16 == 1)
        #include "./util/macro/for_each_16_tuple_sep128.h"  // 16-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_16_tuple_comma128.h"  // commas
        #endif
    #endif

// 0.7.4
// variant 256
#elif (D_DMACRO_VARIANT == 256)
    #include "./util/macro/varg_has_args256.h"  // D_HAS_ARGS
    #include "./util/macro/varg_get_arg256.h"  // D_VARG_GET_ARG_n
    #include "./util/macro/inc256.h"  // D_INC
    #if (D_CFG_DMACRO_INCLUDE_FOR_EACH == 1)
        #include "./util/macro/for_each256.h"  // 1-tuples, sep
    #endif
    #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_SEPARATOR == 1)
        #include "./util/macro/for_each_separator256.h"  // D_FOR_EACH_SEP
    #endif
    #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_PAIR == 1)
        #include "./util/macro/for_each_pair256.h"  // 2-tuples, sep
    #endif
    #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_PAIR_SEPARATOR == 1)
        #include "./util/macro/for_each_pair_separator256.h"  // pairs, sep
    #endif
    #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_TRIPLE == 1)
        #include "./util/macro/for_each_triple256.h"  // triples
    #endif
    #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_TRIPLE_SEPARATOR == 1)
        #include "./util/macro/for_each_triple_separator256.h"  // triples, sep
    #endif
    #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_DATA_SEPARATOR == 1)
        #include "./util/macro/for_each_data_separator256.h"  // data, sep
    #endif
    #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
        #include "./util/macro/for_each_comma256.h"  // D_FOR_EACH_COMMA
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_1 == 1)
        #include "./util/macro/for_each_1_tuple_sep256.h"  // 1-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_1_tuple_comma256.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_2 == 1)
        #include "./util/macro/for_each_2_tuple_sep256.h"  // 2-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_2_tuple_comma256.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_3 == 1)
        #include "./util/macro/for_each_3_tuple_sep256.h"  // 3-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_3_tuple_comma256.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_4 == 1)
        #include "./util/macro/for_each_4_tuple_sep256.h"  // 4-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_4_tuple_comma256.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_5 == 1)
        #include "./util/macro/for_each_5_tuple_sep256.h"  // 5-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_5_tuple_comma256.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_6 == 1)
        #include "./util/macro/for_each_6_tuple_sep256.h"  // 6-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_6_tuple_comma256.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_7 == 1)
        #include "./util/macro/for_each_7_tuple_sep256.h"  // 7-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_7_tuple_comma256.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_8 == 1)
        #include "./util/macro/for_each_8_tuple_sep256.h"  // 8-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_8_tuple_comma256.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_9 == 1)
        #include "./util/macro/for_each_9_tuple_sep256.h"  // 9-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_9_tuple_comma256.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_10 == 1)
        #include "./util/macro/for_each_10_tuple_sep256.h"  // 10-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_10_tuple_comma256.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_11 == 1)
        #include "./util/macro/for_each_11_tuple_sep256.h"  // 11-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_11_tuple_comma256.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_12 == 1)
        #include "./util/macro/for_each_12_tuple_sep256.h"  // 12-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_12_tuple_comma256.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_13 == 1)
        #include "./util/macro/for_each_13_tuple_sep256.h"  // 13-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_13_tuple_comma256.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_14 == 1)
        #include "./util/macro/for_each_14_tuple_sep256.h"  // 14-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_14_tuple_comma256.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_15 == 1)
        #include "./util/macro/for_each_15_tuple_sep256.h"  // 15-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_15_tuple_comma256.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_16 == 1)
        #include "./util/macro/for_each_16_tuple_sep256.h"  // 16-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_16_tuple_comma256.h"  // commas
        #endif
    #endif

// 0.7.5
// variant 512
#elif (D_DMACRO_VARIANT == 512)
    #include "./util/macro/varg_has_args512.h"  // D_HAS_ARGS
    #include "./util/macro/varg_get_arg512.h"  // D_VARG_GET_ARG_n
    #include "./util/macro/inc512.h"  // D_INC
    #if (D_CFG_DMACRO_INCLUDE_FOR_EACH == 1)
        #include "./util/macro/for_each512.h"  // 1-tuples, sep
    #endif
    #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_SEPARATOR == 1)
        #include "./util/macro/for_each_separator512.h"  // D_FOR_EACH_SEP
    #endif
    #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_PAIR == 1)
        #include "./util/macro/for_each_pair512.h"  // 2-tuples, sep
    #endif
    #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_PAIR_SEPARATOR == 1)
        #include "./util/macro/for_each_pair_separator512.h"  // pairs, sep
    #endif
    #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_TRIPLE == 1)
        #include "./util/macro/for_each_triple512.h"  // triples
    #endif
    #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_TRIPLE_SEPARATOR == 1)
        #include "./util/macro/for_each_triple_separator512.h"  // triples, sep
    #endif
    #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_DATA_SEPARATOR == 1)
        #include "./util/macro/for_each_data_separator512.h"  // data, sep
    #endif
    #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
        #include "./util/macro/for_each_comma512.h"  // D_FOR_EACH_COMMA
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_1 == 1)
        #include "./util/macro/for_each_1_tuple_sep512.h"  // 1-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_1_tuple_comma512.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_2 == 1)
        #include "./util/macro/for_each_2_tuple_sep512.h"  // 2-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_2_tuple_comma512.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_3 == 1)
        #include "./util/macro/for_each_3_tuple_sep512.h"  // 3-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_3_tuple_comma512.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_4 == 1)
        #include "./util/macro/for_each_4_tuple_sep512.h"  // 4-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_4_tuple_comma512.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_5 == 1)
        #include "./util/macro/for_each_5_tuple_sep512.h"  // 5-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_5_tuple_comma512.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_6 == 1)
        #include "./util/macro/for_each_6_tuple_sep512.h"  // 6-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_6_tuple_comma512.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_7 == 1)
        #include "./util/macro/for_each_7_tuple_sep512.h"  // 7-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_7_tuple_comma512.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_8 == 1)
        #include "./util/macro/for_each_8_tuple_sep512.h"  // 8-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_8_tuple_comma512.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_9 == 1)
        #include "./util/macro/for_each_9_tuple_sep512.h"  // 9-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_9_tuple_comma512.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_10 == 1)
        #include "./util/macro/for_each_10_tuple_sep512.h"  // 10-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_10_tuple_comma512.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_11 == 1)
        #include "./util/macro/for_each_11_tuple_sep512.h"  // 11-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_11_tuple_comma512.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_12 == 1)
        #include "./util/macro/for_each_12_tuple_sep512.h"  // 12-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_12_tuple_comma512.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_13 == 1)
        #include "./util/macro/for_each_13_tuple_sep512.h"  // 13-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_13_tuple_comma512.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_14 == 1)
        #include "./util/macro/for_each_14_tuple_sep512.h"  // 14-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_14_tuple_comma512.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_15 == 1)
        #include "./util/macro/for_each_15_tuple_sep512.h"  // 15-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_15_tuple_comma512.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_16 == 1)
        #include "./util/macro/for_each_16_tuple_sep512.h"  // 16-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_16_tuple_comma512.h"  // commas
        #endif
    #endif

// 0.7.6
// variant 1024 (the fallback)
#else  // 1024
    #include "./util/macro/varg_has_args1024.h"  // D_HAS_ARGS
    #include "./util/macro/varg_get_arg1024.h"  // D_VARG_GET_ARG_n
    #include "./util/macro/inc1024.h"  // D_INC
    #if (D_CFG_DMACRO_INCLUDE_FOR_EACH == 1)
        #include "./util/macro/for_each1024.h"  // 1-tuples, sep
    #endif
    #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_SEPARATOR == 1)
        #include "./util/macro/for_each_separator1024.h"  // D_FOR_EACH_SEP
    #endif
    #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_PAIR == 1)
        #include "./util/macro/for_each_pair1024.h"  // 2-tuples, sep
    #endif
    #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_PAIR_SEPARATOR == 1)
        #include "./util/macro/for_each_pair_separator1024.h"  // pairs, sep
    #endif
    #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_TRIPLE == 1)
        #include "./util/macro/for_each_triple1024.h"  // triples
    #endif
    #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_TRIPLE_SEPARATOR == 1)
        #include "./util/macro/for_each_triple_separator1024.h"  // triples, sep
    #endif
    #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_DATA_SEPARATOR == 1)
        #include "./util/macro/for_each_data_separator1024.h"  // data, sep
    #endif
    #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
        #include "./util/macro/for_each_comma1024.h"  // D_FOR_EACH_COMMA
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_1 == 1)
        #include "./util/macro/for_each_1_tuple_sep1024.h"  // 1-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_1_tuple_comma1024.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_2 == 1)
        #include "./util/macro/for_each_2_tuple_sep1024.h"  // 2-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_2_tuple_comma1024.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_3 == 1)
        #include "./util/macro/for_each_3_tuple_sep1024.h"  // 3-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_3_tuple_comma1024.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_4 == 1)
        #include "./util/macro/for_each_4_tuple_sep1024.h"  // 4-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_4_tuple_comma1024.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_5 == 1)
        #include "./util/macro/for_each_5_tuple_sep1024.h"  // 5-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_5_tuple_comma1024.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_6 == 1)
        #include "./util/macro/for_each_6_tuple_sep1024.h"  // 6-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_6_tuple_comma1024.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_7 == 1)
        #include "./util/macro/for_each_7_tuple_sep1024.h"  // 7-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_7_tuple_comma1024.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_8 == 1)
        #include "./util/macro/for_each_8_tuple_sep1024.h"  // 8-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_8_tuple_comma1024.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_9 == 1)
        #include "./util/macro/for_each_9_tuple_sep1024.h"  // 9-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_9_tuple_comma1024.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_10 == 1)
        #include "./util/macro/for_each_10_tuple_sep1024.h"  // 10-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_10_tuple_comma1024.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_11 == 1)
        #include "./util/macro/for_each_11_tuple_sep1024.h"  // 11-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_11_tuple_comma1024.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_12 == 1)
        #include "./util/macro/for_each_12_tuple_sep1024.h"  // 12-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_12_tuple_comma1024.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_13 == 1)
        #include "./util/macro/for_each_13_tuple_sep1024.h"  // 13-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_13_tuple_comma1024.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_14 == 1)
        #include "./util/macro/for_each_14_tuple_sep1024.h"  // 14-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_14_tuple_comma1024.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_15 == 1)
        #include "./util/macro/for_each_15_tuple_sep1024.h"  // 15-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_15_tuple_comma1024.h"  // commas
        #endif
    #endif
    #if (D_CFG_DMACRO_INCLUDE_TUPLE_16 == 1)
        #include "./util/macro/for_each_16_tuple_sep1024.h"  // 16-tuples, sep
        #if (D_CFG_DMACRO_INCLUDE_FOR_EACH_COMMA == 1)
            #include "./util/macro/for_each_16_tuple_comma1024.h"  // commas
        #endif
    #endif
#endif

#endif  // D_ENV_PP_HAS_VARIADIC_MACROS


//==============================================================================
// 1.  BASIC TOKEN MANIPULATION
//==============================================================================
//   D_INTERNAL_CONCAT_HELPER, D_CONCAT, D_STRINGIFY, D_TOSTR, D_EXPAND,
// D_EMPTY, D_DEFER and the separators D_SEPARATOR_COMMA, _SEMICOLON and
// _SPACE are in dmacro_token.h, included above, as none of them is
// variadic.


#if D_ENV_PP_HAS_VARIADIC_MACROS

// 1.1    Expansion control
//------------------------------------------------------------------------------
// 1.1.1
// D_OBSTRUCT
//   macro: defers macro expansion by two passes.
#define D_OBSTRUCT(...)                                                       \
    __VA_ARGS__ D_DEFER(D_EMPTY)()

// 1.1.2
// D_UNPACK
//   macro: removes the parentheses around its arguments.
#define D_UNPACK(...)                                                         \
    __VA_ARGS__

#endif  // D_ENV_PP_HAS_VARIADIC_MACROS


//==============================================================================
// 2.  ARRAY UTILITIES
//==============================================================================


// 2.1    Array sizing
//------------------------------------------------------------------------------
// 2.1.1
// D_ARRAY_COUNT
//   macro: the number of elements in a statically allocated array.
#define D_ARRAY_COUNT(arr)  \
    ( (sizeof(arr)) / (sizeof((arr)[0])) )

// everything from here to the end of section 10 is variadic, or built on
// what is: absent without variadic macros (ISO strict C++98)
#if D_ENV_PP_HAS_VARIADIC_MACROS

// 2.1.2
// D_ARRAY_COUNT_SAFE
//   macro: the number of variadic elements of a type; 0 when there are
// none.
#define D_ARRAY_COUNT_SAFE(type, ...)                           \
    ( D_VARG_COUNT(__VA_ARGS__) == 0 ?                          \
        0 :                                                     \
        (sizeof((type[]){ __VA_ARGS__ }) / sizeof(type)) )

// 2.1.3
// D_ARRAY_COUNT_T
//   macro: the number of variadic elements of a type, from the size of the
// array they make.
#define D_ARRAY_COUNT_T(type, ...)  \
    ( (sizeof((type[]){ __VA_ARGS__ }) / sizeof(type)) )

// 2.2    Array generation
//------------------------------------------------------------------------------
// 2.2.1
// D_MAKE_ARRAY
//   macro: declares an array initialized with the arguments:
// D_MAKE_ARRAY(int, nums, 1, 2, 3) is int nums[] = { 1, 2, 3 }. It expands
// directly, for MSVC's traditional preprocessor.
#define D_MAKE_ARRAY(type, name, ...)                                         \
    type name[] = { __VA_ARGS__ }

// 2.2.2
// D_MAKE_STRING_ARRAY
//   macro: declares an array of the identifiers' names as strings:
// D_MAKE_STRING_ARRAY(names, foo, bar) is
// const char* names[] = { "foo", "bar" }. It goes through D_FOR_EACH_COMMA
// and D_STRINGIFY, for MSVC's traditional preprocessor.
#define D_MAKE_STRING_ARRAY(name, ...)                                        \
    const char* name[] = { D_FOR_EACH_COMMA(D_STRINGIFY, __VA_ARGS__) }


//==============================================================================
// 3.  ARGUMENT SELECTION
//==============================================================================


// 3.1    Positional accessors
//------------------------------------------------------------------------------
// 3.1.1
// D_INTERNAL_VARG_GET_N
//   macro (internal): the argument at position _n, a number token.
#define D_INTERNAL_VARG_GET_N(_n, ...) \
    D_CONCAT(D_VARG_GET_ARG_, _n)(__VA_ARGS__, ~)

// 3.1.2
// D_VARG_GET_<FIRST-TENTH>
//   macro: the first to the tenth argument, by name.
//   Each passes a trailing ~ the selection never reads: D_VARG_GET_ARG_N
// takes N named parameters and then ..., which ISO C before C23 requires to
// receive an argument, so a call with exactly N arguments was an error under
// -pedantic-errors (D_VARG_GET_FIFTH(1, 2, 3, 4, 5)).
// D_VARG_GET_FIRST
//   macro: the first argument.
#define D_VARG_GET_FIRST(...)   D_VARG_GET_ARG_1(__VA_ARGS__, ~)

// D_VARG_GET_SECOND
//   macro: the second argument.
#define D_VARG_GET_SECOND(...)  D_VARG_GET_ARG_2(__VA_ARGS__, ~)

// D_VARG_GET_THIRD
//   macro: the third argument.
#define D_VARG_GET_THIRD(...)   D_VARG_GET_ARG_3(__VA_ARGS__, ~)

// D_VARG_GET_FOURTH
//   macro: the fourth argument.
#define D_VARG_GET_FOURTH(...)  D_VARG_GET_ARG_4(__VA_ARGS__, ~)

// D_VARG_GET_FIFTH
//   macro: the fifth argument.
#define D_VARG_GET_FIFTH(...)   D_VARG_GET_ARG_5(__VA_ARGS__, ~)

// D_VARG_GET_SIXTH
//   macro: the sixth argument.
#define D_VARG_GET_SIXTH(...)   D_VARG_GET_ARG_6(__VA_ARGS__, ~)

// D_VARG_GET_SEVENTH
//   macro: the seventh argument.
#define D_VARG_GET_SEVENTH(...) D_VARG_GET_ARG_7(__VA_ARGS__, ~)

// D_VARG_GET_EIGHTH
//   macro: the eighth argument.
#define D_VARG_GET_EIGHTH(...)  D_VARG_GET_ARG_8(__VA_ARGS__, ~)

// D_VARG_GET_NINTH
//   macro: the ninth argument.
#define D_VARG_GET_NINTH(...)   D_VARG_GET_ARG_9(__VA_ARGS__, ~)

// D_VARG_GET_TENTH
//   macro: the tenth argument.
#define D_VARG_GET_TENTH(...)   D_VARG_GET_ARG_10(__VA_ARGS__, ~)

// 3.2    List operations
//------------------------------------------------------------------------------
// 3.2.1
// D_HEAD
//   macro: the first argument, as D_VARG_GET_FIRST.
#define D_HEAD(...) D_VARG_GET_FIRST(__VA_ARGS__)

// 3.2.2
// D_REST
//   macro: every argument but the first.
#define D_REST(first, ...) __VA_ARGS__

// 3.2.3
// D_TAIL
//   macro: every argument but the first, as D_REST.
#define D_TAIL(first, ...) __VA_ARGS__

// 3.2.4
// D_VARG_LAST
//   macro: the last argument.
#define D_VARG_LAST(...) \
    D_INTERNAL_VARG_GET_N(D_VARG_COUNT(__VA_ARGS__), __VA_ARGS__)

// 3.3    Parentheses
//------------------------------------------------------------------------------
// 3.3.1
// D_INTERNAL_VARGS_REMOVE_PARENTHESES_HELPER
//   macro (internal): its arguments, as they are; D_VARGS_REMOVE_PARENTHESES
// puts it before a parenthesized list, so the list becomes its call.
#define D_INTERNAL_VARGS_REMOVE_PARENTHESES_HELPER(...) __VA_ARGS__

// 3.3.2
// D_VARGS_REMOVE_PARENTHESES
//   macro: a parenthesized argument list without its parentheses.
#define D_VARGS_REMOVE_PARENTHESES(arg)  \
    D_INTERNAL_VARGS_REMOVE_PARENTHESES_HELPER arg


//==============================================================================
// 4.  MACRO EXPANSION AND EVALUATION
//==============================================================================


// 4.1    Cascading expansion
//------------------------------------------------------------------------------
// 4.1.1
// D_INTERNAL_EVAL_<0001-1024>
//   macro (internal): cascading expansion helpers, each twice the one
// before.
// D_INTERNAL_EVAL_0001
//   macro (internal): its arguments, given one more scan; the cascade's base.
#define D_INTERNAL_EVAL_0001(...)  __VA_ARGS__

// D_INTERNAL_EVAL_0002
//   macro (internal): D_INTERNAL_EVAL_0001 applied twice, so twice its scans.
#define D_INTERNAL_EVAL_0002(...)                                              \
    D_INTERNAL_EVAL_0001(D_INTERNAL_EVAL_0001(__VA_ARGS__))

// D_INTERNAL_EVAL_0004
//   macro (internal): D_INTERNAL_EVAL_0002 applied twice, so twice its scans.
#define D_INTERNAL_EVAL_0004(...)                                              \
    D_INTERNAL_EVAL_0002(D_INTERNAL_EVAL_0002(__VA_ARGS__))

// D_INTERNAL_EVAL_0008
//   macro (internal): D_INTERNAL_EVAL_0004 applied twice, so twice its scans.
#define D_INTERNAL_EVAL_0008(...)                                              \
    D_INTERNAL_EVAL_0004(D_INTERNAL_EVAL_0004(__VA_ARGS__))

// D_INTERNAL_EVAL_0016
//   macro (internal): D_INTERNAL_EVAL_0008 applied twice, so twice its scans.
#define D_INTERNAL_EVAL_0016(...)                                              \
    D_INTERNAL_EVAL_0008(D_INTERNAL_EVAL_0008(__VA_ARGS__))

// D_INTERNAL_EVAL_0032
//   macro (internal): D_INTERNAL_EVAL_0016 applied twice, so twice its scans.
#define D_INTERNAL_EVAL_0032(...)                                              \
    D_INTERNAL_EVAL_0016(D_INTERNAL_EVAL_0016(__VA_ARGS__))

// D_INTERNAL_EVAL_0064
//   macro (internal): D_INTERNAL_EVAL_0032 applied twice, so twice its scans.
#define D_INTERNAL_EVAL_0064(...)                                              \
    D_INTERNAL_EVAL_0032(D_INTERNAL_EVAL_0032(__VA_ARGS__))

// D_INTERNAL_EVAL_0128
//   macro (internal): D_INTERNAL_EVAL_0064 applied twice, so twice its scans.
#define D_INTERNAL_EVAL_0128(...)                                              \
    D_INTERNAL_EVAL_0064(D_INTERNAL_EVAL_0064(__VA_ARGS__))

// D_INTERNAL_EVAL_0256
//   macro (internal): D_INTERNAL_EVAL_0128 applied twice, so twice its scans.
#define D_INTERNAL_EVAL_0256(...)                                              \
    D_INTERNAL_EVAL_0128(D_INTERNAL_EVAL_0128(__VA_ARGS__))

// D_INTERNAL_EVAL_0512
//   macro (internal): D_INTERNAL_EVAL_0256 applied twice, so twice its scans.
#define D_INTERNAL_EVAL_0512(...)                                              \
    D_INTERNAL_EVAL_0256(D_INTERNAL_EVAL_0256(__VA_ARGS__))

// D_INTERNAL_EVAL_1024
//   macro (internal): D_INTERNAL_EVAL_0512 applied twice, so twice its scans.
#define D_INTERNAL_EVAL_1024(...)                                              \
    D_INTERNAL_EVAL_0512(D_INTERNAL_EVAL_0512(__VA_ARGS__))

// 4.1.2
// D_EVAL
//   macro: forces 1024 passes of macro expansion.
#define D_EVAL(...)  D_INTERNAL_EVAL_1024(__VA_ARGS__)


//==============================================================================
// 5.  BOOLEAN AND CONDITIONAL LOGIC
//==============================================================================


// 5.1    Probes
//------------------------------------------------------------------------------
// 5.1.1
// D_PROBE
//   macro: x, then 1: the mark D_CHECK finds.
#define D_PROBE(x) x, 1

// 5.1.2
// D_CHECK_IMPL
//   macro: its second argument.
#define D_CHECK_IMPL(x, n, ...) n

// 5.1.3
// D_CHECK
//   macro: 1 when its argument is a probe, 0 otherwise.
#define D_CHECK(...) D_CHECK_IMPL(__VA_ARGS__, 0,)

// 5.2    Parentheses detection
//------------------------------------------------------------------------------
// 5.2.1
// D_IS_PAREN_PROBE
//   macro: a probe, whatever its arguments.
#define D_IS_PAREN_PROBE(...) D_PROBE(~)

// 5.2.2
// D_IS_PAREN_WRAPPER
//   macro: D_IS_PAREN_PROBE before x, which calls it when x is
// parenthesized.
#define D_IS_PAREN_WRAPPER(x) D_IS_PAREN_PROBE x

// 5.2.3
// D_IS_PAREN
//   macro: 1 when x is parenthesized, 0 otherwise.
#define D_IS_PAREN(x) D_CHECK(D_IS_PAREN_WRAPPER(x))

// 5.3    Meta wrapper
//------------------------------------------------------------------------------
// 5.3.1
// D_META
//   macro: its arguments in double parentheses.
#define D_META(...) ((__VA_ARGS__))

// 5.4    Conditional expansion
//------------------------------------------------------------------------------
// 5.4.1
// D_IF
//   macro: D_IF(1)(a)(b) is a, D_IF(0)(a)(b) is b.
#define D_IF(cond) D_CONCAT(D_IF_, cond)

// 5.4.2
// D_IF_<1, 0, 1_ELSE, 0_ELSE>
//   macro (internal): D_IF's branches: D_IF_1 keeps its case and drops the
// else, through D_IF_1_ELSE; D_IF_0 drops its case and keeps the else,
// through D_IF_0_ELSE.
// D_IF_1
//   macro (internal): D_IF's branch for 1: keeps true_case and drops the else,
// through D_IF_1_ELSE.
#define D_IF_1(true_case) true_case D_IF_1_ELSE

// D_IF_0
//   macro (internal): D_IF's branch for 0: drops true_case and keeps the else,
// through D_IF_0_ELSE.
#define D_IF_0(true_case) D_IF_0_ELSE

// D_IF_1_ELSE
//   macro (internal): the else D_IF_1 drops: nothing.
#define D_IF_1_ELSE(...)

// D_IF_0_ELSE
//   macro (internal): the else D_IF_0 keeps: its arguments.
#define D_IF_0_ELSE(...) __VA_ARGS__

// 5.5    Immediate if
//------------------------------------------------------------------------------
// 5.5.1
// D_IIF
//   macro: D_IIF(1)(t, f) is t, D_IIF(0)(t, f) is f.
#define D_IIF(cond) D_CONCAT(D_IIF_, cond)

// 5.5.2
// D_IIF_<0-1>
//   macro (internal): D_IIF's two branches.
// D_IIF_0
//   macro (internal): D_IIF's branch for 0: f.
#define D_IIF_0(t, f) f

// D_IIF_1
//   macro (internal): D_IIF's branch for 1: t.
#define D_IIF_1(t, f) t

// 5.6    Negation
//------------------------------------------------------------------------------
// 5.6.1
// D_NOT
//   macro: 1 for 0, 0 for anything else.
#define D_NOT(x) D_CHECK(D_CONCAT(D_NOT_, x))

// 5.6.2
// D_NOT_0
//   macro (internal): the probe D_NOT finds for 0.
#define D_NOT_0 D_PROBE(~)

// 5.6.3
// D_COMPL
//   macro: 1 for 0 and 0 for 1; for 0 or 1 alone.
#define D_COMPL(b) D_CONCAT(D_COMPL_, b)

// 5.6.4
// D_COMPL_<0-1>
//   macro (internal): D_COMPL's two results.
// D_COMPL_0
//   macro (internal): D_COMPL's result for 0: 1.
#define D_COMPL_0 1

// D_COMPL_1
//   macro (internal): D_COMPL's result for 1: 0.
#define D_COMPL_1 0

// 5.7    Normalization
//------------------------------------------------------------------------------
// 5.7.1
// D_BOOL
//   macro: 0 for 0, 1 for anything else.
#define D_BOOL(x) D_COMPL(D_NOT(x))

// 5.8    Logical operations
//------------------------------------------------------------------------------
// 5.8.1
// D_AND
//   macro: 1 when both arguments are true, 0 otherwise.
#define D_AND(x, y) D_CONCAT(D_AND_, D_CONCAT(D_BOOL(x), D_BOOL(y)))

// 5.8.2
// D_AND_<00-11>
//   macro (internal): D_AND's table.
// D_AND_00
//   macro (internal): D_AND's result for 0 and 0: 0.
#define D_AND_00 0

// D_AND_01
//   macro (internal): D_AND's result for 0 and 1: 0.
#define D_AND_01 0

// D_AND_10
//   macro (internal): D_AND's result for 1 and 0: 0.
#define D_AND_10 0

// D_AND_11
//   macro (internal): D_AND's result for 1 and 1: 1.
#define D_AND_11 1

// 5.8.3
// D_OR
//   macro: 1 when either argument is true, 0 otherwise.
#define D_OR(x, y) D_CONCAT(D_OR_, D_CONCAT(D_BOOL(x), D_BOOL(y)))

// 5.8.4
// D_OR_<00-11>
//   macro (internal): D_OR's table.
// D_OR_00
//   macro (internal): D_OR's result for 0 and 0: 0.
#define D_OR_00 0

// D_OR_01
//   macro (internal): D_OR's result for 0 and 1: 1.
#define D_OR_01 1

// D_OR_10
//   macro (internal): D_OR's result for 1 and 0: 1.
#define D_OR_10 1

// D_OR_11
//   macro (internal): D_OR's result for 1 and 1: 1.
#define D_OR_11 1


//==============================================================================
// 6.  CORE ITERATION INFRASTRUCTURE
//==============================================================================


// 6.1    Increment
//------------------------------------------------------------------------------
// 6.1.1
// D_INC
//   macro: increments a number token (0-63 to 1-64).
#define D_INC(x)                                                            \
    D_CONCAT(D_INTERNAL_INC_, x)

// 6.2    Map termination
//------------------------------------------------------------------------------
// 6.2.1
// D_INTERNAL_MAP_END
//   macro: the sentinel that ends a recursive map's expansion.
#define D_INTERNAL_MAP_END(...)

// 6.2.2
// D_INTERNAL_MAP_OUT
//   macro: expands to nothing; a map's recursion steps over it.
#define D_INTERNAL_MAP_OUT

// 6.2.3
// D_INTERNAL_MAP_GET_END
//   macro: `0, D_INTERNAL_MAP_END`, for finding the end.
#define D_INTERNAL_MAP_GET_END()                                            \
    0, D_INTERNAL_MAP_END

// 6.2.4
// D_INTERNAL_MAP_NEXT0
//   macro: picks the continuation by shifting its arguments.
#define D_INTERNAL_MAP_NEXT0(item, next, ...)                               \
    next D_INTERNAL_MAP_OUT

// 6.2.5
// D_INTERNAL_MAP_NEXT1
//   macro: D_INTERNAL_MAP_NEXT0, so the end can be found.
#define D_INTERNAL_MAP_NEXT1(item, next)                                    \
    D_INTERNAL_MAP_NEXT0(item, next, 0)

// 6.2.6
// D_INTERNAL_MAP_NEXT
//   macro: the next map worker, or the end, by `item`.
#define D_INTERNAL_MAP_NEXT(item, next)                                     \
    D_INTERNAL_MAP_NEXT1(D_INTERNAL_MAP_GET_END item, next)

// 6.3    Data mapping
//------------------------------------------------------------------------------
// 6.3.1
// D_INTERNAL_MAP_DATA0
//   macro: D_FOR_EACH_DATA's worker, even steps.
#define D_INTERNAL_MAP_DATA0(f, data, x, peek, ...)                         \
    f(data, x)                                                              \
    D_INTERNAL_MAP_NEXT(peek, D_INTERNAL_MAP_DATA1)(f,                      \
                                                    data,                   \
                                                    peek,                   \
                                                    __VA_ARGS__)

// 6.3.2
// D_INTERNAL_MAP_DATA1
//   macro: D_FOR_EACH_DATA's worker, odd steps.
#define D_INTERNAL_MAP_DATA1(f, data, x, peek, ...)                         \
    f(data, x)                                                              \
    D_INTERNAL_MAP_NEXT(peek, D_INTERNAL_MAP_DATA0)(f,                      \
                                                    data,                   \
                                                    peek,                   \
                                                    __VA_ARGS__)

// 6.4    Indexed mapping
//------------------------------------------------------------------------------
// 6.4.1
// D_INTERNAL_MAP_IDX0
//   macro: D_FOR_EACH_INDEXED's worker, even steps: f(i, x), then i
// incremented.
#define D_INTERNAL_MAP_IDX0(f, i, x, peek, ...)                             \
    f(i, x)                                                                 \
    D_INTERNAL_MAP_NEXT(peek, D_INTERNAL_MAP_IDX1)(f,                       \
                                                   D_INC(i),                \
                                                   peek,                    \
                                                   __VA_ARGS__)

// 6.4.2
// D_INTERNAL_MAP_IDX1
//   macro: D_FOR_EACH_INDEXED's worker, odd steps: f(i, x), then i
// incremented.
#define D_INTERNAL_MAP_IDX1(f, i, x, peek, ...)                             \
    f(i, x)                                                                 \
    D_INTERNAL_MAP_NEXT(peek, D_INTERNAL_MAP_IDX0)(f,                       \
                                                   D_INC(i),                \
                                                   peek,                    \
                                                   __VA_ARGS__)


//==============================================================================
// 7.  FOR_EACH UNIFIED INTERFACE
//==============================================================================
//   Every form below dispatches on D_VARG_COUNT, the number of arguments, to
// a table whose entries are numbered the same way (util/macro/). Two rules
// hold for the separator a form passes to a table:
//   - it must not expand to a comma: an argument is expanded before the call
// it is passed into is split, so a comma there splits it; the comma forms use
// the comma tables instead.
//   - "no separator" is D_SEPARATOR_SPACE, which expands to nothing; D_EMPTY
// is function-like, so a bare D_EMPTY stays in the output as a name.


// 7.1    Single-element iteration
//------------------------------------------------------------------------------
// 7.1.1
// D_FOR_EACH
//   macro: applies _fn to each argument, with no separator:
// D_FOR_EACH(fn, a, b, c) is fn(a) fn(b) fn(c).
#define D_FOR_EACH(_fn, ...)                                                \
    D_CONCAT(D_INTERNAL_FOR_EACH_SEPARATOR_,                                \
             D_VARG_COUNT(__VA_ARGS__))(_fn, D_SEPARATOR_SPACE, __VA_ARGS__)

// 7.1.2
// D_FOR_EACH_SPACE
//   macro: D_FOR_EACH.
#define D_FOR_EACH_SPACE(_fn, ...)                                          \
    D_FOR_EACH(_fn, __VA_ARGS__)

// 7.1.3
// D_FOR_EACH_SEP
//   macro: applies _fn to each argument, _sep between them:
// D_FOR_EACH_SEP(;, fn, a, b, c) is fn(a); fn(b); fn(c).
#define D_FOR_EACH_SEP(_sep, _fn, ...)                                      \
    D_CONCAT(D_INTERNAL_FOR_EACH_SEPARATOR_,                                \
             D_VARG_COUNT(__VA_ARGS__))(_fn, _sep, __VA_ARGS__)

// 7.1.4
// D_FOR_EACH_COMMA
//   macro: applies _fn to each argument, commas between them.
#define D_FOR_EACH_COMMA(_fn, ...)                                          \
    D_CONCAT(D_INTERNAL_FOR_EACH_COMMA_,                                    \
             D_VARG_COUNT(__VA_ARGS__))(_fn, __VA_ARGS__)

// 7.1.5
// D_FOR_EACH_SEMICOLON
//   macro: applies _fn to each argument, semicolons between
// them.
#define D_FOR_EACH_SEMICOLON(_fn, ...)                                      \
    D_FOR_EACH_SEP(D_SEPARATOR_SEMICOLON, _fn, __VA_ARGS__)

// 7.2    Pair iteration (2-tuples)
//------------------------------------------------------------------------------
// 7.2.1
// D_INTERNAL_PAIR_COUNT
//   macro (internal): the number of pairs, as an expression (it is not a
// token, so the forms below dispatch on D_VARG_COUNT instead).
#define D_INTERNAL_PAIR_COUNT(...)                                          \
    (D_VARG_COUNT(__VA_ARGS__) / 2)

// 7.2.2
// D_FOR_EACH_PAIR
//   macro: applies _fn to each pair, with no separator:
// D_FOR_EACH_PAIR(fn, a, 1, b, 2) is fn(a, 1) fn(b, 2).
#define D_FOR_EACH_PAIR(_fn, ...)                                           \
    D_FOR_EACH_PAIR_SEP(_fn, D_SEPARATOR_SPACE, __VA_ARGS__)

// 7.2.3
// D_FOR_EACH_PAIR_COMMA
//   macro: applies _fn to each pair, commas between them.
#define D_FOR_EACH_PAIR_COMMA(_fn, ...)                                     \
    D_CONCAT(D_INTERNAL_FOR_EACH_2_TUPLE_COMMA_,                            \
             D_VARG_COUNT(__VA_ARGS__))(_fn, __VA_ARGS__)

// 7.2.4
// D_FOR_EACH_PAIR_SEMICOLON
//   macro: applies _fn to each pair, semicolons between them.
#define D_FOR_EACH_PAIR_SEMICOLON(_fn, ...)                                 \
    D_FOR_EACH_PAIR_SEP(_fn, D_SEPARATOR_SEMICOLON, __VA_ARGS__)

// 7.2.5
// D_FOR_EACH_PAIR_SPACE
//   macro: D_FOR_EACH_PAIR.
#define D_FOR_EACH_PAIR_SPACE(_fn, ...)                                     \
    D_FOR_EACH_PAIR(_fn, __VA_ARGS__)

// 7.2.6
// D_FOR_EACH_PAIR_SEP
//   macro: applies _fn to each pair, _sep between them.
#define D_FOR_EACH_PAIR_SEP(_fn, _sep, ...)                                 \
    D_CONCAT(D_INTERNAL_FOR_EACH_2_TUPLE_SEPARATOR_,                        \
             D_VARG_COUNT(__VA_ARGS__))(_fn, _sep, __VA_ARGS__)

// 7.3    Triple iteration (3-tuples)
//------------------------------------------------------------------------------
// 7.3.1
// D_INTERNAL_TRIPLE_COUNT
//   macro (internal): the number of triples, as an expression.
#define D_INTERNAL_TRIPLE_COUNT(...)                                        \
    (D_VARG_COUNT(__VA_ARGS__) / 3)

// 7.3.2
// D_FOR_EACH_TRIPLE
//   macro: applies _fn to each triple, with no separator:
// D_FOR_EACH_TRIPLE(fn, a, b, c, d, e, f) is fn(a,b,c) fn(d,e,f).
#define D_FOR_EACH_TRIPLE(_fn, ...)                                         \
    D_FOR_EACH_TRIPLE_SEP(D_SEPARATOR_SPACE, _fn, __VA_ARGS__)

// 7.3.3
// D_FOR_EACH_TRIPLE_COMMA
//   macro: applies _fn to each triple, commas between them.
#define D_FOR_EACH_TRIPLE_COMMA(_fn, ...)                                   \
    D_CONCAT(D_INTERNAL_FOR_EACH_3_TUPLE_COMMA_,                            \
             D_VARG_COUNT(__VA_ARGS__))(_fn, __VA_ARGS__)

// 7.3.4
// D_FOR_EACH_TRIPLE_SEP
//   macro: applies _fn to each triple, _sep between them.
#define D_FOR_EACH_TRIPLE_SEP(_sep, _fn, ...)                               \
    D_CONCAT(D_INTERNAL_FOR_EACH_3_TUPLE_SEPARATOR_,                        \
             D_VARG_COUNT(__VA_ARGS__))(_fn, _sep, __VA_ARGS__)

// 7.4    4-tuple iteration
//------------------------------------------------------------------------------
// 7.4.1
// D_INTERNAL_4TUPLE_COUNT
//   macro (internal): the number of 4-tuples, as an expression.
#define D_INTERNAL_4TUPLE_COUNT(...)                                        \
    (D_VARG_COUNT(__VA_ARGS__) / 4)

// 7.4.2
// D_FOR_EACH_4TUPLE
//   macro: applies _fn to each 4-tuple, with no separator:
// D_FOR_EACH_4TUPLE(fn, a,b,c,d, e,f,g,h) is fn(a,b,c,d) fn(e,f,g,h).
#define D_FOR_EACH_4TUPLE(_fn, ...)                                         \
    D_FOR_EACH_4TUPLE_SEP(D_SEPARATOR_SPACE, _fn, __VA_ARGS__)

// 7.4.3
// D_FOR_EACH_4TUPLE_COMMA
//   macro: applies _fn to each 4-tuple, commas between them.
#define D_FOR_EACH_4TUPLE_COMMA(_fn, ...)                                   \
    D_CONCAT(D_INTERNAL_FOR_EACH_4_TUPLE_COMMA_,                            \
             D_VARG_COUNT(__VA_ARGS__))(_fn, __VA_ARGS__)

// 7.4.4
// D_FOR_EACH_4TUPLE_SEP
//   macro: applies _fn to each 4-tuple, _sep between them.
#define D_FOR_EACH_4TUPLE_SEP(_sep, _fn, ...)                               \
    D_CONCAT(D_INTERNAL_FOR_EACH_4_TUPLE_SEPARATOR_,                        \
             D_VARG_COUNT(__VA_ARGS__))(_fn, _sep, __VA_ARGS__)

// 7.5    With a data parameter
//------------------------------------------------------------------------------
// 7.5.1
// D_FOR_EACH_DATA
//   macro: applies _fn to _data and each argument:
// D_FOR_EACH_DATA(fn, ctx, a, b, c) is fn(ctx,a) fn(ctx,b) fn(ctx,c).
// With __VA_OPT__, no argument makes nothing.
#if defined(D_ENV_PP_HAS_VA_OPT_ENABLED) && (D_ENV_PP_HAS_VA_OPT_ENABLED)
    #define D_FOR_EACH_DATA(_fn, _data, ...)                                   \
        __VA_OPT__(D_EVAL(D_INTERNAL_MAP_DATA0(_fn, _data, __VA_ARGS__, (), 0)))
#else
    #define D_FOR_EACH_DATA(_fn, _data, ...) \
        D_EVAL(D_INTERNAL_MAP_DATA0(_fn, _data, __VA_ARGS__, (), 0))
#endif

// 7.6    Indexed iteration
//------------------------------------------------------------------------------
// 7.6.1
// D_FOR_EACH_INDEXED
//   macro: applies _fn to each argument and its index from 0:
// D_FOR_EACH_INDEXED(fn, a, b, c) is fn(0, a) fn(1, b) fn(2, c).
// With __VA_OPT__, no argument makes nothing.
#if defined(D_ENV_PP_HAS_VA_OPT_ENABLED) && (D_ENV_PP_HAS_VA_OPT_ENABLED)
    #define D_FOR_EACH_INDEXED(_fn, ...) \
        __VA_OPT__(D_EVAL(D_INTERNAL_MAP_IDX0(_fn, 0, __VA_ARGS__, (), 0)))
#else
    #define D_FOR_EACH_INDEXED(_fn, ...) \
        D_EVAL(D_INTERNAL_MAP_IDX0(_fn, 0, __VA_ARGS__, (), 0))
#endif

// 7.7    Generic n-tuple dispatch
//------------------------------------------------------------------------------
// 7.7.1
// D_FOR_EACH_NTUPLE
//   macro: D_FOR_EACH's form for _n-tuples:
// D_FOR_EACH_NTUPLE(2, fn, a, b, c, d) is D_FOR_EACH_PAIR(fn, a, b, c, d).
#define D_FOR_EACH_NTUPLE(_n, _fn, ...) \
    D_CONCAT(D_FOR_EACH_, D_CONCAT(_n, TUPLE))(_fn, __VA_ARGS__)

// 7.7.2
// D_FOR_EACH_NTUPLE_COMMA
//   macro: D_FOR_EACH_COMMA's form for _n-tuples.
#define D_FOR_EACH_NTUPLE_COMMA(_n, _fn, ...) \
    D_CONCAT(D_FOR_EACH_, D_CONCAT(_n, TUPLE_COMMA))(_fn, __VA_ARGS__)

// 7.7.3
// D_FOR_EACH_NTUPLE_SEP
//   macro: D_FOR_EACH_SEP's form for _n-tuples.
#define D_FOR_EACH_NTUPLE_SEP(_n, _sep, _fn, ...) \
    D_CONCAT(D_FOR_EACH_, D_CONCAT(_n, TUPLE_SEP))(_sep, _fn, __VA_ARGS__)

// 7.7.4
// D_FOR_EACH_1TUPLE
//   macro: D_FOR_EACH, by its tuple size, for D_FOR_EACH_NTUPLE.
#define D_FOR_EACH_1TUPLE        D_FOR_EACH

// 7.7.5
// D_FOR_EACH_1TUPLE_COMMA
//   macro: D_FOR_EACH_COMMA, by its tuple size, for D_FOR_EACH_NTUPLE.
#define D_FOR_EACH_1TUPLE_COMMA  D_FOR_EACH_COMMA

// 7.7.6
// D_FOR_EACH_1TUPLE_SEP
//   macro: D_FOR_EACH_SEP, by its tuple size, for D_FOR_EACH_NTUPLE.
#define D_FOR_EACH_1TUPLE_SEP    D_FOR_EACH_SEP

// 7.7.7
// D_FOR_EACH_2TUPLE
//   macro: D_FOR_EACH_PAIR, by its tuple size, for D_FOR_EACH_NTUPLE.
#define D_FOR_EACH_2TUPLE        D_FOR_EACH_PAIR

// 7.7.8
// D_FOR_EACH_2TUPLE_COMMA
//   macro: D_FOR_EACH_PAIR_COMMA, by its tuple size, for D_FOR_EACH_NTUPLE.
#define D_FOR_EACH_2TUPLE_COMMA  D_FOR_EACH_PAIR_COMMA

// 7.7.9
// D_FOR_EACH_2TUPLE_SEP
//   macro: D_FOR_EACH_PAIR_SEP, by its tuple size, for D_FOR_EACH_NTUPLE.
#define D_FOR_EACH_2TUPLE_SEP    D_FOR_EACH_PAIR_SEP

// 7.7.10
// D_FOR_EACH_3TUPLE
//   macro: D_FOR_EACH_TRIPLE, by its tuple size, for D_FOR_EACH_NTUPLE.
#define D_FOR_EACH_3TUPLE        D_FOR_EACH_TRIPLE

// 7.7.11
// D_FOR_EACH_3TUPLE_COMMA
//   macro: D_FOR_EACH_TRIPLE_COMMA, by its tuple size, for D_FOR_EACH_NTUPLE.
#define D_FOR_EACH_3TUPLE_COMMA  D_FOR_EACH_TRIPLE_COMMA

// 7.7.12
// D_FOR_EACH_3TUPLE_SEP
//   macro: D_FOR_EACH_TRIPLE_SEP, by its tuple size, for D_FOR_EACH_NTUPLE.
#define D_FOR_EACH_3TUPLE_SEP    D_FOR_EACH_TRIPLE_SEP



//==============================================================================
// 8.  MEMBER ACCESS ITERATION
//==============================================================================


// 8.1    Member operators
//------------------------------------------------------------------------------
// 8.1.1
// D_INTERNAL_MEMBER_PTR_OP
//   macro (internal): obj->member##x.
#define D_INTERNAL_MEMBER_PTR_OP(obj, member, x) obj->D_CONCAT(member, x)

// 8.1.2
// D_INTERNAL_MEMBER_DOT_OP
//   macro (internal): obj.member##x.
#define D_INTERNAL_MEMBER_DOT_OP(obj, member, x) obj.D_CONCAT(member, x)

// 8.2    Pointer member access (->)
//------------------------------------------------------------------------------
// 8.2.1
// D_FOR_EACH_MEMBER_PTR
//   macro: each member, through ->: D_FOR_EACH_MEMBER_PTR(obj, field_, a, b)
// is obj->field_a obj->field_b.
#define D_FOR_EACH_MEMBER_PTR(_obj, _member, ...)                              \
    D_FOR_EACH_DATA(D_INTERNAL_MEMBER_PTR_OP_EXPAND,                           \
                    (_obj, _member),                                           \
                    __VA_ARGS__)

// 8.2.2
// D_INTERNAL_MEMBER_PTR_OP_EXPAND
//   macro (internal): one member, through ->, from (obj, member) and x.
#define D_INTERNAL_MEMBER_PTR_OP_EXPAND(_objmem, _x) \
    D_VARG_GET_FIRST _objmem->D_CONCAT(D_VARG_GET_SECOND _objmem, _x)

// 8.3    Direct member access (.)
//------------------------------------------------------------------------------
// 8.3.1
// D_FOR_EACH_MEMBER_DOT
//   macro: each member, through the . operator.
#define D_FOR_EACH_MEMBER_DOT(_obj, _member, ...)                              \
    D_FOR_EACH_DATA(D_INTERNAL_MEMBER_DOT_OP_EXPAND,                           \
                    (_obj, _member),                                           \
                    __VA_ARGS__)

// 8.3.2
// D_INTERNAL_MEMBER_DOT_OP_EXPAND
//   macro (internal): one member, through the . operator, from (obj, member)
// and x.
#define D_INTERNAL_MEMBER_DOT_OP_EXPAND(_objmem, _x) \
    D_VARG_GET_FIRST _objmem.D_CONCAT(D_VARG_GET_SECOND _objmem, _x)


//==============================================================================
// 9.  ADVANCED ITERATION PATTERNS
//==============================================================================


// 9.1    Adjacent pairs
//------------------------------------------------------------------------------
// 9.1.1
// D_INTERNAL_MAP_ADJ<0-1>
//   macro (internal): D_FOR_EACH_ADJACENT_PAIR's workers, even and odd steps.
// D_INTERNAL_MAP_ADJ0
//   macro (internal): D_FOR_EACH_ADJACENT_PAIR's even step: f(x, y), then
// D_INTERNAL_MAP_ADJ1 on the rest, or the end where peek ends the list.
#define D_INTERNAL_MAP_ADJ0(f, x, y, peek, ...) f(x, y)                       \
    D_INTERNAL_MAP_NEXT(peek, D_INTERNAL_MAP_ADJ1)(f, y, peek, __VA_ARGS__)

// D_INTERNAL_MAP_ADJ1
//   macro (internal): D_FOR_EACH_ADJACENT_PAIR's odd step: f(x, y), then
// D_INTERNAL_MAP_ADJ0 on the rest, or the end where peek ends the list.
#define D_INTERNAL_MAP_ADJ1(f, x, y, peek, ...) f(x, y)                       \
    D_INTERNAL_MAP_NEXT(peek, D_INTERNAL_MAP_ADJ0)(f, y, peek, __VA_ARGS__)

// 9.1.2
// D_FOR_EACH_ADJACENT_PAIR
//   macro: applies fn to each overlapping pair: D_FOR_EACH_ADJACENT_PAIR(fn,
// a, b, c) is fn(a,b) fn(b,c).
#define D_FOR_EACH_ADJACENT_PAIR(fn, first, second, ...)                      \
    D_EVAL(D_INTERNAL_MAP_ADJ0(fn, first, second, __VA_ARGS__, (), 0))


//==============================================================================
// 10.  POINTER ARRAY INITIALIZATION
//==============================================================================


// 10.1   Data-comma iteration
//------------------------------------------------------------------------------
// 10.1.1
// D_INTERNAL_MAP_DATA_COMMA<0-1>
//   macro (internal): D_FOR_EACH_DATA_COMMA's workers, even and odd steps.
// D_INTERNAL_MAP_DATA_COMMA0
//   macro (internal): D_FOR_EACH_DATA_COMMA's even step: a comma and
// f(data, x), then D_INTERNAL_MAP_DATA_COMMA1 on the rest, or the end where
// peek ends the list.
#define D_INTERNAL_MAP_DATA_COMMA0(f, data, x, peek, ...) , f(data, x)         \
    D_INTERNAL_MAP_NEXT(peek, D_INTERNAL_MAP_DATA_COMMA1)(f,                   \
                                                          data,                \
                                                          peek,                \
                                                          __VA_ARGS__)

// D_INTERNAL_MAP_DATA_COMMA1
//   macro (internal): D_FOR_EACH_DATA_COMMA's odd step: a comma and f(data, x),
// then D_INTERNAL_MAP_DATA_COMMA0 on the rest, or the end where peek ends the
// list.
#define D_INTERNAL_MAP_DATA_COMMA1(f, data, x, peek, ...) , f(data, x)         \
    D_INTERNAL_MAP_NEXT(peek, D_INTERNAL_MAP_DATA_COMMA0)(f,                   \
                                                          data,                \
                                                          peek,                \
                                                          __VA_ARGS__)

// 10.1.2
// D_FOR_EACH_DATA_COMMA
//   macro: iteration with data, commas between.
#define D_FOR_EACH_DATA_COMMA(fn, data, first, ...)                           \
    fn(data, first)                                                           \
    D_EVAL(D_INTERNAL_MAP_DATA_COMMA0(fn, data, __VA_ARGS__, (), 0))

// 10.2   Struct array helpers
//------------------------------------------------------------------------------
// 10.2.1
// D_INTERNAL_PTR_ELEM
//   macro (internal): a void pointer to a compound literal of the tuple.
#define D_INTERNAL_PTR_ELEM(element_type, tuple)                              \
    (void*)&(element_type){ D_UNPACK tuple }

// 10.2.2
// D_INTERNAL_TUPLE_TO_BRACES
//   macro (internal): a tuple as a brace-enclosed initializer.
#define D_INTERNAL_TUPLE_TO_BRACES(_unused, tuple)                            \
    { D_UNPACK tuple }

// 10.2.3
// D_STRUCT_ARRAY_INIT
//   macro: an initializer for an array of structs, from tuples.
#define D_STRUCT_ARRAY_INIT(...)                                              \
    { D_FOR_EACH_DATA_COMMA(D_INTERNAL_TUPLE_TO_BRACES, _, __VA_ARGS__) }

#endif  // D_ENV_PP_HAS_VARIADIC_MACROS


//==============================================================================
// 11.  UTILITY OPERATORS
//==============================================================================


// 11.1   Debug and test operators
//------------------------------------------------------------------------------
// 11.1.1
// D_PRINT_OP
//   macro: prints x's spelling, with printf.
#define D_PRINT_OP(x)           printf("%s\n", D_STRINGIFY(x));

// 11.1.2
// D_PRINT_VAL_OP
//   macro: prints x's spelling and its value as an int.
#define D_PRINT_VAL_OP(x)       printf("%s = %d\n", D_STRINGIFY(x), (int)(x));

// 11.1.3
// D_DECLARE_VAR_OP
//   macro: declares x, an int.
#define D_DECLARE_VAR_OP(x)     int x;

// 11.1.4
// D_DECLARE_TYPED_OP
//   macro: declares n, of type t.
#define D_DECLARE_TYPED_OP(t,n) t n;

// 11.1.5
// D_ASSIGN_OP
//   macro: assigns value to var.
#define D_ASSIGN_OP(var, value) var = value;

// 11.1.6
// D_INIT_ZERO_OP
//   macro: assigns 0 to x.
#define D_INIT_ZERO_OP(x)       x = 0;



//==============================================================================
// 12.  COMPILE-TIME ASSERTIONS
//==============================================================================


// 12.1   Size checks
//------------------------------------------------------------------------------
// 12.1.1
// D_ASSERT_SAME_SIZE
//   macro: asserts at compile time that two types have the same size.
#define D_ASSERT_SAME_SIZE(type1, type2)                                      \
    D_STATIC_ASSERT(sizeof(type1) == sizeof(type2),                           \
                    "Size mismatch: " #type1 " vs " #type2)

// the variadic-macro warning, ended (begun at the top of this header)
D_ENV_PP_VARIADIC_QUIET_END


#endif  // DJINTERP_C_DMACRO_H
