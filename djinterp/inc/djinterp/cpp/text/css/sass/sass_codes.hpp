/*******************************************************************************
* djinterp [text]                                                 sass_codes.hpp
*
* The values of sass.hpp's enum, as #defines: DSassRuleCategory. Each value is
* defined and commented here and nowhere else: sass.hpp's enum takes its values
* from these names. This file includes nothing and defines nothing but these
* names, each ending in _V, so a program can take every value without the
* module, and any value works in #if.
*
* HOW TO USE
* ----------
*     #include "djinterp/cpp/text/css/sass/sass_codes.hpp"
*
*     if ((categories & D_SASS_RULE_CATEGORY_SRC_DECLARATION_V) != 0u)
*     {
*         ...
*     }
*
*   or include sass.hpp, which includes this file.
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
* path:      /inc/djinterp/cpp/text/css/sass/sass_codes.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DSassRuleCategory
    -----------------
    1.  D_SASS_RULE_CATEGORY_SRC_NONE_V
    2.  D_SASS_RULE_CATEGORY_SRC_DECLARATION_V
    3.  D_SASS_RULE_CATEGORY_SRC_INVOCATION_V
    4.  D_SASS_RULE_CATEGORY_SRC_CONTROL_FLOW_V
    5.  D_SASS_RULE_CATEGORY_SRC_MODULE_V
    6.  D_SASS_RULE_CATEGORY_SRC_DIAGNOSTIC_V
    7.  D_SASS_RULE_CATEGORY_SRC_EXTENSION_V
    8.  D_SASS_RULE_CATEGORY_SRC_PLACEHOLDER_V
    9.  D_SASS_RULE_CATEGORY_SRC_GROUPING_V
    10. D_SASS_RULE_CATEGORY_SRC_RETURNS_VALUE_V
    11. D_SASS_RULE_CATEGORY_SRC_AT_ROOT_V
*/

#ifndef DJINTERP_TEXT_CSS_SASS_CODES_HPP
#define DJINTERP_TEXT_CSS_SASS_CODES_HPP 1


//==============================================================================
// 1.  DSassRuleCategory
//==============================================================================
// DSassRuleCategory's values (sass.hpp, 6). Each category is one bit; a rule
// kind may be in several.

// 1.1
// D_SASS_RULE_CATEGORY_SRC_NONE_V
//   value: no category.
#define D_SASS_RULE_CATEGORY_SRC_NONE_V           0u

// 1.2
// D_SASS_RULE_CATEGORY_SRC_DECLARATION_V
//   value: a declaration: of a variable, a mixin or a function.
#define D_SASS_RULE_CATEGORY_SRC_DECLARATION_V    0x1u

// 1.3
// D_SASS_RULE_CATEGORY_SRC_INVOCATION_V
//   value: an invocation: a mixin called, an include inserted.
#define D_SASS_RULE_CATEGORY_SRC_INVOCATION_V     0x2u

// 1.4
// D_SASS_RULE_CATEGORY_SRC_CONTROL_FLOW_V
//   value: control flow: @if, @each, @for, @while.
#define D_SASS_RULE_CATEGORY_SRC_CONTROL_FLOW_V   0x4u

// 1.5
// D_SASS_RULE_CATEGORY_SRC_MODULE_V
//   value: a module rule: @use, @forward, @import.
#define D_SASS_RULE_CATEGORY_SRC_MODULE_V         0x8u

// 1.6
// D_SASS_RULE_CATEGORY_SRC_DIAGNOSTIC_V
//   value: a diagnostic: @debug, @warn, @error.
#define D_SASS_RULE_CATEGORY_SRC_DIAGNOSTIC_V     0x10u

// 1.7
// D_SASS_RULE_CATEGORY_SRC_EXTENSION_V
//   value: an extension: @extend, a placeholder's consumer.
#define D_SASS_RULE_CATEGORY_SRC_EXTENSION_V      0x20u

// 1.8
// D_SASS_RULE_CATEGORY_SRC_PLACEHOLDER_V
//   value: a %name placeholder selector.
#define D_SASS_RULE_CATEGORY_SRC_PLACEHOLDER_V    0x40u

// 1.9
// D_SASS_RULE_CATEGORY_SRC_GROUPING_V
//   value: a rule that hosts nested rules or statements.
#define D_SASS_RULE_CATEGORY_SRC_GROUPING_V       0x80u

// 1.10
// D_SASS_RULE_CATEGORY_SRC_RETURNS_VALUE_V
//   value: @return, inside @function.
#define D_SASS_RULE_CATEGORY_SRC_RETURNS_VALUE_V  0x100u

// 1.11
// D_SASS_RULE_CATEGORY_SRC_AT_ROOT_V
//   value: @at-root, which escapes the nesting.
#define D_SASS_RULE_CATEGORY_SRC_AT_ROOT_V        0x200u


#endif  // DJINTERP_TEXT_CSS_SASS_CODES_HPP
