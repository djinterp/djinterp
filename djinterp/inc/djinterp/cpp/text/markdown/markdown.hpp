/*******************************************************************************
* djinterp [text]                                                   markdown.hpp
*
* Foundational Markdown module for the djinterp framework.
*   Models a CommonMark-aligned bipartite AST: documents contain *blocks*
* (paragraphs, headings, code blocks, lists, blockquotes, tables, etc.), which
* contain *inlines* (text, emphasis, links, images, code spans, etc.) and/or
* other blocks. The structure is deliberately distinct from `xml.hpp` /
* `html.hpp` - markdown is not a tagged-element format, so inheriting from the
* XML facades would conflate two different content models.
*
*   Zero overhead:
*     - Block kind and inline kind enums are `re_std::uint8_t`-backed.
*     - Category and classification predicates are `D_CONSTEXPR` and
*       fold to compile-time constants when the kind is known
*       statically.
*     - The bundled default backend stores blocks and inlines in a
*       single node type with optional fields; backends targeting
*       real parsers (cmark, md4c, maddy, hoedown, mmark) are free
*       to use distinct types.
*
*   Library agnosticism. This header pulls in nothing beyond the standard
* library. The trait layer (`markdown_template_traits.hpp`) detects backend
* types structurally so any third-party AST can plug in.
*
*   Flavours. The runtime `DMarkdownFlavor` enum identifies the document's
* target dialect (CommonMark, GitHub Flavored, GitLab, Pandoc, MultiMarkdown,
* kramdown, Markdown Extra). A full compile-time-policy `markdown_dialect<Flag>`
* template, mirroring `DHtmlDialect`, is a likely follow-on.
*
* HOW TO USE
* ----------
*   Include markdown_template.hpp to build documents; this header alone gives
* the block and inline kinds and their classifiers, the flavours, and the
* backend tag.
*
* OPTIONS
* -------
*   The flavour (DMarkdownFlavor) a document carries, set at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/text/markdown/markdown.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.10
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SHARED TYPES & CONSTANTS
    ------------------------
2.  FLAVOUR & RENDER TARGET ENUMS
    -----------------------------
3.  BLOCK KIND ENUM
    ---------------
4.  INLINE KIND ENUM
    ----------------
5.  BLOCK CATEGORY CLASSIFICATION
    -----------------------------
6.  INLINE CATEGORY CLASSIFICATION
    ------------------------------
7.  HEADING / LIST / CODE FENCE STYLE
    ---------------------------------
8.  BACKEND TAG DISPATCH
    --------------------
9.  BACKEND DETECTION
    -----------------
10. SUB-MODULE INCLUDES
    -------------------
*/

#ifndef DJINTERP_TEXT_MARKDOWN_HPP
#define DJINTERP_TEXT_MARKDOWN_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
// djinterp
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
// djinterp
#include "../../djinterp.hpp"    // framework root
#include "./markdown_codes.hpp"  // its enums' values
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint8_t


//==============================================================================
// 1.  SHARED TYPES & CONSTANTS
//==============================================================================

NS_DJINTERP

NS_MARKDOWN

// DMarkdownString
//   type: alias for the string type used throughout the
// markdown module. `std::string` matches the rest of the
// framework.
using DMarkdownString = std::string;

// DMarkdownSize
//   type: alias for the size type used for counts and indices.
using DMarkdownSize   = std::size_t;

// D_MARKDOWN_DEFAULT_INDENT
//   constant: default whitespace string used per indentation
// level when serialising markdown source.
#ifndef D_MARKDOWN_DEFAULT_INDENT
    #define D_MARKDOWN_DEFAULT_INDENT       "  "
#endif  // D_MARKDOWN_DEFAULT_INDENT

// D_MARKDOWN_DEFAULT_BULLET
//   constant: default bullet character for unordered lists.
// CommonMark allows `-`, `+`, or `*`; `-` is the convention.
#ifndef D_MARKDOWN_DEFAULT_BULLET
    #define D_MARKDOWN_DEFAULT_BULLET       '-'
#endif  // D_MARKDOWN_DEFAULT_BULLET

// D_MARKDOWN_DEFAULT_FENCE
//   constant: default fence character for fenced code blocks.
// CommonMark allows backtick or tilde.
#ifndef D_MARKDOWN_DEFAULT_FENCE
    #define D_MARKDOWN_DEFAULT_FENCE        '`'
#endif  // D_MARKDOWN_DEFAULT_FENCE

// D_MARKDOWN_DEFAULT_FENCE_LENGTH
//   constant: minimum fence length for fenced code blocks.
#ifndef D_MARKDOWN_DEFAULT_FENCE_LENGTH
    #define D_MARKDOWN_DEFAULT_FENCE_LENGTH 3
#endif  // D_MARKDOWN_DEFAULT_FENCE_LENGTH


//==============================================================================
// 2.  FLAVOUR & RENDER TARGET ENUMS
//==============================================================================

// DMarkdownFlavor
//   enum: identifies the document's target markdown dialect.
// Drives which extensions (tables, strikethrough, task lists,
// footnotes, math, etc.) are parsed and rendered.
enum class DMarkdownFlavor : re_std::uint8_t
{
    commonmark,         // CommonMark 0.30 baseline
    github,             // GitHub Flavored Markdown (GFM)
    gitlab,             // GitLab Flavored Markdown (GLFM)
    pandoc,             // Pandoc-extended markdown
    multimarkdown,      // MultiMarkdown (MMD)
    kramdown,           // kramdown (Jekyll default)
    markdown_extra,     // PHP Markdown Extra
    djot,               // Djot (CommonMark successor proposal)
    custom,             // user-defined extension set
    unspecified
};

// DMarkdownRenderTarget
//   enum: identifies an output format for document rendering.
// Documents expose `render_to_*` methods per target; backends
// implement whichever they support.
enum class DMarkdownRenderTarget : re_std::uint8_t
{
    markdown,           // round-trip to markdown source
    html,               // HTML4 / HTML5 fragment
    xhtml,              // XHTML fragment
    xml,                // CommonMark XML AST format
    plaintext,          // strip all formatting
    terminal_ansi,      // ANSI-coloured terminal output
    latex,              // LaTeX source
    json,               // structured AST as JSON
    unknown
};


//==============================================================================
// 3.  BLOCK KIND ENUM
//==============================================================================

// DMarkdownBlockKind
//   enum: discriminator for every standard markdown block-level
// element. Backed by `re_std::uint8_t`. The `unknown` value is
// used for elements not in this list (custom directives,
// flavour-specific extensions not yet modelled).
enum class DMarkdownBlockKind : re_std::uint8_t
{
    // document root
    document,

    // headings
    heading_1, heading_2, heading_3, heading_4, heading_5, heading_6,

    // paragraphs and breaks
    paragraph,
    thematic_break,             // ---, ***, ___

    // code
    indented_code_block,        // 4-space indented
    fenced_code_block,          // ``` or ~~~

    // quoted / containers
    block_quote,

    // lists
    ordered_list,
    unordered_list,
    list_item,
    task_list_item,             // GFM extension

    // tables (GFM / Pandoc / MMD)
    table,
    table_header,
    table_body,
    table_row,
    table_cell,

    // raw passthrough
    html_block,
    raw_block,                  // generic raw block (Pandoc)

    // references
    link_reference_definition,
    footnote_definition,        // Pandoc / GFM

    // definitions (Pandoc / Markdown Extra)
    definition_list,
    definition_term,
    definition_description,

    // math (Pandoc / KaTeX-flavoured)
    math_block,                 // $$...$$ or ```math

    // metadata
    yaml_front_matter,          // --- ... --- at top of doc
    toml_front_matter,          // +++ ... +++ at top of doc

    // sentinel
    unknown = 255
};


//==============================================================================
// 4.  INLINE KIND ENUM
//==============================================================================

// DMarkdownInlineKind
//   enum: discriminator for every standard markdown
// inline-level element. Backed by `re_std::uint8_t`.
enum class DMarkdownInlineKind : re_std::uint8_t
{
    // text
    text,                       // plain text run
    soft_break,                 // newline rendered as space
    hard_break,                 // two spaces + newline / `\` + newline

    // emphasis
    emphasis,                   // *text* or _text_
    strong,                     // **text** or __text__
    strikethrough,              // ~~text~~ (GFM)
    highlight,                  // ==text== (Pandoc)
    subscript,                  // ~text~ (Pandoc)
    superscript,                // ^text^ (Pandoc)
    underline,                  // some flavours

    // code
    code_span,                  // `code`

    // links / refs
    link,                       // [text](url) or reference
    image,                      // ![alt](url)
    autolink,                   // <https://example.com>
    autolink_email,             // <user@example.com>
    footnote_reference,         // [^name]
    citation,                   // [@key] (Pandoc)

    // raw / passthrough
    html_inline,                // raw inline HTML
    entity,                     // &amp; &#x20; etc.
    hard_line_break,            // explicit line break

    // math
    math_inline,                // $...$

    // mentions / shortcodes (GitHub / Discord / Slack)
    mention_user,               // @user
    mention_team,               // @team
    issue_reference,            // #123
    emoji_shortcode,            // :smile:

    // sentinel
    unknown = 255
};


//==============================================================================
// 5.  BLOCK CATEGORY CLASSIFICATION
//==============================================================================

// DMarkdownBlockCategory
//   enum: bitmask describing the categorical properties of a block. Backed by
// `unsigned`. Values: markdown_codes.hpp, 1.
enum DMarkdownBlockCategory : unsigned
{
    mbc_none          = D_MARKDOWN_BLOCK_CATEGORY_MBC_NONE_V,
    mbc_leaf          = D_MARKDOWN_BLOCK_CATEGORY_MBC_LEAF_V,
    mbc_container     = D_MARKDOWN_BLOCK_CATEGORY_MBC_CONTAINER_V,
    mbc_heading       = D_MARKDOWN_BLOCK_CATEGORY_MBC_HEADING_V,
    mbc_code          = D_MARKDOWN_BLOCK_CATEGORY_MBC_CODE_V,
    mbc_list          = D_MARKDOWN_BLOCK_CATEGORY_MBC_LIST_V,
    mbc_list_item     = D_MARKDOWN_BLOCK_CATEGORY_MBC_LIST_ITEM_V,
    mbc_table         = D_MARKDOWN_BLOCK_CATEGORY_MBC_TABLE_V,
    mbc_quote         = D_MARKDOWN_BLOCK_CATEGORY_MBC_QUOTE_V,
    mbc_definition    = D_MARKDOWN_BLOCK_CATEGORY_MBC_DEFINITION_V,
    mbc_metadata      = D_MARKDOWN_BLOCK_CATEGORY_MBC_METADATA_V,
    mbc_math          = D_MARKDOWN_BLOCK_CATEGORY_MBC_MATH_V,
    mbc_raw           = D_MARKDOWN_BLOCK_CATEGORY_MBC_RAW_V,
    mbc_inline_holder = D_MARKDOWN_BLOCK_CATEGORY_MBC_INLINE_HOLDER_V,
    mbc_block_holder  = D_MARKDOWN_BLOCK_CATEGORY_MBC_BLOCK_HOLDER_V
};

/**
 * @brief Gives a block kind's category mask.
 *
 * @param[in] _k  the kind.
 * @return the mask.
 */
D_CONSTEXPR_INLINE
unsigned
markdown_category_for_block_kind(
    DMarkdownBlockKind _k
)
{
    using K = DMarkdownBlockKind;

    return (_k == K::document)        ? (mbc_container | mbc_block_holder)

         : ( (_k == K::heading_1)  ||
             (_k == K::heading_2)  ||
             (_k == K::heading_3)  ||
             (_k == K::heading_4)  ||
             (_k == K::heading_5)  ||
             (_k == K::heading_6) )
                                      ? (mbc_leaf | mbc_heading
                                         | mbc_inline_holder)

         : (_k == K::paragraph)       ? (mbc_leaf | mbc_inline_holder)
         : (_k == K::thematic_break)  ? (mbc_leaf)

         : (_k == K::indented_code_block) ? (mbc_leaf | mbc_code)
         : (_k == K::fenced_code_block)   ? (mbc_leaf | mbc_code)

         : (_k == K::block_quote)     ? (mbc_container | mbc_quote
                                         | mbc_block_holder)

         : (_k == K::ordered_list)    ? (mbc_container | mbc_list
                                         | mbc_block_holder)
         : (_k == K::unordered_list)  ? (mbc_container | mbc_list
                                         | mbc_block_holder)
         : (_k == K::list_item)       ? (mbc_container | mbc_list_item
                                         | mbc_block_holder)
         : (_k == K::task_list_item)  ? (mbc_container | mbc_list_item
                                         | mbc_block_holder)

         : (_k == K::table)           ? (mbc_container | mbc_table
                                         | mbc_block_holder)
         : (_k == K::table_header)    ? (mbc_container | mbc_table
                                         | mbc_block_holder)
         : (_k == K::table_body)      ? (mbc_container | mbc_table
                                         | mbc_block_holder)
         : (_k == K::table_row)       ? (mbc_container | mbc_table
                                         | mbc_block_holder)
         : (_k == K::table_cell)      ? (mbc_leaf | mbc_table
                                         | mbc_inline_holder)

         : (_k == K::html_block)      ? (mbc_leaf | mbc_raw)
         : (_k == K::raw_block)       ? (mbc_leaf | mbc_raw)

         : (_k == K::link_reference_definition) ? (mbc_leaf)
         : (_k == K::footnote_definition)       ? (mbc_container
                                                   | mbc_block_holder)

         : (_k == K::definition_list)        ? (mbc_container | mbc_definition
                                                | mbc_block_holder)
         : (_k == K::definition_term)        ? (mbc_leaf | mbc_definition
                                                | mbc_inline_holder)
         : (_k == K::definition_description) ? (mbc_container | mbc_definition
                                                | mbc_block_holder)

         : (_k == K::math_block)             ? (mbc_leaf | mbc_math
                                                | mbc_code)

         : (_k == K::yaml_front_matter)      ? (mbc_leaf | mbc_metadata
                                                | mbc_raw)
         : (_k == K::toml_front_matter)      ? (mbc_leaf | mbc_metadata
                                                | mbc_raw)

         : mbc_none;
}

/**
 * @brief Tells whether a block kind contains other blocks.
 *
 * @param[in] _k  the kind.
 * @return true if it does.
 */
D_CONSTEXPR_INLINE
bool
is_container_block_kind(
    DMarkdownBlockKind _k
)
{
    return ((markdown_category_for_block_kind(_k) & mbc_container) != 0u);
}

/**
 * @brief Tells whether a block kind is a leaf: no nested blocks, though it may
 *        hold inlines.
 *
 * @param[in] _k  the kind.
 * @return true if it is.
 */
D_CONSTEXPR_INLINE
bool
is_leaf_block_kind(
    DMarkdownBlockKind _k
)
{
    return ((markdown_category_for_block_kind(_k) & mbc_leaf) != 0u);
}

/**
 * @brief Tells whether a block kind is a heading, heading_1 to heading_6.
 *
 * @param[in] _k  the kind.
 * @return true if it is.
 */
D_CONSTEXPR_INLINE
bool
is_heading_block_kind(
    DMarkdownBlockKind _k
)
{
    return ((markdown_category_for_block_kind(_k) & mbc_heading) != 0u);
}

/**
 * @brief Tells whether a block kind is code: an indented or fenced code block,
 *        or a math block, whose raw text is kept as code's is.
 *
 * @param[in] _k  the kind.
 * @return true if it is.
 */
D_CONSTEXPR_INLINE
bool
is_code_block_kind(
    DMarkdownBlockKind _k
)
{
    return ((markdown_category_for_block_kind(_k) & mbc_code) != 0u);
}

/**
 * @brief Tells whether a block kind is a list, ordered or unordered;
 *        is_list_item_block_kind answers for the items.
 *
 * @param[in] _k  the kind.
 * @return true if it is.
 */
D_CONSTEXPR_INLINE
bool
is_list_block_kind(
    DMarkdownBlockKind _k
)
{
    return ((markdown_category_for_block_kind(_k) & mbc_list) != 0u);
}

/**
 * @brief Tells whether a block kind is a list item, plain or a task.
 *
 * @param[in] _k  the kind.
 * @return true if it is.
 */
D_CONSTEXPR_INLINE
bool
is_list_item_block_kind(
    DMarkdownBlockKind _k
)
{
    return ((markdown_category_for_block_kind(_k) & mbc_list_item) != 0u);
}

/**
 * @brief Tells whether a block kind belongs to the table model.
 *
 * @param[in] _k  the kind.
 * @return true if it does.
 */
D_CONSTEXPR_INLINE
bool
is_table_block_kind(
    DMarkdownBlockKind _k
)
{
    return ((markdown_category_for_block_kind(_k) & mbc_table) != 0u);
}

/**
 * @brief Gives a heading kind's level.
 *
 * @param[in] _k  the kind.
 * @return 1 to 6 for heading_1 to heading_6; 0 for any other kind.
 */
D_CONSTEXPR_INLINE
int
heading_level_from_kind(
    DMarkdownBlockKind _k
)
{
    using K = DMarkdownBlockKind;

    return (_k == K::heading_1) ? 1
         : (_k == K::heading_2) ? 2
         : (_k == K::heading_3) ? 3
         : (_k == K::heading_4) ? 4
         : (_k == K::heading_5) ? 5
         : (_k == K::heading_6) ? 6
         :                        0;
}

/**
 * @brief Gives the heading kind for a level, the inverse of
 *        heading_level_from_kind.
 *
 * @param[in] _level  the level.
 * @return the kind; unknown for a level outside 1 to 6.
 */
D_CONSTEXPR_INLINE
DMarkdownBlockKind
heading_kind_from_level(
    int _level
)
{
    using K = DMarkdownBlockKind;

    return (_level == 1) ? K::heading_1
         : (_level == 2) ? K::heading_2
         : (_level == 3) ? K::heading_3
         : (_level == 4) ? K::heading_4
         : (_level == 5) ? K::heading_5
         : (_level == 6) ? K::heading_6
         :                 K::unknown;
}


//==============================================================================
// 6.  INLINE CATEGORY CLASSIFICATION
//==============================================================================

// DMarkdownInlineCategory
//   enum: bitmask describing the categorical properties of an inline. Backed by
// `unsigned`. Values: markdown_codes.hpp, 2.
enum DMarkdownInlineCategory : unsigned
{
    mic_none      = D_MARKDOWN_INLINE_CATEGORY_MIC_NONE_V,
    mic_atomic    = D_MARKDOWN_INLINE_CATEGORY_MIC_ATOMIC_V,
    mic_container = D_MARKDOWN_INLINE_CATEGORY_MIC_CONTAINER_V,
    mic_emphasis  = D_MARKDOWN_INLINE_CATEGORY_MIC_EMPHASIS_V,
    mic_strong    = D_MARKDOWN_INLINE_CATEGORY_MIC_STRONG_V,
    mic_link      = D_MARKDOWN_INLINE_CATEGORY_MIC_LINK_V,
    mic_image     = D_MARKDOWN_INLINE_CATEGORY_MIC_IMAGE_V,
    mic_code      = D_MARKDOWN_INLINE_CATEGORY_MIC_CODE_V,
    mic_break     = D_MARKDOWN_INLINE_CATEGORY_MIC_BREAK_V,
    mic_raw       = D_MARKDOWN_INLINE_CATEGORY_MIC_RAW_V,
    mic_reference = D_MARKDOWN_INLINE_CATEGORY_MIC_REFERENCE_V,
    mic_math      = D_MARKDOWN_INLINE_CATEGORY_MIC_MATH_V,
    mic_mention   = D_MARKDOWN_INLINE_CATEGORY_MIC_MENTION_V
};

/**
 * @brief Gives an inline kind's category mask.
 *
 * @param[in] _k  the kind.
 * @return the mask.
 */
D_CONSTEXPR_INLINE
unsigned
markdown_category_for_inline_kind(
    DMarkdownInlineKind _k
)
{
    using K = DMarkdownInlineKind;

    return (_k == K::text)               ? (mic_atomic)
         : (_k == K::soft_break)         ? (mic_atomic | mic_break)
         : (_k == K::hard_break)         ? (mic_atomic | mic_break)
         : (_k == K::hard_line_break)    ? (mic_atomic | mic_break)

         : (_k == K::emphasis)           ? (mic_container | mic_emphasis)
         : (_k == K::strong)             ? (mic_container | mic_strong)
         : (_k == K::strikethrough)      ? (mic_container | mic_emphasis)
         : (_k == K::highlight)          ? (mic_container | mic_emphasis)
         : (_k == K::subscript)          ? (mic_container | mic_emphasis)
         : (_k == K::superscript)        ? (mic_container | mic_emphasis)
         : (_k == K::underline)          ? (mic_container | mic_emphasis)

         : (_k == K::code_span)          ? (mic_atomic | mic_code)

         : (_k == K::link)               ? (mic_container | mic_link)
         : (_k == K::image)              ? (mic_atomic | mic_image)
         : (_k == K::autolink)           ? (mic_atomic | mic_link)
         : (_k == K::autolink_email)     ? (mic_atomic | mic_link)
         : (_k == K::footnote_reference) ? (mic_atomic | mic_reference)
         : (_k == K::citation)           ? (mic_atomic | mic_reference)

         : (_k == K::html_inline)        ? (mic_atomic | mic_raw)
         : (_k == K::entity)             ? (mic_atomic | mic_raw)

         : (_k == K::math_inline)        ? (mic_atomic | mic_math)

         : (_k == K::mention_user)       ? (mic_atomic | mic_mention)
         : (_k == K::mention_team)       ? (mic_atomic | mic_mention)
         : (_k == K::issue_reference)    ? (mic_atomic | mic_mention)
         : (_k == K::emoji_shortcode)    ? (mic_atomic | mic_mention)

         :    mic_none;
}

/**
 * @brief Tells whether an inline kind holds no nested inlines.
 *
 * @param[in] _k  the kind.
 * @return true if it holds none.
 */
D_CONSTEXPR_INLINE
bool
is_atomic_inline_kind(
    DMarkdownInlineKind _k
)
{
    return ((markdown_category_for_inline_kind(_k) & mic_atomic) != 0u);
}

/**
 * @brief Tells whether an inline kind wraps other inlines.
 *
 * @param[in] _k  the kind.
 * @return true if it does.
 */
D_CONSTEXPR_INLINE
bool
is_container_inline_kind(
    DMarkdownInlineKind _k
)
{
    return ((markdown_category_for_inline_kind(_k) & mic_container) != 0u);
}

/**
 * @brief Tells whether an inline kind is emphasis of some sort: em, strong,
 *        strikethrough, highlight, sub, sup or underline.
 *
 * @param[in] _k  the kind.
 * @return true if it is.
 */
D_CONSTEXPR_INLINE
bool
is_emphasis_inline_kind(
    DMarkdownInlineKind _k
)
{
    return ( (markdown_category_for_inline_kind(_k)
              & (mic_emphasis | mic_strong)) != 0u );
}

/**
 * @brief Tells whether an inline kind is a link: link, autolink or
 *        autolink_email.
 *
 * @param[in] _k  the kind.
 * @return true if it is.
 */
D_CONSTEXPR_INLINE
bool
is_link_inline_kind(
    DMarkdownInlineKind _k
)
{
    return ((markdown_category_for_inline_kind(_k) & mic_link) != 0u);
}

/**
 * @brief Tells whether an inline kind is an image.
 *
 * @param[in] _k  the kind.
 * @return true for image alone.
 */
D_CONSTEXPR_INLINE
bool
is_image_inline_kind(
    DMarkdownInlineKind _k
)
{
    return ((markdown_category_for_inline_kind(_k) & mic_image) != 0u);
}

/**
 * @brief Tells whether an inline kind is a break: soft_break, hard_break or
 *        hard_line_break.
 *
 * @param[in] _k  the kind.
 * @return true if it is.
 */
D_CONSTEXPR_INLINE
bool
is_break_inline_kind(
    DMarkdownInlineKind _k
)
{
    return ((markdown_category_for_inline_kind(_k) & mic_break) != 0u);
}


//==============================================================================
// 7.  HEADING / LIST / CODE FENCE STYLE
//==============================================================================

// DMarkdownHeadingStyle
//   enum: ATX (`# Heading`) vs Setext (`Heading\n=======`).
enum class DMarkdownHeadingStyle : re_std::uint8_t
{
    atx,            // # H1, ## H2, ...
    atx_closed,     // # H1 #, ## H2 ##, ...
    setext,         // H1\n=== or H2\n---
    auto_choose     // ATX for h3-h6, setext for h1-h2
};

// DMarkdownListStyle
//   enum: which bullet character / numeral style to use.
enum class DMarkdownListStyle : re_std::uint8_t
{
    dash,           // -
    plus,           // +
    asterisk,       // *
    period_number,  // 1.
    paren_number    // 1)
};

// DMarkdownCodeFenceStyle
//   enum: backtick or tilde fences for fenced code blocks.
enum class DMarkdownCodeFenceStyle : re_std::uint8_t
{
    backtick,       // ```
    tilde,          // ~~~
    indented        // 4-space indented (no fence)
};

// DMarkdownTableAlignment
//   enum: per-column alignment for table cells.
enum class DMarkdownTableAlignment : re_std::uint8_t
{
    none,
    left,           // :---
    center,         // :---:
    right           // ---:
};

// DMarkdownTableForm
//   enum: how render_to_markdown writes a table. CommonMark has no tables
// and shows a pipe table as text, but passes an HTML block through; the
// flavours with tables read a pipe table. by_flavor writes a pipe table
// where the document's flavour has them, and HTML where it does not
// (CommonMark, custom, unspecified). A table a pipe table cannot hold - no
// header row, two of them, a row longer than the header, a line break in a
// cell - is written as HTML in every form.
enum class DMarkdownTableForm : re_std::uint8_t
{
    by_flavor,      // pipe where the flavour has tables, else HTML
    pipe,           // | a | b |, always
    html            // <table>, always
};

/**
 * @brief Tells whether a flavour reads pipe tables: GitHub's, GitLab's,
 *        Pandoc's, MultiMarkdown, kramdown, Markdown Extra and Djot do.
 *
 * @param[in] _flavor  the flavour.
 * @return false for CommonMark, a custom set and an unspecified one, which are
 *         not assumed to.
 */
D_CONSTEXPR_INLINE
bool
markdown_flavor_has_pipe_tables(
    DMarkdownFlavor _flavor
)
{
    return ( (_flavor == DMarkdownFlavor::github)          ||
             (_flavor == DMarkdownFlavor::gitlab)          ||
             (_flavor == DMarkdownFlavor::pandoc)          ||
             (_flavor == DMarkdownFlavor::multimarkdown)   ||
             (_flavor == DMarkdownFlavor::kramdown)        ||
             (_flavor == DMarkdownFlavor::markdown_extra)  ||
             (_flavor == DMarkdownFlavor::djot) );
}


//==============================================================================
// 8.  BACKEND TAG DISPATCH
//==============================================================================

// DMarkdownBackendTag
//   struct: empty base tag for all markdown backend tag types.
struct DMarkdownBackendTag
{};

// DMarkdownDefaultBackendTag
//   struct: tag identifying the bundled in-memory backend.
struct DMarkdownDefaultBackendTag : DMarkdownBackendTag
{};

// DMarkdownCmarkBackendTag
//   struct: tag identifying a libcmark-based adapter backend.
struct DMarkdownCmarkBackendTag : DMarkdownBackendTag
{};

// DMarkdownMd4cBackendTag
//   struct: tag identifying an md4c-based adapter backend.
struct DMarkdownMd4cBackendTag : DMarkdownBackendTag
{};

// DMarkdownMaddyBackendTag
//   struct: tag identifying a maddy-based adapter backend.
struct DMarkdownMaddyBackendTag : DMarkdownBackendTag
{};

// DMarkdownHoedownBackendTag
//   struct: tag identifying a hoedown-based adapter backend.
struct DMarkdownHoedownBackendTag : DMarkdownBackendTag
{};

// DMarkdownMmarkBackendTag
//   struct: tag identifying a mmark / cmark-gfm-based adapter
// backend.
struct DMarkdownMmarkBackendTag : DMarkdownBackendTag
{};


//==============================================================================
// 9.  BACKEND DETECTION
//==============================================================================

NS_END  // markdown
NS_INTERNAL

    // has_markdown_backend_tag_helper
    //   trait: SFINAE helper detecting a nested
    // `DMarkdownBackendTag` alias. Primary template (failure).
    template<typename Type,
             typename = void>
    struct has_markdown_backend_tag_helper
    {
        static D_CONSTEXPR_VAR bool value = false;
    };

    // has_markdown_backend_tag_helper (specialization)
    //   trait: success case.
    template<typename Type>
    struct has_markdown_backend_tag_helper<
        Type,
        void_t<typename Type::markdown_backend_tag>
    >
    {
        static D_CONSTEXPR_VAR bool value = true;
    };

NS_END  // internal
NS_MARKDOWN

// is_markdown_backend
//   trait: true if `Type` has a nested
// `DMarkdownBackendTag` type.
template<typename    Type>
struct is_markdown_backend
{
    static D_CONSTEXPR_VAR bool value =
        ::djinterp::internal::has_markdown_backend_tag_helper<
                clean_t<Type>>::value;
};

// is_markdown_backend_v
//   constant: convenience accessor.
#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    static D_CONSTEXPR_VAR bool is_markdown_backend_v =
        is_markdown_backend<Type>::value;
#endif

NS_END  // markdown
NS_END  // djinterp


//==============================================================================
// 10. SUB-MODULE INCLUDES
//==============================================================================

// djinterp
#include "./markdown_template_traits.hpp"    // void_t, clean_t
#include "./markdown_template.hpp"           // is_heading_block_kind,
                                             // is_list_block_kind
#include "./markdown_template_concepts.hpp"  // DMarkdownString, DMarkdownSize

#endif  // floor, for now


#endif  // DJINTERP_TEXT_MARKDOWN_HPP
