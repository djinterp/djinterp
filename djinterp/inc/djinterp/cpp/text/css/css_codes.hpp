/*******************************************************************************
* djinterp [text]                                                  css_codes.hpp
*
* The values of css.hpp's enum, as #defines: DCssRuleCategory. Each value is
* defined and commented here and nowhere else: css.hpp's enum takes its values
* from these names. This file includes nothing and defines nothing but these
* names, each ending in _V, so a program can take every value without the
* module, and any value works in #if.
*
* HOW TO USE
* ----------
*     #include "djinterp/cpp/text/css/css_codes.hpp"
*
*     if ((categories & D_CSS_RULE_CATEGORY_CRC_AT_V) != 0u)
*     {
*         ...
*     }
*
*   or include css.hpp, which includes this file.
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
* path:      /inc/djinterp/cpp/text/css/css_codes.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DCssRuleCategory
    ----------------
    1.  D_CSS_RULE_CATEGORY_CRC_NONE_V
    2.  D_CSS_RULE_CATEGORY_CRC_ROOT_V
    3.  D_CSS_RULE_CATEGORY_CRC_STYLE_V
    4.  D_CSS_RULE_CATEGORY_CRC_AT_V
    5.  D_CSS_RULE_CATEGORY_CRC_CONDITIONAL_V
    6.  D_CSS_RULE_CATEGORY_CRC_GROUPING_V
    7.  D_CSS_RULE_CATEGORY_CRC_DESCRIPTOR_V
    8.  D_CSS_RULE_CATEGORY_CRC_KEYFRAMES_V
    9.  D_CSS_RULE_CATEGORY_CRC_LAYER_V
    10. D_CSS_RULE_CATEGORY_CRC_NAMESPACE_V
    11. D_CSS_RULE_CATEGORY_CRC_IMPORT_V
    12. D_CSS_RULE_CATEGORY_CRC_CHARSET_V
    13. D_CSS_RULE_CATEGORY_CRC_COMMENT_V
    14. D_CSS_RULE_CATEGORY_CRC_DECLARATION_V
    15. D_CSS_RULE_CATEGORY_CRC_NESTABLE_V
*/

#ifndef DJINTERP_TEXT_CSS_CODES_HPP
#define DJINTERP_TEXT_CSS_CODES_HPP 1


//==============================================================================
// 1.  DCssRuleCategory
//==============================================================================
// DCssRuleCategory's values (css.hpp, 8). Each category is one bit; a rule kind
// may be in several.

// 1.1
// D_CSS_RULE_CATEGORY_CRC_NONE_V
//   value: no category.
#define D_CSS_RULE_CATEGORY_CRC_NONE_V         0u

// 1.2
// D_CSS_RULE_CATEGORY_CRC_ROOT_V
//   value: the top-level container.
#define D_CSS_RULE_CATEGORY_CRC_ROOT_V         0x1u

// 1.3
// D_CSS_RULE_CATEGORY_CRC_STYLE_V
//   value: a style rule: a selector and declarations.
#define D_CSS_RULE_CATEGORY_CRC_STYLE_V        0x2u

// 1.4
// D_CSS_RULE_CATEGORY_CRC_AT_V
//   value: an at-rule.
#define D_CSS_RULE_CATEGORY_CRC_AT_V           0x4u

// 1.5
// D_CSS_RULE_CATEGORY_CRC_CONDITIONAL_V
//   value: a conditional group rule: @media, @supports, @container, ...
#define D_CSS_RULE_CATEGORY_CRC_CONDITIONAL_V  0x8u

// 1.6
// D_CSS_RULE_CATEGORY_CRC_GROUPING_V
//   value: a rule that holds nested rules.
#define D_CSS_RULE_CATEGORY_CRC_GROUPING_V     0x10u

// 1.7
// D_CSS_RULE_CATEGORY_CRC_DESCRIPTOR_V
//   value: a rule whose declarations describe an entity, as @font-face's do.
#define D_CSS_RULE_CATEGORY_CRC_DESCRIPTOR_V   0x20u

// 1.8
// D_CSS_RULE_CATEGORY_CRC_KEYFRAMES_V
//   value: @keyframes, or a single keyframe.
#define D_CSS_RULE_CATEGORY_CRC_KEYFRAMES_V    0x40u

// 1.9
// D_CSS_RULE_CATEGORY_CRC_LAYER_V
//   value: @layer, a cascade layer.
#define D_CSS_RULE_CATEGORY_CRC_LAYER_V        0x80u

// 1.10
// D_CSS_RULE_CATEGORY_CRC_NAMESPACE_V
//   value: @namespace.
#define D_CSS_RULE_CATEGORY_CRC_NAMESPACE_V    0x100u

// 1.11
// D_CSS_RULE_CATEGORY_CRC_IMPORT_V
//   value: @import.
#define D_CSS_RULE_CATEGORY_CRC_IMPORT_V       0x200u

// 1.12
// D_CSS_RULE_CATEGORY_CRC_CHARSET_V
//   value: @charset, which must come first.
#define D_CSS_RULE_CATEGORY_CRC_CHARSET_V      0x400u

// 1.13
// D_CSS_RULE_CATEGORY_CRC_COMMENT_V
//   value: a comment.
#define D_CSS_RULE_CATEGORY_CRC_COMMENT_V      0x800u

// 1.14
// D_CSS_RULE_CATEGORY_CRC_DECLARATION_V
//   value: a bare declaration block.
#define D_CSS_RULE_CATEGORY_CRC_DECLARATION_V  0x1000u

// 1.15
// D_CSS_RULE_CATEGORY_CRC_NESTABLE_V
//   value: a rule that may host nested rules (CSS Nesting).
#define D_CSS_RULE_CATEGORY_CRC_NESTABLE_V     0x2000u


#endif  // DJINTERP_TEXT_CSS_CODES_HPP
