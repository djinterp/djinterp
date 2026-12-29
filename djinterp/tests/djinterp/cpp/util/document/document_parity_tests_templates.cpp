/*******************************************************************************
* djinterp [utility]                         document_parity_tests_templates.cpp
*
*   The document templates in C, document_table.h and title_page.h, against
* the C++ they port. Tables and covers made at random from a fixed seed -
* columns of every alignment, with and without widths, styles and further
* hints that the folded ones must override, ragged rows, captions at any
* level; covers with any of their parts unset, a banner with or without a
* style, fields, and the space and page break turned off - give, from a
* renderer of each tier that records every call with its hints in order, one
* log, from both plain renderers one text, and from both tiers' dialects one
* whole document in every format, its frame titled or bare.
*   Below C++11, the document module's floor, the groups are skipped.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/util/document/document_parity_tests_templates.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.10
*                                                            revised: 2026.12.28
*******************************************************************************/

#include "document_parity_tests.hpp"  // the suite's entry points, DTest's face
// std
#include <cstddef>  // std::size_t
#include <cstring>  // std::memset
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../../inc/djinterp/c/util/document/document_dialect.h"  // the C dialects
#include "../../../../../inc/djinterp/c/util/document/document_table.h"  // the C table
#include "../../../../../inc/djinterp/c/util/document/title_page.h"  // the C cover
#include "../../../../../inc/djinterp/cpp/util/document/templates/document_dialect.hpp"  // the C++ dialects
#include "../../../../../inc/djinterp/cpp/util/document/templates/document_table.hpp"  // the C++ table
#include "../../../../../inc/djinterp/cpp/util/document/templates/title_page.hpp"  // the C++ cover


// g_templates_suite
//   the suite being built, for the checks; set by
// d_tests_document_parity_templates_block.
static dj_test_suite* g_templates_suite = NULL;

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// D_TESTS_DOC_T_CHECK
//   macro: one check, recorded against the test open in the suite.
#define D_TESTS_DOC_T_CHECK(expr)                                              \
    (void)d_test_suite_check(g_templates_suite, ((expr) ? true : false),      \
                             #expr, __FILE__, __LINE__)

// how many random tables and covers each group draws
static const int d_tests_doc_t_rounds = 400;

/*
DTestsDocTRandom
  xorshift64: the templates' source, the same on every platform.
*/
struct DTestsDocTRandom
{
    unsigned long long state;

    unsigned long long next()
    {
        state ^= state << 13;
        state ^= state >> 7;
        state ^= state << 17;

        return state;
    }

    int between(
        int _low,
        int _high
    )
    {
        return _low + static_cast<int>(
            next() % static_cast<unsigned long long>(_high - _low + 1));
    }

    // printable text, sometimes empty
    std::string text()
    {
        static const char letters[] =
            "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789"
            " .,:;!?-_()'#%&*+/<=>@";
        const int   length = ((next() % 6u) == 0u) ? 0 : between(1, 24);
        std::string t;

        for (int i = 0; i < length; ++i)
        {
            t.push_back(letters[next() % (sizeof(letters) - 1u)]);
        }

        return t;
    }
};

/*
d_tests_doc_t_bag
  A bag written as "{k=v,k=v}", in its order, from a C++ bag.
*/
static std::string
d_tests_doc_t_bag(
    const djinterp::DDocAttributes& _attrs
)
{
    std::string out = "{";

    for (const auto& entry : _attrs)
    {
        out += entry.first + "=" + entry.second + ",";
    }

    return out + "}";
}

/*
d_tests_doc_t_bag_c
  A bag written as "{k=v,k=v}", in its order, from a C bag.
*/
static std::string
d_tests_doc_t_bag_c(
    const struct dj_doc_attributes* _attrs
)
{
    std::string out = "{";
    std::size_t i   = 0;

    for (i = 0; i < d_doc_attributes_count(_attrs); ++i)
    {
        out += std::string(_attrs->items[i].key) + "=" +
               _attrs->items[i].value + ",";
    }

    return out + "}";
}

/*
DTestsDocTLog
  A C++ renderer that records every call, with its hints, in order.
*/
class DTestsDocTLog
    : public djinterp::DDocumentRenderer
{
public:
    using bag = djinterp::DDocAttributes;

    std::string log;

    void begin_document(const bag& _a) override
    {
        log += "begin_document " + d_tests_doc_t_bag(_a) + "\n";
    }

    void end_document() override
    {
        log += "end_document\n";
    }

    void heading(std::size_t _level, const std::string& _t,
                 const bag& _a) override
    {
        log += "heading " + std::to_string(_level) + " [" + _t + "] " +
               d_tests_doc_t_bag(_a) + "\n";
    }

    void paragraph(const std::string& _t, const bag& _a) override
    {
        log += "paragraph [" + _t + "] " + d_tests_doc_t_bag(_a) + "\n";
    }

    void key_value(const std::string& _k, const std::string& _v,
                   const bag& _a) override
    {
        log += "key_value [" + _k + "] [" + _v + "] " + d_tests_doc_t_bag(_a) +
               "\n";
    }

    void rule(const bag& _a) override
    {
        log += "rule " + d_tests_doc_t_bag(_a) + "\n";
    }

    void vertical_space(double _amount, const bag& _a) override
    {
        log += "vertical_space " + std::to_string(_amount) + " " +
               d_tests_doc_t_bag(_a) + "\n";
    }

    void page_break() override
    {
        log += "page_break\n";
    }

    void begin_list(bool _ordered, const bag& _a) override
    {
        log += "begin_list " + std::to_string(_ordered ? 1 : 0) + " " +
               d_tests_doc_t_bag(_a) + "\n";
    }

    void list_item(const std::string& _t, const bag& _a) override
    {
        log += "list_item [" + _t + "] " + d_tests_doc_t_bag(_a) + "\n";
    }

    void end_list() override
    {
        log += "end_list\n";
    }

    void begin_table(const bag& _a) override
    {
        log += "begin_table " + d_tests_doc_t_bag(_a) + "\n";
    }

    void table_column(const std::string& _h, const bag& _a) override
    {
        log += "table_column [" + _h + "] " + d_tests_doc_t_bag(_a) + "\n";
    }

    void begin_row(const bag& _a) override
    {
        log += "begin_row " + d_tests_doc_t_bag(_a) + "\n";
    }

    void cell(const std::string& _t, const bag& _a) override
    {
        log += "cell [" + _t + "] " + d_tests_doc_t_bag(_a) + "\n";
    }

    void end_row() override
    {
        log += "end_row\n";
    }

    void end_table() override
    {
        log += "end_table\n";
    }

protected:
    void write_line(const std::string& _t, const bag& _a) override
    {
        log += "write_line [" + _t + "] " + d_tests_doc_t_bag(_a) + "\n";
    }
};

// the C recorder's slots, each as DTestsDocTLog's member of its name
static std::string& d_tests_doc_t_log(void* _c)
{
    return *static_cast<std::string*>(_c);
}

static std::string d_tests_doc_t_str(const char* _t, size_t _n)
{
    return std::string(_t, _n);
}

static int32_t d_tests_doc_t_c_write_line(void* _c, const char* _t, size_t _n,
                                          const struct dj_doc_attributes* _a)
{
    d_tests_doc_t_log(_c) += "write_line [" + d_tests_doc_t_str(_t, _n) +
                             "] " + d_tests_doc_t_bag_c(_a) + "\n";
    return 1;
}

static int32_t d_tests_doc_t_c_begin_document(
    void* _c, const struct dj_doc_attributes* _a)
{
    d_tests_doc_t_log(_c) += "begin_document " + d_tests_doc_t_bag_c(_a) + "\n";
    return 1;
}

static int32_t d_tests_doc_t_c_end_document(void* _c)
{
    d_tests_doc_t_log(_c) += "end_document\n";
    return 1;
}

static int32_t d_tests_doc_t_c_heading(void* _c, size_t _level, const char* _t,
                                       size_t _n,
                                       const struct dj_doc_attributes* _a)
{
    d_tests_doc_t_log(_c) += "heading " + std::to_string(_level) + " [" +
                             d_tests_doc_t_str(_t, _n) + "] " +
                             d_tests_doc_t_bag_c(_a) + "\n";
    return 1;
}

static int32_t d_tests_doc_t_c_paragraph(void* _c, const char* _t, size_t _n,
                                         const struct dj_doc_attributes* _a)
{
    d_tests_doc_t_log(_c) += "paragraph [" + d_tests_doc_t_str(_t, _n) + "] " +
                             d_tests_doc_t_bag_c(_a) + "\n";
    return 1;
}

static int32_t d_tests_doc_t_c_key_value(void* _c, const char* _k, size_t _kn,
                                         const char* _v, size_t _vn,
                                         const struct dj_doc_attributes* _a)
{
    d_tests_doc_t_log(_c) += "key_value [" + d_tests_doc_t_str(_k, _kn) +
                             "] [" + d_tests_doc_t_str(_v, _vn) + "] " +
                             d_tests_doc_t_bag_c(_a) + "\n";
    return 1;
}

static int32_t d_tests_doc_t_c_rule(void* _c,
                                    const struct dj_doc_attributes* _a)
{
    d_tests_doc_t_log(_c) += "rule " + d_tests_doc_t_bag_c(_a) + "\n";
    return 1;
}

static int32_t d_tests_doc_t_c_space(void* _c, double _amount,
                                     const struct dj_doc_attributes* _a)
{
    d_tests_doc_t_log(_c) += "vertical_space " + std::to_string(_amount) +
                             " " + d_tests_doc_t_bag_c(_a) + "\n";
    return 1;
}

static int32_t d_tests_doc_t_c_page_break(void* _c)
{
    d_tests_doc_t_log(_c) += "page_break\n";
    return 1;
}

static int32_t d_tests_doc_t_c_begin_list(void* _c, int32_t _ordered,
                                          const struct dj_doc_attributes* _a)
{
    d_tests_doc_t_log(_c) += "begin_list " + std::to_string(_ordered ? 1 : 0) +
                             " " + d_tests_doc_t_bag_c(_a) + "\n";
    return 1;
}

static int32_t d_tests_doc_t_c_list_item(void* _c, const char* _t, size_t _n,
                                         const struct dj_doc_attributes* _a)
{
    d_tests_doc_t_log(_c) += "list_item [" + d_tests_doc_t_str(_t, _n) + "] " +
                             d_tests_doc_t_bag_c(_a) + "\n";
    return 1;
}

static int32_t d_tests_doc_t_c_end_list(void* _c)
{
    d_tests_doc_t_log(_c) += "end_list\n";
    return 1;
}

static int32_t d_tests_doc_t_c_begin_table(void* _c,
                                           const struct dj_doc_attributes* _a)
{
    d_tests_doc_t_log(_c) += "begin_table " + d_tests_doc_t_bag_c(_a) + "\n";
    return 1;
}

static int32_t d_tests_doc_t_c_table_column(void* _c, const char* _h,
                                            size_t _n,
                                            const struct dj_doc_attributes* _a)
{
    d_tests_doc_t_log(_c) += "table_column [" + d_tests_doc_t_str(_h, _n) +
                             "] " + d_tests_doc_t_bag_c(_a) + "\n";
    return 1;
}

static int32_t d_tests_doc_t_c_begin_row(void* _c,
                                         const struct dj_doc_attributes* _a)
{
    d_tests_doc_t_log(_c) += "begin_row " + d_tests_doc_t_bag_c(_a) + "\n";
    return 1;
}

static int32_t d_tests_doc_t_c_cell(void* _c, const char* _t, size_t _n,
                                    const struct dj_doc_attributes* _a)
{
    d_tests_doc_t_log(_c) += "cell [" + d_tests_doc_t_str(_t, _n) + "] " +
                             d_tests_doc_t_bag_c(_a) + "\n";
    return 1;
}

static int32_t d_tests_doc_t_c_end_row(void* _c)
{
    d_tests_doc_t_log(_c) += "end_row\n";
    return 1;
}

static int32_t d_tests_doc_t_c_end_table(void* _c)
{
    d_tests_doc_t_log(_c) += "end_table\n";
    return 1;
}

/*
d_tests_doc_t_recorder
  The C recorder's table over a string.
*/
static struct dj_doc_renderer
d_tests_doc_t_recorder(
    std::string* _log
)
{
    struct dj_doc_renderer r;

    std::memset(&r, 0, sizeof(r));
    r.size           = sizeof(r);
    r.context        = _log;
    r.write_line     = d_tests_doc_t_c_write_line;
    r.begin_document = d_tests_doc_t_c_begin_document;
    r.end_document   = d_tests_doc_t_c_end_document;
    r.heading        = d_tests_doc_t_c_heading;
    r.paragraph      = d_tests_doc_t_c_paragraph;
    r.key_value      = d_tests_doc_t_c_key_value;
    r.rule           = d_tests_doc_t_c_rule;
    r.vertical_space = d_tests_doc_t_c_space;
    r.page_break     = d_tests_doc_t_c_page_break;
    r.begin_list     = d_tests_doc_t_c_begin_list;
    r.list_item      = d_tests_doc_t_c_list_item;
    r.end_list       = d_tests_doc_t_c_end_list;
    r.begin_table    = d_tests_doc_t_c_begin_table;
    r.table_column   = d_tests_doc_t_c_table_column;
    r.begin_row      = d_tests_doc_t_c_begin_row;
    r.cell           = d_tests_doc_t_c_cell;
    r.end_row        = d_tests_doc_t_c_end_row;
    r.end_table      = d_tests_doc_t_c_end_table;

    return r;
}

// keys and values a column's further hints, and a table's own, draw from;
// "align", "width" and "style" are among them, for the folded ones to
// override
static const char* const d_tests_doc_t_keys[] =
{
    "align", "width", "style", "color", "x-own", "font"
};
static const char* const d_tests_doc_t_values[] =
{
    "right", "9", "zebra", "#FF0000", "1", "", "mono"
};

/*
d_tests_doc_t_formats
  A template rendered whole in every format, by both tiers' dialects, with a
frame titled or bare: whether every format gives one text.
*/
template<typename Template>
static bool
d_tests_doc_t_formats(
    DTestsDocTRandom& _random,
    const Template&   _cpp,
    dj_doc_render_fn  _render,
    const void*       _c
)
{
    djinterp::DDocAttributes cpp_frame;
    struct dj_doc_attributes c_frame;
    bool                     same = true;

    d_doc_attributes_init(&c_frame);

    if ((_random.next() % 2u) == 0u)
    {
        cpp_frame.set("title", "T & <it's>");
        (void)d_doc_attributes_set(&c_frame, "title", "T & <it's>");
    }

    for (int f = 0; f < static_cast<int>(D_DOC_FORMAT_COUNT); ++f)
    {
        struct dj_string text = { 0u, NULL, 0u };
        const std::string cpp = djinterp::render_to_string(
            static_cast<djinterp::DDocumentFormat>(f), _cpp, cpp_frame);

        // the C rendering is made and compared only while every format so
        // far has matched
        if (same)
        {
            same = (d_doc_render_to_string(f,
                                           _render,
                                           _c,
                                           &c_frame,
                                           &text) != 0);
        }

        if (same)
        {
            same = (std::string((text.text != NULL) ? text.text : "",
                                text.size) == cpp);
        }

        d_string_free_contents(&text);
    }

    d_doc_attributes_free(&c_frame);

    return same;
}

/*
d_tests_doc_t_tables_group
  Tests the following:
  - random tables give one call log, hints and all, from both tiers
  - and one text from both plain renderers, which d_doc_table_to_string
    gives too
  - and one whole document from both tiers' dialects in every format
  - a table needs no columns or rows to render, and is empty with neither
*/
static void
d_tests_doc_t_tables_group(void)
{
    DTestsDocTRandom random;
    int              same_log  = 0;
    int              same_text = 0;
    int              same_docs = 0;
    int              built     = 0;
    bool             named     = false;

    random.state = 0x7AB1E5ull;

    for (int round = 0; round < d_tests_doc_t_rounds; ++round)
    {
        djinterp::DDocumentTable cpp;
        struct dj_doc_table      c;
        const int                columns = random.between(0, 6);
        const int                rows    = random.between(0, 8);
        bool                     ok      = true;

        d_doc_table_init(&c);

        if ((random.next() % 3u) != 0u)
        {
            const std::string caption = random.text();
            const int         level   = random.between(0, 4);

            cpp.set_caption(caption, static_cast<std::size_t>(level));
            ok = ok && d_doc_table_set_caption(&c, caption.c_str(),
                                               static_cast<size_t>(level));
        }

        for (int i = random.between(0, 2); i > 0; --i)
        {
            const char* key   = d_tests_doc_t_keys[random.next() % 6u];
            const char* value = d_tests_doc_t_values[random.next() % 7u];

            cpp.set_attr(key, value);
            ok = ok && d_doc_table_set_attr(&c, key, value);
        }

        for (int k = 0; k < columns; ++k)
        {
            const std::string header = random.text();
            const int         align  = random.between(0, 3);
            const std::size_t width  = ((random.next() % 2u) == 0u)
                                           ? 0u
                                           : static_cast<std::size_t>(
                                                 random.between(1, 20));
            const char*       style  = ((random.next() % 3u) == 0u)
                                           ? NULL
                                           : (((random.next() % 2u) == 0u)
                                                  ? "num" : "");
            djinterp::DDocumentColumn column(
                header, static_cast<djinterp::DTextAlignment>(align), width,
                (style != NULL) ? style : "");

            ok = ok && d_doc_table_add_column(&c, header.c_str(), align, width,
                                              style);

            for (int i = random.between(0, 2); i > 0; --i)
            {
                const char* key   = d_tests_doc_t_keys[random.next() % 6u];
                const char* value = d_tests_doc_t_values[random.next() % 7u];

                column.extra.set(key, value);
                ok = ok && d_doc_attributes_set(
                    d_doc_table_column_extra(&c, static_cast<size_t>(k)),
                    key, value);
            }

            cpp.add_column(column);
        }

        for (int r = 0; r < rows; ++r)
        {
            std::vector<std::string> row;
            std::vector<const char*> cells;
            const int                count = ((random.next() % 4u) == 0u)
                                                 ? random.between(0, 8)
                                                 : columns;

            for (int k = 0; k < count; ++k)
            {
                row.push_back(random.text());
            }

            for (const std::string& cell : row)
            {
                cells.push_back(cell.c_str());
            }

            cpp.add_row(row);
            ok = ok && d_doc_table_add_row(&c, cells.data(), cells.size());
        }

        built += ok ? 1 : 0;

        {
            DTestsDocTLog          log;
            std::string            c_log;
            struct dj_doc_renderer recorder = d_tests_doc_t_recorder(&c_log);

            cpp.render(log);
            (void)d_doc_table_render(&c, &recorder);

            if (log.log == c_log)
            {
                ++same_log;
            }
            else if (!named)
            {
                (void)d_test_suite_note(g_templates_suite,
                                        "table %d: C++ [%.200s] C [%.200s]",
                                        round, log.log.c_str(),
                                        c_log.c_str());
                named = true;
            }
        }

        {
            struct dj_string text = { 0u, NULL, 0u };

            if ( (d_doc_table_to_string(&c, &text)) &&
                 (std::string((text.text != NULL) ? text.text : "",
                              text.size) == cpp.to_string()) )
            {
                ++same_text;
            }

            d_string_free_contents(&text);
        }

        same_docs += d_tests_doc_t_formats(random, cpp,
                                           d_doc_table_render_template, &c)
                         ? 1
                         : 0;
        D_TESTS_DOC_T_CHECK((d_doc_table_is_empty(&c) != 0) == cpp.empty());
        d_doc_table_free(&c);
    }

    D_TESTS_DOC_T_CHECK(built == d_tests_doc_t_rounds);
    D_TESTS_DOC_T_CHECK(same_log == d_tests_doc_t_rounds);
    D_TESTS_DOC_T_CHECK(same_text == d_tests_doc_t_rounds);
    D_TESTS_DOC_T_CHECK(same_docs == d_tests_doc_t_rounds);

    return;
}

/*
d_tests_doc_t_covers_group
  Tests the following:
  - random covers give one call log, hints and all, from both tiers
  - and one text from both plain renderers, which
    d_doc_title_page_to_string gives too
  - and one whole document from both tiers' dialects in every format
*/
static void
d_tests_doc_t_covers_group(void)
{
    DTestsDocTRandom random;
    int              same_log  = 0;
    int              same_text = 0;
    int              same_docs = 0;
    int              built     = 0;

    random.state = 0xC0FE5ull;

    for (int round = 0; round < d_tests_doc_t_rounds; ++round)
    {
        djinterp::DTitlePage     cpp;
        struct dj_doc_title_page c;
        bool                     ok = true;

        d_doc_title_page_init(&c);

        // each part set with even odds, some to the empty string
        if ((random.next() % 2u) == 0u)
        {
            const std::string t = random.text();

            cpp.set_title(t);
            ok = ok && d_doc_title_page_set_title(&c, t.c_str());
        }

        if ((random.next() % 2u) == 0u)
        {
            const std::string t = random.text();

            cpp.set_subtitle(t);
            ok = ok && d_doc_title_page_set_subtitle(&c, t.c_str());
        }

        if ((random.next() % 2u) == 0u)
        {
            const std::string t = random.text();

            cpp.set_author(t);
            ok = ok && d_doc_title_page_set_author(&c, t.c_str());
        }

        if ((random.next() % 2u) == 0u)
        {
            const std::string t = random.text();

            cpp.set_date(t);
            ok = ok && d_doc_title_page_set_date(&c, t.c_str());
        }

        if ((random.next() % 2u) == 0u)
        {
            const std::string t     = random.text();
            const std::string style = ((random.next() % 2u) == 0u)
                                          ? std::string("verdict.pass")
                                          : std::string();

            cpp.set_banner(t, style);
            ok = ok && d_doc_title_page_set_banner(&c, t.c_str(),
                                                   style.c_str());
        }

        for (int i = random.between(0, 4); i > 0; --i)
        {
            const std::string label = random.text();
            const std::string value = random.text();

            cpp.add_field(label, value);
            ok = ok && d_doc_title_page_add_field(&c, label.c_str(),
                                                  value.c_str());
        }

        if ((random.next() % 3u) == 0u)
        {
            const double gap = static_cast<double>(random.between(-10, 50));

            cpp.set_top_gap(gap);
            d_doc_title_page_set_top_gap(&c, gap);
        }

        if ((random.next() % 3u) == 0u)
        {
            cpp.set_page_break(false);
            d_doc_title_page_set_page_break(&c, 0);
        }

        built += ok ? 1 : 0;

        {
            DTestsDocTLog          log;
            std::string            c_log;
            struct dj_doc_renderer recorder = d_tests_doc_t_recorder(&c_log);

            cpp.render(log);
            (void)d_doc_title_page_render(&c, &recorder);
            same_log += (log.log == c_log) ? 1 : 0;
        }

        {
            struct dj_string text = { 0u, NULL, 0u };

            if ( (d_doc_title_page_to_string(&c, &text)) &&
                 (std::string((text.text != NULL) ? text.text : "",
                              text.size) == cpp.to_string()) )
            {
                ++same_text;
            }

            d_string_free_contents(&text);
        }

        same_docs += d_tests_doc_t_formats(random, cpp,
                                           d_doc_title_page_render_template,
                                           &c)
                         ? 1
                         : 0;
        d_doc_title_page_free(&c);
    }

    D_TESTS_DOC_T_CHECK(built == d_tests_doc_t_rounds);
    D_TESTS_DOC_T_CHECK(same_log == d_tests_doc_t_rounds);
    D_TESTS_DOC_T_CHECK(same_text == d_tests_doc_t_rounds);
    D_TESTS_DOC_T_CHECK(same_docs == d_tests_doc_t_rounds);

    return;
}

#endif  // C++11

/*
d_tests_doc_t_run
  Opens a test, then runs its group, or skips it below C++11.
*/
static void
d_tests_doc_t_run(
    dj_test_suite* _suite,
    const char*    _name,
    const char*    _description,
    void         (*_group)(void)
)
{
    (void)d_test_suite_test(_suite, _name);
    (void)d_test_suite_describe(_suite, _description);

    if (!_group)
    {
        (void)d_test_suite_skip(_suite,
                                "below C++11, the document module's floor");
    }
    else
    {
        _group();
    }

    return;
}

// D_TESTS_DOC_T_GROUP
//   macro: a group, or NULL below C++11.
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    #define D_TESTS_DOC_T_GROUP(group) (group)
#else
    #define D_TESTS_DOC_T_GROUP(group) NULL
#endif

/*
d_tests_document_parity_templates_block
  The block for the table and the cover, C's against C++'s.
*/
void
d_tests_document_parity_templates_block(
    dj_test_suite* _suite
)
{
    g_templates_suite = _suite;
    (void)d_test_suite_block(_suite, "document_table.h and title_page.h");

    d_tests_doc_t_run(_suite, "tables",
        "random tables give one call log, text and document in both tiers",
        D_TESTS_DOC_T_GROUP(d_tests_doc_t_tables_group));
    d_tests_doc_t_run(_suite, "covers",
        "random covers give one call log, text and document in both tiers",
        D_TESTS_DOC_T_GROUP(d_tests_doc_t_covers_group));

    g_templates_suite = NULL;

    return;
}
