/*******************************************************************************
* djinterp [text]                                                     cfg_text.h
*
*   Feature configuration for the djinterp text module (cpp/text): how
* Markdown writes a table.
*   A knob and an option. The knob is a document's default table form; a
* document chooses its own at run time (DMarkdownDocument::set_table_form),
* and its flavour decides where the form is by_flavor.
*   Renamed on 2026.11.01 from text_config.h: every config header is
* cfg_<module>.h (dconfig_readme.html, 2.1).
*
*   targets:  cpp/text/markdown/markdown_template.hpp -> render_to_markdown
*   requires: cfg_common.h (user overrides, D_CFG_NORM, D_CFG_IS_INT_LITERAL)
*
* HOW TO USE
* ----------
*   Define the knob before the first djinterp header, or on the compiler's
* command line: -DD_CFG_MARKDOWN_TABLES=D_CFG_MARKDOWN_TABLES_HTML makes every
* new Markdown document write its tables as HTML. A value that names none of
* the three forms stops the build with its #error.
*
* OPTIONS
* -------
*   DMarkdownDocument::set_table_form, per document.
*
* CONFIGURATION
* -------------
*   D_CFG_MARKDOWN_TABLES, D_CFG_MARKDOWN_TABLES_BY_FLAVOR (the default),
* _PIPE or _HTML.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/config/cpp/text/cfg_text.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.02.27
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  KNOBS
    -----
    1.  Markdown
         1.  D_CFG_MARKDOWN_TABLES_BY_FLAVOR
         2.  D_CFG_MARKDOWN_TABLES_PIPE
         3.  D_CFG_MARKDOWN_TABLES_HTML
         4.  D_CFG_MARKDOWN_TABLES
2.  VALIDATION
    ----------
    1.  Values
*/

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
// D_CFG_MARKDOWN_TABLES_BY_FLAVOR
//   constant: D_CFG_MARKDOWN_TABLES's selector for a pipe table where the
// flavour has tables and HTML where it has none; DMarkdownTableForm's 0.
#define D_CFG_MARKDOWN_TABLES_BY_FLAVOR 0

// 1.1.2
// D_CFG_MARKDOWN_TABLES_PIPE
//   constant: D_CFG_MARKDOWN_TABLES's selector for a pipe table whatever the
// flavour; DMarkdownTableForm's 1.
#define D_CFG_MARKDOWN_TABLES_PIPE 1

// 1.1.3
// D_CFG_MARKDOWN_TABLES_HTML
//   constant: D_CFG_MARKDOWN_TABLES's selector for an HTML table whatever the
// flavour; DMarkdownTableForm's 2.
#define D_CFG_MARKDOWN_TABLES_HTML 2

// 1.1.4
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

// 2.1    Values
//------------------------------------------------------------------------------
#if !D_CFG_IS_INT_LITERAL(D_CFG_MARKDOWN_TABLES)
    #error "D_CFG_MARKDOWN_TABLES must name one of its values"
#endif

#if ( (D_CFG_NORM(D_CFG_MARKDOWN_TABLES) !=                                   \
       D_CFG_MARKDOWN_TABLES_BY_FLAVOR)                                  &&   \
      (D_CFG_NORM(D_CFG_MARKDOWN_TABLES) != D_CFG_MARKDOWN_TABLES_PIPE)  &&   \
      (D_CFG_NORM(D_CFG_MARKDOWN_TABLES) != D_CFG_MARKDOWN_TABLES_HTML) )
    #error "D_CFG_MARKDOWN_TABLES must be _BY_FLAVOR, _PIPE or _HTML"
#endif


#endif  // DJINTERP_CONFIG_CPP_TEXT_CFG_TEXT_H
