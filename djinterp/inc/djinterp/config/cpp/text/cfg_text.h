/*******************************************************************************
* djinterp [cpp][text]                                                cfg_text.h
*
*   Feature configuration for the djinterp text module (cpp/text): how
* Markdown writes a table.
*
*   targets:  cpp/text/markdown/markdown_template.hpp -> render_to_markdown
*   requires: cfg_common.h (user overrides, D_CFG_NORM, D_CFG_IS_INT_LITERAL)
*
*   A KNOB AND AN OPTION. The knob is a document's default table form; a
* document chooses its own at run time (DMarkdownDocument::set_table_form),
* and its flavour decides where the form is by_flavor.
*
*   RENAMED 2026.11.01 from text_config.h: every config header
* is cfg_<module>.h (dconfig_readme.html, 2.1).
*
*
* path:      /inc/djinterp/config/cpp/text/cfg_text.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.02.27
*                                                            revised: 2026.12.02
*******************************************************************************/

#ifndef DJINTERP_CONFIG_CPP_TEXT_CFG_TEXT_H
#define DJINTERP_CONFIG_CPP_TEXT_CFG_TEXT_H 1

// djinterp
#include "../../cfg_common.h"  // D_CFG_* helpers, user overrides


//==============================================================================
// 1.  KNOBS
//==============================================================================


// 1.1    Markdown
//------------------------------------------------------------------------------
// 1.1.1
// D_CFG_MARKDOWN_TABLES_BY_FLAVOR, D_CFG_MARKDOWN_TABLES_PIPE,
// D_CFG_MARKDOWN_TABLES_HTML
//   constant: the selectors of D_CFG_MARKDOWN_TABLES, as DMarkdownTableForm
// numbers its forms.
#define D_CFG_MARKDOWN_TABLES_BY_FLAVOR 0
#define D_CFG_MARKDOWN_TABLES_PIPE      1
#define D_CFG_MARKDOWN_TABLES_HTML      2

// 1.1.2
// D_CFG_MARKDOWN_TABLES
//   knob: the table form a new Markdown document writes. BY_FLAVOR writes a
// pipe table where the document's flavour has tables (GitHub's, GitLab's,
// Pandoc's and the rest) and an HTML table under CommonMark, which has none;
// PIPE and HTML write one form whatever the flavour. A table a pipe table
// cannot hold is written as HTML in every form.
#ifndef D_CFG_MARKDOWN_TABLES
    #define D_CFG_MARKDOWN_TABLES D_CFG_MARKDOWN_TABLES_BY_FLAVOR
#endif  // D_CFG_MARKDOWN_TABLES


//==============================================================================
// 2.  VALIDATION
//==============================================================================

#if !D_CFG_IS_INT_LITERAL(D_CFG_MARKDOWN_TABLES)
    #error "D_CFG_MARKDOWN_TABLES must name one of its values"
#endif

#if ( (D_CFG_NORM(D_CFG_MARKDOWN_TABLES) !=                                    \
       D_CFG_MARKDOWN_TABLES_BY_FLAVOR) &&                                     \
      (D_CFG_NORM(D_CFG_MARKDOWN_TABLES) != D_CFG_MARKDOWN_TABLES_PIPE) &&     \
      (D_CFG_NORM(D_CFG_MARKDOWN_TABLES) != D_CFG_MARKDOWN_TABLES_HTML) )
    #error "D_CFG_MARKDOWN_TABLES must be _BY_FLAVOR, _PIPE or _HTML"
#endif


#endif  // DJINTERP_CONFIG_CPP_TEXT_CFG_TEXT_H
