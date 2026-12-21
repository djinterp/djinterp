/*******************************************************************************
* djinterp [utility]                                          document_printer.h
*
* Prints a document tree (document_writer.h) as markup, indented or not,
* into any sink: a string, a FILE, or a caller's.
*   This is the C++ DDocumentPrinter, DPrintOptions, DXmlPrintPolicy and the
* functions over them (cpp/text/printer.hpp), and DHtmlPrintPolicy
* (cpp/text/html/html_printer.hpp), in C, over this tree alone where the C++
* reads any tree that has the XML node protocol. A suite holds the two to one
* text for the same tree, options and policy.
*   WHAT DOES NOT VARY lives here: the walk, indentation and line ends. A
* text node is its escaped text on its own line; a comment is `<!--text-->`
* and CDATA `<![CDATA[text]]>`, unescaped; any other kind is an element:
* its name and attributes, values escaped, then its children one level
* deeper, or its escaped text when it has no children, or nothing. A node's
* text is ignored when it has children.
*   WHAT VARIES is a POLICY's: how text and attribute values are escaped, and
* an element's form: PAIRED (`<a></a>` when empty), SELF_CLOSING (`<a/>`) or
* VOIDLIKE (`<a ...>` alone, its content dropped). The XML policy escapes
* `&`, `<` and `>`, and `"` in values, and closes an empty element itself;
* the HTML policy escapes alike, and writes HTML's void elements (br, img,
* meta and the rest) as void and every other element paired. A policy is a
* table of functions, so it is chosen at run time, as DBoxedPrintPolicy is.
*   A SINK takes bytes. The printer stops at the first write that fails, and
* says so.
*
* HOW TO USE
* ----------
*   Print a node with d_doc_print into a sink, or d_doc_print_to_string or
* d_doc_print_to_file; give options from d_doc_print_options_init, and a
* policy, d_doc_print_policy_xml's, d_doc_print_policy_html's or your own.
*
* OPTIONS
* -------
*   The indent of a level, the line end, and whether to indent and break
* lines at all; the policy.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/util/document/document_printer.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.11
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SINKS
    -----
    1.  dj_doc_print_sink
    2.  d_doc_print_string_sink
    3.  d_doc_print_file_sink
2.  POLICIES
    --------
    1.  dj_doc_element_form
    2.  dj_doc_print_policy
    3.  d_doc_print_policy_xml
    4.  d_doc_print_policy_html
    5.  d_doc_html_is_void_element
3.  OPTIONS
    -------
    1.  D_DOC_PRINT_DEFAULT_INDENT
    2.  dj_doc_print_options
    3.  d_doc_print_options_init
4.  PRINTING
    --------
    1.  d_doc_print
    2.  d_doc_print_to_string
    3.  d_doc_print_to_file
*/

#ifndef DJINTERP_C_UTIL_DOCUMENT_PRINTER_H
#define DJINTERP_C_UTIL_DOCUMENT_PRINTER_H 1

// std
#include <stddef.h>  // size_t
#include <stdio.h>   // FILE
// djinterp
#include "../../djinterp.h"     // framework root
#include "../../dstring.h"      // dj_string
#include "./document_writer.h"  // dj_doc_writer
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // int32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  SINKS
//==============================================================================

// 1.1    dj_doc_print_sink
//------------------------------------------------------------------------------
// dj_doc_print_sink
//   struct: where printed bytes go: what writes them, 1, or 0 when they did
// not all arrive, and what it is given.
struct dj_doc_print_sink
{
    int32_t (*write)(void*       _context,
                     const char* _data,
                     size_t      _length);
    void*   context;
};

// 1.2    d_doc_print_string_sink
//------------------------------------------------------------------------------
/**
 * @brief DStringSink: a sink that appends to a string; it cannot fail.
 *
 * @param[in,out] _out  the string; it must outlive the sink.
 *
 * @return the sink.
 */
struct dj_doc_print_sink
d_doc_print_string_sink(
    struct dj_string* _out
);

// 1.3    d_doc_print_file_sink
//------------------------------------------------------------------------------
/**
 * @brief A sink that writes to an open stream; it cannot fail.
 *
 * @param[in] _file  the stream; it must outlive the sink.
 *
 * @return the sink.
 */
struct dj_doc_print_sink
d_doc_print_file_sink(
    FILE* _file
);


//==============================================================================
// 2.  POLICIES
//==============================================================================

// 2.1    dj_doc_element_form
//------------------------------------------------------------------------------
// dj_doc_element_form
//   enum: DElementForm: how an element is written.
enum dj_doc_element_form
{
    D_DOC_FORM_PAIRED       = 0,  // an open and a close tag
    D_DOC_FORM_SELF_CLOSING = 1,  // `<name/>` when empty
    D_DOC_FORM_VOIDLIKE     = 2   // the open tag alone, content dropped
};

// 2.2    dj_doc_print_policy
//------------------------------------------------------------------------------
// dj_doc_print_policy
//   struct: a print policy: what writes text escaped, and an attribute's
// value escaped, into a sink, 1, or 0 when a write failed; what gives an
// element's form from its name and whether it is empty; and what they are
// given.
struct dj_doc_print_policy
{
    int32_t (*escape_text)(const void*                     _context,
                           const char*                     _text,
                           size_t                          _length,
                           const struct dj_doc_print_sink* _sink);
    int32_t (*escape_attribute)(const void*                     _context,
                                const char*                     _value,
                                size_t                          _length,
                                const struct dj_doc_print_sink* _sink);
    int32_t (*form_of)(const void* _context,
                       const char* _name,
                       int32_t     _is_empty);
    const void* context;
};

// 2.3    d_doc_print_policy_xml
//------------------------------------------------------------------------------
/**
 * @brief xml_policy: XML's rules; it cannot fail.
 *
 * @return the policy, which lasts the program.
 */
const struct dj_doc_print_policy*
d_doc_print_policy_xml(
    void
);

// 2.4    d_doc_print_policy_html
//------------------------------------------------------------------------------
/**
 * @brief html_policy: HTML's rules; it cannot fail.
 *
 * @return the policy, which lasts the program.
 */
const struct dj_doc_print_policy*
d_doc_print_policy_html(
    void
);

// 2.5    d_doc_html_is_void_element
//------------------------------------------------------------------------------
/**
 * @brief is_void_element_name: whether a lowercase name is one of HTML's
 *        void elements; it cannot fail.
 *
 * @param[in] _name  the name, or NULL.
 *
 * @return 1 or 0.
 */
int32_t
d_doc_html_is_void_element(
    const char* _name
);


//==============================================================================
// 3.  OPTIONS
//==============================================================================

// 3.1    D_DOC_PRINT_DEFAULT_INDENT
//------------------------------------------------------------------------------
// D_DOC_PRINT_DEFAULT_INDENT
//   constant: a level's indent by default, D_XML_DEFAULT_INDENT's default.
#define D_DOC_PRINT_DEFAULT_INDENT "  "

// 3.2    dj_doc_print_options
//------------------------------------------------------------------------------
// dj_doc_print_options
//   struct: DPrintOptions: a level's indent and the line end, borrowed, NULL
// being empty; and whether to indent and end lines at all.
struct dj_doc_print_options
{
    const char* indent;
    const char* newline;
    int32_t     pretty;
};

// 3.3    d_doc_print_options_init
//------------------------------------------------------------------------------
/**
 * @brief The defaults: two spaces, "\n", pretty; it cannot fail.
 *
 * @param[out] _options  the options.
 */
void
d_doc_print_options_init(
    struct dj_doc_print_options* _options
);


//==============================================================================
// 4.  PRINTING
//==============================================================================

// 4.1    d_doc_print
//------------------------------------------------------------------------------
/**
 * @brief print: writes a node, and everything under it, into a sink.
 *
 * @param[in] _writer   the tree.
 * @param[in] _node     the node's index; 0 is the root.
 * @param[in] _options  the options, or NULL for the defaults.
 * @param[in] _policy   the policy, or NULL for XML's.
 * @param[in] _sink     the sink.
 *
 * @return 1, or 0 when a pointer is null, the node is out of range or a
 *         write failed; printing stops at the failure.
 */
int32_t
d_doc_print(
    const struct dj_doc_writer*        _writer,
    dj_index                           _node,
    const struct dj_doc_print_options* _options,
    const struct dj_doc_print_policy*  _policy,
    const struct dj_doc_print_sink*    _sink
);

// 4.2    d_doc_print_to_string
//------------------------------------------------------------------------------
/**
 * @brief render: d_doc_print, appending to a string.
 *
 * @param[in]     _writer   the tree.
 * @param[in]     _node     the node's index.
 * @param[in]     _options  the options, or NULL for the defaults.
 * @param[in]     _policy   the policy, or NULL for XML's.
 * @param[in,out] _out      the string.
 *
 * @return as d_doc_print.
 */
int32_t
d_doc_print_to_string(
    const struct dj_doc_writer*        _writer,
    dj_index                           _node,
    const struct dj_doc_print_options* _options,
    const struct dj_doc_print_policy*  _policy,
    struct dj_string*                  _out
);

// 4.3    d_doc_print_to_file
//------------------------------------------------------------------------------
/**
 * @brief print_document_to_file: d_doc_print into a file it creates or
 *        empties, then closes.
 *
 * @param[in] _writer   the tree.
 * @param[in] _node     the node's index.
 * @param[in] _path     the file's path.
 * @param[in] _options  the options, or NULL for the defaults.
 * @param[in] _policy   the policy, or NULL for XML's.
 *
 * @return 1 when every byte reached the file and it closed, else 0.
 */
int32_t
d_doc_print_to_file(
    const struct dj_doc_writer*        _writer,
    dj_index                           _node,
    const char*                        _path,
    const struct dj_doc_print_options* _options,
    const struct dj_doc_print_policy*  _policy
);

D_EXTERN_C_END


#endif  // DJINTERP_C_UTIL_DOCUMENT_PRINTER_H
