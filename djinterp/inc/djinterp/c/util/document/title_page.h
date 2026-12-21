/*******************************************************************************
* djinterp [utility]                                                title_page.h
*
* A cover page for documents, in any dialect: a title, a subtitle, a banner
* and labelled fields, streamed through a renderer that decides how they look.
*   This is the C++ DTitlePage (cpp/util/document/templates/title_page.hpp)
* in C. Rendering writes space above (96 points, unless set), the title as a
* level 1 heading, the subtitle as a paragraph, the banner, such as a test
* run's verdict, as a paragraph with 18 points of space either side, then
* "Author" and "Date" when set and the added fields, as key-value lines, and
* last a page break, unless turned off. An empty or unset part writes
* nothing.
*   CENTRING AND STYLES ARE HINTS. Every block but the space carries `align`
* "center", and a style name: the title, subtitle and fields the names below,
* the banner the one it was given; a renderer that can centre and colour
* them does, and one that cannot ignores them.
*   THE PAGE OWNS COPIES of everything it is given.
*
* HOW TO USE
* ----------
*   Start a struct dj_doc_title_page with d_doc_title_page_init; set its title,
* subtitle, author, date and banner, add fields with d_doc_title_page_add_field;
* then stream it through a renderer with d_doc_title_page_render, or take plain
* text with d_doc_title_page_to_string. d_doc_title_page_free ends it.
*
* OPTIONS
* -------
*   The gap above the title, d_doc_title_page_set_top_gap, and whether a page
* break follows, d_doc_title_page_set_page_break.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/util/document/title_page.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.10
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  STYLE NAMES AND DEFAULTS
    ------------------------
2.  TYPES
    -----
3.  BUILDING
    --------
4.  RENDERING
    ---------
*/

#ifndef DJINTERP_C_UTIL_DOCUMENT_TITLE_PAGE_H
#define DJINTERP_C_UTIL_DOCUMENT_TITLE_PAGE_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../djinterp.h"       // framework root
#include "../../dstring.h"        // dj_string
#include "./document_renderer.h"  // dj_doc_renderer
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // int32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  STYLE NAMES AND DEFAULTS
//==============================================================================

// D_DOC_TITLE_PAGE_STYLE_TITLE
//   name: the style the title carries.
#define D_DOC_TITLE_PAGE_STYLE_TITLE     "title_page.title"

// D_DOC_TITLE_PAGE_STYLE_SUBTITLE
//   name: the style the subtitle carries.
#define D_DOC_TITLE_PAGE_STYLE_SUBTITLE  "title_page.subtitle"

// D_DOC_TITLE_PAGE_STYLE_FIELD
//   name: the style each field carries.
#define D_DOC_TITLE_PAGE_STYLE_FIELD     "title_page.field"

// D_DOC_TITLE_PAGE_TOP_GAP
//   constant: the space above the title, in points, unless set.
#define D_DOC_TITLE_PAGE_TOP_GAP         96.0

// D_DOC_TITLE_PAGE_BANNER_GAP
//   constant: the space either side of the banner, in points.
#define D_DOC_TITLE_PAGE_BANNER_GAP      18.0


//==============================================================================
// 2.  TYPES
//==============================================================================

// dj_doc_title_field
//   struct: a labelled field: its label and value, NUL-terminated.
struct dj_doc_title_field
{
    char* label;
    char* value;
};

// dj_doc_title_page
//   struct: a cover: its title, subtitle, author, date, banner and the
// banner's style (each NULL when unset), its fields, the space above it, and
// whether a page break follows it.
struct dj_doc_title_page
{
    char*                      title;
    char*                      subtitle;
    char*                      author;
    char*                      date;
    char*                      banner;
    char*                      banner_style;
    struct dj_doc_title_field* fields;
    size_t                     field_count;
    size_t                     field_capacity;
    double                     top_gap;
    int32_t                    page_break;
    int32_t                    reserved;  // pad; must be 0
};


//==============================================================================
// 3.  BUILDING
//==============================================================================

/**
 * @brief Sets up an empty cover: no parts, the usual space above, and a
 *        page break after; it cannot fail.
 *
 * @param[out] _page  the cover.
 */
void
d_doc_title_page_init(
    struct dj_doc_title_page* _page
);

/**
 * @brief Releases everything a cover holds, leaving it as initialised; it
 *        cannot fail.
 *
 * @param[in,out] _page  the cover, or NULL.
 */
void
d_doc_title_page_free(
    struct dj_doc_title_page* _page
);

/**
 * @brief Sets the title; NULL or "" unsets it.
 *
 * @param[in,out] _page   the cover.
 * @param[in]     _title  the title, copied.
 *
 * @return 1, or 0 when the cover is null or memory could not be had.
 */
int32_t
d_doc_title_page_set_title(
    struct dj_doc_title_page* _page,
    const char*               _title
);

/**
 * @brief Sets the subtitle; NULL or "" unsets it.
 *
 * @param[in,out] _page      the cover.
 * @param[in]     _subtitle  the subtitle, copied.
 *
 * @return 1, or 0 when the cover is null or memory could not be had.
 */
int32_t
d_doc_title_page_set_subtitle(
    struct dj_doc_title_page* _page,
    const char*               _subtitle
);

/**
 * @brief Sets the author, written as the field "Author"; NULL or "" unsets
 *        it.
 *
 * @param[in,out] _page    the cover.
 * @param[in]     _author  the author, copied.
 *
 * @return 1, or 0 when the cover is null or memory could not be had.
 */
int32_t
d_doc_title_page_set_author(
    struct dj_doc_title_page* _page,
    const char*               _author
);

/**
 * @brief Sets the date, written as the field "Date"; NULL or "" unsets it.
 *
 * @param[in,out] _page  the cover.
 * @param[in]     _date  the date, copied.
 *
 * @return 1, or 0 when the cover is null or memory could not be had.
 */
int32_t
d_doc_title_page_set_date(
    struct dj_doc_title_page* _page,
    const char*               _date
);

/**
 * @brief Sets the banner beneath the title, and its style; NULL or "" unsets
 *        either.
 *
 * @param[in,out] _page   the cover.
 * @param[in]     _banner the banner, copied.
 * @param[in]     _style  its style name, copied.
 *
 * @return 1, or 0 when the cover is null or memory could not be had, in
 *         which case the cover is as it was.
 */
int32_t
d_doc_title_page_set_banner(
    struct dj_doc_title_page* _page,
    const char*               _banner,
    const char*               _style
);

/**
 * @brief Adds a labelled field after the others.
 *
 * @param[in,out] _page   the cover.
 * @param[in]     _label  its label, copied.
 * @param[in]     _value  its value, copied.
 *
 * @return 1, or 0 on a null argument or when memory could not be had, in
 *         which case the cover is as it was.
 */
int32_t
d_doc_title_page_add_field(
    struct dj_doc_title_page* _page,
    const char*               _label,
    const char*               _value
);

/**
 * @brief Sets the space above the title; none is written when it is not
 *        above 0; it cannot fail.
 *
 * @param[in,out] _page    the cover.
 * @param[in]     _amount  the space, in points or the renderer's unit.
 */
void
d_doc_title_page_set_top_gap(
    struct dj_doc_title_page* _page,
    double                    _amount
);

/**
 * @brief Sets whether a page break follows the cover; it cannot fail.
 *
 * @param[in,out] _page  the cover.
 * @param[in]     _on    non-zero for a page break.
 */
void
d_doc_title_page_set_page_break(
    struct dj_doc_title_page* _page,
    int32_t                   _on
);


//==============================================================================
// 4.  RENDERING
//==============================================================================

/**
 * @brief Streams the cover through a renderer, as the header describes; it
 *        stops at the first call that fails.
 *
 * @param[in] _page      the cover.
 * @param[in] _renderer  the renderer.
 *
 * @return 1, or 0 when memory for the hints could not be had or a call
 *         failed.
 */
int32_t
d_doc_title_page_render(
    const struct dj_doc_title_page* _page,
    const struct dj_doc_renderer*   _renderer
);

/**
 * @brief d_doc_title_page_render as a dj_doc_render_fn, for a caller that
 *        renders any template, such as d_doc_render_to_string.
 *
 * @param[in] _page      the cover, a struct dj_doc_title_page.
 * @param[in] _renderer  the renderer.
 *
 * @return as d_doc_title_page_render.
 */
int32_t
d_doc_title_page_render_template(
    const void*                   _page,
    const struct dj_doc_renderer* _renderer
);

/**
 * @brief Renders the cover through the plain renderer and appends the text
 *        to a string.
 *
 * @param[in]     _page  the cover.
 * @param[in,out] _out   the string.
 *
 * @return 1, or 0 when memory could not be had.
 */
int32_t
d_doc_title_page_to_string(
    const struct dj_doc_title_page* _page,
    struct dj_string*               _out
);

D_EXTERN_C_END


#endif  // DJINTERP_C_UTIL_DOCUMENT_TITLE_PAGE_H
