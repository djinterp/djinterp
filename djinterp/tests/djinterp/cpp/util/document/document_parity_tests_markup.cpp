/*******************************************************************************
* djinterp [utility]                            document_parity_tests_markup.cpp
*
*   The XML and HTML renderer in C, markup_document_renderer.h, against the
* C++ it ports, DMarkupDocumentRenderer. Streams of calls made at random from
* a fixed seed - documents framed or not, with and without a title; headings
* at every level; pairs; rules; space of many sizes; page breaks; lists that
* nest; tables with and without columns, ragged, their head left open - with
* text holding every character the escapes touch and hints from the whole
* vocabulary, the renderer's own keys and keys of no one's, give one text
* from both tiers. Each stream runs under XML's profile and escape, HTML's,
* XML's profile with no escape, and profiles drawn at random: each element
* XML's, HTML's or none, each flag either way, and extra keys, one of them a
* key the vocabulary spells already.
*   Below C++11, the document module's floor, the groups are skipped.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/util/document/document_parity_tests_markup.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.10
*                                                            revised: 2026.12.29
*******************************************************************************/

#include "document_parity_tests.hpp"  // the suite's entry points, DTest's face
// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../../inc/djinterp/c/util/document/document_attributes.h"  // the C bag
#include "../../../../../inc/djinterp/c/util/document/markup_document_renderer.h"  // the C markup
#include "../../../../../inc/djinterp/cpp/util/document/templates/markup_document_renderer.hpp"  // the C++ markup


// g_markup_suite
//   the suite being built, for the checks; set by
// d_tests_document_parity_markup_block.
static dj_test_suite* g_markup_suite = NULL;

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// D_TESTS_DOC_M_CHECK
//   macro: one check, recorded against the test open in the suite.
#define D_TESTS_DOC_M_CHECK(expr)                                              \
    (void)d_test_suite_check(g_markup_suite, ((expr) ? true : false), #expr,  \
                             __FILE__, __LINE__)

// how many streams each group draws
static const int d_tests_doc_m_rounds = 300;

/*
DTestsDocMRandom
  xorshift64: the streams' source, the same on every platform.
*/
struct DTestsDocMRandom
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

    bool chance(
        unsigned _in
    )
    {
        return ((next() % _in) == 0u);
    }

    template<std::size_t N>
    const char* pick(
        const char* const (&_from)[N]
    )
    {
        return _from[next() % N];
    }

    // text with every character an escape touches, sometimes empty; one in four
    // holds what XML has no character for and bytes that are not UTF-8
    std::string text()
    {
        static const char letters[] =
            "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789"
            " .,:;!?-_()[]'\"#%&*+/<=>@`\\|\n";
        static const char bytes[]   =
            "a&<\t\r\n\x01\x1F\x7F\x80\x8F\x90\x9F\xA0\xBD\xBE\xBF\xC0\xC2\xC3"
            "\xE0\xE2\xED\xEF\xEF\xF0\xF4\xF5\xFF\xBF\xBF\xBE\x9F\x98\x82";
        const bool  odd    = chance(4u);
        const int   length = chance(8u) ? 0 : between(1, 24);
        std::string t;

        for (int i = 0; i < length; ++i)
        {
            t.push_back(odd ? bytes[next() % (sizeof(bytes) - 1u)]
                            : letters[next() % (sizeof(letters) - 1u)]);
        }

        return t;
    }
};

// keys a hint draws from: the vocabulary, the renderer's own, and others
static const char* const d_tests_doc_m_keys[] =
{
    "style", "align", "font", "size", "bold", "italic", "color", "background",
    "width", "wrap", "indent", "locator", "colspan", "rowspan", "level",
    "ordered", "amount", "title", "markup_height", "x-own", "aria_role", ""
};

// values a hint draws from: flags, tokens, sizes, colours and markup
static const char* const d_tests_doc_m_values[] =
{
    "true", "1", "on", "off", "", "no", "left", "center", "right", "12",
    "8.5", "#2E7D32", "a&b", "<x>", "\"q\"", "it's", "page-break", "vspace",
    "Times", "2", "a\tb\r\nc", "\x01\xE9", "\xEF\xBF\xBF"
};

// amounts of space, for the C++'s stream format and C's %g
static const double d_tests_doc_m_amounts[] =
{
    0.0, 4.5, 12.0, 0.1, 1e-5, 123456789.0, -3.0, 2.0 / 3.0, 1e21
};

// extra keys a random profile may list
static const char* const d_tests_doc_m_extras[] =
{
    "x-own", "aria_role", "style"
};

/*
DTestsDocMBags
  The same hints, in the same order, in a bag of each tier.
*/
struct DTestsDocMBags
{
    djinterp::DDocAttributes cpp;
    struct dj_doc_attributes c;

    DTestsDocMBags()
        : cpp(),
          c()
    {
        d_doc_attributes_init(&c);
    }

    ~DTestsDocMBags()
    {
        d_doc_attributes_free(&c);
    }

    DTestsDocMBags(const DTestsDocMBags&)            = delete;
    DTestsDocMBags& operator=(const DTestsDocMBags&) = delete;

    void fill(
        DTestsDocMRandom& _random
    )
    {
        const int count = _random.chance(3u) ? _random.between(1, 4) : 0;

        for (int i = 0; i < count; ++i)
        {
            const char* key   = _random.pick(d_tests_doc_m_keys);
            const char* value = _random.pick(d_tests_doc_m_values);

            cpp.set(key, value);
            (void)d_doc_attributes_set(&c, key, value);
        }
    }
};

/*
DTestsDocMProfile
  One profile in both tiers' forms, from the same draws.
*/
struct DTestsDocMProfile
{
    djinterp::DMarkupProfile     cpp;
    struct dj_doc_markup_profile c;
    std::vector<const char*>     extras;
};

/*
d_tests_doc_m_element
  One element of a random profile: XML's, HTML's or none, in both forms.
*/
static void
d_tests_doc_m_element(
    DTestsDocMRandom& _random,
    std::string&      _cpp,
    const char*&      _c,
    const char*       _xml,
    const char*       _html
)
{
    const int which = _random.between(0, 3);
    const char* name = (which == 0) ? _xml : ( (which == 1) ? _html : "" );

    // a NULL element in C reads as none, as the C++'s empty name does
    _cpp = name;
    _c   = ((name[0] == '\0') && _random.chance(2u)) ? NULL : name;

    return;
}

/*
d_tests_doc_m_random_profile
  A profile drawn at random, in both forms.
*/
static void
d_tests_doc_m_random_profile(
    DTestsDocMRandom&  _random,
    DTestsDocMProfile& _profile
)
{
    djinterp::DMarkupProfile&     p = _profile.cpp;
    struct dj_doc_markup_profile& q = _profile.c;

    q = d_doc_markup_profile_xml();
    d_tests_doc_m_element(_random, p.root_element, q.root_element,
                          "document", "");
    d_tests_doc_m_element(_random, p.heading_element, q.heading_element,
                          "heading", "");
    d_tests_doc_m_element(_random, p.paragraph_element, q.paragraph_element,
                          "paragraph", "p");
    d_tests_doc_m_element(_random, p.kv_element, q.kv_element, "entry", "p");
    d_tests_doc_m_element(_random, p.kv_key_element, q.kv_key_element, "key",
                          "strong");
    d_tests_doc_m_element(_random, p.kv_value_element, q.kv_value_element,
                          "value", "span");
    d_tests_doc_m_element(_random, p.rule_element, q.rule_element, "rule",
                          "hr");
    d_tests_doc_m_element(_random, p.space_element, q.space_element, "space",
                          "div");
    d_tests_doc_m_element(_random, p.page_break_element, q.page_break_element,
                          "page-break", "div");
    d_tests_doc_m_element(_random, p.list_ordered_element,
                          q.list_ordered_element, "list", "ol");
    d_tests_doc_m_element(_random, p.list_unordered_element,
                          q.list_unordered_element, "list", "ul");
    d_tests_doc_m_element(_random, p.list_item_element, q.list_item_element,
                          "item", "li");
    d_tests_doc_m_element(_random, p.table_element, q.table_element, "table",
                          "table");
    d_tests_doc_m_element(_random, p.table_head_element, q.table_head_element,
                          "columns", "thead");
    d_tests_doc_m_element(_random, p.table_body_element, q.table_body_element,
                          "rows", "tbody");
    d_tests_doc_m_element(_random, p.row_element, q.row_element, "row", "tr");
    d_tests_doc_m_element(_random, p.header_cell_element,
                          q.header_cell_element, "column", "th");
    d_tests_doc_m_element(_random, p.cell_element, q.cell_element, "cell",
                          "td");

    p.emit_xml_declaration = _random.chance(2u);
    p.emit_html_shell      = _random.chance(2u);
    p.use_css_style        = _random.chance(2u);
    p.self_close_void      = _random.chance(2u);
    p.pretty               = !_random.chance(4u);
    q.emit_xml_declaration = p.emit_xml_declaration ? 1 : 0;
    q.emit_html_shell      = p.emit_html_shell ? 1 : 0;
    q.use_css_style        = p.use_css_style ? 1 : 0;
    q.self_close_void      = p.self_close_void ? 1 : 0;
    q.pretty               = p.pretty ? 1 : 0;

    _profile.extras.clear();

    for (const char* key : d_tests_doc_m_extras)
    {
        if (_random.chance(2u))
        {
            p.extra_attribute_keys.push_back(key);
            _profile.extras.push_back(key);
        }
    }

    q.extra_attribute_keys  = _profile.extras.empty()
                                  ? NULL
                                  : _profile.extras.data();
    q.extra_attribute_count = _profile.extras.size();

    return;
}

/*
d_tests_doc_m_call
  One random call of both tiers' renderers: whether the C call worked.
*/
static bool
d_tests_doc_m_call(
    DTestsDocMRandom&             _random,
    djinterp::DDocumentRenderer&  _cpp,
    const struct dj_doc_renderer* _c
)
{
    DTestsDocMBags    bags;
    const std::string text = _random.text();
    const std::string more = _random.text();
    const int         kind = _random.between(0, 18);

    bags.fill(_random);

    switch (kind)
    {
        case 0:
        {
            const std::size_t level =
                static_cast<std::size_t>(_random.between(0, 8));

            _cpp.heading(level, text, bags.cpp);

            return d_doc_render_heading(_c, level, text.data(), text.size(),
                                        &bags.c) != 0;
        }

        case 1:
        case 2:
            _cpp.paragraph(text, bags.cpp);

            return d_doc_render_paragraph(_c, text.data(), text.size(),
                                          &bags.c) != 0;

        case 3:
            _cpp.key_value(text, more, bags.cpp);

            return d_doc_render_key_value(_c, text.data(), text.size(),
                                          more.data(), more.size(),
                                          &bags.c) != 0;

        case 4:
            _cpp.page_break();

            return d_doc_render_page_break(_c) != 0;

        case 5:
            _cpp.rule(bags.cpp);

            return d_doc_render_rule(_c, &bags.c) != 0;

        case 6:
        {
            const double amount =
                d_tests_doc_m_amounts[_random.next() %
                                      (sizeof(d_tests_doc_m_amounts) /
                                       sizeof(d_tests_doc_m_amounts[0]))];

            _cpp.vertical_space(amount, bags.cpp);

            return d_doc_render_vertical_space(_c, amount, &bags.c) != 0;
        }

        case 7:
        {
            const bool ordered = _random.chance(2u);

            _cpp.begin_list(ordered, bags.cpp);

            return d_doc_render_begin_list(_c, ordered ? 1 : 0,
                                           &bags.c) != 0;
        }

        case 8:
        case 9:
            _cpp.list_item(text, bags.cpp);

            return d_doc_render_list_item(_c, text.data(), text.size(),
                                          &bags.c) != 0;

        case 10:
            _cpp.end_list();

            return d_doc_render_end_list(_c) != 0;

        case 11:
            _cpp.begin_table(bags.cpp);

            return d_doc_render_begin_table(_c, &bags.c) != 0;

        case 12:
            _cpp.table_column(text, bags.cpp);

            return d_doc_render_table_column(_c, text.data(), text.size(),
                                             &bags.c) != 0;

        case 13:
            _cpp.begin_row(bags.cpp);

            return d_doc_render_begin_row(_c, &bags.c) != 0;

        case 14:
        case 15:
            _cpp.cell(text, bags.cpp);

            return d_doc_render_cell(_c, text.data(), text.size(),
                                     &bags.c) != 0;

        case 16:
            _cpp.end_row();

            return d_doc_render_end_row(_c) != 0;

        case 17:
            _cpp.end_table();

            return d_doc_render_end_table(_c) != 0;

        default:
            _cpp.begin_document(bags.cpp);

            return d_doc_render_begin_document(_c, &bags.c) != 0;
    }
}

/*
d_tests_doc_m_stream
  One random document through both tiers: framed with a title sometimes,
then calls, then closed. Whether the texts are one; every C call's success
is added to `_calls_ok`.
*/
template<typename Policy>
static bool
d_tests_doc_m_stream(
    DTestsDocMRandom&                   _random,
    const djinterp::DMarkupProfile&     _cpp_profile,
    const struct dj_doc_markup_profile* _c_profile,
    int32_t                             _escape,
    int&                                _calls_ok,
    std::string&                        _cpp_text,
    std::string&                        _c_text
)
{
    djinterp::DMarkupDocumentRenderer<Policy> cpp(_cpp_profile);
    struct dj_doc_markup_renderer             mu;
    struct dj_doc_renderer                    c;
    const int                                 calls = _random.between(1, 60);
    bool                                      ok    = true;
    std::size_t                               length = 0u;
    const char*                               text   = NULL;

    ok = (d_doc_markup_renderer_init_profile(&mu, &c, _escape,
                                             _c_profile) != 0);

    if (!_random.chance(4u))
    {
        DTestsDocMBags frame;

        if (_random.chance(2u))
        {
            frame.cpp.set("title", "Report <1> & 'two'");
            (void)d_doc_attributes_set(&frame.c, "title",
                                       "Report <1> & 'two'");
        }

        cpp.begin_document(frame.cpp);
        ok = ok && (d_doc_render_begin_document(&c, &frame.c) != 0);
    }

    for (int i = 0; i < calls; ++i)
    {
        ok = d_tests_doc_m_call(_random, cpp, &c) && ok;
    }

    cpp.end_document();
    ok = ok && (d_doc_render_end_document(&c) != 0);
    ok = ok && (d_doc_markup_renderer_failed(&mu) == 0);

    text      = d_doc_markup_renderer_text(&mu, &length);
    _cpp_text = cpp.str();
    _c_text.assign(text, length);
    _calls_ok += ok ? 1 : 0;
    d_doc_markup_renderer_free(&mu);

    return (_cpp_text == _c_text);
}

/*
d_tests_doc_m_note
  Names the first stream that differs, at the byte it differs.
*/
static void
d_tests_doc_m_note(
    const char*        _group,
    int                _round,
    const std::string& _cpp,
    const std::string& _c
)
{
    std::size_t at = 0u;

    while ( (at < _cpp.size())  &&
            (at < _c.size())    &&
            (_cpp[at] == _c[at]) )
    {
        ++at;
    }

    (void)d_test_suite_note(
        g_markup_suite,
        "%s round %d differs at byte %zu: C++ [%.90s] C [%.90s]", _group,
        _round, at, _cpp.substr((at > 30u) ? (at - 30u) : 0u, 90u).c_str(),
        _c.substr((at > 30u) ? (at - 30u) : 0u, 90u).c_str());

    return;
}

/*
d_tests_doc_m_builtin_group
  Tests the following:
  - random streams give one text from both tiers under XML's profile and
    escape, HTML's, and XML's profile with no escape, and no C call fails
  - XML's text carries &apos; and HTML's &#39; where an apostrophe was
*/
static void
d_tests_doc_m_builtin_group(void)
{
    DTestsDocMRandom                   random;
    const djinterp::DMarkupProfile     xml_cpp  =
        djinterp::xml_markup_profile();
    const djinterp::DMarkupProfile     html_cpp =
        djinterp::html_markup_profile();
    const struct dj_doc_markup_profile xml_c    = d_doc_markup_profile_xml();
    const struct dj_doc_markup_profile html_c   = d_doc_markup_profile_html();
    int                                same     = 0;
    int                                calls_ok = 0;
    int                                apos     = 0;
    int                                numeric  = 0;
    bool                               named    = false;

    random.state = 0x3A2C0DEull;

    for (int round = 0; round < d_tests_doc_m_rounds; ++round)
    {
        std::string cpp;
        std::string c;
        bool        one = false;

        switch (round % 3)
        {
            case 0:
                one = d_tests_doc_m_stream<djinterp::DXmlEscapePolicy>(
                    random, xml_cpp, &xml_c, D_DOC_MARKUP_ESCAPE_XML,
                    calls_ok, cpp, c);
                apos += (cpp.find("&apos;") != std::string::npos) ? 1 : 0;
                break;

            case 1:
                one = d_tests_doc_m_stream<djinterp::DHtmlEscapePolicy>(
                    random, html_cpp, &html_c, D_DOC_MARKUP_ESCAPE_HTML,
                    calls_ok, cpp, c);
                numeric += (cpp.find("&#39;") != std::string::npos) ? 1 : 0;
                break;

            default:
                one = d_tests_doc_m_stream<djinterp::DNullEscapePolicy>(
                    random, xml_cpp, &xml_c, D_DOC_MARKUP_ESCAPE_NONE,
                    calls_ok, cpp, c);
                break;
        }

        if (one)
        {
            ++same;
        }
        else if (!named)
        {
            d_tests_doc_m_note("builtin", round, cpp, c);
            named = true;
        }
    }

    D_TESTS_DOC_M_CHECK(same == d_tests_doc_m_rounds);
    D_TESTS_DOC_M_CHECK(calls_ok == d_tests_doc_m_rounds);
    D_TESTS_DOC_M_CHECK(apos > 0);
    D_TESTS_DOC_M_CHECK(numeric > 0);

    return;
}

/*
d_tests_doc_m_profiles_group
  Tests the following:
  - random streams under random profiles and escapes give one text from
    both tiers, and no C call fails
*/
static void
d_tests_doc_m_profiles_group(void)
{
    DTestsDocMRandom random;
    int              same     = 0;
    int              calls_ok = 0;
    bool             named    = false;

    random.state = 0x9A0F11E5ull;

    for (int round = 0; round < d_tests_doc_m_rounds; ++round)
    {
        DTestsDocMProfile profile;
        std::string       cpp;
        std::string       c;
        bool              one = false;

        d_tests_doc_m_random_profile(random, profile);

        switch (random.between(0, 2))
        {
            case 0:
                one = d_tests_doc_m_stream<djinterp::DXmlEscapePolicy>(
                    random, profile.cpp, &profile.c, D_DOC_MARKUP_ESCAPE_XML,
                    calls_ok, cpp, c);
                break;

            case 1:
                one = d_tests_doc_m_stream<djinterp::DHtmlEscapePolicy>(
                    random, profile.cpp, &profile.c, D_DOC_MARKUP_ESCAPE_HTML,
                    calls_ok, cpp, c);
                break;

            default:
                one = d_tests_doc_m_stream<djinterp::DNullEscapePolicy>(
                    random, profile.cpp, &profile.c, D_DOC_MARKUP_ESCAPE_NONE,
                    calls_ok, cpp, c);
                break;
        }

        if (one)
        {
            ++same;
        }
        else if (!named)
        {
            d_tests_doc_m_note("profiles", round, cpp, c);
            named = true;
        }
    }

    D_TESTS_DOC_M_CHECK(same == d_tests_doc_m_rounds);
    D_TESTS_DOC_M_CHECK(calls_ok == d_tests_doc_m_rounds);

    return;
}

/*
d_tests_doc_m_edges_group
  Tests the following:
  - the escape's profile is HTML's for HTML and XML's otherwise
  - an escape outside the three, or a null pointer, refuses to start
  - a renderer cleared writes from nothing again, as a new one would
*/
static void
d_tests_doc_m_edges_group(void)
{
    struct dj_doc_markup_renderer mu;
    struct dj_doc_renderer        c;
    struct dj_doc_markup_profile  p =
        d_doc_markup_profile_for(D_DOC_MARKUP_ESCAPE_HTML);
    djinterp::DHtmlDocumentRenderer cpp;
    std::size_t                     length = 0u;
    const char*                     text   = NULL;

    D_TESTS_DOC_M_CHECK(p.use_css_style == 1);
    p = d_doc_markup_profile_for(D_DOC_MARKUP_ESCAPE_NONE);
    D_TESTS_DOC_M_CHECK(p.use_css_style == 0);
    D_TESTS_DOC_M_CHECK(d_doc_markup_renderer_init(&mu, &c, 3) == 0);
    D_TESTS_DOC_M_CHECK(d_doc_markup_renderer_init(&mu, &c, -1) == 0);
    D_TESTS_DOC_M_CHECK(d_doc_markup_renderer_init(NULL, &c, 0) == 0);
    D_TESTS_DOC_M_CHECK(d_doc_markup_renderer_init_profile(&mu, &c, 0,
                                                           NULL) == 0);

    D_TESTS_DOC_M_CHECK(d_doc_markup_renderer_init(
        &mu, &c, D_DOC_MARKUP_ESCAPE_HTML) == 1);
    (void)d_doc_render_begin_list(&c, 1, NULL);
    (void)d_doc_render_list_item(&c, "x", 1u, NULL);
    d_doc_markup_renderer_clear(&mu);
    (void)d_doc_render_paragraph(&c, "it's", 4u, NULL);
    cpp.paragraph("it's", djinterp::DDocAttributes());
    text = d_doc_markup_renderer_text(&mu, &length);
    D_TESTS_DOC_M_CHECK(std::string(text, length) == cpp.str());
    D_TESTS_DOC_M_CHECK(cpp.str() == "<p>it&#39;s</p>\n");
    d_doc_markup_renderer_free(&mu);

    return;
}

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

/*
d_tests_doc_m_run
  Opens a test, then runs its group, or skips it below C++11.
*/
static void
d_tests_doc_m_run(
    dj_test_suite* _suite,
    const char*    _name,
    const char*    _description,
    void           (*_group)(void)
)
{
    (void)d_test_suite_test(_suite, _name);
    (void)d_test_suite_describe(_suite, _description);

    if (_group == NULL)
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

// D_TESTS_DOC_M_GROUP
//   macro: a group, or NULL below C++11.
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    #define D_TESTS_DOC_M_GROUP(group) (group)
#else
    #define D_TESTS_DOC_M_GROUP(group) NULL
#endif

/*
d_tests_document_parity_markup_block
  The block for the markup renderer, C's against C++'s.
*/
void
d_tests_document_parity_markup_block(
    dj_test_suite* _suite
)
{
    g_markup_suite = _suite;
    (void)d_test_suite_block(_suite, "markup_document_renderer.h");

    d_tests_doc_m_run(_suite, "builtin",
        "random streams give one text in both tiers in XML, HTML and unescaped",
        D_TESTS_DOC_M_GROUP(d_tests_doc_m_builtin_group));
    d_tests_doc_m_run(_suite, "profiles",
        "random streams under random profiles give one text in both tiers",
        D_TESTS_DOC_M_GROUP(d_tests_doc_m_profiles_group));
    d_tests_doc_m_run(_suite, "edges",
        "profile choice, refusals, and a cleared renderer",
        D_TESTS_DOC_M_GROUP(d_tests_doc_m_edges_group));

    g_markup_suite = NULL;

    return;
}
