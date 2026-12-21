/*******************************************************************************
* djinterp [utility]                                                  document.h
*
* One object to build a document tree into and then print: a writer, print
* options and a policy, with the format carried by the policy.
*   This is the C++ DDocument (cpp/util/document/document.hpp) in C, and,
* from document_format_policy.hpp, make_print_policy and
* make_boxed_document. A suite holds the two to one text, stream and file
* for the same document.
*   The policy is chosen at run time, as DDocument<DBoxedPrintPolicy>'s is;
* the C++'s compile-time choice has no C form. Building is the same whatever
* the policy: it is read only when the document is printed.
*   A FORMAT gives a policy only for XML, as make_print_policy's does; every
* other format, HTML included, gives none, and a document for it is not
* made.
*   EVERY DESTINATION SAYS WHETHER THE DOCUMENT ARRIVED: each returns 1 only
* when every byte reached it, and a file only when it closed too.
*
* HOW TO USE
* ----------
*   Start a struct dj_doc_document with d_doc_document_init and a policy, or
* d_doc_document_init_for and a format; make its root with
* d_doc_document_root and build through the cursor; set options with
* d_doc_document_pretty, d_doc_document_indent or d_doc_document_set_options;
* print with d_doc_document_to_string, d_doc_document_to_sink or
* d_doc_document_to_file; end with d_doc_document_free.
*
* OPTIONS
* -------
*   The policy; the indent, line end and pretty flag.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/util/document/document.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.11
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE DOCUMENT
    ------------
    1.  dj_doc_document
    2.  d_doc_document_init
    3.  d_doc_document_free
    4.  d_doc_document_root
    5.  d_doc_document_at
    6.  d_doc_document_writer
2.  OPTIONS
    -------
    1.  d_doc_document_pretty
    2.  d_doc_document_indent
    3.  d_doc_document_set_options
    4.  d_doc_document_options
3.  DESTINATIONS
    ------------
    1.  d_doc_document_to_string
    2.  d_doc_document_to_sink
    3.  d_doc_document_to_file
4.  FORMATS
    -------
    1.  d_doc_print_policy_for
    2.  d_doc_document_init_for
*/

#ifndef DJINTERP_C_UTIL_DOCUMENT_H
#define DJINTERP_C_UTIL_DOCUMENT_H 1

// djinterp
#include "../../djinterp.h"      // framework root
#include "../../dstring.h"       // dj_string
#include "./document_printer.h"  // dj_doc_print_options, dj_doc_print_policy
#include "./document_writer.h"   // dj_doc_writer, dj_doc_cursor
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // int32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  THE DOCUMENT
//==============================================================================

// 1.1    dj_doc_document
//------------------------------------------------------------------------------
// dj_doc_document
//   struct: DDocument: the writer; the options, whose indent and line end
// point at the document's own copies; those copies, owned; and the policy,
// borrowed.
struct dj_doc_document
{
    struct dj_doc_writer              writer;
    struct dj_doc_print_options       options;
    char*                             indent;
    char*                             newline;
    const struct dj_doc_print_policy* policy;
};

// 1.2    d_doc_document_init
//------------------------------------------------------------------------------
/**
 * @brief Starts a document with no nodes, the default options and a policy;
 *        it cannot fail.
 *
 * @param[out] _document  the document.
 * @param[in]  _policy    the policy, or NULL for XML's; it must outlive the
 *                        document.
 */
void
d_doc_document_init(
    struct dj_doc_document*           _document,
    const struct dj_doc_print_policy* _policy
);

// 1.3    d_doc_document_free
//------------------------------------------------------------------------------
/**
 * @brief Releases the document's nodes and strings, and zeroes it; it cannot
 *        fail.
 *
 * @param[in,out] _document  the document, or NULL.
 */
void
d_doc_document_free(
    struct dj_doc_document* _document
);

// 1.4    d_doc_document_root
//------------------------------------------------------------------------------
/**
 * @brief root: d_doc_writer_root on the document's writer.
 *
 * @param[in,out] _document  the document.
 * @param[in]     _name      the root's name, or NULL for an empty one.
 * @param[out]    _cursor    a cursor on it, or NULL.
 *
 * @return as d_doc_writer_root.
 */
int32_t
d_doc_document_root(
    struct dj_doc_document* _document,
    const char*             _name,
    struct dj_doc_cursor*   _cursor
);

// 1.5    d_doc_document_at
//------------------------------------------------------------------------------
/**
 * @brief at: a cursor on a node by its index; it cannot fail.
 *
 * @param[in] _document  the document.
 * @param[in] _index     the index.
 *
 * @return the cursor, on no node when the document is NULL.
 */
struct dj_doc_cursor
d_doc_document_at(
    struct dj_doc_document* _document,
    dj_index                _index
);

// 1.6    d_doc_document_writer
//------------------------------------------------------------------------------
/**
 * @brief writer: the document's writer, to read; it cannot fail.
 *
 * @param[in] _document  the document, or NULL.
 *
 * @return the writer, or NULL.
 */
const struct dj_doc_writer*
d_doc_document_writer(
    const struct dj_doc_document* _document
);


//==============================================================================
// 2.  OPTIONS
//==============================================================================

// 2.1    d_doc_document_pretty
//------------------------------------------------------------------------------
/**
 * @brief pretty: whether to indent and end lines; it cannot fail.
 *
 * @param[in,out] _document  the document, or NULL.
 * @param[in]     _pretty    1 or 0.
 */
void
d_doc_document_pretty(
    struct dj_doc_document* _document,
    int32_t                 _pretty
);

// 2.2    d_doc_document_indent
//------------------------------------------------------------------------------
/**
 * @brief indent: a level's indent, copied.
 *
 * @param[in,out] _document  the document.
 * @param[in]     _indent    the indent, or NULL for an empty one.
 *
 * @return 1, or 0 when the document is null or memory could not be had, in
 *         which case the indent is as it was.
 */
int32_t
d_doc_document_indent(
    struct dj_doc_document* _document,
    const char*             _indent
);

// 2.3    d_doc_document_set_options
//------------------------------------------------------------------------------
/**
 * @brief set_options: every option at once, the strings copied.
 *
 * @param[in,out] _document  the document.
 * @param[in]     _options   the options.
 *
 * @return 1, or 0 when a pointer is null or memory could not be had, in
 *         which case the options are as they were.
 */
int32_t
d_doc_document_set_options(
    struct dj_doc_document*            _document,
    const struct dj_doc_print_options* _options
);

// 2.4    d_doc_document_options
//------------------------------------------------------------------------------
/**
 * @brief options: the document's options, to read; it cannot fail.
 *
 * @param[in] _document  the document, or NULL.
 *
 * @return the options, or NULL.
 */
const struct dj_doc_print_options*
d_doc_document_options(
    const struct dj_doc_document* _document
);


//==============================================================================
// 3.  DESTINATIONS
//==============================================================================

// 3.1    d_doc_document_to_string
//------------------------------------------------------------------------------
/**
 * @brief to_string: the root printed under the document's policy and
 *        options, appended to a string.
 *
 * @param[in]     _document  the document.
 * @param[in,out] _out       the string.
 *
 * @return as d_doc_print; 0 too for a document with no root.
 */
int32_t
d_doc_document_to_string(
    const struct dj_doc_document* _document,
    struct dj_string*             _out
);

// 3.2    d_doc_document_to_sink
//------------------------------------------------------------------------------
/**
 * @brief to_stream: the root printed into a sink.
 *
 * @param[in] _document  the document.
 * @param[in] _sink      the sink.
 *
 * @return as d_doc_document_to_string.
 */
int32_t
d_doc_document_to_sink(
    const struct dj_doc_document*   _document,
    const struct dj_doc_print_sink* _sink
);

// 3.3    d_doc_document_to_file
//------------------------------------------------------------------------------
/**
 * @brief to_file: the root printed into a file it creates or empties, then
 *        closes.
 *
 * @param[in] _document  the document.
 * @param[in] _path      the file's path.
 *
 * @return as d_doc_print_to_file.
 */
int32_t
d_doc_document_to_file(
    const struct dj_doc_document* _document,
    const char*                   _path
);


//==============================================================================
// 4.  FORMATS
//==============================================================================

// 4.1    d_doc_print_policy_for
//------------------------------------------------------------------------------
/**
 * @brief make_print_policy: the policy a format prints under; it cannot
 *        fail.
 *
 * @param[in] _format  an enum dj_doc_format.
 *
 * @return XML's policy for D_DOC_FORMAT_XML, and NULL for every other
 *         format and any number out of range.
 */
const struct dj_doc_print_policy*
d_doc_print_policy_for(
    int32_t _format
);

// 4.2    d_doc_document_init_for
//------------------------------------------------------------------------------
/**
 * @brief make_boxed_document: a document of a format's policy.
 *
 * @param[out] _document  the document.
 * @param[in]  _format    an enum dj_doc_format.
 *
 * @return 1, or 0 when the document is null or the format has no policy, in
 *         which case the document is zeroed.
 */
int32_t
d_doc_document_init_for(
    struct dj_doc_document* _document,
    int32_t                 _format
);

D_EXTERN_C_END


#endif  // DJINTERP_C_UTIL_DOCUMENT_H
