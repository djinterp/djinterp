/*******************************************************************************
* djinterp [utility]                                  markup_document_renderer.h
*
* The XML and HTML renderer: the document protocol's calls written as
* well-formed markup, a heading as an <h2> or a <heading level="2">, a table
* as a real table, and every hint the dialect can spell as an attribute or
* inline CSS.
*   This is the C++ DMarkupDocumentRenderer (cpp/util/document/templates/
* markup_document_renderer.hpp) in C, and a suite holds the two to one text
* for the same calls, in every profile and escape.
*   TAGS RAW, VALUES ESCAPED. Element and attribute names come from the
* profile and are written as they are; every string that came from the
* document (text, cells, attribute values) is escaped first. XML's escape
* writes &amp; &lt; &gt; &quot; and &apos;; HTML's the same with &#39; for the
* apostrophe, which HTML 4 lacks a name for; the third writes values as they
* are, for a caller whose values are already markup. XML's writes U+FFFD too for
* what XML has no character for or is not UTF-8, and by their numbers what a
* parser would change: a carriage return, and in an attribute's value a tab and
* a newline.
*   ONE RENDERER, TWO DIALECTS. XML and HTML differ in their elements and in
* how they spell presentation, not in their structure, so the difference is a
* profile, struct dj_doc_markup_profile: the element for each block (an empty
* name says the dialect has none, and the block is dropped or falls back),
* whether hints are attributes of their own names or a class with inline CSS,
* whether a childless element closes itself, and whether blocks are indented.
* The escape picks a profile, HTML's for HTML and XML's otherwise; another
* profile retargets the renderer at a third dialect.
*   IT STREAMS. Nothing is held back: a table's first column opens its head,
* and its first row closes the head and opens the body, so a long table costs
* one pass and no rows kept. A list item is left open until the next call
* shows whether a list nests in it.
*   HINTS. A column's `align` passes to its cells that have none. With CSS,
* `style` is a class, `locator` an id, `colspan` and `rowspan` attributes,
* and align, color, background, font, size, width, bold and italic one inline
* declaration; without, each standard hint is an attribute of its own name,
* then the renderer's own (level, ordered, amount, title), then the
* profile's extra keys. A hint the profile cannot spell is dropped.
*
* HOW TO USE
* ----------
*   Keep a struct dj_doc_markup_renderer and make its renderer table with
* d_doc_markup_renderer_init, naming the escape, or
* d_doc_markup_renderer_init_profile with a profile of the caller's; drive the
* table with the d_doc_render_ calls, or hand it to a template; take the text
* with d_doc_markup_renderer_text or write it with
* d_doc_markup_renderer_write_to. d_doc_markup_renderer_free ends it.
*
* OPTIONS
* -------
*   The escape, D_DOC_MARKUP_ESCAPE_XML, _HTML or _NONE; the profile,
* d_doc_markup_profile_xml's, d_doc_markup_profile_html's or the caller's;
* and each call's hints.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/util/document/markup_document_renderer.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.10
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  dj_doc_markup_escape
    2.  dj_doc_markup_profile
    3.  dj_doc_markup_level
    4.  dj_doc_markup_renderer
2.  PROFILES
    --------
    1.  d_doc_markup_profile_xml
    2.  d_doc_markup_profile_html
    3.  d_doc_markup_profile_for
3.  THE RENDERER
    ------------
    1.  d_doc_markup_renderer_init
    2.  d_doc_markup_renderer_init_profile
    3.  d_doc_markup_renderer_free
    4.  d_doc_markup_renderer_clear
    5.  d_doc_markup_renderer_text
    6.  d_doc_markup_renderer_failed
    7.  d_doc_markup_renderer_write_to
*/

#ifndef DJINTERP_C_UTIL_DOCUMENT_MARKUP_DOCUMENT_RENDERER_H
#define DJINTERP_C_UTIL_DOCUMENT_MARKUP_DOCUMENT_RENDERER_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../djinterp.h"       // framework root
#include "../../dstring.h"        // dj_string
#include "./document_renderer.h"  // dj_doc_renderer
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // int32_t


D_EXTERN_C_BEGIN

struct dj_ostream;


//==============================================================================
// 1.  TYPES
//==============================================================================

// D_DOC_MARKUP_ATTR_HEIGHT
//   constant: the markup renderer's own hint for a CSS height, which its
// vertical space sets under CSS; no other renderer reads it.
#define D_DOC_MARKUP_ATTR_HEIGHT  "markup_height"

// 1.1    dj_doc_markup_escape
//------------------------------------------------------------------------------
// dj_doc_markup_escape
//   enum: how values are escaped. XML's and HTML's are DXmlEscapePolicy's and
// DHtmlEscapePolicy's; none is DNullEscapePolicy's.
enum dj_doc_markup_escape
{
    D_DOC_MARKUP_ESCAPE_XML   = 0,
    D_DOC_MARKUP_ESCAPE_HTML  = 1,
    D_DOC_MARKUP_ESCAPE_NONE  = 2,
    D_DOC_MARKUP_ESCAPE_COUNT = 3
};

// 1.2    dj_doc_markup_profile
//------------------------------------------------------------------------------
// dj_doc_markup_profile
//   struct: a dialect as data, DMarkupProfile's members. Each element names
// the tag for one block; an empty or NULL name says the dialect has none. An
// empty heading element selects h1 to h6 by level; a named one carries the
// level as an attribute. With no key-value element, a pair is one paragraph
// "key: value". The flags are 1 or 0. The strings are borrowed: they must
// outlive the renderer, as the built-in profiles' do.
struct dj_doc_markup_profile
{
    int32_t            emit_xml_declaration;
    int32_t            emit_html_shell;
    const char*        root_element;
    const char*        heading_element;
    const char*        paragraph_element;
    const char*        kv_element;
    const char*        kv_key_element;
    const char*        kv_value_element;
    const char*        rule_element;
    const char*        space_element;
    const char*        page_break_element;
    const char*        list_ordered_element;
    const char*        list_unordered_element;
    const char*        list_item_element;
    const char*        table_element;
    const char*        table_head_element;
    const char*        table_body_element;
    const char*        row_element;
    const char*        header_cell_element;
    const char*        cell_element;
    int32_t            use_css_style;
    int32_t            self_close_void;
    int32_t            pretty;
    const char* const* extra_attribute_keys;
    size_t             extra_attribute_count;
};

// 1.3    dj_doc_markup_level
//------------------------------------------------------------------------------
// dj_doc_markup_level
//   struct: one open list: its element, the profile's, and whether an item
// of it is open.
struct dj_doc_markup_level
{
    const char* element;
    int32_t     item_open;
};

// 1.4    dj_doc_markup_renderer
//------------------------------------------------------------------------------
// dj_doc_markup_renderer
//   struct: the markup renderer's state: the document so far and a scratch
// string for CSS; the profile and escape; the depth; the open lists, and
// whether the innermost item is still on its first line; the table's column
// alignments and where its next cell falls, and whether its head and body
// are open; whether the root and the HTML shell are open; and whether the
// call in hand has failed, and whether any has since the last clear. Its
// members are its own.
struct dj_doc_markup_renderer
{
    struct dj_string             out;
    struct dj_string             scratch;
    struct dj_doc_markup_profile profile;
    int32_t                      escape;
    size_t                       depth;
    struct dj_doc_markup_level*  lists;
    size_t                       list_count;
    size_t                       list_capacity;
    int32_t                      item_inline;
    char**                       aligns;
    size_t                       columns;
    size_t                       columns_capacity;
    size_t                       cell_index;
    int32_t                      in_head;
    int32_t                      in_body;
    int32_t                      open_root;
    int32_t                      open_shell;
    int32_t                      call_failed;
    int32_t                      failed;
};


//==============================================================================
// 2.  PROFILES
//==============================================================================

// 2.1    d_doc_markup_profile_xml
//------------------------------------------------------------------------------
/**
 * @brief Gives the XML profile: a declaration, a `document` root, semantic
 *        element names, and hints as attributes, so a bag round-trips; it
 *        cannot fail.
 *
 * @return the profile, its strings static.
 */
struct dj_doc_markup_profile
d_doc_markup_profile_xml(void);

// 2.2    d_doc_markup_profile_html
//------------------------------------------------------------------------------
/**
 * @brief Gives the HTML profile: a whole document's shell, h1 to h6, real
 *        tables, and hints as a class with inline CSS; it cannot fail.
 *
 * @return the profile, its strings static.
 */
struct dj_doc_markup_profile
d_doc_markup_profile_html(void);

// 2.3    d_doc_markup_profile_for
//------------------------------------------------------------------------------
/**
 * @brief Gives the profile an escape selects, as DMarkupProfileFor does:
 *        HTML's for HTML's escape, XML's for any other; it cannot fail.
 *
 * @param[in] _escape  the escape.
 *
 * @return the profile, its strings static.
 */
struct dj_doc_markup_profile
d_doc_markup_profile_for(
    int32_t _escape
);


//==============================================================================
// 3.  THE RENDERER
//==============================================================================

// 3.1    d_doc_markup_renderer_init
//------------------------------------------------------------------------------
/**
 * @brief Sets up a markup renderer, empty, with the profile its escape
 *        selects, and fills a table over it.
 *
 * @param[out] _markup    the markup renderer; it is not moved after this.
 * @param[out] _renderer  the table to call it through.
 * @param[in]  _escape    the escape.
 *
 * @return 1, or 0 when a pointer is null or the escape names none.
 */
int32_t
d_doc_markup_renderer_init(
    struct dj_doc_markup_renderer* _markup,
    struct dj_doc_renderer*        _renderer,
    int32_t                        _escape
);

// 3.2    d_doc_markup_renderer_init_profile
//------------------------------------------------------------------------------
/**
 * @brief Sets up a markup renderer, empty, over a profile of the caller's,
 *        and fills a table over it; a NULL element in the profile reads as
 *        none.
 *
 * @param[out] _markup    the markup renderer; it is not moved after this.
 * @param[out] _renderer  the table to call it through.
 * @param[in]  _escape    the escape.
 * @param[in]  _profile   the profile, copied; its strings are borrowed.
 *
 * @return 1, or 0 when a pointer is null or the escape names none.
 */
int32_t
d_doc_markup_renderer_init_profile(
    struct dj_doc_markup_renderer*      _markup,
    struct dj_doc_renderer*             _renderer,
    int32_t                             _escape,
    const struct dj_doc_markup_profile* _profile
);

// 3.3    d_doc_markup_renderer_free
//------------------------------------------------------------------------------
/**
 * @brief Releases what a markup renderer holds; it cannot fail.
 *
 * @param[in,out] _markup  the markup renderer, or NULL.
 */
void
d_doc_markup_renderer_free(
    struct dj_doc_markup_renderer* _markup
);

// 3.4    d_doc_markup_renderer_clear
//------------------------------------------------------------------------------
/**
 * @brief Drops the document so far, the open lists, the table in flight and
 *        the frame, and the record of a failure; it cannot fail.
 *
 * @param[in,out] _markup  the markup renderer.
 */
void
d_doc_markup_renderer_clear(
    struct dj_doc_markup_renderer* _markup
);

// 3.5    d_doc_markup_renderer_text
//------------------------------------------------------------------------------
/**
 * @brief Gives the document so far; it cannot fail.
 *
 * @param[in]  _markup  the markup renderer.
 * @param[out] _length  its length in bytes, or NULL.
 *
 * @return its bytes, owned by the renderer, NUL-terminated; "" when empty.
 */
const char*
d_doc_markup_renderer_text(
    const struct dj_doc_markup_renderer* _markup,
    size_t*                              _length
);

// 3.6    d_doc_markup_renderer_failed
//------------------------------------------------------------------------------
/**
 * @brief Tells whether any call since the last clear failed; it cannot
 *        fail.
 *
 * @param[in] _markup  the markup renderer.
 *
 * @return 1 or 0.
 */
int32_t
d_doc_markup_renderer_failed(
    const struct dj_doc_markup_renderer* _markup
);

// 3.7    d_doc_markup_renderer_write_to
//------------------------------------------------------------------------------
/**
 * @brief Writes the document so far to a stream.
 *
 * @param[in]     _markup  the markup renderer.
 * @param[in,out] _os      the stream, which keeps why it took less than all.
 *
 * @return 1 when the stream took every byte, or 0.
 */
int32_t
d_doc_markup_renderer_write_to(
    const struct dj_doc_markup_renderer* _markup,
    struct dj_ostream*                   _os
);

D_EXTERN_C_END


#endif  // DJINTERP_C_UTIL_DOCUMENT_MARKUP_DOCUMENT_RENDERER_H
