/*******************************************************************************
* djinterp [text]                                                 less_codes.hpp
*
* The values of less.hpp's enums, as #defines: DLessImportOption and
* DLessRuleCategory. Each value is defined and commented here and nowhere else:
* less.hpp's enums take their values from these names. This file includes
* nothing and defines nothing but these names, each ending in _V, so a program
* can take every value without the module, and any value works in #if.
*
* HOW TO USE
* ----------
*     #include "djinterp/cpp/text/css/less/less_codes.hpp"
*
*     if ((options & D_LESS_IMPORT_OPTION_LIO_REFERENCE_V) != 0u)
*     {
*         ...
*     }
*
*   or include less.hpp, which includes this file.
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
* path:      /inc/djinterp/cpp/text/css/less/less_codes.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DLessImportOption
    -----------------
    1.  D_LESS_IMPORT_OPTION_LIO_NONE_V
    2.  D_LESS_IMPORT_OPTION_LIO_REFERENCE_V
    3.  D_LESS_IMPORT_OPTION_LIO_INLINE_V
    4.  D_LESS_IMPORT_OPTION_LIO_LESS_V
    5.  D_LESS_IMPORT_OPTION_LIO_CSS_V
    6.  D_LESS_IMPORT_OPTION_LIO_ONCE_V
    7.  D_LESS_IMPORT_OPTION_LIO_MULTIPLE_V
    8.  D_LESS_IMPORT_OPTION_LIO_OPTIONAL_V
2.  DLessRuleCategory
    -----------------
    1.  D_LESS_RULE_CATEGORY_LRC_NONE_V
    2.  D_LESS_RULE_CATEGORY_LRC_DECLARATION_V
    3.  D_LESS_RULE_CATEGORY_LRC_MIXIN_V
    4.  D_LESS_RULE_CATEGORY_LRC_INVOCATION_V
    5.  D_LESS_RULE_CATEGORY_LRC_EXTENSION_V
    6.  D_LESS_RULE_CATEGORY_LRC_GUARD_V
    7.  D_LESS_RULE_CATEGORY_LRC_IMPORT_V
    8.  D_LESS_RULE_CATEGORY_LRC_NAMESPACE_V
    9.  D_LESS_RULE_CATEGORY_LRC_INTERPOLATION_V
    10. D_LESS_RULE_CATEGORY_LRC_DETACHED_V
    11. D_LESS_RULE_CATEGORY_LRC_GROUPING_V
    12. D_LESS_RULE_CATEGORY_LRC_PROPERTY_REF_V
*/

#ifndef DJINTERP_TEXT_CSS_LESS_CODES_HPP
#define DJINTERP_TEXT_CSS_LESS_CODES_HPP 1


//==============================================================================
// 1.  DLessImportOption
//==============================================================================
// DLessImportOption's values (less.hpp, 5). Less's @import options, a bit each;
// several may combine.

// 1.1
// D_LESS_IMPORT_OPTION_LIO_NONE_V
//   value: no option.
#define D_LESS_IMPORT_OPTION_LIO_NONE_V       0u

// 1.2
// D_LESS_IMPORT_OPTION_LIO_REFERENCE_V
//   value: (reference): import without emitting.
#define D_LESS_IMPORT_OPTION_LIO_REFERENCE_V  0x1u

// 1.3
// D_LESS_IMPORT_OPTION_LIO_INLINE_V
//   value: (inline): copy the raw content.
#define D_LESS_IMPORT_OPTION_LIO_INLINE_V     0x2u

// 1.4
// D_LESS_IMPORT_OPTION_LIO_LESS_V
//   value: (less): parse as Less, whatever the extension.
#define D_LESS_IMPORT_OPTION_LIO_LESS_V       0x4u

// 1.5
// D_LESS_IMPORT_OPTION_LIO_CSS_V
//   value: (css): emit the import unchanged.
#define D_LESS_IMPORT_OPTION_LIO_CSS_V        0x8u

// 1.6
// D_LESS_IMPORT_OPTION_LIO_ONCE_V
//   value: (once): import a file once, the default.
#define D_LESS_IMPORT_OPTION_LIO_ONCE_V       0x10u

// 1.7
// D_LESS_IMPORT_OPTION_LIO_MULTIPLE_V
//   value: (multiple): import it again each time.
#define D_LESS_IMPORT_OPTION_LIO_MULTIPLE_V   0x20u

// 1.8
// D_LESS_IMPORT_OPTION_LIO_OPTIONAL_V
//   value: (optional): skip a file that is missing.
#define D_LESS_IMPORT_OPTION_LIO_OPTIONAL_V   0x40u


//==============================================================================
// 2.  DLessRuleCategory
//==============================================================================
// DLessRuleCategory's values (less.hpp, 6). Each category is one bit; a rule
// kind may be in several.

// 2.1
// D_LESS_RULE_CATEGORY_LRC_NONE_V
//   value: no category.
#define D_LESS_RULE_CATEGORY_LRC_NONE_V           0u

// 2.2
// D_LESS_RULE_CATEGORY_LRC_DECLARATION_V
//   value: a declaration: of a variable or a mixin.
#define D_LESS_RULE_CATEGORY_LRC_DECLARATION_V    0x1u

// 2.3
// D_LESS_RULE_CATEGORY_LRC_MIXIN_V
//   value: mixin-related: a definition or a call.
#define D_LESS_RULE_CATEGORY_LRC_MIXIN_V          0x2u

// 2.4
// D_LESS_RULE_CATEGORY_LRC_INVOCATION_V
//   value: a mixin call.
#define D_LESS_RULE_CATEGORY_LRC_INVOCATION_V     0x4u

// 2.5
// D_LESS_RULE_CATEGORY_LRC_EXTENSION_V
//   value: :extend(...).
#define D_LESS_RULE_CATEGORY_LRC_EXTENSION_V      0x8u

// 2.6
// D_LESS_RULE_CATEGORY_LRC_GUARD_V
//   value: a when clause, a guard.
#define D_LESS_RULE_CATEGORY_LRC_GUARD_V          0x10u

// 2.7
// D_LESS_RULE_CATEGORY_LRC_IMPORT_V
//   value: @import or @plugin.
#define D_LESS_RULE_CATEGORY_LRC_IMPORT_V         0x20u

// 2.8
// D_LESS_RULE_CATEGORY_LRC_NAMESPACE_V
//   value: a #ns { ... } scope.
#define D_LESS_RULE_CATEGORY_LRC_NAMESPACE_V      0x40u

// 2.9
// D_LESS_RULE_CATEGORY_LRC_INTERPOLATION_V
//   value: @{name} inside a selector or a property.
#define D_LESS_RULE_CATEGORY_LRC_INTERPOLATION_V  0x80u

// 2.10
// D_LESS_RULE_CATEGORY_LRC_DETACHED_V
//   value: a detached ruleset's declaration or call.
#define D_LESS_RULE_CATEGORY_LRC_DETACHED_V       0x100u

// 2.11
// D_LESS_RULE_CATEGORY_LRC_GROUPING_V
//   value: a rule that hosts nested rules.
#define D_LESS_RULE_CATEGORY_LRC_GROUPING_V       0x200u

// 2.12
// D_LESS_RULE_CATEGORY_LRC_PROPERTY_REF_V
//   value: a $name property reference.
#define D_LESS_RULE_CATEGORY_LRC_PROPERTY_REF_V   0x400u


#endif  // DJINTERP_TEXT_CSS_LESS_CODES_HPP
