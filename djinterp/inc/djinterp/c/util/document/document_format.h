/*******************************************************************************
* djinterp [utility]                                           document_format.h
*
* The closed catalogue of the document formats the framework writes, and how
* each is spelled, named on disk and classed.
*   This is the C++ DDocumentFormat (cpp/util/document/document_format.hpp)
* in C. The values are DDocumentFormat's, in its order, so a caller bridging
* the two tiers casts between them; the suite that holds the two to one answer
* for every value and token is what keeps that true. A custom format is not
* listed: it is a renderer of the caller's, and selects nothing here.
*   A name is the lower-case token a configuration, a log or a command line
* carries, and reading one back accepts the names and four common aliases,
* "txt", "md", "htm" and "latex", exactly and in their case: a boundary that
* folds case does so before it asks. An extension carries its leading dot, as
* a bundle appends it to a document's logical name.
*   A value outside the catalogue is named and extended as text, as the C++'s
* switch falls through to text, and is neither markup nor binary.
*
* HOW TO USE
* ----------
*   Store a format as an enum dj_doc_format. Turn a token from outside into
* one with d_doc_format_from_name, giving the format to fall back to; turn one
* into its token with d_doc_format_name and its extension with
* d_doc_format_extension. Ask d_doc_format_is_markup whether values must be
* entity-escaped, and d_doc_format_is_binary whether the bytes are opaque.
*
* OPTIONS
* -------
*   The fallback each read of a token gives.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/util/document/document_format.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.10
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  dj_doc_format
2.  SPELLINGS
    ---------
    1.  d_doc_format_is_valid
    2.  d_doc_format_name
    3.  d_doc_format_extension
    4.  d_doc_format_from_name
    5.  d_doc_format_from_name_z
3.  CLASSIFICATION
    --------------
    1.  d_doc_format_is_markup
    2.  d_doc_format_is_binary
*/

#ifndef DJINTERP_C_UTIL_DOCUMENT_FORMAT_H
#define DJINTERP_C_UTIL_DOCUMENT_FORMAT_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../djinterp.h"  // framework root
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // int32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    dj_doc_format
//------------------------------------------------------------------------------
// dj_doc_format
//   enum: a document format the framework writes. Values are
// DDocumentFormat's, in its order.
enum dj_doc_format
{
    D_DOC_FORMAT_HTML     = 0,
    D_DOC_FORMAT_MARKDOWN = 1,
    D_DOC_FORMAT_PDF      = 2,
    D_DOC_FORMAT_TEX      = 3,
    D_DOC_FORMAT_TEXT     = 4,
    D_DOC_FORMAT_WIKI     = 5,
    D_DOC_FORMAT_XML      = 6,
    D_DOC_FORMAT_COUNT    = 7
};


//==============================================================================
// 2.  SPELLINGS
//==============================================================================

// 2.1    d_doc_format_is_valid
//------------------------------------------------------------------------------
/**
 * @brief Tells whether a value names a format; it cannot fail.
 *
 * @param[in] _format  the value, as an enum dj_doc_format is stored.
 *
 * @return 1 when it is one of the seven formats, and 0 otherwise.
 */
int32_t
d_doc_format_is_valid(
    int32_t _format
);

// 2.2    d_doc_format_name
//------------------------------------------------------------------------------
/**
 * @brief Gives a format's lower-case token, which d_doc_format_from_name
 *        reads back; it cannot fail.
 *
 * @param[in] _format  the format.
 *
 * @return "html", "markdown", "pdf", "tex", "text", "wiki" or "xml"; "text"
 *         for a value outside the catalogue. The string is static.
 */
const char*
d_doc_format_name(
    int32_t _format
);

// 2.3    d_doc_format_extension
//------------------------------------------------------------------------------
/**
 * @brief Gives a format's file extension, its leading dot included; it
 *        cannot fail.
 *
 * @param[in] _format  the format.
 *
 * @return ".html", ".md", ".pdf", ".tex", ".txt", ".wiki" or ".xml"; ".txt"
 *         for a value outside the catalogue. The string is static.
 */
const char*
d_doc_format_extension(
    int32_t _format
);

// 2.4    d_doc_format_from_name
//------------------------------------------------------------------------------
/**
 * @brief Reads the format a token names: a format's name, or one of the
 *        aliases "txt", "md", "htm" and "latex", matched exactly and in its
 *        case; it cannot fail.
 *
 * @param[in] _token     the token; NULL reads as no match.
 * @param[in] _length    its length in bytes.
 * @param[in] _fallback  what to give when the token names no format.
 *
 * @return the format, or `_fallback`.
 */
int32_t
d_doc_format_from_name(
    const char* _token,
    size_t      _length,
    int32_t     _fallback
);

// 2.5    d_doc_format_from_name_z
//------------------------------------------------------------------------------
/**
 * @brief d_doc_format_from_name for a C string; it cannot fail.
 *
 * @param[in] _token     the token, terminated; NULL reads as no match.
 * @param[in] _fallback  what to give when the token names no format.
 *
 * @return the format, or `_fallback`.
 */
int32_t
d_doc_format_from_name_z(
    const char* _token,
    int32_t     _fallback
);


//==============================================================================
// 3.  CLASSIFICATION
//==============================================================================

// 3.1    d_doc_format_is_markup
//------------------------------------------------------------------------------
/**
 * @brief Tells whether a format is angle-bracket markup, whose values are
 *        entity-escaped while its tags are written raw; it cannot fail.
 *
 * @param[in] _format  the format.
 *
 * @return 1 for XML and HTML, and 0 otherwise.
 */
int32_t
d_doc_format_is_markup(
    int32_t _format
);

// 3.2    d_doc_format_is_binary
//------------------------------------------------------------------------------
/**
 * @brief Tells whether a format's bytes are opaque rather than text: never
 *        split into lines, never escaped, written verbatim; it cannot fail.
 *
 * @param[in] _format  the format.
 *
 * @return 1 for PDF alone, and 0 otherwise.
 */
int32_t
d_doc_format_is_binary(
    int32_t _format
);

D_EXTERN_C_END


#endif  // DJINTERP_C_UTIL_DOCUMENT_FORMAT_H
