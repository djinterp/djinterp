/*******************************************************************************
* djinterp [utility]                                           report_surfaces.h
*
* The report dialect's other ways in: a cursor that builds a report in
* document order, and the grammar its text is parsed under.
*   This is the C++ report_surfaces.hpp (cpp/util/document/) in C: its
* DReportDocument, as functions over layout_build.h's cursor, and its
* report_grammar. Its spec structs (DContentSpec and the rest) have no C
* form: in C the spec tree and the term are one tree, which
* report_dialect.h's add functions build. Every surface gives the same tree
* for the same report, and a suite holds them to it.
*   THE TEXT. `cover`, `clearpage`, `toc` and `section` are constructs, a
* quoted argument being the `title`; `content` and `table` name body
* references; the top level is the body:
*
*       cover title="Annual Report" toc clearpage
*       section "Results" { content "results.intro" table "results.q4" }
*
* HOW TO USE
* ----------
*   Start a cursor with d_report_cursor_init, call the d_report_cursor_
* functions in document order, and take the tree with d_layout_cursor_build;
* or parse a text with d_layout_parse and d_report_grammar.
*
* OPTIONS
* -------
*   As report_dialect.h's.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/util/document/report_surfaces.h
* link(s):   ch-synthesis.tex
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.11
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE CURSOR
    ----------
    1.  d_report_cursor_init
    2.  d_report_cursor_cover
    3.  d_report_cursor_clearpage
    4.  d_report_cursor_toc
    5.  d_report_cursor_open_section
    6.  d_report_cursor_close_section
    7.  d_report_cursor_content
    8.  d_report_cursor_table
2.  THE TEXT
    --------
    1.  d_report_grammar
*/

#ifndef DJINTERP_C_UTIL_DOCUMENT_REPORT_SURFACES_H
#define DJINTERP_C_UTIL_DOCUMENT_REPORT_SURFACES_H 1

// djinterp
#include "../../djinterp.h"         // framework root
#include "./document_attributes.h"  // dj_doc_attributes
#include "./layout/layout_build.h"  // dj_layout_cursor
#include "./layout/layout_parse.h"  // dj_layout_grammar
#include "./report_dialect.h"       // dj_report_op
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // int32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  THE CURSOR
//==============================================================================

// 1.1    d_report_cursor_init
//------------------------------------------------------------------------------
/**
 * @brief DReportDocument: a cursor with a body open.
 *
 * @param[out] _cursor  the cursor.
 *
 * @return as d_layout_cursor_init.
 */
int32_t
d_report_cursor_init(
    struct dj_layout_cursor* _cursor
);

// 1.2    d_report_cursor_cover
//------------------------------------------------------------------------------
/**
 * @brief cover: a cover of a copy of its fields, opened and closed.
 *
 * @param[in,out] _cursor  the cursor.
 * @param[in]     _fields  the fields, or NULL for none.
 *
 * @return 1, or 0 as the cursor's calls.
 */
int32_t
d_report_cursor_cover(
    struct dj_layout_cursor*        _cursor,
    const struct dj_doc_attributes* _fields
);

// 1.3    d_report_cursor_clearpage
//------------------------------------------------------------------------------
/**
 * @brief clearpage: a page break, opened and closed.
 *
 * @param[in,out] _cursor  the cursor.
 *
 * @return 1, or 0 as the cursor's calls.
 */
int32_t
d_report_cursor_clearpage(
    struct dj_layout_cursor* _cursor
);

// 1.4    d_report_cursor_toc
//------------------------------------------------------------------------------
/**
 * @brief toc: a table of contents, opened and closed.
 *
 * @param[in,out] _cursor  the cursor.
 *
 * @return 1, or 0 as the cursor's calls.
 */
int32_t
d_report_cursor_toc(
    struct dj_layout_cursor* _cursor
);

// 1.5    d_report_cursor_open_section
//------------------------------------------------------------------------------
/**
 * @brief open_section: opens a section of a title.
 *
 * @param[in,out] _cursor  the cursor.
 * @param[in]     _title   the title, or NULL for an empty one.
 *
 * @return 1, or 0 as d_layout_cursor_open.
 */
int32_t
d_report_cursor_open_section(
    struct dj_layout_cursor* _cursor,
    const char*              _title
);

// 1.6    d_report_cursor_close_section
//------------------------------------------------------------------------------
/**
 * @brief close_section: closes the innermost construct.
 *
 * @param[in,out] _cursor  the cursor.
 *
 * @return as d_layout_cursor_close.
 */
int32_t
d_report_cursor_close_section(
    struct dj_layout_cursor* _cursor
);

// 1.7    d_report_cursor_content
//------------------------------------------------------------------------------
/**
 * @brief content: a body reference to named content.
 *
 * @param[in,out] _cursor  the cursor.
 * @param[in]     _name    the name.
 *
 * @return as d_layout_cursor_leaf.
 */
int32_t
d_report_cursor_content(
    struct dj_layout_cursor* _cursor,
    const char*              _name
);

// 1.8    d_report_cursor_table
//------------------------------------------------------------------------------
/**
 * @brief table: a body reference to a named table.
 *
 * @param[in,out] _cursor  the cursor.
 * @param[in]     _name    the name.
 *
 * @return as d_layout_cursor_leaf.
 */
int32_t
d_report_cursor_table(
    struct dj_layout_cursor* _cursor,
    const char*              _name
);


//==============================================================================
// 2.  THE TEXT
//==============================================================================

// 2.1    d_report_grammar
//------------------------------------------------------------------------------
/**
 * @brief report_grammar: the report's keywords, root and argument key; it
 *        cannot fail.
 *
 * @return the grammar, which lasts the program.
 */
const struct dj_layout_grammar*
d_report_grammar(
    void
);

D_EXTERN_C_END


#endif  // DJINTERP_C_UTIL_DOCUMENT_REPORT_SURFACES_H
