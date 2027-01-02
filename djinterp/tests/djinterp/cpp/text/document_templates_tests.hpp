/*******************************************************************************
* djinterp [text]                                   document_templates_tests.hpp
*
*   Unit tests for the dialect-agnostic document-template subframework built
* this session.  Each test is a `bool()` predicate in ::djinterp::testing, in
* the DTest convention (see the runner: D_TO_RUN wires each into
* DReportBuilder::run).  Grouped by the header under test:
*
*     I.   document_attributes      - the open kv hint bag: keys, flags, tokens
*     II.  DDocumentRenderer        - the abstract protocol + plain realization
*     III. DDocumentTable           - content model: build API, queries, render
*     IV.  DTitlePage               - cover composition + knobs
*     V.   DPdfCanvasDocumentRenderer - the PDF face over DPdfCanvas
*
*   The plain-text renderer's str() is the observable surface for I-IV
* (semantics are format-independent, so verifying them in text verifies them
* everywhere).  The PDF back end exposes no post-render text, so V is
* integration-level: each construct is driven through the renderer and the
* emitted document is checked to be a well-formed PDF (%PDF header) with no
* fault - which exercises the escape, table-forwarding, and style-resolution
* paths end to end.
*
*
* requires:  C++98 <--> C++26
* path:      /tests/djinterp/cpp/text/document_templates_tests.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.11
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  ATTRIBUTES (document_attributes)
    --------------------------------
2.  RENDERERS (DDocumentRenderer)
    -----------------------------
3.  TABLES (DDocumentTable)
    -----------------------
4.  TITLE PAGES (DTitlePage)
    ------------------------
5.  THE PDF CANVAS RENDERER (DPdfCanvasDocumentRenderer)
    ----------------------------------------------------
*/

#ifndef DJINTERP_TESTS_DOCUMENT_TEMPLATES_
#define DJINTERP_TESTS_DOCUMENT_TEMPLATES_ 1

// std
#include <string>  // std::string
// djinterp
// djinterp (subframework under test)
#include "../../../../inc/djinterp/cpp/util/document/templates/document_attributes.hpp"  // DDocAttributes
#include "../../../../inc/djinterp/cpp/util/document/templates/document_renderer.hpp"  // DPlainDocumentRenderer
#include "../../../../inc/djinterp/cpp/util/document/templates/document_table.hpp"  // DDocAttributes
#include "../../../../inc/djinterp/cpp/util/document/templates/title_page.hpp"  // DTitlePage
#include "../../../../inc/djinterp/cpp/util/pdf/pdf_canvas_document_renderer.hpp"  // attr_has

namespace djinterp
{
namespace testing
{

// - small shared predicates (inline: this header may be included widely) -

// contains
//   whether _needle occurs in _hay.
inline
bool
contains(
    const std::string& _hay,
    const std::string& _needle
)
{
    return _hay.find(_needle) != std::string::npos;
}

// looks_like_pdf
//   whether _bytes begin with the PDF signature.
inline
bool
looks_like_pdf(
    const std::string& _bytes
)
{
    return ( (_bytes.size() >= 4) &&
             (_bytes.compare(0,
                             4,
                             "%PDF") == 0) );
}


//==============================================================================
// 1.  ATTRIBUTES (document_attributes)
//==============================================================================

// a set key reads back; an absent key yields the fallback.
inline
bool
tests_attr_set_and_read()
{
    DDocAttributes a;
    a.set(doc_attr_color,
          std::string("#2E7D32"));

    return ( (attr_has(a,
                       doc_attr_color))                        &&
             (attr_or(a,
                      doc_attr_color,
                      std::string("x")) == "#2E7D32")          &&
             (attr_or(a,
                      doc_attr_width,
                      std::string("fallback")) == "fallback")  &&
             (!attr_has(a,
                        doc_attr_width)) );
}

// face flags parse; an absent flag yields the fallback.
inline
bool
tests_attr_flag_parsing()
{
    DDocAttributes a;
    a.set(doc_attr_bold,
          std::string("true"));
    a.set(doc_attr_italic,
          std::string("false"));

    return ( (attr_flag(a,
                        doc_attr_bold,
                        false) == true)   &&
             (attr_flag(a,
                        doc_attr_italic,
                        true)  == false)  &&
             // unset: fallback
             (attr_flag(a,
                        doc_attr_wrap,
                        true)  == true) );
}

// alignment tokens round-trip; only the first character is significant.
inline
bool
tests_align_token_roundtrip()
{
    return ( (std::string(align_to_string(DTextAlignment::center)) ==
              "center")                                                 &&
             (align_from_string("right",
                                DTextAlignment::left) ==
                                DTextAlignment::right)                  &&
             (align_from_string(
                  "",
                  DTextAlignment::justify) == DTextAlignment::justify)  &&
             (align_from_string("C") == DTextAlignment::center) );
}

// attr_align reads the align key, falling back when unset.
inline
bool
tests_attr_align_reads_key()
{
    DDocAttributes a;
    a.set(doc_attr_align,
          std::string("center"));

    DDocAttributes empty;

    return ( (attr_align(a,
                         DTextAlignment::left)  == DTextAlignment::center) &&
             (attr_align(empty,
                         DTextAlignment::right) == DTextAlignment::right) );
}


//==============================================================================
// 2.  RENDERERS (DDocumentRenderer)
//==============================================================================
// plain realization.

// a level-1 heading is underlined; a paragraph follows as its own line.
inline
bool
tests_plain_heading_and_paragraph()
{
    DPlainDocumentRenderer r;
    r.heading(1,
              "Overview",
              DDocAttributes());
    r.paragraph("a paragraph line",
                DDocAttributes());

    const std::string s = r.str();

    return ( (contains(s,
                       "Overview"))  &&
             // 8-wide '=' underline for "Overview"
             (contains(s,
                       "========"))  &&
             (contains(s,
                       "a paragraph line")) );
}

// an ordered list numbers its items.
inline
bool
tests_plain_ordered_list()
{
    DPlainDocumentRenderer r;
    r.begin_list(true,
                 DDocAttributes());
    r.list_item("first",
                DDocAttributes());
    r.list_item("second",
                DDocAttributes());
    r.end_list();

    const std::string s = r.str();

    return ( (contains(s,
                       "1. first")) &&
             (contains(s,
                       "2. second")) );
}

// key_value renders "key: value"; a rule is a run of dashes.
inline
bool
tests_plain_key_value_and_rule()
{
    DPlainDocumentRenderer r;
    r.key_value("Author",
                "teer",
                DDocAttributes());
    r.rule(DDocAttributes());

    const std::string s = r.str();

    return ( (contains(s,
                       "Author: teer")) &&
             (contains(s,
                       "----------")) );
}

// a page break emits the form-feed character.
inline
bool
tests_plain_page_break()
{
    DPlainDocumentRenderer r;
    r.paragraph("before",
                DDocAttributes());
    r.page_break();
    r.paragraph("after",
                DDocAttributes());

    const std::string s = r.str();

    return ( (contains(s,
                       "\f"))      &&
             (contains(s,
                       "before"))  &&
             (contains(s,
                       "after")) );
}


//==============================================================================
// 3.  TABLES (DDocumentTable)
//==============================================================================

// the build API and queries agree on shape.
inline
bool
tests_table_build_queries()
{
    DDocumentTable t;
    t.add_column("Module").add_column("Rate",
                                      DTextAlignment::right);
    t.add_row({ "color", "100.00%" });
    t.add_row({ "table", "97.50%"  });

    return ( (t.column_count() == 2)    &&
             (t.row_count()    == 2)    &&
             (t.columns().size() == 2)  &&
             (t.rows().size()    == 2) );
}

// to_string carries the caption, a column separator, and the cells.
inline
bool
tests_table_render_monospace()
{
    DDocumentTable t;
    t.set_caption("Summary",
                  2);
    t.add_column("K").add_column("V",
                                 DTextAlignment::right,
                                 8);
    t.add_row({ "alpha", "1" });

    const std::string s = t.to_string();

    return ( (contains(s,
                       "Summary"))  &&
             // level-2 caption underline
             (contains(s,
                       "-------"))  &&
             (contains(s,
                       "alpha"))    &&
             // column separator
             (contains(s,
                       " | ")) );
}

// a row shorter than the column list renders (padded, never truncated).
inline
bool
tests_table_ragged_row()
{
    DDocumentTable t;
    t.add_column("A").add_column("B").add_column("C");
    t.add_row({ "only-one" });

    return contains(t.to_string(),
                    "only-one");
}

// the factory seats the given headers.
inline
bool
tests_make_document_table_factory()
{
    DDocumentTable t = make_document_table({ "X", "Y", "Z" });

    return (t.column_count() == 3);
}


//==============================================================================
// 4.  TITLE PAGES (DTitlePage)
//==============================================================================

// the cover carries title, subtitle, banner, author, date, and fields.
inline
bool
tests_title_page_composition()
{
    DTitlePage p;
    p.set_title("Report")
     .set_subtitle("subtitle")
     .set_author("teer")
     .set_date("2026-07-11")
     .set_banner("PASS",
                 "verdict.pass")
     .add_field("Rate",
                "100.00%");

    const std::string s = p.to_string();

    return ( (contains(s,
                       "Report"))            &&
             (contains(s,
                       "subtitle"))          &&
             (contains(s,
                       "PASS"))              &&
             (contains(s,
                       "Author: teer"))      &&
             (contains(s,
                       "Date: 2026-07-11"))  &&
             (contains(s,
                       "Rate: 100.00%")) );
}

// the page-break knob toggles the trailing form feed.
inline
bool
tests_title_page_page_break_toggle()
{
    DTitlePage on;
    on.set_title("T");
    const bool has_break = contains(on.to_string(),
                                    "\f");

    DTitlePage off;
    off.set_title("T").set_page_break(false);
    const bool no_break = !contains(off.to_string(),
                                    "\f");

    return ( (has_break) &&
             (no_break) );
}

// the emitted style-name constants are the documented values.
inline
bool
tests_title_page_style_name_constants()
{
    return ( (std::string(title_page_style_title)    == "title_page.title")  &&
             (std::string(title_page_style_subtitle) ==
              "title_page.subtitle")                                         &&
             (std::string(title_page_style_field)    == "title_page.field") );
}


//==============================================================================
// 5.  THE PDF CANVAS RENDERER (DPdfCanvasDocumentRenderer)
//==============================================================================
// integration smoke.

// a title page drives cleanly to a well-formed PDF.
inline
bool
tests_pdf_renders_title_page()
{
    DPdfCanvasDocumentRenderer r;

    DTitlePage p;
    p.set_title("T").set_banner("PASS",
                                "verdict.pass");
    p.render(r);

    return looks_like_pdf(r.to_bytes());
}

// a table forwards through the monospace engine to a well-formed PDF.
inline
bool
tests_pdf_renders_table()
{
    DPdfCanvasDocumentRenderer r;

    DDocumentTable t;
    t.add_column("A").add_column("B",
                                 DTextAlignment::right);
    t.add_row({ "x", "1" });
    t.render(r);

    return looks_like_pdf(r.to_bytes());
}

// text containing braces is escaped rather than mistaken for placeholders.
inline
bool
tests_pdf_handles_brace_text()
{
    DPdfCanvasDocumentRenderer r;

    r.paragraph("value with {curly} and {{already}}",
                DDocAttributes());

    return looks_like_pdf(r.to_bytes());
}

// a registered style name resolves during rendering.
inline
bool
tests_pdf_resolves_registered_style()
{
    DPdfCanvasDocumentRenderer r;

    DCanvasStyle style(DPdfFont(DPdfBaseFont::helvetica_bold,
                                20.0));
    style.color = DPdfColor::green();
    r.register_style("verdict.pass",
                     style);

    DDocAttributes a;
    a.set(doc_attr_style,
          std::string("verdict.pass"));
    r.paragraph("PASS",
                a);

    return looks_like_pdf(r.to_bytes());
}

}  // namespace testing
}  // namespace djinterp


#endif  // DJINTERP_TESTS_DOCUMENT_TEMPLATES_
