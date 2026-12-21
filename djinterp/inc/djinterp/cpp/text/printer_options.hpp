/*******************************************************************************
* djinterp [text]                                            printer_options.hpp
*
* The pretty-printer's options: how a document node tree is laid out when it
* is printed, the same for every format (printer.hpp).
*   A SMALL TYPED STRUCT. DPrintOptions holds an indent string, a newline and
* a pretty flag, rather than a type-erased key/value bag, because the
* printer's own knobs are fixed and benefit from being checked and inlined. A
* dynamic option set (DKvPair / option_set) can fill a DPrintOptions at the
* boundary if open-ended configuration is wanted.
*   WHAT A FORMAT DECIDES IS NOT HERE. Escaping and the empty-element
* convention are the policy's (DXmlPrintPolicy and the rest, in printer.hpp);
* these options are what does not vary by format.
*
* HOW TO USE
* ----------
*     DPrintOptions options;
*     options.indent = "\t";
*     std::string xml = node_to_string(writer.document(), options);
*   A default-constructed set indents by D_XML_DEFAULT_INDENT, ends lines
* with LF and prints pretty.
*
* OPTIONS
* -------
*   DPrintOptions: indent, newline and pretty, at each call. When pretty is
* false the document is one line and indent and newline are not used.
*
* CONFIGURATION
* -------------
*   D_XML_DEFAULT_INDENT (xml/xml.hpp), the default indent, where it is
* defined before inclusion.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/text/printer_options.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  PRINT OPTIONS
    -------------
    1.  DPrintOptions
*/

#ifndef DJINTERP_TEXT_PRINTER_OPTIONS_HPP
#define DJINTERP_TEXT_PRINTER_OPTIONS_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error, as
// xml.hpp, which gives it its string type, is.
// djinterp
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../djinterp.hpp"   // framework root
#include "./xml/xml.hpp"     // DXmlString, D_XML_DEFAULT_INDENT


NS_DJINTERP


//==============================================================================
// 1.  PRINT OPTIONS
//==============================================================================

// 1.1    DPrintOptions
//------------------------------------------------------------------------------
// DPrintOptions
//   struct: the format-agnostic rendering knobs. `indent` is the string
// emitted once per nesting level, `newline` is the line terminator, and
// `pretty` gates both - when false the document is emitted compactly on a
// single line and `indent` / `newline` are ignored.
struct DPrintOptions
{
    DXmlString indent;   // per-level indent string
    DXmlString newline;  // line terminator
    bool       pretty;   // indent + line breaks when true

    /**
     * @brief Constructs the default options: a two-space indent, LF line
     *        endings, pretty printing on.
     */
    DPrintOptions()
        : indent(D_XML_DEFAULT_INDENT),
          newline("\n"),
          pretty(true)
    {}
};

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_TEXT_PRINTER_OPTIONS_HPP
