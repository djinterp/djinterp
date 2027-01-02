/*******************************************************************************
* djinterp [text]                                                 html_codes.hpp
*
* The values of html.hpp's enum, as #defines: DHtmlElementCategory. Each value
* is defined and commented here and nowhere else: html.hpp's enum takes its
* values from these names. This file includes nothing and defines nothing but
* these names, each ending in _V, so a program can take every value without the
* module, and any value works in #if.
*
* HOW TO USE
* ----------
*     #include "djinterp/cpp/text/html/html_codes.hpp"
*
*     if ((categories & D_HTML_ELEMENT_CATEGORY_HEC_VOID_V) != 0u)
*     {
*         ...
*     }
*
*   or include html.hpp, which includes this file.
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
* path:      /inc/djinterp/cpp/text/html/html_codes.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DHtmlElementCategory
    --------------------
    1.  D_HTML_ELEMENT_CATEGORY_HEC_NONE_V
    2.  D_HTML_ELEMENT_CATEGORY_HEC_VOID_V
    3.  D_HTML_ELEMENT_CATEGORY_HEC_BLOCK_V
    4.  D_HTML_ELEMENT_CATEGORY_HEC_INLINE_V
    5.  D_HTML_ELEMENT_CATEGORY_HEC_METADATA_V
    6.  D_HTML_ELEMENT_CATEGORY_HEC_FLOW_V
    7.  D_HTML_ELEMENT_CATEGORY_HEC_PHRASING_V
    8.  D_HTML_ELEMENT_CATEGORY_HEC_SECTIONING_V
    9.  D_HTML_ELEMENT_CATEGORY_HEC_HEADING_V
    10. D_HTML_ELEMENT_CATEGORY_HEC_FORM_V
    11. D_HTML_ELEMENT_CATEGORY_HEC_FORM_ASSOC_V
    12. D_HTML_ELEMENT_CATEGORY_HEC_INTERACTIVE_V
    13. D_HTML_ELEMENT_CATEGORY_HEC_EMBEDDED_V
    14. D_HTML_ELEMENT_CATEGORY_HEC_RAW_TEXT_V
    15. D_HTML_ELEMENT_CATEGORY_HEC_ESCAPABLE_RAW_V
    16. D_HTML_ELEMENT_CATEGORY_HEC_TABLE_V
    17. D_HTML_ELEMENT_CATEGORY_HEC_PALPABLE_V
*/

#ifndef DJINTERP_TEXT_HTML_CODES_HPP
#define DJINTERP_TEXT_HTML_CODES_HPP 1


//==============================================================================
// 1.  DHtmlElementCategory
//==============================================================================
// DHtmlElementCategory's values (html.hpp, 5). Each category is one bit; an
// element may be in several.

// 1.1
// D_HTML_ELEMENT_CATEGORY_HEC_NONE_V
//   value: no category.
#define D_HTML_ELEMENT_CATEGORY_HEC_NONE_V           0u

// 1.2
// D_HTML_ELEMENT_CATEGORY_HEC_VOID_V
//   value: a void element: self-closing, no end tag.
#define D_HTML_ELEMENT_CATEGORY_HEC_VOID_V           0x1u

// 1.3
// D_HTML_ELEMENT_CATEGORY_HEC_BLOCK_V
//   value: a block-level box by default.
#define D_HTML_ELEMENT_CATEGORY_HEC_BLOCK_V          0x2u

// 1.4
// D_HTML_ELEMENT_CATEGORY_HEC_INLINE_V
//   value: an inline-level box by default.
#define D_HTML_ELEMENT_CATEGORY_HEC_INLINE_V         0x4u

// 1.5
// D_HTML_ELEMENT_CATEGORY_HEC_METADATA_V
//   value: metadata content, which belongs in <head>.
#define D_HTML_ELEMENT_CATEGORY_HEC_METADATA_V       0x8u

// 1.6
// D_HTML_ELEMENT_CATEGORY_HEC_FLOW_V
//   value: flow content.
#define D_HTML_ELEMENT_CATEGORY_HEC_FLOW_V           0x10u

// 1.7
// D_HTML_ELEMENT_CATEGORY_HEC_PHRASING_V
//   value: phrasing content.
#define D_HTML_ELEMENT_CATEGORY_HEC_PHRASING_V       0x20u

// 1.8
// D_HTML_ELEMENT_CATEGORY_HEC_SECTIONING_V
//   value: a sectioning element or root.
#define D_HTML_ELEMENT_CATEGORY_HEC_SECTIONING_V     0x40u

// 1.9
// D_HTML_ELEMENT_CATEGORY_HEC_HEADING_V
//   value: heading content: h1 to h6, and hgroup.
#define D_HTML_ELEMENT_CATEGORY_HEC_HEADING_V        0x80u

// 1.10
// D_HTML_ELEMENT_CATEGORY_HEC_FORM_V
//   value: the form element itself.
#define D_HTML_ELEMENT_CATEGORY_HEC_FORM_V           0x100u

// 1.11
// D_HTML_ELEMENT_CATEGORY_HEC_FORM_ASSOC_V
//   value: a form-associated element.
#define D_HTML_ELEMENT_CATEGORY_HEC_FORM_ASSOC_V     0x200u

// 1.12
// D_HTML_ELEMENT_CATEGORY_HEC_INTERACTIVE_V
//   value: interactive content.
#define D_HTML_ELEMENT_CATEGORY_HEC_INTERACTIVE_V    0x400u

// 1.13
// D_HTML_ELEMENT_CATEGORY_HEC_EMBEDDED_V
//   value: embedded content: images, video and the like.
#define D_HTML_ELEMENT_CATEGORY_HEC_EMBEDDED_V       0x800u

// 1.14
// D_HTML_ELEMENT_CATEGORY_HEC_RAW_TEXT_V
//   value: a raw text element: <script>, <style>.
#define D_HTML_ELEMENT_CATEGORY_HEC_RAW_TEXT_V       0x1000u

// 1.15
// D_HTML_ELEMENT_CATEGORY_HEC_ESCAPABLE_RAW_V
//   value: an escapable raw text element: <textarea>, <title>.
#define D_HTML_ELEMENT_CATEGORY_HEC_ESCAPABLE_RAW_V  0x2000u

// 1.16
// D_HTML_ELEMENT_CATEGORY_HEC_TABLE_V
//   value: a table element.
#define D_HTML_ELEMENT_CATEGORY_HEC_TABLE_V          0x4000u

// 1.17
// D_HTML_ELEMENT_CATEGORY_HEC_PALPABLE_V
//   value: palpable content.
#define D_HTML_ELEMENT_CATEGORY_HEC_PALPABLE_V       0x8000u


#endif  // DJINTERP_TEXT_HTML_CODES_HPP
