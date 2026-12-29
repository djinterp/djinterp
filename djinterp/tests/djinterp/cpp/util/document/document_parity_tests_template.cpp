/*******************************************************************************
* djinterp [utility]                          document_parity_tests_template.cpp
*
*   Templating in C against the C++ it ports. The `{key}` placeholders,
* c/text/text_placeholder.h against DTextTemplate: formats made at random
* from a fixed seed, dense in braces and whitespace - keys trimmed and not,
* escaped braces, braces unclosed and alone, keys holding a `{`, empty keys -
* rendered through a lookup that knows some keys and not others, give one
* text from both tiers. The skeletons, document_template.h against
* DDocumentTemplate: skeletons made at random - every kind of element,
* lists, repeats and tables nested two deep, placeholder text, hints and
* styles, sequences known and not, with items and without, scopes named and
* not, slots filled and not - rendered with values, sequences and slots each
* there or not, give one log of every call from both tiers, and one HTML
* document.
*   Below C++17, DTextTemplate's floor, the groups are skipped.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/util/document/document_parity_tests_template.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.10
*                                                            revised: 2026.12.28
*******************************************************************************/

#include "document_parity_tests.hpp"  // the suite's entry points, DTest's face
// std
#include <cstddef>  // std::size_t
#include <cstdlib>  // std::malloc, free
#include <cstring>  // std::memcpy, std::memset, strlen
#include <string>   // std::string
// djinterp
#include "../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../../inc/djinterp/c/text/text_placeholder.h"  // the C placeholders
#include "../../../../../inc/djinterp/c/util/document/document_template.h"  // the C skeletons
#include "../../../../../inc/djinterp/c/util/document/markup_document_renderer.h"  // the C HTML
#include "../../../../../inc/djinterp/cpp/text/text_template.hpp"  // DTextTemplate
#include "../../../../../inc/djinterp/cpp/util/document/document_template.hpp"  // the C++ skeletons
#include "../../../../../inc/djinterp/cpp/util/document/templates/markup_document_renderer.hpp"  // the C++ HTML
#include <cstdio>   // std::snprintf
#include <map>      // std::map
#include <vector>   // std::vector


// g_template_suite
//   the suite being built, for the checks; set by
// d_tests_document_parity_template_block.
static dj_test_suite* g_template_suite = NULL;

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// D_TESTS_DOC_X_CHECK
//   macro: one check, recorded against the test open in the suite.
#define D_TESTS_DOC_X_CHECK(expr)                                              \
    (void)d_test_suite_check(g_template_suite, ((expr) ? true : false),       \
                             #expr, __FILE__, __LINE__)

// how many random formats are drawn
static const int d_tests_doc_x_rounds = 2000;

/*
DTestsDocXRandom
  xorshift64: the formats' source, the same on every platform.
*/
struct DTestsDocXRandom
{
    unsigned long long state;

    unsigned long long next()
    {
        state ^= state << 13;
        state ^= state >> 7;
        state ^= state << 17;

        return state;
    }

    // a format dense in braces and whitespace
    std::string format()
    {
        static const char letters[] = "{{}}  \t\nabxyz.{}";
        const int         length    = static_cast<int>(next() % 31u);
        std::string       f;

        for (int i = 0; i < length; ++i)
        {
            f.push_back(letters[next() % (sizeof(letters) - 1u)]);
        }

        return f;
    }
};

/*
d_tests_doc_x_value
  What the lookup gives for a key: nothing for a key starting with `x`,
otherwise the key in angle brackets.
*/
static std::string
d_tests_doc_x_value(
    const std::string& _key
)
{
    if ( (!_key.empty()) &&
         (_key[0] == 'x') )
    {
        return std::string();
    }

    return "<" + _key + ">";
}

/*
d_tests_doc_x_lookup
  The C lookup, as d_tests_doc_x_value.
*/
static int32_t
d_tests_doc_x_lookup(
    void*             _context,
    const char*       _key,
    size_t            _length,
    struct dj_string* _out
)
{
    const std::string value = d_tests_doc_x_value(std::string(_key, _length));

    (void)_context;

    return (value.empty() ||
            d_string_append_buffer(_out, value.data(), value.size())) ? 1 : 0;
}

/*
d_tests_doc_x_placeholders_group
  Tests the following:
  - random formats render to one text from both tiers
  - the dialect's cases, each spelled out: trimming, escapes, a brace
    unclosed and alone, a key holding a `{`, an empty key, no lookup
*/
static void
d_tests_doc_x_placeholders_group(void)
{
    static const char* const cases[][2] =
    {
        { "a{ k }b",     "a<k>b"     },
        { "{{k}}",       "{k}"       },
        { "{k}}",        "<k>}"      },
        { "{a{b}",       "<a{b>"     },
        { "x{",          "x{"        },
        { "}",           "}"         },
        { "{}",          "<>"        },
        { "{xk}-",       "-"         },
        { "{\tk\n}",     "<k>"       },
        { "{{{k}",       "{<k>"      }
    };
    DTestsDocXRandom random;
    int              same  = 0;
    bool             named = false;

    random.state = 0x91ACE401ull;

    for (int round = 0; round < d_tests_doc_x_rounds; ++round)
    {
        const std::string          format = random.format();
        const djinterp::DTextTemplate<char> t(format);
        const std::string          cpp =
            t.render([](std::string_view _key) -> std::string
                     {
                         return d_tests_doc_x_value(std::string(_key));
                     });
        struct dj_string           out = { 0u, NULL, 0u };
        const bool ok = (d_text_placeholder_render(format.data(),
                                                   format.size(),
                                                   d_tests_doc_x_lookup,
                                                   NULL,
                                                   &out) != 0);
        const std::string          c((out.text != NULL) ? out.text : "",
                                     out.size);

        if (ok && (c == cpp))
        {
            ++same;
        }
        else if (!named)
        {
            (void)d_test_suite_note(g_template_suite,
                                    "format [%s]: C++ [%s] C [%s]",
                                    format.c_str(), cpp.c_str(), c.c_str());
            named = true;
        }

        d_string_free_contents(&out);
    }

    D_TESTS_DOC_X_CHECK(same == d_tests_doc_x_rounds);

    for (const auto& kase : cases)
    {
        struct dj_string out = { 0u, NULL, 0u };

        (void)d_text_placeholder_render_z(kase[0], d_tests_doc_x_lookup, NULL,
                                          &out);
        D_TESTS_DOC_X_CHECK(std::string((out.text != NULL) ? out.text : "",
                                        out.size) == kase[1]);
        d_string_free_contents(&out);
    }

    {
        struct dj_string out = { 0u, NULL, 0u };

        D_TESTS_DOC_X_CHECK(d_text_placeholder_render_z("a{k}b", NULL, NULL,
                                                        &out) == 1);
        D_TESTS_DOC_X_CHECK(std::string(out.text, out.size) == "ab");
        D_TESTS_DOC_X_CHECK(d_text_placeholder_render_z("a", NULL, NULL,
                                                        NULL) == 0);
        d_string_free_contents(&out);
    }

    return;
}

/*
DTestsDocXLog
  A C++ renderer that records every call, with its arguments and its hints
in order.
*/
class DTestsDocXLog
    : public djinterp::DDocumentRenderer
{
public:
    std::string log;

    static std::string hints(const djinterp::DDocAttributes& _a)
    {
        std::string out = "{";

        for (const auto& entry : _a)
        {
            out += entry.first + "=" + entry.second + ";";
        }

        return out + "}";
    }

    void begin_document(const djinterp::DDocAttributes& _a) override
    {
        log += "D" + hints(_a) + "\n";
    }

    void end_document() override { log += "d\n"; }

    void heading(std::size_t _l, const std::string& _t,
                 const djinterp::DDocAttributes& _a) override
    {
        log += "H" + std::to_string(_l) + "[" + _t + "]" + hints(_a) + "\n";
    }

    void paragraph(const std::string& _t,
                   const djinterp::DDocAttributes& _a) override
    {
        log += "P[" + _t + "]" + hints(_a) + "\n";
    }

    void key_value(const std::string& _k, const std::string& _v,
                   const djinterp::DDocAttributes& _a) override
    {
        log += "K[" + _k + "][" + _v + "]" + hints(_a) + "\n";
    }

    void rule(const djinterp::DDocAttributes& _a) override
    {
        log += "-" + hints(_a) + "\n";
    }

    void vertical_space(double _amount,
                        const djinterp::DDocAttributes& _a) override
    {
        char number[32];  // filled before it is read

        (void)std::snprintf(number, sizeof(number), "%g", _amount);
        log += "S" + std::string(number) + hints(_a) + "\n";
    }

    void page_break() override { log += "B\n"; }

    void begin_list(bool _o, const djinterp::DDocAttributes& _a) override
    {
        log += std::string(_o ? "O" : "U") + hints(_a) + "\n";
    }

    void list_item(const std::string& _t,
                   const djinterp::DDocAttributes& _a) override
    {
        log += "I[" + _t + "]" + hints(_a) + "\n";
    }

    void end_list() override { log += "u\n"; }

    void begin_table(const djinterp::DDocAttributes& _a) override
    {
        log += "T" + hints(_a) + "\n";
    }

    void table_column(const std::string& _h,
                      const djinterp::DDocAttributes& _a) override
    {
        log += "C[" + _h + "]" + hints(_a) + "\n";
    }

    void begin_row(const djinterp::DDocAttributes& _a) override
    {
        log += "R" + hints(_a) + "\n";
    }

    void cell(const std::string& _t,
              const djinterp::DDocAttributes& _a) override
    {
        log += "c[" + _t + "]" + hints(_a) + "\n";
    }

    void end_row() override { log += "r\n"; }
    void end_table() override { log += "t\n"; }

protected:
    void write_line(const std::string& _t,
                    const djinterp::DDocAttributes& _a) override
    {
        log += "L[" + _t + "]" + hints(_a) + "\n";
    }
};

/*
d_tests_doc_x_c_hints
  A C bag as DTestsDocXLog spells one.
*/
static std::string
d_tests_doc_x_c_hints(
    const struct dj_doc_attributes* _a
)
{
    std::string out = "{";

    for (size_t i = 0; i < d_doc_attributes_count(_a); ++i)
    {
        out += std::string(_a->items[i].key) + "=" + _a->items[i].value + ";";
    }

    return out + "}";
}

// the C recorder's slots, as DTestsDocXLog's
#define D_TESTS_DOC_X_LOG(x) (*static_cast<std::string*>(x))

static int32_t d_tests_doc_x_c_doc(void* x, const struct dj_doc_attributes* a)
{ D_TESTS_DOC_X_LOG(x) += "D" + d_tests_doc_x_c_hints(a) + "\n"; return 1; }

static int32_t d_tests_doc_x_c_end_doc(void* x)
{ D_TESTS_DOC_X_LOG(x) += "d\n"; return 1; }

static int32_t d_tests_doc_x_c_heading(void* x, size_t l, const char* t,
                                       size_t n,
                                       const struct dj_doc_attributes* a)
{
    D_TESTS_DOC_X_LOG(x) += "H" + std::to_string(l) + "[" + std::string(t, n) +
                            "]" + d_tests_doc_x_c_hints(a) + "\n";
    return 1;
}

static int32_t d_tests_doc_x_c_paragraph(void* x, const char* t, size_t n,
                                         const struct dj_doc_attributes* a)
{
    D_TESTS_DOC_X_LOG(x) += "P[" + std::string(t, n) + "]" +
                            d_tests_doc_x_c_hints(a) + "\n";
    return 1;
}

static int32_t d_tests_doc_x_c_kv(void* x, const char* k, size_t kn,
                                  const char* v, size_t vn,
                                  const struct dj_doc_attributes* a)
{
    D_TESTS_DOC_X_LOG(x) += "K[" + std::string(k, kn) + "][" +
                            std::string(v, vn) + "]" +
                            d_tests_doc_x_c_hints(a) + "\n";
    return 1;
}

static int32_t d_tests_doc_x_c_rule(void* x,
                                    const struct dj_doc_attributes* a)
{ D_TESTS_DOC_X_LOG(x) += "-" + d_tests_doc_x_c_hints(a) + "\n"; return 1; }

static int32_t d_tests_doc_x_c_space(void* x, double amount,
                                     const struct dj_doc_attributes* a)
{
    char number[32];  // filled before it is read

    (void)std::snprintf(number, sizeof(number), "%g", amount);
    D_TESTS_DOC_X_LOG(x) += "S" + std::string(number) +
                            d_tests_doc_x_c_hints(a) + "\n";
    return 1;
}

static int32_t d_tests_doc_x_c_break(void* x)
{ D_TESTS_DOC_X_LOG(x) += "B\n"; return 1; }

static int32_t d_tests_doc_x_c_list(void* x, int32_t o,
                                    const struct dj_doc_attributes* a)
{
    D_TESTS_DOC_X_LOG(x) += std::string(o ? "O" : "U") +
                            d_tests_doc_x_c_hints(a) + "\n";
    return 1;
}

static int32_t d_tests_doc_x_c_item(void* x, const char* t, size_t n,
                                    const struct dj_doc_attributes* a)
{
    D_TESTS_DOC_X_LOG(x) += "I[" + std::string(t, n) + "]" +
                            d_tests_doc_x_c_hints(a) + "\n";
    return 1;
}

static int32_t d_tests_doc_x_c_end_list(void* x)
{ D_TESTS_DOC_X_LOG(x) += "u\n"; return 1; }

static int32_t d_tests_doc_x_c_table(void* x,
                                     const struct dj_doc_attributes* a)
{ D_TESTS_DOC_X_LOG(x) += "T" + d_tests_doc_x_c_hints(a) + "\n"; return 1; }

static int32_t d_tests_doc_x_c_column(void* x, const char* t, size_t n,
                                      const struct dj_doc_attributes* a)
{
    D_TESTS_DOC_X_LOG(x) += "C[" + std::string(t, n) + "]" +
                            d_tests_doc_x_c_hints(a) + "\n";
    return 1;
}

static int32_t d_tests_doc_x_c_row(void* x, const struct dj_doc_attributes* a)
{ D_TESTS_DOC_X_LOG(x) += "R" + d_tests_doc_x_c_hints(a) + "\n"; return 1; }

static int32_t d_tests_doc_x_c_cell(void* x, const char* t, size_t n,
                                    const struct dj_doc_attributes* a)
{
    D_TESTS_DOC_X_LOG(x) += "c[" + std::string(t, n) + "]" +
                            d_tests_doc_x_c_hints(a) + "\n";
    return 1;
}

static int32_t d_tests_doc_x_c_end_row(void* x)
{ D_TESTS_DOC_X_LOG(x) += "r\n"; return 1; }

static int32_t d_tests_doc_x_c_end_table(void* x)
{ D_TESTS_DOC_X_LOG(x) += "t\n"; return 1; }

static int32_t d_tests_doc_x_c_line(void* x, const char* t, size_t n,
                                    const struct dj_doc_attributes* a)
{
    D_TESTS_DOC_X_LOG(x) += "L[" + std::string(t, n) + "]" +
                            d_tests_doc_x_c_hints(a) + "\n";
    return 1;
}

/*
d_tests_doc_x_recorder
  The C recorder's table over a log.
*/
static struct dj_doc_renderer
d_tests_doc_x_recorder(
    std::string* _log
)
{
    struct dj_doc_renderer r = {};

    r.size           = sizeof(r);
    r.context        = _log;
    r.write_line     = d_tests_doc_x_c_line;
    r.begin_document = d_tests_doc_x_c_doc;
    r.end_document   = d_tests_doc_x_c_end_doc;
    r.heading        = d_tests_doc_x_c_heading;
    r.paragraph      = d_tests_doc_x_c_paragraph;
    r.key_value      = d_tests_doc_x_c_kv;
    r.rule           = d_tests_doc_x_c_rule;
    r.vertical_space = d_tests_doc_x_c_space;
    r.page_break     = d_tests_doc_x_c_break;
    r.begin_list     = d_tests_doc_x_c_list;
    r.list_item      = d_tests_doc_x_c_item;
    r.end_list       = d_tests_doc_x_c_end_list;
    r.begin_table    = d_tests_doc_x_c_table;
    r.table_column   = d_tests_doc_x_c_column;
    r.begin_row      = d_tests_doc_x_c_row;
    r.cell           = d_tests_doc_x_c_cell;
    r.end_row        = d_tests_doc_x_c_end_row;
    r.end_table      = d_tests_doc_x_c_end_table;

    return r;
}

// the pieces placeholder text is drawn from
static const char* const d_tests_doc_x_pieces[] =
{
    "Hello ", "{title}", "{m.name}", "{ m.x }", "{{lit}}", "{missing}",
    "{m.}", "{item.name}", "{rows.v}", "{run.total}", "{", "}", " & ",
    "{m.name}{m.x}", "{item.x}", "<b>"
};

// sequence names a skeleton draws from: three known, one not, and none
static const char* const d_tests_doc_x_sequences[] =
{
    "m", "rows", "empty", "nowhere", ""
};

// scopes a skeleton draws from: the sequence's, and others
static const char* const d_tests_doc_x_scopes[] =
{
    "", "", "item", "m"
};

// hint keys and values an element draws from
static const char* const d_tests_doc_x_keys[] =
{
    "align", "style", "width", "x-own"
};
static const char* const d_tests_doc_x_values[] =
{
    "right", "center", "12", "{title}", "a&b"
};

/*
DTestsDocXSkeletonRandom
  The skeletons' source: an xorshift64 with picks.
*/
struct DTestsDocXSkeletonRandom
{
    unsigned long long state;

    unsigned long long next()
    {
        state ^= state << 13;
        state ^= state >> 7;
        state ^= state << 17;

        return state;
    }

    int between(int _low, int _high)
    {
        return _low + static_cast<int>(
            next() % static_cast<unsigned long long>(_high - _low + 1));
    }

    template<std::size_t N>
    const char* pick(const char* const (&_from)[N])
    {
        return _from[next() % N];
    }

    std::string text()
    {
        std::string t;

        for (int i = between(0, 3); i > 0; --i)
        {
            t += pick(d_tests_doc_x_pieces);
        }

        return t;
    }
};

/*
d_tests_doc_x_hints
  Gives an element of each tier the same random hints.
*/
static void
d_tests_doc_x_hints(
    DTestsDocXSkeletonRandom&       _random,
    djinterp::DTemplateElement&     _cpp,
    struct dj_doc_template_element* _c
)
{
    for (int i = _random.between(0, 4) - 2; i > 0; --i)
    {
        const char* key   = _random.pick(d_tests_doc_x_keys);
        const char* value = _random.pick(d_tests_doc_x_values);

        _cpp.attrs.set(key, value);
        (void)d_doc_attributes_set(&_c->attrs, key, value);
    }

    return;
}

/*
d_tests_doc_x_style
  A random style name: none most of the time.
*/
static const char*
d_tests_doc_x_style(
    DTestsDocXSkeletonRandom& _random
)
{
    static const char* const styles[] = { "", "", "", "accent", "h" };

    return _random.pick(styles);
}

/*
d_tests_doc_x_skeleton
  Adds the same random elements to a skeleton of each tier, nesting lists,
repeats and tables while the depth allows.
*/
static void
d_tests_doc_x_skeleton(
    DTestsDocXSkeletonRandom&                _random,
    int                                      _depth,
    std::vector<djinterp::DTemplateElement>& _cpp,
    struct dj_doc_elements*                  _c
)
{
    namespace dj = djinterp;

    for (int i = _random.between(0, (_depth == 0) ? 9 : 4); i > 0; --i)
    {
        const int         kind  = _random.between(0, (_depth < 2) ? 10 : 6);
        const std::string text  = _random.text();
        const std::string more  = _random.text();
        const char*       style = d_tests_doc_x_style(_random);
        struct dj_doc_template_element* e = NULL;

        switch (kind)
        {
            case 0:
            {
                const std::size_t level =
                    static_cast<std::size_t>(_random.between(0, 4));

                _cpp.push_back(dj::tmpl_heading(level, text, style));
                e = d_doc_elements_add_heading(_c, level, text.c_str(), style);
                break;
            }

            case 1:
                _cpp.push_back(dj::tmpl_paragraph(text, style));
                e = d_doc_elements_add_paragraph(_c, text.c_str(), style);
                break;

            case 2:
                _cpp.push_back(dj::tmpl_key_value(text, more, style));
                e = d_doc_elements_add_key_value(_c, text.c_str(),
                                                 more.c_str(), style);
                break;

            case 3:
                _cpp.push_back(dj::tmpl_rule());
                e = d_doc_elements_add_rule(_c);
                break;

            case 4:
            {
                const double amount =
                    static_cast<double>(_random.between(0, 30)) / 2.0;

                _cpp.push_back(dj::tmpl_space(amount));
                e = d_doc_elements_add_space(_c, amount);
                break;
            }

            case 5:
                _cpp.push_back(dj::tmpl_page_break());
                e = d_doc_elements_add_page_break(_c);
                break;

            case 6:
            {
                const std::string name =
                    ((_random.next() % 2u) == 0u) ? "chart" : "nothing";

                _cpp.push_back(dj::tmpl_slot(name));
                e = d_doc_elements_add_slot(_c, name.c_str());
                break;
            }

            case 7:
            {
                std::vector<dj::DTemplateElement> items;
                const bool ordered = ((_random.next() % 2u) == 0u);

                e = d_doc_elements_add_list(_c, ordered ? 1 : 0);

                for (int k = _random.between(0, 4); k > 0; --k)
                {
                    const std::string item  = _random.text();
                    const char*       istyle = d_tests_doc_x_style(_random);

                    items.push_back(dj::tmpl_paragraph(item, istyle));
                    d_tests_doc_x_hints(
                        _random, items.back(),
                        d_doc_elements_add_paragraph(&e->children,
                                                     item.c_str(), istyle));
                }

                _cpp.push_back(dj::tmpl_list(ordered, items));
                _cpp.back().style = style;
                free(e->style);
                e->style = NULL;

                if (style[0] != '\0')
                {
                    e->style = static_cast<char*>(std::malloc(strlen(style) +
                                                              1u));
                    std::memcpy(e->style, style, strlen(style) + 1u);
                }

                break;
            }

            case 8:
            case 9:
            {
                std::vector<dj::DTemplateElement> kids;
                const char* sequence = _random.pick(d_tests_doc_x_sequences);
                const char* scope    = _random.pick(d_tests_doc_x_scopes);

                e = d_doc_elements_add_repeat(_c, sequence, scope);
                d_tests_doc_x_skeleton(_random, _depth + 1, kids,
                                       &e->children);
                _cpp.push_back(dj::tmpl_repeat(sequence, kids, scope));
                break;
            }

            default:
            {
                std::vector<dj::DTemplateElement> columns;
                const char* sequence = _random.pick(d_tests_doc_x_sequences);
                const char* scope    = _random.pick(d_tests_doc_x_scopes);

                e = d_doc_elements_add_table(_c, sequence, scope);

                for (int k = _random.between(0, 4); k > 0; --k)
                {
                    const std::string header = _random.text();
                    const std::string cell   = _random.text();
                    const int         align  = _random.between(0, 3);
                    const char*       cstyle = d_tests_doc_x_style(_random);

                    columns.push_back(dj::tmpl_column(
                        header, cell, static_cast<dj::DTextAlignment>(align),
                        cstyle));
                    d_tests_doc_x_hints(
                        _random, columns.back(),
                        d_doc_elements_add_column(&e->children,
                                                  header.c_str(), cell.c_str(),
                                                  align, cstyle));
                }

                _cpp.push_back(dj::tmpl_table(sequence, columns, scope));
                break;
            }
        }

        d_tests_doc_x_hints(_random, _cpp.back(), e);
    }

    return;
}

/*
DTestsDocXData
  The data both tiers render with: the values, and the sequences' items,
each a bag for the C and a map for the C++.
*/
struct DTestsDocXData
{
    std::map<std::string, std::string>                           values;
    std::map<std::string, std::vector<std::map<std::string,
                                               std::string>>>   sequences;
    struct dj_doc_attributes                                     c_values;
    std::map<std::string, std::vector<struct dj_doc_attributes>> c_items;

    DTestsDocXData()
    {
        values = { { "title", "T&<b>" }, { "run.total", "42" },
                   { "m.name", "outer" }, { "m.", "dot" },
                   { "item.name", "shadowed" } };
        sequences["m"]     = { { { "name", "n0" }, { "x", "<0>" } },
                               { { "name", "n1" }, { "x", "" } },
                               { { "name", "{title}" }, { "x", "2" } } };
        sequences["rows"]  = { { { "v", "a&" }, { "name", "row0" } },
                               { { "v", "b" } } };
        sequences["empty"] = {};

        d_doc_attributes_init(&c_values);

        for (const auto& kv : values)
        {
            (void)d_doc_attributes_set(&c_values, kv.first.c_str(),
                                       kv.second.c_str());
        }

        for (const auto& seq : sequences)
        {
            std::vector<struct dj_doc_attributes>& bags = c_items[seq.first];

            for (const auto& item : seq.second)
            {
                struct dj_doc_attributes bag;

                d_doc_attributes_init(&bag);

                for (const auto& kv : item)
                {
                    (void)d_doc_attributes_set(&bag, kv.first.c_str(),
                                               kv.second.c_str());
                }

                bags.push_back(bag);
            }
        }
    }

    ~DTestsDocXData()
    {
        d_doc_attributes_free(&c_values);

        for (auto& seq : c_items)
        {
            for (struct dj_doc_attributes& bag : seq.second)
            {
                d_doc_attributes_free(&bag);
            }
        }
    }

    DTestsDocXData(const DTestsDocXData&)            = delete;
    DTestsDocXData& operator=(const DTestsDocXData&) = delete;
};

/*
d_tests_doc_x_c_at
  The C sequence's items: bindings over the item's bag.
*/
static int32_t
d_tests_doc_x_c_at(
    void*                   _context,
    size_t                  _index,
    struct dj_doc_bindings* _item
)
{
    const std::vector<struct dj_doc_attributes>* bags =
        static_cast<const std::vector<struct dj_doc_attributes>*>(_context);

    *_item = d_doc_bindings_over_bag(&(*bags)[_index]);

    return 1;
}

/*
d_tests_doc_x_c_sequences
  The C sequences: the data's, by name.
*/
static int32_t
d_tests_doc_x_c_sequences(
    void*                   _context,
    const char*             _name,
    struct dj_doc_sequence* _out
)
{
    DTestsDocXData* data = static_cast<DTestsDocXData*>(_context);
    const auto      it   = data->c_items.find(_name);

    if (it == data->c_items.end())
    {
        return 0;
    }

    _out->count   = it->second.size();
    _out->at      = d_tests_doc_x_c_at;
    _out->context = &it->second;

    return 1;
}

/*
d_tests_doc_x_c_slots
  The C slots: `chart` is a paragraph, every other name a hole.
*/
static int32_t
d_tests_doc_x_c_slots(
    void*                         _context,
    const char*                   _name,
    const struct dj_doc_renderer* _renderer
)
{
    (void)_context;

    if (std::string(_name) != "chart")
    {
        return 1;
    }

    return d_doc_render_paragraph(_renderer, "CHART", 5u, NULL);
}

/*
d_tests_doc_x_contexts
  A context of each tier, each part there or not as the draw says.
*/
static void
d_tests_doc_x_contexts(
    DTestsDocXData&                 _data,
    unsigned                        _parts,
    djinterp::DTemplateContext&     _cpp,
    struct dj_doc_template_context& _c
)
{
    namespace dj = djinterp;
    DTestsDocXData* data = &_data;

    std::memset(&_c, 0, sizeof(_c));

    if ((_parts & 1u) != 0u)
    {
        _cpp.values = dj::map_bindings(_data.values);
        _c.values   = d_doc_bindings_over_bag(&_data.c_values);
    }

    if ((_parts & 2u) != 0u)
    {
        _cpp.sequences = [data](const std::string& _name) -> dj::DSequenceEnv
        {
            const auto it = data->sequences.find(_name);

            if (it == data->sequences.end())
            {
                return dj::DSequenceEnv();
            }

            const std::vector<std::map<std::string, std::string>>* items =
                &it->second;

            return dj::DSequenceEnv(
                [items]() -> std::size_t { return items->size(); },
                [items](std::size_t _i) -> dj::DBindingEnv
                {
                    return dj::map_bindings((*items)[_i]);
                });
        };
        _c.sequences         = d_tests_doc_x_c_sequences;
        _c.sequences_context = data;
    }

    if ((_parts & 4u) != 0u)
    {
        _cpp.slots = [](const std::string& _name,
                        dj::DDocumentRenderer& _renderer) -> bool
        {
            if (_name != "chart")
            {
                return false;
            }

            _renderer.paragraph("CHART", dj::DDocAttributes());

            return true;
        };
        _c.slots = d_tests_doc_x_c_slots;
    }

    return;
}

/*
d_tests_doc_x_skeletons_group
  Tests the following:
  - random skeletons, rendered with every mix of values, sequences and
    slots, give one log of calls from both tiers, and no C render fails
  - and one HTML document
  - most draws nest, and some repeat over items
*/
static void
d_tests_doc_x_skeletons_group(void)
{
    DTestsDocXSkeletonRandom random;
    DTestsDocXData           data;
    int                      same_log  = 0;
    int                      same_html = 0;
    int                      ok        = 0;
    int                      repeated  = 0;
    bool                     named     = false;

    random.state = 0x5CE1E7ull;

    for (int round = 0; round < 600; ++round)
    {
        djinterp::DDocumentTemplate    cpp;
        struct dj_doc_template         c;
        djinterp::DTemplateContext     cpp_ctx;
        struct dj_doc_template_context c_ctx;
        DTestsDocXLog                  cpp_log;
        std::string                    c_log;
        struct dj_doc_renderer recorder = d_tests_doc_x_recorder(&c_log);

        d_doc_template_init(&c);
        d_tests_doc_x_skeleton(random, 0, cpp.elements(),
                               d_doc_template_elements(&c));

        if ((random.next() % 2u) == 0u)
        {
            cpp.frame().set("title", "F{title}");
            (void)d_doc_attributes_set(d_doc_template_frame(&c), "title",
                                       "F{title}");
        }

        d_tests_doc_x_contexts(data, static_cast<unsigned>(round % 8), cpp_ctx,
                               c_ctx);
        djinterp::render_template(cpp, cpp_ctx, cpp_log);
        ok += d_doc_render_template(&c, &c_ctx, &recorder) ? 1 : 0;
        repeated += ( (cpp_log.log.find("n0") != std::string::npos)    ||
                      (cpp_log.log.find("n1") != std::string::npos)    ||
                      (cpp_log.log.find("<0>") != std::string::npos)   ||
                      (cpp_log.log.find("row0") != std::string::npos)  ||
                      (cpp_log.log.find("a&") != std::string::npos) )
                        ? 1
                        : 0;

        if (cpp_log.log == c_log)
        {
            ++same_log;
        }
        else if (!named)
        {
            (void)d_test_suite_note(g_template_suite,
                                    "round %d: C++ [%.300s] C [%.300s]",
                                    round, cpp_log.log.c_str(),
                                    c_log.c_str());
            named = true;
        }

        {
            djinterp::DHtmlDocumentRenderer html;
            struct dj_doc_markup_renderer   mu;
            struct dj_doc_renderer          r;
            size_t                          length = 0u;
            const char*                     text   = NULL;

            (void)d_doc_markup_renderer_init(&mu, &r,
                                             D_DOC_MARKUP_ESCAPE_HTML);
            djinterp::render_template(cpp, cpp_ctx, html);
            (void)d_doc_render_template(&c, &c_ctx, &r);
            text = d_doc_markup_renderer_text(&mu, &length);
            same_html += (std::string(text, length) == html.str()) ? 1 : 0;
            d_doc_markup_renderer_free(&mu);
        }

        d_doc_template_free(&c);
    }

    D_TESTS_DOC_X_CHECK(same_log == 600);
    D_TESTS_DOC_X_CHECK(same_html == 600);
    D_TESTS_DOC_X_CHECK(ok == 600);
    (void)d_test_suite_note(g_template_suite,
                            "%d of 600 skeletons wrote an item's field",
                            repeated);
    D_TESTS_DOC_X_CHECK(repeated > 30);

    return;
}

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER

/*
d_tests_doc_x_run
  Opens a test, then runs its group, or skips it below C++17.
*/
static void
d_tests_doc_x_run(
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
                                "below C++17, DTextTemplate's floor");
    }
    else
    {
        _group();
    }

    return;
}

// D_TESTS_DOC_X_GROUP
//   macro: a group, or NULL below C++17.
#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    #define D_TESTS_DOC_X_GROUP(group) (group)
#else
    #define D_TESTS_DOC_X_GROUP(group) NULL
#endif

/*
d_tests_document_parity_template_block
  The block for templating, C's against C++'s.
*/
void
d_tests_document_parity_template_block(
    dj_test_suite* _suite
)
{
    g_template_suite = _suite;
    (void)d_test_suite_block(_suite,
                             "text_placeholder.h and document_template.h");

    d_tests_doc_x_run(_suite, "placeholders",
        "random formats render to one text in both tiers",
        D_TESTS_DOC_X_GROUP(d_tests_doc_x_placeholders_group));
    d_tests_doc_x_run(_suite, "skeletons",
        "random skeletons and data give one call log and HTML in both tiers",
        D_TESTS_DOC_X_GROUP(d_tests_doc_x_skeletons_group));

    g_template_suite = NULL;

    return;
}
