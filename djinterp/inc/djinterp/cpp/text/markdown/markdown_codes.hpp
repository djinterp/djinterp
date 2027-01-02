/*******************************************************************************
* djinterp [text]                                             markdown_codes.hpp
*
* The values of markdown.hpp's enums, as #defines: DMarkdownBlockCategory and
* DMarkdownInlineCategory. Each value is defined and commented here and nowhere
* else: markdown.hpp's enums take their values from these names. This file
* includes nothing and defines nothing but these names, each ending in _V, so a
* program can take every value without the module, and any value works in #if.
*
* HOW TO USE
* ----------
*     #include "djinterp/cpp/text/markdown/markdown_codes.hpp"
*
*     if ((categories & D_MARKDOWN_BLOCK_CATEGORY_MBC_LEAF_V) != 0u)
*     {
*         ...
*     }
*
*   or include markdown.hpp, which includes this file.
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
* path:      /inc/djinterp/cpp/text/markdown/markdown_codes.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DMarkdownBlockCategory
    ----------------------
    1.  D_MARKDOWN_BLOCK_CATEGORY_MBC_NONE_V
    2.  D_MARKDOWN_BLOCK_CATEGORY_MBC_LEAF_V
    3.  D_MARKDOWN_BLOCK_CATEGORY_MBC_CONTAINER_V
    4.  D_MARKDOWN_BLOCK_CATEGORY_MBC_HEADING_V
    5.  D_MARKDOWN_BLOCK_CATEGORY_MBC_CODE_V
    6.  D_MARKDOWN_BLOCK_CATEGORY_MBC_LIST_V
    7.  D_MARKDOWN_BLOCK_CATEGORY_MBC_LIST_ITEM_V
    8.  D_MARKDOWN_BLOCK_CATEGORY_MBC_TABLE_V
    9.  D_MARKDOWN_BLOCK_CATEGORY_MBC_QUOTE_V
    10. D_MARKDOWN_BLOCK_CATEGORY_MBC_DEFINITION_V
    11. D_MARKDOWN_BLOCK_CATEGORY_MBC_METADATA_V
    12. D_MARKDOWN_BLOCK_CATEGORY_MBC_MATH_V
    13. D_MARKDOWN_BLOCK_CATEGORY_MBC_RAW_V
    14. D_MARKDOWN_BLOCK_CATEGORY_MBC_INLINE_HOLDER_V
    15. D_MARKDOWN_BLOCK_CATEGORY_MBC_BLOCK_HOLDER_V
2.  DMarkdownInlineCategory
    -----------------------
    1.  D_MARKDOWN_INLINE_CATEGORY_MIC_NONE_V
    2.  D_MARKDOWN_INLINE_CATEGORY_MIC_ATOMIC_V
    3.  D_MARKDOWN_INLINE_CATEGORY_MIC_CONTAINER_V
    4.  D_MARKDOWN_INLINE_CATEGORY_MIC_EMPHASIS_V
    5.  D_MARKDOWN_INLINE_CATEGORY_MIC_STRONG_V
    6.  D_MARKDOWN_INLINE_CATEGORY_MIC_LINK_V
    7.  D_MARKDOWN_INLINE_CATEGORY_MIC_IMAGE_V
    8.  D_MARKDOWN_INLINE_CATEGORY_MIC_CODE_V
    9.  D_MARKDOWN_INLINE_CATEGORY_MIC_BREAK_V
    10. D_MARKDOWN_INLINE_CATEGORY_MIC_RAW_V
    11. D_MARKDOWN_INLINE_CATEGORY_MIC_REFERENCE_V
    12. D_MARKDOWN_INLINE_CATEGORY_MIC_MATH_V
    13. D_MARKDOWN_INLINE_CATEGORY_MIC_MENTION_V
*/

#ifndef DJINTERP_TEXT_MARKDOWN_CODES_HPP
#define DJINTERP_TEXT_MARKDOWN_CODES_HPP 1


//==============================================================================
// 1.  DMarkdownBlockCategory
//==============================================================================
// DMarkdownBlockCategory's values (markdown.hpp, 5). Each category is one bit;
// a block may be in several.

// 1.1
// D_MARKDOWN_BLOCK_CATEGORY_MBC_NONE_V
//   value: no category.
#define D_MARKDOWN_BLOCK_CATEGORY_MBC_NONE_V           0u

// 1.2
// D_MARKDOWN_BLOCK_CATEGORY_MBC_LEAF_V
//   value: a leaf: it holds only inlines or text.
#define D_MARKDOWN_BLOCK_CATEGORY_MBC_LEAF_V           0x1u

// 1.3
// D_MARKDOWN_BLOCK_CATEGORY_MBC_CONTAINER_V
//   value: a container: it holds other blocks.
#define D_MARKDOWN_BLOCK_CATEGORY_MBC_CONTAINER_V      0x2u

// 1.4
// D_MARKDOWN_BLOCK_CATEGORY_MBC_HEADING_V
//   value: a heading, levels 1 to 6.
#define D_MARKDOWN_BLOCK_CATEGORY_MBC_HEADING_V        0x4u

// 1.5
// D_MARKDOWN_BLOCK_CATEGORY_MBC_CODE_V
//   value: raw text content: a code block, or a math block.
#define D_MARKDOWN_BLOCK_CATEGORY_MBC_CODE_V           0x8u

// 1.6
// D_MARKDOWN_BLOCK_CATEGORY_MBC_LIST_V
//   value: a list, ordered or unordered.
#define D_MARKDOWN_BLOCK_CATEGORY_MBC_LIST_V           0x10u

// 1.7
// D_MARKDOWN_BLOCK_CATEGORY_MBC_LIST_ITEM_V
//   value: a list item, a task list's too.
#define D_MARKDOWN_BLOCK_CATEGORY_MBC_LIST_ITEM_V      0x20u

// 1.8
// D_MARKDOWN_BLOCK_CATEGORY_MBC_TABLE_V
//   value: a table, or its header, body, rows or cells.
#define D_MARKDOWN_BLOCK_CATEGORY_MBC_TABLE_V          0x40u

// 1.9
// D_MARKDOWN_BLOCK_CATEGORY_MBC_QUOTE_V
//   value: a block quote.
#define D_MARKDOWN_BLOCK_CATEGORY_MBC_QUOTE_V          0x80u

// 1.10
// D_MARKDOWN_BLOCK_CATEGORY_MBC_DEFINITION_V
//   value: a definition list, term or description.
#define D_MARKDOWN_BLOCK_CATEGORY_MBC_DEFINITION_V     0x100u

// 1.11
// D_MARKDOWN_BLOCK_CATEGORY_MBC_METADATA_V
//   value: metadata: front matter and the like.
#define D_MARKDOWN_BLOCK_CATEGORY_MBC_METADATA_V       0x200u

// 1.12
// D_MARKDOWN_BLOCK_CATEGORY_MBC_MATH_V
//   value: a math block.
#define D_MARKDOWN_BLOCK_CATEGORY_MBC_MATH_V           0x400u

// 1.13
// D_MARKDOWN_BLOCK_CATEGORY_MBC_RAW_V
//   value: raw content passed through: an HTML block, a raw block, front
// matter.
#define D_MARKDOWN_BLOCK_CATEGORY_MBC_RAW_V            0x800u

// 1.14
// D_MARKDOWN_BLOCK_CATEGORY_MBC_INLINE_HOLDER_V
//   value: a body of inlines, not blocks.
#define D_MARKDOWN_BLOCK_CATEGORY_MBC_INLINE_HOLDER_V  0x1000u

// 1.15
// D_MARKDOWN_BLOCK_CATEGORY_MBC_BLOCK_HOLDER_V
//   value: a body of blocks, not inlines.
#define D_MARKDOWN_BLOCK_CATEGORY_MBC_BLOCK_HOLDER_V   0x2000u


//==============================================================================
// 2.  DMarkdownInlineCategory
//==============================================================================
// DMarkdownInlineCategory's values (markdown.hpp, 6). Each category is one bit;
// an inline may be in several.

// 2.1
// D_MARKDOWN_INLINE_CATEGORY_MIC_NONE_V
//   value: no category.
#define D_MARKDOWN_INLINE_CATEGORY_MIC_NONE_V       0u

// 2.2
// D_MARKDOWN_INLINE_CATEGORY_MIC_ATOMIC_V
//   value: atomic: no nested inlines.
#define D_MARKDOWN_INLINE_CATEGORY_MIC_ATOMIC_V     0x1u

// 2.3
// D_MARKDOWN_INLINE_CATEGORY_MIC_CONTAINER_V
//   value: a container: it wraps other inlines.
#define D_MARKDOWN_INLINE_CATEGORY_MIC_CONTAINER_V  0x2u

// 2.4
// D_MARKDOWN_INLINE_CATEGORY_MIC_EMPHASIS_V
//   value: an emphasis of any kind: emphasis, strikethrough, highlight,
// subscript, superscript, underline.
#define D_MARKDOWN_INLINE_CATEGORY_MIC_EMPHASIS_V   0x4u

// 2.5
// D_MARKDOWN_INLINE_CATEGORY_MIC_STRONG_V
//   value: strong emphasis.
#define D_MARKDOWN_INLINE_CATEGORY_MIC_STRONG_V     0x8u

// 2.6
// D_MARKDOWN_INLINE_CATEGORY_MIC_LINK_V
//   value: a link: an inline link, or an autolink to a URL or an address.
#define D_MARKDOWN_INLINE_CATEGORY_MIC_LINK_V       0x10u

// 2.7
// D_MARKDOWN_INLINE_CATEGORY_MIC_IMAGE_V
//   value: an image.
#define D_MARKDOWN_INLINE_CATEGORY_MIC_IMAGE_V      0x20u

// 2.8
// D_MARKDOWN_INLINE_CATEGORY_MIC_CODE_V
//   value: a code span.
#define D_MARKDOWN_INLINE_CATEGORY_MIC_CODE_V       0x40u

// 2.9
// D_MARKDOWN_INLINE_CATEGORY_MIC_BREAK_V
//   value: a line break: soft, hard, or a hard line break.
#define D_MARKDOWN_INLINE_CATEGORY_MIC_BREAK_V      0x80u

// 2.10
// D_MARKDOWN_INLINE_CATEGORY_MIC_RAW_V
//   value: raw text passed through: inline HTML or an entity.
#define D_MARKDOWN_INLINE_CATEGORY_MIC_RAW_V        0x100u

// 2.11
// D_MARKDOWN_INLINE_CATEGORY_MIC_REFERENCE_V
//   value: a reference: a footnote reference or a citation.
#define D_MARKDOWN_INLINE_CATEGORY_MIC_REFERENCE_V  0x200u

// 2.12
// D_MARKDOWN_INLINE_CATEGORY_MIC_MATH_V
//   value: inline math.
#define D_MARKDOWN_INLINE_CATEGORY_MIC_MATH_V       0x400u

// 2.13
// D_MARKDOWN_INLINE_CATEGORY_MIC_MENTION_V
//   value: a mention: @user, #123, :emoji:.
#define D_MARKDOWN_INLINE_CATEGORY_MIC_MENTION_V    0x800u


#endif  // DJINTERP_TEXT_MARKDOWN_CODES_HPP
