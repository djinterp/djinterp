/*******************************************************************************
* djinterp [utility]                              document_parity_tests_tree.cpp
*
*   The document tree in C against the C++ it ports. Trees built at random
* from a fixed seed - children, siblings of any node and of the root, second
* roots, text, attributes repeated, every node kind and kinds no printer
* knows, through several cursors held at once and written in any order -
* give one node array in both tiers, node for node. Printed under the XML
* and HTML policies, plain and boxed, with random indents, line ends and
* pretty flags, from the root or from any node, they give one text; as
* documents they give one string, one stream and one file; and events fanned
* out to heads give one tree. Formats give a policy alike: XML's alone.
*   Below C++17, the writer's floor, the groups are skipped.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/util/document/document_parity_tests_tree.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.11
*                                                            revised: 2026.12.29
*******************************************************************************/

#include "document_parity_tests.hpp"  // the suite's entry points, DTest's face
// std
#include <cstddef>  // std::size_t
#include <cstdio>   // std::FILE, std::fread
#include <sstream>  // std::ostringstream
#include <string>   // std::string, std::to_string
#include <vector>   // std::vector
// djinterp
#include "../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../../inc/djinterp/c/filesys/file_open.h"  // d_file_open_stream
#include "../../../../../inc/djinterp/c/util/document/document.h"  // the C document
#include "../../../../../inc/djinterp/c/util/document/document_format.h"  // D_DOC_FORMAT_COUNT
#include "../../../../../inc/djinterp/c/util/document/document_printer.h"  // the C printer
#include "../../../../../inc/djinterp/c/util/document/document_writer.h"  // the C writer
#include "../../../../../inc/djinterp/cpp/text/html/html_printer.hpp"  // DHtmlPrintPolicy
#include "../../../../../inc/djinterp/cpp/util/document/document_format_policy.hpp"  // make_print_policy


// g_tree_suite
//   the suite being built, for the checks; set by
// d_tests_document_parity_tree_block.
static dj_test_suite* g_tree_suite = NULL;

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// D_TESTS_DOC_W_CHECK
//   macro: one check, recorded against the test open in the suite.
#define D_TESTS_DOC_W_CHECK(expr)                                              \
    (void)d_test_suite_check(g_tree_suite, ((expr) ? true : false),           \
                             #expr, __FILE__, __LINE__)


//==============================================================================
// 1.  DRAWING AND BUILDING
//==============================================================================

/*
DTestsDocWRandom
  xorshift64: the draws' source, the same on every platform.
*/
struct DTestsDocWRandom
{
    unsigned long long state;

    unsigned long long next()
    {
        state ^= state << 13;
        state ^= state >> 7;
        state ^= state << 17;

        return state;
    }

    std::size_t below(std::size_t _n)
    {
        return static_cast<std::size_t>(next() % _n);
    }

    template<std::size_t N>
    const char* pick(const char* const (&_list)[N])
    {
        return _list[below(N)];
    }
};

// what names, texts and kinds are drawn from
static const char* const d_tests_doc_w_names[] =
{
    "a", "b", "p", "div", "br", "img", "hr", "meta", "link", "x:y", "",
    "Area", "wbr", "section", "input"
};

static const char* const d_tests_doc_w_texts[] =
{
    "", "hi", "a & b", "<tag>", "\"q\"", "x > y", "two\nlines", "]]>", "--",
    "'s'", "&amp;", "a\tb\r\nc", "\x01\x1F\x7F", "Caf\xE9 \xE2\x82",
    "\xEF\xBF\xBE\xEF\xBF\xBC", "\xED\xA0\x80\xF0\x9F\x98\x80"
};

static const int d_tests_doc_w_kinds[] =
{
    1, 1, 3, 3, 4, 8, 0, 2, 5, 7, 9, 10, 11, 12, 99
};

/*
DTestsDocWTrees
  One tree in both tiers, and the cursors each holds, in step.
*/
struct DTestsDocWTrees
{
    djinterp::DDocumentWriter         cpp;
    std::vector<djinterp::DCursor>    cpp_cursors;
    struct dj_doc_writer              c;
    std::vector<struct dj_doc_cursor> c_cursors;
    bool                              ok;

    DTestsDocWTrees()
        : cpp(),
          cpp_cursors(),
          c_cursors(),
          ok(true)
    {
        d_doc_writer_init(&c);
    }

    ~DTestsDocWTrees()
    {
        d_doc_writer_free(&c);
    }

    void root(const char* _name)
    {
        struct dj_doc_cursor cursor;

        cpp_cursors.push_back(cpp.root(_name));
        ok = ok && (d_doc_writer_root(&c, _name, &cursor) != 0);
        c_cursors.push_back(cursor);
    }

    // a step: one of the cursors does one thing
    void step(DTestsDocWRandom& _random)
    {
        const std::size_t    at   = _random.below(cpp_cursors.size());
        djinterp::DCursor    cur  = cpp_cursors[at];
        struct dj_doc_cursor ccur = c_cursors[at];
        const std::size_t    what = _random.below(20u);
        const char*          name = _random.pick(d_tests_doc_w_names);
        const char*          text = _random.pick(d_tests_doc_w_texts);

        if (what < 4u)
        {
            (void)cur.append_child(name);
            ok = ok && (d_doc_cursor_append_child(ccur, name) != 0);
        }
        else if (what < 9u)
        {
            struct dj_doc_cursor child;

            cpp_cursors.push_back(cur.open_child(name));
            ok = ok && (d_doc_cursor_open_child(ccur, name, &child) != 0);
            c_cursors.push_back(child);
        }
        else if (what < 11u)
        {
            struct dj_doc_cursor sibling;

            cpp_cursors.push_back(cur.append(name));
            ok = ok && (d_doc_cursor_append(ccur, name, &sibling) != 0);
            c_cursors.push_back(sibling);
        }
        else if (what < 14u)
        {
            (void)cur.text(text);
            ok = ok && (d_doc_cursor_text(ccur, text) != 0);
        }
        else if (what < 17u)
        {
            (void)cur.attr(name, text);
            ok = ok && (d_doc_cursor_attr(ccur, name, text) != 0);
        }
        else if (what < 19u)
        {
            const int kind = d_tests_doc_w_kinds[_random.below(
                sizeof(d_tests_doc_w_kinds) / sizeof(d_tests_doc_w_kinds[0]))];

            (void)cur.kind(static_cast<djinterp::DXmlNodeKind>(kind));
            ok = ok && (d_doc_cursor_kind(ccur, kind) != 0);
        }
        else
        {
            root(name);
        }
    }

    // whether both arrays hold the same nodes, links and attributes
    bool same() const
    {
        const djinterp::DDocArena& arena = cpp.arena();
        bool all = ok && (arena.size() == d_doc_writer_node_count(&c));

        for (std::size_t i = 0; all && (i < arena.size()); ++i)
        {
            const djinterp::DDocNode& n = arena[i];
            const struct dj_doc_node* m =
                d_doc_writer_node(&c, static_cast<dj_index>(i));

            all = (n.name == m->name) && (n.text == m->text)  &&
                  (static_cast<int>(n.kind) == m->kind)       &&
                  (n.parent == m->parent)                     &&
                  (n.first_child == m->first_child)           &&
                  (n.last_child == m->last_child)             &&
                  (n.next_sibling == m->next_sibling)         &&
                  (n.attributes.size() == m->attribute_count);

            for (std::size_t a = 0; all && (a < n.attributes.size()); ++a)
            {
                all = (n.attributes[a].first == m->attributes[a].key) &&
                      (n.attributes[a].second == m->attributes[a].value);
            }
        }

        return all;
    }
};

/*
d_tests_doc_w_build
  A tree of a root and up to 40 random steps.
*/
static void
d_tests_doc_w_build(
    DTestsDocWRandom& _random,
    DTestsDocWTrees&  _trees
)
{
    const std::size_t steps = _random.below(41u);

    _trees.root(_random.pick(d_tests_doc_w_names));

    for (std::size_t i = 0; i < steps; ++i)
    {
        _trees.step(_random);
    }

    return;
}

/*
DTestsDocWOptions
  Print options drawn at random, in both tiers.
*/
struct DTestsDocWOptions
{
    djinterp::DPrintOptions     cpp;
    struct dj_doc_print_options c;

    explicit DTestsDocWOptions(DTestsDocWRandom& _random)
    {
        static const char* const indents[]  = { "  ", "\t", "", "----" };
        static const char* const newlines[] = { "\n", "\r\n", "" };

        d_doc_print_options_init(&c);

        if (_random.below(4u) != 0u)
        {
            c.indent  = _random.pick(indents);
            c.newline = _random.pick(newlines);
            c.pretty  = (_random.below(3u) != 0u) ? 1 : 0;
            cpp.indent  = c.indent;
            cpp.newline = c.newline;
            cpp.pretty  = (c.pretty != 0);
        }
    }
};

/*
d_tests_doc_w_c_print
  The C text of a node under options and a policy.
*/
static std::string
d_tests_doc_w_c_print(
    const struct dj_doc_writer*        _writer,
    dj_index                           _node,
    const struct dj_doc_print_options* _options,
    const struct dj_doc_print_policy*  _policy,
    bool&                              _ok
)
{
    struct dj_string out = { 0u, NULL, 0u };

    _ok = _ok && (d_doc_print_to_string(_writer, _node, _options, _policy,
                                        &out) != 0);

    const std::string text((out.text != NULL) ? out.text : "", out.size);

    d_string_free_contents(&out);

    return text;
}

/*
d_tests_doc_w_read
  A file's bytes, or "<missing>".
*/
static std::string
d_tests_doc_w_read(
    const std::string& _path
)
{
    std::FILE*  file = d_file_open_stream(_path.c_str(), "rb");
    std::string bytes;
    char        buffer[512];  // filled before it is read
    std::size_t got = 0;

    if (file == NULL)
    {
        return "<missing>";
    }

    while ((got = std::fread(buffer, 1u, sizeof(buffer), file)) > 0u)
    {
        bytes.append(buffer, got);
    }

    (void)d_file_close_stream(file);

    return bytes;
}


//==============================================================================
// 2.  THE GROUPS
//==============================================================================

/*
d_tests_doc_w_arrays_group
  Tests the following:
  - random trees built through several cursors give one node array in both
    tiers, names, texts, kinds, links and attributes alike
  - many draws grow siblings of the root and second roots
*/
static void
d_tests_doc_w_arrays_group(void)
{
    DTestsDocWRandom random;
    int              same    = 0;
    int              outside = 0;
    const int        rounds  = 800;

    random.state = 0xA77A7ull;

    for (int round = 0; round < rounds; ++round)
    {
        DTestsDocWTrees trees;

        d_tests_doc_w_build(random, trees);
        same += trees.same() ? 1 : 0;

        for (std::size_t i = 1; i < d_doc_writer_node_count(&trees.c); ++i)
        {
            if (d_doc_writer_node(&trees.c,
                                  static_cast<dj_index>(i))->parent ==
                D_DOC_NONE)
            {
                ++outside;

                break;
            }
        }
    }

    D_TESTS_DOC_W_CHECK(same == rounds);
    D_TESTS_DOC_W_CHECK(outside > (rounds / 10));

    return;
}

/*
d_tests_doc_w_printing_group
  Tests the following:
  - random trees print to one text in both tiers under the XML and HTML
    policies, as types and boxed, with random options
  - from the root, and from a node drawn at random
  - and the defaults, node_to_string's, are XML's with two spaces
*/
static void
d_tests_doc_w_printing_group(void)
{
    DTestsDocWRandom random;
    int              same   = 0;
    int              voids  = 0;
    const int        rounds = 800;

    random.state = 0x9817EDull;

    for (int round = 0; round < rounds; ++round)
    {
        DTestsDocWTrees         trees;
        const DTestsDocWOptions options(random);
        bool                    ok  = true;
        bool                    all = true;

        d_tests_doc_w_build(random, trees);

        const std::size_t count = d_doc_writer_node_count(&trees.c);
        const dj_index    from  = (random.below(3u) == 0u)
                                      ? static_cast<dj_index>(
                                            random.below(count))
                                      : 0;
        const djinterp::DDocView view = trees.cpp.at(from).view();
        const std::string xml = djinterp::render(view,
                                                 djinterp::DXmlPrintPolicy{},
                                                 options.cpp);
        const std::string html = djinterp::render(view,
                                                  djinterp::DHtmlPrintPolicy{},
                                                  options.cpp);

        all = all    &&
              (xml == d_tests_doc_w_c_print(&trees.c, from, &options.c,
                                            d_doc_print_policy_xml(), ok));
        all = all    &&
              (html == d_tests_doc_w_c_print(&trees.c, from, &options.c,
                                             d_doc_print_policy_html(), ok));
        all = all    &&
              (djinterp::render(view, djinterp::xml_policy(), options.cpp) ==
               xml)  &&
              (djinterp::render(view, djinterp::html_policy(), options.cpp) ==
               html);
        all = all    &&
              (djinterp::node_to_string(view) ==
               d_tests_doc_w_c_print(&trees.c, from, NULL, NULL, ok));
        voids += (xml != html) ? 1 : 0;
        same  += (all && ok) ? 1 : 0;
    }

    D_TESTS_DOC_W_CHECK(same == rounds);
    D_TESTS_DOC_W_CHECK(voids > (rounds / 10));

    return;
}

/*
d_tests_doc_w_documents_group
  Tests the following:
  - random documents, built through the facade's root and at, give one
    string, one stream and one file in both tiers, under a policy chosen at
    run time and random options
  - print_document_to_file writes what d_doc_print_to_file writes
*/
static void
d_tests_doc_w_documents_group(void)
{
    static const char dir[] = D_TEST_OUTPUT_DIR;
    DTestsDocWRandom  random;
    int               same   = 0;
    const int         rounds = 100;

    random.state = 0xD0C5ull;

    for (int round = 0; round < rounds; ++round)
    {
        const bool html = (random.below(2u) == 0u);
        djinterp::DDocument<djinterp::DBoxedPrintPolicy> cpp(
            html ? djinterp::html_policy() : djinterp::xml_policy());
        struct dj_doc_document  c;
        DTestsDocWTrees         steps;
        const DTestsDocWOptions options(random);
        bool                    ok = true;

        d_doc_document_init(&c, html ? d_doc_print_policy_html()
                                     : d_doc_print_policy_xml());
        d_tests_doc_w_build(random, steps);

        // the same tree again, through the facades
        for (std::size_t i = 0; i < steps.cpp.node_count(); ++i)
        {
            const djinterp::DDocNode& n = steps.cpp.arena()[i];

            if (n.parent == djinterp::k_none)
            {
                (void)cpp.root(n.name);
                ok = ok && (d_doc_document_root(&c, n.name.c_str(), NULL) != 0);
            }
            else
            {
                (void)cpp.at(n.parent).append_child(n.name);
                ok = ok && (d_doc_cursor_append_child(
                                d_doc_document_at(&c, n.parent),
                                n.name.c_str()) != 0);
            }

            (void)cpp.at(static_cast<dj_index>(i)).text(n.text).kind(n.kind);
            ok = ok                                                           &&
                 d_doc_cursor_text(d_doc_document_at(&c, i), n.text.c_str())  &&
                 d_doc_cursor_kind(d_doc_document_at(&c, i),
                                   static_cast<int32_t>(n.kind));

            for (const auto& pair : n.attributes)
            {
                (void)cpp.at(static_cast<dj_index>(i)).attr(pair.first,
                                                            pair.second);
                ok = ok && d_doc_cursor_attr(d_doc_document_at(&c, i),
                                             pair.first.c_str(),
                                             pair.second.c_str());
            }
        }

        (void)cpp.set_options(options.cpp);
        ok = ok && d_doc_document_set_options(&c, &options.c);

        if (random.below(2u) == 0u)
        {
            (void)cpp.pretty(false).indent("\t");
            d_doc_document_pretty(&c, 0);
            ok = ok && d_doc_document_indent(&c, "\t");
        }

        struct dj_string         text = { 0u, NULL, 0u };
        std::ostringstream       stream;
        struct dj_string         sunk = { 0u, NULL, 0u };
        struct dj_doc_print_sink sink = d_doc_print_string_sink(&sunk);
        const std::string        base = std::string(dir) + "/tree_" +
                                        std::to_string(round % 4);

        ok = ok && d_doc_document_to_string(&c, &text);
        ok = ok && cpp.to_stream(stream) && d_doc_document_to_sink(&c, &sink);
        ok = ok && cpp.to_file(base + "_cpp.xml")                 &&
             d_doc_document_to_file(&c, (base + "_c.xml").c_str());
        ok = ok && djinterp::print_document_to_file(base + "_cpp_root.xml",
                                                    cpp.writer().document(),
                                                    options.cpp)  &&
             d_doc_print_to_file(&c.writer, 0, (base + "_c_root.xml").c_str(),
                                 &options.c, NULL);

        const std::string want = cpp.to_string();

        if ( ok                                             &&
             (std::string(text.text, text.size) == want)    &&
             (stream.str() == want)                         &&
             (std::string(sunk.text, sunk.size) == want)    &&
             (d_tests_doc_w_read(base + "_c.xml") ==
              d_tests_doc_w_read(base + "_cpp.xml"))        &&
             (d_tests_doc_w_read(base + "_c.xml") == want)  &&
             (d_tests_doc_w_read(base + "_c_root.xml") ==
              d_tests_doc_w_read(base + "_cpp_root.xml")) )
        {
            ++same;
        }

        d_string_free_contents(&text);
        d_string_free_contents(&sunk);
        d_doc_document_free(&c);
    }

    D_TESTS_DOC_W_CHECK(same == rounds);

    return;
}

/*
d_tests_doc_w_square
  The C heads' renderer: an event, an int, as its square in decimal.
*/
static int32_t
d_tests_doc_w_square(
    void*             _context,
    const void*       _event,
    struct dj_string* _out
)
{
    const int         value = *static_cast<const int*>(_event);
    const std::string text  = std::to_string(value * value) +
                              static_cast<const char*>(_context);

    return d_string_append_buffer(_out, text.data(), text.size()) ? 1 : 0;
}

/*
d_tests_doc_w_fanout_group
  Tests the following:
  - events broadcast to two heads, to_head's in each tier, give one tree
    and one text in both
  - a head with no renderer, or no sinks at all, is refused
*/
static void
d_tests_doc_w_fanout_group(void)
{
    djinterp::DDocumentWriter cpp;
    struct dj_doc_writer      c;
    struct dj_doc_cursor      c_root;
    struct dj_doc_cursor      c_list;
    struct dj_doc_cursor      c_index;
    std::string               c_text;
    bool                      ok = true;

    d_doc_writer_init(&c);

    djinterp::DCursor cpp_root  = cpp.root("doc");
    djinterp::DCursor cpp_list  = cpp_root.open_child("list");
    djinterp::DCursor cpp_index = cpp_root.open_child("index");

    ok = ok && d_doc_writer_root(&c, "doc", &c_root)       &&
         d_doc_cursor_open_child(c_root, "list", &c_list)  &&
         d_doc_cursor_open_child(c_root, "index", &c_index);

    auto fan = djinterp::broadcast(
        djinterp::to_head(cpp_list, "item",
                          [](const int& _e)
                          {
                              return std::to_string(_e * _e);
                          }),
        djinterp::to_head(cpp_index, "entry",
                          [](const int& _e)
                          {
                              return std::to_string(_e * _e) + " & more";
                          }));

    const struct dj_doc_head heads[2] =
    {
        { c_list, "item", d_tests_doc_w_square, const_cast<char*>("") },
        { c_index, "entry", d_tests_doc_w_square,
          const_cast<char*>(" & more") }
    };
    const struct dj_doc_event_sink sinks[2] =
    {
        d_doc_head_sink(&heads[0]), d_doc_head_sink(&heads[1])
    };

    for (int e = -3; e < 9; ++e)
    {
        fan(e);
        ok = ok && d_doc_broadcast(sinks, 2u, &e);
    }

    {
        bool printed = true;

        c_text = d_tests_doc_w_c_print(&c, 0, NULL, NULL, printed);
        ok     = ok && printed;
    }

    D_TESTS_DOC_W_CHECK(ok);
    D_TESTS_DOC_W_CHECK(c_text == djinterp::node_to_string(cpp.document()));
    D_TESTS_DOC_W_CHECK(d_doc_writer_node_count(&c) == cpp.node_count());
    D_TESTS_DOC_W_CHECK(cpp.node_count() == 27u);

    {
        const struct dj_doc_head none = { c_list, "x", NULL, NULL };
        const int                e    = 1;

        D_TESTS_DOC_W_CHECK(d_doc_head_put(&none, &e) == 0);
        D_TESTS_DOC_W_CHECK(d_doc_head_put(NULL, &e) == 0);
        D_TESTS_DOC_W_CHECK(d_doc_broadcast(NULL, 0u, &e) == 0);
        D_TESTS_DOC_W_CHECK(d_doc_broadcast(sinks, 0u, &e) == 1);
    }

    d_doc_writer_free(&c);

    return;
}

/*
d_tests_doc_w_fail_write
  A sink that takes a budget of bytes, then fails.
*/
static int32_t
d_tests_doc_w_fail_write(
    void*       _context,
    const char* _data,
    size_t      _length
)
{
    std::size_t* budget = static_cast<std::size_t*>(_context);

    (void)_data;

    if (_length > *budget)
    {
        return 0;
    }

    *budget -= _length;

    return 1;
}

/*
d_tests_doc_w_edges_group
  Tests the following:
  - each format gives a policy, and a document, alike: XML's alone, and
    none for numbers out of range
  - HTML's void names, against html::is_void_element_name, case and all
  - a cursor on no node, a NULL writer, a node out of range and an empty
    document are refused; free functions take NULL
  - a sink that fails stops the print, and the print says so
*/
static void
d_tests_doc_w_edges_group(void)
{
    for (int f = -1; f <= static_cast<int>(D_DOC_FORMAT_COUNT); ++f)
    {
        const bool cpp = (f >= 0)                                    &&
                         (f < static_cast<int>(D_DOC_FORMAT_COUNT))  &&
                         djinterp::make_print_policy(
                             static_cast<djinterp::DDocumentFormat>(f))
                             .has_value();
        struct dj_doc_document document;
        const int32_t made = d_doc_document_init_for(&document, f);

        D_TESTS_DOC_W_CHECK(cpp == (d_doc_print_policy_for(f) != NULL));
        D_TESTS_DOC_W_CHECK(cpp == (made != 0));
        D_TESTS_DOC_W_CHECK((f == D_DOC_FORMAT_XML) == cpp);
        d_doc_document_free(&document);
    }

    {
        static const char* const names[] =
        {
            "area", "base", "br", "col", "embed", "hr", "img", "input",
            "link", "meta", "param", "source", "track", "wbr", "BR", "p",
            "div", "", "keygen", "br ", "image", "metadata", "colgroup"
        };

        for (const char* name : names)
        {
            D_TESTS_DOC_W_CHECK(
                (d_doc_html_is_void_element(name) != 0) ==
                djinterp::html::is_void_element_name(name));
        }

        D_TESTS_DOC_W_CHECK(d_doc_html_is_void_element(NULL) == 0);
    }

    {
        struct dj_doc_writer     writer;
        struct dj_doc_cursor     root;
        struct dj_doc_cursor     child;
        struct dj_string         out    = { 0u, NULL, 0u };
        struct dj_doc_document   empty;
        std::size_t              budget = 7u;
        const struct dj_doc_print_sink failing =
        {
            d_tests_doc_w_fail_write, &budget
        };

        d_doc_writer_init(&writer);
        D_TESTS_DOC_W_CHECK(d_doc_writer_root(&writer, "r", &root) != 0);
        D_TESTS_DOC_W_CHECK(d_doc_cursor_open_child(root, "c", &child) != 0);
        D_TESTS_DOC_W_CHECK(d_doc_cursor_text(child, "text") != 0);
        D_TESTS_DOC_W_CHECK(
            d_doc_cursor_append_child(d_doc_writer_at(&writer, 9), "x") == 0);
        D_TESTS_DOC_W_CHECK(
            d_doc_cursor_text(d_doc_writer_at(&writer, -1), "x") == 0);
        D_TESTS_DOC_W_CHECK(
            d_doc_cursor_kind(d_doc_writer_at(NULL, 0), 1) == 0);
        D_TESTS_DOC_W_CHECK(d_doc_cursor_open_child(d_doc_writer_at(&writer,
                                                                    5),
                                                    "x", &child) == 0);
        D_TESTS_DOC_W_CHECK(child.node == D_DOC_NONE);
        D_TESTS_DOC_W_CHECK(d_doc_cursor_node(d_doc_writer_at(&writer, 2)) ==
                            NULL);
        D_TESTS_DOC_W_CHECK(d_doc_writer_root(NULL, "x", &child) == 0);
        D_TESTS_DOC_W_CHECK(d_doc_print_to_string(&writer, 2, NULL, NULL,
                                                  &out) == 0);
        D_TESTS_DOC_W_CHECK(d_doc_print_to_string(&writer, 0, NULL, NULL,
                                                  &out) != 0);
        D_TESTS_DOC_W_CHECK(std::string(out.text, out.size) ==
                            "<r>\n  <c>text</c>\n</r>\n");
        D_TESTS_DOC_W_CHECK(d_doc_print(&writer, 0, NULL, NULL,
                                        &failing) == 0);
        D_TESTS_DOC_W_CHECK(budget < 7u);
        D_TESTS_DOC_W_CHECK(d_doc_print(&writer, 0, NULL, NULL, NULL) == 0);
        D_TESTS_DOC_W_CHECK(d_doc_print_to_file(&writer, 0, NULL, NULL,
                                                NULL) == 0);
        D_TESTS_DOC_W_CHECK(d_doc_print_to_file(
                                &writer, 0, D_TEST_OUTPUT_DIR "/no/such/x.xml",
                                NULL, NULL) == 0);

        d_doc_document_init(&empty, NULL);
        D_TESTS_DOC_W_CHECK(d_doc_document_to_string(&empty, &out) == 0);
        D_TESTS_DOC_W_CHECK(d_doc_document_to_file(&empty, "x") == 0);
        D_TESTS_DOC_W_CHECK(d_doc_document_options(&empty)->pretty == 1);
        D_TESTS_DOC_W_CHECK(d_doc_document_writer(NULL) == NULL);
        D_TESTS_DOC_W_CHECK(d_doc_document_set_options(&empty, NULL) == 0);
        d_doc_document_free(&empty);

        d_string_free_contents(&out);
        d_doc_writer_free(&writer);
        d_doc_writer_free(NULL);
        d_doc_document_free(NULL);
        d_doc_document_pretty(NULL, 1);
        D_TESTS_DOC_W_CHECK(d_doc_writer_node_count(NULL) == 0u);
    }

    return;
}

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


//==============================================================================
// 3.  THE BLOCK
//==============================================================================

/*
d_tests_doc_w_run
  Opens a test, then runs its group, or skips it below C++17.
*/
static void
d_tests_doc_w_run(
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
        (void)d_test_suite_skip(_suite, "below C++17, the writer's floor");
    }
    else
    {
        _group();
    }

    return;
}

// D_TESTS_DOC_W_GROUP
//   macro: a group, or NULL below C++17.
#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    #define D_TESTS_DOC_W_GROUP(group) (group)
#else
    #define D_TESTS_DOC_W_GROUP(group) NULL
#endif

/*
d_tests_document_parity_tree_block
  The block for the document tree, C's against C++'s.
*/
void
d_tests_document_parity_tree_block(
    dj_test_suite* _suite
)
{
    g_tree_suite = _suite;
    (void)d_test_suite_block(_suite,
                             "document_writer.h, document_printer.h, "
                             "document.h");

    d_tests_doc_w_run(_suite, "tree arrays",
        "random trees through many cursors give one node array in both tiers",
        D_TESTS_DOC_W_GROUP(d_tests_doc_w_arrays_group));
    d_tests_doc_w_run(_suite, "tree printing",
        "random trees print alike under both policies, from any node",
        D_TESTS_DOC_W_GROUP(d_tests_doc_w_printing_group));
    d_tests_doc_w_run(_suite, "tree documents",
        "random documents give one string, stream and file in both tiers",
        D_TESTS_DOC_W_GROUP(d_tests_doc_w_documents_group));
    d_tests_doc_w_run(_suite, "tree fan-out",
        "events broadcast to heads give one tree in both tiers",
        D_TESTS_DOC_W_GROUP(d_tests_doc_w_fanout_group));
    d_tests_doc_w_run(_suite, "tree edges",
        "formats, void names, refusals and a failing sink, spelled out",
        D_TESTS_DOC_W_GROUP(d_tests_doc_w_edges_group));

    g_tree_suite = NULL;

    return;
}
