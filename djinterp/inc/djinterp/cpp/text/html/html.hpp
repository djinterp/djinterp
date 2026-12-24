/*******************************************************************************
* djinterp [text]                                                       html.hpp
*
* Foundational HTML module for the djinterp framework.
*   Layered on top of the XML module: HTML elements are XML nodes plus HTML
* semantics. The HTML facades inherit from the XML facades so that storage and
* memory layout are unchanged; HTML-specific behaviour (DOCTYPE emission,
* void-element shorthand, class/id helpers, semantic-tag classification) is
* added via methods and free functions only - never via additional state.
*
*   Consolidation. The HTML detection traits (formerly
* `html_template_traits.hpp`) and the C++20 concept wrappers (formerly
* `html_template_concepts.hpp`) now live in this header directly, mirroring the
* XML module. `html.hpp` is a standalone foundation - it does not pull in the
* templated element / document types; `html_template.hpp` is a separate module
* that includes this header. A single `#include "html.hpp"` brings in the shared
* types, the trait system, and the concepts together.
*
*   Zero overhead:
*     - `DHtmlElement<Backend>` adds no members beyond `DXmlNode`.
*     - All tag / attribute / category lookups are `D_CONSTEXPR` and
*       compile down to switch tables or simple comparisons.
*     - Tag-name strings live in `html::tags` as string-literal pointers
*       (no allocation, no dynamic init).
*     - The element-kind enum is `re_std::uint8_t`-backed.
*
*   Library agnosticism. This header pulls in nothing beyond the XML module and
* the standard library. Backends for libxml++, gumbo-parser, lexbor, htmlcxx, or
* any other HTML library are detected structurally via the trait headers and
* live in their own adapter files.
*
* HOW TO USE
* ----------
*   Include html_template.hpp to build documents; this header alone gives the
* vocabulary: element kinds and their classifiers, tag and attribute names
* (html::tags::div, ...), the HTML versions, the backend traits and, from C++20,
* the concepts.
*
* OPTIONS
* -------
*   The HTML version (DHtmlVersion) a document carries, set at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/text/html/html.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.08
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SHARED TYPES & CONSTANTS
    ------------------------
2.  HTML VERSION & DOCTYPE
    ----------------------
3.  ELEMENT KIND ENUM
    -----------------
4.  ATTRIBUTE KIND ENUM
    -------------------
5.  ELEMENT CATEGORY CLASSIFICATION
    -------------------------------
6.  TAG-NAME / ATTR-NAME NAMESPACES
    -------------------------------
7.  KIND <-> NAME MAPPING
    ---------------------
8.  BACKEND TAG DISPATCH
    --------------------
9.  BACKEND DETECTION
    -----------------
10. HTML KIND ACCESSOR DETECTION
    ----------------------------
11. CLASS LIST DETECTION
    --------------------
12. DOCTYPE & VERSION DETECTION
    ---------------------------
13. HEAD / BODY ACCESSOR DETECTION
    ------------------------------
14. HTML ELEMENT CLASSIFICATION
    ---------------------------
15. HTML DOCUMENT CLASSIFICATION
    ----------------------------
16. BACKEND COMPLETENESS DETECTION
    ------------------------------
17. VARIABLE TEMPLATES
    ------------------
18. CONCEPTS (C++20)
    ----------------
    1.  HTML element concepts
    2.  HTML document concepts
    3.  Capability concepts (class / id / doctype / dom shortcuts)
    4.  Composite concepts
    5.  HTML backend concepts
*/

#ifndef DJINTERP_TEXT_HTML_HPP
#define DJINTERP_TEXT_HTML_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
// djinterp
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <string>       // std::string
#include <type_traits>  // std::false_type, std::true_type
#include <utility>      // std::declval
// djinterp
#include "../../../env/cpp/env_cpp_features.h"  // D_ENV_CPP_FEATURE_LANG_CONCEPTS
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint8_t

#if D_ENV_CPP_FEATURE_LANG_CONCEPTS
// std
#endif
// djinterp
#include "../../djinterp.hpp"  // framework root
#include "../xml/xml.hpp"      // is_xml_node, is_xml_element


//==============================================================================
// 1.  SHARED TYPES & CONSTANTS
//==============================================================================

NS_DJINTERP

NS_HTML

// D_HTML_DEFAULT_INDENT
//   constant: default whitespace string used per indentation level
// when serialising HTML.
#ifndef D_HTML_DEFAULT_INDENT
    #define D_HTML_DEFAULT_INDENT       "  "
#endif

// D_HTML_DEFAULT_DOCTYPE
//   constant: default DOCTYPE string for new documents - HTML5.
#ifndef D_HTML_DEFAULT_DOCTYPE
    #define D_HTML_DEFAULT_DOCTYPE      "<!DOCTYPE html>"
#endif


//==============================================================================
// 2.  HTML VERSION & DOCTYPE
//==============================================================================

// DHtmlVersion
//   enum: identifies the document's target HTML / XHTML version.
// Drives DOCTYPE emission and self-closing-tag formatting (`<br>`
// for HTML5 / HTML4 vs `<br/>` for XHTML).
enum class DHtmlVersion : re_std::uint8_t
{
    html5,
    html4_strict,
    html4_transitional,
    html4_frameset,
    xhtml1_strict,
    xhtml1_transitional,
    xhtml1_frameset,
    xhtml5,
    custom,
    unspecified
};

/**
 * @brief Gives the DOCTYPE declaration for an HTML version.
 *
 * @param[in] _v  the version.
 * @return the declaration; empty for unspecified and custom.
 */
D_CONSTEXPR_INLINE
const char*
html_doctype_string(
    DHtmlVersion _v
)
{
    return (_v == DHtmlVersion::html5)
            ? "<!DOCTYPE html>"
         : (_v == DHtmlVersion::html4_strict)
            ? "<!DOCTYPE HTML PUBLIC \"-//W3C//DTD HTML 4.01//EN\""
              " \"http://www.w3.org/TR/html4/strict.dtd\">"
         : (_v == DHtmlVersion::html4_transitional)
            ? "<!DOCTYPE HTML PUBLIC \"-//W3C//DTD HTML 4.01"
              " Transitional//EN\""
              " \"http://www.w3.org/TR/html4/loose.dtd\">"
         : (_v == DHtmlVersion::html4_frameset)
            ? "<!DOCTYPE HTML PUBLIC \"-//W3C//DTD HTML 4.01"
              " Frameset//EN\""
              " \"http://www.w3.org/TR/html4/frameset.dtd\">"
         : (_v == DHtmlVersion::xhtml1_strict)
            ? "<!DOCTYPE html PUBLIC \"-//W3C//DTD XHTML 1.0"
              " Strict//EN\""
              " \"http://www.w3.org/TR/xhtml1/DTD/xhtml1-strict.dtd\">"
         : (_v == DHtmlVersion::xhtml1_transitional)
            ? "<!DOCTYPE html PUBLIC \"-//W3C//DTD XHTML 1.0"
              " Transitional//EN\""
              " \"http://www.w3.org/TR/xhtml1/DTD/"
              "xhtml1-transitional.dtd\">"
         : (_v == DHtmlVersion::xhtml1_frameset)
            ? "<!DOCTYPE html PUBLIC \"-//W3C//DTD XHTML 1.0"
              " Frameset//EN\""
              " \"http://www.w3.org/TR/xhtml1/DTD/xhtml1-frameset.dtd\">"
         : (_v == DHtmlVersion::xhtml5)
            ? "<!DOCTYPE html>"
         :    "";
}

/**
 * @brief Tells whether a version is an XHTML variant, which demands stricter
 *        emission: lowercase tags, quoted attributes, void elements
 *        self-closed.
 *
 * @param[in] _v  the version.
 * @return true if it is.
 */
D_CONSTEXPR_REQ
bool
is_xhtml_version(
    DHtmlVersion _v
)
{
    return ( (_v == DHtmlVersion::xhtml1_strict)        ||
             (_v == DHtmlVersion::xhtml1_transitional)  ||
             (_v == DHtmlVersion::xhtml1_frameset)      ||
             (_v == DHtmlVersion::xhtml5) );
}


//==============================================================================
// 3.  ELEMENT KIND ENUM
//==============================================================================

// DHtmlElementKind
//   enum: discriminator for every standard HTML5 element. Backed
// by `re_std::uint8_t` to keep storage minimal. The `unknown` value
// is used for elements not in this list (custom elements, web
// components, deprecated tags).
enum class DHtmlElementKind : re_std::uint8_t
{
    // root / metadata
    html_root, head, title, base, link_, meta, style, script, noscript,

    // sectioning
    body, header, nav, main_, section, article, aside, footer, address,

    // headings
    h1, h2, h3, h4, h5, h6, hgroup,

    // text / paragraph
    p, hr, pre, blockquote, ol, ul, li, dl, dt, dd, figure,
    figcaption, div_,

    // inline text
    a, em, strong, small, s, cite, q, dfn, abbr, ruby, rt, rp,
    data_, time_, code, var_, samp, kbd, sub, sup, i, b, u, mark,
    bdi, bdo, span_, br, wbr,

    // edits
    ins, del_,

    // embedded
    img, iframe, embed, object_, param, video, audio, source,
    track, canvas, picture, map_, area, math, svg,

    // tables
    table, caption, colgroup, col, tbody, thead, tfoot, tr, td, th,

    // forms
    form, label, input, button, select_, datalist, optgroup,
    option, textarea, output, progress, meter, fieldset, legend,

    // interactive
    details, summary, dialog,

    // scripting
    template_, slot,

    // sentinel
    unknown = 255
};


//==============================================================================
// 4.  ATTRIBUTE KIND ENUM
//==============================================================================

// DHtmlAttributeKind
//   enum: discriminator for the most common HTML attributes.
// The list covers the global attributes plus the attributes most
// frequently inspected by templating and DOM-walking code.
enum class DHtmlAttributeKind : re_std::uint8_t
{
    // global
    id, class_, style, title, lang, dir, hidden, tabindex, accesskey,
    contenteditable, draggable, spellcheck, translate,

    // anchors / links
    href, hreflang, rel, target, download, referrerpolicy,

    // resources
    src, srcset, sizes, alt, type_, media,

    // form
    name, value, action, method, for_, enctype, autocomplete,
    autofocus, disabled, readonly_, required_, placeholder,
    checked_, selected_, multiple_, accept, pattern, min, max,
    step, maxlength, minlength,

    // dimensions
    width, height,

    // event / aria / data: bucketed
    on_event, aria_, data_attr,

    // sentinel
    unknown = 255
};


//==============================================================================
// 5.  ELEMENT CATEGORY CLASSIFICATION
//==============================================================================

// DHtmlElementCategory
//   enum: bitmask describing the categorical properties of an
// element. An element may belong to several categories (e.g. `a`
// is both `flow` and `phrasing`). Backed by `unsigned`.
enum DHtmlElementCategory : unsigned
{
    hec_none           = 0u,
    hec_void           = 1u <<  0,  // self-closing, no end tag
    hec_block          = 1u <<  1,  // block-level box by default
    hec_inline_        = 1u <<  2,  // inline-level box by default
    hec_metadata       = 1u <<  3,  // belongs in <head>
    hec_flow           = 1u <<  4,  // flow content
    hec_phrasing       = 1u <<  5,  // phrasing content
    hec_sectioning     = 1u <<  6,  // sectioning root
    hec_heading        = 1u <<  7,
    hec_form           = 1u <<  8,
    hec_form_assoc     = 1u <<  9,  // form-associated
    hec_interactive    = 1u << 10,
    hec_embedded       = 1u << 11,  // images, video, etc.
    hec_raw_text       = 1u << 12,  // <script>, <style>
    hec_escapable_raw  = 1u << 13,  // <textarea>, <title>
    hec_table          = 1u << 14,
    hec_palpable       = 1u << 15
};

/**
 * @brief Gives an element kind's category mask: a run of comparisons the
 *        optimiser folds into a small jump table.
 *
 * @param[in] _k  the kind.
 * @return the mask; hec_none for unknown.
 */
D_CONSTEXPR_INLINE
unsigned
html_category_for_kind(
    DHtmlElementKind _k
)
{
    // constant data: exempt from the 100-line limit
    // void elements: area, base, br, col, embed, hr, img, input,
    // link, meta, param, source, track, wbr.
    return (_k == DHtmlElementKind::area)    ? (hec_void | hec_phrasing
                                                | hec_flow)
         : (_k == DHtmlElementKind::base)    ? (hec_void | hec_metadata)
         : (_k == DHtmlElementKind::br)      ? (hec_void | hec_phrasing
                                                | hec_flow)
         : (_k == DHtmlElementKind::col)     ? (hec_void | hec_table)
         : (_k == DHtmlElementKind::embed)   ? (hec_void | hec_phrasing
                                                | hec_flow | hec_embedded
                                                | hec_interactive)
         : (_k == DHtmlElementKind::hr)      ? (hec_void | hec_block | hec_flow)
         : (_k == DHtmlElementKind::img)     ? (hec_void | hec_phrasing
                                                | hec_flow | hec_embedded
                                                | hec_palpable)
         : (_k == DHtmlElementKind::input)   ? (hec_void | hec_phrasing
                                                | hec_flow | hec_form_assoc
                                                | hec_interactive
                                                | hec_palpable)
         : (_k == DHtmlElementKind::link_)   ? (hec_void | hec_metadata
                                                | hec_flow)
         : (_k == DHtmlElementKind::meta)    ? (hec_void | hec_metadata
                                                | hec_flow)
         : (_k == DHtmlElementKind::param)   ? (hec_void)
         : (_k == DHtmlElementKind::source)  ? (hec_void)
         : (_k == DHtmlElementKind::track)   ? (hec_void)
         : (_k == DHtmlElementKind::wbr)     ? (hec_void | hec_phrasing
                                                | hec_flow)

         // metadata
         : (_k == DHtmlElementKind::title)     ? (hec_metadata
                                                  | hec_escapable_raw)
         : (_k == DHtmlElementKind::style)     ? (hec_metadata | hec_raw_text)
         : (_k == DHtmlElementKind::script)    ? (hec_metadata | hec_raw_text
                                                  | hec_phrasing | hec_flow)
         : (_k == DHtmlElementKind::noscript)  ? (hec_metadata | hec_phrasing
                                                  | hec_flow)
         : (_k == DHtmlElementKind::head)      ? (hec_metadata)

         // sectioning
         : (_k == DHtmlElementKind::html_root) ? (hec_block)
         : (_k == DHtmlElementKind::body)      ? (hec_block | hec_sectioning
                                                  | hec_flow)
         : (_k == DHtmlElementKind::header)    ? (hec_block | hec_flow
                                                  | hec_palpable)
         : (_k == DHtmlElementKind::nav)       ? (hec_block | hec_sectioning
                                                  | hec_flow | hec_palpable)
         : (_k == DHtmlElementKind::main_)     ? (hec_block | hec_flow
                                                  | hec_palpable)
         : (_k == DHtmlElementKind::section)   ? (hec_block | hec_sectioning
                                                  | hec_flow | hec_palpable)
         : (_k == DHtmlElementKind::article)   ? (hec_block | hec_sectioning
                                                  | hec_flow | hec_palpable)
         : (_k == DHtmlElementKind::aside)     ? (hec_block | hec_sectioning
                                                  | hec_flow | hec_palpable)
         : (_k == DHtmlElementKind::footer)    ? (hec_block | hec_flow
                                                  | hec_palpable)
         : (_k == DHtmlElementKind::address)   ? (hec_block | hec_flow
                                                  | hec_palpable)

         // headings (uniform)
         : ( (_k == DHtmlElementKind::h1)  ||
             (_k == DHtmlElementKind::h2)  ||
             (_k == DHtmlElementKind::h3)  ||
             (_k == DHtmlElementKind::h4)  ||
             (_k == DHtmlElementKind::h5)  ||
             (_k == DHtmlElementKind::h6)  ||
             (_k == DHtmlElementKind::hgroup) )
                                              ? (hec_block | hec_flow
                                                 | hec_heading | hec_palpable)

         // paragraph / list block
         : (_k == DHtmlElementKind::p)          ? (hec_block | hec_flow
                                                   | hec_palpable)
         : (_k == DHtmlElementKind::pre)        ? (hec_block | hec_flow
                                                   | hec_palpable)
         : (_k == DHtmlElementKind::blockquote) ? (hec_block | hec_sectioning
                                                   | hec_flow | hec_palpable)
         : ( (_k == DHtmlElementKind::ol)  ||
             (_k == DHtmlElementKind::ul)  ||
             (_k == DHtmlElementKind::dl) )
                                                 ? (hec_block | hec_flow
                                                    | hec_palpable)
         : ( (_k == DHtmlElementKind::li)  ||
             (_k == DHtmlElementKind::dt)  ||
             (_k == DHtmlElementKind::dd) )
                                                 ? (hec_block)
         : (_k == DHtmlElementKind::figure)     ? (hec_block | hec_sectioning
                                                   | hec_flow | hec_palpable)
         : (_k == DHtmlElementKind::figcaption) ? (hec_block)
         : (_k == DHtmlElementKind::div_)       ? (hec_block | hec_flow
                                                   | hec_palpable)

         // forms
         : (_k == DHtmlElementKind::form)     ? (hec_block | hec_form
                                                 | hec_flow | hec_palpable)
         : (_k == DHtmlElementKind::fieldset) ? (hec_block | hec_form_assoc
                                                 | hec_flow | hec_palpable)
         : (_k == DHtmlElementKind::legend)   ? (hec_block)
         : (_k == DHtmlElementKind::label)    ? (hec_inline_ | hec_phrasing
                                                 | hec_form_assoc | hec_flow
                                                 | hec_interactive
                                                 | hec_palpable)
         : (_k == DHtmlElementKind::button)   ? (hec_inline_ | hec_phrasing
                                                 | hec_form_assoc | hec_flow
                                                 | hec_interactive
                                                 | hec_palpable)
         : (_k == DHtmlElementKind::select_)  ? (hec_inline_ | hec_phrasing
                                                 | hec_form_assoc | hec_flow
                                                 | hec_interactive
                                                 | hec_palpable)
         : (_k == DHtmlElementKind::textarea) ? (hec_inline_ | hec_escapable_raw
                                                 | hec_form_assoc | hec_phrasing
                                                 | hec_flow | hec_interactive
                                                 | hec_palpable)
         : ( (_k == DHtmlElementKind::output)    ||
             (_k == DHtmlElementKind::progress)  ||
             (_k == DHtmlElementKind::meter) )
                                                ? (hec_inline_ | hec_phrasing
                                                   | hec_form_assoc | hec_flow
                                                   | hec_palpable)
         : ( (_k == DHtmlElementKind::option) ||
             (_k == DHtmlElementKind::optgroup) )
                                                ? (hec_inline_)
         : (_k == DHtmlElementKind::datalist) ? (hec_inline_ | hec_phrasing
                                                 | hec_flow)

         // tables
         : (_k == DHtmlElementKind::table)     ? (hec_block | hec_table
                                                  | hec_flow | hec_palpable)
         : (_k == DHtmlElementKind::caption)   ? (hec_block | hec_table)
         : (_k == DHtmlElementKind::colgroup)  ? (hec_table)
         : ( (_k == DHtmlElementKind::tbody)  ||
             (_k == DHtmlElementKind::thead)  ||
             (_k == DHtmlElementKind::tfoot)  ||
             (_k == DHtmlElementKind::tr) )
                                              ? (hec_block | hec_table)
         : ( (_k == DHtmlElementKind::td) ||
             (_k == DHtmlElementKind::th) )
                                              ? (hec_block | hec_table
                                                 | hec_sectioning)

         // interactive
         : (_k == DHtmlElementKind::details)  ? (hec_block | hec_flow
                                                 | hec_interactive
                                                 | hec_palpable)
         : (_k == DHtmlElementKind::summary)  ? (hec_block)
         : (_k == DHtmlElementKind::dialog)   ? (hec_block | hec_flow
                                                 | hec_sectioning)

         // embedded
         : (_k == DHtmlElementKind::iframe)  ? (hec_inline_ | hec_phrasing
                                                | hec_flow | hec_embedded
                                                | hec_interactive
                                                | hec_palpable)
         : (_k == DHtmlElementKind::object_) ? (hec_inline_ | hec_phrasing
                                                | hec_flow | hec_embedded
                                                | hec_form_assoc
                                                | hec_palpable)
         : ( (_k == DHtmlElementKind::video) ||
             (_k == DHtmlElementKind::audio)  )
                                              ? (hec_inline_ | hec_phrasing
                                                 | hec_flow | hec_embedded
                                                 | hec_interactive
                                                 | hec_palpable)
         : (_k == DHtmlElementKind::canvas)  ? (hec_inline_ | hec_phrasing
                                                | hec_flow | hec_embedded
                                                | hec_palpable)
         : (_k == DHtmlElementKind::picture) ? (hec_inline_ | hec_phrasing
                                                | hec_flow | hec_embedded)
         : (_k == DHtmlElementKind::map_)    ? (hec_inline_ | hec_phrasing
                                                | hec_flow | hec_palpable)
         : ( (_k == DHtmlElementKind::math) ||
             (_k == DHtmlElementKind::svg) )
                                              ? (hec_inline_ | hec_phrasing
                                                 | hec_flow | hec_embedded
                                                 | hec_palpable)

         // scripting / template
         : (_k == DHtmlElementKind::template_) ? (hec_metadata | hec_phrasing
                                                  | hec_flow)
         : (_k == DHtmlElementKind::slot)      ? (hec_inline_ | hec_phrasing
                                                  | hec_flow)

         // edits
         : ( (_k == DHtmlElementKind::ins) ||
             (_k == DHtmlElementKind::del_) )
                                              ? (hec_inline_ | hec_phrasing
                                                 | hec_flow | hec_palpable)

         // anchor
         : (_k == DHtmlElementKind::a)       ? (hec_inline_ | hec_phrasing
                                                | hec_flow | hec_interactive
                                                | hec_palpable)

         // remaining inline phrasing elements (em, strong, small, s,
         // cite, q, dfn, abbr, ruby, rt, rp, data, time, code, var,
         // samp, kbd, sub, sup, i, b, u, mark, bdi, bdo, span)
         : (_k == DHtmlElementKind::em)      ? (hec_inline_ | hec_phrasing
                                                | hec_flow | hec_palpable)
         : (_k == DHtmlElementKind::strong)  ? (hec_inline_ | hec_phrasing
                                                | hec_flow | hec_palpable)
         : (_k == DHtmlElementKind::small)   ? (hec_inline_ | hec_phrasing
                                                | hec_flow | hec_palpable)
         : (_k == DHtmlElementKind::s)       ? (hec_inline_ | hec_phrasing
                                                | hec_flow | hec_palpable)
         : (_k == DHtmlElementKind::cite)    ? (hec_inline_ | hec_phrasing
                                                | hec_flow | hec_palpable)
         : (_k == DHtmlElementKind::q)       ? (hec_inline_ | hec_phrasing
                                                | hec_flow | hec_palpable)
         : (_k == DHtmlElementKind::dfn)     ? (hec_inline_ | hec_phrasing
                                                | hec_flow | hec_palpable)
         : (_k == DHtmlElementKind::abbr)    ? (hec_inline_ | hec_phrasing
                                                | hec_flow | hec_palpable)
         : (_k == DHtmlElementKind::ruby)    ? (hec_inline_ | hec_phrasing
                                                | hec_flow | hec_palpable)
         : ( (_k == DHtmlElementKind::rt) ||
             (_k == DHtmlElementKind::rp) )
                                              ? (hec_inline_)
         : (_k == DHtmlElementKind::data_)   ? (hec_inline_ | hec_phrasing
                                                | hec_flow | hec_palpable)
         : (_k == DHtmlElementKind::time_)   ? (hec_inline_ | hec_phrasing
                                                | hec_flow | hec_palpable)
         : (_k == DHtmlElementKind::code)    ? (hec_inline_ | hec_phrasing
                                                | hec_flow | hec_palpable)
         : (_k == DHtmlElementKind::var_)    ? (hec_inline_ | hec_phrasing
                                                | hec_flow | hec_palpable)
         : (_k == DHtmlElementKind::samp)    ? (hec_inline_ | hec_phrasing
                                                | hec_flow | hec_palpable)
         : (_k == DHtmlElementKind::kbd)     ? (hec_inline_ | hec_phrasing
                                                | hec_flow | hec_palpable)
         : (_k == DHtmlElementKind::sub)     ? (hec_inline_ | hec_phrasing
                                                | hec_flow | hec_palpable)
         : (_k == DHtmlElementKind::sup)     ? (hec_inline_ | hec_phrasing
                                                | hec_flow | hec_palpable)
         : (_k == DHtmlElementKind::i)       ? (hec_inline_ | hec_phrasing
                                                | hec_flow | hec_palpable)
         : (_k == DHtmlElementKind::b)       ? (hec_inline_ | hec_phrasing
                                                | hec_flow | hec_palpable)
         : (_k == DHtmlElementKind::u)       ? (hec_inline_ | hec_phrasing
                                                | hec_flow | hec_palpable)
         : (_k == DHtmlElementKind::mark)    ? (hec_inline_ | hec_phrasing
                                                | hec_flow | hec_palpable)
         : (_k == DHtmlElementKind::bdi)     ? (hec_inline_ | hec_phrasing
                                                | hec_flow | hec_palpable)
         : (_k == DHtmlElementKind::bdo)     ? (hec_inline_ | hec_phrasing
                                                | hec_flow | hec_palpable)
         : (_k == DHtmlElementKind::span_)   ? (hec_inline_ | hec_phrasing
                                                | hec_flow | hec_palpable)

         :    hec_none;
}

/**
 * @brief Tells whether a kind is a void element, one with no end tag.
 *
 * @param[in] _k  the kind.
 * @return true if it is.
 */
D_CONSTEXPR_INLINE
bool
is_void_element_kind(
    DHtmlElementKind _k
)
{
    return ((html_category_for_kind(_k) & hec_void) != 0u);
}

/**
 * @brief Tells whether a kind is a block-level element.
 *
 * @param[in] _k  the kind.
 * @return true if it is.
 */
D_CONSTEXPR_INLINE
bool
is_block_element_kind(
    DHtmlElementKind _k
)
{
    return ((html_category_for_kind(_k) & hec_block) != 0u);
}

/**
 * @brief Tells whether a kind is an inline-level element.
 *
 * @param[in] _k  the kind.
 * @return true if it is.
 */
D_CONSTEXPR_INLINE
bool
is_inline_element_kind(
    DHtmlElementKind _k
)
{
    return ((html_category_for_kind(_k) & hec_inline_) != 0u);
}

/**
 * @brief Tells whether a kind holds raw text, as script and style do: its text
 *        must not be escaped on emission.
 *
 * @param[in] _k  the kind.
 * @return true if it does.
 */
D_CONSTEXPR_INLINE
bool
is_raw_text_element_kind(
    DHtmlElementKind _k
)
{
    return ((html_category_for_kind(_k) & hec_raw_text) != 0u);
}

/**
 * @brief Tells whether a kind is <form> or a control associated with a form.
 *
 * @param[in] _k  the kind.
 * @return true if it is.
 */
D_CONSTEXPR_INLINE
bool
is_form_element_kind(
    DHtmlElementKind _k
)
{
    return ( (html_category_for_kind(_k) &
              (hec_form | hec_form_assoc)) != 0u );
}

/**
 * @brief Tells whether a kind belongs in <head>.
 *
 * @param[in] _k  the kind.
 * @return true if it does.
 */
D_CONSTEXPR_INLINE
bool
is_metadata_element_kind(
    DHtmlElementKind _k
)
{
    return ((html_category_for_kind(_k) & hec_metadata) != 0u);
}


//==============================================================================
// 6.  TAG-NAME / ATTR-NAME NAMESPACES
//==============================================================================

// tags
//   namespace: `static D_CONSTEXPR_VAR const char*` constants for every
// HTML5 element name. Use these instead of literal strings when
// calling `add_child`, `find_child`, etc. Zero-overhead: each is a
// single pointer to a string literal in `.rodata`.
namespace tags
{

    static D_CONSTEXPR_VAR const char* html_root  = "html";
    static D_CONSTEXPR_VAR const char* head       = "head";
    static D_CONSTEXPR_VAR const char* title      = "title";
    static D_CONSTEXPR_VAR const char* base       = "base";
    static D_CONSTEXPR_VAR const char* link_      = "link";
    static D_CONSTEXPR_VAR const char* meta       = "meta";
    static D_CONSTEXPR_VAR const char* style      = "style";
    static D_CONSTEXPR_VAR const char* script     = "script";
    static D_CONSTEXPR_VAR const char* noscript   = "noscript";

    static D_CONSTEXPR_VAR const char* body       = "body";
    static D_CONSTEXPR_VAR const char* header     = "header";
    static D_CONSTEXPR_VAR const char* nav        = "nav";
    static D_CONSTEXPR_VAR const char* main_      = "main";
    static D_CONSTEXPR_VAR const char* section    = "section";
    static D_CONSTEXPR_VAR const char* article    = "article";
    static D_CONSTEXPR_VAR const char* aside      = "aside";
    static D_CONSTEXPR_VAR const char* footer     = "footer";
    static D_CONSTEXPR_VAR const char* address    = "address";

    static D_CONSTEXPR_VAR const char* h1         = "h1";
    static D_CONSTEXPR_VAR const char* h2         = "h2";
    static D_CONSTEXPR_VAR const char* h3         = "h3";
    static D_CONSTEXPR_VAR const char* h4         = "h4";
    static D_CONSTEXPR_VAR const char* h5         = "h5";
    static D_CONSTEXPR_VAR const char* h6         = "h6";
    static D_CONSTEXPR_VAR const char* hgroup     = "hgroup";

    static D_CONSTEXPR_VAR const char* p          = "p";
    static D_CONSTEXPR_VAR const char* hr         = "hr";
    static D_CONSTEXPR_VAR const char* pre        = "pre";
    static D_CONSTEXPR_VAR const char* blockquote = "blockquote";
    static D_CONSTEXPR_VAR const char* ol         = "ol";
    static D_CONSTEXPR_VAR const char* ul         = "ul";
    static D_CONSTEXPR_VAR const char* li         = "li";
    static D_CONSTEXPR_VAR const char* dl         = "dl";
    static D_CONSTEXPR_VAR const char* dt         = "dt";
    static D_CONSTEXPR_VAR const char* dd         = "dd";
    static D_CONSTEXPR_VAR const char* figure     = "figure";
    static D_CONSTEXPR_VAR const char* figcaption = "figcaption";
    static D_CONSTEXPR_VAR const char* div_       = "div";

    static D_CONSTEXPR_VAR const char* a          = "a";
    static D_CONSTEXPR_VAR const char* em         = "em";
    static D_CONSTEXPR_VAR const char* strong     = "strong";
    static D_CONSTEXPR_VAR const char* small      = "small";
    static D_CONSTEXPR_VAR const char* s          = "s";
    static D_CONSTEXPR_VAR const char* cite       = "cite";
    static D_CONSTEXPR_VAR const char* q          = "q";
    static D_CONSTEXPR_VAR const char* dfn        = "dfn";
    static D_CONSTEXPR_VAR const char* abbr       = "abbr";
    static D_CONSTEXPR_VAR const char* ruby       = "ruby";
    static D_CONSTEXPR_VAR const char* rt         = "rt";
    static D_CONSTEXPR_VAR const char* rp         = "rp";
    static D_CONSTEXPR_VAR const char* data_      = "data";
    static D_CONSTEXPR_VAR const char* time_      = "time";
    static D_CONSTEXPR_VAR const char* code       = "code";
    static D_CONSTEXPR_VAR const char* var_       = "var";
    static D_CONSTEXPR_VAR const char* samp       = "samp";
    static D_CONSTEXPR_VAR const char* kbd        = "kbd";
    static D_CONSTEXPR_VAR const char* sub        = "sub";
    static D_CONSTEXPR_VAR const char* sup        = "sup";
    static D_CONSTEXPR_VAR const char* i          = "i";
    static D_CONSTEXPR_VAR const char* b          = "b";
    static D_CONSTEXPR_VAR const char* u          = "u";
    static D_CONSTEXPR_VAR const char* mark       = "mark";
    static D_CONSTEXPR_VAR const char* bdi        = "bdi";
    static D_CONSTEXPR_VAR const char* bdo        = "bdo";
    static D_CONSTEXPR_VAR const char* span_      = "span";
    static D_CONSTEXPR_VAR const char* br         = "br";
    static D_CONSTEXPR_VAR const char* wbr        = "wbr";

    static D_CONSTEXPR_VAR const char* ins        = "ins";
    static D_CONSTEXPR_VAR const char* del_       = "del";

    static D_CONSTEXPR_VAR const char* img        = "img";
    static D_CONSTEXPR_VAR const char* iframe     = "iframe";
    static D_CONSTEXPR_VAR const char* embed      = "embed";
    static D_CONSTEXPR_VAR const char* object_    = "object";
    static D_CONSTEXPR_VAR const char* param      = "param";
    static D_CONSTEXPR_VAR const char* video      = "video";
    static D_CONSTEXPR_VAR const char* audio      = "audio";
    static D_CONSTEXPR_VAR const char* source     = "source";
    static D_CONSTEXPR_VAR const char* track      = "track";
    static D_CONSTEXPR_VAR const char* canvas     = "canvas";
    static D_CONSTEXPR_VAR const char* picture    = "picture";
    static D_CONSTEXPR_VAR const char* map_       = "map";
    static D_CONSTEXPR_VAR const char* area       = "area";
    static D_CONSTEXPR_VAR const char* math       = "math";
    static D_CONSTEXPR_VAR const char* svg        = "svg";

    static D_CONSTEXPR_VAR const char* table      = "table";
    static D_CONSTEXPR_VAR const char* caption    = "caption";
    static D_CONSTEXPR_VAR const char* colgroup   = "colgroup";
    static D_CONSTEXPR_VAR const char* col        = "col";
    static D_CONSTEXPR_VAR const char* tbody      = "tbody";
    static D_CONSTEXPR_VAR const char* thead      = "thead";
    static D_CONSTEXPR_VAR const char* tfoot      = "tfoot";
    static D_CONSTEXPR_VAR const char* tr         = "tr";
    static D_CONSTEXPR_VAR const char* td         = "td";
    static D_CONSTEXPR_VAR const char* th         = "th";

    static D_CONSTEXPR_VAR const char* form       = "form";
    static D_CONSTEXPR_VAR const char* label      = "label";
    static D_CONSTEXPR_VAR const char* input      = "input";
    static D_CONSTEXPR_VAR const char* button     = "button";
    static D_CONSTEXPR_VAR const char* select_    = "select";
    static D_CONSTEXPR_VAR const char* datalist   = "datalist";
    static D_CONSTEXPR_VAR const char* optgroup   = "optgroup";
    static D_CONSTEXPR_VAR const char* option     = "option";
    static D_CONSTEXPR_VAR const char* textarea   = "textarea";
    static D_CONSTEXPR_VAR const char* output     = "output";
    static D_CONSTEXPR_VAR const char* progress   = "progress";
    static D_CONSTEXPR_VAR const char* meter      = "meter";
    static D_CONSTEXPR_VAR const char* fieldset   = "fieldset";
    static D_CONSTEXPR_VAR const char* legend     = "legend";

    static D_CONSTEXPR_VAR const char* details    = "details";
    static D_CONSTEXPR_VAR const char* summary    = "summary";
    static D_CONSTEXPR_VAR const char* dialog     = "dialog";

    static D_CONSTEXPR_VAR const char* template_  = "template";
    static D_CONSTEXPR_VAR const char* slot       = "slot";

}   // namespace tags

// attrs
//   namespace: `static D_CONSTEXPR_VAR const char*` constants for the
// most common HTML attribute names.
namespace attrs
{

    static D_CONSTEXPR_VAR const char* id              = "id";
    static D_CONSTEXPR_VAR const char* class_          = "class";
    static D_CONSTEXPR_VAR const char* style           = "style";
    static D_CONSTEXPR_VAR const char* title           = "title";
    static D_CONSTEXPR_VAR const char* lang            = "lang";
    static D_CONSTEXPR_VAR const char* dir             = "dir";
    static D_CONSTEXPR_VAR const char* hidden          = "hidden";
    static D_CONSTEXPR_VAR const char* tabindex        = "tabindex";
    static D_CONSTEXPR_VAR const char* accesskey       = "accesskey";
    static D_CONSTEXPR_VAR const char* contenteditable = "contenteditable";
    static D_CONSTEXPR_VAR const char* draggable       = "draggable";
    static D_CONSTEXPR_VAR const char* spellcheck      = "spellcheck";
    static D_CONSTEXPR_VAR const char* translate       = "translate";

    static D_CONSTEXPR_VAR const char* href            = "href";
    static D_CONSTEXPR_VAR const char* hreflang        = "hreflang";
    static D_CONSTEXPR_VAR const char* rel             = "rel";
    static D_CONSTEXPR_VAR const char* target          = "target";
    static D_CONSTEXPR_VAR const char* download        = "download";
    static D_CONSTEXPR_VAR const char* referrerpolicy  = "referrerpolicy";

    static D_CONSTEXPR_VAR const char* src             = "src";
    static D_CONSTEXPR_VAR const char* srcset          = "srcset";
    static D_CONSTEXPR_VAR const char* sizes           = "sizes";
    static D_CONSTEXPR_VAR const char* alt             = "alt";
    static D_CONSTEXPR_VAR const char* type_           = "type";
    static D_CONSTEXPR_VAR const char* media           = "media";

    static D_CONSTEXPR_VAR const char* name            = "name";
    static D_CONSTEXPR_VAR const char* value           = "value";
    static D_CONSTEXPR_VAR const char* action          = "action";
    static D_CONSTEXPR_VAR const char* method          = "method";
    static D_CONSTEXPR_VAR const char* for_            = "for";
    static D_CONSTEXPR_VAR const char* enctype         = "enctype";
    static D_CONSTEXPR_VAR const char* autocomplete    = "autocomplete";
    static D_CONSTEXPR_VAR const char* autofocus       = "autofocus";
    static D_CONSTEXPR_VAR const char* disabled        = "disabled";
    static D_CONSTEXPR_VAR const char* readonly_       = "readonly";
    static D_CONSTEXPR_VAR const char* required_       = "required";
    static D_CONSTEXPR_VAR const char* placeholder     = "placeholder";
    static D_CONSTEXPR_VAR const char* checked_        = "checked";
    static D_CONSTEXPR_VAR const char* selected_       = "selected";
    static D_CONSTEXPR_VAR const char* multiple_       = "multiple";
    static D_CONSTEXPR_VAR const char* accept          = "accept";
    static D_CONSTEXPR_VAR const char* pattern         = "pattern";
    static D_CONSTEXPR_VAR const char* min             = "min";
    static D_CONSTEXPR_VAR const char* max             = "max";
    static D_CONSTEXPR_VAR const char* step            = "step";
    static D_CONSTEXPR_VAR const char* maxlength       = "maxlength";
    static D_CONSTEXPR_VAR const char* minlength       = "minlength";

    static D_CONSTEXPR_VAR const char* width           = "width";
    static D_CONSTEXPR_VAR const char* height          = "height";

    // common ARIA / data prefixes (use these for prefix matching).
    static D_CONSTEXPR_VAR const char* aria_prefix     = "aria-";
    static D_CONSTEXPR_VAR const char* data_prefix     = "data-";

}   // namespace attrs


//==============================================================================
// 7.  KIND <-> NAME MAPPING
//==============================================================================

/**
 * @brief Compares two NUL-terminated strings, in a constant expression.
 *
 * @note It is D_CONSTEXPR inline rather than D_CONSTEXPR_INLINE: a constexpr
 *       function is inline already, and D_INLINE's forced inlining, outside
 *       testing, makes GCC refuse this recursive call whenever it runs at run
 *       time.
 *
 * @param[in] _a  the first string.
 * @param[in] _b  the second.
 * @return true if they are equal.
 */
D_CONSTEXPR inline
bool
internal_streq(
    const char* _a,
    const char* _b
)
{
    return ( (*_a == *_b) &&
             ( (*_a == '\0') ||
               (internal_streq(_a + 1,
                               _b + 1)) ) );
}

/**
 * @brief Maps a tag's name, lowercase and case-sensitive, to its element kind.
 *
 * @param[in] _name  the name.
 * @return the kind; unknown for a tag not recognised.
 */
D_CONSTEXPR_INLINE
DHtmlElementKind
html_kind_from_name(
    const char* _name
)
{
    // constant data: exempt from the 100-line limit
    return (!_name)                                  ? DHtmlElementKind::unknown
         : (internal_streq(_name,
                           tags::html_root))  ? DHtmlElementKind::html_root
         : (internal_streq(_name,
                           tags::head))       ? DHtmlElementKind::head
         : (internal_streq(_name,
                           tags::title))      ? DHtmlElementKind::title
         : (internal_streq(_name,
                           tags::base))       ? DHtmlElementKind::base
         : (internal_streq(_name,
                           tags::link_))      ? DHtmlElementKind::link_
         : (internal_streq(_name,
                           tags::meta))       ? DHtmlElementKind::meta
         : (internal_streq(_name,
                           tags::style))      ? DHtmlElementKind::style
         : (internal_streq(_name,
                           tags::script))     ? DHtmlElementKind::script
         : (internal_streq(_name,
                           tags::noscript))   ? DHtmlElementKind::noscript
         : (internal_streq(_name,
                           tags::body))       ? DHtmlElementKind::body
         : (internal_streq(_name,
                           tags::header))     ? DHtmlElementKind::header
         : (internal_streq(_name,
                           tags::nav))        ? DHtmlElementKind::nav
         : (internal_streq(_name,
                           tags::main_))      ? DHtmlElementKind::main_
         : (internal_streq(_name,
                           tags::section))    ? DHtmlElementKind::section
         : (internal_streq(_name,
                           tags::article))    ? DHtmlElementKind::article
         : (internal_streq(_name,
                           tags::aside))      ? DHtmlElementKind::aside
         : (internal_streq(_name,
                           tags::footer))     ? DHtmlElementKind::footer
         : (internal_streq(_name,
                           tags::address))    ? DHtmlElementKind::address
         : (internal_streq(_name,
                           tags::h1))         ? DHtmlElementKind::h1
         : (internal_streq(_name,
                           tags::h2))         ? DHtmlElementKind::h2
         : (internal_streq(_name,
                           tags::h3))         ? DHtmlElementKind::h3
         : (internal_streq(_name,
                           tags::h4))         ? DHtmlElementKind::h4
         : (internal_streq(_name,
                           tags::h5))         ? DHtmlElementKind::h5
         : (internal_streq(_name,
                           tags::h6))         ? DHtmlElementKind::h6
         : (internal_streq(_name,
                           tags::hgroup))     ? DHtmlElementKind::hgroup
         : (internal_streq(_name,
                           tags::p))          ? DHtmlElementKind::p
         : (internal_streq(_name,
                           tags::hr))         ? DHtmlElementKind::hr
         : (internal_streq(_name,
                           tags::pre))        ? DHtmlElementKind::pre
         : (internal_streq(_name,
                           tags::blockquote)) ? DHtmlElementKind::blockquote
         : (internal_streq(_name,
                           tags::ol))         ? DHtmlElementKind::ol
         : (internal_streq(_name,
                           tags::ul))         ? DHtmlElementKind::ul
         : (internal_streq(_name,
                           tags::li))         ? DHtmlElementKind::li
         : (internal_streq(_name,
                           tags::dl))         ? DHtmlElementKind::dl
         : (internal_streq(_name,
                           tags::dt))         ? DHtmlElementKind::dt
         : (internal_streq(_name,
                           tags::dd))         ? DHtmlElementKind::dd
         : (internal_streq(_name,
                           tags::figure))     ? DHtmlElementKind::figure
         : (internal_streq(_name,
                           tags::figcaption)) ? DHtmlElementKind::figcaption
         : (internal_streq(_name,
                           tags::div_))       ? DHtmlElementKind::div_
         : (internal_streq(_name,
                           tags::a))          ? DHtmlElementKind::a
         : (internal_streq(_name,
                           tags::em))         ? DHtmlElementKind::em
         : (internal_streq(_name,
                           tags::strong))     ? DHtmlElementKind::strong
         : (internal_streq(_name,
                           tags::small))      ? DHtmlElementKind::small
         : (internal_streq(_name,
                           tags::s))          ? DHtmlElementKind::s
         : (internal_streq(_name,
                           tags::cite))       ? DHtmlElementKind::cite
         : (internal_streq(_name,
                           tags::q))          ? DHtmlElementKind::q
         : (internal_streq(_name,
                           tags::dfn))        ? DHtmlElementKind::dfn
         : (internal_streq(_name,
                           tags::abbr))       ? DHtmlElementKind::abbr
         : (internal_streq(_name,
                           tags::ruby))       ? DHtmlElementKind::ruby
         : (internal_streq(_name,
                           tags::rt))         ? DHtmlElementKind::rt
         : (internal_streq(_name,
                           tags::rp))         ? DHtmlElementKind::rp
         : (internal_streq(_name,
                           tags::data_))      ? DHtmlElementKind::data_
         : (internal_streq(_name,
                           tags::time_))      ? DHtmlElementKind::time_
         : (internal_streq(_name,
                           tags::code))       ? DHtmlElementKind::code
         : (internal_streq(_name,
                           tags::var_))       ? DHtmlElementKind::var_
         : (internal_streq(_name,
                           tags::samp))       ? DHtmlElementKind::samp
         : (internal_streq(_name,
                           tags::kbd))        ? DHtmlElementKind::kbd
         : (internal_streq(_name,
                           tags::sub))        ? DHtmlElementKind::sub
         : (internal_streq(_name,
                           tags::sup))        ? DHtmlElementKind::sup
         : (internal_streq(_name,
                           tags::i))          ? DHtmlElementKind::i
         : (internal_streq(_name,
                           tags::b))          ? DHtmlElementKind::b
         : (internal_streq(_name,
                           tags::u))          ? DHtmlElementKind::u
         : (internal_streq(_name,
                           tags::mark))       ? DHtmlElementKind::mark
         : (internal_streq(_name,
                           tags::bdi))        ? DHtmlElementKind::bdi
         : (internal_streq(_name,
                           tags::bdo))        ? DHtmlElementKind::bdo
         : (internal_streq(_name,
                           tags::span_))      ? DHtmlElementKind::span_
         : (internal_streq(_name,
                           tags::br))         ? DHtmlElementKind::br
         : (internal_streq(_name,
                           tags::wbr))        ? DHtmlElementKind::wbr
         : (internal_streq(_name,
                           tags::ins))        ? DHtmlElementKind::ins
         : (internal_streq(_name,
                           tags::del_))       ? DHtmlElementKind::del_
         : (internal_streq(_name,
                           tags::img))        ? DHtmlElementKind::img
         : (internal_streq(_name,
                           tags::iframe))     ? DHtmlElementKind::iframe
         : (internal_streq(_name,
                           tags::embed))      ? DHtmlElementKind::embed
         : (internal_streq(_name,
                           tags::object_))    ? DHtmlElementKind::object_
         : (internal_streq(_name,
                           tags::param))      ? DHtmlElementKind::param
         : (internal_streq(_name,
                           tags::video))      ? DHtmlElementKind::video
         : (internal_streq(_name,
                           tags::audio))      ? DHtmlElementKind::audio
         : (internal_streq(_name,
                           tags::source))     ? DHtmlElementKind::source
         : (internal_streq(_name,
                           tags::track))      ? DHtmlElementKind::track
         : (internal_streq(_name,
                           tags::canvas))     ? DHtmlElementKind::canvas
         : (internal_streq(_name,
                           tags::picture))    ? DHtmlElementKind::picture
         : (internal_streq(_name,
                           tags::map_))       ? DHtmlElementKind::map_
         : (internal_streq(_name,
                           tags::area))       ? DHtmlElementKind::area
         : (internal_streq(_name,
                           tags::math))       ? DHtmlElementKind::math
         : (internal_streq(_name,
                           tags::svg))        ? DHtmlElementKind::svg
         : (internal_streq(_name,
                           tags::table))      ? DHtmlElementKind::table
         : (internal_streq(_name,
                           tags::caption))    ? DHtmlElementKind::caption
         : (internal_streq(_name,
                           tags::colgroup))   ? DHtmlElementKind::colgroup
         : (internal_streq(_name,
                           tags::col))        ? DHtmlElementKind::col
         : (internal_streq(_name,
                           tags::tbody))      ? DHtmlElementKind::tbody
         : (internal_streq(_name,
                           tags::thead))      ? DHtmlElementKind::thead
         : (internal_streq(_name,
                           tags::tfoot))      ? DHtmlElementKind::tfoot
         : (internal_streq(_name,
                           tags::tr))         ? DHtmlElementKind::tr
         : (internal_streq(_name,
                           tags::td))         ? DHtmlElementKind::td
         : (internal_streq(_name,
                           tags::th))         ? DHtmlElementKind::th
         : (internal_streq(_name,
                           tags::form))       ? DHtmlElementKind::form
         : (internal_streq(_name,
                           tags::label))      ? DHtmlElementKind::label
         : (internal_streq(_name,
                           tags::input))      ? DHtmlElementKind::input
         : (internal_streq(_name,
                           tags::button))     ? DHtmlElementKind::button
         : (internal_streq(_name,
                           tags::select_))    ? DHtmlElementKind::select_
         : (internal_streq(_name,
                           tags::datalist))   ? DHtmlElementKind::datalist
         : (internal_streq(_name,
                           tags::optgroup))   ? DHtmlElementKind::optgroup
         : (internal_streq(_name,
                           tags::option))     ? DHtmlElementKind::option
         : (internal_streq(_name,
                           tags::textarea))   ? DHtmlElementKind::textarea
         : (internal_streq(_name,
                           tags::output))     ? DHtmlElementKind::output
         : (internal_streq(_name,
                           tags::progress))   ? DHtmlElementKind::progress
         : (internal_streq(_name,
                           tags::meter))      ? DHtmlElementKind::meter
         : (internal_streq(_name,
                           tags::fieldset))   ? DHtmlElementKind::fieldset
         : (internal_streq(_name,
                           tags::legend))     ? DHtmlElementKind::legend
         : (internal_streq(_name,
                           tags::details))    ? DHtmlElementKind::details
         : (internal_streq(_name,
                           tags::summary))    ? DHtmlElementKind::summary
         : (internal_streq(_name,
                           tags::dialog))     ? DHtmlElementKind::dialog
         : (internal_streq(_name,
                           tags::template_))  ? DHtmlElementKind::template_
         : (internal_streq(_name,
                           tags::slot))       ? DHtmlElementKind::slot
         :    DHtmlElementKind::unknown;
}

/**
 * @brief Maps an element kind to its tag's name.
 *
 * @param[in] _k  the kind.
 * @return the name; empty for unknown.
 */
D_CONSTEXPR_INLINE
const char*
name_from_html_kind(
    DHtmlElementKind _k
)
{
    // constant data: exempt from the 100-line limit
    return (_k == DHtmlElementKind::html_root)  ? tags::html_root
         : (_k == DHtmlElementKind::head)       ? tags::head
         : (_k == DHtmlElementKind::title)      ? tags::title
         : (_k == DHtmlElementKind::base)       ? tags::base
         : (_k == DHtmlElementKind::link_)      ? tags::link_
         : (_k == DHtmlElementKind::meta)       ? tags::meta
         : (_k == DHtmlElementKind::style)      ? tags::style
         : (_k == DHtmlElementKind::script)     ? tags::script
         : (_k == DHtmlElementKind::noscript)   ? tags::noscript
         : (_k == DHtmlElementKind::body)       ? tags::body
         : (_k == DHtmlElementKind::header)     ? tags::header
         : (_k == DHtmlElementKind::nav)        ? tags::nav
         : (_k == DHtmlElementKind::main_)      ? tags::main_
         : (_k == DHtmlElementKind::section)    ? tags::section
         : (_k == DHtmlElementKind::article)    ? tags::article
         : (_k == DHtmlElementKind::aside)      ? tags::aside
         : (_k == DHtmlElementKind::footer)     ? tags::footer
         : (_k == DHtmlElementKind::address)    ? tags::address
         : (_k == DHtmlElementKind::h1)         ? tags::h1
         : (_k == DHtmlElementKind::h2)         ? tags::h2
         : (_k == DHtmlElementKind::h3)         ? tags::h3
         : (_k == DHtmlElementKind::h4)         ? tags::h4
         : (_k == DHtmlElementKind::h5)         ? tags::h5
         : (_k == DHtmlElementKind::h6)         ? tags::h6
         : (_k == DHtmlElementKind::hgroup)     ? tags::hgroup
         : (_k == DHtmlElementKind::p)          ? tags::p
         : (_k == DHtmlElementKind::hr)         ? tags::hr
         : (_k == DHtmlElementKind::pre)        ? tags::pre
         : (_k == DHtmlElementKind::blockquote) ? tags::blockquote
         : (_k == DHtmlElementKind::ol)         ? tags::ol
         : (_k == DHtmlElementKind::ul)         ? tags::ul
         : (_k == DHtmlElementKind::li)         ? tags::li
         : (_k == DHtmlElementKind::dl)         ? tags::dl
         : (_k == DHtmlElementKind::dt)         ? tags::dt
         : (_k == DHtmlElementKind::dd)         ? tags::dd
         : (_k == DHtmlElementKind::figure)     ? tags::figure
         : (_k == DHtmlElementKind::figcaption) ? tags::figcaption
         : (_k == DHtmlElementKind::div_)       ? tags::div_
         : (_k == DHtmlElementKind::a)          ? tags::a
         : (_k == DHtmlElementKind::em)         ? tags::em
         : (_k == DHtmlElementKind::strong)     ? tags::strong
         : (_k == DHtmlElementKind::small)      ? tags::small
         : (_k == DHtmlElementKind::s)          ? tags::s
         : (_k == DHtmlElementKind::cite)       ? tags::cite
         : (_k == DHtmlElementKind::q)          ? tags::q
         : (_k == DHtmlElementKind::dfn)        ? tags::dfn
         : (_k == DHtmlElementKind::abbr)       ? tags::abbr
         : (_k == DHtmlElementKind::ruby)       ? tags::ruby
         : (_k == DHtmlElementKind::rt)         ? tags::rt
         : (_k == DHtmlElementKind::rp)         ? tags::rp
         : (_k == DHtmlElementKind::data_)      ? tags::data_
         : (_k == DHtmlElementKind::time_)      ? tags::time_
         : (_k == DHtmlElementKind::code)       ? tags::code
         : (_k == DHtmlElementKind::var_)       ? tags::var_
         : (_k == DHtmlElementKind::samp)       ? tags::samp
         : (_k == DHtmlElementKind::kbd)        ? tags::kbd
         : (_k == DHtmlElementKind::sub)        ? tags::sub
         : (_k == DHtmlElementKind::sup)        ? tags::sup
         : (_k == DHtmlElementKind::i)          ? tags::i
         : (_k == DHtmlElementKind::b)          ? tags::b
         : (_k == DHtmlElementKind::u)          ? tags::u
         : (_k == DHtmlElementKind::mark)       ? tags::mark
         : (_k == DHtmlElementKind::bdi)        ? tags::bdi
         : (_k == DHtmlElementKind::bdo)        ? tags::bdo
         : (_k == DHtmlElementKind::span_)      ? tags::span_
         : (_k == DHtmlElementKind::br)         ? tags::br
         : (_k == DHtmlElementKind::wbr)        ? tags::wbr
         : (_k == DHtmlElementKind::ins)        ? tags::ins
         : (_k == DHtmlElementKind::del_)       ? tags::del_
         : (_k == DHtmlElementKind::img)        ? tags::img
         : (_k == DHtmlElementKind::iframe)     ? tags::iframe
         : (_k == DHtmlElementKind::embed)      ? tags::embed
         : (_k == DHtmlElementKind::object_)    ? tags::object_
         : (_k == DHtmlElementKind::param)      ? tags::param
         : (_k == DHtmlElementKind::video)      ? tags::video
         : (_k == DHtmlElementKind::audio)      ? tags::audio
         : (_k == DHtmlElementKind::source)     ? tags::source
         : (_k == DHtmlElementKind::track)      ? tags::track
         : (_k == DHtmlElementKind::canvas)     ? tags::canvas
         : (_k == DHtmlElementKind::picture)    ? tags::picture
         : (_k == DHtmlElementKind::map_)       ? tags::map_
         : (_k == DHtmlElementKind::area)       ? tags::area
         : (_k == DHtmlElementKind::math)       ? tags::math
         : (_k == DHtmlElementKind::svg)        ? tags::svg
         : (_k == DHtmlElementKind::table)      ? tags::table
         : (_k == DHtmlElementKind::caption)    ? tags::caption
         : (_k == DHtmlElementKind::colgroup)   ? tags::colgroup
         : (_k == DHtmlElementKind::col)        ? tags::col
         : (_k == DHtmlElementKind::tbody)      ? tags::tbody
         : (_k == DHtmlElementKind::thead)      ? tags::thead
         : (_k == DHtmlElementKind::tfoot)      ? tags::tfoot
         : (_k == DHtmlElementKind::tr)         ? tags::tr
         : (_k == DHtmlElementKind::td)         ? tags::td
         : (_k == DHtmlElementKind::th)         ? tags::th
         : (_k == DHtmlElementKind::form)       ? tags::form
         : (_k == DHtmlElementKind::label)      ? tags::label
         : (_k == DHtmlElementKind::input)      ? tags::input
         : (_k == DHtmlElementKind::button)     ? tags::button
         : (_k == DHtmlElementKind::select_)    ? tags::select_
         : (_k == DHtmlElementKind::datalist)   ? tags::datalist
         : (_k == DHtmlElementKind::optgroup)   ? tags::optgroup
         : (_k == DHtmlElementKind::option)     ? tags::option
         : (_k == DHtmlElementKind::textarea)   ? tags::textarea
         : (_k == DHtmlElementKind::output)     ? tags::output
         : (_k == DHtmlElementKind::progress)   ? tags::progress
         : (_k == DHtmlElementKind::meter)      ? tags::meter
         : (_k == DHtmlElementKind::fieldset)   ? tags::fieldset
         : (_k == DHtmlElementKind::legend)     ? tags::legend
         : (_k == DHtmlElementKind::details)    ? tags::details
         : (_k == DHtmlElementKind::summary)    ? tags::summary
         : (_k == DHtmlElementKind::dialog)     ? tags::dialog
         : (_k == DHtmlElementKind::template_)  ? tags::template_
         : (_k == DHtmlElementKind::slot)       ? tags::slot
         :    "";
}

/**
 * @brief Tells whether a tag's name is a void element's.
 *
 * @param[in] _name  the name.
 * @return true if it is.
 */
D_CONSTEXPR_INLINE
bool
is_void_element_name(
    const char* _name
)
{
    return is_void_element_kind(html_kind_from_name(_name));
}

/**
 * @brief Tells whether a tag's name is a block-level element's.
 *
 * @param[in] _name  the name.
 * @return true if it is.
 */
D_CONSTEXPR_INLINE
bool
is_block_element_name(
    const char* _name
)
{
    return is_block_element_kind(html_kind_from_name(_name));
}

/**
 * @brief Tells whether a tag's name is an inline-level element's.
 *
 * @param[in] _name  the name.
 * @return true if it is.
 */
D_CONSTEXPR_INLINE
bool
is_inline_element_name(
    const char* _name
)
{
    return is_inline_element_kind(html_kind_from_name(_name));
}

/**
 * @brief Tells whether a tag's name is a raw-text element's, such as script or
 *        style.
 *
 * @param[in] _name  the name.
 * @return true if it is.
 */
D_CONSTEXPR_INLINE
bool
is_raw_text_element_name(
    const char* _name
)
{
    return is_raw_text_element_kind(html_kind_from_name(_name));
}


//==============================================================================
// 8.  BACKEND TAG DISPATCH
//==============================================================================

// DHtmlBackendTag
//   struct: empty base tag for all HTML backend tag types.
struct DHtmlBackendTag
{};

// DHtmlDefaultBackendTag
//   struct: tag identifying the bundled in-memory HTML backend.
struct DHtmlDefaultBackendTag : DHtmlBackendTag
{};

// DHtmlLibxmlppBackendTag
//   struct: tag identifying a libxml++ HTML-mode adapter backend.
struct DHtmlLibxmlppBackendTag : DHtmlBackendTag
{};

// DHtmlGumboBackendTag
//   struct: tag identifying a gumbo-parser-based backend.
struct DHtmlGumboBackendTag : DHtmlBackendTag
{};

// DHtmlLexborBackendTag
//   struct: tag identifying a Lexbor-based backend.
struct DHtmlLexborBackendTag : DHtmlBackendTag
{};

// DHtmlHtmlcxxBackendTag
//   struct: tag identifying an htmlcxx-based backend.
struct DHtmlHtmlcxxBackendTag : DHtmlBackendTag
{};


//==============================================================================
// 9.  BACKEND DETECTION
//==============================================================================

// is_html_backend
//   trait: detects whether Type is an HTML backend type by
// checking for a nested `DHtmlBackendTag` alias.

NS_END  // html

NS_INTERNAL

    // has_html_backend_tag_helper
    //   trait: SFINAE helper; primary template (failure case).
    template<typename Type,
             typename = void>
    struct has_html_backend_tag_helper
    {
        static D_CONSTEXPR_VAR bool value = false;
    };

    // has_html_backend_tag_helper (specialization)
    //   trait: success case when Type::html_backend_tag exists.
    template<typename Type>
    struct has_html_backend_tag_helper<
        Type,
        void_t<typename Type::html_backend_tag>
    >
    {
        static D_CONSTEXPR_VAR bool value = true;
    };

NS_END  // internal

NS_HTML

// is_html_backend
//   trait: true if Type has a nested DHtmlBackendTag type.
template<typename Type>
struct is_html_backend
{
    static D_CONSTEXPR_VAR bool value =
        internal::has_html_backend_tag_helper<clean_t<Type>>::value;
};

// is_html_backend_v
//   constant: convenience accessor for
// is_html_backend<Type>::value.
#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    static D_CONSTEXPR_VAR bool is_html_backend_v =
        is_html_backend<Type>::value;
#endif


//==============================================================================
// 10. HTML KIND ACCESSOR DETECTION
//==============================================================================

// has_html_kind_method
//   trait: true if Type exposes an `html_kind()` const method
// returning an `DHtmlElementKind` discriminator. This is the
// HTML-specific analogue of XML's `has_kind_method` and is what
// lets generic code branch on element kind without reading the
// tag-name string.
template<typename Type,
         typename = void>
struct has_html_kind_method : std::false_type
{};

template<typename Type>
struct has_html_kind_method<Type, void_t<
    decltype(std::declval<const Type&>().html_kind())
>> : std::true_type
{};

// has_get_html_kind_method
//   trait: true if Type exposes `get_html_kind()` (getter-form).
template<typename Type,
         typename = void>
struct has_get_html_kind_method : std::false_type
{};

template<typename Type>
struct has_get_html_kind_method<Type, void_t<
    decltype(std::declval<const Type&>().get_html_kind())
>> : std::true_type
{};

// has_html_kind_access
//   trait: true if Type exposes html_kind in either form.
template<typename Type>
struct has_html_kind_access
{
    static D_CONSTEXPR_VAR bool value =
        ( (has_html_kind_method<Type>::value) ||
          (has_get_html_kind_method<Type>::value) );
};


//==============================================================================
// 11. CLASS LIST DETECTION
//==============================================================================

// has_class_list_method
//   trait: true if Type exposes `class_list()` const returning
// an iterable of class-name strings.
template<typename Type,
         typename = void>
struct has_class_list_method : std::false_type
{};

template<typename Type>
struct has_class_list_method<Type, void_t<
    decltype(std::declval<const Type&>().class_list())
>> : std::true_type
{};

// has_add_class_method
//   trait: true if Type exposes `add_class(const std::string&)`.
template<typename Type,
         typename = void>
struct has_add_class_method : std::false_type
{};

template<typename Type>
struct has_add_class_method<Type, void_t<
    decltype(std::declval<Type&>().add_class(
        std::declval<const std::string&>()))
>> : std::true_type
{};

// has_remove_class_method
//   trait: true if Type exposes `remove_class(const std::string&)`.
template<typename Type,
         typename = void>
struct has_remove_class_method : std::false_type
{};

template<typename Type>
struct has_remove_class_method<Type, void_t<
    decltype(std::declval<Type&>().remove_class(
        std::declval<const std::string&>()))
>> : std::true_type
{};

// has_has_class_method
//   trait: true if Type exposes `has_class(const std::string&)`
// returning a boolean.
template<typename Type,
         typename = void>
struct has_has_class_method : std::false_type
{};

template<typename Type>
struct has_has_class_method<Type, void_t<
    decltype(std::declval<const Type&>().has_class(
        std::declval<const std::string&>()))
>> : std::true_type
{};

// has_id_method
//   trait: true if Type exposes `get_id()` const returning a
// string-convertible id value. Both `id()` and `get_id()` forms
// detected.
template<typename Type,
         typename = void>
struct has_id_method : std::false_type
{};

template<typename Type>
struct has_id_method<Type, void_t<
    decltype(std::declval<const Type&>().get_id())
>> : std::true_type
{};

// has_set_id_method
//   trait: true if Type exposes `set_id(const std::string&)`.
template<typename Type,
         typename = void>
struct has_set_id_method : std::false_type
{};

template<typename Type>
struct has_set_id_method<Type, void_t<
    decltype(std::declval<Type&>().set_id(
        std::declval<const std::string&>()))
>> : std::true_type
{};

// has_class_support
//   trait: true if Type exposes the full class-list interface
// (has_class + add_class + remove_class).
template<typename Type>
struct has_class_support
{
    static D_CONSTEXPR_VAR bool value =
        ( (has_has_class_method<Type>::value)  &&
          (has_add_class_method<Type>::value)  &&
          (has_remove_class_method<Type>::value) );
};


//==============================================================================
// 12. DOCTYPE & VERSION DETECTION
//==============================================================================

// has_doctype_method
//   trait: true if Type exposes `doctype()` const returning a
// string-convertible DOCTYPE declaration.
template<typename Type,
         typename = void>
struct has_doctype_method : std::false_type
{};

template<typename Type>
struct has_doctype_method<Type, void_t<
    decltype(std::declval<const Type&>().doctype())
>> : std::true_type
{};

// has_get_doctype_method
//   trait: true if Type exposes `get_doctype()` const.
template<typename Type,
         typename = void>
struct has_get_doctype_method : std::false_type
{};

template<typename Type>
struct has_get_doctype_method<Type, void_t<
    decltype(std::declval<const Type&>().get_doctype())
>> : std::true_type
{};

// has_doctype_access
//   trait: true if Type exposes a doctype accessor in either form.
template<typename Type>
struct has_doctype_access
{
    static D_CONSTEXPR_VAR bool value =
        ( (has_doctype_method<Type>::value) ||
          (has_get_doctype_method<Type>::value) );
};

// has_set_doctype_method
//   trait: true if Type exposes `set_doctype(const std::string&)`.
template<typename Type,
         typename = void>
struct has_set_doctype_method : std::false_type
{};

template<typename Type>
struct has_set_doctype_method<Type, void_t<
    decltype(std::declval<Type&>().set_doctype(
        std::declval<const std::string&>()))
>> : std::true_type
{};

// has_html_version_method
//   trait: true if Type exposes `html_version()` const returning
// an `DHtmlVersion` enum value.
template<typename Type,
         typename = void>
struct has_html_version_method : std::false_type
{};

template<typename Type>
struct has_html_version_method<Type, void_t<
    decltype(std::declval<const Type&>().html_version())
>> : std::true_type
{};


//==============================================================================
// 13. HEAD / BODY ACCESSOR DETECTION
//==============================================================================

// has_head_element_method
//   trait: true if Type exposes `head_element()` const returning
// a node-shaped facade for the `<head>` element.
template<typename Type,
         typename = void>
struct has_head_element_method : std::false_type
{};

template<typename Type>
struct has_head_element_method<Type, void_t<
    decltype(std::declval<const Type&>().head_element())
>> : std::true_type
{};

// has_body_element_method
//   trait: true if Type exposes `body_element()` const returning
// a node-shaped facade for the `<body>` element.
template<typename Type,
         typename = void>
struct has_body_element_method : std::false_type
{};

template<typename Type>
struct has_body_element_method<Type, void_t<
    decltype(std::declval<const Type&>().body_element())
>> : std::true_type
{};

// has_title_method
//   trait: true if Type exposes `title()` const returning the
// document title as a string.
template<typename Type,
         typename = void>
struct has_title_method : std::false_type
{};

template<typename Type>
struct has_title_method<Type, void_t<
    decltype(std::declval<const Type&>().title())
>> : std::true_type
{};

// has_set_title_method
//   trait: true if Type exposes `set_title(const std::string&)`.
template<typename Type,
         typename = void>
struct has_set_title_method : std::false_type
{};

template<typename Type>
struct has_set_title_method<Type, void_t<
    decltype(std::declval<Type&>().set_title(
        std::declval<const std::string&>()))
>> : std::true_type
{};

// has_html_dom_shortcuts
//   trait: true if Type exposes head_element + body_element.
template<typename Type>
struct has_html_dom_shortcuts
{
    static D_CONSTEXPR_VAR bool value =
        ( (has_head_element_method<Type>::value) &&
          (has_body_element_method<Type>::value) );
};


//==============================================================================
// 14. HTML ELEMENT CLASSIFICATION
//==============================================================================

// is_html_element
//   trait: true if Type satisfies the XML element protocol AND
// exposes an HTML kind discriminator. The minimum bar is the XML
// element protocol (the type behaves like a tag-attribute-text
// node); the HTML kind accessor is what marks the type as
// HTML-aware. Library backends without an `html_kind()` method
// can still be treated as HTML by wrapping them in `DHtmlElement`
// (which derives from DXmlNode and adds the accessor).
template<typename Type>
struct is_html_element
{
    static D_CONSTEXPR_VAR bool value = ( (xml::is_xml_element<Type>::value) &&
                                          (has_html_kind_access<Type>::value) );
};

// is_html_element_loose
//   trait: looser detection - any XML element is treated as a
// candidate HTML element. Used by adapter code that wants to wrap
// raw XML/DOM types into HTML facades regardless of provenance.
template<typename Type>
struct is_html_element_loose
{
    static D_CONSTEXPR_VAR bool value =
        xml::is_xml_element<Type>::value;
};

// DHtmlElementClass
//   struct: comprehensive classification of an HTML-element-shaped
// type. Aggregates XML node classification with HTML extensions.
template<typename Type>
struct DHtmlElementClass
{
    // identity
    static D_CONSTEXPR_VAR bool is_html_elem      =
        is_html_element<Type>::value;
    static D_CONSTEXPR_VAR bool is_xml_node       =
        ::djinterp::xml::is_xml_node<Type>::value;
    static D_CONSTEXPR_VAR bool is_xml_element    =
        ::djinterp::xml::is_xml_element<Type>::value;

    // HTML semantic accessors
    static D_CONSTEXPR_VAR bool has_html_kind     =
        has_html_kind_access<Type>::value;

    // class list
    static D_CONSTEXPR_VAR bool has_class_list    =
        has_class_list_method<Type>::value;
    static D_CONSTEXPR_VAR bool has_add_class     =
        has_add_class_method<Type>::value;
    static D_CONSTEXPR_VAR bool has_remove_class  =
        has_remove_class_method<Type>::value;
    static D_CONSTEXPR_VAR bool has_has_class     =
        has_has_class_method<Type>::value;
    static D_CONSTEXPR_VAR bool has_full_classes  =
        has_class_support<Type>::value;

    // id
    static D_CONSTEXPR_VAR bool has_id            =
        has_id_method<Type>::value;
    static D_CONSTEXPR_VAR bool has_set_id        =
        has_set_id_method<Type>::value;
};


//==============================================================================
// 15. HTML DOCUMENT CLASSIFICATION
//==============================================================================

// is_html_document
//   trait: true if Type satisfies the XML document protocol AND
// exposes either a doctype accessor or HTML version accessor.
template<typename Type>
struct is_html_document
{
    static D_CONSTEXPR_VAR bool value =
        ( (xml::is_xml_document<Type>::value) &&
          ( (has_doctype_access<Type>::value) ||
            (has_html_version_method<Type>::value) ) );
};

// is_html_document_loose
//   trait: looser detection - any XML document is treated as a
// candidate HTML document.
template<typename Type>
struct is_html_document_loose
{
    static D_CONSTEXPR_VAR bool value =
        xml::is_xml_document<Type>::value;
};

// DHtmlDocumentClass
//   struct: comprehensive classification of an HTML-document-shaped
// type. Aggregates XML document classification with HTML extensions.
template<typename Type>
struct DHtmlDocumentClass
{
    // identity
    static D_CONSTEXPR_VAR bool is_html_doc       =
        is_html_document<Type>::value;
    static D_CONSTEXPR_VAR bool is_xml_doc        =
        ::djinterp::xml::is_xml_document<Type>::value;

    // doctype
    static D_CONSTEXPR_VAR bool has_doctype       =
        has_doctype_access<Type>::value;
    static D_CONSTEXPR_VAR bool has_set_doctype   =
        has_set_doctype_method<Type>::value;

    // version
    static D_CONSTEXPR_VAR bool has_version       =
        has_html_version_method<Type>::value;

    // shortcuts
    static D_CONSTEXPR_VAR bool has_head          =
        has_head_element_method<Type>::value;
    static D_CONSTEXPR_VAR bool has_body          =
        has_body_element_method<Type>::value;
    static D_CONSTEXPR_VAR bool has_dom_shortcuts =
        has_html_dom_shortcuts<Type>::value;
    static D_CONSTEXPR_VAR bool has_title         =
        has_title_method<Type>::value;
    static D_CONSTEXPR_VAR bool has_set_title     =
        has_set_title_method<Type>::value;
};


//==============================================================================
// 16. BACKEND COMPLETENESS DETECTION
//==============================================================================

// has_html_element_type_alias
//   trait: true if Type exposes a nested `element_type` or
// `html_element_type` alias naming the concrete element class.
template<typename Type,
         typename = void>
struct has_html_element_type_alias : std::false_type
{};

template<typename Type>
struct has_html_element_type_alias<Type, void_t<
    typename clean_t<Type>::element_type
>> : std::true_type
{};

// has_html_document_type_alias
//   trait: true if Type exposes a nested `document_type` alias.
template<typename Type,
         typename = void>
struct has_html_document_type_alias : std::false_type
{};

template<typename Type>
struct has_html_document_type_alias<Type, void_t<
    typename clean_t<Type>::document_type
>> : std::true_type
{};

// has_make_html_document_method
//   trait: true if Type exposes a static factory
// `make_html_document()` returning a document_type instance.
template<typename Type,
         typename = void>
struct has_make_html_document_method : std::false_type
{};

template<typename Type>
struct has_make_html_document_method<Type, void_t<
    decltype(clean_t<Type>::make_html_document())
>> : std::true_type
{};

// is_html_backend_complete
//   trait: true if Type exposes the full HTML backend protocol
// (every nested type alias plus the make_html_document factory).
// Stronger than `is_html_backend` (which only checks for the
// backend tag); used by code that needs to confidently
// instantiate `DHtmlElement<Backend>` and
// `DHtmlDocument<Backend>`.
template<typename Type>
struct is_html_backend_complete
{
    static D_CONSTEXPR_VAR bool value =
        ( (has_html_element_type_alias<Type>::value) &&
          (has_html_document_type_alias<Type>::value) );
};


//==============================================================================
// 17. VARIABLE TEMPLATES
//==============================================================================

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES

    template<typename Type>
    D_CONSTEXPR_VAR bool has_html_kind_access_v =
        has_html_kind_access<Type>::value;

    template<typename Type>
    D_CONSTEXPR_VAR bool has_class_support_v =
        has_class_support<Type>::value;

    template<typename Type>
    D_CONSTEXPR_VAR bool has_doctype_access_v =
        has_doctype_access<Type>::value;

    template<typename Type>
    D_CONSTEXPR_VAR bool has_html_version_method_v =
        has_html_version_method<Type>::value;

    template<typename Type>
    D_CONSTEXPR_VAR bool has_html_dom_shortcuts_v =
        has_html_dom_shortcuts<Type>::value;

    template<typename Type>
    D_CONSTEXPR_VAR bool is_html_element_v =
        is_html_element<Type>::value;

    template<typename Type>
    D_CONSTEXPR_VAR bool is_html_element_loose_v =
        is_html_element_loose<Type>::value;

    template<typename Type>
    D_CONSTEXPR_VAR bool is_html_document_v =
        is_html_document<Type>::value;

    template<typename Type>
    D_CONSTEXPR_VAR bool is_html_document_loose_v =
        is_html_document_loose<Type>::value;

    template<typename Type>
    D_CONSTEXPR_VAR bool is_html_backend_complete_v =
        is_html_backend_complete<Type>::value;

#endif  // variable templates


//==============================================================================
// 18. CONCEPTS (C++20)
//==============================================================================

#if D_ENV_CPP_FEATURE_LANG_CONCEPTS

// 18.1   HTML element concepts
//------------------------------------------------------------------------------
// html_element_type
//   concept: satisfied by any type that satisfies the XML element
// protocol AND exposes an html_kind discriminator (either
// `html_kind()` or `get_html_kind()`).
template<typename Type>
concept html_element_type =
    ( (::djinterp::xml::xml_element_type<Type>) &&
      (has_html_kind_access<Type>::value) );

// html_element_loose_type
//   concept: looser variant; any type satisfying the XML element
// protocol is treated as an HTML element candidate. Use when
// adapting third-party DOM types into the HTML facades.
template<typename Type>
concept html_element_loose_type =
       ( ::djinterp::xml::xml_element_type<Type> );

// 18.2   HTML document concepts
//------------------------------------------------------------------------------
// html_document_type
//   concept: satisfied by any type that satisfies the XML document
// protocol AND exposes either a doctype accessor or an HTML
// version accessor.
template<typename Type>
concept html_document_type = ( ( ::djinterp::xml::xml_document_type<Type> ) &&
                               ( ( has_doctype_access<Type>::value ) ||
                                 ( has_html_version_method<Type>::value ) ) );

// html_document_loose_type
//   concept: looser variant; any type satisfying the XML document
// protocol is treated as an HTML document candidate.
template<typename Type>
concept html_document_loose_type =
       ( ::djinterp::xml::xml_document_type<Type> );

// 18.3   Capability concepts (class / id / doctype / dom shortcuts)
//------------------------------------------------------------------------------
// classed_html_element
//   concept: HTML element that exposes the full class-list
// interface (has_class + add_class + remove_class).
template<typename Type>
concept classed_html_element = ( ( html_element_type<Type> ) &&
                                 ( has_class_support<Type>::value ) );

// identifiable_html_element
//   concept: HTML element that exposes both id read and id write
// accessors.
template<typename Type>
concept identifiable_html_element = ( ( html_element_type<Type> )     &&
                                      ( has_id_method<Type>::value )  &&
                                      ( has_set_id_method<Type>::value ) );

// doctype_aware_document
//   concept: HTML document with a doctype accessor.
template<typename Type>
concept doctype_aware_document = ( ( html_document_type<Type> ) &&
                                   ( has_doctype_access<Type>::value ) );

// versioned_html_document
//   concept: HTML document with an DHtmlVersion accessor.
template<typename Type>
concept versioned_html_document = ( ( html_document_type<Type> ) &&
                                    ( has_html_version_method<Type>::value ) );

// dom_shortcut_document
//   concept: HTML document with both head_element and body_element
// accessors.
template<typename Type>
concept dom_shortcut_document = ( ( html_document_type<Type> ) &&
                                  ( has_html_dom_shortcuts<Type>::value ) );

// titled_html_document
//   concept: HTML document with title read+write accessors.
template<typename Type>
concept titled_html_document = ( ( html_document_type<Type> )       &&
                                 ( has_title_method<Type>::value )  &&
                                 ( has_set_title_method<Type>::value ) );

// 18.4   Composite concepts
//------------------------------------------------------------------------------
// full_html_element
//   concept: HTML element exposing every common HTML-side
// accessor (kind + class-list + id read/write).
template<typename Type>
concept full_html_element = ( ( html_element_type<Type> )     &&
                              ( classed_html_element<Type> )  &&
                              ( identifiable_html_element<Type> ) );

// full_html_document
//   concept: HTML document exposing every common HTML-side
// accessor (doctype + version + head/body shortcuts + title).
template<typename Type>
concept full_html_document = ( ( html_document_type<Type> )       &&
                               ( doctype_aware_document<Type> )   &&
                               ( versioned_html_document<Type> )  &&
                               ( dom_shortcut_document<Type> )    &&
                               ( titled_html_document<Type> ) );

// 18.5   HTML backend concepts
//------------------------------------------------------------------------------
// html_backend_type
//   concept: satisfied by any type tagged with `DHtmlBackendTag`
// (i.e. any type for which `is_html_backend<T>::value` is true).
template<typename Type>
concept html_backend_type =
       ( is_html_backend<Type>::value );

// complete_html_backend
//   concept: an HTML backend that additionally exposes the full
// nested-type-alias protocol AND a make_html_document factory.
// Code that needs to instantiate `DHtmlDocument<Backend>` from
// scratch should constrain on this concept.
template<typename Type>
concept complete_html_backend =
    ( ( html_backend_type<Type> )                &&
      ( is_html_backend_complete<Type>::value )  &&
      ( has_make_html_document_method<Type>::value ) );

#endif  // D_ENV_CPP_FEATURE_LANG_CONCEPTS

NS_END  // html

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_TEXT_HTML_HPP
