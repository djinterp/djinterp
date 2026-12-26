/*******************************************************************************
* djinterp [utility]                             document_parity_tests_model.cpp
*
*   The document model in C (c/util/document) against the C++ it ports. Hint
* bags made at random from a fixed seed, with keys set more than once, keep
* one order and give one reading of every key, flag, alignment and size in
* both tiers. Random streams of calls - headings of every level, paragraphs,
* key-value lines, rules with and without widths, space, page breaks, lists
* nested and closed too often, tables ragged and well formed, cells outside
* rows - give one text from both plain renderers, and from a renderer of each
* tier that fills only write_line, which holds the C's defaults to the C++'s.
*   Below C++11, the document module's floor, the groups are skipped.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/util/document/document_parity_tests_model.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.10
*                                                            revised: 2026.12.25
*******************************************************************************/

#include "document_parity_tests.hpp"  // the suite's entry points, DTest's face
// std
#include <cstddef>  // std::size_t
#include <cstring>  // std::memset
#include <limits>   // std::numeric_limits
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../../inc/djinterp/c/util/document/document_renderer.h"  // the C model
#include "../../../../../inc/djinterp/c/util/document/markdown_document_renderer.h"  // the C Markdown renderer
#include "../../../../../inc/djinterp/cpp/util/document/templates/document_renderer.hpp"  // the C++ model
#include "../../../../../inc/djinterp/cpp/util/document/templates/markdown_document_renderer.hpp"  // the C++ Markdown renderer


// g_document_suite
//   the suite being built, for the checks; set by
// d_tests_document_parity_model_block.
static dj_test_suite* g_document_suite = NULL;

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// D_TESTS_DOC_P_CHECK
//   macro: one check, recorded against the test open in the suite.
#define D_TESTS_DOC_P_CHECK(expr)                                              \
    (void)d_test_suite_check(g_document_suite, ((expr) ? true : false), #expr,\
                             __FILE__, __LINE__)

// how many random bags and streams each group draws
static const int d_tests_doc_p_rounds = 400;

/*
DTestsDocRandom
  xorshift64: the bags' and streams' source, the same on every platform.
*/
struct DTestsDocRandom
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

    template<std::size_t N>
    const char* pick(
        const char* const (&_from)[N]
    )
    {
        return _from[next() % N];
    }

    // printable text, sometimes empty, sometimes with spaces at its ends
    std::string text()
    {
        static const char letters[] =
            "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789"
            " .,:;!?-_()[]'\"#%&*+/<=>@`\\|\n";
        const int   length = ((next() % 8u) == 0u) ? 0 : between(1, 30);
        std::string t;

        for (int i = 0; i < length; ++i)
        {
            t.push_back(letters[next() % (sizeof(letters) - 1u)]);
        }

        return t;
    }
};

// keys a bag draws from: the vocabulary's, and two of no one's
static const char* const d_tests_doc_p_keys[] =
{
    "style", "align", "font", "size", "bold", "italic", "color", "width",
    "wrap", "indent", "colspan", "x-own", ""
};

// values a bag draws from: flags, tokens, sizes and plain text
static const char* const d_tests_doc_p_values[] =
{
    "true", "True", "TRUE", "1", "yes", "Y", "on", "On", "oN", "off", "OFF",
    "o", "ok", "", "no", "false", "0", "t", "x", "left", "Center", "centre",
    "right", "justify", "J", "l", "12", "007", "12px", "x9", "70", "5", " 4",
    "18446744073709551615", "18446744073709551616", "99999999999999999999999",
    "#2E7D32"
};

// values a stream's hints draw from: as above, but no size so large that a
// rule or a column would need more memory than there is
static const char* const d_tests_doc_p_stream_values[] =
{
    "true", "1", "on", "off", "ok", "", "no", "left", "Center", "right",
    "justify", "J", "12", "007", "12px", "x9", "70", "5", " 4", "#2E7D32"
};

/*
DTestsDocBags
  The same hints, set in the same order, in a bag of each tier.
*/
struct DTestsDocBags
{
    djinterp::DDocAttributes cpp;
    struct dj_doc_attributes c;

    DTestsDocBags()
        : cpp(),
          c()
    {
        d_doc_attributes_init(&c);
    }

    ~DTestsDocBags()
    {
        d_doc_attributes_free(&c);
    }

    DTestsDocBags(const DTestsDocBags&)            = delete;
    DTestsDocBags& operator=(const DTestsDocBags&) = delete;

    bool set(
        const char* _key,
        const char* _value
    )
    {
        cpp.set(_key, _value);

        return (d_doc_attributes_set(&c, _key, _value) != 0);
    }

    void fill(
        DTestsDocRandom& _random,
        int              _count,
        bool             _any_size = true
    )
    {
        for (int i = 0; i < _count; ++i)
        {
            (void)set(_random.pick(d_tests_doc_p_keys),
                      _any_size ? _random.pick(d_tests_doc_p_values)
                                : _random.pick(d_tests_doc_p_stream_values));
        }
    }
};

/*
d_tests_doc_p_same_bag
  Whether the two bags hold the same hints in the same order.
*/
static bool
d_tests_doc_p_same_bag(
    const DTestsDocBags& _bags
)
{
    std::size_t i = 0;

    if (_bags.cpp.size() != d_doc_attributes_count(&_bags.c))
    {
        return false;
    }

    for (const auto& entry : _bags.cpp)
    {
        if ( (entry.first != _bags.c.items[i].key) ||
             (entry.second != _bags.c.items[i].value) )
        {
            return false;
        }

        ++i;
    }

    return true;
}

/*
d_tests_doc_p_bags_group
  Tests the following:
  - random bags, keys set again and again, keep one order and one value per
    key in both tiers
  - every key reads the same: present or absent, its value or the fallback,
    as a flag with either default, and the align hint with each fallback
  - "off" and "ok" are false, "on" and "oN" true, in both
*/
static void
d_tests_doc_p_bags_group(void)
{
    DTestsDocRandom random;
    int             same_bag  = 0;
    int             same_read = 0;

    random.state = 0xBA65EEDull;

    for (int round = 0; round < d_tests_doc_p_rounds; ++round)
    {
        DTestsDocBags bags;
        bool          read = true;

        bags.fill(random, random.between(0, 20));
        same_bag += d_tests_doc_p_same_bag(bags) ? 1 : 0;

        for (const char* key : d_tests_doc_p_keys)
        {
            const std::string* p = bags.cpp.find(key);
            const char*        q = d_doc_attributes_find(&bags.c, key);

            read = read                                             &&
                   ((p == NULL) == (q == NULL))                     &&
                   ((p == NULL) || (*p == q))                       &&
                   (djinterp::attr_has(bags.cpp, key) ==
                    (d_doc_attributes_has(&bags.c, key) != 0))      &&
                   (djinterp::attr_or(bags.cpp, key, "fb") ==
                    d_doc_attributes_value_or(&bags.c, key, "fb"))  &&
                   (djinterp::attr_flag(bags.cpp, key, true) ==
                    (d_doc_attributes_flag(&bags.c, key, 1) != 0))  &&
                   (djinterp::attr_flag(bags.cpp, key, false) ==
                    (d_doc_attributes_flag(&bags.c, key, 0) != 0));
        }

        for (int fallback = 0; fallback < 4; ++fallback)
        {
            read = read &&
                   (static_cast<int>(djinterp::attr_align(
                        bags.cpp,
                        static_cast<djinterp::DTextAlignment>(fallback))) ==
                    d_doc_attributes_align(&bags.c, fallback));
        }

        same_read += read ? 1 : 0;
    }

    D_TESTS_DOC_P_CHECK(same_bag == d_tests_doc_p_rounds);
    D_TESTS_DOC_P_CHECK(same_read == d_tests_doc_p_rounds);

    {
        DTestsDocBags flags;

        (void)flags.set("a", "off");
        (void)flags.set("b", "ok");
        (void)flags.set("c", "on");
        (void)flags.set("d", "oN");
        D_TESTS_DOC_P_CHECK(!djinterp::attr_flag(flags.cpp, "a", true));
        D_TESTS_DOC_P_CHECK(d_doc_attributes_flag(&flags.c, "a", 1) == 0);
        D_TESTS_DOC_P_CHECK(!djinterp::attr_flag(flags.cpp, "b", true));
        D_TESTS_DOC_P_CHECK(d_doc_attributes_flag(&flags.c, "b", 1) == 0);
        D_TESTS_DOC_P_CHECK(djinterp::attr_flag(flags.cpp, "c", false));
        D_TESTS_DOC_P_CHECK(d_doc_attributes_flag(&flags.c, "c", 0) == 1);
        D_TESTS_DOC_P_CHECK(djinterp::attr_flag(flags.cpp, "d", false));
        D_TESTS_DOC_P_CHECK(d_doc_attributes_flag(&flags.c, "d", 0) == 1);
    }

    for (int a = -1; a < 5; ++a)
    {
        const char* c_token = d_doc_align_to_string(a);
        const bool  known   = (a >= 0) && (a < 4);

        if (known)
        {
            D_TESTS_DOC_P_CHECK(std::string(c_token) ==
                                djinterp::align_to_string(
                                    static_cast<djinterp::DTextAlignment>(a)));
            D_TESTS_DOC_P_CHECK(d_doc_align_from_string(c_token, 0) == a);
        }
        else
        {
            D_TESTS_DOC_P_CHECK(std::string(c_token) == "left");
        }
    }

    D_TESTS_DOC_P_CHECK(d_doc_parse_size("12px") == 12u);
    D_TESTS_DOC_P_CHECK(d_doc_parse_size("007") == 7u);
    D_TESTS_DOC_P_CHECK(d_doc_parse_size("x9") == 0u);
    D_TESTS_DOC_P_CHECK(d_doc_parse_size(NULL) == 0u);
    D_TESTS_DOC_P_CHECK(d_doc_parse_size("99999999999999999999999") ==
                        std::numeric_limits<std::size_t>::max());

    return;
}

/*
DTestsDocLines
  A C++ renderer that fills only write_line: each line, in angle brackets,
with how many hints came with it.
*/
class DTestsDocLines
    : public djinterp::DDocumentRenderer
{
public:
    std::string out;

protected:
    void write_line(
        const std::string&              _text,
        const djinterp::DDocAttributes& _attrs
    ) override
    {
        out += "<" + _text + "> " + std::to_string(_attrs.size()) + "\n";
    }
};

/*
d_tests_doc_p_c_lines
  The C renderer that fills only write_line, as DTestsDocLines.
*/
static int32_t
d_tests_doc_p_c_lines(
    void*                           _context,
    const char*                     _text,
    size_t                          _length,
    const struct dj_doc_attributes* _attrs
)
{
    std::string* out = static_cast<std::string*>(_context);

    *out += "<" + std::string(_text, _length) + "> " +
            std::to_string(d_doc_attributes_count(_attrs)) + "\n";

    return 1;
}

/*
d_tests_doc_p_stream
  Makes one random stream of calls of both tiers' renderers: whether every C
call said it worked.
*/
static bool
d_tests_doc_p_stream(
    DTestsDocRandom&               _random,
    djinterp::DDocumentRenderer&   _cpp,
    const struct dj_doc_renderer*  _c
)
{
    static const char* const widths[] =
    {
        NULL, "0", "5", "70", "abc", "12x", "3"
    };
    static const char* const aligns[] =
    {
        NULL, "left", "center", "right", "justify", "c", "r", "bogus", ""
    };
    const int calls = _random.between(1, 60);
    bool      ok    = true;

    for (int i = 0; i < calls; ++i)
    {
        DTestsDocBags     bags;
        const std::string text = _random.text();
        const std::string more = _random.text();
        const int         kind = _random.between(0, 17);

        // some calls carry hints the renderers should read or ignore
        if ((_random.next() % 3u) == 0u)
        {
            bags.fill(_random, _random.between(1, 3), false);
        }

        if ((kind == 5) || (kind == 12))
        {
            const char* width = _random.pick(widths);

            if (width != NULL)
            {
                (void)bags.set("width", width);
            }
        }

        if (kind == 12)
        {
            const char* align = _random.pick(aligns);

            if (align != NULL)
            {
                (void)bags.set("align", align);
            }
        }

        switch (kind)
        {
            case 0:
            {
                const std::size_t level =
                    static_cast<std::size_t>(_random.between(0, 4));

                _cpp.heading(level, text, bags.cpp);
                ok = ok && d_doc_render_heading(_c, level, text.data(),
                                                text.size(), &bags.c);
                break;
            }

            case 1:
            case 2:
                _cpp.paragraph(text, bags.cpp);
                ok = ok && d_doc_render_paragraph(_c, text.data(), text.size(),
                                                  &bags.c);
                break;

            case 3:
                _cpp.key_value(text, more, bags.cpp);
                ok = ok && d_doc_render_key_value(_c, text.data(), text.size(),
                                                  more.data(), more.size(),
                                                  &bags.c);
                break;

            case 4:
                _cpp.page_break();
                ok = ok && d_doc_render_page_break(_c);
                break;

            case 5:
                _cpp.rule(bags.cpp);
                ok = ok && d_doc_render_rule(_c, &bags.c);
                break;

            case 6:
                _cpp.vertical_space(4.5, bags.cpp);
                ok = ok && d_doc_render_vertical_space(_c, 4.5, &bags.c);
                break;

            case 7:
            {
                const bool ordered = ((_random.next() % 2u) == 0u);

                _cpp.begin_list(ordered, bags.cpp);
                ok = ok && d_doc_render_begin_list(_c, ordered ? 1 : 0,
                                                   &bags.c);
                break;
            }

            case 8:
            case 9:
                _cpp.list_item(text, bags.cpp);
                ok = ok && d_doc_render_list_item(_c, text.data(), text.size(),
                                                  &bags.c);
                break;

            case 10:
                _cpp.end_list();
                ok = ok && d_doc_render_end_list(_c);
                break;

            case 11:
                _cpp.begin_table(bags.cpp);
                ok = ok && d_doc_render_begin_table(_c, &bags.c);
                break;

            case 12:
                _cpp.table_column(text, bags.cpp);
                ok = ok && d_doc_render_table_column(_c, text.data(),
                                                     text.size(), &bags.c);
                break;

            case 13:
                _cpp.begin_row(bags.cpp);
                ok = ok && d_doc_render_begin_row(_c, &bags.c);
                break;

            case 14:
            {
                // a row's worth of cells at once, most of the time
                const int cells = _random.between(0, 6);

                for (int c = 0; c < cells; ++c)
                {
                    const std::string cell = _random.text();

                    _cpp.cell(cell, bags.cpp);
                    ok = ok && d_doc_render_cell(_c, cell.data(), cell.size(),
                                                 &bags.c);
                }

                break;
            }

            case 15:
                _cpp.end_row();
                ok = ok && d_doc_render_end_row(_c);
                break;

            case 16:
                _cpp.end_table();
                ok = ok && d_doc_render_end_table(_c);
                break;

            default:
                _cpp.begin_document(bags.cpp);
                _cpp.end_document();
                ok = ok && d_doc_render_begin_document(_c, &bags.c) &&
                     d_doc_render_end_document(_c);
                break;
        }
    }

    return ok;
}

/*
d_tests_doc_p_plain_group
  Tests the following:
  - random streams of calls give one text from both plain renderers, and
    no C call fails
  - a table laid out in full is the same in both, padded to each alignment
  - the C text goes through a stream whole
*/
static void
d_tests_doc_p_plain_group(void)
{
    DTestsDocRandom random;
    int             same   = 0;
    int             failed = 0;
    int             tables = 0;
    bool            named  = false;

    random.state = 0x9A11E7ull;

    for (int round = 0; round < d_tests_doc_p_rounds; ++round)
    {
        djinterp::DPlainDocumentRenderer cpp;
        struct dj_doc_plain_renderer     plain;
        struct dj_doc_renderer           c;
        size_t                           length = 0u;
        const char*                      text   = NULL;

        (void)d_doc_plain_renderer_init(&plain, &c);
        failed += d_tests_doc_p_stream(random, cpp, &c) ? 0 : 1;
        failed += d_doc_plain_renderer_failed(&plain);
        text    = d_doc_plain_renderer_text(&plain, &length);
        tables += (cpp.str().find("-+-") != std::string::npos) ? 1 : 0;

        if (std::string(text, length) == cpp.str())
        {
            ++same;
        }
        else if (!named)
        {
            (void)d_test_suite_note(g_document_suite,
                                    "round %d: C++ [%.120s] C [%.120s]",
                                    round, cpp.str().c_str(), text);
            named = true;
        }

        d_doc_plain_renderer_free(&plain);
    }

    D_TESTS_DOC_P_CHECK(same == d_tests_doc_p_rounds);
    D_TESTS_DOC_P_CHECK(failed == 0);
    D_TESTS_DOC_P_CHECK(tables > d_tests_doc_p_rounds / 10);

    return;
}

/*
d_tests_doc_p_defaults_group
  Tests the following:
  - a renderer of each tier that fills only write_line gives one text for
    random streams: headings, paragraphs and items as lines, a key and value
    as "key: value", and the rest dropped
  - a table whose size stops short of a slot reads it as empty, and takes
    the default
  - a table without write_line, a null one, and NULL text with a length are
    refused
*/
static void
d_tests_doc_p_defaults_group(void)
{
    DTestsDocRandom        random;
    int                    same = 0;
    struct dj_doc_renderer c;
    std::string            c_out;

    random.state = 0xDEFA017ull;

    for (int round = 0; round < d_tests_doc_p_rounds; ++round)
    {
        DTestsDocLines cpp;

        c_out.clear();
        std::memset(&c, 0, sizeof(c));
        c.size       = sizeof(c);
        c.context    = &c_out;
        c.write_line = d_tests_doc_p_c_lines;

        (void)d_tests_doc_p_stream(random, cpp, &c);
        same += (c_out == cpp.out) ? 1 : 0;
    }

    D_TESTS_DOC_P_CHECK(same == d_tests_doc_p_rounds);

    // a table cut short before the heading slot: the heading is a line
    {
        struct dj_doc_plain_renderer plain;
        struct dj_doc_renderer       full;
        struct dj_doc_renderer       cut;
        size_t                       length = 0u;

        (void)d_doc_plain_renderer_init(&plain, &full);
        cut      = full;
        cut.size = offsetof(struct dj_doc_renderer, heading);
        D_TESTS_DOC_P_CHECK(d_doc_renderer_is_valid(&cut) == 1);
        D_TESTS_DOC_P_CHECK(d_doc_render_heading(&cut, 1u, "Title", 5u,
                                                 NULL) == 1);
        D_TESTS_DOC_P_CHECK(std::string(d_doc_plain_renderer_text(&plain,
                                                                  &length)) ==
                            "Title\n");
        cut.size = offsetof(struct dj_doc_renderer, write_line);
        D_TESTS_DOC_P_CHECK(d_doc_renderer_is_valid(&cut) == 0);
        D_TESTS_DOC_P_CHECK(d_doc_render_paragraph(&cut, "x", 1u, NULL) == 0);
        D_TESTS_DOC_P_CHECK(d_doc_render_paragraph(&full, NULL, 3u, NULL) ==
                            0);
        D_TESTS_DOC_P_CHECK(d_doc_render_paragraph(&full, NULL, 0u, NULL) ==
                            1);
        D_TESTS_DOC_P_CHECK(d_doc_render_rule(NULL, NULL) == 0);
        d_doc_plain_renderer_free(&plain);
    }

    return;
}

/*
d_tests_doc_p_markdown_group
  Tests the following:
  - random streams of calls, with text holding every character Markdown
    escapes and hints asking for bold and italic, give one text from both
    Markdown renderers, and no C call fails
  - their tables carry a delimiter row
*/
static void
d_tests_doc_p_markdown_group(void)
{
    DTestsDocRandom random;
    int             same   = 0;
    int             failed = 0;
    int             tables = 0;
    bool            named  = false;

    random.state = 0x3A2CD0ull;

    for (int round = 0; round < d_tests_doc_p_rounds; ++round)
    {
        djinterp::DMarkdownDocumentRenderer cpp;
        struct dj_doc_markdown_renderer     md;
        struct dj_doc_renderer              c;
        size_t                              length = 0u;
        const char*                         text   = NULL;

        (void)d_doc_markdown_renderer_init(&md, &c);
        failed += d_tests_doc_p_stream(random, cpp, &c) ? 0 : 1;
        failed += d_doc_markdown_renderer_failed(&md);
        text    = d_doc_markdown_renderer_text(&md, &length);
        tables += (cpp.str().find(":---") != std::string::npos) ? 1 : 0;

        if (std::string(text, length) == cpp.str())
        {
            ++same;
        }
        else if (!named)
        {
            (void)d_test_suite_note(g_document_suite,
                                    "round %d: C++ [%.160s] C [%.160s]",
                                    round, cpp.str().c_str(), text);
            named = true;
        }

        d_doc_markdown_renderer_free(&md);
    }

    D_TESTS_DOC_P_CHECK(same == d_tests_doc_p_rounds);
    D_TESTS_DOC_P_CHECK(failed == 0);
    D_TESTS_DOC_P_CHECK(tables > d_tests_doc_p_rounds / 10);

    return;
}

// d_tests_doc_p_reading
//   struct: a text, where it is written, and the Markdown it should be, by
// which it reads as itself.
struct d_tests_doc_p_reading
{
    char        place;     // 'p' paragraph, 'b' one in bold, 'h' heading,
                           // 'i' item, 'v' value, 'c' cell
    const char* text;
    const char* markdown;
};

/*
d_tests_doc_p_write_one
  The Markdown of one text, by either renderer's calls.
*/
static std::string
d_tests_doc_p_write_one(
    const d_tests_doc_p_reading& _reading,
    bool                         _c
)
{
    const std::string text = _reading.text;
    DTestsDocBags     none;
    DTestsDocBags     bold;

    (void)bold.set("bold", "true");

    if (!_c)
    {
        djinterp::DMarkdownDocumentRenderer cpp;

        switch (_reading.place)
        {
            case 'p': cpp.paragraph(text, none.cpp);         break;
            case 'b': cpp.paragraph(text, bold.cpp);         break;
            case 'h': cpp.heading(1u, text, none.cpp);       break;
            case 'i': cpp.list_item(text, none.cpp);         break;
            case 'v': cpp.key_value("k", text, none.cpp);    break;
            default:
                cpp.table_column(text, none.cpp);
                cpp.end_table();
                break;
        }

        return cpp.str();
    }

    struct dj_doc_markdown_renderer md;
    struct dj_doc_renderer          c;
    std::size_t                     length = 0u;

    (void)d_doc_markdown_renderer_init(&md, &c);

    switch (_reading.place)
    {
        case 'p':
            (void)d_doc_render_paragraph(&c, text.data(), text.size(), NULL);
            break;
        case 'b':
            (void)d_doc_render_paragraph(&c, text.data(), text.size(),
                                         &bold.c);
            break;
        case 'h':
            (void)d_doc_render_heading(&c, 1u, text.data(), text.size(), NULL);
            break;
        case 'i':
            (void)d_doc_render_list_item(&c, text.data(), text.size(), NULL);
            break;
        case 'v':
            (void)d_doc_render_key_value(&c, "k", 1u, text.data(), text.size(),
                                         NULL);
            break;
        default:
            (void)d_doc_render_table_column(&c, text.data(), text.size(),
                                            NULL);
            (void)d_doc_render_end_table(&c);
            break;
    }

    const char* const written = d_doc_markdown_renderer_text(&md, &length);
    const std::string result(written, length);

    d_doc_markdown_renderer_free(&md);

    return result;
}

/*
d_tests_doc_p_reads_group
  Tests the following:
  - a text that would open a block at the start of a paragraph's, an item's or
    a value's line, or close a heading at its end, is escaped there, and only
    there
  - what is read anywhere is escaped anywhere: marks, '~', an ampersand that
    begins a character reference, and no other
  - a web address with a character to escape is written in angle brackets, and
    another as it stands
  - emphasis is put about each paragraph of a text, without the blanks at its
    ends
*/
static void
d_tests_doc_p_reads_group(void)
{
    static const d_tests_doc_p_reading readings[] =
    {
        { 'p', "# no title",       "\\# no title\n\n" },
        { 'p', "#tag, C#",         "#tag, C#\n\n" },
        { 'p', "- a\n+ b\n-c",     "\\- a\n\\+ b\n-c\n\n" },
        { 'p', "1. a\n12) b\n1.5", "1\\. a\n12\\) b\n1.5\n\n" },
        { 'p', "> a > b",          "\\> a > b\n\n" },
        { 'p', "---\n--\n===",     "\\---\n\\--\n\\===\n\n" },
        { 'p', "a | b\n-|:-",      "a | b\n\\-|:-\n\n" },
        { 'p', "--\n=\n- -",       "--\n\\=\n\\- -\n\n" },
        { 'p', "    x\r\n    y",   "x\ny\n\n" },
        { 'p', "~~a~~ b_c <d>",    "\\~\\~a\\~\\~ b\\_c \\<d>\n\n" },
        { 'p', "&lt; AT&T &#65;",  "\\&lt; AT&T \\&#65;\n\n" },
        { 'p', "at http://a.b/c.", "at http://a.b/c.\n\n" },
        { 'p', "(http://a.b/c_d(e)).",
               "(<http://a.b/c_d(e)>).\n\n" },
        { 'p', "www.a.b/c_d",      "www\\.a.b/c\\_d\n\n" },
        { 'b', " a \n \n b\nc ",   "**a**\n\n**b\nc**\n\n" },
        { 'b', "- a",              "**- a**\n\n" },
        { 'b', "  ",               "\n\n" },
        { 'h', "- C #",            "# - C \\#\n\n" },
        { 'h', "C#\n##",           "# C#<br>##\n\n" },
        { 'i', "- a\n\nb",         "- \\- a\n\n  b\n" },
        { 'v', "- a\n- b",         "**k:** - a\n\\- b\n\n" },
        { 'c', "a|b\n# c",         "| a\\|b<br># c |\n| :--- |\n\n" },
        { 'c', "http://a.b/c|d",   "| <http://a.b/c\\|d> |\n| :--- |\n\n" }
    };

    for (const d_tests_doc_p_reading& reading : readings)
    {
        const std::string cpp = d_tests_doc_p_write_one(reading, false);
        const std::string c   = d_tests_doc_p_write_one(reading, true);

        D_TESTS_DOC_P_CHECK(cpp == reading.markdown);
        D_TESTS_DOC_P_CHECK(c == cpp);

        if ( (cpp != reading.markdown) ||
             (c != cpp) )
        {
            (void)d_test_suite_note(g_document_suite,
                                    "[%s] as '%c': C++ [%s] C [%s]",
                                    reading.text, reading.place,
                                    cpp.c_str(), c.c_str());
        }
    }

    return;
}

/*
d_tests_doc_p_lists_group
  Tests the following:
  - a list under a number stands inside its item, two past the digits, and
    one under a bullet two past the margin
  - a second list of a kind, straight after the first, is a list of its own;
    one of the other kind, or after a paragraph, needs nothing for it
*/
static void
d_tests_doc_p_lists_group(void)
{
    struct dj_doc_markdown_renderer     md;
    struct dj_doc_renderer              c;
    djinterp::DMarkdownDocumentRenderer cpp;
    const djinterp::DDocAttributes      none;
    std::size_t                         length = 0u;

    // o: ordered list, u: unordered, i: item, e: end, p: paragraph
    static const char calls[] = "oiiiiiiiiii" "ui" "ui" "eee"
                                "oie" "uie" "uie" "p" "uie";

    static const char expected[] =
        "1. x\n2. x\n3. x\n4. x\n5. x\n6. x\n7. x\n8. x\n9. x\n10. x\n"
        "    - x\n      - x\n\n"
        "<!-- -->\n\n1. x\n\n"
        "- x\n\n"
        "<!-- -->\n\n- x\n\n"
        "x\n\n"
        "- x\n\n";

    (void)d_doc_markdown_renderer_init(&md, &c);

    for (const char* call = calls; *call != '\0'; ++call)
    {
        switch (*call)
        {
            case 'o':
            case 'u':
                cpp.begin_list((*call == 'o'), none);
                (void)d_doc_render_begin_list(&c, (*call == 'o') ? 1 : 0,
                                              NULL);
                break;
            case 'i':
                cpp.list_item("x", none);
                (void)d_doc_render_list_item(&c, "x", 1u, NULL);
                break;
            case 'e':
                cpp.end_list();
                (void)d_doc_render_end_list(&c);
                break;
            default:
                cpp.paragraph("x", none);
                (void)d_doc_render_paragraph(&c, "x", 1u, NULL);
                break;
        }
    }

    const char* const text = d_doc_markdown_renderer_text(&md, &length);

    D_TESTS_DOC_P_CHECK(cpp.str() == expected);
    D_TESTS_DOC_P_CHECK(std::string(text, length) == expected);
    d_doc_markdown_renderer_free(&md);

    return;
}

#endif  // C++11

/*
d_tests_doc_p_run
  Opens a test, then runs its group, or skips it below C++11.
*/
static void
d_tests_doc_p_run(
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

// D_TESTS_DOC_P_GROUP
//   macro: a group, or NULL below C++11.
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    #define D_TESTS_DOC_P_GROUP(group) (group)
#else
    #define D_TESTS_DOC_P_GROUP(group) NULL
#endif

/*
d_tests_document_parity_model_block
  The block for the hint bag and the renderers, C's against C++'s.
*/
void
d_tests_document_parity_model_block(
    dj_test_suite* _suite
)
{
    g_document_suite = _suite;
    (void)d_test_suite_block(_suite,
                             "document_attributes.h and document_renderer.h");

    d_tests_doc_p_run(_suite, "bags",
        "random hint bags keep one order and read alike in both tiers",
        D_TESTS_DOC_P_GROUP(d_tests_doc_p_bags_group));
    d_tests_doc_p_run(_suite, "plain",
        "random streams of calls give one text from both plain renderers",
        D_TESTS_DOC_P_GROUP(d_tests_doc_p_plain_group));
    d_tests_doc_p_run(_suite, "markdown",
        "random streams of calls give one text from both Markdown renderers",
        D_TESTS_DOC_P_GROUP(d_tests_doc_p_markdown_group));
    d_tests_doc_p_run(_suite, "markdown_reads",
        "a text is written as the Markdown that reads as it, by both",
        D_TESTS_DOC_P_GROUP(d_tests_doc_p_reads_group));
    d_tests_doc_p_run(_suite, "markdown_lists",
        "lists nest in numbered items, and two in a row stay two",
        D_TESTS_DOC_P_GROUP(d_tests_doc_p_lists_group));
    d_tests_doc_p_run(_suite, "defaults",
        "a renderer that fills only write_line gives one text in both tiers",
        D_TESTS_DOC_P_GROUP(d_tests_doc_p_defaults_group));

    g_document_suite = NULL;

    return;
}
