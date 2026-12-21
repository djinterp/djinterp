/*******************************************************************************
* djinterp [utility]                                            report_dialect.h
*
* The report dialect: a document of a cover, a table of contents, numbered
* sections and page breaks, its constructs' lowerings and its signature,
* and functions that build its trees.
*   This is the C++ report_dialect.hpp (cpp/util/document/) in C, and a suite
* holds the two to one call log, and one document in every format, for the
* same report.
*   THE CONSTRUCTS. A body holds the document and lowers to its children. A
* cover is a title page of its `title`, `subtitle`, `author` and `date`, each
* taken from the cover's bag or else the metadata, with no page break of its
* own. A clearpage breaks the page. A toc is a level-1 `Contents` heading
* styled `toc.title`, then a paragraph per outline entry, indented two
* spaces a level below the first, its number and two spaces before its
* title, and its anchor as its locator. A section is numbered and in the
* outline: a heading at its level, styled `section.heading`, of its number,
* two spaces and its title, its anchor as the locator; then its children.
*   Content and tables are body references, which the resolver answers.
*
* HOW TO USE
* ----------
*   Start a tree with d_report_body_init and add constructs with the
* d_report_add_ functions (or use report_surfaces.h's cursor or grammar);
* render it with d_layout_render_document and d_report_signature.
*
* OPTIONS
* -------
*   A cover's fields; a section's title; content's and tables' names.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/util/document/report_dialect.h
* link(s):   ch-synthesis.tex
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.11
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE CONSTRUCTS
    --------------
    1.  dj_report_op
    2.  d_report_section_lower
    3.  d_report_clearpage_lower
    4.  d_report_toc_lower
    5.  d_report_cover_lower
    6.  d_report_signature
2.  BUILDING
    --------
    1.  d_report_body_init
    2.  d_report_add_cover
    3.  d_report_add_clearpage
    4.  d_report_add_toc
    5.  d_report_add_section
    6.  d_report_add_content
    7.  d_report_add_table
*/

#ifndef DJINTERP_C_UTIL_DOCUMENT_REPORT_DIALECT_H
#define DJINTERP_C_UTIL_DOCUMENT_REPORT_DIALECT_H 1

// djinterp
#include "../../djinterp.h"             // framework root
#include "./document_attributes.h"      // dj_doc_attributes
#include "./document_renderer.h"        // dj_doc_renderer
#include "./layout/layout.h"            // dj_layout_node
#include "./layout/layout_interpret.h"  // dj_layout_signature
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // int32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  THE CONSTRUCTS
//==============================================================================

// 1.1    dj_report_op
//------------------------------------------------------------------------------
// dj_report_op
//   enum: DReportOp: the report's constructs.
enum dj_report_op
{
    D_REPORT_OP_BODY      = 0,
    D_REPORT_OP_COVER     = 1,
    D_REPORT_OP_CLEARPAGE = 2,
    D_REPORT_OP_TOC       = 3,
    D_REPORT_OP_SECTION   = 4,
    D_REPORT_OP_COUNT     = 5
};

// 1.2    d_report_section_lower
//------------------------------------------------------------------------------
/**
 * @brief section_lower: the section's heading, then its children.
 *
 * @param[in] _bag       the section's bag, numbered.
 * @param[in] _children  its children.
 * @param[in] _renderer  the renderer.
 * @param[in] _ctx       the context.
 *
 * @return 1, or 0 when memory could not be had or a call failed.
 */
int32_t
d_report_section_lower(
    const struct dj_doc_attributes*    _bag,
    const struct dj_layout_children*   _children,
    const struct dj_doc_renderer*      _renderer,
    const struct dj_layout_render_ctx* _ctx
);

// 1.3    d_report_clearpage_lower
//------------------------------------------------------------------------------
/**
 * @brief clearpage_lower: a page break.
 *
 * @param[in] _bag       the bag, unread.
 * @param[in] _children  the children, unread.
 * @param[in] _renderer  the renderer.
 * @param[in] _ctx       the context, unread.
 *
 * @return 1, or 0 when the call failed.
 */
int32_t
d_report_clearpage_lower(
    const struct dj_doc_attributes*    _bag,
    const struct dj_layout_children*   _children,
    const struct dj_doc_renderer*      _renderer,
    const struct dj_layout_render_ctx* _ctx
);

// 1.4    d_report_toc_lower
//------------------------------------------------------------------------------
/**
 * @brief toc_lower: the `Contents` heading, then the context's outline.
 *
 * @param[in] _bag       the bag, unread.
 * @param[in] _children  the children, unread.
 * @param[in] _renderer  the renderer.
 * @param[in] _ctx       the context, whose outline may be NULL.
 *
 * @return 1, or 0 when memory could not be had or a call failed.
 */
int32_t
d_report_toc_lower(
    const struct dj_doc_attributes*    _bag,
    const struct dj_layout_children*   _children,
    const struct dj_doc_renderer*      _renderer,
    const struct dj_layout_render_ctx* _ctx
);

// 1.5    d_report_cover_lower
//------------------------------------------------------------------------------
/**
 * @brief cover_lower: a title page of the cover's fields, or else the
 *        metadata's, with no page break.
 *
 * @param[in] _bag       the cover's bag.
 * @param[in] _children  the children, unread.
 * @param[in] _renderer  the renderer.
 * @param[in] _ctx       the context.
 *
 * @return 1, or 0 when memory could not be had or a call failed.
 */
int32_t
d_report_cover_lower(
    const struct dj_doc_attributes*    _bag,
    const struct dj_layout_children*   _children,
    const struct dj_doc_renderer*      _renderer,
    const struct dj_layout_render_ctx* _ctx
);

// 1.6    d_report_signature
//------------------------------------------------------------------------------
/**
 * @brief make_report_signature: the report's descriptors; it cannot fail.
 *
 * @return the signature, which lasts the program.
 */
const struct dj_layout_signature*
d_report_signature(
    void
);


//==============================================================================
// 2.  BUILDING
//==============================================================================

// 2.1    d_report_body_init
//------------------------------------------------------------------------------
/**
 * @brief body: makes a report's root, with no hints and no children.
 *
 * @param[out] _node  the root.
 *
 * @return as d_layout_node_init_branch.
 */
int32_t
d_report_body_init(
    struct dj_layout_node* _node
);

// 2.2    d_report_add_cover
//------------------------------------------------------------------------------
/**
 * @brief cover: adds a cover of a copy of its fields.
 *
 * @param[in,out] _parent  the branch.
 * @param[in]     _fields  the fields, or NULL for none.
 *
 * @return as d_layout_add_branch.
 */
struct dj_layout_node*
d_report_add_cover(
    struct dj_layout_node*          _parent,
    const struct dj_doc_attributes* _fields
);

// 2.3    d_report_add_clearpage
//------------------------------------------------------------------------------
/**
 * @brief clearpage: adds a page break.
 *
 * @param[in,out] _parent  the branch.
 *
 * @return as d_layout_add_branch.
 */
struct dj_layout_node*
d_report_add_clearpage(
    struct dj_layout_node* _parent
);

// 2.4    d_report_add_toc
//------------------------------------------------------------------------------
/**
 * @brief toc: adds a table of contents.
 *
 * @param[in,out] _parent  the branch.
 *
 * @return as d_layout_add_branch.
 */
struct dj_layout_node*
d_report_add_toc(
    struct dj_layout_node* _parent
);

// 2.5    d_report_add_section
//------------------------------------------------------------------------------
/**
 * @brief section: adds a section of a title, with no children yet.
 *
 * @param[in,out] _parent  the branch.
 * @param[in]     _title   the title, or NULL for an empty one.
 *
 * @return the section, or NULL as d_layout_add_branch.
 */
struct dj_layout_node*
d_report_add_section(
    struct dj_layout_node* _parent,
    const char*            _title
);

// 2.6    d_report_add_content
//------------------------------------------------------------------------------
/**
 * @brief content: adds a body reference to named content.
 *
 * @param[in,out] _parent  the branch.
 * @param[in]     _name    the name.
 *
 * @return as d_layout_add_leaf.
 */
struct dj_layout_node*
d_report_add_content(
    struct dj_layout_node* _parent,
    const char*            _name
);

// 2.7    d_report_add_table
//------------------------------------------------------------------------------
/**
 * @brief table: adds a body reference to a named table, as content is.
 *
 * @param[in,out] _parent  the branch.
 * @param[in]     _name    the name.
 *
 * @return as d_layout_add_leaf.
 */
struct dj_layout_node*
d_report_add_table(
    struct dj_layout_node* _parent,
    const char*            _name
);

D_EXTERN_C_END


#endif  // DJINTERP_C_UTIL_DOCUMENT_REPORT_DIALECT_H
