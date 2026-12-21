/*******************************************************************************
* djinterp [text]                                         cfg_ostream_template.h
*
* Configuration for the template engine that writes onto an output stream: how
* deep its conditional blocks may nest, and what JSON and XML do with text that
* isn't valid UTF-8.
*   The engine is otherwise configuration-free: it allocates nothing, and its
* operations go into the caller's array.
*
*   targets:  c/text/ostream_template.c -> D_CFG_OSTREAM_TEMPLATE_DEPTH,
*                                          D_CFG_OSTREAM_TEMPLATE_UTF8
*   requires: cfg_common.h (helpers, D_CFG_NORM, D_CFG_IS_INT_LITERAL)
*
*   The depth is a knob, not an option. It sizes the compiler's stack of open
* blocks, an array on the C stack, so it is fixed when the engine is built. A
* program that wants a shallower limit for one template need not rebuild:
* nesting is checked as the template compiles, and a template that nests too
* deeply is refused with its offset (D_OSTREAM_TEMPLATE_NESTING).
*   The UTF-8 knob is only the default. A stream chooses for everything written
* onto it (d_ostream_set_utf8), and a value for itself ("!json!refuse",
* "!json!replace"), the value's choice winning: a log can replace on its stream
* and still refuse one field that must be exact.
*
* HOW TO USE
* ----------
*   Define a knob before the first header that reads it is included, or on the
* compiler's command line: -DD_CFG_OSTREAM_TEMPLATE_DEPTH=8, say. Each is
* checked here, and a value out of range stops the build with its #error.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. Nesting is checked as
* each template compiles, and a stream (d_ostream_set_utf8) or a value
* ("!json!refuse") chooses over the UTF-8 knob.
*
* CONFIGURATION
* -------------
*   D_CFG_OSTREAM_TEMPLATE_DEPTH, how deep blocks may nest, 1 to 255 (16);
* D_CFG_OSTREAM_TEMPLATE_UTF8, D_CFG_OSTREAM_TEMPLATE_UTF8_REPLACE, the default,
* or D_CFG_OSTREAM_TEMPLATE_UTF8_REFUSE.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/config/c/text/cfg_ostream_template.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.28
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  KNOBS
    -----
    1.  Templates
         1.  D_CFG_OSTREAM_TEMPLATE_DEPTH
    2.  Text
         1.  D_CFG_OSTREAM_TEMPLATE_UTF8_REPLACE
             D_CFG_OSTREAM_TEMPLATE_UTF8_REFUSE
         2.  D_CFG_OSTREAM_TEMPLATE_UTF8
2.  VALIDATION
    ----------
    1.  Literals and ranges
*/

#ifndef DJINTERP_CONFIG_C_TEXT_CFG_OSTREAM_TEMPLATE_H
#define DJINTERP_CONFIG_C_TEXT_CFG_OSTREAM_TEMPLATE_H 1

// djinterp
#include "../../cfg_common.h"  // the root, first: overrides, D_CFG_NORM,
                               // D_CFG_IS_INT_LITERAL


//==============================================================================
// 1.  KNOBS
//==============================================================================

// 1.1    Templates
//------------------------------------------------------------------------------
// 1.1.1
// D_CFG_OSTREAM_TEMPLATE_DEPTH
//   knob: how deep a template's {?...} and {^...} blocks may nest. The
// compiler keeps one slot per open block on its stack, so this bounds that
// stack; a deeper template is refused as D_OSTREAM_TEMPLATE_NESTING. 1 to 255.
#ifndef D_CFG_OSTREAM_TEMPLATE_DEPTH
    #define D_CFG_OSTREAM_TEMPLATE_DEPTH 16
#endif  // D_CFG_OSTREAM_TEMPLATE_DEPTH

// 1.2    Text
//------------------------------------------------------------------------------
// 1.2.1
// D_CFG_OSTREAM_TEMPLATE_UTF8_REPLACE, D_CFG_OSTREAM_TEMPLATE_UTF8_REFUSE
//   constant: the selectors of D_CFG_OSTREAM_TEMPLATE_UTF8.

// D_CFG_OSTREAM_TEMPLATE_UTF8_REPLACE
//   constant: D_CFG_OSTREAM_TEMPLATE_UTF8 replaces invalid UTF-8.
#define D_CFG_OSTREAM_TEMPLATE_UTF8_REPLACE 0

// D_CFG_OSTREAM_TEMPLATE_UTF8_REFUSE
//   constant: D_CFG_OSTREAM_TEMPLATE_UTF8 refuses invalid UTF-8.
#define D_CFG_OSTREAM_TEMPLATE_UTF8_REFUSE  1

// 1.2.2
// D_CFG_OSTREAM_TEMPLATE_UTF8
//   knob: what the JSON and XML conversions do with text that isn't valid
// UTF-8 (RFC 3629: no overlong forms, no surrogates, nothing past U+10FFFF),
// which neither format can carry.
//   REPLACE writes U+FFFD for each maximal invalid run, as Unicode
// recommends, so "x\xFF\xC3y" is "x\uFFFD\uFFFDy" as UTF-8: the value is
// written, and the reader is told something was lost.
//   REFUSE writes nothing of the value, and fails the stream with
// D_OSTREAM_INVALID and EILSEQ.
//   Other conversions, and raw text, pass every byte through. This is the
// default where neither the value nor its stream chooses.
#ifndef D_CFG_OSTREAM_TEMPLATE_UTF8
    #define D_CFG_OSTREAM_TEMPLATE_UTF8 D_CFG_OSTREAM_TEMPLATE_UTF8_REPLACE
#endif  // D_CFG_OSTREAM_TEMPLATE_UTF8


//==============================================================================
// 2.  VALIDATION
//==============================================================================

// 2.1    Literals and ranges
//------------------------------------------------------------------------------
#if ( ((D_CFG_OSTREAM_TEMPLATE_DEPTH + 0) < 1) ||                              \
      ((D_CFG_OSTREAM_TEMPLATE_DEPTH + 0) > 255) )
    #error "D_CFG_OSTREAM_TEMPLATE_DEPTH must be from 1 to 255"
#endif

#if !D_CFG_IS_INT_LITERAL(D_CFG_OSTREAM_TEMPLATE_UTF8)
    #error "D_CFG_OSTREAM_TEMPLATE_UTF8 must name one of its values"
#endif

#if ( (D_CFG_NORM(D_CFG_OSTREAM_TEMPLATE_UTF8) !=                              \
       D_CFG_OSTREAM_TEMPLATE_UTF8_REPLACE) &&                                 \
      (D_CFG_NORM(D_CFG_OSTREAM_TEMPLATE_UTF8) !=                              \
       D_CFG_OSTREAM_TEMPLATE_UTF8_REFUSE) )
    #error "D_CFG_OSTREAM_TEMPLATE_UTF8 must be _REPLACE or _REFUSE"
#endif


#endif  // DJINTERP_CONFIG_C_TEXT_CFG_OSTREAM_TEMPLATE_H
