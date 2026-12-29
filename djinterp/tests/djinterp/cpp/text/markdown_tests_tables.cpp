/*******************************************************************************
* djinterp [text]                                      markdown_tests_tables.cpp
*
*   The group for how markdown_template.hpp's render_to_markdown writes a
* table: a pipe table where the document's flavour has tables, an HTML table
* under CommonMark, which has none, or one form chosen for the document; and
* the tables a pipe table cannot hold, which are HTML in every form. Each
* pipe table here was read back by cmark-gfm, GitHub's parser, and gave the
* HTML render_to_html writes for the same tree.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/text/markdown_tests_tables.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "./markdown_tests.hpp"  // corresponding header
// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
#include <utility>  // std::move
#include <vector>   // std::vector

#if D_ENV_LANG_IS_CPP11_OR_HIGHER


/*
d_tests_markdown_row
  A row of cells, each holding one text.

*/
static
md_new_block
d_tests_markdown_row(
    const std::vector<std::string>& _cells
)
{
    md_new_block row = djinterp::markdown::make_table_row<md_backend>();

    for (std::size_t i = 0; i < _cells.size(); ++i)
    {
        row->add_block(d_tests_markdown_holding(
                           djinterp::markdown::make_table_cell<md_backend>(),
                           _cells[i]));
    }

    return row;
}

/*
d_tests_markdown_table
  A table: a header section holding the first row, a body holding the
rest, the columns aligned left, none and right.

*/
static
md_new_block
d_tests_markdown_table(
    const std::vector<std::vector<std::string>>& _rows
)
{
    using namespace djinterp::markdown;

    std::vector<DMarkdownTableAlignment> aligned;
    md_new_block header = make_table_header<md_backend>();
    md_new_block body   = make_table_body<md_backend>();

    aligned.push_back(DMarkdownTableAlignment::left);
    aligned.push_back(DMarkdownTableAlignment::none);
    aligned.push_back(DMarkdownTableAlignment::right);

    md_new_block table = make_table<md_backend>(aligned);

    header->add_block(d_tests_markdown_row(_rows[0]));
    for (std::size_t i = 1; i < _rows.size(); ++i)
    {
        body->add_block(d_tests_markdown_row(_rows[i]));
    }

    table->add_block(std::move(header));
    table->add_block(std::move(body));

    return table;
}

/*
d_tests_markdown_abc
  The table most checks use: A, B, C over 1, 2, 3 and a short row, 4.

*/
static
md_new_block
d_tests_markdown_abc(void)
{
    std::vector<std::vector<std::string>> rows(3u);

    rows[0].push_back("A");
    rows[0].push_back("B");
    rows[0].push_back("C");
    rows[1].push_back("1");
    rows[1].push_back("2");
    rows[1].push_back("3");
    rows[2].push_back("4");

    return d_tests_markdown_table(rows);
}

/*
d_tests_markdown_written
  A document of one block, in a flavour and a table form, as Markdown.

*/
static
std::string
d_tests_markdown_written(
    md_new_block                           _block,
    djinterp::markdown::DMarkdownFlavor    _flavor,
    djinterp::markdown::DMarkdownTableForm _form
)
{
    md_document doc(_flavor);

    doc.set_table_form(_form);
    doc.root_block().add_block(std::move(_block));

    return doc.render_to_markdown();
}

// D_TESTS_MARKDOWN_ABC_PIPE, D_TESTS_MARKDOWN_ABC_HTML
//   constant: the table of d_tests_markdown_abc as a pipe table, and as
// HTML, each ending with the blank line that ends a block.
#define D_TESTS_MARKDOWN_ABC_PIPE                                              \
    "| A | B | C |\n| :--- | --- | ---: |\n| 1 | 2 | 3 |\n| 4 |  |  |\n\n"
#define D_TESTS_MARKDOWN_ABC_HTML                                              \
    "<table>\n<thead>\n<tr>\n<th align=\"left\">A</th>\n<th>B</th>\n"          \
    "<th align=\"right\">C</th>\n</tr>\n</thead>\n<tbody>\n<tr>\n"             \
    "<td align=\"left\">1</td>\n<td>2</td>\n<td align=\"right\">3</td>\n"      \
    "</tr>\n<tr>\n<td align=\"left\">4</td>\n</tr>\n</tbody>\n</table>\n\n"

/*
d_tests_markdown_tables_forms
  The forms: by flavour, and chosen.

*/
static
void
d_tests_markdown_tables_forms(void)
{
    using namespace djinterp::markdown;

    md_document doc;

    // the default is the knob's, and the flavours that read pipe tables
    D_TESTS_TEXT_CHECK(doc.table_form() == DMarkdownTableForm::by_flavor);
    D_TESTS_TEXT_CHECK(!doc.writes_pipe_tables());
    D_TESTS_TEXT_CHECK(
        ( (markdown_flavor_has_pipe_tables(DMarkdownFlavor::github))       &&
          (markdown_flavor_has_pipe_tables(DMarkdownFlavor::pandoc))       &&
          (markdown_flavor_has_pipe_tables(DMarkdownFlavor::djot))         &&
          (!markdown_flavor_has_pipe_tables(DMarkdownFlavor::commonmark))  &&
          (!markdown_flavor_has_pipe_tables(DMarkdownFlavor::unspecified)) ));
    doc.set_flavor(DMarkdownFlavor::gitlab);
    D_TESTS_TEXT_CHECK(doc.writes_pipe_tables());
    doc.set_table_form(DMarkdownTableForm::html);
    D_TESTS_TEXT_CHECK(!doc.writes_pipe_tables());

    D_TESTS_TEXT_CHECK(d_tests_text_same(
                           d_tests_markdown_written(
                               d_tests_markdown_abc(),
                               DMarkdownFlavor::github,
                               DMarkdownTableForm::by_flavor).c_str(),
                           D_TESTS_MARKDOWN_ABC_PIPE));
    D_TESTS_TEXT_CHECK(d_tests_text_same(
                           d_tests_markdown_written(
                               d_tests_markdown_abc(),
                               DMarkdownFlavor::commonmark,
                               DMarkdownTableForm::by_flavor).c_str(),
                           D_TESTS_MARKDOWN_ABC_HTML));
    D_TESTS_TEXT_CHECK(d_tests_text_same(d_tests_markdown_written(
                                             d_tests_markdown_abc(),
                                             DMarkdownFlavor::commonmark,
                                             DMarkdownTableForm::pipe).c_str(),
                                         D_TESTS_MARKDOWN_ABC_PIPE));
    D_TESTS_TEXT_CHECK(d_tests_text_same(d_tests_markdown_written(
                                             d_tests_markdown_abc(),
                                             DMarkdownFlavor::github,
                                             DMarkdownTableForm::html).c_str(),
                                         D_TESTS_MARKDOWN_ABC_HTML));

    return;
}

/*
d_tests_markdown_tables_escaped
  A '|' in a cell's text, code span or destination, escaped so that it
stays in its cell; a backslash before it kept.

*/
static
void
d_tests_markdown_tables_escaped(void)
{
    using namespace djinterp::markdown;

    std::vector<std::vector<std::string>> rows(2u);
    md_new_block                          cell = make_table_cell<md_backend>();

    rows[0].push_back("a|b");
    rows[0].push_back("c\\");
    rows[1].push_back("x\\|y");

    md_new_block table = d_tests_markdown_table(rows);
    md_new_block row   = make_table_row<md_backend>();

    cell->add_inline(make_code_span<md_backend>("p|q"));
    row->add_block(std::move(cell));
    cell = make_table_cell<md_backend>();
    md_new_inline link = make_link<md_backend>("/u|v");

    link->add_inline(d_tests_markdown_text("t"));
    cell->add_inline(std::move(link));
    row->add_block(std::move(cell));
    table->add_block(std::move(row));

    D_TESTS_TEXT_CHECK(d_tests_text_same(
        d_tests_markdown_written(
            std::move(table),
            DMarkdownFlavor::github,
            DMarkdownTableForm::by_flavor).c_str(),
        "| a\\|b | c\\\\ |\n| :--- | --- |\n| x\\\\\\|y |  |\n"
        "| `p\\|q` | [t](/u\\|v) |\n\n"));

    return;
}

/*
d_tests_markdown_tables_refused
  The tables a pipe table cannot hold, as HTML under GFM: no header, two
header rows, a row longer than the header, a line break in a cell.

*/
static
void
d_tests_markdown_tables_refused(void)
{
    using namespace djinterp::markdown;

    std::vector<std::string> one(1u,
                                 "a");
    std::vector<std::string> two(2u,
                                 "b");
    md_new_block             table = make_table<md_backend>();
    md_new_block             head  = make_table_header<md_backend>();
    md_new_block             cell  = make_table_cell<md_backend>();

    // rows only
    table->add_block(d_tests_markdown_row(one));
    D_TESTS_TEXT_CHECK(d_tests_text_same(
        d_tests_markdown_written(
            std::move(table),
            DMarkdownFlavor::github,
            DMarkdownTableForm::pipe).c_str(),
        "<table>\n<tbody>\n<tr>\n<td>a</td>\n</tr>\n</tbody>\n</table>\n\n"));

    // two header rows
    table = make_table<md_backend>();
    head->add_block(d_tests_markdown_row(one));
    head->add_block(d_tests_markdown_row(one));
    table->add_block(std::move(head));
    D_TESTS_TEXT_CHECK(d_tests_markdown_written(
                           std::move(table),
                           DMarkdownFlavor::github,
                           DMarkdownTableForm::pipe).compare(0,
                                                             7u,
                                                             "<table>") == 0);

    // a row longer than the header
    table = make_table<md_backend>();
    head  = make_table_header<md_backend>();
    head->add_block(d_tests_markdown_row(one));
    table->add_block(std::move(head));
    table->add_block(d_tests_markdown_row(two));
    D_TESTS_TEXT_CHECK(d_tests_markdown_written(
                           std::move(table),
                           DMarkdownFlavor::github,
                           DMarkdownTableForm::pipe).compare(0,
                                                             7u,
                                                             "<table>") == 0);

    // a hard break in a cell
    table = make_table<md_backend>();
    head  = make_table_header<md_backend>();
    md_new_block row = make_table_row<md_backend>();
    cell->add_inline(d_tests_markdown_text("x"));
    cell->add_inline(make_hard_break<md_backend>());
    cell->add_inline(d_tests_markdown_text("y"));
    row->add_block(std::move(cell));
    head->add_block(std::move(row));
    table->add_block(std::move(head));
    D_TESTS_TEXT_CHECK(d_tests_text_same(
        d_tests_markdown_written(
            std::move(table),
            DMarkdownFlavor::github,
            DMarkdownTableForm::pipe).c_str(),
        "<table>\n<thead>\n<tr>\n<th>x<br />\ny</th>\n</tr>\n</thead>\n"
        "</table>\n\n"));

    return;
}

/*
d_tests_markdown_tables_nested
  A pipe table in a list item and in a quote, its lines prefixed; in HTML,
a tight item's table starts its own line, as cmark-gfm writes it.

*/
static
void
d_tests_markdown_tables_nested(void)
{
    using namespace djinterp::markdown;

    md_new_block item  = make_list_item<md_backend>();
    md_new_block list  = make_list<md_backend>(false);
    md_new_block quote = make_block_quote<md_backend>();
    md_document  doc(DMarkdownFlavor::github);

    item->add_block(d_tests_markdown_abc());
    list->add_block(std::move(item));
    quote->add_block(d_tests_markdown_abc());

    item = make_list_item<md_backend>();
    item->add_block(make_thematic_break<md_backend>());
    md_new_block rule = make_list<md_backend>(false);
    rule->add_block(std::move(item));
    doc.root_block().add_block(std::move(rule));
    D_TESTS_TEXT_CHECK(d_tests_text_same(doc.render_to_html().c_str(),
                                         "<ul>\n<li>\n<hr />\n</li>\n</ul>\n"));

    D_TESTS_TEXT_CHECK(d_tests_text_same(
        d_tests_markdown_written(
            std::move(list),
            DMarkdownFlavor::github,
            DMarkdownTableForm::by_flavor).c_str(),
        "- | A | B | C |\n  | :--- | --- | ---: |\n  | 1 | 2 | 3 |\n"
        "  | 4 |  |  |\n\n"));
    D_TESTS_TEXT_CHECK(d_tests_text_same(
        d_tests_markdown_written(
            std::move(quote),
            DMarkdownFlavor::github,
            DMarkdownTableForm::by_flavor).c_str(),
        "> | A | B | C |\n> | :--- | --- | ---: |\n> | 1 | 2 | 3 |\n"
        "> | 4 |  |  |\n\n"));

    return;
}

/*
d_tests_markdown_render_tables
  Tests the following:
  - a new document's table form is the knob's, by_flavor; GitHub's,
    GitLab's, Pandoc's and Djot's flavours read pipe tables, CommonMark and
    an unspecified flavour do not; set_table_form chooses one form
  - by flavour, a pipe table under GFM and HTML under CommonMark; pipe and
    html chosen, whatever the flavour; each column's alignment in the
    delimiter row; a short row filled with empty cells
  - a '|' in a cell's text, code span or destination is escaped, and a
    backslash before it kept, as cmark-gfm reads them back
  - no header, two header rows, a row longer than the header or a line
    break in a cell: HTML, even when pipe is chosen
  - a pipe table in a list item and in a quote, its lines prefixed; in
    HTML, a tight item's first block, when not a paragraph, starts its own
    line, as cmark's does

*/
void
d_tests_markdown_render_tables(void)
{
    d_tests_markdown_tables_forms();
    d_tests_markdown_tables_escaped();
    d_tests_markdown_tables_refused();
    d_tests_markdown_tables_nested();

    return;
}


#endif  // C++11
