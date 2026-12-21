/*******************************************************************************
* djinterp [utility]                                         document_format.hpp
*
* The catalogue of the framework's built-in document formats - the one enum
* every layer selects an output format with.
*   It is deliberately a small, dependency-free value header: the enum, its
* token / extension spellings, and two classification predicates, and nothing
* else. Everything that needs to know a format (a print policy, a renderer, an
* emitter) takes it as a parameter and lives elsewhere.
*
*   Why it is light (read this before adding an include). This header is
* included by configuration headers - test_options.hpp among them - that must
* stay free of the document engines and must compile at the C++11 floor. The
* runtime print-policy factory therefore does not live here; it moved to
* document_format_policy.hpp, which is C++17 and pulls in document.hpp. Keeping
* the split means selecting a format costs nothing and never drags a serialiser
* into a translation unit that only configures one.
*
*   The single selector. `DDocumentFormat` supersedes the per-layer duplicates
* that grew alongside it - DTest's `doc_format` (test_output.hpp) and
* `test_doc_type` (test_options.hpp) are now aliases of it. Those spelled
* overlapping subsets with diverging enumerator names (`txt` vs `text`) and
* needed a hand-written switch to bridge; one enum removes the bridge and the
* class of mis-mapping bugs that came with it.
*
*   Not every format is served by every layer, and that is by design. A consumer
* switches on what it supports and falls back (or declines) on the rest:
* `make_print_policy` answers for the angle-bracket markup dialects,
* `make_document_dialect` answers for the semantic-renderer dialects, and `pdf`
* is served by neither - it renders through the DPdfDocument pipeline, which has
* a page / canvas build model rather than a node tree. Keeping the enum whole
* (pdf included) is what lets it be the single options selector across all
* outputs.
*
*   Custom user formats are `DDocument<user_policy>` / a bespoke
* DDocumentRenderer and intentionally never appear here - the enum names only
* what the framework ships.
*
*   Portability. C++11 baseline; no standard-library dependency beyond <cstddef>
* / <string>.
*
* HOW TO USE
* ----------
*   Name a format, or read one from a token:
*
*     DDocumentFormat f   = format_from_name("markdown",
*                                            DDocumentFormat::text);
*     const char*     ext = format_extension(f);   // "md"
*
* OPTIONS
* -------
*   The format, a value at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/util/document/document_format.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.05
*                                                            revised: 2026.12.15
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DOCUMENT FORMAT
    ---------------
2.  SPELLINGS
    ---------
3.  CLASSIFICATION
    --------------
*/

#ifndef DJINTERP_UTIL_DOCUMENT_FORMAT_HPP
#define DJINTERP_UTIL_DOCUMENT_FORMAT_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
// djinterp
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <string>  // std::string
// djinterp
#include "../../djinterp.hpp"  // framework root


NS_DJINTERP


//==============================================================================
// 1.  DOCUMENT FORMAT
//==============================================================================

// DDocumentFormat
//   enum: the closed catalogue of the framework's built-in document formats,
// used as the selector value by every layer that emits a document (the options
// subframework, the emit layer, the renderer factory).  Custom user formats are
// `DDocument<user_policy>` and intentionally never listed here.
enum class DDocumentFormat
{
    html,
    markdown,
    pdf,
    tex,
    text,
    wiki,
    xml
};


//==============================================================================
// 2.  SPELLINGS
//==============================================================================

/**
 * @brief Spells a format as its lower-case token, for configuration strings,
 *        logging and round trips through format_from_name.
 *
 * @param[in] _format  the format.
 * @return the token.
 */
D_NODISCARD
inline
const char*
format_name(
    DDocumentFormat _format
) D_NOEXCEPT
{
    switch (_format)
    {
        case DDocumentFormat::html:     { return "html";     }
        case DDocumentFormat::markdown: { return "markdown"; }
        case DDocumentFormat::pdf:      { return "pdf";      }
        case DDocumentFormat::tex:      { return "tex";      }
        case DDocumentFormat::text:     { return "text";     }
        case DDocumentFormat::wiki:     { return "wiki";     }
        case DDocumentFormat::xml:      { return "xml";      }
    }

    return "text";
}

/**
 * @brief Gives a report document's conventional file extension, its leading dot
 *        included, such as ".txt", ".md" or ".pdf": what a bundle's naming
 *        policy appends to a document's name.
 *
 * @note output_packaging's format_extension(format_id) names an archive
 *       container; the two are an overload set on distinct scoped enums, so a
 *       call is never ambiguous.
 *
 * @param[in] _format  the format.
 * @return the extension.
 */
D_NODISCARD
inline
const char*
format_extension(
    DDocumentFormat _format
) D_NOEXCEPT
{
    switch (_format)
    {
        case DDocumentFormat::html:     { return ".html"; }
        case DDocumentFormat::markdown: { return ".md";   }
        case DDocumentFormat::pdf:      { return ".pdf";  }
        case DDocumentFormat::tex:      { return ".tex";  }
        case DDocumentFormat::text:     { return ".txt";  }
        case DDocumentFormat::wiki:     { return ".wiki"; }
        case DDocumentFormat::xml:      { return ".xml";  }
    }

    return ".txt";
}

/**
 * @brief Reads a format from a token: format_name's spellings, and the aliases
 *        a configuration file or command line is likely to carry, "txt", "md",
 *        "latex" and "htm".
 *
 * @note The match is exact and case-sensitive; a boundary that folds case does
 *       so before the call.
 *
 * @param[in] _token     the token.
 * @param[in] _fallback  what a token matching none gives.
 * @return the format.
 */
D_NODISCARD
inline
DDocumentFormat
format_from_name(
    const std::string& _token,
    DDocumentFormat    _fallback = DDocumentFormat::text
)
{
    // canonical spellings first - the round-trip of format_name
    if (_token == "html")
    {
        return DDocumentFormat::html;
    }

    if (_token == "markdown")
    {
        return DDocumentFormat::markdown;
    }

    if (_token == "pdf")
    {
        return DDocumentFormat::pdf;
    }

    if (_token == "tex")
    {
        return DDocumentFormat::tex;
    }

    if (_token == "text")
    {
        return DDocumentFormat::text;
    }

    if (_token == "wiki")
    {
        return DDocumentFormat::wiki;
    }

    if (_token == "xml")
    {
        return DDocumentFormat::xml;
    }

    // accepted aliases - what a human writes in a config
    if (_token == "txt")
    {
        return DDocumentFormat::text;
    }

    if (_token == "md")
    {
        return DDocumentFormat::markdown;
    }

    if (_token == "htm")
    {
        return DDocumentFormat::html;
    }

    if (_token == "latex")
    {
        return DDocumentFormat::tex;
    }

    return _fallback;
}


//==============================================================================
// 3.  CLASSIFICATION
//==============================================================================

/**
 * @brief Tells whether a format is angle-bracket markup, whose values are
 *        entity-escaped while the tags around them are emitted raw: the test
 *        that picks an escaping renderer or sink over a plain one.
 *
 * @param[in] _format  the format.
 * @return true for markup.
 */
D_NODISCARD
inline
bool
format_is_markup(
    DDocumentFormat _format
) D_NOEXCEPT
{
    return ( (_format == DDocumentFormat::xml) ||
             (_format == DDocumentFormat::html) );
}

/**
 * @brief Tells whether a format's bytes are opaque rather than text: never
 *        line-oriented, never escaped, written to a sink verbatim.
 *
 * @param[in] _format  the format.
 * @return true for pdf alone, today.
 */
D_NODISCARD
inline
bool
format_is_binary(
    DDocumentFormat _format
) D_NOEXCEPT
{
    return (_format == DDocumentFormat::pdf);
}

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_UTIL_DOCUMENT_FORMAT_HPP
