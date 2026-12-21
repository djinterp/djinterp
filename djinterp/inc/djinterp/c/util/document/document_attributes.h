/*******************************************************************************
* djinterp [utility]                                       document_attributes.h
*
* The hint bag every document node carries, and the vocabulary its keys share.
*   A document template (a table, a title page, a table of contents) names its
* content and offers presentation hints; a renderer for one dialect reads the
* hints it understands and ignores the rest, so a plain-text renderer never
* reads `font` while a PDF renderer does. This is the C++ DDocAttributes
* (cpp/util/document/templates/document_attributes.hpp) in C.
*   THE BAG IS A LIST OF NAMED STRINGS. Each key holds one value; setting a key
* again replaces its value where it stands, so the bag keeps the order keys
* were first set in, as the C++'s DContainerMetadata does. The bag owns copies
* of its keys and values, and a renderer is handed it read-only; a null bag
* reads as an empty one. Values are strings so one bag serves every dialect:
* a colour is "#2E7D32", a width "12", a flag "true".
*   THE KEYS ARE A CONVENTION, NOT A CLOSED SET. The ones below are those the
* templates set and the renderers read; any renderer may honour a key of its
* own, which the others ignore.
*   A FLAG IS TRUE for "true", "1", "yes" and "on" (by their first letter, and
* for "on" its second, in either case), and false for any other value; an
* absent or empty flag keeps the caller's default. The C++'s read a value's
* first letter alone, so "off" read as true; both now read it as false.
*
* HOW TO USE
* ----------
*   Keep a struct dj_doc_attributes, start it with d_doc_attributes_init and end
* it with d_doc_attributes_free. Set hints with d_doc_attributes_set, under the
* D_DOC_ATTR_ keys or a renderer's own; read them with
* d_doc_attributes_value_or, d_doc_attributes_flag, d_doc_attributes_align and
* d_doc_parse_size. A renderer is handed a bag read-only and may be handed NULL.
*
* OPTIONS
* -------
*   The hints themselves, which each renderer reads or ignores.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/util/document/document_attributes.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.10
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  KEYS
    ----
2.  TYPES
    -----
    1.  dj_doc_attribute
    2.  dj_doc_attributes
3.  THE BAG
    -------
4.  READING HINTS
    -------------
5.  ALIGNMENT TOKENS
    ----------------
*/

#ifndef DJINTERP_C_UTIL_DOCUMENT_ATTRIBUTES_H
#define DJINTERP_C_UTIL_DOCUMENT_ATTRIBUTES_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../djinterp.h"         // framework root
#include "../../text/text_align.h"  // dj_text_align
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // int32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  KEYS
//==============================================================================

// D_DOC_ATTR_STYLE
//   key: the name of a style the renderer resolves ("title", "status.pass").
#define D_DOC_ATTR_STYLE       "style"

// D_DOC_ATTR_ALIGN
//   key: a horizontal alignment token: "left", "center", "right", "justify".
#define D_DOC_ATTR_ALIGN       "align"

// D_DOC_ATTR_FONT
//   key: a font family or face name ("Helvetica-Bold", "mono").
#define D_DOC_ATTR_FONT        "font"

// D_DOC_ATTR_SIZE
//   key: a font size in points, as a decimal ("14").
#define D_DOC_ATTR_SIZE        "size"

// D_DOC_ATTR_BOLD
//   key: a face flag: bold.
#define D_DOC_ATTR_BOLD        "bold"

// D_DOC_ATTR_ITALIC
//   key: a face flag: italic.
#define D_DOC_ATTR_ITALIC      "italic"

// D_DOC_ATTR_COLOR
//   key: the foreground colour, as "#RRGGBB" or a name.
#define D_DOC_ATTR_COLOR       "color"

// D_DOC_ATTR_BACKGROUND
//   key: the background colour, as "#RRGGBB" or a name.
#define D_DOC_ATTR_BACKGROUND  "background"

// D_DOC_ATTR_WIDTH
//   key: a preferred extent: character cells for text, points for PDF, a CSS
// length for HTML, as the renderer reads it.
#define D_DOC_ATTR_WIDTH       "width"

// D_DOC_ATTR_WRAP
//   key: a flag: whether long content may wrap, or is clipped.
#define D_DOC_ATTR_WRAP        "wrap"

// D_DOC_ATTR_INDENT
//   key: a leading indent in cells or levels, as a decimal.
#define D_DOC_ATTR_INDENT      "indent"

// D_DOC_ATTR_LOCATOR
//   key: a cross-reference's target: a page number, an anchor, a URL.
#define D_DOC_ATTR_LOCATOR     "locator"

// D_DOC_ATTR_COLSPAN
//   key: how many columns a table cell spans, as a decimal; a dialect that
// cannot merge cells ignores it, and the producer pads the covered cells.
#define D_DOC_ATTR_COLSPAN     "colspan"

// D_DOC_ATTR_ROWSPAN
//   key: how many rows a table cell spans, as a decimal; as colspan.
#define D_DOC_ATTR_ROWSPAN     "rowspan"


//==============================================================================
// 2.  TYPES
//==============================================================================

// 2.1    dj_doc_attribute
//------------------------------------------------------------------------------
// dj_doc_attribute
//   struct: one hint: its key and value, NUL-terminated, owned by the bag.
struct dj_doc_attribute
{
    char* key;
    char* value;
};

// 2.2    dj_doc_attributes
//------------------------------------------------------------------------------
// dj_doc_attributes
//   struct: the bag: its hints in the order their keys were first set, how
// many there are, and how many it has room for. A zeroed bag is an empty one,
// as D_DOC_ATTRIBUTES_INIT gives.
struct dj_doc_attributes
{
    struct dj_doc_attribute* items;
    size_t                   count;
    size_t                   capacity;
};

// D_DOC_ATTRIBUTES_INIT
//   macro: an empty bag's initializer.
#define D_DOC_ATTRIBUTES_INIT  { NULL, 0u, 0u }


//==============================================================================
// 3.  THE BAG
//==============================================================================

/**
 * @brief Empties a bag that holds nothing yet; it cannot fail.
 *
 * @param[out] _bag  the bag.
 */
void
d_doc_attributes_init(
    struct dj_doc_attributes* _bag
);

/**
 * @brief Releases a bag's keys, values and list, leaving it empty; it cannot
 *        fail.
 *
 * @param[in,out] _bag  the bag, or NULL.
 */
void
d_doc_attributes_free(
    struct dj_doc_attributes* _bag
);

/**
 * @brief Sets a key's value: a key already in the bag keeps its place and
 *        takes the new value, and a new key goes last. The bag copies both.
 *
 * @param[in,out] _bag    the bag.
 * @param[in]     _key    the key.
 * @param[in]     _value  its value.
 *
 * @return 1, or 0 when an argument is null or memory could not be had, in
 *         which case the bag is as it was.
 */
int32_t
d_doc_attributes_set(
    struct dj_doc_attributes* _bag,
    const char*               _key,
    const char*               _value
);

/**
 * @brief Copies every hint of one bag into another, as d_doc_attributes_set
 *        would, in order.
 *
 * @param[in,out] _bag    the bag set into.
 * @param[in]     _other  the bag read, or NULL for none.
 *
 * @return 1, or 0 when the bag is null or memory could not be had, in which
 *         case the hints before the failure are set.
 */
int32_t
d_doc_attributes_merge(
    struct dj_doc_attributes*       _bag,
    const struct dj_doc_attributes* _other
);

/**
 * @brief Gives how many hints a bag holds; it cannot fail.
 *
 * @param[in] _bag  the bag, or NULL for an empty one.
 *
 * @return the count.
 */
size_t
d_doc_attributes_count(
    const struct dj_doc_attributes* _bag
);


//==============================================================================
// 4.  READING HINTS
//==============================================================================

/**
 * @brief Finds a key's value; it cannot fail.
 *
 * @param[in] _bag  the bag, or NULL for an empty one.
 * @param[in] _key  the key, or NULL for none.
 *
 * @return the value, owned by the bag, or NULL when the key is absent.
 */
const char*
d_doc_attributes_find(
    const struct dj_doc_attributes* _bag,
    const char*                     _key
);

/**
 * @brief Tells whether a bag holds a key; it cannot fail.
 *
 * @param[in] _bag  the bag, or NULL for an empty one.
 * @param[in] _key  the key.
 *
 * @return 1 or 0.
 */
int32_t
d_doc_attributes_has(
    const struct dj_doc_attributes* _bag,
    const char*                     _key
);

/**
 * @brief Gives a key's value, or a fallback when the key is absent; it
 *        cannot fail.
 *
 * @param[in] _bag       the bag, or NULL for an empty one.
 * @param[in] _key       the key.
 * @param[in] _fallback  what an absent key gives.
 *
 * @return the value, owned by the bag, or `_fallback`.
 */
const char*
d_doc_attributes_value_or(
    const struct dj_doc_attributes* _bag,
    const char*                     _key,
    const char*                     _fallback
);

/**
 * @brief Reads a key as a flag: true for "true", "1", "yes" and "on", false
 *        for any other value; it cannot fail.
 *
 * @param[in] _bag       the bag, or NULL for an empty one.
 * @param[in] _key       the key.
 * @param[in] _fallback  what an absent or empty value gives.
 *
 * @return 1 or 0.
 */
int32_t
d_doc_attributes_flag(
    const struct dj_doc_attributes* _bag,
    const char*                     _key,
    int32_t                         _fallback
);

/**
 * @brief Reads the `align` hint; it cannot fail.
 *
 * @param[in] _bag       the bag, or NULL for an empty one.
 * @param[in] _fallback  the alignment an absent or unknown token gives.
 *
 * @return an enum dj_text_align.
 */
int32_t
d_doc_attributes_align(
    const struct dj_doc_attributes* _bag,
    int32_t                         _fallback
);

/**
 * @brief Reads the leading unsigned decimal of a value, as a renderer reads a
 *        width or an indent; it cannot fail.
 *
 * @param[in] _token  the value, or NULL.
 *
 * @return the number, 0 when the value starts with no digit, or SIZE_MAX
 *         when it is too large for a size_t.
 */
size_t
d_doc_parse_size(
    const char* _token
);


//==============================================================================
// 5.  ALIGNMENT TOKENS
//==============================================================================

/**
 * @brief Gives the token an alignment is written as, which
 *        d_doc_align_from_string reads back; it cannot fail.
 *
 * @param[in] _align  an enum dj_text_align.
 *
 * @return "left", "center", "right" or "justify"; "left" for a value that
 *         names none of them.
 */
const char*
d_doc_align_to_string(
    int32_t _align
);

/**
 * @brief Reads an alignment token by its first letter, so "centre" and
 *        "center" are one; it cannot fail.
 *
 * @param[in] _token     the token, or NULL.
 * @param[in] _fallback  what an empty, null or unknown token gives.
 *
 * @return an enum dj_text_align.
 */
int32_t
d_doc_align_from_string(
    const char* _token,
    int32_t     _fallback
);

D_EXTERN_C_END


#endif  // DJINTERP_C_UTIL_DOCUMENT_ATTRIBUTES_H
