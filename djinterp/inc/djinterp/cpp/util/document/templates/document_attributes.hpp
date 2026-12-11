/*******************************************************************************
* djinterp [cpp][utility]                                document_attributes.hpp
*
* The hint bag every document-template node carries.
*   A document template (a table, a title page, a table of contents) is
* dialect-agnostic: it names semantics and presentation hints, and a per-dialect
* DDocumentRenderer decides how (or whether) to realise each hint. This header
* supplies the hint carrier and the small shared vocabulary the templates and
* the renderers agree on.
*
*   The carrier is metadata, not a new type. A node's hints are exactly a
* collection of key-value pairs, so `DDocAttributes` is nothing more than a
* DContainerMetadata<std::string, std::string> - the framework's open kv store,
* reused wholesale (set / find / contains / iterate). String values keep the bag
* portable across every output dialect: a colour is "#2E7D32", a width is "12",
* a flag is "true". A renderer reads the keys it understands and ignores the
* rest, so a `.txt` back end never consults `font` or `color` while an HTML or
* PDF back end does - the "ignored when not applicable" rule the templates rest
* on.
*
*   Why string-keyed runtime metadata (not option_set). option_set<> is a
* compile-time, NTTP-keyed policy bag - the right tool to configure a renderer
* once, at construction. A document's per-node hints, by contrast, vary at run
* time and per node, so the runtime kv store is the fit here. The two compose: a
* renderer may take an option_set for its fixed policy and read DDocAttributes
* for per-node hints.
*
*   The vocabulary (section 2) is a documented, open set of key names. It is a
* convention, not a closed enum: a dialect-specific hint a renderer invents (say
* "latex_env") is just another key the others ignore. `align` is given a
* first-class accessor because it maps onto the framework's DTextAlignment; the
* rest are read as strings (or as flags) through the generic accessors.
*
*   Portability. C++11 baseline (DContainerMetadata is C++11); the `_v`-style
* companions and the concept parallels live with the renderer, not here.
*
* HOW TO USE
* ----------
*   Set hints by key, and read them with the accessors:
*
*     DDocAttributes a;
*
*     a.set(doc_attr_align, "center");
*     a.set(doc_attr_bold, "true");
*     DTextAlignment al = attr_align(a, DTextAlignment::left);
*     bool           b  = attr_flag(a, doc_attr_bold, false);
*
* OPTIONS
* -------
*   Every hint, a key and a value set at run time.
*
* CONFIGURATION
* -------------
*   None: no D_CFG_* knob reaches this header.
*
*
* path:      /inc/djinterp/cpp/util/document/templates/document_attributes.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.11
*                                                            revised: 2026.12.11
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE ATTRIBUTES (DDocAttributes)
    -------------------------------
2.  STANDARD HINT KEYS
    ------------------
3.  ALIGNMENT INTERCHANGE
    ---------------------
4.  ACCESSORS
    ---------
*/

#ifndef DJINTERP_UTIL_DOCUMENT_TEMPLATES_DOCUMENT_ATTRIBUTES_HPP
#define DJINTERP_UTIL_DOCUMENT_TEMPLATES_DOCUMENT_ATTRIBUTES_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
// djinterp
#include "../../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <string>  // std::string
// djinterp
#include "../../../djinterp.hpp"                      // framework root
#include "../../../text/text_align.hpp"               // DTextAlignment
#include "../../../container/container_metadata.hpp"  // DContainerMetadata


NS_DJINTERP


//==============================================================================
// 1.  THE ATTRIBUTES (DDocAttributes)
//==============================================================================

// DDocAttributes
//   type: a document node's presentation-hint bag - an open string -> string
// key-value store (the framework's DContainerMetadata).  A template writes
// hints into it; a renderer reads the keys it understands and ignores the rest.
using DDocAttributes = DContainerMetadata<std::string, std::string>;


//==============================================================================
// 2.  STANDARD HINT KEYS
//==============================================================================
//   The shared key names templates set and renderers read.  A convention, not
// a closed set: any renderer may honour additional keys, and any renderer may
// ignore any of these.  Exposed as symbols so both sides avoid stringly typos.

#if D_ENV_CPP_FEATURE_LANG_INLINE_VARIABLES

    // doc_attr_style
    //   key: the name of a registered style the renderer resolves (e.g.
    // "title", "heading", "status.pass").  The renderer owns the registry;
    // a dialect with no styling ignores it.
    inline constexpr const char* doc_attr_style      = "style";

    // doc_attr_align
    //   key: horizontal alignment token (see align_to_string): "left",
    // "center", "right", "justify".
    inline constexpr const char* doc_attr_align      = "align";

    // doc_attr_font
    //   key: a font family or face name (e.g. "Helvetica-Bold", "mono").
    inline constexpr const char* doc_attr_font       = "font";

    // doc_attr_size
    //   key: a font size in points, as a decimal token (e.g. "14").
    inline constexpr const char* doc_attr_size       = "size";

    // doc_attr_bold / doc_attr_italic
    //   key: boolean face flags (see attr_flag): "true" / "false".
    inline constexpr const char* doc_attr_bold       = "bold";
    inline constexpr const char* doc_attr_italic     = "italic";

    // doc_attr_color / doc_attr_background
    //   key: a foreground / background colour as "#RRGGBB" or a name.
    inline constexpr const char* doc_attr_color      = "color";
    inline constexpr const char* doc_attr_background = "background";

    // doc_attr_width
    //   key: a preferred extent - character cells for a text dialect, points
    // for PDF, a CSS length for HTML - interpreted by the renderer.
    inline constexpr const char* doc_attr_width      = "width";

    // doc_attr_wrap
    //   key: whether over-long content may wrap ("true") or is clipped
    // ("false"); a renderer with no wrap notion ignores it.
    inline constexpr const char* doc_attr_wrap       = "wrap";

    // doc_attr_indent
    //   key: a leading indent in cells / levels, as a decimal token.
    inline constexpr const char* doc_attr_indent     = "indent";

    // doc_attr_locator
    //   key: a cross-reference target - a page number, an anchor, a URL -
    // carried by an entry (used by table_of_contents leaders).
    inline constexpr const char* doc_attr_locator    = "locator";

    // doc_attr_colspan / doc_attr_rowspan
    //   key: the number of columns / rows a table cell spans, as a decimal
    // token.  These are how a table model's MERGE COVER reaches a renderer: a
    // layout cell covering a region emits once, at its anchor, carrying its
    // extent here.  A dialect that can express merges (HTML colspan= /
    // rowspan=) honours them; one that cannot ignores them, and the producer
    // pads the covered positions instead.
    inline constexpr const char* doc_attr_colspan    = "colspan";
    inline constexpr const char* doc_attr_rowspan    = "rowspan";

#else  // pre-C++17: internal-linkage constants, used by value, never by address

    static constexpr const char* doc_attr_style      = "style";
    static constexpr const char* doc_attr_align      = "align";
    static constexpr const char* doc_attr_font       = "font";
    static constexpr const char* doc_attr_size       = "size";
    static constexpr const char* doc_attr_bold       = "bold";
    static constexpr const char* doc_attr_italic     = "italic";
    static constexpr const char* doc_attr_color      = "color";
    static constexpr const char* doc_attr_background = "background";
    static constexpr const char* doc_attr_width      = "width";
    static constexpr const char* doc_attr_wrap       = "wrap";
    static constexpr const char* doc_attr_indent     = "indent";
    static constexpr const char* doc_attr_locator    = "locator";
    static constexpr const char* doc_attr_colspan    = "colspan";
    static constexpr const char* doc_attr_rowspan    = "rowspan";

#endif  // D_ENV_CPP_FEATURE_LANG_INLINE_VARIABLES


//==============================================================================
// 3.  ALIGNMENT INTERCHANGE
//==============================================================================

/**
 * @brief Spells an alignment as the canonical token for the `align` hint, which
 *        align_from_string reads back.
 *
 * @param[in] _align  the alignment.
 * @return "left", "center", "right" or "justify".
 */
D_NODISCARD
inline
const char*
align_to_string(
    DTextAlignment _align
) D_NOEXCEPT
{
    switch (_align)
    {
        case DTextAlignment::left:    { return "left";    }
        case DTextAlignment::center:  { return "center";  }
        case DTextAlignment::right:   { return "right";   }
        case DTextAlignment::justify: { return "justify"; }
    }

    return "left";
}

/**
 * @brief Reads an alignment from a token, by its first character alone, l, c, r
 *        or j, so "centre" and "center" both read as center.
 *
 * @param[in] _token     the token.
 * @param[in] _fallback  what an empty or unknown token gives.
 * @return the alignment.
 */
D_NODISCARD
inline
DTextAlignment
align_from_string(
    const std::string& _token,
    DTextAlignment     _fallback = DTextAlignment::left
)
{
    // an empty token carries no opinion
    if (_token.empty())
    {
        return _fallback;
    }

    switch (_token[0])
    {
        case 'l': case 'L':
        {
            return DTextAlignment::left;
        }
        case 'c': case 'C':
        {
            return DTextAlignment::center;
        }
        case 'r': case 'R':
        {
            return DTextAlignment::right;
        }
        case 'j': case 'J':
        {
            return DTextAlignment::justify;
        }
        default:
        {
            return _fallback;
        }
    }
}


//==============================================================================
// 4.  ACCESSORS
//==============================================================================
//   Thin readers over DDocAttributes so a renderer need not repeat the
// find-or-default dance.  All are non-throwing (unlike DDocAttributes::at).

/**
 * @brief Tells whether a bag binds a key at all.
 *
 * @param[in] _attrs  the bag.
 * @param[in] _key    the key.
 * @return true if it does.
 */
D_NODISCARD
inline
bool
attr_has(
    const DDocAttributes& _attrs,
    const std::string&    _key
)
{
    return _attrs.contains(_key);
}

/**
 * @brief Gives the value a bag binds to a key.
 *
 * @param[in] _attrs     the bag.
 * @param[in] _key       the key.
 * @param[in] _fallback  what an absent key gives.
 * @return the value.
 */
D_NODISCARD
inline
std::string
attr_or(
    const DDocAttributes& _attrs,
    const std::string&    _key,
    const std::string&    _fallback = std::string()
)
{
    const std::string* _p = _attrs.find(_key);

    // an absent hint yields the caller's fallback, never throws
    if (_p == nullptr)
    {
        return _fallback;
    }

    return *_p;
}

/**
 * @brief Reads a key as a boolean: true for "true", "1", "yes" or "on", by the
 *        first character, t, 1 or y, in either case, or by the first two for
 *        "on", so "off" is false; false otherwise.
 * @note C's d_doc_attributes_flag reads a flag the same way.
 *
 * @param[in] _attrs     the bag.
 * @param[in] _key       the key.
 * @param[in] _fallback  what an absent or empty key gives.
 * @return the flag.
 */
D_NODISCARD
inline
bool
attr_flag(
    const DDocAttributes& _attrs,
    const std::string&    _key,
    bool                  _fallback = false
)
{
    const std::string* _p = _attrs.find(_key);

    // an absent flag keeps the caller's default
    if (_p == nullptr)
    {
        return _fallback;
    }

    // an empty value is treated as unset
    if (_p->empty())
    {
        return _fallback;
    }

    const char _c = (*_p)[0];

    // "on" is read by its first two letters, so "off" is false
    if ( (_c == 'o') ||
         (_c == 'O') )
    {
        return ( (_p->size() > std::size_t(1)) &&
                 ( ((*_p)[1] == 'n') ||
                   ((*_p)[1] == 'N') ) );
    }

    return ( (_c == 't') ||
             (_c == 'T') ||
             (_c == '1') ||
             (_c == 'y') ||
             (_c == 'Y') );
}

/**
 * @brief Reads the `align` hint as an alignment.
 *
 * @param[in] _attrs     the bag.
 * @param[in] _fallback  what an absent hint gives.
 * @return the alignment.
 */
D_NODISCARD
inline
DTextAlignment
attr_align(
    const DDocAttributes& _attrs,
    DTextAlignment        _fallback = DTextAlignment::left
)
{
    const std::string* _p = _attrs.find(doc_attr_align);

    // no alignment hint: keep the caller's default
    if (_p == nullptr)
    {
        return _fallback;
    }

    return align_from_string(*_p,
                             _fallback);
}

NS_END  // djinterp

#endif  // floor, for now

#endif  // DJINTERP_UTIL_DOCUMENT_TEMPLATES_DOCUMENT_ATTRIBUTES_HPP
