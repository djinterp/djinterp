/*******************************************************************************
* djinterp [text]                                            cfg_text_template.h
*
* Configuration for text templates (c/text/text_template.h): the four values a
* new template starts with, and the first size of str_interp's table.
*   Each is a default only. A template sets its own markers with
* d_text_template_set_markers and its own depth with
* d_text_template_set_max_depth; its binding array, and an interpolation
* context's table, grow past their first size as bindings and names are
* added, so the two sizes are hints, not limits.
*
*   targets:  c/text/text_template.h -> D_TEXT_TEMPLATE_DEFAULT_*
*             c/text/str_interp.c
*   requires: cfg_common.h (helpers)
*
* HOW TO USE
* ----------
*   Define a knob before the first header that reads it is included, or on the
* compiler's command line: -DD_CFG_TEXT_TEMPLATE_PREFIX='"{{"' and
* -DD_CFG_TEXT_TEMPLATE_SUFFIX='"}}"' give every new template the braces.
* Each number is checked here, and one out of range stops the build with its
* #error; a marker is checked where the template is built.
*
* OPTIONS
* -------
*   d_text_template_set_markers and d_text_template_set_max_depth, per
* template; d_text_template_new_with_markers, at creation.
*
* CONFIGURATION
* -------------
*   D_CFG_TEXT_TEMPLATE_DEPTH, 1 to 1024 (16); D_CFG_TEXT_TEMPLATE_CAPACITY, 1
* to 65536 (8); D_CFG_TEXT_TEMPLATE_PREFIX and D_CFG_TEXT_TEMPLATE_SUFFIX,
* string literals of at least one character ("%" and "%");
* D_CFG_STR_INTERP_CAPACITY, 1 to 65536 (8).
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/config/c/text/cfg_text_template.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.06
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  KNOBS
    -----
    1.  Templates
         1.  D_CFG_TEXT_TEMPLATE_DEPTH
         2.  D_CFG_TEXT_TEMPLATE_CAPACITY
         3.  D_CFG_TEXT_TEMPLATE_PREFIX
         4.  D_CFG_TEXT_TEMPLATE_SUFFIX
    2.  Interpolation contexts
         1.  D_CFG_STR_INTERP_CAPACITY
2.  VALIDATION
    ----------
    1.  Ranges
*/

#ifndef DJINTERP_CONFIG_C_TEXT_CFG_TEXT_TEMPLATE_H
#define DJINTERP_CONFIG_C_TEXT_CFG_TEXT_TEMPLATE_H 1

// djinterp
#include "../../cfg_common.h"  // the root, first: overrides, D_CFG_NORM


//==============================================================================
// 1.  KNOBS
//==============================================================================

// 1.1    Templates
//------------------------------------------------------------------------------
// 1.1.1
// D_CFG_TEXT_TEMPLATE_DEPTH
//   knob: a new template's limit on nested expansion, shared by every way of
// nesting - template, function and list bindings. 1 to 1024; 16 by default.
#ifndef D_CFG_TEXT_TEMPLATE_DEPTH
    #define D_CFG_TEXT_TEMPLATE_DEPTH 16
#endif  // D_CFG_TEXT_TEMPLATE_DEPTH

// 1.1.2
// D_CFG_TEXT_TEMPLATE_CAPACITY
//   knob: the slots a new template's binding array starts with; it doubles as
// it fills. 1 to 65536; 8 by default.
#ifndef D_CFG_TEXT_TEMPLATE_CAPACITY
    #define D_CFG_TEXT_TEMPLATE_CAPACITY 8
#endif  // D_CFG_TEXT_TEMPLATE_CAPACITY

// 1.1.3
// D_CFG_TEXT_TEMPLATE_PREFIX
//   knob: a new template's prefix marker, a string literal of at least one
// character; "%" by default.
#ifndef D_CFG_TEXT_TEMPLATE_PREFIX
    #define D_CFG_TEXT_TEMPLATE_PREFIX "%"
#endif  // D_CFG_TEXT_TEMPLATE_PREFIX

// 1.1.4
// D_CFG_TEXT_TEMPLATE_SUFFIX
//   knob: a new template's suffix marker, a string literal of at least one
// character; "%" by default.
#ifndef D_CFG_TEXT_TEMPLATE_SUFFIX
    #define D_CFG_TEXT_TEMPLATE_SUFFIX "%"
#endif  // D_CFG_TEXT_TEMPLATE_SUFFIX

// 1.2    Interpolation contexts
//------------------------------------------------------------------------------
// 1.2.1
// D_CFG_STR_INTERP_CAPACITY
//   knob: the names a new interpolation context's table holds before it first
// grows (c/text/str_interp.h); it doubles as it fills. 1 to 65536; 8 by
// default.
#ifndef D_CFG_STR_INTERP_CAPACITY
    #define D_CFG_STR_INTERP_CAPACITY 8
#endif  // D_CFG_STR_INTERP_CAPACITY


//==============================================================================
// 2.  VALIDATION
//==============================================================================

// 2.1    Ranges
//------------------------------------------------------------------------------
#if ( (D_CFG_NORM(D_CFG_TEXT_TEMPLATE_DEPTH) < 1) ||                          \
      (D_CFG_NORM(D_CFG_TEXT_TEMPLATE_DEPTH) > 1024) )
    #error "D_CFG_TEXT_TEMPLATE_DEPTH must be from 1 to 1024"
#endif

#if ( (D_CFG_NORM(D_CFG_TEXT_TEMPLATE_CAPACITY) < 1) ||                       \
      (D_CFG_NORM(D_CFG_TEXT_TEMPLATE_CAPACITY) > 65536) )
    #error "D_CFG_TEXT_TEMPLATE_CAPACITY must be from 1 to 65536"
#endif

#if ( (D_CFG_NORM(D_CFG_STR_INTERP_CAPACITY) < 1) ||                          \
      (D_CFG_NORM(D_CFG_STR_INTERP_CAPACITY) > 65536) )
    #error "D_CFG_STR_INTERP_CAPACITY must be from 1 to 65536"
#endif


#endif  // DJINTERP_CONFIG_C_TEXT_CFG_TEXT_TEMPLATE_H
